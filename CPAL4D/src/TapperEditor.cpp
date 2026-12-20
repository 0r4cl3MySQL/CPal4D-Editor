#include "TapperEditor.h"
#include "TapperEncoder.h"
#include "RomCanvas.h"
#include "ProjectManager.h"
#include "GlobalHistory.h"
#include <wx/msgdlg.h>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cmath>
#include <set>

// Undo/redo command wrapping full TapperEditor state snapshots (config, level, selected NPC, medals).
class TapperEditCommand : public ICommand {
private:
    std::string m_desc;
    std::function<void()> m_undo;
    std::function<void()> m_redo;
public:
    TapperEditCommand(std::string desc, std::function<void()> undo, std::function<void()> redo)
        : m_desc(std::move(desc)), m_undo(std::move(undo)), m_redo(std::move(redo)) {}
    void Execute() override { if (m_redo) m_redo(); }
    void Undo() override { if (m_undo) m_undo(); }
    std::string GetModuleName() const override { return "ROM Editor"; }
    std::string GetDescription() const override { return m_desc; }
};

static void ToLowerTap(std::string& s) {
    std::transform(s.begin(), s.end(), s.begin(),
        [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
}

static std::vector<int> ParseIntCsvTap(const std::string& s) {
    std::vector<int> out;
    std::stringstream ss(s);
    std::string item;
    while (std::getline(ss, item, ',')) {
        try { out.push_back(std::stoi(item)); }
        catch (...) {}
    }
    return out;
}

static std::string JoinIntCsvTap(const std::vector<int>& v) {
    std::ostringstream ss;
    for (size_t i = 0; i < v.size(); ++i) {
        if (i > 0) ss << ",";
        ss << v[i];
    }
    return ss.str();
}

// Tapper stores NPC color tints in 0..32 per channel (5-bit RGB); convert to/from 8-bit wxColour.
static wxColour TintToWxColour(const std::vector<int>& tint) {
    int r = (tint.size() > 0) ? std::clamp(tint[0], 0, 32) : 32;
    int g = (tint.size() > 1) ? std::clamp(tint[1], 0, 32) : 32;
    int b = (tint.size() > 2) ? std::clamp(tint[2], 0, 32) : 32;
    return wxColour(
        (unsigned char)std::round(r * 255.0 / 32.0),
        (unsigned char)std::round(g * 255.0 / 32.0),
        (unsigned char)std::round(b * 255.0 / 32.0)
    );
}

static std::vector<int> WxColourToTint(const wxColour& c) {
    return {
        (int)std::round(c.Red() * 32.0 / 255.0),
        (int)std::round(c.Green() * 32.0 / 255.0),
        (int)std::round(c.Blue() * 32.0 / 255.0)
    };
}

// ============================================================================
// Construction, Snapshots & Master INI Medals
// ============================================================================

TapperEditor::TapperEditor(
    RomCanvas* canvas,
    ProjectManager* pm,
    wxListCtrl* contentBrowser,
    wxStatusBar* statusBar,
    wxStaticText* editorTitle,
    wxScrolledWindow* toolsContainer)
    : m_canvas(canvas),
    m_projectManager(pm),
    m_contentBrowser(contentBrowser),
    m_statusBar(statusBar),
    m_editorTitle(editorTitle),
    m_toolsContainer(toolsContainer)
{
    if (m_toolsContainer) {
        m_panel = new P_MiniGameTapperPanel(m_toolsContainer);
        m_panel->Hide();
        BindPanelEvents();
    }
    if (m_canvas) {
        m_canvas->Bind(wxEVT_KEY_DOWN, [this](wxKeyEvent& e) {
            if (m_isActive && e.GetKeyCode() == WXK_ESCAPE) {
                ExitEditMode();
                return;
            }
            e.Skip();
            });
    }
}

TapperEditor::~TapperEditor() {}

int TapperEditor::GetActiveLevelId() const {
    return m_canvas ? m_canvas->GetTapperSelectedLevel() : 1;
}

void TapperEditor::SetActiveLevelId(int lvl) {
    if (!m_canvas) return;
    m_canvas->SetTapperSelectedLevel(lvl);
    m_canvas->Refresh(false);
}

TapperEditor::TapperSnapshot TapperEditor::CaptureSnapshot() const {
    TapperSnapshot snap;
    if (m_canvas) {
        snap.cfg = m_canvas->GetTapperConfig();
        snap.selectedLevel = GetActiveLevelId();
    }
    snap.selectedNpc = m_selectedNpcId;
    snap.bronzeMedal = m_bronzeMedal;
    snap.silverMedal = m_silverMedal;
    snap.goldMedal = m_goldMedal;
    return snap;
}

void TapperEditor::ApplySnapshot(const TapperSnapshot& snap) {
    if (!m_canvas) return;
    m_canvas->GetTapperConfigMutable() = snap.cfg;
    m_canvas->SetTapperSelectedLevel(snap.selectedLevel);
    m_selectedNpcId = snap.selectedNpc;
    m_bronzeMedal = snap.bronzeMedal;
    m_silverMedal = snap.silverMedal;
    m_goldMedal = snap.goldMedal;
    MarkDirty();
    RefreshAllUI();
    m_canvas->Refresh(false);
    if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
}

void TapperEditor::PushHistory(const std::string& desc, const TapperSnapshot& before, const TapperSnapshot& after) {
    MarkDirty();
    GlobalHistory::GetInstance().AddCommand(std::make_shared<TapperEditCommand>(
        desc,
        [this, before]() { ApplySnapshot(before); },
        [this, after]() { ApplySnapshot(after); }
    ));
}

void TapperEditor::MarkDirty() {
    m_isDirty = true;
    UpdateTitleDirtyState();
}

void TapperEditor::UpdateTitleDirtyState() {
    if (!m_editorTitle) return;
    wxString label = m_editorTitle->GetLabel();
    if (m_isDirty) {
        if (!label.EndsWith(" *")) m_editorTitle->SetLabel(label + " *");
    }
    else {
        if (label.EndsWith(" *")) m_editorTitle->SetLabel(label.Left(label.Length() - 2));
    }
}

std::string TapperEditor::ResolveMasterIniRelPath() const {
    if (!m_projectManager) return "Exported-cdromek.res/cdromek.ini";
    std::filesystem::path editRoot = m_projectManager->GetCurrentProject().projectRoot / "Edit";
    std::string cdrIssue = m_projectManager->GetCurrentProject().cdrIssue;

    if (!cdrIssue.empty()) {
        std::string issueName = "cdromek_" + cdrIssue + ".ini";
        if (std::filesystem::exists(editRoot / "Edited" / issueName) ||
            std::filesystem::exists(editRoot / "Exported-cdromek.res" / issueName) ||
            std::filesystem::exists(editRoot / issueName)) {
            return "Exported-cdromek.res/" + issueName;
        }
    }
    return "Exported-cdromek.res/cdromek.ini";
}

void TapperEditor::LoadMedalsFromCdromekIni() {
    m_bronzeMedal = 0; m_silverMedal = 0; m_goldMedal = 0;
    if (!m_canvas) return;
    const auto& meds = m_canvas->GetTapperConfig().medals;
    if (meds.size() >= 3) {
        m_bronzeMedal = meds[0];
        m_silverMedal = meds[1];
        m_goldMedal = meds[2];
    }
}

void TapperEditor::SaveMedalsToCdromekIni() {
    if (!m_projectManager) return;

    std::filesystem::path editRoot = m_projectManager->GetCurrentProject().projectRoot / "Edit";
    std::string relMaster = ResolveMasterIniRelPath();
    std::string fileName = std::filesystem::path(relMaster).filename().string();

    std::filesystem::path origCdr = editRoot / "Edited" / fileName;
    if (!std::filesystem::exists(origCdr)) origCdr = editRoot / relMaster;
    if (!std::filesystem::exists(origCdr)) origCdr = editRoot / fileName;
    if (!std::filesystem::exists(origCdr)) return;

    std::ifstream in(origCdr);
    std::vector<std::string> lines;
    std::string line, curSec;
    std::string targetSec = m_minigameName;
    ToLowerTap(targetSec);
    std::string medalsVal = std::to_string(m_bronzeMedal) + "," + std::to_string(m_silverMedal) + "," + std::to_string(m_goldMedal);

    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        std::string trimmed = line;
        size_t f = trimmed.find_first_not_of(" \t");
        if (f != std::string::npos) trimmed = trimmed.substr(f);

        if (!trimmed.empty() && trimmed.front() == '[' && trimmed.back() == ']') {
            curSec = trimmed.substr(1, trimmed.size() - 2);
            ToLowerTap(curSec);
            lines.push_back(line);
            continue;
        }
        if (curSec == targetSec) {
            size_t eq = trimmed.find('=');
            if (eq != std::string::npos && trimmed[0] != ';') {
                std::string k = trimmed.substr(0, eq);
                ToLowerTap(k);
                if (k == "medalsafter" || k == "med") { lines.push_back(k + "=" + medalsVal); continue; }
            }
        }
        lines.push_back(line);
    }
    in.close();

    std::filesystem::path targetCdr = m_projectManager->GetEditedFilePath(relMaster);
    std::ofstream out(targetCdr, std::ios::binary | std::ios::trunc);
    if (out.is_open()) {
        std::ostringstream fullContent;
        for (const auto& l : lines) { out << l << "\r\n"; fullContent << l << "\r\n"; }
        out.close();
        m_projectManager->SaveIniModification(relMaster, fullContent.str());
    }
}

// Collects all .gfx files in tapper/ directories plus any GFX paths referenced in the loaded config.
void TapperEditor::ScanAvailableTapperGfx() {
    std::set<std::string> uniqueGfx;
    if (m_canvas) {
        for (const auto& [id, lvl] : m_canvas->GetTapperConfig().levels) {
            if (!lvl.backGfx.empty()) uniqueGfx.insert(lvl.backGfx);
        }
        for (const auto& [id, npc] : m_canvas->GetTapperConfig().npcs) {
            if (!npc.gfxFile.empty()) uniqueGfx.insert(npc.gfxFile);
        }
    }
    if (m_projectManager) {
        std::filesystem::path editRoot = m_projectManager->GetCurrentProject().projectRoot / "Edit";
        std::vector<std::filesystem::path> dirs = {
            editRoot / "Edited" / "tapper",
            editRoot / "Exported-cdromek.res" / "tapper",
            editRoot / "tapper"
        };
        for (const auto& d : dirs) {
            if (!std::filesystem::exists(d) || !std::filesystem::is_directory(d)) continue;
            for (const auto& entry : std::filesystem::directory_iterator(d)) {
                if (!entry.is_regular_file()) continue;
                std::string ext = entry.path().extension().string();
                ToLowerTap(ext);
                if (ext == ".gfx") uniqueGfx.insert("tapper/" + entry.path().filename().string());
            }
        }
    }
    m_availableGfx.assign(uniqueGfx.begin(), uniqueGfx.end());
}

// ============================================================================
// Edit Mode & Panel Event Bindings
// ============================================================================

void TapperEditor::EnterEditMode() {
    if (!m_canvas || !m_panel || !m_toolsContainer) return;
    if (!m_canvas->GetTapperConfig().isTapper) return;

    int idx = m_canvas->GetSelectedMazeIndex();
    const auto& vars = m_canvas->GetMazeVariants();
    m_minigameName = (idx > 0 && idx < (int)vars.size()) ? vars[idx].name : "tapper";

    m_isActive = true;
    m_activeLayer = 0;
    m_canvas->SetTapperEditMode(true);
    LoadMedalsFromCdromekIni();
    ScanAvailableTapperGfx();

    for (auto node = m_toolsContainer->GetChildren().GetFirst(); node; node = node->GetNext()) {
        node->GetData()->Hide();
    }
    wxSizer* sizer = m_toolsContainer->GetSizer();
    if (!sizer) { sizer = new wxBoxSizer(wxVERTICAL); m_toolsContainer->SetSizer(sizer); }
    sizer->Clear(false);
    sizer->Add(m_panel, 1, wxEXPAND | wxALL, 0);
    m_panel->Show();

    wxWindow* pagePanel = m_toolsContainer->GetParent();
    if (pagePanel) {
        if (auto* nb = dynamic_cast<wxBookCtrlBase*>(pagePanel->GetParent())) {
            for (size_t i = 0; i < nb->GetPageCount(); ++i) {
                if (nb->GetPage(i) == pagePanel) { nb->SetSelection(i); break; }
            }
        }
    }

    m_panel->Layout();
    m_toolsContainer->Layout();
    m_toolsContainer->FitInside();
    RefreshAllUI();

    if (m_statusBar) {
        m_statusBar->SetStatusText(wxString::Format(L"Režim úprav Tapper (%s) AKTIVOVÁN.", m_minigameName));
    }
}

void TapperEditor::ExitEditMode() {
    if (!m_isActive) return;
    m_isActive = false;

    if (m_canvas) {
        m_canvas->SetTapperEditMode(false);
        m_canvas->Refresh(false);
    }
    if (m_panel) m_panel->Hide();
    if (cb_OnExitMinigameEdit) cb_OnExitMinigameEdit();
}

void TapperEditor::BindPanelEvents() {
    if (!m_panel) return;

    m_panel->Bind(wxEVT_CHAR_HOOK, [this](wxKeyEvent& e) {
        if (m_isActive && e.GetKeyCode() == WXK_ESCAPE) { ExitEditMode(); return; }
        e.Skip();
        });

    m_panel->Btn_BackToRom->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { ExitEditMode(); });

    // --- Level selection & CRUD ---
    m_panel->ChC_LevelSelect->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        int sel = m_panel->ChC_LevelSelect->GetSelection();
        if (sel != wxNOT_FOUND) {
            int idx = 0, lvlId = 1;
            for (const auto& [id, lvl] : m_canvas->GetTapperConfig().levels) {
                if (idx == sel) { lvlId = id; break; }
                idx++;
            }
            SetActiveLevelId(lvlId);
            RefreshLevelPageUI();
            if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        }
        });

    m_panel->Btn_AddLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        TapperSnapshot before = CaptureSnapshot();
        auto& cfg = m_canvas->GetTapperConfigMutable();
        int newId = cfg.levels.empty() ? 1 : (cfg.levels.rbegin()->first + 1);

        TapperLevelDef newLvl;
        newLvl.id = newId;
        newLvl.backGfx = "tapper/back01.gfx";
        newLvl.tables = { 0, 0, 0, 0 };
        newLvl.npcsTypesNum = 1;
        newLvl.npcsTypes = { 1 };
        newLvl.npcsMax = { 1, 1, 1, 1 };
        newLvl.npcsWait = { 1000, 1000, 1000, 1000 };
        newLvl.npcsWaitRnd = { 100, 100, 100, 100 };

        cfg.levels[newId] = newLvl;
        cfg.numLevels = (int)cfg.levels.size();
        m_canvas->EnsureTapperBgLoaded(newLvl.backGfx);
        SetActiveLevelId(newId);

        PushHistory("Přidání nové úrovně Tapper", before, CaptureSnapshot());
        RefreshAllUI();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        });

    m_panel->Btn_DuplicateLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        int curId = GetActiveLevelId();
        auto& cfg = m_canvas->GetTapperConfigMutable();
        if (!cfg.levels.count(curId)) return;

        TapperSnapshot before = CaptureSnapshot();
        int newId = cfg.levels.rbegin()->first + 1;
        cfg.levels[newId] = cfg.levels[curId];
        cfg.levels[newId].id = newId;
        cfg.numLevels = (int)cfg.levels.size();
        SetActiveLevelId(newId);

        PushHistory("Duplikování úrovně Tapper", before, CaptureSnapshot());
        RefreshAllUI();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        });

    m_panel->Btn_RemoveLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        int curId = GetActiveLevelId();
        auto& cfg = m_canvas->GetTapperConfigMutable();
        if (cfg.levels.size() <= 1) {
            wxMessageBox(L"Nelze smazat poslední úroveň!", L"Upozornění", wxOK | wxICON_WARNING);
            return;
        }
        if (wxMessageBox(wxString::Format(L"Opravdu smazat úroveň %d?", curId), L"Smazat úroveň", wxYES_NO | wxICON_WARNING) != wxYES) return;

        TapperSnapshot before = CaptureSnapshot();
        cfg.levels.erase(curId);
        std::map<int, TapperLevelDef> reindexed;
        int idx = 1;
        for (auto& [oldId, lvl] : cfg.levels) { lvl.id = idx; reindexed[idx++] = lvl; }
        cfg.levels = reindexed;
        cfg.numLevels = (int)cfg.levels.size();
        SetActiveLevelId(std::min(curId, cfg.numLevels));

        PushHistory("Smazání úrovně Tapper", before, CaptureSnapshot());
        RefreshAllUI();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        });

    m_panel->Btn_DeleteLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        int curId = GetActiveLevelId();
        if (wxMessageBox(wxString::Format(L"Resetovat parametry úrovně %d?", curId), L"Reset úrovně", wxYES_NO | wxICON_WARNING) != wxYES) return;

        TapperSnapshot before = CaptureSnapshot();
        auto& lvl = m_canvas->GetTapperConfigMutable().levels[curId];
        lvl.tables = { 0, 0, 0, 0 };
        lvl.npcsTypesNum = 1;
        lvl.npcsTypes = { 1 };
        lvl.npcsMax = { 1, 1, 1, 1 };
        lvl.npcsWait = { 1000, 1000, 1000, 1000 };
        lvl.npcsWaitRnd = { 100, 100, 100, 100 };

        PushHistory("Reset úrovně Tapper", before, CaptureSnapshot());
        RefreshLevelPageUI();
        m_canvas->Refresh(false);
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        });

    auto onMedalSpin = [this](wxSpinEvent&) {
        if (m_isUpdatingUI) return;
        TapperSnapshot before = CaptureSnapshot();
        m_bronzeMedal = m_panel->SpnCtrl_BronzeMedal->GetValue();
        m_silverMedal = m_panel->SpnCtrl_SilverMedal->GetValue();
        m_goldMedal = m_panel->SpnCtrl_GoldMedal->GetValue();
        m_medalsDirty = true;
        PushHistory("Změna medailí Tapper", before, CaptureSnapshot());
        };
    m_panel->SpnCtrl_BronzeMedal->Bind(wxEVT_SPINCTRL, onMedalSpin);
    m_panel->SpnCtrl_SilverMedal->Bind(wxEVT_SPINCTRL, onMedalSpin);
    m_panel->SpnCtrl_GoldMedal->Bind(wxEVT_SPINCTRL, onMedalSpin);

    m_panel->ChC_LayerType->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) {
        if (m_isUpdatingUI) return;
        m_activeLayer = m_panel->ChC_LayerType->GetSelection();
        RefreshLayerNotebookPage();
        });

    // --- Page 1: Level layout (background, 4 table orientations, NPC wave rules) ---
    m_panel->ChC_LevelBackground->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        int curId = GetActiveLevelId();
        auto& lvls = m_canvas->GetTapperConfigMutable().levels;
        if (!lvls.count(curId)) return;

        std::string newBg = m_panel->ChC_LevelBackground->GetStringSelection().ToStdString();
        if (newBg == lvls[curId].backGfx) return;

        TapperSnapshot before = CaptureSnapshot();
        lvls[curId].backGfx = newBg;
        m_canvas->EnsureTapperBgLoaded(newBg);
        PushHistory("Změna pozadí Tapper", before, CaptureSnapshot());
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        });

    auto applyLevelFields = [this]() {
        if (m_isUpdatingUI || !m_canvas) return;
        int curId = GetActiveLevelId();
        auto& lvls = m_canvas->GetTapperConfigMutable().levels;
        if (!lvls.count(curId)) return;

        auto tbl = ParseIntCsvTap(m_panel->TxtCtrl_TableOrient->GetValue().ToStdString());
        auto nMax = ParseIntCsvTap(m_panel->TxtCtrl_NpcMax->GetValue().ToStdString());
        auto nWait = ParseIntCsvTap(m_panel->TxtCtrl_NpcWait->GetValue().ToStdString());
        auto nRnd = ParseIntCsvTap(m_panel->TxtCtrl_NpcWaitRnd->GetValue().ToStdString());
        auto nTypes = ParseIntCsvTap(m_panel->TxtCtrl_NpcTypes->GetValue().ToStdString());
        int expectedNpcTypes = m_panel->SpnCtrl_NpcNumType->GetValue();

        // Validate fixed 4-table arrays and exact NPC type count
        if (tbl.size() != 4) {
            wxMessageBox(L"Pozice stolů (tl_tables) musí obsahovat přesně 4 hodnoty (0 nebo 1), např. 0,1,0,1!", L"Neplatný formát", wxOK | wxICON_WARNING);
            RefreshLevelPageUI();
            return;
        }
        for (int& v : tbl) v = (v != 0) ? 1 : 0;

        if ((int)nTypes.size() != expectedNpcTypes) {
            wxMessageBox(wxString::Format(L"Typy NPC (tl_npcs_types) musí obsahovat přesně %d hodnot (dle Počet typů NPC)!", expectedNpcTypes), L"Neplatný formát", wxOK | wxICON_WARNING);
            RefreshLevelPageUI();
            return;
        }

        if (nMax.size() != 4 || nWait.size() != 4 || nRnd.size() != 4) {
            wxMessageBox(L"Pole Maximum NPC, Vyčkání a Náhodnost vyčkání musí mít přesně 4 hodnoty (pro každý ze 4 stolů)!", L"Neplatný formát", wxOK | wxICON_WARNING);
            RefreshLevelPageUI();
            return;
        }

        TapperSnapshot before = CaptureSnapshot();
        auto& lvl = lvls[curId];
        lvl.tables = tbl;
        lvl.npcsTypesNum = expectedNpcTypes;
        lvl.npcsTypes = nTypes;
        lvl.npcsMax = nMax;
        lvl.npcsWait = nWait;
        lvl.npcsWaitRnd = nRnd;

        PushHistory("Úprava parametrů úrovně Tapper", before, CaptureSnapshot());
        m_canvas->Refresh(false);
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        };

    auto bindLvlTxt = [&](wxTextCtrl* c) {
        if (!c) return;
        if (c->HasFlag(wxTE_PROCESS_ENTER)) c->Bind(wxEVT_TEXT_ENTER, [applyLevelFields](wxCommandEvent&) { applyLevelFields(); });
        c->Bind(wxEVT_KILL_FOCUS, [applyLevelFields](wxFocusEvent& e) { applyLevelFields(); e.Skip(); });
        };

    bindLvlTxt(m_panel->TxtCtrl_TableOrient);
    bindLvlTxt(m_panel->TxtCtrl_NpcTypes);
    bindLvlTxt(m_panel->TxtCtrl_NpcMax);
    bindLvlTxt(m_panel->TxtCtrl_NpcWait);
    bindLvlTxt(m_panel->TxtCtrl_NpcWaitRnd);

    m_panel->SpnCtrl_NpcNumType->Bind(wxEVT_SPINCTRL, [this](wxSpinEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        int curId = GetActiveLevelId();
        auto& lvls = m_canvas->GetTapperConfigMutable().levels;
        if (!lvls.count(curId)) return;

        int newCount = std::max(1, m_panel->SpnCtrl_NpcNumType->GetValue());
        TapperSnapshot before = CaptureSnapshot();
        auto& lvl = lvls[curId];
        lvl.npcsTypesNum = newCount;
        while ((int)lvl.npcsTypes.size() < newCount) lvl.npcsTypes.push_back(1);
        if ((int)lvl.npcsTypes.size() > newCount) lvl.npcsTypes.resize(newCount);

        PushHistory("Změna počtu typů NPC Tapper", before, CaptureSnapshot());
        RefreshLevelPageUI();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        });

    // --- Page 2: NPC definitions ([npc_X]) ---
    m_panel->ChC_NpcSelect->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) {
        if (m_isUpdatingUI) return;
        int sel = m_panel->ChC_NpcSelect->GetSelection();
        if (sel >= 0 && sel < (int)m_npcIds.size()) {
            m_selectedNpcId = m_npcIds[sel];
            RefreshNpcPageUI();
        }
        });

    auto applyNpcFields = [this]() {
        if (m_isUpdatingUI || !m_canvas) return;
        auto& npcs = m_canvas->GetTapperConfigMutable().npcs;
        if (!npcs.count(m_selectedNpcId)) return;

        TapperSnapshot before = CaptureSnapshot();
        auto& npc = npcs[m_selectedNpcId];
        if (m_panel->ChC_NpcGFX->GetSelection() != wxNOT_FOUND) npc.gfxFile = m_panel->ChC_NpcGFX->GetStringSelection().ToStdString();
        npc.tint = WxColourToTint(m_panel->ClrP_NpcTint->GetColour());
        npc.speed = m_panel->SpnCtrl_NpcSpeed->GetValue();

        PushHistory("Úprava NPC Tapper", before, CaptureSnapshot());
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        };

    m_panel->ChC_NpcGFX->Bind(wxEVT_CHOICE, [applyNpcFields](wxCommandEvent&) { applyNpcFields(); });
    m_panel->ClrP_NpcTint->Bind(wxEVT_COLOURPICKER_CHANGED, [applyNpcFields](wxColourPickerEvent&) { applyNpcFields(); });
    m_panel->SpnCtrl_NpcSpeed->Bind(wxEVT_SPINCTRL, [applyNpcFields](wxSpinEvent&) { applyNpcFields(); });

    // --- Embedded PropertyGrid ([general]) ---
    m_panel->PG_FilesAndProperties->Bind(wxEVT_PG_CHANGED, [this](wxPropertyGridEvent& e) {
        if (m_isUpdatingUI || !m_canvas) return;
        wxPGProperty* prop = e.GetProperty();
        if (!prop) return;
        if (prop->GetName() == "startlevel") {
            TapperSnapshot before = CaptureSnapshot();
            m_canvas->GetTapperConfigMutable().startLevel = prop->GetValue().GetInteger();
            PushHistory("Změna startlevel Tapper", before, CaptureSnapshot());
        }
        });
}

// ============================================================================
// UI Refresh, Save & Revert
// ============================================================================

void TapperEditor::RefreshAllUI() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;

    std::string relPath = TapperEncoder::ResolveValidatedRelativePath(
        m_canvas->GetTapperConfig(), m_projectManager->GetCurrentProject().projectRoot / "Edit");
    m_panel->Txt_ActiveFileTitle->SetLabel(wxString::Format(L"Aktivní soubor: %s", std::filesystem::path(relPath).filename().string()));

    m_panel->SpnCtrl_BronzeMedal->SetValue(m_bronzeMedal);
    m_panel->SpnCtrl_SilverMedal->SetValue(m_silverMedal);
    m_panel->SpnCtrl_GoldMedal->SetValue(m_goldMedal);

    m_panel->ChC_LevelBackground->Clear();
    m_panel->ChC_NpcGFX->Clear();
    for (const auto& g : m_availableGfx) {
        m_panel->ChC_LevelBackground->Append(g);
        m_panel->ChC_NpcGFX->Append(g);
    }

    m_isUpdatingUI = false;
    RefreshLevelDropdown();
    RefreshNpcDropdown();
    RefreshLayerNotebookPage();
    RefreshLevelPageUI();
    RefreshNpcPageUI();
    RefreshGeneralPropertyGrid();
}

void TapperEditor::RefreshLevelDropdown() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;
    m_panel->ChC_LevelSelect->Clear();
    int activeId = GetActiveLevelId(), selIdx = 0, idx = 0;
    for (const auto& [id, lvl] : m_canvas->GetTapperConfig().levels) {
        m_panel->ChC_LevelSelect->Append(wxString::Format(L"Úroveň %d", id));
        if (id == activeId) selIdx = idx;
        idx++;
    }
    if (m_panel->ChC_LevelSelect->GetCount() > 0) m_panel->ChC_LevelSelect->SetSelection(selIdx);
    m_isUpdatingUI = false;
}

void TapperEditor::RefreshNpcDropdown() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;
    m_npcIds.clear();
    m_panel->ChC_NpcSelect->Clear();

    int selIdx = 0, idx = 0;
    for (const auto& [id, npc] : m_canvas->GetTapperConfig().npcs) {
        m_npcIds.push_back(id);
        std::string stem = std::filesystem::path(npc.gfxFile).stem().string();
        if (!stem.empty()) stem[0] = (char)std::toupper((unsigned char)stem[0]);
        m_panel->ChC_NpcSelect->Append(wxString::Format(L"NPC %d (%s)", id, stem));
        if (id == m_selectedNpcId) selIdx = idx;
        idx++;
    }
    if (!m_npcIds.empty()) {
        m_selectedNpcId = m_npcIds[selIdx];
        m_panel->ChC_NpcSelect->SetSelection(selIdx);
    }
    m_isUpdatingUI = false;
}

void TapperEditor::RefreshLayerNotebookPage() {
    if (!m_panel) return;
    m_isUpdatingUI = true;
    m_panel->ChC_LayerType->SetSelection(std::clamp(m_activeLayer, 0, 1));
    m_panel->SB_ToolsNotebook->SetSelection(std::clamp(m_activeLayer, 0, 1));
    m_panel->Layout();
    if (m_toolsContainer) { m_toolsContainer->Layout(); m_toolsContainer->FitInside(); }
    m_isUpdatingUI = false;
}

void TapperEditor::RefreshLevelPageUI() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;

    const auto& lvls = m_canvas->GetTapperConfig().levels;
    int curId = GetActiveLevelId();
    if (lvls.count(curId)) {
        const auto& lvl = lvls.at(curId);
        int bgIdx = m_panel->ChC_LevelBackground->FindString(lvl.backGfx);
        if (bgIdx != wxNOT_FOUND) m_panel->ChC_LevelBackground->SetSelection(bgIdx);

        m_panel->TxtCtrl_TableOrient->SetValue(JoinIntCsvTap(lvl.tables));
        m_panel->SpnCtrl_NpcNumType->SetValue(lvl.npcsTypesNum);
        m_panel->TxtCtrl_NpcTypes->SetValue(JoinIntCsvTap(lvl.npcsTypes));
        m_panel->TxtCtrl_NpcMax->SetValue(JoinIntCsvTap(lvl.npcsMax));
        m_panel->TxtCtrl_NpcWait->SetValue(JoinIntCsvTap(lvl.npcsWait));
        m_panel->TxtCtrl_NpcWaitRnd->SetValue(JoinIntCsvTap(lvl.npcsWaitRnd));
    }
    m_isUpdatingUI = false;
}

void TapperEditor::RefreshNpcPageUI() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;

    const auto& npcs = m_canvas->GetTapperConfig().npcs;
    if (npcs.count(m_selectedNpcId)) {
        const auto& npc = npcs.at(m_selectedNpcId);
        int gfxIdx = m_panel->ChC_NpcGFX->FindString(npc.gfxFile);
        if (gfxIdx != wxNOT_FOUND) m_panel->ChC_NpcGFX->SetSelection(gfxIdx);
        m_panel->ClrP_NpcTint->SetColour(TintToWxColour(npc.tint));
        m_panel->SpnCtrl_NpcSpeed->SetValue(npc.speed);
    }
    m_isUpdatingUI = false;
}

void TapperEditor::RefreshGeneralPropertyGrid() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;
    wxPropertyGrid* pg = m_panel->PG_FilesAndProperties;
    pg->Clear();

    const auto& cfg = m_canvas->GetTapperConfig();
    wxPGProperty* catGen = pg->Append(new wxPropertyCategory(L"Sekce [general]", "tap_cat_gen"));
    pg->AppendIn(catGen, new wxIntProperty("numlevels", "numlevels", (int)cfg.levels.size()))->Enable(false);
    pg->AppendIn(catGen, new wxIntProperty("startlevel", "startlevel", cfg.startLevel));
    pg->AppendIn(catGen, new wxIntProperty("numnpcs", "numnpcs", (int)cfg.npcs.size()))->Enable(false);
    m_isUpdatingUI = false;
}

bool TapperEditor::SilentSave() {
    if (!m_projectManager || !m_canvas) return false;
    std::filesystem::path editRoot = m_projectManager->GetCurrentProject().projectRoot / "Edit";
    std::string relPath = TapperEncoder::ResolveValidatedRelativePath(m_canvas->GetTapperConfig(), editRoot);
    std::filesystem::path targetEditedPath = m_projectManager->GetEditedFilePath(relPath);

    if (TapperEncoder::Encode(m_canvas->GetTapperConfig(), targetEditedPath)) {
        std::ifstream in(targetEditedPath, std::ios::binary);
        std::ostringstream ss; ss << in.rdbuf();
        m_projectManager->SaveIniModification(relPath, ss.str());

        if (m_medalsDirty) { SaveMedalsToCdromekIni(); m_medalsDirty = false; }
        m_isDirty = false;
        UpdateTitleDirtyState();
        return true;
    }
    return false;
}

bool TapperEditor::Save() {
    if (!m_isDirty) { wxMessageBox(L"Nejsou k dispozici žádné neuložené změny.", L"Info", wxOK | wxICON_INFORMATION); return true; }
    if (SilentSave()) {
        if (m_statusBar) m_statusBar->SetStatusText(L"Minihra Tapper uložena do Edited a DB.");
        wxMessageBox(L"Změny v minihře Tapper byly úspěšně uloženy!", L"Uloženo", wxOK | wxICON_INFORMATION);
        return true;
    }
    return false;
}

void TapperEditor::RevertChanges() {
    if (!m_projectManager || !m_canvas) return;
    if (wxMessageBox(L"Obnovit původní INI soubor minihry Tapper a zahodit úpravy?", L"Obnovit", wxYES_NO | wxICON_WARNING) != wxYES) return;

    std::filesystem::path editRoot = m_projectManager->GetCurrentProject().projectRoot / "Edit";
    std::string relPath = TapperEncoder::ResolveValidatedRelativePath(m_canvas->GetTapperConfig(), editRoot);
    m_projectManager->ClearIniModifications(relPath);
    std::filesystem::path editedPath = m_projectManager->GetEditedFilePath(relPath);
    if (std::filesystem::exists(editedPath)) { std::error_code ec; std::filesystem::remove(editedPath, ec); }

    GlobalHistory::GetInstance().ClearHistory();
    m_canvas->SetSelectedMazeIndex(m_canvas->GetSelectedMazeIndex());
    m_isDirty = false;
    m_medalsDirty = false;
    UpdateTitleDirtyState();
    LoadMedalsFromCdromekIni();
    ScanAvailableTapperGfx();
    RefreshAllUI();
    if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
}
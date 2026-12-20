#include "QuickmaniaEditor.h"
#include "QuickmaniaEncoder.h"
#include "RomCanvas.h"
#include "ProjectManager.h"
#include "GlobalHistory.h"
#include <wx/msgdlg.h>
#include <fstream>
#include <sstream>
#include <algorithm>

// Undo/redo command wrapping full QuickmaniaEditor state snapshots (config, active level, medals).
class QuickmaniaEditCommand : public ICommand {
private:
    std::string m_desc;
    std::function<void()> m_undo;
    std::function<void()> m_redo;
public:
    QuickmaniaEditCommand(std::string desc, std::function<void()> undo, std::function<void()> redo)
        : m_desc(std::move(desc)), m_undo(std::move(undo)), m_redo(std::move(redo)) {}
    void Execute() override { if (m_redo) m_redo(); }
    void Undo() override { if (m_undo) m_undo(); }
    std::string GetModuleName() const override { return "ROM Editor"; }
    std::string GetDescription() const override { return m_desc; }
};

static void ToLowerQm(std::string& s) {
    std::transform(s.begin(), s.end(), s.begin(),
        [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
}

// CSV parsing and serialization helpers for parallel enemy/bonus arrays (snekanis, snekweigh, etc.).
static std::vector<int> ParseIntCsvQm(const std::string& s) {
    std::vector<int> out;
    std::stringstream ss(s);
    std::string item;
    while (std::getline(ss, item, ',')) {
        try { out.push_back(std::stoi(item)); }
        catch (...) {}
    }
    return out;
}

static std::vector<std::string> ParseStrCsvQm(const std::string& s) {
    std::vector<std::string> out;
    std::stringstream ss(s);
    std::string item;
    while (std::getline(ss, item, ',')) {
        size_t f = item.find_first_not_of(" \t");
        if (f != std::string::npos) {
            out.push_back(item.substr(f, item.find_last_not_of(" \t") - f + 1));
        }
    }
    return out;
}

static std::string JoinIntCsvQm(const std::vector<int>& v) {
    std::ostringstream ss;
    for (size_t i = 0; i < v.size(); ++i) {
        if (i > 0) ss << ",";
        ss << v[i];
    }
    return ss.str();
}

static std::string JoinStrCsvQm(const std::vector<std::string>& v) {
    std::ostringstream ss;
    for (size_t i = 0; i < v.size(); ++i) {
        if (i > 0) ss << ",";
        ss << v[i];
    }
    return ss.str();
}

// ============================================================================
// Construction & Active Level Accessors
// ============================================================================

QuickmaniaEditor::QuickmaniaEditor(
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
        m_panel = new P_MiniGameQuickmaniaPanel(m_toolsContainer);
        // Expand SpinCtrl ranges so large timing/score values from quickmania.ini (e.g. showmin=1000) aren't clamped
        m_panel->SpnCtrl_LevelShowMin->SetRange(0, 10000);
        m_panel->SpnCtrl_ShowRnd->SetRange(0, 10000);
        m_panel->SpnCtrl_MaxSneks->SetRange(1, 50);
        m_panel->SpnCtrl_Snails->SetRange(1, 999);
        m_panel->SpnCtrl_BonusMin->SetRange(0, 10000);
        m_panel->SpnCtrl_BonusShowRnd->SetRange(0, 10000);
        m_panel->SpnCtrl_ExtraTime->SetRange(0, 999);
        m_panel->SpnCtrl_QBonus->SetRange(0, 99999);
        m_panel->SpnCtrl_LevelBonus->SetRange(0, 99999);
        m_panel->SpnCtrl_TimeBonus->SetRange(0, 9999);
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

QuickmaniaEditor::~QuickmaniaEditor() {}

int QuickmaniaEditor::GetActiveLevelId() const {
    return m_canvas ? m_canvas->GetQuickmaniaSelectedLevel() : 1;
}

void QuickmaniaEditor::SetActiveLevelId(int lvl) {
    if (!m_canvas) return;
    m_canvas->SetQuickmaniaSelectedLevel(lvl);
    m_canvas->Refresh(false);
}

// ============================================================================
// Snapshot, History & Master INI Medals
// ============================================================================

QuickmaniaEditor::QuickmaniaSnapshot QuickmaniaEditor::CaptureSnapshot() const {
    QuickmaniaSnapshot snap;
    if (m_canvas) {
        snap.cfg = m_canvas->GetQuickmaniaConfig();
        snap.selectedLevel = GetActiveLevelId();
    }
    snap.bronzeMedal = m_bronzeMedal;
    snap.silverMedal = m_silverMedal;
    snap.goldMedal = m_goldMedal;
    return snap;
}

void QuickmaniaEditor::ApplySnapshot(const QuickmaniaSnapshot& snap) {
    if (!m_canvas) return;
    m_canvas->GetQuickmaniaConfigMutable() = snap.cfg;
    m_canvas->SetQuickmaniaSelectedLevel(snap.selectedLevel);
    m_bronzeMedal = snap.bronzeMedal;
    m_silverMedal = snap.silverMedal;
    m_goldMedal = snap.goldMedal;
    MarkDirty();
    RefreshAllUI();
    if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
}

void QuickmaniaEditor::PushHistory(const std::string& desc, const QuickmaniaSnapshot& before, const QuickmaniaSnapshot& after) {
    MarkDirty();
    GlobalHistory::GetInstance().AddCommand(std::make_shared<QuickmaniaEditCommand>(
        desc,
        [this, before]() { ApplySnapshot(before); },
        [this, after]() { ApplySnapshot(after); }
    ));
}

void QuickmaniaEditor::MarkDirty() {
    m_isDirty = true;
    UpdateTitleDirtyState();
}

void QuickmaniaEditor::UpdateTitleDirtyState() {
    if (!m_editorTitle) return;
    wxString label = m_editorTitle->GetLabel();
    if (m_isDirty) {
        if (!label.EndsWith(" *")) m_editorTitle->SetLabel(label + " *");
    }
    else {
        if (label.EndsWith(" *")) m_editorTitle->SetLabel(label.Left(label.Length() - 2));
    }
}

std::string QuickmaniaEditor::ResolveMasterIniRelPath() const {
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

void QuickmaniaEditor::LoadMedalsFromCdromekIni() {
    m_bronzeMedal = 0; m_silverMedal = 0; m_goldMedal = 0;
    if (!m_canvas) return;
    const auto& meds = m_canvas->GetQuickmaniaConfig().medalsAfter;
    if (meds.size() >= 3) {
        m_bronzeMedal = meds[0];
        m_silverMedal = meds[1];
        m_goldMedal = meds[2];
    }
}

void QuickmaniaEditor::SaveMedalsToCdromekIni() {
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
    std::string medalsVal = std::to_string(m_bronzeMedal) + "," + std::to_string(m_silverMedal) + "," + std::to_string(m_goldMedal);

    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        std::string trimmed = line;
        size_t f = trimmed.find_first_not_of(" \t");
        if (f != std::string::npos) trimmed = trimmed.substr(f);

        if (!trimmed.empty() && trimmed.front() == '[' && trimmed.back() == ']') {
            curSec = trimmed.substr(1, trimmed.size() - 2);
            ToLowerQm(curSec);
            lines.push_back(line);
            continue;
        }
        if (curSec.find("banditi") == 0 || curSec.find("banditti") == 0 || curSec.find("quickmania") == 0) {
            size_t eq = trimmed.find('=');
            if (eq != std::string::npos && trimmed[0] != ';') {
                std::string k = trimmed.substr(0, eq);
                ToLowerQm(k);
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

// ============================================================================
// Edit Mode & Panel Event Bindings
// ============================================================================

void QuickmaniaEditor::EnterEditMode() {
    if (!m_canvas || !m_panel || !m_toolsContainer) return;
    // Intermission rooms ("inter") have no editable INI data
    if (!m_canvas->GetQuickmaniaConfig().isQuickmania || m_canvas->GetQuickmaniaConfig().isInter) return;

    int idx = m_canvas->GetSelectedMazeIndex();
    const auto& vars = m_canvas->GetMazeVariants();
    m_minigameName = (idx > 0 && idx < (int)vars.size()) ? vars[idx].name : "quickmania";

    m_isActive = true;
    m_activeLayer = 0;
    m_canvas->SetQuickmaniaEditMode(true);
    LoadMedalsFromCdromekIni();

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
        m_statusBar->SetStatusText(wxString::Format(L"Režim úprav Banditi / Quickmania (%s) AKTIVOVÁN.", m_minigameName));
    }
}

void QuickmaniaEditor::ExitEditMode() {
    if (!m_isActive) return;
    m_isActive = false;

    if (m_canvas) {
        m_canvas->SetQuickmaniaEditMode(false);
        m_canvas->Refresh(false);
    }
    if (m_panel) m_panel->Hide();
    if (cb_OnExitMinigameEdit) cb_OnExitMinigameEdit();
}

void QuickmaniaEditor::BindPanelEvents() {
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
            for (const auto& [id, lvl] : m_canvas->GetQuickmaniaConfig().levels) {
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
        QuickmaniaSnapshot before = CaptureSnapshot();
        auto& cfg = m_canvas->GetQuickmaniaConfigMutable();
        int newId = cfg.levels.empty() ? 1 : (cfg.levels.rbegin()->first + 1);

        QuickmaniaLevel newLvl;
        newLvl.showMin = 600;
        newLvl.showRnd = 1000;
        newLvl.snekAnis = { "snek01.ani" };
        newLvl.snekDeaths = { "snek01_smrt.ani" };
        newLvl.snekWeigh = { 5 };
        newLvl.snekKilled = { 5 };
        newLvl.snekPts = { 200 };
        newLvl.maxSneks = 2;
        newLvl.time = 120;
        newLvl.snails = 20;

        cfg.levels[newId] = newLvl;
        cfg.numLevels = (int)cfg.levels.size();
        SetActiveLevelId(newId);

        PushHistory("Přidání nové úrovně Banditi", before, CaptureSnapshot());
        RefreshAllUI();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        });

    m_panel->Btn_DuplicateLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        int curId = GetActiveLevelId();
        auto& cfg = m_canvas->GetQuickmaniaConfigMutable();
        if (!cfg.levels.count(curId)) return;

        QuickmaniaSnapshot before = CaptureSnapshot();
        int newId = cfg.levels.rbegin()->first + 1;
        cfg.levels[newId] = cfg.levels[curId];
        cfg.numLevels = (int)cfg.levels.size();
        SetActiveLevelId(newId);

        PushHistory("Duplikování úrovně Banditi", before, CaptureSnapshot());
        RefreshAllUI();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        });

    m_panel->Btn_RemoveLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        int curId = GetActiveLevelId();
        auto& cfg = m_canvas->GetQuickmaniaConfigMutable();
        if (cfg.levels.size() <= 1) {
            wxMessageBox(L"Nelze smazat poslední úroveň!", L"Upozornění", wxOK | wxICON_WARNING);
            return;
        }
        if (wxMessageBox(wxString::Format(L"Opravdu smazat úroveň %d?", curId), L"Smazat úroveň", wxYES_NO | wxICON_WARNING) != wxYES) return;

        QuickmaniaSnapshot before = CaptureSnapshot();
        cfg.levels.erase(curId);
        std::map<int, QuickmaniaLevel> reindexed;
        int idx = 1;
        for (auto& [oldId, lvl] : cfg.levels) reindexed[idx++] = lvl;
        cfg.levels = reindexed;
        cfg.numLevels = (int)cfg.levels.size();
        SetActiveLevelId(std::min(curId, cfg.numLevels));

        PushHistory("Smazání úrovně Banditi", before, CaptureSnapshot());
        RefreshAllUI();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        });

    m_panel->Btn_DeleteLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        int curId = GetActiveLevelId();
        if (wxMessageBox(wxString::Format(L"Resetovat parametry úrovně %d?", curId), L"Reset úrovně", wxYES_NO | wxICON_WARNING) != wxYES) return;

        QuickmaniaSnapshot before = CaptureSnapshot();
        auto& lvl = m_canvas->GetQuickmaniaConfigMutable().levels[curId];
        lvl.showMin = 600; lvl.showRnd = 1000;
        lvl.snekAnis = { "snek01.ani" };
        lvl.snekDeaths = { "snek01_smrt.ani" };
        lvl.snekWeigh = { 5 }; lvl.snekKilled = { 5 }; lvl.snekPts = { 200 };
        lvl.maxSneks = 1; lvl.time = 150; lvl.snails = 20;

        PushHistory("Reset úrovně Banditi", before, CaptureSnapshot());
        RefreshLevelPageUI();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        });

    auto onMedalSpin = [this](wxSpinEvent&) {
        if (m_isUpdatingUI) return;
        QuickmaniaSnapshot before = CaptureSnapshot();
        m_bronzeMedal = m_panel->SpnCtrl_BronzeMedal->GetValue();
        m_silverMedal = m_panel->SpnCtrl_SilverMedal->GetValue();
        m_goldMedal = m_panel->SpnCtrl_GoldMedal->GetValue();
        m_medalsDirty = true;
        PushHistory("Změna medailí Banditi", before, CaptureSnapshot());
        };
    m_panel->SpnCtrl_BronzeMedal->Bind(wxEVT_SPINCTRL, onMedalSpin);
    m_panel->SpnCtrl_SilverMedal->Bind(wxEVT_SPINCTRL, onMedalSpin);
    m_panel->SpnCtrl_GoldMedal->Bind(wxEVT_SPINCTRL, onMedalSpin);

    m_panel->ChC_LayerType->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) {
        if (m_isUpdatingUI) return;
        m_activeLayer = m_panel->ChC_LayerType->GetSelection();
        RefreshLayerNotebookPage();
        });

    // --- Page 1: Level spawn & enemy arrays ([levelX]) ---
    auto applyLevelFields = [this]() {
        if (m_isUpdatingUI || !m_canvas) return;
        int curId = GetActiveLevelId();
        auto& lvls = m_canvas->GetQuickmaniaConfigMutable().levels;
        if (!lvls.count(curId)) return;

        auto anis = ParseStrCsvQm(m_panel->TxtCtrl_SnekAni->GetValue().ToStdString());
        auto deaths = ParseStrCsvQm(m_panel->TxtCtrl_SnekDeathAni->GetValue().ToStdString());
        auto weigh = ParseIntCsvQm(m_panel->TxtCtrl_SnekWeight->GetValue().ToStdString());
        auto killed = ParseIntCsvQm(m_panel->TxtCtrl_SnekKilled->GetValue().ToStdString());
        auto pts = ParseIntCsvQm(m_panel->TxtCtrl_SnekPoints->GetValue().ToStdString());

        // All 5 parallel enemy arrays must have identical length
        size_t n = anis.size();
        if (n == 0 || deaths.size() != n || weigh.size() != n || killed.size() != n || pts.size() != n) {
            wxMessageBox(
                wxString::Format(L"Všechna pole nepřátel musí mít stejný počet položek!\n"
                    L"Animace: %zu | Smrt: %zu | Váhy: %zu | Zabití: %zu | Body: %zu",
                    anis.size(), deaths.size(), weigh.size(), killed.size(), pts.size()),
                L"Neplatný formát", wxOK | wxICON_WARNING);
            RefreshLevelPageUI();
            return;
        }

        QuickmaniaSnapshot before = CaptureSnapshot();
        auto& lvl = lvls[curId];
        lvl.showMin = m_panel->SpnCtrl_LevelShowMin->GetValue();
        lvl.showRnd = m_panel->SpnCtrl_ShowRnd->GetValue();
        lvl.snekAnis = anis;
        lvl.snekDeaths = deaths;
        lvl.snekWeigh = weigh;
        lvl.snekKilled = killed;
        lvl.snekPts = pts;
        lvl.maxSneks = m_panel->SpnCtrl_MaxSneks->GetValue();
        lvl.time = m_panel->SpnCtrl_Time->GetValue();
        lvl.snails = m_panel->SpnCtrl_Snails->GetValue();

        PushHistory("Úprava úrovně Banditi", before, CaptureSnapshot());
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        };

    auto bindTxt = [](wxTextCtrl* c, std::function<void()> fn) {
        if (!c) return;
        if (c->HasFlag(wxTE_PROCESS_ENTER)) c->Bind(wxEVT_TEXT_ENTER, [fn](wxCommandEvent&) { fn(); });
        c->Bind(wxEVT_KILL_FOCUS, [fn](wxFocusEvent& e) { fn(); e.Skip(); });
        };

    m_panel->SpnCtrl_LevelShowMin->Bind(wxEVT_SPINCTRL, [applyLevelFields](wxSpinEvent&) { applyLevelFields(); });
    m_panel->SpnCtrl_ShowRnd->Bind(wxEVT_SPINCTRL, [applyLevelFields](wxSpinEvent&) { applyLevelFields(); });
    m_panel->SpnCtrl_MaxSneks->Bind(wxEVT_SPINCTRL, [applyLevelFields](wxSpinEvent&) { applyLevelFields(); });
    m_panel->SpnCtrl_Time->Bind(wxEVT_SPINCTRL, [applyLevelFields](wxSpinEvent&) { applyLevelFields(); });
    m_panel->SpnCtrl_Snails->Bind(wxEVT_SPINCTRL, [applyLevelFields](wxSpinEvent&) { applyLevelFields(); });
    bindTxt(m_panel->TxtCtrl_SnekAni, applyLevelFields);
    bindTxt(m_panel->TxtCtrl_SnekDeathAni, applyLevelFields);
    bindTxt(m_panel->TxtCtrl_SnekWeight, applyLevelFields);
    bindTxt(m_panel->TxtCtrl_SnekKilled, applyLevelFields);
    bindTxt(m_panel->TxtCtrl_SnekPoints, applyLevelFields);

    // --- Page 2: Global bonus items ([bonus]) ---
    auto applyBonusFields = [this]() {
        if (m_isUpdatingUI || !m_canvas) return;

        auto anims = ParseStrCsvQm(m_panel->TxtCtrl_BonusAni->GetValue().ToStdString());
        auto weigh = ParseIntCsvQm(m_panel->TxtCtrl_BonusWeight->GetValue().ToStdString());
        auto pts = ParseIntCsvQm(m_panel->TxtCtrl_BonusPoints->GetValue().ToStdString());

        size_t n = anims.size();
        if (n == 0 || weigh.size() != n || pts.size() != n) {
            wxMessageBox(
                wxString::Format(L"Všechna pole bonusů musí mít stejný počet položek!\n"
                    L"Animace: %zu | Váhy: %zu | Body: %zu",
                    anims.size(), weigh.size(), pts.size()),
                L"Neplatný formát", wxOK | wxICON_WARNING);
            RefreshBonusPageUI();
            return;
        }

        QuickmaniaSnapshot before = CaptureSnapshot();
        auto& b = m_canvas->GetQuickmaniaConfigMutable().bonus;
        b.showMin = m_panel->SpnCtrl_BonusMin->GetValue();
        b.showRnd = m_panel->SpnCtrl_BonusShowRnd->GetValue();
        b.anims = anims;
        b.weigh = weigh;
        b.pts = pts;
        b.extratime = m_panel->SpnCtrl_ExtraTime->GetValue();

        PushHistory("Úprava bonusů Banditi", before, CaptureSnapshot());
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        };

    m_panel->SpnCtrl_BonusMin->Bind(wxEVT_SPINCTRL, [applyBonusFields](wxSpinEvent&) { applyBonusFields(); });
    m_panel->SpnCtrl_BonusShowRnd->Bind(wxEVT_SPINCTRL, [applyBonusFields](wxSpinEvent&) { applyBonusFields(); });
    m_panel->SpnCtrl_ExtraTime->Bind(wxEVT_SPINCTRL, [applyBonusFields](wxSpinEvent&) { applyBonusFields(); });
    bindTxt(m_panel->TxtCtrl_BonusAni, applyBonusFields);
    bindTxt(m_panel->TxtCtrl_BonusWeight, applyBonusFields);
    bindTxt(m_panel->TxtCtrl_BonusPoints, applyBonusFields);

    // --- Page 3: Global scoring ([points]) ---
    auto applyPointsFields = [this]() {
        if (m_isUpdatingUI || !m_canvas) return;
        QuickmaniaSnapshot before = CaptureSnapshot();
        auto& p = m_canvas->GetQuickmaniaConfigMutable().points;
        p.qbonus = m_panel->SpnCtrl_QBonus->GetValue();
        p.level = m_panel->SpnCtrl_LevelBonus->GetValue();
        p.time = m_panel->SpnCtrl_TimeBonus->GetValue();

        PushHistory("Úprava bodování Banditi", before, CaptureSnapshot());
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        };

    m_panel->SpnCtrl_QBonus->Bind(wxEVT_SPINCTRL, [applyPointsFields](wxSpinEvent&) { applyPointsFields(); });
    m_panel->SpnCtrl_LevelBonus->Bind(wxEVT_SPINCTRL, [applyPointsFields](wxSpinEvent&) { applyPointsFields(); });
    m_panel->SpnCtrl_TimeBonus->Bind(wxEVT_SPINCTRL, [applyPointsFields](wxSpinEvent&) { applyPointsFields(); });
}

// ============================================================================
// UI Refresh, Save & Revert
// ============================================================================

void QuickmaniaEditor::RefreshAllUI() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;

    std::string relPath = QuickmaniaEncoder::ResolveValidatedRelativePath(
        m_canvas->GetQuickmaniaConfig(), m_projectManager->GetCurrentProject().projectRoot / "Edit");
    m_panel->Txt_ActiveFileTitle->SetLabel(wxString::Format(L"Aktivní soubor: %s", std::filesystem::path(relPath).filename().string()));

    m_panel->SpnCtrl_BronzeMedal->SetValue(m_bronzeMedal);
    m_panel->SpnCtrl_SilverMedal->SetValue(m_silverMedal);
    m_panel->SpnCtrl_GoldMedal->SetValue(m_goldMedal);

    m_isUpdatingUI = false;
    RefreshLevelDropdown();
    RefreshLayerNotebookPage();
    RefreshLevelPageUI();
    RefreshBonusPageUI();
    RefreshPointsPageUI();
    RefreshGlobalPropertyGrid();
}

void QuickmaniaEditor::RefreshLevelDropdown() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;
    m_panel->ChC_LevelSelect->Clear();
    int activeId = GetActiveLevelId(), selIdx = 0, idx = 0;
    for (const auto& [id, lvl] : m_canvas->GetQuickmaniaConfig().levels) {
        m_panel->ChC_LevelSelect->Append(wxString::Format(L"Úroveň %d", id));
        if (id == activeId) selIdx = idx;
        idx++;
    }
    if (m_panel->ChC_LevelSelect->GetCount() > 0) m_panel->ChC_LevelSelect->SetSelection(selIdx);
    m_isUpdatingUI = false;
}

void QuickmaniaEditor::RefreshLayerNotebookPage() {
    if (!m_panel) return;
    m_isUpdatingUI = true;
    m_panel->ChC_LayerType->SetSelection(std::clamp(m_activeLayer, 0, 2));
    m_panel->SB_ToolsNotebook->SetSelection(std::clamp(m_activeLayer, 0, 2));
    m_panel->Layout();
    if (m_toolsContainer) { m_toolsContainer->Layout(); m_toolsContainer->FitInside(); }
    m_isUpdatingUI = false;
}

void QuickmaniaEditor::RefreshLevelPageUI() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;
    const auto& lvls = m_canvas->GetQuickmaniaConfig().levels;
    int curId = GetActiveLevelId();
    if (lvls.count(curId)) {
        const auto& lvl = lvls.at(curId);
        m_panel->SpnCtrl_LevelShowMin->SetValue(lvl.showMin);
        m_panel->SpnCtrl_ShowRnd->SetValue(lvl.showRnd);
        m_panel->TxtCtrl_SnekAni->SetValue(JoinStrCsvQm(lvl.snekAnis));
        m_panel->TxtCtrl_SnekDeathAni->SetValue(JoinStrCsvQm(lvl.snekDeaths));
        m_panel->TxtCtrl_SnekWeight->SetValue(JoinIntCsvQm(lvl.snekWeigh));
        m_panel->TxtCtrl_SnekKilled->SetValue(JoinIntCsvQm(lvl.snekKilled));
        m_panel->TxtCtrl_SnekPoints->SetValue(JoinIntCsvQm(lvl.snekPts));
        m_panel->SpnCtrl_MaxSneks->SetValue(lvl.maxSneks);
        m_panel->SpnCtrl_Time->SetValue(lvl.time);
        m_panel->SpnCtrl_Snails->SetValue(lvl.snails);
    }
    m_isUpdatingUI = false;
}

void QuickmaniaEditor::RefreshBonusPageUI() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;
    const auto& b = m_canvas->GetQuickmaniaConfig().bonus;
    m_panel->SpnCtrl_BonusMin->SetValue(b.showMin);
    m_panel->SpnCtrl_BonusShowRnd->SetValue(b.showRnd);
    m_panel->TxtCtrl_BonusAni->SetValue(JoinStrCsvQm(b.anims));
    m_panel->TxtCtrl_BonusWeight->SetValue(JoinIntCsvQm(b.weigh));
    m_panel->TxtCtrl_BonusPoints->SetValue(JoinIntCsvQm(b.pts));
    m_panel->SpnCtrl_ExtraTime->SetValue(b.extratime);
    m_isUpdatingUI = false;
}

void QuickmaniaEditor::RefreshPointsPageUI() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;
    const auto& p = m_canvas->GetQuickmaniaConfig().points;
    m_panel->SpnCtrl_QBonus->SetValue(p.qbonus);
    m_panel->SpnCtrl_LevelBonus->SetValue(p.level);
    m_panel->SpnCtrl_TimeBonus->SetValue(p.time);
    m_isUpdatingUI = false;
}

void QuickmaniaEditor::RefreshGlobalPropertyGrid() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;
    wxPropertyGrid* pg = m_panel->PG_FilesAndProperties;
    pg->Clear();

    const auto& cfg = m_canvas->GetQuickmaniaConfig();
    wxPGProperty* catGlob = pg->Append(new wxPropertyCategory(L"Sekce [global]", "qm_cat_glob"));
    pg->AppendIn(catGlob, new wxIntProperty("levels", "levels", (int)cfg.levels.size()))->Enable(false);
    pg->AppendIn(catGlob, new wxIntProperty("hiscore", "hiscore", cfg.hiScore))->Enable(false);
    m_isUpdatingUI = false;
}

bool QuickmaniaEditor::SilentSave() {
    if (!m_projectManager || !m_canvas) return false;
    std::filesystem::path editRoot = m_projectManager->GetCurrentProject().projectRoot / "Edit";
    std::string relPath = QuickmaniaEncoder::ResolveValidatedRelativePath(m_canvas->GetQuickmaniaConfig(), editRoot);
    std::filesystem::path targetEditedPath = m_projectManager->GetEditedFilePath(relPath);

    if (QuickmaniaEncoder::Encode(m_canvas->GetQuickmaniaConfig(), targetEditedPath)) {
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

bool QuickmaniaEditor::Save() {
    if (!m_isDirty) { wxMessageBox(L"Nejsou k dispozici žádné neuložené změny.", L"Info", wxOK | wxICON_INFORMATION); return true; }
    if (SilentSave()) {
        if (m_statusBar) m_statusBar->SetStatusText(L"Minihra Banditi (Quickmania) uložena do Edited a DB.");
        wxMessageBox(L"Změny v minihře Banditi (Quickmania) byly úspěšně uloženy!", L"Uloženo", wxOK | wxICON_INFORMATION);
        return true;
    }
    return false;
}

void QuickmaniaEditor::RevertChanges() {
    if (!m_projectManager || !m_canvas) return;
    if (wxMessageBox(L"Obnovit původní INI soubor minihry Banditi a zahodit úpravy?", L"Obnovit", wxYES_NO | wxICON_WARNING) != wxYES) return;

    std::filesystem::path editRoot = m_projectManager->GetCurrentProject().projectRoot / "Edit";
    std::string relPath = QuickmaniaEncoder::ResolveValidatedRelativePath(m_canvas->GetQuickmaniaConfig(), editRoot);
    m_projectManager->ClearIniModifications(relPath);
    std::filesystem::path editedPath = m_projectManager->GetEditedFilePath(relPath);
    if (std::filesystem::exists(editedPath)) { std::error_code ec; std::filesystem::remove(editedPath, ec); }

    GlobalHistory::GetInstance().ClearHistory();
    m_canvas->SetSelectedMazeIndex(m_canvas->GetSelectedMazeIndex());
    m_isDirty = false;
    m_medalsDirty = false;
    UpdateTitleDirtyState();
    LoadMedalsFromCdromekIni();
    RefreshAllUI();
    if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
}
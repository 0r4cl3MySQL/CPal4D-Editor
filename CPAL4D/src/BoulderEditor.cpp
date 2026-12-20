#include "BoulderEditor.h"
#include "BoulderEncoder.h"
#include "RomCanvas.h"
#include "ProjectManager.h"
#include "GlobalHistory.h"
#include <wx/msgdlg.h>
#include <wx/imaglist.h>
#include <wx/dcmemory.h>
#include <fstream>
#include <sstream>
#include <queue>
#include <algorithm>

// Undo/redo command wrapping full BoulderEditor state snapshots.
class BoulderEditCommand : public ICommand {
private:
    std::string m_desc;
    std::function<void()> m_undo;
    std::function<void()> m_redo;
public:
    BoulderEditCommand(std::string desc, std::function<void()> undo, std::function<void()> redo)
        : m_desc(std::move(desc)), m_undo(std::move(undo)), m_redo(std::move(redo)) {}
    void Execute() override { if (m_redo) m_redo(); }
    void Undo() override { if (m_undo) m_undo(); }
    std::string GetModuleName() const override { return "ROM Editor"; }
    std::string GetDescription() const override { return m_desc; }
};

static void ToLowerBld(std::string& s) {
    std::transform(s.begin(), s.end(), s.begin(),
        [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
}

BoulderEditor::BoulderEditor(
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
        m_panel = new P_MiniGameBoulderPanel(m_toolsContainer);
        if (m_panel->SpnCtrl_XSizeBrush) { m_panel->SpnCtrl_XSizeBrush->SetRange(1, 10); m_panel->SpnCtrl_XSizeBrush->SetValue(1); }
        if (m_panel->SpnCtrl_YSizeBrush) { m_panel->SpnCtrl_YSizeBrush->SetRange(1, 10); m_panel->SpnCtrl_YSizeBrush->SetValue(1); }
        if (m_panel->SpnCtrl_XPos) m_panel->SpnCtrl_XPos->SetRange(0, 31);
        if (m_panel->SpnCtrl_YPos) m_panel->SpnCtrl_YPos->SetRange(0, 23);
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

BoulderEditor::~BoulderEditor() {}

int BoulderEditor::GetActiveLevelId() const {
    return m_canvas ? m_canvas->GetBoulderSelectedLevel() : 1;
}

void BoulderEditor::SetActiveLevelId(int lvl) {
    if (!m_canvas) return;
    m_canvas->SetBoulderSelectedLevel(lvl);
    m_canvas->Refresh(false);
}

BoulderEditor::BoulderSnapshot BoulderEditor::CaptureSnapshot() const {
    BoulderSnapshot snap;
    if (m_canvas) {
        snap.cfg = m_canvas->GetBoulderConfig();
        snap.selectedLevel = GetActiveLevelId();
    }
    snap.bronzeMedal = m_bronzeMedal;
    snap.silverMedal = m_silverMedal;
    snap.goldMedal = m_goldMedal;
    return snap;
}

void BoulderEditor::ApplySnapshot(const BoulderSnapshot& snap) {
    if (!m_canvas) return;
    m_canvas->GetBoulderConfigMutable() = snap.cfg;
    m_canvas->SetBoulderSelectedLevel(snap.selectedLevel);
    m_bronzeMedal = snap.bronzeMedal;
    m_silverMedal = snap.silverMedal;
    m_goldMedal = snap.goldMedal;
    MarkDirty();
    RefreshAllUI();
    if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
    m_canvas->Refresh(false);
}

void BoulderEditor::PushHistory(const std::string& desc, const BoulderSnapshot& before, const BoulderSnapshot& after) {
    MarkDirty();
    GlobalHistory::GetInstance().AddCommand(std::make_shared<BoulderEditCommand>(
        desc,
        [this, before]() { ApplySnapshot(before); },
        [this, after]() { ApplySnapshot(after); }
    ));
}

void BoulderEditor::MarkDirty() {
    m_isDirty = true;
    UpdateTitleDirtyState();
}

void BoulderEditor::UpdateTitleDirtyState() {
    if (!m_editorTitle) return;
    wxString label = m_editorTitle->GetLabel();
    if (m_isDirty) {
        if (!label.EndsWith(" *")) m_editorTitle->SetLabel(label + " *");
    }
    else {
        if (label.EndsWith(" *")) m_editorTitle->SetLabel(label.Left(label.Length() - 2));
    }
}

std::string BoulderEditor::ResolveMasterIniRelPath() const {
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

void BoulderEditor::LoadMedalsFromCdromekIni() {
    m_bronzeMedal = 0; m_silverMedal = 0; m_goldMedal = 0;
    if (!m_projectManager) return;

    std::filesystem::path editRoot = m_projectManager->GetCurrentProject().projectRoot / "Edit";
    std::string relMaster = ResolveMasterIniRelPath();
    std::string fileName = std::filesystem::path(relMaster).filename().string();

    std::filesystem::path cdrPath = editRoot / "Edited" / fileName;
    if (!std::filesystem::exists(cdrPath)) cdrPath = editRoot / relMaster;
    if (!std::filesystem::exists(cdrPath)) cdrPath = editRoot / fileName;
    if (!std::filesystem::exists(cdrPath)) return;

    std::string targetSec = m_minigameName;
    ToLowerBld(targetSec);

    std::ifstream in(cdrPath);
    std::string line, curSec;
    while (std::getline(in, line)) {
        size_t f = line.find_first_not_of(" \t\r\n");
        if (f == std::string::npos) continue;
        std::string trimmed = line.substr(f, line.find_last_not_of(" \t\r\n") - f + 1);
        if (trimmed.empty() || trimmed[0] == ';' || trimmed.find("//") == 0) continue;
        if (trimmed.front() == '[' && trimmed.back() == ']') {
            curSec = trimmed.substr(1, trimmed.size() - 2);
            ToLowerBld(curSec);
        }
        else if (curSec == targetSec) {
            size_t eq = trimmed.find('=');
            if (eq != std::string::npos) {
                std::string k = trimmed.substr(0, eq);
                std::string v = trimmed.substr(eq + 1);
                ToLowerBld(k);
                if (k == "medalsafter") {
                    std::stringstream ss(v);
                    std::string b, s, g;
                    if (std::getline(ss, b, ',') && std::getline(ss, s, ',') && std::getline(ss, g, ',')) {
                        try { m_bronzeMedal = std::stoi(b); m_silverMedal = std::stoi(s); m_goldMedal = std::stoi(g); }
                        catch (...) {}
                    }
                    break;
                }
            }
        }
    }
}

void BoulderEditor::SaveMedalsToCdromekIni() {
    if (!m_projectManager) return;

    std::filesystem::path editRoot = m_projectManager->GetCurrentProject().projectRoot / "Edit";
    std::string relMaster = ResolveMasterIniRelPath();
    std::string fileName = std::filesystem::path(relMaster).filename().string();

    std::filesystem::path origCdr = editRoot / "Edited" / fileName;
    if (!std::filesystem::exists(origCdr)) origCdr = editRoot / relMaster;
    if (!std::filesystem::exists(origCdr)) origCdr = editRoot / fileName;
    if (!std::filesystem::exists(origCdr)) return;

    std::string targetSec = m_minigameName;
    ToLowerBld(targetSec);

    std::ifstream in(origCdr);
    std::vector<std::string> lines;
    std::string line, curSec;
    std::string medalsVal = std::to_string(m_bronzeMedal) + "," + std::to_string(m_silverMedal) + "," + std::to_string(m_goldMedal);
    bool wroteInTarget = false;
    size_t targetSecLineIdx = std::string::npos;

    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        std::string trimmed = line;
        size_t f = trimmed.find_first_not_of(" \t");
        if (f != std::string::npos) trimmed = trimmed.substr(f);

        if (!trimmed.empty() && trimmed.front() == '[' && trimmed.back() == ']') {
            curSec = trimmed.substr(1, trimmed.size() - 2);
            ToLowerBld(curSec);
            lines.push_back(line);
            if (curSec == targetSec) targetSecLineIdx = lines.size() - 1;
            continue;
        }
        if (curSec == targetSec) {
            size_t eq = trimmed.find('=');
            if (eq != std::string::npos && trimmed[0] != ';') {
                std::string k = trimmed.substr(0, eq);
                ToLowerBld(k);
                if (k == "medalsafter") {
                    lines.push_back("medalsafter=" + medalsVal);
                    wroteInTarget = true;
                    continue;
                }
            }
        }
        lines.push_back(line);
    }
    in.close();

    if (!wroteInTarget && targetSecLineIdx != std::string::npos) {
        lines.insert(lines.begin() + targetSecLineIdx + 1, "medalsafter=" + medalsVal);
    }

    std::filesystem::path targetCdr = m_projectManager->GetEditedFilePath(relMaster);
    std::ofstream out(targetCdr, std::ios::binary | std::ios::trunc);
    if (out.is_open()) {
        std::ostringstream fullContent;
        for (const auto& l : lines) { out << l << "\r\n"; fullContent << l << "\r\n"; }
        out.close();
        m_projectManager->SaveIniModification(relMaster, fullContent.str());
    }
}

void BoulderEditor::EnterEditMode() {
    if (!m_canvas || !m_panel || !m_toolsContainer) return;
    if (!m_canvas->GetBoulderConfig().isBoulder) return;

    int idx = m_canvas->GetSelectedMazeIndex();
    const auto& vars = m_canvas->GetMazeVariants();
    m_minigameName = (idx > 0 && idx < (int)vars.size()) ? vars[idx].name : "boulder";

    m_isActive = true;
    m_canvas->SetBoulderEditMode(true);
    m_canvas->SetBoulderSelectedCell(wxPoint(-1, -1));
    m_canvas->cb_OnBoulderCanvasAction = [this](int gX, int gY, float wX, float wY, bool isRight, bool isDrag) {
        HandleCanvasAction(gX, gY, wX, wY, isRight, isDrag);
        };
    m_canvas->cb_OnBoulderCanvasMouseUp = [this](int gX, int gY, float wX, float wY) {
        HandleCanvasMouseUp(gX, gY, wX, wY);
        };

    LoadMedalsFromCdromekIni();

    m_isUpdatingUI = true;
    m_panel->SpnCtrl_XSizeBrush->SetValue(1);
    m_panel->SpnCtrl_YSizeBrush->SetValue(1);
    m_canvas->SetBoulderBrushSize(1, 1);
    m_isUpdatingUI = false;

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

    SetToolMode(0);
    m_panel->Layout();
    m_toolsContainer->Layout();
    m_toolsContainer->FitInside();
    RefreshAllUI();
    PopulateContentBrowser();

    if (m_statusBar) {
        m_statusBar->SetStatusText(wxString::Format(L"Režim úprav Boulder (%s) AKTIVOVÁN.", m_minigameName));
    }
}

void BoulderEditor::ExitEditMode() {
    if (!m_isActive) return;
    m_isActive = false;
    m_hasDragSnapshot = false;

    if (m_canvas) {
        m_canvas->cb_OnBoulderCanvasAction = nullptr;
        m_canvas->cb_OnBoulderCanvasMouseUp = nullptr;
        m_canvas->SetBoulderEditMode(false);
        m_canvas->SetBoulderSelectedCell(wxPoint(-1, -1));
        m_canvas->Refresh(false);
    }
    if (m_panel) m_panel->Hide();
    if (cb_OnExitMinigameEdit) cb_OnExitMinigameEdit();
}

void BoulderEditor::BindPanelEvents() {
    if (!m_panel) return;

    m_panel->Bind(wxEVT_CHAR_HOOK, [this](wxKeyEvent& e) {
        if (m_isActive && e.GetKeyCode() == WXK_ESCAPE) { ExitEditMode(); return; }
        e.Skip();
        });

    m_panel->Btn_BackToRom->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { ExitEditMode(); });

    m_panel->ChC_LevelSelect->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        int sel = m_panel->ChC_LevelSelect->GetSelection();
        if (sel != wxNOT_FOUND) {
            int idx = 0, lvlId = 1;
            for (const auto& [id, lvl] : m_canvas->GetBoulderConfig().levels) {
                if (idx == sel) { lvlId = id; break; }
                idx++;
            }
            SetActiveLevelId(lvlId);
            RefreshAllUI();
            if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        }
        });

    m_panel->Btn_AddLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        BoulderSnapshot before = CaptureSnapshot();
        auto& cfg = m_canvas->GetBoulderConfigMutable();
        int newId = cfg.levels.empty() ? 1 : (cfg.levels.rbegin()->first + 1);

        BoulderLevelDef newLvl;
        newLvl.id = newId;
        newLvl.numDiamonds = 0;
        newLvl.time = 300000;
        newLvl.customBackGfx = (newId - 1) / 5;
        newLvl.heroPos = { 1, 1, 0 };
        for (int y = 0; y < 24; ++y) newLvl.lines[y] = std::vector<int>(32, -1);
        newLvl.lines[1][1] = 49;

        cfg.levels[newId] = newLvl;
        cfg.numLevels = (int)cfg.levels.size();
        m_canvas->SetBoulderSelectedLevel(newId);

        BoulderSnapshot after = CaptureSnapshot();
        PushHistory("Přidání nové úrovně Boulder", before, after);
        RefreshAllUI();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh(false);
        });

    m_panel->Btn_DuplicateLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        int curId = GetActiveLevelId();
        auto& cfg = m_canvas->GetBoulderConfigMutable();
        if (!cfg.levels.count(curId)) return;

        BoulderSnapshot before = CaptureSnapshot();
        int newId = cfg.levels.rbegin()->first + 1;
        BoulderLevelDef copyLvl = cfg.levels[curId];
        copyLvl.id = newId;
        cfg.levels[newId] = copyLvl;
        cfg.numLevels = (int)cfg.levels.size();
        m_canvas->SetBoulderSelectedLevel(newId);

        BoulderSnapshot after = CaptureSnapshot();
        PushHistory("Duplikování úrovně Boulder", before, after);
        RefreshAllUI();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh(false);
        });

    m_panel->Btn_RemoveLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        int curId = GetActiveLevelId();
        auto& cfg = m_canvas->GetBoulderConfigMutable();
        if (cfg.levels.size() <= 1) {
            wxMessageBox(L"Nelze smazat poslední úroveň!", L"Upozornění", wxOK | wxICON_WARNING);
            return;
        }
        if (wxMessageBox(wxString::Format(L"Opravdu smazat úroveň %d?", curId), L"Smazat úroveň", wxYES_NO | wxICON_WARNING) != wxYES) return;

        BoulderSnapshot before = CaptureSnapshot();
        cfg.levels.erase(curId);
        std::map<int, BoulderLevelDef> reindexed;
        int idx = 1;
        for (auto& [oldId, lvl] : cfg.levels) { lvl.id = idx; reindexed[idx++] = lvl; }
        cfg.levels = reindexed;
        cfg.numLevels = (int)cfg.levels.size();
        m_canvas->SetBoulderSelectedLevel(std::min(curId, cfg.numLevels));

        BoulderSnapshot after = CaptureSnapshot();
        PushHistory("Smazání úrovně Boulder", before, after);
        RefreshAllUI();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh(false);
        });

    m_panel->Btn_DeleteLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        int curId = GetActiveLevelId();
        if (wxMessageBox(wxString::Format(L"Vymazat celou mapu úrovně %d?", curId), L"Smazat mapu", wxYES_NO | wxICON_WARNING) != wxYES) return;

        BoulderSnapshot before = CaptureSnapshot();
        auto& lvl = m_canvas->GetBoulderConfigMutable().levels[curId];
        for (int y = 0; y < 24; ++y) lvl.lines[y].assign(32, -1);
        if (lvl.heroPos.size() >= 2) {
            int hx = std::clamp(lvl.heroPos[0], 0, 31);
            int hy = std::clamp(lvl.heroPos[1], 0, 23);
            lvl.lines[hy][hx] = 49;
        }
        RecalculateDiamonds(curId);

        BoulderSnapshot after = CaptureSnapshot();
        PushHistory("Vymazání mapy Boulder", before, after);
        RefreshAllUI();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh(false);
        });

    m_panel->SpnCtrl_TimeLimit->Bind(wxEVT_SPINCTRL, [this](wxSpinEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        BoulderSnapshot before = CaptureSnapshot();
        m_canvas->GetBoulderConfigMutable().levels[GetActiveLevelId()].time = m_panel->SpnCtrl_TimeLimit->GetValue();
        BoulderSnapshot after = CaptureSnapshot();
        PushHistory("Změna času Boulder", before, after);
        });

    m_panel->SpnCtrl_XSizeBrush->Bind(wxEVT_SPINCTRL, [this](wxSpinEvent&) {
        if (m_canvas) m_canvas->SetBoulderBrushSize(std::max(1, m_panel->SpnCtrl_XSizeBrush->GetValue()), std::max(1, m_panel->SpnCtrl_YSizeBrush->GetValue()));
        });
    m_panel->SpnCtrl_YSizeBrush->Bind(wxEVT_SPINCTRL, [this](wxSpinEvent&) {
        if (m_canvas) m_canvas->SetBoulderBrushSize(std::max(1, m_panel->SpnCtrl_XSizeBrush->GetValue()), std::max(1, m_panel->SpnCtrl_YSizeBrush->GetValue()));
        });

    m_panel->ChB_MainLayer->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent& e) {
        if (m_canvas) m_canvas->SetBoulderShowBackground(e.IsChecked());
        });
    m_panel->ChB_ShowFood->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent& e) {
        if (m_canvas) m_canvas->SetBoulderShowTiles(e.IsChecked());
        });
    m_panel->ChB_OnTopLayer->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent& e) {
        if (m_canvas) m_canvas->SetBoulderShowGrid(e.IsChecked());
        });

    auto onHeroSpin = [this](wxSpinEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        BoulderSnapshot before = CaptureSnapshot();
        MoveHeroTo(GetActiveLevelId(), m_panel->SpnCtrl_XPos->GetValue(), m_panel->SpnCtrl_YPos->GetValue());
        BoulderSnapshot after = CaptureSnapshot();
        PushHistory("Změna pozice hrdiny Boulder", before, after);
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh(false);
        };
    m_panel->SpnCtrl_XPos->Bind(wxEVT_SPINCTRL, onHeroSpin);
    m_panel->SpnCtrl_YPos->Bind(wxEVT_SPINCTRL, onHeroSpin);

    m_panel->PG_FilesAndProperties->Bind(wxEVT_PG_CHANGED, [this](wxPropertyGridEvent& e) {
        if (m_isUpdatingUI || !m_canvas) return;
        wxPGProperty* prop = e.GetProperty();
        if (!prop) return;
        wxString key = prop->GetName();

        if (key == "startlevel") {
            BoulderSnapshot before = CaptureSnapshot();
            m_canvas->GetBoulderConfigMutable().startLevel = prop->GetValue().GetInteger();
            BoulderSnapshot after = CaptureSnapshot();
            PushHistory("Změna startlevel Boulder", before, after);
        }
        else if (key == "numdiamonds") {
            BoulderSnapshot before = CaptureSnapshot();
            m_canvas->GetBoulderConfigMutable().levels[GetActiveLevelId()].numDiamonds = prop->GetValue().GetInteger();
            BoulderSnapshot after = CaptureSnapshot();
            PushHistory("Změna počtu diamantů Boulder", before, after);
        }
        else if (key == "bg_frame") {
            m_canvas->SetBoulderCustomBackGfx(prop->GetValue().GetInteger());
        }
        });
}

void BoulderEditor::RefreshAllUI() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;

    std::string relPath = BoulderEncoder::ResolveValidatedRelativePath(
        m_minigameName, m_projectManager->GetCurrentProject().projectRoot / "Edit",
        m_projectManager->GetCurrentProject().cdrIssue);
    m_panel->Txt_ActiveFileTitle->SetLabel(wxString::Format(L"Aktivní soubor: %s", std::filesystem::path(relPath).filename().string()));

    int curId = GetActiveLevelId();
    const auto& cfg = m_canvas->GetBoulderConfig();
    if (cfg.levels.count(curId)) {
        const auto& lvl = cfg.levels.at(curId);
        m_panel->SpnCtrl_TimeLimit->SetValue(lvl.time);
        m_panel->SpnCtrl_XPos->SetValue(lvl.heroPos.size() >= 1 ? lvl.heroPos[0] : 1);
        m_panel->SpnCtrl_YPos->SetValue(lvl.heroPos.size() >= 2 ? lvl.heroPos[1] : 1);
    }

    m_panel->ChB_MainLayer->SetValue(m_canvas->GetBoulderShowBackground());
    m_panel->ChB_ShowFood->SetValue(m_canvas->GetBoulderShowTiles());
    m_panel->ChB_OnTopLayer->SetValue(m_canvas->GetBoulderShowGrid());
    m_panel->TxtCtrl_Ini->SetValue(m_selectedTileId < 0 ? wxString(L"Prázdno (-1)") : wxString::Format(L"Dlaždice ID: %d", m_selectedTileId));

    m_isUpdatingUI = false;
    RefreshLevelDropdown();
    RefreshGeneralGrid();
}

void BoulderEditor::RefreshLevelDropdown() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;
    m_panel->ChC_LevelSelect->Clear();
    int activeId = GetActiveLevelId(), selIdx = 0, idx = 0;
    for (const auto& [id, lvl] : m_canvas->GetBoulderConfig().levels) {
        m_panel->ChC_LevelSelect->Append(wxString::Format(L"Úroveň %d", id));
        if (id == activeId) selIdx = idx;
        idx++;
    }
    if (m_panel->ChC_LevelSelect->GetCount() > 0) m_panel->ChC_LevelSelect->SetSelection(selIdx);
    m_isUpdatingUI = false;
}

void BoulderEditor::RefreshGeneralGrid() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;
    wxPropertyGrid* pg = m_panel->PG_FilesAndProperties;
    pg->Clear();

    const auto& cfg = m_canvas->GetBoulderConfig();
    int curId = GetActiveLevelId();

    wxPGProperty* catLvl = pg->Append(new wxPropertyCategory(L"Parametry úrovně", "bld_cat_lvl"));
    if (cfg.levels.count(curId)) {
        const auto& lvl = cfg.levels.at(curId);
        pg->AppendIn(catLvl, new wxIntProperty(L"Diamanty (numdiamonds)", "numdiamonds", lvl.numDiamonds));
        pg->AppendIn(catLvl, new wxIntProperty(L"Náhled pozadí (Frame)", "bg_frame", lvl.customBackGfx));
    }

    wxPGProperty* catGen = pg->Append(new wxPropertyCategory(L"Sekce [general]", "bld_cat_gen"));
    pg->AppendIn(catGen, new wxIntProperty("numlevels", "numlevels", (int)cfg.levels.size()))->Enable(false);
    pg->AppendIn(catGen, new wxIntProperty("startlevel", "startlevel", cfg.startLevel));
    pg->AppendIn(catGen, new wxStringProperty("levelini", "levelini", cfg.levelIniPath))->Enable(false);
    m_isUpdatingUI = false;
}

void BoulderEditor::PopulateContentBrowser() {
    if (!m_contentBrowser || !m_canvas) return;
    m_contentBrowser->DeleteAllItems();
    m_browserMeta.clear();

    const auto& bmps = m_canvas->GetBoulderTileBmps();
    wxImageList* imgList = new wxImageList(64, 64, true);
    wxColour cbBg = m_contentBrowser->GetBackgroundColour();

    for (size_t i = 0; i < bmps.size(); ++i) {
        wxBitmap bmp(64, 64, 24);
        wxMemoryDC dc(bmp);
        dc.SetBackground(wxBrush(cbBg));
        dc.Clear();
        if (bmps[i].IsOk()) {
            wxImage img = bmps[i].ConvertToImage();
            int w = img.GetWidth(), h = img.GetHeight();
            float scale = std::min(56.0f / std::max(1, w), 56.0f / std::max(1, h));
            if (scale < 1.0f) {
                w = std::max(1, (int)(w * scale));
                h = std::max(1, (int)(h * scale));
                img = img.Scale(w, h, wxIMAGE_QUALITY_HIGH);
            }
            dc.DrawBitmap(wxBitmap(img), (64 - w) / 2, (64 - h) / 2, true);
        }
        dc.SelectObject(wxNullBitmap);
        imgList->Add(bmp);
        m_browserMeta.push_back({ (int)i, wxString::Format(L"ID %zu", i) });
    }

    m_contentBrowser->AssignImageList(imgList, wxIMAGE_LIST_NORMAL);
    for (size_t i = 0; i < m_browserMeta.size(); ++i) {
        wxListItem li;
        li.SetId((long)i);
        li.SetImage((int)i);
        li.SetText(m_browserMeta[i].label);
        m_contentBrowser->InsertItem(li);
    }
}

void BoulderEditor::SelectTileInContentBrowser(int tileId) {
    if (!m_contentBrowser) return;
    m_isUpdatingUI = true;
    long sel = m_contentBrowser->GetNextItem(-1, wxLIST_NEXT_ALL, wxLIST_STATE_SELECTED);
    while (sel != -1) {
        m_contentBrowser->SetItemState(sel, 0, wxLIST_STATE_SELECTED | wxLIST_STATE_FOCUSED);
        sel = m_contentBrowser->GetNextItem(sel, wxLIST_NEXT_ALL, wxLIST_STATE_SELECTED);
    }
    for (size_t i = 0; i < m_browserMeta.size(); ++i) {
        if (m_browserMeta[i].tileId == tileId) {
            m_contentBrowser->SetItemState((long)i, wxLIST_STATE_SELECTED | wxLIST_STATE_FOCUSED, wxLIST_STATE_SELECTED | wxLIST_STATE_FOCUSED);
            m_contentBrowser->EnsureVisible((long)i);
            break;
        }
    }
    m_isUpdatingUI = false;
}

void BoulderEditor::OnContentBrowserItemSelected(long itemIndex) {
    if (itemIndex < 0 || itemIndex >= (long)m_browserMeta.size() || m_isUpdatingUI) return;
    m_selectedTileId = m_browserMeta[itemIndex].tileId;
    if (m_toolMode == 0 || m_toolMode == 6) SetToolMode(1);
    RefreshAllUI();
}

int BoulderEditor::GetCell(int levelId, int gX, int gY) const {
    if (!m_canvas || gX < 0 || gY < 0 || gX >= 32 || gY >= 24) return -1;
    const auto& lvls = m_canvas->GetBoulderConfig().levels;
    if (!lvls.count(levelId)) return -1;
    const auto& lines = lvls.at(levelId).lines;
    if (lines.count(gY) && gX < (int)lines.at(gY).size()) return lines.at(gY)[gX];
    return -1;
}

void BoulderEditor::SetCell(int levelId, int gX, int gY, int val) {
    if (!m_canvas || gX < 0 || gY < 0 || gX >= 32 || gY >= 24) return;
    auto& lines = m_canvas->GetBoulderConfigMutable().levels[levelId].lines;
    if (!lines.count(gY) || (int)lines[gY].size() < 32) lines[gY].resize(32, -1);
    lines[gY][gX] = val;
}

// Recomputes numDiamonds by counting diamond tiles (ID 25 and 26) across the 32x24 grid.
void BoulderEditor::RecalculateDiamonds(int levelId) {
    if (!m_canvas) return;
    auto& lvls = m_canvas->GetBoulderConfigMutable().levels;
    if (!lvls.count(levelId)) return;
    auto& lvl = lvls[levelId];

    int count = 0;
    for (const auto& [y, row] : lvl.lines) {
        for (int tileId : row) {
            if (tileId == 25 || tileId == 26) count++;
        }
    }
    lvl.numDiamonds = count;
}

// Moves the hero marker (tile ID 49) and updates heroPos[0..1].
void BoulderEditor::MoveHeroTo(int levelId, int newX, int newY) {
    if (!m_canvas) return;
    auto& lvls = m_canvas->GetBoulderConfigMutable().levels;
    if (!lvls.count(levelId)) return;
    auto& lvl = lvls[levelId];

    newX = std::clamp(newX, 0, 31);
    newY = std::clamp(newY, 0, 23);

    for (auto& [y, row] : lvl.lines) {
        for (int& tileId : row) {
            if (tileId == 49) tileId = -1;
        }
    }
    SetCell(levelId, newX, newY, 49);

    int dir = (lvl.heroPos.size() >= 3) ? lvl.heroPos[2] : 0;
    lvl.heroPos = { newX, newY, dir };
    RecalculateDiamonds(levelId);
}

void BoulderEditor::FloodFill(int levelId, int startX, int startY, int replacement) {
    int target = GetCell(levelId, startX, startY);
    if (target == replacement) return;
    std::queue<wxPoint> q;
    q.push(wxPoint(startX, startY));
    SetCell(levelId, startX, startY, replacement);

    const int dx[4] = { 1, -1, 0, 0 }, dy[4] = { 0, 0, 1, -1 };
    while (!q.empty()) {
        wxPoint p = q.front(); q.pop();
        for (int d = 0; d < 4; ++d) {
            int nx = p.x + dx[d], ny = p.y + dy[d];
            if (nx >= 0 && nx < 32 && ny >= 0 && ny < 24 && GetCell(levelId, nx, ny) == target) {
                SetCell(levelId, nx, ny, replacement);
                q.push(wxPoint(nx, ny));
            }
        }
    }
}

void BoulderEditor::HandleCanvasAction(int gX, int gY, float worldX, float worldY, bool isRightClick, bool isDrag) {
    (void)worldX; (void)worldY;
    if (!m_canvas || !m_isActive) return;
    int curId = GetActiveLevelId();

    if (isRightClick) {
        m_canvas->SetBoulderSelectedCell(wxPoint(-1, -1));
        m_canvas->Refresh(false);
        return;
    }
    if (gX < 0 || gY < 0 || gX >= 32 || gY >= 24) return;

    if (m_toolMode == 6) {
        if (!isDrag && !m_hasDragSnapshot) { m_dragStartSnapshot = CaptureSnapshot(); m_hasDragSnapshot = true; }
        MoveHeroTo(curId, gX, gY);
        RefreshAllUI();
        m_canvas->Refresh(false);
        return;
    }

    if (m_toolMode == 0 && !isDrag) {
        m_canvas->SetBoulderSelectedCell(wxPoint(gX, gY));
        int t = GetCell(curId, gX, gY);
        if (t >= 0) {
            m_selectedTileId = t;
            SelectTileInContentBrowser(t);
            RefreshAllUI();
        }
        m_canvas->Refresh(false);
        return;
    }

    if (m_toolMode == 5 && !isDrag) {
        int sampled = GetCell(curId, gX, gY);
        if (sampled >= 0) {
            m_selectedTileId = sampled;
            SelectTileInContentBrowser(sampled);
            RefreshAllUI();
            SetToolMode(1);
        }
        return;
    }

    if (!isDrag && !m_hasDragSnapshot) { m_dragStartSnapshot = CaptureSnapshot(); m_hasDragSnapshot = true; }

    int paintVal = (m_toolMode == 2) ? -1 : m_selectedTileId;
    if (m_toolMode == 1 || m_toolMode == 2) {
        int bw = std::max(1, m_panel->SpnCtrl_XSizeBrush->GetValue());
        int bh = std::max(1, m_panel->SpnCtrl_YSizeBrush->GetValue());
        for (int dy = 0; dy < bh; ++dy)
            for (int dx = 0; dx < bw; ++dx)
                SetCell(curId, gX + dx, gY + dy, paintVal);
        RecalculateDiamonds(curId);
        RefreshGeneralGrid();
    }
    else if (m_toolMode == 3 && !isDrag) {
        FloodFill(curId, gX, gY, paintVal);
        RecalculateDiamonds(curId);
        RefreshGeneralGrid();
    }
}

void BoulderEditor::HandleCanvasMouseUp(int gX, int gY, float worldX, float worldY) {
    (void)worldX; (void)worldY;
    if (!m_canvas || !m_isActive) return;
    int curId = GetActiveLevelId();

    if (m_toolMode == 4) {
        wxPoint start = m_canvas->GetBoulderRectStart();
        if (start.x >= 0 && start.y >= 0) {
            int x1 = std::max(0, std::min(start.x, gX)), y1 = std::max(0, std::min(start.y, gY));
            int x2 = std::min(31, std::max(start.x, gX)), y2 = std::min(23, std::max(start.y, gY));
            for (int y = y1; y <= y2; ++y)
                for (int x = x1; x <= x2; ++x)
                    SetCell(curId, x, y, m_selectedTileId);
            RecalculateDiamonds(curId);
            RefreshGeneralGrid();
        }
    }

    if (m_hasDragSnapshot) {
        m_hasDragSnapshot = false;
        BoulderSnapshot after = CaptureSnapshot();
        PushHistory("Úprava mapy Boulder", m_dragStartSnapshot, after);
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh(false);
    }
}

void BoulderEditor::SetToolMode(int mode) {
    m_toolMode = mode;
    if (m_canvas) m_canvas->SetBoulderToolMode(mode);
    if (m_panel && m_panel->SB_ToolsPage) {
        m_panel->SB_ToolsPage->SetSelection(mode == 6 ? 1 : 0);
    }
}

void BoulderEditor::ToggleGrid() {
    if (!m_canvas) return;
    bool next = !m_canvas->GetBoulderShowGrid();
    m_canvas->SetBoulderShowGrid(next);
    if (m_panel && m_panel->ChB_OnTopLayer) {
        m_isUpdatingUI = true; m_panel->ChB_OnTopLayer->SetValue(next); m_isUpdatingUI = false;
    }
}

void BoulderEditor::ToggleSnap() {
    if (m_canvas) m_canvas->SetBoulderSnapToGrid(!m_canvas->IsBoulderSnapEnabled());
}

void BoulderEditor::DeleteSelected() {
    if (!m_canvas) return;
    wxPoint sel = m_canvas->GetBoulderSelectedCell();
    if (sel.x >= 0 && sel.y >= 0) {
        int curId = GetActiveLevelId();
        BoulderSnapshot before = CaptureSnapshot();
        SetCell(curId, sel.x, sel.y, -1);
        RecalculateDiamonds(curId);
        BoulderSnapshot after = CaptureSnapshot();
        PushHistory("Smazání dlaždice Boulder", before, after);
        RefreshGeneralGrid();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh(false);
    }
}

bool BoulderEditor::SilentSave() {
    if (!m_projectManager || !m_canvas) return false;
    std::filesystem::path editRoot = m_projectManager->GetCurrentProject().projectRoot / "Edit";
    std::string relPath = BoulderEncoder::ResolveValidatedRelativePath(
        m_minigameName, editRoot, m_projectManager->GetCurrentProject().cdrIssue);
    std::filesystem::path targetEditedPath = m_projectManager->GetEditedFilePath(relPath);

    if (BoulderEncoder::Encode(m_canvas->GetBoulderConfig(), targetEditedPath)) {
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

bool BoulderEditor::Save() {
    if (!m_isDirty) { wxMessageBox(L"Nejsou k dispozici žádné neuložené změny.", L"Info", wxOK | wxICON_INFORMATION); return true; }
    if (SilentSave()) {
        if (m_statusBar) m_statusBar->SetStatusText(L"Minihra Boulder uložena do Edited a DB.");
        wxMessageBox(L"Změny v minihře Boulder byly úspěšně uloženy!", L"Uloženo", wxOK | wxICON_INFORMATION);
        return true;
    }
    return false;
}

void BoulderEditor::RevertChanges() {
    if (!m_projectManager || !m_canvas) return;
    if (wxMessageBox(L"Obnovit původní INI soubor minihry Boulder a zahodit úpravy?", L"Obnovit", wxYES_NO | wxICON_WARNING) != wxYES) return;

    std::filesystem::path editRoot = m_projectManager->GetCurrentProject().projectRoot / "Edit";
    std::string relPath = BoulderEncoder::ResolveValidatedRelativePath(
        m_minigameName, editRoot, m_projectManager->GetCurrentProject().cdrIssue);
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
    PopulateContentBrowser();
    if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
    m_canvas->Refresh(false);
}
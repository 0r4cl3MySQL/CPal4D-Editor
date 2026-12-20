#include "LocoEditor.h"
#include "LocoEncoder.h"
#include "RomCanvas.h"
#include "ProjectManager.h"
#include "GlobalHistory.h"
#include "MinigameUtils.h"
#include <wx/msgdlg.h>
#include <wx/imaglist.h>
#include <wx/dcmemory.h>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <queue>
#include <cmath>
#include <algorithm>

// Undo/redo command wrapping full LocoEditor state snapshots.
class LocoEditCommand : public ICommand {
private:
    std::string m_desc;
    std::function<void()> m_undo;
    std::function<void()> m_redo;
public:
    LocoEditCommand(std::string desc, std::function<void()> undo, std::function<void()> redo)
        : m_desc(std::move(desc)), m_undo(std::move(undo)), m_redo(std::move(redo)) {}
    void Execute() override { if (m_redo) m_redo(); }
    void Undo() override { if (m_undo) m_undo(); }
    std::string GetModuleName() const override { return "ROM Editor"; }
    std::string GetDescription() const override { return m_desc; }
};

static void ToLowerAsciiLoco(std::string& s) {
    std::transform(s.begin(), s.end(), s.begin(),
        [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
}

static wxString GetLocoTileDescription(int tileId) {
    switch (tileId) {
    case 1:  return L"01 - Zatáčka J -> V [GFX 1]";
    case 2:  return L"02 - Zatáčka S -> V [GFX 2]";
    case 3:  return L"03 - Zatáčka S -> Z [GFX 3]";
    case 4:  return L"04 - Zatáčka J -> Z [GFX 4]";
    case 5:  return L"05 - Křižovatka [GFX 5]";
    case 6:  return L"06 - Kolej svislá (S-J) [GFX 6]";
    case 7:  return L"07 - Kolej vodorovná (Z-V) [GFX 7]";
    case 8:  return L"08 - Pevný blok / Tráva [GFX 8]";
    case 9:  return L"09 - Pevný blok / Štěrk [GFX 9]";
    case 10: return L"10 - Pevný blok / Varovná zeď [GFX 10]";
    case 11: return L"11 - Pevný blok / Štěrk s trávou [GFX 11]";
    case 12: return L"12 - Dekorace / Kámen [GFX 12]";
    case 13: return L"13 - Dekorace / Cedule [GFX 13]";
    case 14: return L"14 - Dekorace / Barel [GFX 14]";
    case 15: return L"15 - Kolej konečná (Koncový blok) [GFX 15]";
    default: return wxString::Format(L"%02d - Dlaždice [GFX %d]", tileId, tileId);
    }
}

LocoEditor::LocoEditor(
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
        m_panel = new P_MiniGameLocoPanel(m_toolsContainer);
        if (m_panel->SpnCtrl_XSizeBrush) {
            m_panel->SpnCtrl_XSizeBrush->SetRange(1, 12);
            m_panel->SpnCtrl_XSizeBrush->SetValue(1);
        }
        if (m_panel->SpnCtrl_YSizeBrush) {
            m_panel->SpnCtrl_YSizeBrush->SetRange(1, 10);
            m_panel->SpnCtrl_YSizeBrush->SetValue(1);
        }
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

LocoEditor::~LocoEditor() {}

int LocoEditor::GetActiveLevelId() const {
    if (!m_canvas) return 1;
    return m_canvas->GetLocoSelectedLevel();
}

void LocoEditor::SetActiveLevelId(int lvl) {
    if (!m_canvas) return;
    m_canvas->SetLocoSelectedLevel(lvl);
    m_canvas->Refresh(false);
}

LocoEditor::LocoSnapshot LocoEditor::CaptureSnapshot() const {
    LocoSnapshot snap;
    if (m_canvas) {
        snap.cfg = m_canvas->GetLocoConfig();
        snap.selectedLevel = GetActiveLevelId();
    }
    snap.bronzeMedal = m_bronzeMedal;
    snap.silverMedal = m_silverMedal;
    snap.goldMedal = m_goldMedal;
    return snap;
}

void LocoEditor::ApplySnapshot(const LocoSnapshot& snap) {
    if (!m_canvas) return;
    m_canvas->GetLocoConfigMutable() = snap.cfg;
    m_canvas->SetLocoSelectedLevel(snap.selectedLevel);
    m_bronzeMedal = snap.bronzeMedal;
    m_silverMedal = snap.silverMedal;
    m_goldMedal = snap.goldMedal;

    MarkDirty();
    RefreshAllUI();
    if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
    m_canvas->Refresh(false);
}

void LocoEditor::PushHistory(const std::string& desc, const LocoSnapshot& before, const LocoSnapshot& after) {
    MarkDirty();
    GlobalHistory::GetInstance().AddCommand(std::make_shared<LocoEditCommand>(
        desc,
        [this, before]() { ApplySnapshot(before); },
        [this, after]() { ApplySnapshot(after); }
    ));
}

void LocoEditor::MarkDirty() {
    m_isDirty = true;
    UpdateTitleDirtyState();
}

void LocoEditor::UpdateTitleDirtyState() {
    if (!m_editorTitle) return;
    wxString label = m_editorTitle->GetLabel();
    if (m_isDirty) {
        if (!label.EndsWith(" *")) m_editorTitle->SetLabel(label + " *");
    }
    else {
        if (label.EndsWith(" *")) m_editorTitle->SetLabel(label.Left(label.Length() - 2));
    }
}

// Rebuilds the INI lineXX string representation from the 12x10 integer grid.
void LocoEditor::SyncLevelLines(int levelId) {
    if (!m_canvas || !m_canvas->GetLocoConfig().levels.count(levelId)) return;
    auto& lvl = m_canvas->GetLocoConfigMutable().levels[levelId];
    lvl.lines.clear();
    for (int r = 0; r < 10; ++r) {
        std::ostringstream oss;
        for (int c = 0; c < 12; ++c) {
            oss << std::setw(2) << std::setfill('0') << std::clamp(lvl.grid[r][c], 0, 99);
            if (c < 11) oss << ",";
        }
        lvl.lines.push_back(oss.str());
    }
}

void LocoEditor::EnterEditMode() {
    if (!m_canvas || !m_panel || !m_toolsContainer) return;
    if (!m_canvas->GetLocoConfig().isLoco) return;

    int idx = m_canvas->GetSelectedMazeIndex();
    const auto& vars = m_canvas->GetMazeVariants();
    m_minigameName = (idx > 0 && idx < (int)vars.size()) ? vars[idx].name : "loco";

    m_isActive = true;
    m_selectedTileVal = 7;
    m_canvas->SetLocoEditMode(true);
    m_canvas->SetLocoSelectedCell(wxPoint(-1, -1));
    m_canvas->cb_OnLocoCanvasAction = [this](int gX, int gY, float wX, float wY, bool isRight, bool isDrag) {
        HandleCanvasAction(gX, gY, wX, wY, isRight, isDrag);
        };
    m_canvas->cb_OnLocoCanvasMouseUp = [this](int gX, int gY, float wX, float wY) {
        HandleCanvasMouseUp(gX, gY, wX, wY);
        };

    if (m_panel->SpnCtrl_TimeLimit) m_panel->SpnCtrl_TimeLimit->SetRange(0, 9999999);
    if (m_panel->Txt_MainLayerTitle)  m_panel->Txt_MainLayerTitle->SetLabel(L"Zobrazit koleje:");
    if (m_panel->Txt_OnTopLayerTitle) m_panel->Txt_OnTopLayerTitle->SetLabel(L"Zobrazit mřížku:");

    m_panel->SpnCtrl_XSizeBrush->SetRange(1, 12);
    m_panel->SpnCtrl_YSizeBrush->SetRange(1, 10);
    m_panel->SpnCtrl_XSizeBrush->SetValue(1);
    m_panel->SpnCtrl_YSizeBrush->SetValue(1);
    m_canvas->SetLocoBrushSize(1, 1);

    LoadMedalsFromCdromekIni();

    for (auto node = m_toolsContainer->GetChildren().GetFirst(); node; node = node->GetNext()) {
        node->GetData()->Hide();
    }
    wxSizer* sizer = m_toolsContainer->GetSizer();
    if (!sizer) {
        sizer = new wxBoxSizer(wxVERTICAL);
        m_toolsContainer->SetSizer(sizer);
    }
    sizer->Clear(false);
    sizer->Add(m_panel, 1, wxEXPAND | wxALL, 0);
    m_panel->Show();

    SetToolMode(0);
    m_panel->Layout();
    m_toolsContainer->Layout();
    m_toolsContainer->FitInside();
    RefreshAllUI();
    PopulateContentBrowser();

    if (m_statusBar) {
        m_statusBar->SetStatusText(wxString::Format(L"Režim úprav minihry Vláček (%s) AKTIVOVÁN.", m_minigameName));
    }
}

void LocoEditor::ExitEditMode() {
    if (!m_isActive) return;
    m_isActive = false;
    m_hasDragSnapshot = false;

    if (m_canvas) {
        m_canvas->cb_OnLocoCanvasAction = nullptr;
        m_canvas->cb_OnLocoCanvasMouseUp = nullptr;
        m_canvas->SetLocoEditMode(false);
        m_canvas->SetLocoSelectedCell(wxPoint(-1, -1));
        m_canvas->Refresh(false);
    }
    if (m_panel) m_panel->Hide();
    if (cb_OnExitMinigameEdit) cb_OnExitMinigameEdit();
}

void LocoEditor::BindPanelEvents() {
    if (!m_panel) return;

    m_panel->Bind(wxEVT_CHAR_HOOK, [this](wxKeyEvent& e) {
        if (m_isActive && e.GetKeyCode() == WXK_ESCAPE) {
            ExitEditMode();
            return;
        }
        e.Skip();
        });

    m_panel->Btn_BackToRom->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { ExitEditMode(); });

    m_panel->ChC_LevelSelect->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        int sel = m_panel->ChC_LevelSelect->GetSelection();
        if (sel != wxNOT_FOUND) {
            int idx = 0, lvlId = 1;
            for (const auto& [id, lvl] : m_canvas->GetLocoConfig().levels) {
                if (idx == sel) { lvlId = id; break; }
                idx++;
            }
            SetActiveLevelId(lvlId);
            m_canvas->SetLocoSelectedCell(wxPoint(-1, -1));
            RefreshAllUI();
            if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        }
        });

    m_panel->Btn_AddLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        LocoSnapshot before = CaptureSnapshot();
        auto& cfg = m_canvas->GetLocoConfigMutable();

        int newId = cfg.levels.empty() ? 1 : (cfg.levels.rbegin()->first + 1);
        LocoLevel newLvl;
        newLvl.id = newId;
        newLvl.timeMs = 15000;
        for (int r = 0; r < 10; ++r) {
            for (int c = 0; c < 12; ++c) newLvl.grid[r][c] = 8;
        }
        newLvl.grid[4][3] = 0;
        newLvl.grid[4][4] = 7;
        newLvl.grid[4][5] = 7;
        newLvl.grid[4][6] = 4;
        newLvl.grid[5][6] = 6;
        newLvl.grid[6][6] = 3;
        newLvl.grid[6][5] = 7;
        newLvl.grid[6][4] = 7;
        newLvl.grid[6][3] = 2;
        newLvl.grid[5][3] = 6;

        cfg.levels[newId] = newLvl;
        SyncLevelLines(newId);
        cfg.numLevels = std::max(cfg.numLevels, newId);

        m_canvas->SetLocoSelectedLevel(newId);
        LocoSnapshot after = CaptureSnapshot();
        PushHistory("Přidání nové úrovně Loco", before, after);
        RefreshAllUI();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh(false);
        });

    m_panel->Btn_DuplicateLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        int curId = GetActiveLevelId();
        auto& cfg = m_canvas->GetLocoConfigMutable();
        if (!cfg.levels.count(curId)) return;

        LocoSnapshot before = CaptureSnapshot();
        int newId = cfg.levels.rbegin()->first + 1;
        LocoLevel copyLvl = cfg.levels[curId];
        copyLvl.id = newId;
        cfg.levels[newId] = copyLvl;
        cfg.numLevels = std::max(cfg.numLevels, newId);
        m_canvas->SetLocoSelectedLevel(newId);

        LocoSnapshot after = CaptureSnapshot();
        PushHistory("Duplikování úrovně Loco", before, after);
        RefreshAllUI();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh(false);
        });

    m_panel->Btn_RemoveLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        int curId = GetActiveLevelId();
        auto& cfg = m_canvas->GetLocoConfigMutable();
        if (cfg.levels.size() <= 1) {
            wxMessageBox(L"Nelze smazat poslední úroveň v minihře!", L"Upozornění", wxOK | wxICON_WARNING);
            return;
        }
        if (wxMessageBox(wxString::Format(L"Opravdu chcete smazat úroveň %d?", curId), L"Smazat úroveň", wxYES_NO | wxICON_WARNING) != wxYES) return;

        LocoSnapshot before = CaptureSnapshot();
        cfg.levels.erase(curId);
        std::map<int, LocoLevel> reindexed;
        int idx = 1;
        for (auto& [oldId, lvl] : cfg.levels) {
            lvl.id = idx;
            reindexed[idx++] = lvl;
        }
        cfg.levels = reindexed;
        cfg.numLevels = (int)cfg.levels.size();
        m_canvas->SetLocoSelectedLevel(std::min(curId, cfg.numLevels));

        LocoSnapshot after = CaptureSnapshot();
        PushHistory("Smazání úrovně Loco", before, after);
        RefreshAllUI();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh(false);
        });

    m_panel->Btn_DeleteLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        int curId = GetActiveLevelId();
        if (wxMessageBox(wxString::Format(L"Opravdu chcete vymazat celou mapu úrovně %d (vynulovat na 00)?", curId),
            L"Smazat mapu", wxYES_NO | wxICON_WARNING) != wxYES) return;

        LocoSnapshot before = CaptureSnapshot();
        auto& lvl = m_canvas->GetLocoConfigMutable().levels[curId];
        for (int r = 0; r < 10; ++r) {
            for (int c = 0; c < 12; ++c) lvl.grid[r][c] = 0;
        }
        SyncLevelLines(curId);
        LocoSnapshot after = CaptureSnapshot();
        PushHistory("Vymazání mapy úrovně Loco", before, after);
        RefreshAllUI();
        m_canvas->Refresh(false);
        });

    if (m_panel->SpnCtrl_TimeLimit) {
        m_panel->SpnCtrl_TimeLimit->Bind(wxEVT_SPINCTRL, [this](wxSpinEvent&) {
            if (m_isUpdatingUI || !m_canvas) return;
            int curId = GetActiveLevelId();
            int newTime = m_panel->SpnCtrl_TimeLimit->GetValue();
            LocoSnapshot before = CaptureSnapshot();
            m_canvas->GetLocoConfigMutable().levels[curId].timeMs = newTime;
            LocoSnapshot after = CaptureSnapshot();
            PushHistory("Změna času úrovně (time)", before, after);
            RefreshLevelDropdown();
            if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
            });
    }

    auto onMedalSpin = [this](wxSpinEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        LocoSnapshot before = CaptureSnapshot();
        m_bronzeMedal = m_panel->SpnCtrl_BronzeMedal->GetValue();
        m_silverMedal = m_panel->SpnCtrl_SilverMedal->GetValue();
        m_goldMedal = m_panel->SpnCtrl_GoldMedal->GetValue();
        m_canvas->GetLocoConfigMutable().medalsAfter =
            std::to_string(m_bronzeMedal) + "," + std::to_string(m_silverMedal) + "," + std::to_string(m_goldMedal);
        m_medalsDirty = true;
        LocoSnapshot after = CaptureSnapshot();
        PushHistory("Změna medailí (medalsafter)", before, after);
        };
    m_panel->SpnCtrl_BronzeMedal->Bind(wxEVT_SPINCTRL, onMedalSpin);
    m_panel->SpnCtrl_SilverMedal->Bind(wxEVT_SPINCTRL, onMedalSpin);
    m_panel->SpnCtrl_GoldMedal->Bind(wxEVT_SPINCTRL, onMedalSpin);

    m_panel->SpnCtrl_XSizeBrush->Bind(wxEVT_SPINCTRL, [this](wxSpinEvent&) {
        if (m_canvas) m_canvas->SetLocoBrushSize(std::max(1, m_panel->SpnCtrl_XSizeBrush->GetValue()), std::max(1, m_panel->SpnCtrl_YSizeBrush->GetValue()));
        });
    m_panel->SpnCtrl_YSizeBrush->Bind(wxEVT_SPINCTRL, [this](wxSpinEvent&) {
        if (m_canvas) m_canvas->SetLocoBrushSize(std::max(1, m_panel->SpnCtrl_XSizeBrush->GetValue()), std::max(1, m_panel->SpnCtrl_YSizeBrush->GetValue()));
        });

    if (m_panel->ChB_MainLayer) {
        m_panel->ChB_MainLayer->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent& e) {
            if (!m_canvas) return;
            m_canvas->SetLocoShowGround(e.IsChecked());
            m_canvas->Refresh(false);
            });
    }

    if (m_panel->ChB_OnTopLayer) {
        m_panel->ChB_OnTopLayer->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent& e) {
            if (!m_canvas) return;
            m_canvas->SetLocoShowGrid(e.IsChecked());
            m_canvas->Refresh(false);
            });
    }

    m_panel->PG_FilesAndProperties->Bind(wxEVT_PG_CHANGED, [this](wxPropertyGridEvent& e) {
        if (m_isUpdatingUI || !m_canvas) return;
        wxPGProperty* prop = e.GetProperty();
        if (!prop) return;
        std::string key = prop->GetName().ToStdString();
        std::string val = prop->GetValueAsString().ToStdString();

        if (key == "loco_off_x") { m_canvas->SetLocoOffsetX((float)prop->GetValue().GetDouble()); return; }
        if (key == "loco_off_y") { m_canvas->SetLocoOffsetY((float)prop->GetValue().GetDouble()); return; }
        if (key == "loco_tile") { m_canvas->SetLocoTileSize(prop->GetValue().GetInteger()); return; }
        if (key == "loco_id_off") { m_canvas->SetLocoIdOffset(prop->GetValue().GetInteger()); PopulateContentBrowser(); return; }

        LocoSnapshot before = CaptureSnapshot();
        auto& cfg = m_canvas->GetLocoConfigMutable();
        if (key == "startlevel") {
            try { cfg.startLevel = std::stoi(val); }
            catch (...) {}
        }
        else {
            cfg.extraParams[key] = val;
        }
        LocoSnapshot after = CaptureSnapshot();
        PushHistory("Změna vlastnosti Loco: " + key, before, after);
        m_canvas->Refresh(false);
        });
}

void LocoEditor::LoadMedalsFromCdromekIni() {
    m_bronzeMedal = 5; m_silverMedal = 10; m_goldMedal = 15;
    if (!m_projectManager) return;

    std::filesystem::path editRoot = m_projectManager->GetCurrentProject().projectRoot / "Edit";
    std::filesystem::path cdrPath = editRoot / "Edited" / "cdromek.ini";
    if (!std::filesystem::exists(cdrPath)) cdrPath = editRoot / "Exported-cdromek.res" / "cdromek.ini";
    if (!std::filesystem::exists(cdrPath)) return;

    std::ifstream in(cdrPath);
    std::string line, curSec;
    while (std::getline(in, line)) {
        size_t f = line.find_first_not_of(" \t\r\n");
        if (f == std::string::npos) continue;
        std::string trimmed = line.substr(f, line.find_last_not_of(" \t\r\n") - f + 1);
        if (trimmed.empty() || trimmed[0] == ';') continue;
        if (trimmed.front() == '[' && trimmed.back() == ']') {
            curSec = trimmed.substr(1, trimmed.size() - 2);
            ToLowerAsciiLoco(curSec);
        }
        else if (curSec.find("loco") == 0) {
            size_t eq = trimmed.find('=');
            if (eq != std::string::npos) {
                std::string k = trimmed.substr(0, eq);
                std::string v = trimmed.substr(eq + 1);
                ToLowerAsciiLoco(k);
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

void LocoEditor::SaveMedalsToCdromekIni() {
    if (!m_projectManager) return;
    std::filesystem::path editRoot = m_projectManager->GetCurrentProject().projectRoot / "Edit";

    std::filesystem::path origCdr = editRoot / "Edited" / "cdromek.ini";
    if (!std::filesystem::exists(origCdr)) origCdr = editRoot / "Exported-cdromek.res" / "cdromek.ini";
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
            ToLowerAsciiLoco(curSec);
            lines.push_back(line);
            continue;
        }

        if (curSec.find("loco") == 0) {
            size_t eq = trimmed.find('=');
            if (eq != std::string::npos && trimmed[0] != ';') {
                std::string k = trimmed.substr(0, eq);
                ToLowerAsciiLoco(k);
                if (k == "medalsafter") {
                    lines.push_back("medalsafter=" + medalsVal);
                    continue;
                }
            }
        }
        lines.push_back(line);
    }
    in.close();

    std::filesystem::path targetCdr = m_projectManager->GetEditedFilePath("Exported-cdromek.res/cdromek.ini");
    std::ofstream out(targetCdr, std::ios::binary | std::ios::trunc);
    if (out.is_open()) {
        std::ostringstream fullContent;
        for (const auto& l : lines) { out << l << "\r\n"; fullContent << l << "\r\n"; }
        out.close();
        m_projectManager->SaveIniModification("Exported-cdromek.res/cdromek.ini", fullContent.str());
    }
}

void LocoEditor::RefreshAllUI() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;

    std::string relPath = LocoEncoder::ResolveValidatedRelativePath(
        m_minigameName,
        m_projectManager->GetCurrentProject().projectRoot / "Edit",
        m_projectManager->GetCurrentProject().cdrIssue);

    m_panel->Txt_ActiveFileTitle->SetLabel(wxString::Format(L"Aktivní soubor: %s", std::filesystem::path(relPath).filename().string()));

    m_panel->SpnCtrl_BronzeMedal->SetValue(m_bronzeMedal);
    m_panel->SpnCtrl_SilverMedal->SetValue(m_silverMedal);
    m_panel->SpnCtrl_GoldMedal->SetValue(m_goldMedal);

    int curId = GetActiveLevelId();
    int timeMs = 10000;
    if (m_canvas->GetLocoConfig().levels.count(curId)) {
        timeMs = m_canvas->GetLocoConfig().levels.at(curId).timeMs;
    }
    if (m_panel->SpnCtrl_TimeLimit) m_panel->SpnCtrl_TimeLimit->SetValue(timeMs);
    if (m_panel->ChB_MainLayer)  m_panel->ChB_MainLayer->SetValue(m_canvas->GetLocoShowGround());
    if (m_panel->ChB_OnTopLayer) m_panel->ChB_OnTopLayer->SetValue(m_canvas->GetLocoShowGrid());

    m_isUpdatingUI = false;

    RefreshLevelDropdown();
    RefreshActiveTileUI();
    RefreshFilesAndPropertiesGrid();
}

void LocoEditor::RefreshLevelDropdown() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;
    m_panel->ChC_LevelSelect->Clear();

    int activeId = GetActiveLevelId(), selIdx = 0, idx = 0;
    for (const auto& [id, lvl] : m_canvas->GetLocoConfig().levels) {
        m_panel->ChC_LevelSelect->Append(wxString::Format(L"Úroveň %d (Čas: %d ms / %.1f s)", id, lvl.timeMs, lvl.timeMs / 1000.0f));
        if (id == activeId) selIdx = idx;
        idx++;
    }
    if (m_panel->ChC_LevelSelect->GetCount() > 0) m_panel->ChC_LevelSelect->SetSelection(selIdx);
    m_isUpdatingUI = false;
}

void LocoEditor::RefreshActiveTileUI() {
    if (!m_panel) return;
    m_isUpdatingUI = true;
    wxString desc = GetLocoTileDescription(m_selectedTileVal);
    if (m_panel->TxtCtrl_Ini) m_panel->TxtCtrl_Ini->SetValue(desc);
    if (m_panel->Txt_OnTopTitle) m_panel->Txt_OnTopTitle->SetLabel(wxString::Format(L"Aktivní dlaždice: %s", desc));
    m_isUpdatingUI = false;
}

void LocoEditor::RefreshFilesAndPropertiesGrid() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;
    wxPropertyGrid* pg = m_panel->PG_FilesAndProperties;
    pg->Clear();

    const auto& cfg = m_canvas->GetLocoConfig();
    wxPGProperty* catGen = pg->Append(new wxPropertyCategory(L"Sekce [general] (INI parametry)", "loco_cat_gen"));

    wxPGProperty* pNum = pg->AppendIn(catGen, new wxIntProperty("numlevels", "numlevels", cfg.numLevels));
    pg->SetPropertyReadOnly(pNum, true);
    pg->AppendIn(catGen, new wxIntProperty("startlevel", "startlevel", cfg.startLevel));

    for (const auto& [k, v] : cfg.extraParams) {
        pg->AppendIn(catGen, new wxStringProperty(k, k, v));
    }

    wxPGProperty* catGrid = pg->Append(new wxPropertyCategory(L"Kalibrace mřížky (12x10 po 50 px)", "loco_cat_grid"));
    pg->AppendIn(catGrid, new wxFloatProperty("Offset X (161)", "loco_off_x", m_canvas->GetLocoOffsetX()));
    pg->AppendIn(catGrid, new wxFloatProperty("Offset Y (20)", "loco_off_y", m_canvas->GetLocoOffsetY()));
    pg->AppendIn(catGrid, new wxIntProperty("Velikost buňky (50 px)", "loco_tile", m_canvas->GetLocoTileSize()));
    pg->AppendIn(catGrid, new wxIntProperty("Posun ID GFX", "loco_id_off", m_canvas->GetLocoIdOffset()));
    pg->Collapse(catGrid);

    m_isUpdatingUI = false;
}

void LocoEditor::PopulateContentBrowser() {
    if (!m_contentBrowser || !m_canvas) return;
    m_contentBrowser->DeleteAllItems();
    m_browserMeta.clear();

    wxImageList* imgList = new wxImageList(64, 64, true);
    const auto& bmps = m_canvas->GetLocoBmps();
    int idOff = m_canvas->GetLocoIdOffset();

    auto makeThumb = [&](int tileId) -> wxBitmap {
        const int thumbW = 64, thumbH = 64;
        wxBitmap finalBmp(thumbW, thumbH, 24);
        {
            wxMemoryDC dc(finalBmp);
            dc.SetBackground(wxBrush(wxColour(38, 38, 38)));
            dc.Clear();

            int gfxIdx = tileId + idOff;
            if (gfxIdx > 0 && gfxIdx < (int)bmps.size() && bmps[gfxIdx].IsOk() && bmps[gfxIdx].GetWidth() <= 128) {
                int bw = bmps[gfxIdx].GetWidth(), bh = bmps[gfxIdx].GetHeight();
                dc.DrawBitmap(bmps[gfxIdx], (thumbW - bw) / 2, (thumbH - bh) / 2, true);
            }
            else {
                dc.SetPen(wxPen(wxColour(120, 120, 120), 1));
                dc.SetBrush(wxBrush(wxColour(55, 55, 55)));
                dc.DrawRectangle(7, 7, 50, 50);
                dc.SetFont(wxFont(10, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD));
                dc.SetTextForeground(*wxWHITE);
                wxString num = wxString::Format("%02d", tileId);
                wxSize ts = dc.GetTextExtent(num);
                dc.DrawText(num, (thumbW - ts.GetWidth()) / 2, (thumbH - ts.GetHeight()) / 2);
            }
            dc.SelectObject(wxNullBitmap);
        }
        return finalBmp;
        };

    int countToShow = std::min(std::max(16, (int)bmps.size()), 16);

    // Populate tiles 01..15 (00 is the empty sliding slot painted via Eraser / Delete)
    for (int t = 1; t < countToShow; ++t) {
        wxString desc = GetLocoTileDescription(t);
        m_browserMeta.push_back({ t, t + idOff, desc });
        imgList->Add(makeThumb(t));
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

void LocoEditor::OnContentBrowserItemSelected(long itemIndex) {
    if (itemIndex < 0 || itemIndex >= (long)m_browserMeta.size() || m_isUpdatingUI) return;
    m_selectedTileVal = m_browserMeta[itemIndex].tileId;
    if (m_toolMode == 0 || m_toolMode == 2) SetToolMode(1);
    RefreshActiveTileUI();
}

int LocoEditor::GetLevelCell(int levelId, int gX, int gY) const {
    if (!m_canvas || gX < 0 || gX >= 12 || gY < 0 || gY >= 10) return 0;
    const auto& lvls = m_canvas->GetLocoConfig().levels;
    if (!lvls.count(levelId)) return 0;
    return lvls.at(levelId).grid[gY][gX];
}

// Writes a cell value while protecting the last remaining empty sliding slot (00).
void LocoEditor::SetLevelCell(int levelId, int gX, int gY, int val) {
    if (!m_canvas || gX < 0 || gX >= 12 || gY < 0 || gY >= 10) return;
    auto& lvl = m_canvas->GetLocoConfigMutable().levels[levelId];

    if (val > 0 && lvl.grid[gY][gX] == 0) {
        int zeroCount = 0;
        for (int r = 0; r < 10; ++r)
            for (int c = 0; c < 12; ++c)
                if (lvl.grid[r][c] == 0) zeroCount++;

        if (zeroCount <= 1) {
            wxMessageBox(
                L"Nelze zaplnit poslední prázdné posuvné místo ('00')!\n\n"
                L"V každé úrovni Vláčku musí zůstat alespoň jedno volné místo ('00'), aby hráč mohl posouvat kolejemi.",
                L"Chráněné posuvné pole (00)", wxOK | wxICON_WARNING);
            return;
        }
    }

    lvl.grid[gY][gX] = val;
    SyncLevelLines(levelId);
}

void LocoEditor::FloodFillLayer(int levelId, int startX, int startY, int replacement) {
    if (startX < 0 || startX >= 12 || startY < 0 || startY >= 10) return;
    int target = GetLevelCell(levelId, startX, startY);
    if (target == replacement) return;

    auto& lvl = m_canvas->GetLocoConfigMutable().levels[levelId];
    int zeroCount = 0;
    for (int r = 0; r < 10; ++r)
        for (int c = 0; c < 12; ++c)
            if (lvl.grid[r][c] == 0) zeroCount++;

    if (target == 0 && replacement > 0 && zeroCount <= 1) {
        wxMessageBox(
            L"Nelze vyplnit poslední prázdné posuvné místo ('00') plechovkou!\n\n"
            L"V každé úrovni musí zůstat alespoň jedno volné místo ('00').",
            L"Chráněné posuvné pole (00)", wxOK | wxICON_WARNING);
        return;
    }

    std::queue<wxPoint> q;
    q.push(wxPoint(startX, startY));
    lvl.grid[startY][startX] = replacement;
    if (target == 0 && replacement > 0) zeroCount--;

    const int dx[4] = { 1, -1, 0, 0 };
    const int dy[4] = { 0, 0, 1, -1 };
    while (!q.empty()) {
        wxPoint p = q.front();
        q.pop();
        for (int d = 0; d < 4; ++d) {
            int nx = p.x + dx[d], ny = p.y + dy[d];
            if (nx >= 0 && nx < 12 && ny >= 0 && ny < 10 && lvl.grid[ny][nx] == target) {
                if (target == 0 && replacement > 0 && zeroCount <= 1) continue;
                lvl.grid[ny][nx] = replacement;
                if (target == 0 && replacement > 0) zeroCount--;
                q.push(wxPoint(nx, ny));
            }
        }
    }
    SyncLevelLines(levelId);
}

void LocoEditor::HandleCanvasAction(int gX, int gY, float worldX, float worldY, bool isRightClick, bool isDrag) {
    (void)worldX; (void)worldY;
    if (!m_canvas || !m_isActive) return;
    int curId = GetActiveLevelId();

    if (isRightClick) {
        m_canvas->SetLocoSelectedCell(wxPoint(-1, -1));
        if (m_statusBar) m_statusBar->SetStatusText(L"Výběr zrušen.");
        m_canvas->Refresh(false);
        return;
    }

    if (gX < 0 || gX >= 12 || gY < 0 || gY >= 10) return;

    // Select tool
    if (m_toolMode == 0) {
        if (!isDrag) {
            m_canvas->SetLocoSelectedCell(wxPoint(gX, gY));
            int cellVal = GetLevelCell(curId, gX, gY);
            if (cellVal > 0) {
                m_selectedTileVal = cellVal;
                RefreshActiveTileUI();
            }

            if (m_contentBrowser) {
                m_isUpdatingUI = true;
                for (size_t i = 0; i < m_browserMeta.size(); ++i) {
                    if (cellVal > 0 && m_browserMeta[i].tileId == cellVal) {
                        m_contentBrowser->SetItemState((long)i, wxLIST_STATE_SELECTED | wxLIST_STATE_FOCUSED, wxLIST_STATE_SELECTED | wxLIST_STATE_FOCUSED);
                        m_contentBrowser->EnsureVisible((long)i);
                    }
                    else {
                        m_contentBrowser->SetItemState((long)i, 0, wxLIST_STATE_SELECTED);
                    }
                }
                m_isUpdatingUI = false;
            }
        }
        return;
    }

    // Eyedropper tool
    if (m_toolMode == 5) {
        if (!isDrag) {
            int sampled = GetLevelCell(curId, gX, gY);
            if (sampled > 0) {
                m_selectedTileVal = sampled;
                RefreshActiveTileUI();
                SetToolMode(1);

                if (m_contentBrowser) {
                    m_isUpdatingUI = true;
                    for (size_t i = 0; i < m_browserMeta.size(); ++i) {
                        if (m_browserMeta[i].tileId == sampled) {
                            m_contentBrowser->SetItemState((long)i, wxLIST_STATE_SELECTED | wxLIST_STATE_FOCUSED, wxLIST_STATE_SELECTED | wxLIST_STATE_FOCUSED);
                            m_contentBrowser->EnsureVisible((long)i);
                        }
                        else {
                            m_contentBrowser->SetItemState((long)i, 0, wxLIST_STATE_SELECTED);
                        }
                    }
                    m_isUpdatingUI = false;
                }
            }
            else {
                SetToolMode(2);
            }
        }
        return;
    }

    if (!isDrag && !m_hasDragSnapshot) {
        m_dragStartSnapshot = CaptureSnapshot();
        m_hasDragSnapshot = true;
    }

    int paintVal = (m_toolMode == 2) ? 0 : std::max(1, m_selectedTileVal);

    if (m_toolMode == 1 || m_toolMode == 2) {
        int bw = m_panel ? std::max(1, m_panel->SpnCtrl_XSizeBrush->GetValue()) : 1;
        int bh = m_panel ? std::max(1, m_panel->SpnCtrl_YSizeBrush->GetValue()) : 1;

        bool blockedAny = false;
        for (int dy = 0; dy < bh; ++dy) {
            for (int dx = 0; dx < bw; ++dx) {
                int tx = gX + dx, ty = gY + dy;
                if (tx < 0 || tx >= 12 || ty < 0 || ty >= 10) continue;

                auto& lvl = m_canvas->GetLocoConfigMutable().levels[curId];
                if (paintVal > 0 && lvl.grid[ty][tx] == 0) {
                    int zeroCount = 0;
                    for (int r = 0; r < 10; ++r)
                        for (int c = 0; c < 12; ++c)
                            if (lvl.grid[r][c] == 0) zeroCount++;

                    if (zeroCount <= 1) { blockedAny = true; continue; }
                }
                SetLevelCell(curId, tx, ty, paintVal);
            }
        }

        if (!isDrag && blockedAny) {
            wxMessageBox(
                L"Nelze zaplnit poslední prázdné posuvné místo ('00') štětcem!\n\n"
                L"V každé úrovni Vláčku musí zůstat alespoň jedno volné místo ('00').",
                L"Chráněné posuvné pole (00)", wxOK | wxICON_WARNING);
        }

        m_canvas->Refresh(false);
    }
    else if (m_toolMode == 3 && !isDrag) {
        FloodFillLayer(curId, gX, gY, paintVal);
        m_canvas->Refresh(false);
    }
}

void LocoEditor::HandleCanvasMouseUp(int gX, int gY, float worldX, float worldY) {
    (void)worldX; (void)worldY;
    if (!m_canvas || !m_isActive) return;
    int curId = GetActiveLevelId();

    if (m_toolMode == 4) {
        wxPoint start = m_canvas->GetLocoRectStart();
        if (start.x >= 0 && start.y >= 0) {
            int x1 = std::max(0, std::min(start.x, gX)), y1 = std::max(0, std::min(start.y, gY));
            int x2 = std::min(11, std::max(start.x, gX)), y2 = std::min(9, std::max(start.y, gY));
            int paintVal = std::max(1, m_selectedTileVal);

            for (int y = y1; y <= y2; ++y)
                for (int x = x1; x <= x2; ++x)
                    SetLevelCell(curId, x, y, paintVal);
        }
    }

    if (m_hasDragSnapshot) {
        m_hasDragSnapshot = false;
        LocoSnapshot after = CaptureSnapshot();
        PushHistory("Úprava v plátně Vláček (Loco)", m_dragStartSnapshot, after);
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh(false);
    }
}

void LocoEditor::SetToolMode(int mode) {
    m_toolMode = mode;
    if (m_canvas) m_canvas->SetLocoToolMode(mode);
}

void LocoEditor::ToggleGrid() {
    if (!m_canvas) return;
    bool next = !m_canvas->GetLocoShowGrid();
    m_canvas->SetLocoShowGrid(next);
    if (m_panel && m_panel->ChB_OnTopLayer) m_panel->ChB_OnTopLayer->SetValue(next);
    m_canvas->Refresh(false);
}

void LocoEditor::ToggleSnap() {
    if (m_canvas) m_canvas->SetLocoSnapToGrid(!m_canvas->IsLocoSnapEnabled());
}

void LocoEditor::DeleteSelected() {
    if (!m_canvas) return;
    int curId = GetActiveLevelId();
    wxPoint sel = m_canvas->GetLocoSelectedCell();
    if (sel.x >= 0 && sel.x < 12 && sel.y >= 0 && sel.y < 10) {
        if (GetLevelCell(curId, sel.x, sel.y) == 0) return;
        LocoSnapshot before = CaptureSnapshot();
        SetLevelCell(curId, sel.x, sel.y, 0);
        LocoSnapshot after = CaptureSnapshot();
        PushHistory("Smazání dlaždice Vláček (Loco)", before, after);
        m_canvas->Refresh(false);
    }
}

// Validates that every active level has at least one empty sliding slot (00), then encodes to Edited/ and DB.
bool LocoEditor::SilentSave() {
    if (!m_projectManager || !m_canvas) return false;

    for (const auto& [lvlId, lvl] : m_canvas->GetLocoConfig().levels) {
        if (lvlId > m_canvas->GetLocoConfig().numLevels) continue;
        int emptyCount = 0;
        for (int r = 0; r < 10; ++r)
            for (int c = 0; c < 12; ++c)
                if (lvl.grid[r][c] == 0) emptyCount++;

        if (emptyCount < 1) {
            wxMessageBox(wxString::Format(
                L"Nelze uložit ani spustit test hry!\n\n"
                L"Úroveň %d je zaplněna na 100 %% a neobsahuje žádné prázdné posuvné místo ('00')!\n"
                L"Alespoň jedno pole v mapě musí zůstat prázdné ('00'), aby hráč mohl posouvat kolejemi.",
                lvlId),
                L"Chybí prázdné posuvné místo (00)", wxOK | wxICON_ERROR);
            return false;
        }
    }

    std::filesystem::path editRoot = m_projectManager->GetCurrentProject().projectRoot / "Edit";
    std::string cdrIssue = m_projectManager->GetCurrentProject().cdrIssue;
    std::string relPath = LocoEncoder::ResolveValidatedRelativePath(m_minigameName, editRoot, cdrIssue);

    std::filesystem::path origPath = m_projectManager->GetOriginalFilePath(relPath);
    std::filesystem::path targetEditedPath = m_projectManager->GetEditedFilePath(relPath);

    if (LocoEncoder::Encode(m_canvas->GetLocoConfig(), origPath, targetEditedPath)) {
        std::ifstream in(targetEditedPath, std::ios::binary);
        std::ostringstream ss;
        ss << in.rdbuf();
        m_projectManager->SaveIniModification(relPath, ss.str());

        if (m_medalsDirty) { SaveMedalsToCdromekIni(); m_medalsDirty = false; }
        m_isDirty = false;
        UpdateTitleDirtyState();
        return true;
    }
    return false;
}

bool LocoEditor::Save() {
    if (!m_isDirty) {
        wxMessageBox(L"Nejsou k dispozici žádné neuložené změny.", L"Info", wxOK | wxICON_INFORMATION);
        return true;
    }
    if (SilentSave()) {
        if (m_statusBar) m_statusBar->SetStatusText(L"Minihra Vláček (Loco) byla úspěšně uložena do složky Edited a DB.");
        wxMessageBox(L"Změny v minihře Vláček (Loco) byly úspěšně uloženy!", L"Uloženo", wxOK | wxICON_INFORMATION);
        return true;
    }
    return false;
}

void LocoEditor::RevertChanges() {
    if (!m_projectManager || !m_canvas) return;
    if (wxMessageBox(L"Opravdu chcete obnovit původní INI soubor minihry Vláček (Loco) a zahodit všechny úpravy?",
        L"Obnovit původní soubor", wxYES_NO | wxICON_WARNING) != wxYES) return;

    std::filesystem::path editRoot = m_projectManager->GetCurrentProject().projectRoot / "Edit";
    std::string cdrIssue = m_projectManager->GetCurrentProject().cdrIssue;
    std::string relPath = LocoEncoder::ResolveValidatedRelativePath(m_minigameName, editRoot, cdrIssue);

    m_projectManager->ClearIniModifications(relPath);
    std::filesystem::path editedPath = m_projectManager->GetEditedFilePath(relPath);
    if (std::filesystem::exists(editedPath)) {
        std::error_code ec;
        std::filesystem::remove(editedPath, ec);
    }

    GlobalHistory::GetInstance().ClearHistory();
    m_canvas->SetSelectedMazeIndex(m_canvas->GetSelectedMazeIndex());

    m_isDirty = false;
    UpdateTitleDirtyState();
    RefreshAllUI();
    if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
    m_canvas->Refresh(false);
}
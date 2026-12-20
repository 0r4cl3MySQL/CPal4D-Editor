#include "ArkEditor.h"
#include "ArkEncoder.h"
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

// Undo/redo command wrapping full ArkEditor state snapshots.
class ArkEditCommand : public ICommand {
private:
    std::string m_desc;
    std::function<void()> m_undo;
    std::function<void()> m_redo;
public:
    ArkEditCommand(std::string desc, std::function<void()> undo, std::function<void()> redo)
        : m_desc(std::move(desc)), m_undo(std::move(undo)), m_redo(std::move(redo)) {}
    void Execute() override { if (m_redo) m_redo(); }
    void Undo() override { if (m_undo) m_undo(); }
    std::string GetModuleName() const override { return "ROM Editor"; }
    std::string GetDescription() const override { return m_desc; }
};

static void ToLowerArk(std::string& s) {
    std::transform(s.begin(), s.end(), s.begin(),
        [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
}

ArkEditor::ArkEditor(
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
        m_panel = new P_MiniGameArkPanel(m_toolsContainer);
        if (m_panel->SpnCtrl_BronzeMedal) m_panel->SpnCtrl_BronzeMedal->SetRange(0, 999999);
        if (m_panel->SpnCtrl_SilverMedal) m_panel->SpnCtrl_SilverMedal->SetRange(0, 999999);
        if (m_panel->SpnCtrl_GoldMedal) m_panel->SpnCtrl_GoldMedal->SetRange(0, 999999);
        if (m_panel->SpnCtrl_XSizeBrush) { m_panel->SpnCtrl_XSizeBrush->SetRange(1, 10); m_panel->SpnCtrl_XSizeBrush->SetValue(1); }
        if (m_panel->SpnCtrl_YSizeBrush) { m_panel->SpnCtrl_YSizeBrush->SetRange(1, 10); m_panel->SpnCtrl_YSizeBrush->SetValue(1); }
        if (m_panel->SpnCtrl_BonusData) m_panel->SpnCtrl_BonusData->SetRange(-99, 99);
        if (m_panel->SpnCtrl_BonusNumsBonus) m_panel->SpnCtrl_BonusNumsBonus->SetRange(0, 99999);
        if (m_panel->SpnCtrl_BonusBall) m_panel->SpnCtrl_BonusBall->SetRange(0, 99999);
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

ArkEditor::~ArkEditor() {}

int ArkEditor::GetActiveLevelId() const {
    return m_canvas ? m_canvas->GetArkSelectedLevel() : 0;
}

void ArkEditor::SetActiveLevelId(int lvl) {
    if (!m_canvas) return;
    m_canvas->SetArkSelectedLevel(lvl);
    m_canvas->Refresh(false);
}

ArkEditor::ArkSnapshot ArkEditor::CaptureSnapshot() const {
    ArkSnapshot snap;
    if (m_canvas) {
        snap.cfg = m_canvas->GetArkConfig();
        snap.selectedLevel = GetActiveLevelId();
    }
    snap.bronzeMedal = m_bronzeMedal;
    snap.silverMedal = m_silverMedal;
    snap.goldMedal = m_goldMedal;
    return snap;
}

void ArkEditor::ApplySnapshot(const ArkSnapshot& snap) {
    if (!m_canvas) return;
    m_canvas->GetArkConfigMutable() = snap.cfg;
    m_canvas->SetArkSelectedLevel(snap.selectedLevel);
    m_bronzeMedal = snap.bronzeMedal;
    m_silverMedal = snap.silverMedal;
    m_goldMedal = snap.goldMedal;

    if (m_projectManager) {
        m_canvas->ReloadArkGfx(m_projectManager->GetCurrentProject().projectRoot / "Edit");
    }
    PopulateGfxChoices();
    PopulateContentBrowser();

    MarkDirty();
    RefreshAllUI();
    if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
    m_canvas->Refresh(false);
}

void ArkEditor::PushHistory(const std::string& desc, const ArkSnapshot& before, const ArkSnapshot& after) {
    MarkDirty();
    GlobalHistory::GetInstance().AddCommand(std::make_shared<ArkEditCommand>(
        desc,
        [this, before]() { ApplySnapshot(before); },
        [this, after]() { ApplySnapshot(after); }
    ));
}

void ArkEditor::MarkDirty() {
    m_isDirty = true;
    UpdateTitleDirtyState();
}

void ArkEditor::UpdateTitleDirtyState() {
    if (!m_editorTitle) return;
    wxString label = m_editorTitle->GetLabel();
    if (m_isDirty) {
        if (!label.EndsWith(" *")) m_editorTitle->SetLabel(label + " *");
    }
    else {
        if (label.EndsWith(" *")) m_editorTitle->SetLabel(label.Left(label.Length() - 2));
    }
}

std::string ArkEditor::ResolveMasterIniRelPath() const {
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

void ArkEditor::LoadMedalsFromCdromekIni() {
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
    ToLowerArk(targetSec);

    std::ifstream in(cdrPath);
    std::string line, curSec;
    while (std::getline(in, line)) {
        size_t f = line.find_first_not_of(" \t\r\n");
        if (f == std::string::npos) continue;
        std::string trimmed = line.substr(f, line.find_last_not_of(" \t\r\n") - f + 1);
        if (trimmed.empty() || trimmed[0] == ';' || trimmed.find("//") == 0) continue;
        if (trimmed.front() == '[' && trimmed.back() == ']') {
            curSec = trimmed.substr(1, trimmed.size() - 2);
            ToLowerArk(curSec);
        }
        else if (curSec == targetSec) {
            size_t eq = trimmed.find('=');
            if (eq != std::string::npos) {
                std::string k = trimmed.substr(0, eq);
                std::string v = trimmed.substr(eq + 1);
                ToLowerArk(k);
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

void ArkEditor::SaveMedalsToCdromekIni() {
    if (!m_projectManager) return;

    std::filesystem::path editRoot = m_projectManager->GetCurrentProject().projectRoot / "Edit";
    std::string relMaster = ResolveMasterIniRelPath();
    std::string fileName = std::filesystem::path(relMaster).filename().string();

    std::filesystem::path origCdr = editRoot / "Edited" / fileName;
    if (!std::filesystem::exists(origCdr)) origCdr = editRoot / relMaster;
    if (!std::filesystem::exists(origCdr)) origCdr = editRoot / fileName;
    if (!std::filesystem::exists(origCdr)) return;

    std::string targetSec = m_minigameName;
    ToLowerArk(targetSec);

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
            ToLowerArk(curSec);
            lines.push_back(line);
            continue;
        }
        if (curSec == targetSec || curSec.find(targetSec + "_") == 0) {
            size_t eq = trimmed.find('=');
            if (eq != std::string::npos && trimmed[0] != ';') {
                std::string k = trimmed.substr(0, eq);
                ToLowerArk(k);
                if (k == "medalsafter") {
                    lines.push_back("medalsafter=" + medalsVal);
                    continue;
                }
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

void ArkEditor::EnterEditMode() {
    if (!m_canvas || !m_panel || !m_toolsContainer) return;
    if (!m_canvas->GetArkConfig().isArk) return;

    int idx = m_canvas->GetSelectedMazeIndex();
    const auto& vars = m_canvas->GetMazeVariants();
    m_minigameName = (idx > 0 && idx < (int)vars.size()) ? vars[idx].name : "ark";

    m_isActive = true;
    m_activeLayer = 0;
    m_selectedBrickId = 0;
    m_selectedBonusId = 0;

    m_canvas->SetArkEditMode(true);
    m_canvas->SetArkSelectedCell(wxPoint(-1, -1));
    m_canvas->cb_OnArkCanvasAction = [this](int gX, int gY, float wX, float wY, bool isRight, bool isDrag) {
        HandleCanvasAction(gX, gY, wX, wY, isRight, isDrag);
        };
    m_canvas->cb_OnArkCanvasMouseUp = [this](int gX, int gY, float wX, float wY) {
        HandleCanvasMouseUp(gX, gY, wX, wY);
        };

    LoadMedalsFromCdromekIni();

    m_isUpdatingUI = true;
    m_panel->ChC_LayerType->SetSelection(0);
    m_panel->SpnCtrl_XSizeBrush->SetValue(1);
    m_panel->SpnCtrl_YSizeBrush->SetValue(1);
    m_canvas->SetArkBrushSize(1, 1);

    const auto& cfg = m_canvas->GetArkConfig();
    m_panel->ChC_BrickGFX->Clear();
    m_panel->ChC_GameGFX->Clear();
    if (!cfg.gdhFiles.empty()) { m_panel->ChC_BrickGFX->Append(cfg.gdhFiles[0]); m_panel->ChC_BrickGFX->SetSelection(0); }
    if (cfg.gdhFiles.size() >= 2) { m_panel->ChC_GameGFX->Append(cfg.gdhFiles[1]); m_panel->ChC_GameGFX->SetSelection(0); }
    PopulateGfxChoices();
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
        m_statusBar->SetStatusText(wxString::Format(L"Režim úprav Arkanoid (%s) AKTIVOVÁN.", m_minigameName));
    }
}

// Scans Edited/ and Exported-cdromek.res/ for available .gfx files to populate brick and game GFX pickers.
void ArkEditor::PopulateGfxChoices() {
    if (!m_panel || !m_canvas || !m_projectManager) return;
    m_isUpdatingUI = true;

    std::vector<std::string> gfxList;
    std::filesystem::path editRoot = m_projectManager->GetCurrentProject().projectRoot / "Edit";

    auto scanDir = [&](const std::filesystem::path& dir) {
        if (!std::filesystem::exists(dir)) return;
        for (const auto& entry : std::filesystem::recursive_directory_iterator(dir)) {
            if (!entry.is_regular_file()) continue;
            std::string ext = entry.path().extension().string();
            ToLowerArk(ext);
            if (ext != ".gfx") continue;
            std::string rel = std::filesystem::relative(entry.path(), dir).string();
            std::replace(rel.begin(), rel.end(), '/', '\\');
            std::string relLow = rel; ToLowerArk(relLow);
            bool dup = false;
            for (const auto& existing : gfxList) {
                std::string exLow = existing; ToLowerArk(exLow);
                if (exLow == relLow) { dup = true; break; }
            }
            if (!dup) gfxList.push_back(rel);
        }
        };

    scanDir(editRoot / "Edited");
    scanDir(editRoot / "Exported-cdromek.res");
    std::sort(gfxList.begin(), gfxList.end());

    auto fillGfxChoice = [&](wxChoice* ch, const std::string& current) {
        if (!ch) return;
        ch->Clear();
        std::string curLow = current;
        std::replace(curLow.begin(), curLow.end(), '/', '\\');
        ToLowerArk(curLow);
        int sel = 0;
        for (size_t i = 0; i < gfxList.size(); ++i) {
            ch->Append(gfxList[i]);
            std::string itemLow = gfxList[i]; ToLowerArk(itemLow);
            if (itemLow == curLow) sel = (int)i;
        }
        if (ch->GetCount() > 0) ch->SetSelection(sel);
        ch->Enable(true);
        };

    const auto& files = m_canvas->GetArkConfig().gdhFiles;
    fillGfxChoice(m_panel->ChC_BrickGFX, files.size() > 0 ? files[0] : "");
    fillGfxChoice(m_panel->ChC_GameGFX, files.size() > 1 ? files[1] : "");

    m_isUpdatingUI = false;
}

void ArkEditor::ExitEditMode() {
    if (!m_isActive) return;
    m_isActive = false;
    m_hasDragSnapshot = false;

    if (m_canvas) {
        m_canvas->cb_OnArkCanvasAction = nullptr;
        m_canvas->cb_OnArkCanvasMouseUp = nullptr;
        m_canvas->SetArkEditMode(false);
        m_canvas->SetArkSelectedCell(wxPoint(-1, -1));
        m_canvas->Refresh(false);
    }
    if (m_panel) m_panel->Hide();
    if (cb_OnExitMinigameEdit) cb_OnExitMinigameEdit();
}

void ArkEditor::BindPanelEvents() {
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
            int idx = 0, lvlId = 0;
            for (const auto& [id, lvl] : m_canvas->GetArkConfig().levels) {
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
        ArkSnapshot before = CaptureSnapshot();
        auto& cfg = m_canvas->GetArkConfigMutable();
        int newId = cfg.levels.empty() ? 0 : (cfg.levels.rbegin()->first + 1);

        ArkLevel newLvl;
        for (int y = 0; y < 40; ++y) newLvl.lines[y] = std::vector<int>(31, -1);
        cfg.levels[newId] = newLvl;
        cfg.numLevels = (int)cfg.levels.size();
        m_canvas->SetArkSelectedLevel(newId);

        ArkSnapshot after = CaptureSnapshot();
        PushHistory("Přidání nové úrovně Arkanoid", before, after);
        RefreshAllUI();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh(false);
        });

    m_panel->Btn_DuplicateLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        int curId = GetActiveLevelId();
        auto& cfg = m_canvas->GetArkConfigMutable();
        if (!cfg.levels.count(curId)) return;

        ArkSnapshot before = CaptureSnapshot();
        int newId = cfg.levels.rbegin()->first + 1;
        cfg.levels[newId] = cfg.levels[curId];
        cfg.numLevels = (int)cfg.levels.size();
        m_canvas->SetArkSelectedLevel(newId);

        ArkSnapshot after = CaptureSnapshot();
        PushHistory("Duplikování úrovně Arkanoid", before, after);
        RefreshAllUI();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh(false);
        });

    m_panel->Btn_RemoveLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        int curId = GetActiveLevelId();
        auto& cfg = m_canvas->GetArkConfigMutable();
        if (cfg.levels.size() <= 1) {
            wxMessageBox(L"Nelze smazat poslední úroveň!", L"Upozornění", wxOK | wxICON_WARNING);
            return;
        }
        if (wxMessageBox(wxString::Format(L"Opravdu smazat úroveň %d?", curId), L"Smazat úroveň", wxYES_NO | wxICON_WARNING) != wxYES) return;

        ArkSnapshot before = CaptureSnapshot();
        cfg.levels.erase(curId);
        std::map<int, ArkLevel> reindexed;
        int idx = 0;
        for (auto& [oldId, lvl] : cfg.levels) reindexed[idx++] = lvl;
        cfg.levels = reindexed;
        cfg.numLevels = (int)cfg.levels.size();
        m_canvas->SetArkSelectedLevel(std::min(curId, std::max(0, cfg.numLevels - 1)));

        ArkSnapshot after = CaptureSnapshot();
        PushHistory("Smazání úrovně Arkanoid", before, after);
        RefreshAllUI();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh(false);
        });

    m_panel->Btn_DeleteLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        int curId = GetActiveLevelId();
        if (wxMessageBox(wxString::Format(L"Vymazat celou mapu úrovně %d?", curId), L"Smazat mapu", wxYES_NO | wxICON_WARNING) != wxYES) return;

        ArkSnapshot before = CaptureSnapshot();
        auto& lvl = m_canvas->GetArkConfigMutable().levels[curId];
        for (int y = 0; y < 40; ++y) lvl.lines[y].assign(31, -1);

        ArkSnapshot after = CaptureSnapshot();
        PushHistory("Vymazání mapy Arkanoid", before, after);
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh(false);
        });

    m_panel->SpnCtrl_StartLives->Bind(wxEVT_SPINCTRL, [this](wxSpinEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        ArkSnapshot before = CaptureSnapshot();
        m_canvas->GetArkConfigMutable().startLives = m_panel->SpnCtrl_StartLives->GetValue();
        ArkSnapshot after = CaptureSnapshot();
        PushHistory("Změna STARTLIVES Arkanoid", before, after);
        });

    auto onGfxChanged = [this](int slotIdx, wxChoice* ch) {
        if (m_isUpdatingUI || !m_canvas || !m_projectManager || !ch) return;
        std::string newGfx = ch->GetStringSelection().ToStdString();
        if (newGfx.empty()) return;

        ArkSnapshot before = CaptureSnapshot();
        auto& files = m_canvas->GetArkConfigMutable().gdhFiles;
        while ((int)files.size() <= slotIdx) files.push_back("");
        files[slotIdx] = newGfx;

        std::filesystem::path editRoot = m_projectManager->GetCurrentProject().projectRoot / "Edit";
        m_canvas->ReloadArkGfx(editRoot);

        ArkSnapshot after = CaptureSnapshot();
        PushHistory(slotIdx == 0 ? "Změna GFX cihliček Arkanoid" : "Změna GFX hry Arkanoid", before, after);
        PopulateContentBrowser();
        RefreshBrickInspectorUI();
        RefreshBonusInspectorUI();
        m_canvas->Refresh(false);
        };

    m_panel->ChC_BrickGFX->Bind(wxEVT_CHOICE, [this, onGfxChanged](wxCommandEvent&) { onGfxChanged(0, m_panel->ChC_BrickGFX); });
    m_panel->ChC_GameGFX->Bind(wxEVT_CHOICE, [this, onGfxChanged](wxCommandEvent&) { onGfxChanged(1, m_panel->ChC_GameGFX); });

    auto onMedalSpin = [this](wxSpinEvent&) {
        if (m_isUpdatingUI) return;
        ArkSnapshot before = CaptureSnapshot();
        m_bronzeMedal = m_panel->SpnCtrl_BronzeMedal->GetValue();
        m_silverMedal = m_panel->SpnCtrl_SilverMedal->GetValue();
        m_goldMedal = m_panel->SpnCtrl_GoldMedal->GetValue();
        m_medalsDirty = true;
        ArkSnapshot after = CaptureSnapshot();
        PushHistory("Změna medailí Arkanoid (medalsafter)", before, after);
        };
    m_panel->SpnCtrl_BronzeMedal->Bind(wxEVT_SPINCTRL, onMedalSpin);
    m_panel->SpnCtrl_SilverMedal->Bind(wxEVT_SPINCTRL, onMedalSpin);
    m_panel->SpnCtrl_GoldMedal->Bind(wxEVT_SPINCTRL, onMedalSpin);

    m_panel->ChC_LayerType->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) {
        if (m_isUpdatingUI) return;
        m_activeLayer = m_panel->ChC_LayerType->GetSelection();
        RefreshLayerNotebookPage();
        });

    m_panel->SpnCtrl_XSizeBrush->Bind(wxEVT_SPINCTRL, [this](wxSpinEvent&) {
        if (m_canvas) m_canvas->SetArkBrushSize(std::max(1, m_panel->SpnCtrl_XSizeBrush->GetValue()), std::max(1, m_panel->SpnCtrl_YSizeBrush->GetValue()));
        });
    m_panel->SpnCtrl_YSizeBrush->Bind(wxEVT_SPINCTRL, [this](wxSpinEvent&) {
        if (m_canvas) m_canvas->SetArkBrushSize(std::max(1, m_panel->SpnCtrl_XSizeBrush->GetValue()), std::max(1, m_panel->SpnCtrl_YSizeBrush->GetValue()));
        });

    m_panel->ChB_MainLayer->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent& e) {
        if (m_canvas) m_canvas->ToggleLayer(0, e.IsChecked());
        });
    m_panel->ChB_ShowBricks->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent& e) {
        if (m_canvas) m_canvas->SetArkShowBricks(e.IsChecked());
        });
    m_panel->ChB_Grid->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent& e) {
        if (m_canvas) m_canvas->SetArkShowGrid(e.IsChecked());
        });

    // Page 2: Brick definitions (brick0..10)
    m_panel->ChC_BrickSelect->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) {
        if (m_isUpdatingUI) return;
        m_selectedBrickId = std::clamp(m_panel->ChC_BrickSelect->GetSelection(), 0, 10);
        SelectBrickInContentBrowser(m_selectedBrickId);
        RefreshBrickInspectorUI();
        });

    auto onBrickEdited = [this]() {
        if (m_isUpdatingUI || !m_canvas) return;
        ArkSnapshot before = CaptureSnapshot();
        auto& br = m_canvas->GetArkConfigMutable().bricks[m_selectedBrickId];
        br.fileNr = m_panel->SpnCtrl_BrickFrameNr->GetValue();
        br.frame0 = m_panel->SpnCtrl_Brick1stFrame->GetValue();
        br.frames = m_panel->SpnCtrl_BrickNumFrame->GetValue();
        br.xsz = m_panel->SpnCtrl_BrickXSize->GetValue();
        br.ysz = m_panel->SpnCtrl_BrickYSize->GetValue();
        br.type = m_panel->ChC_BrickType->GetSelection();
        br.data = m_panel->SpnCtrl_BrickData->GetValue();
        br.score = m_panel->SpnCtrl_BrickScore->GetValue();
        ArkSnapshot after = CaptureSnapshot();
        PushHistory("Úprava cihličky brick" + std::to_string(m_selectedBrickId), before, after);
        RefreshBrickInspectorUI();
        m_canvas->Refresh(false);
        };
    m_panel->SpnCtrl_BrickFrameNr->Bind(wxEVT_SPINCTRL, [onBrickEdited](wxSpinEvent&) { onBrickEdited(); });
    m_panel->SpnCtrl_Brick1stFrame->Bind(wxEVT_SPINCTRL, [onBrickEdited](wxSpinEvent&) { onBrickEdited(); });
    m_panel->SpnCtrl_BrickNumFrame->Bind(wxEVT_SPINCTRL, [onBrickEdited](wxSpinEvent&) { onBrickEdited(); });
    m_panel->SpnCtrl_BrickXSize->Bind(wxEVT_SPINCTRL, [onBrickEdited](wxSpinEvent&) { onBrickEdited(); });
    m_panel->SpnCtrl_BrickYSize->Bind(wxEVT_SPINCTRL, [onBrickEdited](wxSpinEvent&) { onBrickEdited(); });
    m_panel->ChC_BrickType->Bind(wxEVT_CHOICE, [onBrickEdited](wxCommandEvent&) { onBrickEdited(); });
    m_panel->SpnCtrl_BrickData->Bind(wxEVT_SPINCTRL, [onBrickEdited](wxSpinEvent&) { onBrickEdited(); });
    m_panel->SpnCtrl_BrickScore->Bind(wxEVT_SPINCTRL, [onBrickEdited](wxSpinEvent&) { onBrickEdited(); });

    // Page 3: Ball and paddle physics
    auto onBallShipEdited = [this]() {
        if (m_isUpdatingUI || !m_canvas) return;
        ArkSnapshot before = CaptureSnapshot();
        auto& cfg = m_canvas->GetArkConfigMutable();
        cfg.ballSpeed = (float)m_panel->SpnCtrlD_BallStartSpeed->GetValue();
        cfg.ballSpeedMax = (float)m_panel->SpnCtrlD_BallMaxSpeed->GetValue();
        cfg.ballSpeedAdd = (float)m_panel->SpnCtrlD_BallSpeedAdd->GetValue();
        cfg.plMoveSpeed = (float)m_panel->SpnCtrl_ShipSpeed->GetValue();
        cfg.ballRndAngle = m_panel->SpnCtrl_AngleShip->GetValue();
        cfg.ballRndAngleBig = m_panel->SpnCtrl_AngleBrick->GetValue();
        ArkSnapshot after = CaptureSnapshot();
        PushHistory("Úprava fyziky míčku/lodě Arkanoid", before, after);
        };
    m_panel->SpnCtrlD_BallStartSpeed->Bind(wxEVT_SPINCTRLDOUBLE, [onBallShipEdited](wxSpinDoubleEvent&) { onBallShipEdited(); });
    m_panel->SpnCtrlD_BallMaxSpeed->Bind(wxEVT_SPINCTRLDOUBLE, [onBallShipEdited](wxSpinDoubleEvent&) { onBallShipEdited(); });
    m_panel->SpnCtrlD_BallSpeedAdd->Bind(wxEVT_SPINCTRLDOUBLE, [onBallShipEdited](wxSpinDoubleEvent&) { onBallShipEdited(); });
    m_panel->SpnCtrl_ShipSpeed->Bind(wxEVT_SPINCTRL, [onBallShipEdited](wxSpinEvent&) { onBallShipEdited(); });
    m_panel->SpnCtrl_AngleShip->Bind(wxEVT_SPINCTRL, [onBallShipEdited](wxSpinEvent&) { onBallShipEdited(); });
    m_panel->SpnCtrl_AngleBrick->Bind(wxEVT_SPINCTRL, [onBallShipEdited](wxSpinEvent&) { onBallShipEdited(); });

    // Page 4: Bonus definitions (bonus0..7) and scoring
    m_panel->ChC_BonusSelect->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) {
        if (m_isUpdatingUI) return;
        m_selectedBonusId = std::clamp(m_panel->ChC_BonusSelect->GetSelection(), 0, 7);
        RefreshBonusInspectorUI();
        });

    auto onBonusEdited = [this]() {
        if (m_isUpdatingUI || !m_canvas) return;
        ArkSnapshot before = CaptureSnapshot();
        auto& cfg = m_canvas->GetArkConfigMutable();
        cfg.bonusSpeed = (float)m_panel->SpnCtrl_BonusSpeed->GetValue();
        cfg.bonusRnd = m_panel->SpnCtrl_BonusRnd->GetValue();
        cfg.ptBonus = m_panel->SpnCtrl_BonusNumsBonus->GetValue();
        cfg.ptBalls = m_panel->SpnCtrl_BonusBall->GetValue();

        auto& b = cfg.bonuses[m_selectedBonusId];
        b.fileNr = m_panel->SpnCtrl_BonusFile->GetValue();
        b.frame0 = m_panel->SpnCtrl_Bonus1stFrame->GetValue();
        b.frames = m_panel->SpnCtrl_BonusFrames->GetValue();
        b.rnd = m_panel->SpnCtrl_BonusRndSpawn->GetValue();
        b.type = m_panel->SpnCtrl_BonusType->GetValue();
        b.data = m_panel->SpnCtrl_BonusData->GetValue();
        ArkSnapshot after = CaptureSnapshot();
        PushHistory("Úprava bonusu bonus" + std::to_string(m_selectedBonusId), before, after);
        RefreshBonusInspectorUI();
        };
    m_panel->SpnCtrl_BonusSpeed->Bind(wxEVT_SPINCTRL, [onBonusEdited](wxSpinEvent&) { onBonusEdited(); });
    m_panel->SpnCtrl_BonusRnd->Bind(wxEVT_SPINCTRL, [onBonusEdited](wxSpinEvent&) { onBonusEdited(); });
    m_panel->SpnCtrl_BonusFile->Bind(wxEVT_SPINCTRL, [onBonusEdited](wxSpinEvent&) { onBonusEdited(); });
    m_panel->SpnCtrl_Bonus1stFrame->Bind(wxEVT_SPINCTRL, [onBonusEdited](wxSpinEvent&) { onBonusEdited(); });
    m_panel->SpnCtrl_BonusFrames->Bind(wxEVT_SPINCTRL, [onBonusEdited](wxSpinEvent&) { onBonusEdited(); });
    m_panel->SpnCtrl_BonusRndSpawn->Bind(wxEVT_SPINCTRL, [onBonusEdited](wxSpinEvent&) { onBonusEdited(); });
    m_panel->SpnCtrl_BonusType->Bind(wxEVT_SPINCTRL, [onBonusEdited](wxSpinEvent&) { onBonusEdited(); });
    m_panel->SpnCtrl_BonusData->Bind(wxEVT_SPINCTRL, [onBonusEdited](wxSpinEvent&) { onBonusEdited(); });
    m_panel->SpnCtrl_BonusNumsBonus->Bind(wxEVT_SPINCTRL, [onBonusEdited](wxSpinEvent&) { onBonusEdited(); });
    m_panel->SpnCtrl_BonusBall->Bind(wxEVT_SPINCTRL, [onBonusEdited](wxSpinEvent&) { onBonusEdited(); });
}

void ArkEditor::RefreshAllUI() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;

    std::string relPath = ArkEncoder::ResolveValidatedRelativePath(
        m_minigameName, m_projectManager->GetCurrentProject().projectRoot / "Edit",
        m_projectManager->GetCurrentProject().cdrIssue);
    m_panel->Txt_ActiveFileTitle->SetLabel(wxString::Format(L"Aktivní soubor: %s", std::filesystem::path(relPath).filename().string()));

    const auto& cfg = m_canvas->GetArkConfig();
    m_panel->SpnCtrl_StartLives->SetValue(cfg.startLives);
    m_panel->SpnCtrl_BronzeMedal->SetValue(m_bronzeMedal);
    m_panel->SpnCtrl_SilverMedal->SetValue(m_silverMedal);
    m_panel->SpnCtrl_GoldMedal->SetValue(m_goldMedal);

    m_panel->ChB_MainLayer->SetValue(m_canvas->GetLayerVisibility(0));
    m_panel->ChB_ShowBricks->SetValue(m_canvas->GetArkShowBricks());
    m_panel->ChB_Grid->SetValue(m_canvas->GetArkShowGrid());
    m_panel->TxtCtrl_Ini->SetValue(wxString::Format(L"Cihlička %02d", m_selectedBrickId));

    m_isUpdatingUI = false;
    RefreshLevelDropdown();
    RefreshLayerNotebookPage();
    RefreshBrickInspectorUI();
    RefreshBallShipUI();
    RefreshBonusInspectorUI();
    RefreshGeneralGrid();
}

void ArkEditor::RefreshLevelDropdown() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;
    m_panel->ChC_LevelSelect->Clear();
    int activeId = GetActiveLevelId(), selIdx = 0, idx = 0;
    for (const auto& [id, lvl] : m_canvas->GetArkConfig().levels) {
        m_panel->ChC_LevelSelect->Append(wxString::Format(L"Úroveň %d", id));
        if (id == activeId) selIdx = idx;
        idx++;
    }
    if (m_panel->ChC_LevelSelect->GetCount() > 0) m_panel->ChC_LevelSelect->SetSelection(selIdx);
    m_isUpdatingUI = false;
}

void ArkEditor::RefreshLayerNotebookPage() {
    if (!m_panel) return;
    m_isUpdatingUI = true;
    m_panel->ChC_LayerType->SetSelection(std::clamp(m_activeLayer, 0, 3));
    m_panel->SB_PagesBook->SetSelection(std::clamp(m_activeLayer, 0, 3));
    m_panel->Layout();
    if (m_toolsContainer) { m_toolsContainer->Layout(); m_toolsContainer->FitInside(); }
    m_isUpdatingUI = false;
}

void ArkEditor::RefreshBrickInspectorUI() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;
    const auto& cfg = m_canvas->GetArkConfig();
    m_panel->ChC_BrickSelect->SetSelection(std::clamp(m_selectedBrickId, 0, 10));

    if (cfg.bricks.count(m_selectedBrickId)) {
        const auto& br = cfg.bricks.at(m_selectedBrickId);
        m_panel->SpnCtrl_BrickFrameNr->SetValue(br.fileNr);
        m_panel->SpnCtrl_Brick1stFrame->SetValue(br.frame0);
        m_panel->SpnCtrl_BrickNumFrame->SetValue(br.frames);
        m_panel->SpnCtrl_BrickXSize->SetValue(br.xsz);
        m_panel->SpnCtrl_BrickYSize->SetValue(br.ysz);
        m_panel->ChC_BrickType->SetSelection(std::clamp(br.type, 0, 2));
        m_panel->SpnCtrl_BrickData->SetValue(br.data);
        m_panel->SpnCtrl_BrickScore->SetValue(br.score);

        const auto& gfx = m_canvas->GetArkGfxFiles();
        if (br.fileNr >= 0 && br.fileNr < (int)gfx.size() && br.frame0 >= 0 && br.frame0 < (int)gfx[br.fileNr].size()) {
            m_panel->Bmp_BrickPreview->SetBitmap(gfx[br.fileNr][br.frame0]);
        }
    }
    m_isUpdatingUI = false;
}

void ArkEditor::RefreshBallShipUI() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;
    const auto& cfg = m_canvas->GetArkConfig();
    m_panel->SpnCtrlD_BallStartSpeed->SetValue(cfg.ballSpeed);
    m_panel->SpnCtrlD_BallMaxSpeed->SetValue(cfg.ballSpeedMax);
    m_panel->SpnCtrlD_BallSpeedAdd->SetValue(cfg.ballSpeedAdd);
    m_panel->SpnCtrl_ShipSpeed->SetValue((int)cfg.plMoveSpeed);
    m_panel->SpnCtrl_AngleShip->SetValue(cfg.ballRndAngle);
    m_panel->SpnCtrl_AngleBrick->SetValue(cfg.ballRndAngleBig);
    m_isUpdatingUI = false;
}

void ArkEditor::RefreshBonusInspectorUI() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;
    const auto& cfg = m_canvas->GetArkConfig();
    m_panel->SpnCtrl_BonusSpeed->SetValue((int)cfg.bonusSpeed);
    m_panel->SpnCtrl_BonusRnd->SetValue(cfg.bonusRnd);
    m_panel->SpnCtrl_BonusNumsBonus->SetValue(cfg.ptBonus);
    m_panel->SpnCtrl_BonusBall->SetValue(cfg.ptBalls);
    m_panel->ChC_BonusSelect->SetSelection(std::clamp(m_selectedBonusId, 0, 7));

    if (cfg.bonuses.count(m_selectedBonusId)) {
        const auto& b = cfg.bonuses.at(m_selectedBonusId);
        m_panel->SpnCtrl_BonusFile->SetValue(b.fileNr);
        m_panel->SpnCtrl_Bonus1stFrame->SetValue(b.frame0);
        m_panel->SpnCtrl_BonusFrames->SetValue(b.frames);
        m_panel->SpnCtrl_BonusRndSpawn->SetValue(b.rnd);
        m_panel->SpnCtrl_BonusType->SetValue(b.type);
        m_panel->SpnCtrl_BonusData->SetValue(b.data);

        const auto& gfx = m_canvas->GetArkGfxFiles();
        if (b.fileNr >= 0 && b.fileNr < (int)gfx.size() && b.frame0 >= 0 && b.frame0 < (int)gfx[b.fileNr].size()) {
            m_panel->Bmp_Bonus->SetBitmap(gfx[b.fileNr][b.frame0]);
        }
    }
    m_isUpdatingUI = false;
}

void ArkEditor::RefreshGeneralGrid() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;
    wxPropertyGrid* pg = m_panel->PG_FilesAndProperties;
    pg->Clear();
    const auto& cfg = m_canvas->GetArkConfig();
    wxPGProperty* cat = pg->Append(new wxPropertyCategory(L"Sekce [general]", "ark_cat_gen"));
    pg->AppendIn(cat, new wxIntProperty("numlevels", "numlevels", (int)cfg.levels.size()))->Enable(false);
    pg->AppendIn(cat, new wxIntProperty("Počet definic cihel", "ark_b_cnt", (int)cfg.bricks.size()))->Enable(false);
    pg->AppendIn(cat, new wxIntProperty("Počet definic bonusů", "ark_bn_cnt", (int)cfg.bonuses.size()))->Enable(false);
    m_isUpdatingUI = false;
}

void ArkEditor::PopulateContentBrowser() {
    if (!m_contentBrowser || !m_canvas) return;
    m_contentBrowser->DeleteAllItems();
    m_browserMeta.clear();

    const auto& cfg = m_canvas->GetArkConfig();
    const auto& gfx = m_canvas->GetArkGfxFiles();
    wxImageList* imgList = new wxImageList(64, 64, true);
    wxColour cbBg = m_contentBrowser->GetBackgroundColour();

    for (const auto& [brId, br] : cfg.bricks) {
        wxBitmap bmp(64, 64, 24);
        wxMemoryDC dc(bmp);
        dc.SetBackground(wxBrush(cbBg));
        dc.Clear();
        if (br.fileNr >= 0 && br.fileNr < (int)gfx.size() && br.frame0 >= 0 && br.frame0 < (int)gfx[br.fileNr].size() && gfx[br.fileNr][br.frame0].IsOk()) {
            wxImage img = gfx[br.fileNr][br.frame0].ConvertToImage();
            int w = img.GetWidth(), h = img.GetHeight();
            float scale = std::min(56.0f / std::max(1, w), 56.0f / std::max(1, h));
            if (scale < 1.0f) { w = std::max(1, (int)(w * scale)); h = std::max(1, (int)(h * scale)); img = img.Scale(w, h, wxIMAGE_QUALITY_HIGH); }
            dc.DrawBitmap(wxBitmap(img), (64 - w) / 2, (64 - h) / 2, true);
        }
        dc.SelectObject(wxNullBitmap);
        imgList->Add(bmp);
        m_browserMeta.push_back({ brId, wxString::Format(L"Cihla %02d (%d b.)", brId, br.score) });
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

void ArkEditor::SelectBrickInContentBrowser(int brickId) {
    if (!m_contentBrowser) return;
    m_isUpdatingUI = true;
    long sel = m_contentBrowser->GetNextItem(-1, wxLIST_NEXT_ALL, wxLIST_STATE_SELECTED);
    while (sel != -1) {
        m_contentBrowser->SetItemState(sel, 0, wxLIST_STATE_SELECTED | wxLIST_STATE_FOCUSED);
        sel = m_contentBrowser->GetNextItem(sel, wxLIST_NEXT_ALL, wxLIST_STATE_SELECTED);
    }
    for (size_t i = 0; i < m_browserMeta.size(); ++i) {
        if (m_browserMeta[i].brickId == brickId) {
            m_contentBrowser->SetItemState((long)i, wxLIST_STATE_SELECTED | wxLIST_STATE_FOCUSED, wxLIST_STATE_SELECTED | wxLIST_STATE_FOCUSED);
            m_contentBrowser->EnsureVisible((long)i);
            break;
        }
    }
    m_isUpdatingUI = false;
}

void ArkEditor::OnContentBrowserItemSelected(long itemIndex) {
    if (itemIndex < 0 || itemIndex >= (long)m_browserMeta.size() || m_isUpdatingUI) return;
    m_selectedBrickId = m_browserMeta[itemIndex].brickId;
    if (m_toolMode == 0) SetToolMode(1);
    RefreshAllUI();
}

int ArkEditor::GetCell(int levelId, int gX, int gY) const {
    if (!m_canvas || gX < 0 || gY < 0 || gX >= 31 || gY >= 40) return -1;
    const auto& lvls = m_canvas->GetArkConfig().levels;
    if (!lvls.count(levelId)) return -1;
    const auto& lines = lvls.at(levelId).lines;
    if (lines.count(gY) && gX < (int)lines.at(gY).size()) return lines.at(gY)[gX];
    return -1;
}

void ArkEditor::SetCell(int levelId, int gX, int gY, int val) {
    if (!m_canvas || gX < 0 || gY < 0 || gX >= 31 || gY >= 40) return;
    auto& lines = m_canvas->GetArkConfigMutable().levels[levelId].lines;
    if (!lines.count(gY) || (int)lines[gY].size() < 31) lines[gY].resize(31, -1);
    lines[gY][gX] = val;
}

// Flood-fills on a 2x2 step grid matching standard brick dimensions.
void ArkEditor::FloodFill(int levelId, int startX, int startY, int replacement) {
    int target = GetCell(levelId, startX, startY);
    if (target == replacement) return;
    std::queue<wxPoint> q;
    q.push(wxPoint(startX, startY));
    SetCell(levelId, startX, startY, replacement);

    const int dx[4] = { 2, -2, 0, 0 }, dy[4] = { 0, 0, 2, -2 };
    while (!q.empty()) {
        wxPoint p = q.front(); q.pop();
        for (int d = 0; d < 4; ++d) {
            int nx = p.x + dx[d], ny = p.y + dy[d];
            if (nx >= 0 && nx < 30 && ny >= 0 && ny < 39 && GetCell(levelId, nx, ny) == target) {
                SetCell(levelId, nx, ny, replacement);
                q.push(wxPoint(nx, ny));
            }
        }
    }
}

void ArkEditor::HandleCanvasAction(int gX, int gY, float worldX, float worldY, bool isRightClick, bool isDrag) {
    (void)worldX; (void)worldY;
    if (!m_canvas || !m_isActive) return;
    int curId = GetActiveLevelId();

    if (isRightClick) {
        m_canvas->SetArkSelectedCell(wxPoint(-1, -1));
        m_canvas->Refresh(false);
        return;
    }
    if (gX < 0 || gY < 0 || gX >= 31 || gY >= 40) return;

    // Resolve top-left anchor of a 2x2 brick when clicking any of its 4 cells
    auto findAnchor = [&](int x, int y) -> wxPoint {
        if (GetCell(curId, x, y) >= 0) return wxPoint(x, y);
        if (x > 0 && GetCell(curId, x - 1, y) >= 0) return wxPoint(x - 1, y);
        if (y > 0 && GetCell(curId, x, y - 1) >= 0) return wxPoint(x, y - 1);
        if (x > 0 && y > 0 && GetCell(curId, x - 1, y - 1) >= 0) return wxPoint(x - 1, y - 1);
        return wxPoint(x, y);
        };

    if (m_toolMode == 0 && !isDrag) {
        wxPoint a = findAnchor(gX, gY);
        m_canvas->SetArkSelectedCell(a);
        int t = GetCell(curId, a.x, a.y);
        if (t >= 0) {
            m_selectedBrickId = t;
            SelectBrickInContentBrowser(t);
            RefreshAllUI();
        }
        m_canvas->Refresh(false);
        return;
    }

    if (m_toolMode == 5 && !isDrag) {
        wxPoint a = findAnchor(gX, gY);
        int sampled = GetCell(curId, a.x, a.y);
        if (sampled >= 0) {
            m_selectedBrickId = sampled;
            SelectBrickInContentBrowser(sampled);
            RefreshAllUI();
            SetToolMode(1);
        }
        return;
    }

    if (!isDrag && !m_hasDragSnapshot) { m_dragStartSnapshot = CaptureSnapshot(); m_hasDragSnapshot = true; }

    if (m_toolMode == 2) {
        int bw = std::max(1, m_panel->SpnCtrl_XSizeBrush->GetValue());
        int bh = std::max(1, m_panel->SpnCtrl_YSizeBrush->GetValue());
        for (int dy = 0; dy < bh * 2; ++dy)
            for (int dx = 0; dx < bw * 2; ++dx)
                SetCell(curId, gX + dx, gY + dy, -1);
    }
    else if (m_toolMode == 1) {
        int bw = std::max(1, m_panel->SpnCtrl_XSizeBrush->GetValue());
        int bh = std::max(1, m_panel->SpnCtrl_YSizeBrush->GetValue());

        int brickW = 2, brickH = 2;
        const auto& bricks = m_canvas->GetArkConfig().bricks;
        if (bricks.count(m_selectedBrickId)) {
            brickW = std::max(1, bricks.at(m_selectedBrickId).xsz);
            brickH = std::max(1, bricks.at(m_selectedBrickId).ysz);
        }

        for (int dy = 0; dy < bh; ++dy) {
            for (int dx = 0; dx < bw; ++dx) {
                int tx = gX + dx * brickW;
                int ty = gY + dy * brickH;
                if (tx < 0 || ty < 0 || tx + brickW > 31 || ty + brickH > 40) continue;

                // Prevent placing overlapping bricks (re-painting the exact same anchor is allowed)
                bool overlapsOther = false;
                for (int cy = std::max(0, ty - (brickH - 1)); cy <= std::min(39, ty + (brickH - 1)); ++cy) {
                    for (int cx = std::max(0, tx - (brickW - 1)); cx <= std::min(30, tx + (brickW - 1)); ++cx) {
                        if (cx == tx && cy == ty) continue;
                        if (GetCell(curId, cx, cy) >= 0) {
                            overlapsOther = true;
                            break;
                        }
                    }
                    if (overlapsOther) break;
                }

                if (!overlapsOther) SetCell(curId, tx, ty, m_selectedBrickId);
            }
        }
    }
    else if (m_toolMode == 3 && !isDrag) {
        FloodFill(curId, gX, gY, m_selectedBrickId);
    }
}

void ArkEditor::HandleCanvasMouseUp(int gX, int gY, float worldX, float worldY) {
    (void)worldX; (void)worldY;
    if (!m_canvas || !m_isActive) return;
    int curId = GetActiveLevelId();

    if (m_toolMode == 4) {
        wxPoint start = m_canvas->GetArkRectStart();
        if (start.x >= 0 && start.y >= 0) {
            int x1 = std::max(0, std::min(start.x, gX)), y1 = std::max(0, std::min(start.y, gY));
            int x2 = std::min(29, std::max(start.x, gX)), y2 = std::min(38, std::max(start.y, gY));
            for (int y = y1; y <= y2; y += 2)
                for (int x = x1; x <= x2; x += 2)
                    SetCell(curId, x, y, m_selectedBrickId);
        }
    }

    if (m_hasDragSnapshot) {
        m_hasDragSnapshot = false;
        ArkSnapshot after = CaptureSnapshot();
        PushHistory("Úprava mapy Arkanoid", m_dragStartSnapshot, after);
        m_canvas->Refresh(false);
    }
}

void ArkEditor::SetToolMode(int mode) {
    m_toolMode = mode;
    if (m_canvas) m_canvas->SetArkToolMode(mode);
}

void ArkEditor::ToggleGrid() {
    if (!m_canvas) return;
    bool next = !m_canvas->GetArkShowGrid();
    m_canvas->SetArkShowGrid(next);
    if (m_panel && m_panel->ChB_Grid) {
        m_isUpdatingUI = true; m_panel->ChB_Grid->SetValue(next); m_isUpdatingUI = false;
    }
}

void ArkEditor::ToggleSnap() {
    if (m_canvas) m_canvas->SetArkSnapToGrid(!m_canvas->IsArkSnapEnabled());
}

void ArkEditor::DeleteSelected() {
    if (!m_canvas) return;
    wxPoint sel = m_canvas->GetArkSelectedCell();
    if (sel.x >= 0 && sel.y >= 0) {
        ArkSnapshot before = CaptureSnapshot();
        SetCell(GetActiveLevelId(), sel.x, sel.y, -1);
        ArkSnapshot after = CaptureSnapshot();
        PushHistory("Smazání cihličky Arkanoid", before, after);
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh(false);
    }
}

bool ArkEditor::SilentSave() {
    if (!m_projectManager || !m_canvas) return false;
    std::filesystem::path editRoot = m_projectManager->GetCurrentProject().projectRoot / "Edit";
    std::string relPath = ArkEncoder::ResolveValidatedRelativePath(
        m_minigameName, editRoot, m_projectManager->GetCurrentProject().cdrIssue);
    std::filesystem::path targetEditedPath = m_projectManager->GetEditedFilePath(relPath);

    if (ArkEncoder::Encode(m_canvas->GetArkConfig(), targetEditedPath)) {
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

bool ArkEditor::Save() {
    if (!m_isDirty) { wxMessageBox(L"Nejsou k dispozici žádné neuložené změny.", L"Info", wxOK | wxICON_INFORMATION); return true; }
    if (SilentSave()) {
        if (m_statusBar) m_statusBar->SetStatusText(L"Minihra Arkanoid uložena do Edited a DB.");
        wxMessageBox(L"Změny v minihře Arkanoid byly úspěšně uloženy!", L"Uloženo", wxOK | wxICON_INFORMATION);
        return true;
    }
    return false;
}

void ArkEditor::RevertChanges() {
    if (!m_projectManager || !m_canvas) return;
    if (wxMessageBox(L"Obnovit původní INI soubor minihry Arkanoid a zahodit úpravy?", L"Obnovit", wxYES_NO | wxICON_WARNING) != wxYES) return;

    std::filesystem::path editRoot = m_projectManager->GetCurrentProject().projectRoot / "Edit";
    std::string relPath = ArkEncoder::ResolveValidatedRelativePath(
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
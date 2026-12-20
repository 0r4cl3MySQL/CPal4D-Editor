#include "MiniGameAssembly0Editor.h"
#include "PacmanEncoder.h"
#include "RomCanvas.h"
#include "ProjectManager.h"
#include "GlobalHistory.h"
#include "MinigameUtils.h"
#include <wx/msgdlg.h>
#include <wx/imaglist.h>
#include <wx/dcmemory.h>
#include <fstream>
#include <sstream>
#include <queue>
#include <cmath>
#include <algorithm>

// Undo/redo command wrapping full MiniGameAssembly0Editor state snapshots (config, level, medals).
class Mga0EditCommand : public ICommand {
private:
    std::string m_desc;
    std::function<void()> m_undo;
    std::function<void()> m_redo;
public:
    Mga0EditCommand(std::string desc, std::function<void()> undo, std::function<void()> redo)
        : m_desc(std::move(desc)), m_undo(std::move(undo)), m_redo(std::move(redo)) {}
    void Execute() override { if (m_redo) m_redo(); }
    void Undo() override { if (m_undo) m_undo(); }
    std::string GetModuleName() const override { return "ROM Editor"; }
    std::string GetDescription() const override { return m_desc; }
};

static void ToLowerAsciiMga0(std::string& s) {
    std::transform(s.begin(), s.end(), s.begin(),
        [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
}

// ============================================================================
// Construction & Active Level Accessors
// ============================================================================

MiniGameAssembly0Editor::MiniGameAssembly0Editor(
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
        m_panel = new P_MiniGameAssembly0Panel(m_toolsContainer);
        if (m_panel->SpnCtrl_XSizeBrush) { m_panel->SpnCtrl_XSizeBrush->SetRange(1, 15); m_panel->SpnCtrl_XSizeBrush->SetValue(1); }
        if (m_panel->SpnCtrl_YSizeBrush) { m_panel->SpnCtrl_YSizeBrush->SetRange(1, 15); m_panel->SpnCtrl_YSizeBrush->SetValue(1); }
        // Pixel coordinates for entities; grid cell coordinates (0..99, 0..79) for teleport targets
        if (m_panel->SpnCtrl_XPos) m_panel->SpnCtrl_XPos->SetRange(0, 4000);
        if (m_panel->SpnCtrl_YPos) m_panel->SpnCtrl_YPos->SetRange(0, 4000);
        if (m_panel->SpnCtrl_TargetX) m_panel->SpnCtrl_TargetX->SetRange(0, 99);
        if (m_panel->SpnCtrl_TargetY) m_panel->SpnCtrl_TargetY->SetRange(0, 79);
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

MiniGameAssembly0Editor::~MiniGameAssembly0Editor() {}

int MiniGameAssembly0Editor::GetActiveLevelId() const {
    return m_canvas ? m_canvas->GetPacmanSelectedLevel() : 1;
}

void MiniGameAssembly0Editor::SetActiveLevelId(int lvl) {
    if (!m_canvas) return;
    m_canvas->SetPacmanSelectedLevel(lvl);
    m_canvas->Refresh(false);
}

// ============================================================================
// Snapshot & History Management
// ============================================================================

MiniGameAssembly0Editor::Mga0Snapshot MiniGameAssembly0Editor::CaptureSnapshot() const {
    Mga0Snapshot snap;
    if (m_canvas) {
        snap.cfg = m_canvas->GetPacmanConfig();
        snap.selectedLevel = GetActiveLevelId();
    }
    snap.bronzeMedal = m_bronzeMedal;
    snap.silverMedal = m_silverMedal;
    snap.goldMedal = m_goldMedal;
    return snap;
}

void MiniGameAssembly0Editor::ApplySnapshot(const Mga0Snapshot& snap) {
    if (!m_canvas) return;
    m_canvas->GetPacmanConfigMutable() = snap.cfg;
    m_canvas->SetPacmanSelectedLevel(snap.selectedLevel);
    m_bronzeMedal = snap.bronzeMedal;
    m_silverMedal = snap.silverMedal;
    m_goldMedal = snap.goldMedal;

    MarkDirty();
    RefreshAllUI();
    if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
    m_canvas->Refresh(false);
}

void MiniGameAssembly0Editor::PushHistory(const std::string& desc, const Mga0Snapshot& before, const Mga0Snapshot& after) {
    MarkDirty();
    GlobalHistory::GetInstance().AddCommand(std::make_shared<Mga0EditCommand>(
        desc,
        [this, before]() { ApplySnapshot(before); },
        [this, after]() { ApplySnapshot(after); }
    ));
}

void MiniGameAssembly0Editor::MarkDirty() {
    m_isDirty = true;
    UpdateTitleDirtyState();
}

void MiniGameAssembly0Editor::UpdateTitleDirtyState() {
    if (!m_editorTitle) return;
    wxString label = m_editorTitle->GetLabel();
    if (m_isDirty) {
        if (!label.EndsWith(" *")) m_editorTitle->SetLabel(label + " *");
    }
    else {
        if (label.EndsWith(" *")) m_editorTitle->SetLabel(label.Left(label.Length() - 2));
    }
}

// ============================================================================
// Edit Mode Activation / Deactivation & Audio Discovery
// ============================================================================

// Scans Exported-* and Edited directories for .ogg/.wav/.mp3 tracks and selects the active INI music.
void MiniGameAssembly0Editor::PopulateMusicDropdown() {
    if (!m_panel || !m_panel->ChC_MusicFile || !m_projectManager || !m_canvas) return;
    m_isUpdatingUI = true;
    m_panel->ChC_MusicFile->Clear();
    m_panel->ChC_MusicFile->Append(L"--- Žádná ---");

    std::string curMusic = m_canvas->GetPacmanConfig().music;
    std::string curLower = curMusic;
    std::replace(curLower.begin(), curLower.end(), '\\', '/');
    ToLowerAsciiMga0(curLower);

    std::map<std::string, std::string> uniqueAudio;
    std::filesystem::path editRoot = m_projectManager->GetCurrentProject().projectRoot / "Edit";
    if (std::filesystem::exists(editRoot)) {
        for (const auto& dirEntry : std::filesystem::directory_iterator(editRoot)) {
            if (!dirEntry.is_directory()) continue;
            std::string dirName = dirEntry.path().filename().string();
            ToLowerAsciiMga0(dirName);
            if (dirName.find("exported-") != 0 && dirName != "edited") continue;

            for (const auto& entry : std::filesystem::recursive_directory_iterator(dirEntry.path())) {
                if (!entry.is_regular_file()) continue;
                std::string ext = entry.path().extension().string();
                ToLowerAsciiMga0(ext);
                if (ext == ".ogg" || ext == ".wav" || ext == ".mp3") {
                    std::string rel = std::filesystem::relative(entry.path(), dirEntry.path()).string();
                    std::replace(rel.begin(), rel.end(), '/', '\\');
                    std::string key = rel;
                    ToLowerAsciiMga0(key);
                    uniqueAudio[key] = rel;
                }
            }
        }
    }

    std::vector<std::string> audioFiles;
    for (const auto& [k, v] : uniqueAudio) audioFiles.push_back(v);
    std::sort(audioFiles.begin(), audioFiles.end());

    int selIdx = 0;
    for (const auto& rel : audioFiles) {
        m_panel->ChC_MusicFile->Append(rel);
        std::string relLower = rel;
        std::replace(relLower.begin(), relLower.end(), '\\', '/');
        ToLowerAsciiMga0(relLower);
        if (relLower == curLower) selIdx = (int)m_panel->ChC_MusicFile->GetCount() - 1;
    }

    // Keep custom/external music path visible even if the file isn't found in the scanned folders
    if (selIdx == 0 && !curMusic.empty()) {
        m_panel->ChC_MusicFile->Append(curMusic);
        selIdx = (int)m_panel->ChC_MusicFile->GetCount() - 1;
    }
    m_panel->ChC_MusicFile->SetSelection(selIdx);
    m_isUpdatingUI = false;
}

void MiniGameAssembly0Editor::EnterEditMode() {
    if (!m_canvas || !m_panel || !m_toolsContainer) return;
    if (!m_canvas->GetPacmanConfig().isCustomBlud) return;

    int idx = m_canvas->GetSelectedMazeIndex();
    const auto& vars = m_canvas->GetMazeVariants();
    m_minigameName = (idx > 0 && idx < (int)vars.size()) ? vars[idx].name : "pac";

    m_isActive = true;
    m_selectedEntityType = 0;
    m_selectedEntityIndex = -1;
    m_selectedTpIndex = -1;
    m_canvas->SetMga0EditMode(true);
    m_canvas->SetMga0SelectedCell(wxPoint(-1, -1));
    m_canvas->cb_OnMga0CanvasAction = [this](int gX, int gY, float wX, float wY, bool isRight, bool isDrag) {
        HandleCanvasAction(gX, gY, wX, wY, isRight, isDrag);
        };
    m_canvas->cb_OnMga0CanvasMouseUp = [this](int gX, int gY, float wX, float wY) {
        HandleCanvasMouseUp(gX, gY, wX, wY);
        };

    // Initialize 4-layer selector and grid/brush controls
    m_isUpdatingUI = true;
    m_panel->ChC_LayerType->Clear();
    m_panel->ChC_LayerType->Append(L"Vrstva 1: Podlaha, Zdi (lineXX)");
    m_panel->ChC_LayerType->Append(L"Vrstva 2: Objekty (ontopXX - houby, keře, teleporty)");
    m_panel->ChC_LayerType->Append(L"Vrstva 3: Entity (Hráč, Potvory)");
    m_panel->ChC_LayerType->Append(L"Vrstva 4: Vazby Teleportů (ontop_data2)");
    m_panel->ChC_LayerType->SetSelection(0);
    m_activeLayer = 0;

    m_panel->SpnCtrl_XSizeBrush->SetRange(1, 15); m_panel->SpnCtrl_XSizeBrush->SetValue(1);
    m_panel->SpnCtrl_YSizeBrush->SetRange(1, 15); m_panel->SpnCtrl_YSizeBrush->SetValue(1);
    m_canvas->SetMga0BrushSize(1, 1);

    m_panel->SpnCtrl_XGrid->SetRange(8, 128);
    m_panel->SpnCtrl_YGrid->SetRange(8, 128);
    m_panel->SpnCtrl_XGrid->SetValue(m_canvas->GetPacmanConfig().wallXSz);
    m_panel->SpnCtrl_YGrid->SetValue(m_canvas->GetPacmanConfig().wallYSz);
    m_panel->SpnCtrl_XGrid->Enable(true);
    m_panel->SpnCtrl_YGrid->Enable(true);
    m_isUpdatingUI = false;

    LoadMedalsFromCdromekIni();
    PopulateMusicDropdown();

    // Swap active panel inside the shared tools container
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

    // Focus the tools notebook tab automatically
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
    PopulateContentBrowserForLayer();

    if (m_statusBar) {
        m_statusBar->SetStatusText(wxString::Format(L"Režim úprav Assembly 0 / Houbař (%s) AKTIVOVÁN.", m_minigameName));
    }
}

void MiniGameAssembly0Editor::ExitEditMode() {
    if (!m_isActive) return;
    m_isActive = false;
    m_hasDragSnapshot = false;

    if (m_canvas) {
        m_canvas->cb_OnMga0CanvasAction = nullptr;
        m_canvas->cb_OnMga0CanvasMouseUp = nullptr;
        m_canvas->SetMga0EditMode(false);
        m_canvas->SetMga0SelectedCell(wxPoint(-1, -1));
        m_canvas->SetPacmanSelectedInspectorItem("none");
        m_canvas->Refresh(false);
    }
    if (m_panel) m_panel->Hide();
    if (cb_OnExitMinigameEdit) cb_OnExitMinigameEdit();
}

// ============================================================================
// Panel Event Bindings
// ============================================================================

void MiniGameAssembly0Editor::BindPanelEvents() {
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
            for (const auto& [id, lvl] : m_canvas->GetPacmanConfig().levels) {
                if (idx == sel) { lvlId = id; break; }
                idx++;
            }
            SetActiveLevelId(lvlId);
            m_selectedEntityType = 0;
            m_selectedEntityIndex = -1;
            m_selectedTpIndex = -1;
            RefreshAllUI();
            if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        }
        });

    m_panel->Btn_AddLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        Mga0Snapshot before = CaptureSnapshot();
        auto& cfg = m_canvas->GetPacmanConfigMutable();
        int newId = cfg.levels.empty() ? 1 : (cfg.levels.rbegin()->first + 1);

        // Seed a small starter room (walls '2' around walkable floor '1')
        PacmanLevel newLvl;
        newLvl.id = newId;
        newLvl.time = 60000;
        newLvl.maxCreats = 4;
        newLvl.plrX = 120;
        newLvl.plrY = 120;
        newLvl.plrDir = 3;
        for (int r = 0; r < 80; ++r) {
            newLvl.lines[r] = std::string(100, '0');
            newLvl.ontop[r] = std::string(100, '0');
        }
        for (int r = 1; r <= 12; ++r) {
            for (int c = 1; c <= 16; ++c) {
                newLvl.lines[r][c] = (r == 1 || r == 12 || c == 1 || c == 16) ? '2' : '1';
            }
        }
        cfg.levels[newId] = newLvl;
        cfg.numLevels = std::max(cfg.numLevels, newId);
        m_canvas->SetPacmanSelectedLevel(newId);

        Mga0Snapshot after = CaptureSnapshot();
        PushHistory("Přidání nové úrovně Assembly 0", before, after);
        RefreshAllUI();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh(false);
        });

    m_panel->Btn_DuplicateLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        int curId = GetActiveLevelId();
        auto& cfg = m_canvas->GetPacmanConfigMutable();
        if (!cfg.levels.count(curId)) return;

        Mga0Snapshot before = CaptureSnapshot();
        int newId = cfg.levels.rbegin()->first + 1;
        PacmanLevel copyLvl = cfg.levels[curId];
        copyLvl.id = newId;
        cfg.levels[newId] = copyLvl;
        cfg.numLevels = std::max(cfg.numLevels, newId);
        m_canvas->SetPacmanSelectedLevel(newId);

        Mga0Snapshot after = CaptureSnapshot();
        PushHistory("Duplikování úrovně Assembly 0", before, after);
        RefreshAllUI();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh(false);
        });

    m_panel->Btn_RemoveLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        int curId = GetActiveLevelId();
        auto& cfg = m_canvas->GetPacmanConfigMutable();
        if (cfg.levels.size() <= 1) {
            wxMessageBox(L"Nelze smazat poslední úroveň!", L"Upozornění", wxOK | wxICON_WARNING);
            return;
        }
        if (wxMessageBox(wxString::Format(L"Opravdu smazat úroveň %d?", curId), L"Smazat úroveň", wxYES_NO | wxICON_WARNING) != wxYES) return;

        Mga0Snapshot before = CaptureSnapshot();
        cfg.levels.erase(curId);
        // Reindex remaining levels sequentially starting at 1
        std::map<int, PacmanLevel> reindexed;
        int idx = 1;
        for (auto& [oldId, lvl] : cfg.levels) { lvl.id = idx; reindexed[idx++] = lvl; }
        cfg.levels = reindexed;
        cfg.numLevels = (int)cfg.levels.size();
        m_canvas->SetPacmanSelectedLevel(std::min(curId, cfg.numLevels));

        Mga0Snapshot after = CaptureSnapshot();
        PushHistory("Smazání úrovně Assembly 0", before, after);
        RefreshAllUI();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh(false);
        });

    m_panel->Btn_DeleteLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        int curId = GetActiveLevelId();
        if (wxMessageBox(wxString::Format(L"Vymazat celou mapu a objekty úrovně %d?", curId), L"Smazat mapu", wxYES_NO | wxICON_WARNING) != wxYES) return;

        Mga0Snapshot before = CaptureSnapshot();
        auto& lvl = m_canvas->GetPacmanConfigMutable().levels[curId];
        for (auto& [r, s] : lvl.lines) s.assign(s.size(), '0');
        for (auto& [r, s] : lvl.ontop) s.assign(s.size(), '0');
        lvl.creatures.clear();
        lvl.ontopData2.clear();

        Mga0Snapshot after = CaptureSnapshot();
        PushHistory("Vymazání mapy Assembly 0", before, after);
        RefreshAllUI();
        m_canvas->Refresh(false);
        });

    // --- Level limits, music & medals ---
    m_panel->SpnCtrl_TimeLimit->Bind(wxEVT_SPINCTRL, [this](wxSpinEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        Mga0Snapshot before = CaptureSnapshot();
        m_canvas->GetPacmanConfigMutable().levels[GetActiveLevelId()].time = m_panel->SpnCtrl_TimeLimit->GetValue();
        Mga0Snapshot after = CaptureSnapshot();
        PushHistory("Změna času úrovně (time)", before, after);
        RefreshLevelDropdown();
        });

    m_panel->SpnCtrl_MaxCreats->Bind(wxEVT_SPINCTRL, [this](wxSpinEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        Mga0Snapshot before = CaptureSnapshot();
        m_canvas->GetPacmanConfigMutable().levels[GetActiveLevelId()].maxCreats = m_panel->SpnCtrl_MaxCreats->GetValue();
        Mga0Snapshot after = CaptureSnapshot();
        PushHistory("Změna max. počtu potvor (maxcreats)", before, after);
        });

    m_panel->ChC_MusicFile->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        wxString sel = m_panel->ChC_MusicFile->GetStringSelection();
        Mga0Snapshot before = CaptureSnapshot();
        m_canvas->GetPacmanConfigMutable().music = (sel == L"--- Žádná ---") ? "" : sel.ToStdString();
        Mga0Snapshot after = CaptureSnapshot();
        PushHistory("Změna hudby (music)", before, after);
        });

    auto onMedalSpin = [this](wxSpinEvent&) {
        if (m_isUpdatingUI) return;
        Mga0Snapshot before = CaptureSnapshot();
        m_bronzeMedal = m_panel->SpnCtrl_BronzeMedal->GetValue();
        m_silverMedal = m_panel->SpnCtrl_SilverMedal->GetValue();
        m_goldMedal = m_panel->SpnCtrl_GoldMedal->GetValue();
        m_medalsDirty = true;
        Mga0Snapshot after = CaptureSnapshot();
        PushHistory("Změna medailí (medalsafter)", before, after);
        };
    m_panel->SpnCtrl_BronzeMedal->Bind(wxEVT_SPINCTRL, onMedalSpin);
    m_panel->SpnCtrl_SilverMedal->Bind(wxEVT_SPINCTRL, onMedalSpin);
    m_panel->SpnCtrl_GoldMedal->Bind(wxEVT_SPINCTRL, onMedalSpin);

    // --- Layer switcher, brush/grid sizing & visibility toggles ---
    m_panel->ChC_LayerType->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) {
        if (m_isUpdatingUI) return;
        m_activeLayer = m_panel->ChC_LayerType->GetSelection();
        if (m_activeLayer == 2 && m_toolMode != 0 && m_toolMode != 6) SetToolMode(6);
        else if (m_activeLayer == 3 && m_toolMode != 0 && m_toolMode != 7) SetToolMode(7);
        else if ((m_activeLayer == 0 || m_activeLayer == 1) && (m_toolMode == 6 || m_toolMode == 7)) SetToolMode(1);
        RefreshLayerNotebookPage();
        PopulateContentBrowserForLayer();
        });

    // Visual-only auto-edge preview (not written to INI)
    m_panel->ChcB_AutoEdge->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent& e) {
        if (m_canvas) m_canvas->SetPacmanShowAutoEdges(e.IsChecked());
        });

    m_panel->SpnCtrl_XSizeBrush->Bind(wxEVT_SPINCTRL, [this](wxSpinEvent&) {
        if (m_canvas) m_canvas->SetMga0BrushSize(std::max(1, m_panel->SpnCtrl_XSizeBrush->GetValue()), std::max(1, m_panel->SpnCtrl_YSizeBrush->GetValue()));
        });
    m_panel->SpnCtrl_YSizeBrush->Bind(wxEVT_SPINCTRL, [this](wxSpinEvent&) {
        if (m_canvas) m_canvas->SetMga0BrushSize(std::max(1, m_panel->SpnCtrl_XSizeBrush->GetValue()), std::max(1, m_panel->SpnCtrl_YSizeBrush->GetValue()));
        });

    auto onGridSpin = [this](wxSpinEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        Mga0Snapshot before = CaptureSnapshot();
        auto& cfg = m_canvas->GetPacmanConfigMutable();
        cfg.wallXSz = std::max(8, m_panel->SpnCtrl_XGrid->GetValue());
        cfg.wallYSz = std::max(8, m_panel->SpnCtrl_YGrid->GetValue());
        Mga0Snapshot after = CaptureSnapshot();
        PushHistory("Změna velikosti mřížky (WALLXSZ/WALLYSZ)", before, after);
        m_canvas->Refresh(false);
        };
    m_panel->SpnCtrl_XGrid->Bind(wxEVT_SPINCTRL, onGridSpin);
    m_panel->SpnCtrl_YGrid->Bind(wxEVT_SPINCTRL, onGridSpin);

    m_panel->ChB_MainLayer->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent& e) {
        if (m_canvas) m_canvas->SetPacmanShowGround(e.IsChecked());
        });
    m_panel->ChB_OnTopLayer->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent& e) {
        if (m_canvas) m_canvas->SetPacmanShowOntop(e.IsChecked());
        });
    m_panel->ChcB_ShowLinks->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent& e) {
        if (m_canvas) m_canvas->SetPacmanShowLinks(e.IsChecked());
        });

    // --- Page 2: Entity Inspector (0 = Player, 1 = Creatures) ---
    m_panel->ChC_EntitType->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        int sel = m_panel->ChC_EntitType->GetSelection();
        if (sel == wxNOT_FOUND) return;
        m_selectedEntityType = sel;

        const auto& lvl = m_canvas->GetPacmanConfig().levels.at(GetActiveLevelId());
        if (sel == 0) {
            m_selectedEntityIndex = -1;
            m_canvas->SetPacmanSelectedInspectorItem("player");
        }
        else if (sel == 1) {
            if (!lvl.creatures.empty()) {
                m_selectedEntityIndex = 0;
                m_canvas->SetPacmanSelectedInspectorItem("creature_0");
            }
            else {
                m_selectedEntityIndex = -2;
                m_canvas->SetPacmanSelectedInspectorItem("none");
            }
        }
        RefreshEntityInspectorUI();
        m_canvas->Refresh(false);
        });

    m_panel->ChC_Entit->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        int sel = m_panel->ChC_Entit->GetSelection();
        if (sel == wxNOT_FOUND) return;

        const auto& lvl = m_canvas->GetPacmanConfig().levels.at(GetActiveLevelId());
        if (m_selectedEntityType == 0) {
            m_selectedEntityIndex = -1;
            m_canvas->SetPacmanSelectedInspectorItem("player");
        }
        else if (m_selectedEntityType == 1 && sel < (int)lvl.creatures.size()) {
            m_selectedEntityIndex = sel;
            m_canvas->SetPacmanSelectedInspectorItem("creature_" + std::to_string(sel));
        }
        RefreshEntityInspectorUI();
        m_canvas->Refresh(false);
        });

    m_panel->ChC_PlayerOrient->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        Mga0Snapshot before = CaptureSnapshot();
        m_canvas->GetPacmanConfigMutable().levels[GetActiveLevelId()].plrDir = m_panel->ChC_PlayerOrient->GetSelection();
        Mga0Snapshot after = CaptureSnapshot();
        PushHistory("Změna směru hráče (plr_dir)", before, after);
        m_canvas->Refresh(false);
        });

    auto onEntPosSpin = [this](wxSpinEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        auto& lvl = m_canvas->GetPacmanConfigMutable().levels[GetActiveLevelId()];
        Mga0Snapshot before = CaptureSnapshot();
        if (m_selectedEntityType == 0 && m_selectedEntityIndex == -1) {
            lvl.plrX = m_panel->SpnCtrl_XPos->GetValue();
            lvl.plrY = m_panel->SpnCtrl_YPos->GetValue();
        }
        else if (m_selectedEntityType == 1 && m_selectedEntityIndex >= 0 && m_selectedEntityIndex < (int)lvl.creatures.size()) {
            lvl.creatures[m_selectedEntityIndex].x = m_panel->SpnCtrl_XPos->GetValue();
            lvl.creatures[m_selectedEntityIndex].y = m_panel->SpnCtrl_YPos->GetValue();
        }
        Mga0Snapshot after = CaptureSnapshot();
        PushHistory("Změna pozice entity Assembly 0", before, after);
        m_canvas->Refresh(false);
        };
    m_panel->SpnCtrl_XPos->Bind(wxEVT_SPINCTRL, onEntPosSpin);
    m_panel->SpnCtrl_YPos->Bind(wxEVT_SPINCTRL, onEntPosSpin);

    m_panel->SpnCtrl_EntitSpeed->Bind(wxEVT_SPINCTRL, [this](wxSpinEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        auto& cfg = m_canvas->GetPacmanConfigMutable();
        const auto& lvl = cfg.levels.at(GetActiveLevelId());
        int targetType = (m_selectedEntityType == 0) ? cfg.plrcrType :
            ((m_selectedEntityIndex >= 0 && m_selectedEntityIndex < (int)lvl.creatures.size()) ? lvl.creatures[m_selectedEntityIndex].type : -1);
        if (targetType < 0) return;

        Mga0Snapshot before = CaptureSnapshot();
        cfg.creatSpeeds[targetType] = m_panel->SpnCtrl_EntitSpeed->GetValue();
        Mga0Snapshot after = CaptureSnapshot();
        PushHistory("Změna rychlosti entity (creat_speed)", before, after);
        });

    m_panel->Btn_DeleteEntit->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        int prev = m_activeLayer; m_activeLayer = 2;
        DeleteSelected();
        m_activeLayer = prev;
        });

    // --- Page 3: Teleport destination links (ontop_data2) ---
    m_panel->ChC_ActiveEntite->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        int sel = m_panel->ChC_ActiveEntite->GetSelection();
        if (sel != wxNOT_FOUND) {
            m_selectedTpIndex = sel;
            m_canvas->SetPacmanSelectedInspectorItem("teleport_" + std::to_string(sel));
            if (m_panel->LstB_LinksPointsList->GetCount() > (unsigned int)sel) {
                m_panel->LstB_LinksPointsList->SetSelection(sel);
            }
            const auto& lvl = m_canvas->GetPacmanConfig().levels.at(GetActiveLevelId());
            if (lvl.ontopData2.count(sel)) {
                m_isUpdatingUI = true;
                m_panel->SpnCtrl_TargetX->SetValue(lvl.ontopData2.at(sel).first);
                m_panel->SpnCtrl_TargetY->SetValue(lvl.ontopData2.at(sel).second);
                m_isUpdatingUI = false;
            }
            m_canvas->Refresh(false);
        }
        });

    m_panel->LstB_LinksPointsList->Bind(wxEVT_LISTBOX, [this](wxCommandEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        int sel = m_panel->LstB_LinksPointsList->GetSelection();
        if (sel != wxNOT_FOUND) {
            m_selectedTpIndex = sel;
            m_isUpdatingUI = true;
            if (m_panel->ChC_ActiveEntite->GetCount() > (unsigned int)sel) m_panel->ChC_ActiveEntite->SetSelection(sel);
            const auto& lvl = m_canvas->GetPacmanConfig().levels.at(GetActiveLevelId());
            if (lvl.ontopData2.count(sel)) {
                m_panel->SpnCtrl_TargetX->SetValue(lvl.ontopData2.at(sel).first);
                m_panel->SpnCtrl_TargetY->SetValue(lvl.ontopData2.at(sel).second);
            }
            m_isUpdatingUI = false;
            m_canvas->SetPacmanSelectedInspectorItem("teleport_" + std::to_string(sel));
            m_canvas->Refresh(false);
        }
        });

    m_panel->Btn_AddLinkOrWay->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas || m_selectedTpIndex < 0) return;
        int tx = m_panel->SpnCtrl_TargetX->GetValue();
        int ty = m_panel->SpnCtrl_TargetY->GetValue();
        if (GetLayerCell(GetActiveLevelId(), false, tx, ty) != '1') {
            wxMessageBox(L"Cíl teleportu lze nastavit pouze na trávu (podlaha '1' z Vrstvy 1)!", L"Neplatné umístění", wxOK | wxICON_WARNING);
            return;
        }
        Mga0Snapshot before = CaptureSnapshot();
        m_canvas->GetPacmanConfigMutable().levels[GetActiveLevelId()].ontopData2[m_selectedTpIndex] = { tx, ty };
        Mga0Snapshot after = CaptureSnapshot();
        PushHistory("Nastavení cíle teleportu", before, after);
        RefreshTeleportListUI();
        m_canvas->Refresh(false);
        });

    m_panel->Btn_RemovePath->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas || m_selectedTpIndex < 0) return;
        Mga0Snapshot before = CaptureSnapshot();
        m_canvas->GetPacmanConfigMutable().levels[GetActiveLevelId()].ontopData2.erase(m_selectedTpIndex);
        Mga0Snapshot after = CaptureSnapshot();
        PushHistory("Smazání cíle teleportu", before, after);
        RefreshTeleportListUI();
        m_canvas->Refresh(false);
        });

    // --- Embedded PropertyGrid ([general]) ---
    m_panel->PG_FilesAndProperties->Bind(wxEVT_PG_CHANGED, [this](wxPropertyGridEvent& e) {
        if (m_isUpdatingUI || !m_canvas) return;
        wxPGProperty* prop = e.GetProperty();
        if (!prop) return;
        std::string key = prop->GetName().ToStdString();
        Mga0Snapshot before = CaptureSnapshot();
        auto& cfg = m_canvas->GetPacmanConfigMutable();
        if (key == "startlevel") cfg.startLevel = prop->GetValue().GetInteger();
        else if (key == "creatchgtime") cfg.creatChgTime = prop->GetValue().GetInteger();
        else if (key == "creataddtime") cfg.creatAddTime = prop->GetValue().GetInteger();
        Mga0Snapshot after = CaptureSnapshot();
        PushHistory("Změna vlastnosti Assembly 0: " + key, before, after);
        m_canvas->Refresh(false);
        });
}

// ============================================================================
// Master INI Medal Persistence
// ============================================================================

void MiniGameAssembly0Editor::LoadMedalsFromCdromekIni() {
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
            ToLowerAsciiMga0(curSec);
        }
        else if (curSec == "pacman") {
            size_t eq = trimmed.find('=');
            if (eq != std::string::npos) {
                std::string k = trimmed.substr(0, eq);
                std::string v = trimmed.substr(eq + 1);
                ToLowerAsciiMga0(k);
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

void MiniGameAssembly0Editor::SaveMedalsToCdromekIni() {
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
            ToLowerAsciiMga0(curSec);
            lines.push_back(line);
            continue;
        }
        if (curSec.find("pacman") == 0) {
            size_t eq = trimmed.find('=');
            if (eq != std::string::npos && trimmed[0] != ';') {
                std::string k = trimmed.substr(0, eq);
                ToLowerAsciiMga0(k);
                if (k == "medalsafter") { lines.push_back("medalsafter=" + medalsVal); continue; }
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

// ============================================================================
// UI Synchronization & Content Browser
// ============================================================================

void MiniGameAssembly0Editor::RefreshAllUI() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;

    std::string relPath = PacmanEncoder::ResolveValidatedRelativePath(
        m_minigameName, m_projectManager->GetCurrentProject().projectRoot / "Edit",
        m_projectManager->GetCurrentProject().cdrIssue);
    m_panel->Txt_ActiveFileTitle->SetLabel(wxString::Format(L"Aktivní soubor: %s", std::filesystem::path(relPath).filename().string()));

    m_panel->SpnCtrl_BronzeMedal->SetValue(m_bronzeMedal);
    m_panel->SpnCtrl_SilverMedal->SetValue(m_silverMedal);
    m_panel->SpnCtrl_GoldMedal->SetValue(m_goldMedal);

    m_panel->SpnCtrl_XGrid->SetValue(m_canvas->GetPacmanConfig().wallXSz);
    m_panel->SpnCtrl_YGrid->SetValue(m_canvas->GetPacmanConfig().wallYSz);

    int curId = GetActiveLevelId();
    if (m_canvas->GetPacmanConfig().levels.count(curId)) {
        const auto& lvl = m_canvas->GetPacmanConfig().levels.at(curId);
        m_panel->SpnCtrl_TimeLimit->SetValue(lvl.time);
        m_panel->SpnCtrl_MaxCreats->SetValue(lvl.maxCreats);
    }

    m_panel->ChcB_AutoEdge->SetValue(m_canvas->GetPacmanShowAutoEdges());
    m_panel->ChB_MainLayer->SetValue(m_canvas->GetPacmanShowGround());
    m_panel->ChB_OnTopLayer->SetValue(m_canvas->GetPacmanShowOntop());
    m_panel->ChcB_ShowLinks->SetValue(m_canvas->GetPacmanShowLinks());
    m_isUpdatingUI = false;

    RefreshLevelDropdown();
    RefreshLayerNotebookPage();
    RefreshEntityInspectorUI();
    RefreshTeleportListUI();
    RefreshFilesAndPropertiesGrid();
}

void MiniGameAssembly0Editor::RefreshLevelDropdown() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;
    m_panel->ChC_LevelSelect->Clear();
    int activeId = GetActiveLevelId(), selIdx = 0, idx = 0;
    for (const auto& [id, lvl] : m_canvas->GetPacmanConfig().levels) {
        m_panel->ChC_LevelSelect->Append(wxString::Format(L"Úroveň %d (Čas: %d ms | Potvor: %zu)", id, lvl.time, lvl.creatures.size()));
        if (id == activeId) selIdx = idx;
        idx++;
    }
    if (m_panel->ChC_LevelSelect->GetCount() > 0) m_panel->ChC_LevelSelect->SetSelection(selIdx);
    m_isUpdatingUI = false;
}

void MiniGameAssembly0Editor::RefreshLayerNotebookPage() {
    if (!m_panel) return;
    m_isUpdatingUI = true;
    m_panel->ChC_LayerType->SetSelection(m_activeLayer);

    if (m_activeLayer == 0) {
        m_panel->SB_ToolsNotebook->SetSelection(0);
        m_panel->TxtCtrl_Ini->SetValue(wxString::Format(L"Podlaha/Zeď znak '%c'", m_selectedGroundChar));
        m_panel->Txt_OnTopTitle->SetLabel(L"Auto-okraje/stíny se generují pouze vizuálně pro podlahu ('1').");
    }
    else if (m_activeLayer == 1) {
        m_panel->SB_ToolsNotebook->SetSelection(0);
        m_panel->TxtCtrl_Ini->SetValue(wxString::Format(L"Ontop objekt znak '%c'", m_selectedOntopChar));
        m_panel->Txt_OnTopTitle->SetLabel(wxString::Format(L"Vybraný objekt ONTOP: '%c'", m_selectedOntopChar));
    }
    else if (m_activeLayer == 2) {
        m_panel->SB_ToolsNotebook->SetSelection(1);
        m_panel->TxtCtrl_Ini->SetValue(wxString::Format(L"Entita Typ %d", m_selectedCreatureTypeToPlace));
    }
    else if (m_activeLayer == 3) {
        m_panel->SB_ToolsNotebook->SetSelection(2);
        m_panel->TxtCtrl_Ini->SetValue(L"Klikněte na Teleport (T#) a pak na cílovou buňku");
    }
    m_panel->Layout();
    if (m_toolsContainer) { m_toolsContainer->Layout(); m_toolsContainer->FitInside(); }
    m_isUpdatingUI = false;
}

void MiniGameAssembly0Editor::RefreshEntityInspectorUI() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;
    m_panel->ChC_Entit->Clear();

    int curId = GetActiveLevelId();
    const auto& cfg = m_canvas->GetPacmanConfig();
    if (cfg.levels.count(curId)) {
        const auto& lvl = cfg.levels.at(curId);
        if (m_selectedEntityType > 1) m_selectedEntityType = 0;
        m_panel->ChC_EntitType->SetSelection(m_selectedEntityType);

        if (m_selectedEntityType == 0) {
            m_selectedEntityIndex = -1;
            m_panel->ChC_Entit->Append(wxString::Format(L"Hráč (Pacman) [%d, %d]", lvl.plrX, lvl.plrY));
            m_panel->ChC_Entit->SetSelection(0);
            m_panel->ChC_PlayerOrient->Enable(true);
            m_panel->ChC_PlayerOrient->SetSelection(std::clamp(lvl.plrDir, 0, 3));
            m_panel->SpnCtrl_XPos->Enable(true);
            m_panel->SpnCtrl_YPos->Enable(true);
            m_panel->SpnCtrl_EntitSpeed->Enable(true);
            m_panel->SpnCtrl_XPos->SetValue(lvl.plrX);
            m_panel->SpnCtrl_YPos->SetValue(lvl.plrY);
            m_panel->SpnCtrl_EntitSpeed->SetValue(cfg.creatSpeeds.count(cfg.plrcrType) ? cfg.creatSpeeds.at(cfg.plrcrType) : 11);
            m_panel->Btn_DeleteEntit->Enable(false);
        }
        else {
            m_panel->ChC_PlayerOrient->Enable(false);
            if (m_selectedEntityIndex >= (int)lvl.creatures.size()) {
                m_selectedEntityIndex = lvl.creatures.empty() ? -2 : (int)lvl.creatures.size() - 1;
            }
            if (lvl.creatures.empty() || m_selectedEntityIndex < 0) {
                m_panel->ChC_Entit->Append(L"--- Žádné potvory v úrovni ---");
                m_panel->ChC_Entit->SetSelection(0);
                m_panel->SpnCtrl_XPos->Enable(false);
                m_panel->SpnCtrl_YPos->Enable(false);
                m_panel->SpnCtrl_EntitSpeed->Enable(false);
                m_panel->Btn_DeleteEntit->Enable(false);
            }
            else {
                for (size_t i = 0; i < lvl.creatures.size(); ++i) {
                    m_panel->ChC_Entit->Append(wxString::Format(L"Potvora #%zu (Typ %d) [%d, %d]", i, lvl.creatures[i].type, lvl.creatures[i].x, lvl.creatures[i].y));
                }
                m_panel->ChC_Entit->SetSelection(m_selectedEntityIndex);
                const auto& cr = lvl.creatures[m_selectedEntityIndex];
                m_panel->SpnCtrl_XPos->Enable(true);
                m_panel->SpnCtrl_YPos->Enable(true);
                m_panel->SpnCtrl_EntitSpeed->Enable(true);
                m_panel->SpnCtrl_XPos->SetValue(cr.x);
                m_panel->SpnCtrl_YPos->SetValue(cr.y);
                m_panel->SpnCtrl_EntitSpeed->SetValue(cfg.creatSpeeds.count(cr.type) ? cfg.creatSpeeds.at(cr.type) : 5);
                m_panel->Btn_DeleteEntit->Enable(true);
            }
        }
    }
    m_isUpdatingUI = false;
}

void MiniGameAssembly0Editor::RefreshTeleportListUI() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;
    m_panel->ChC_ActiveEntite->Clear();
    m_panel->LstB_LinksPointsList->Clear();

    int curId = GetActiveLevelId();
    if (m_canvas->GetPacmanConfig().levels.count(curId)) {
        const auto& lvl = m_canvas->GetPacmanConfig().levels.at(curId);
        // Enumerate teleport tiles ('3') in scanline order to match ontop_data2_N indices
        int tpIdx = 0;
        for (const auto& [y, line] : lvl.ontop) {
            for (int x = 0; x < (int)line.length(); ++x) {
                if (line[x] == '3') {
                    m_panel->ChC_ActiveEntite->Append(wxString::Format(L"Teleport T%d [%d, %d]", tpIdx, x, y));
                    wxString destStr = L"[Nenastaveno]";
                    if (lvl.ontopData2.count(tpIdx)) {
                        auto d = lvl.ontopData2.at(tpIdx);
                        destStr = wxString::Format("[%d, %d]", d.first, d.second);
                    }
                    m_panel->LstB_LinksPointsList->Append(wxString::Format(L"T%d [%d,%d] -> %s", tpIdx, x, y, destStr));
                    tpIdx++;
                }
            }
        }
        if (m_selectedTpIndex >= 0 && m_selectedTpIndex < tpIdx) {
            m_panel->ChC_ActiveEntite->SetSelection(m_selectedTpIndex);
            m_panel->LstB_LinksPointsList->SetSelection(m_selectedTpIndex);
        }
    }
    m_isUpdatingUI = false;
}

void MiniGameAssembly0Editor::RefreshFilesAndPropertiesGrid() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;
    wxPropertyGrid* pg = m_panel->PG_FilesAndProperties;
    pg->Clear();

    const auto& cfg = m_canvas->GetPacmanConfig();
    wxPGProperty* catGen = pg->Append(new wxPropertyCategory(L"Sekce [general] (INI parametry)", "mga0_cat_gen"));
    pg->AppendIn(catGen, new wxIntProperty("numlevels", "numlevels", cfg.numLevels))->Enable(false);
    pg->AppendIn(catGen, new wxIntProperty("startlevel", "startlevel", cfg.startLevel));
    pg->AppendIn(catGen, new wxIntProperty("creatchgtime (ms)", "creatchgtime", cfg.creatChgTime));
    pg->AppendIn(catGen, new wxIntProperty("creataddtime (ms)", "creataddtime", cfg.creatAddTime));
    m_isUpdatingUI = false;
}

void MiniGameAssembly0Editor::PopulateContentBrowserForLayer() {
    if (!m_contentBrowser || !m_canvas) return;
    m_contentBrowser->DeleteAllItems();
    m_browserMeta.clear();

    wxImageList* imgList = new wxImageList(64, 64, true);
    const auto& cfg = m_canvas->GetPacmanConfig();
    wxColour cbBg = m_contentBrowser->GetBackgroundColour();

    auto makeThumb = [&](const std::vector<wxBitmap>& srcBmps, int frameIdx, const wxString& fallbackTxt, const wxColour& boxCol = wxColour(200, 120, 50)) -> wxBitmap {
        wxBitmap bmp(64, 64, 24);
        wxMemoryDC dc(bmp);
        dc.SetBackground(wxBrush(cbBg));
        dc.Clear();
        if (frameIdx >= 0 && frameIdx < (int)srcBmps.size() && srcBmps[frameIdx].IsOk()) {
            int bw = srcBmps[frameIdx].GetWidth(), bh = srcBmps[frameIdx].GetHeight();
            dc.DrawBitmap(srcBmps[frameIdx], (64 - bw) / 2, (64 - bh) / 2, true);
        }
        else {
            dc.SetPen(wxPen(boxCol, 2));
            dc.SetBrush(wxBrush(wxColour(boxCol.Red() / 3, boxCol.Green() / 3, boxCol.Blue() / 3)));
            dc.DrawRectangle(8, 8, 48, 48);
            dc.SetFont(wxFont(9, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD));
            dc.SetTextForeground(*wxWHITE);
            wxSize ts = dc.GetTextExtent(fallbackTxt);
            dc.DrawText(fallbackTxt, (64 - ts.GetWidth()) / 2, (64 - ts.GetHeight()) / 2);
        }
        dc.SelectObject(wxNullBitmap);
        return bmp;
        };

    if (m_activeLayer == 0) {
        const auto& mainBmps = m_canvas->GetPacmanMainBmps();
        m_browserMeta.push_back({ 0, '1', 0, 6, L"'1' - Podlaha (Auto-stíny)" });
        imgList->Add(makeThumb(mainBmps, 6, "1"));

        int numWalls = std::max(1, cfg.gfxWalls);
        for (int w = 0; w < numWalls; ++w) {
            char c = (w < 8) ? static_cast<char>('2' + w) : static_cast<char>('a' + (w - 8));
            int fr = cfg.gfxWall0 + w;
            m_browserMeta.push_back({ 0, c, 0, fr, wxString::Format(L"'%c' - Zeď %d [GFX %d]", c, w, fr) });
            imgList->Add(makeThumb(mainBmps, fr, wxString::Format("%c", c)));
        }
    }
    else if (m_activeLayer == 1 || m_activeLayer == 3) {
        const auto& ontopBmps = m_canvas->GetPacmanOntopBmps();
        static const char* ontopNames[16] = {
            "Houba", "Jedovatá houba", "Teleport (T#)", "Domov / Spawn (SPAWN)",
            "Keř 1", "Keř 2", "Keř 3", "Plot 1", "Plot 2", "Plot 3", "Plot 4",
            "Plot 5", "Plot 6", "Plot 7", "Plot 8", "Zeď pro potvory (@)"
        };
        for (size_t i = 0; i < cfg.ontopMap.size(); ++i) {
            char c = (i == 10) ? '~' : static_cast<char>('1' + i);
            wxString name = (i < 16) ? wxString::FromUTF8(ontopNames[i]) : wxString::Format(L"Objekt %zu", i);
            m_browserMeta.push_back({ 1, c, 0, cfg.ontopMap[i], wxString::Format(L"'%c' - %s [GFX %d]", c, name, cfg.ontopMap[i]) });
            if (c == '4') imgList->Add(makeThumb(ontopBmps, -1, "SPAWN", wxColour(255, 110, 40)));
            else if (c == '@') imgList->Add(makeThumb(ontopBmps, -1, "M-ZEĎ", wxColour(180, 70, 255)));
            else imgList->Add(makeThumb(ontopBmps, cfg.ontopMap[i], wxString::Format("%c", c)));
        }
    }
    else if (m_activeLayer == 2) {
        const auto& crBmps = m_canvas->GetPacmanCreatureBmps();
        for (const auto& [crType, spd] : cfg.creatSpeeds) {
            if (crType == 13 || crType == 14 || crType >= 19) continue; // Base creature types 15..18 only
            int fr = 40;
            if (crType == 15) fr = 58;
            else if (crType == 16) fr = 53;
            else if (crType == 17) fr = 48;
            else if (crType == 18) fr = 40;
            m_browserMeta.push_back({ 2, '0', crType, fr, wxString::Format(L"Potvora Typ %d (Rychlost: %d)", crType, spd) });
            imgList->Add(makeThumb(crBmps, fr, wxString::Format("ID:%d", crType)));
        }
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

void MiniGameAssembly0Editor::OnContentBrowserItemSelected(long itemIndex) {
    if (itemIndex < 0 || itemIndex >= (long)m_browserMeta.size() || m_isUpdatingUI) return;
    const auto& meta = m_browserMeta[itemIndex];
    if (meta.category == 0) {
        m_selectedGroundChar = meta.iniChar;
        if (m_toolMode == 0) SetToolMode(1);
    }
    else if (meta.category == 1) {
        m_selectedOntopChar = meta.iniChar;
        if (m_toolMode == 0) SetToolMode(1);
    }
    else if (meta.category == 2) {
        m_selectedCreatureTypeToPlace = meta.entityType;
        m_selectedEntityType = 1;
        RefreshEntityInspectorUI();
        SetToolMode(6);
    }
    RefreshLayerNotebookPage();
}

// ============================================================================
// Grid Access, Flood Fill & Canvas Interaction
// ============================================================================

char MiniGameAssembly0Editor::GetLayerCell(int levelId, bool isOntop, int gX, int gY) const {
    if (!m_canvas || gX < 0 || gY < 0) return '0';
    const auto& lvls = m_canvas->GetPacmanConfig().levels;
    if (!lvls.count(levelId)) return '0';
    const auto& layer = isOntop ? lvls.at(levelId).ontop : lvls.at(levelId).lines;
    if (layer.count(gY) && gX < (int)layer.at(gY).size()) return layer.at(gY)[gX];
    return '0';
}

// Writes a cell value, enforcing ground-only placement for Ontop objects and remapping teleport indices by coordinate.
void MiniGameAssembly0Editor::SetLayerCell(int levelId, bool isOntop, int gX, int gY, char val) {
    if (!m_canvas || gX < 0 || gY < 0 || gX >= 100 || gY >= 80) return;
    auto& lvl = m_canvas->GetPacmanConfigMutable().levels[levelId];
    auto& layer = isOntop ? lvl.ontop : lvl.lines;
    if (!layer.count(gY)) layer[gY] = std::string(100, '0');
    if (gX >= (int)layer[gY].size()) layer[gY].resize(100, '0');

    char oldVal = layer[gY][gX];
    if (oldVal == val) return;

    if (isOntop && val != '0' && GetLayerCell(levelId, false, gX, gY) != '1') return;

    // Preserve teleport destination links by (x, y) when adding or removing teleport tiles ('3')
    if (isOntop && (oldVal == '3' || val == '3')) {
        std::map<std::pair<int, int>, std::pair<int, int>> savedLinks;
        int oldIdx = 0;
        for (const auto& [y, line] : lvl.ontop) {
            for (int x = 0; x < (int)line.size(); ++x) {
                if (line[x] == '3') {
                    if (lvl.ontopData2.count(oldIdx)) savedLinks[{x, y}] = lvl.ontopData2[oldIdx];
                    oldIdx++;
                }
            }
        }

        layer[gY][gX] = val;

        lvl.ontopData2.clear();
        int newIdx = 0;
        for (const auto& [y, line] : lvl.ontop) {
            for (int x = 0; x < (int)line.size(); ++x) {
                if (line[x] == '3') {
                    if (savedLinks.count({ x, y })) lvl.ontopData2[newIdx] = savedLinks[{x, y}];
                    newIdx++;
                }
            }
        }
        return;
    }

    layer[gY][gX] = val;
}

void MiniGameAssembly0Editor::FloodFillLayer(int levelId, bool isOntop, int startX, int startY, char replacement) {
    if (isOntop && replacement != '0' && GetLayerCell(levelId, false, startX, startY) != '1') return;
    char target = GetLayerCell(levelId, isOntop, startX, startY);
    if (target == replacement) return;
    std::queue<wxPoint> q;
    q.push(wxPoint(startX, startY));
    SetLayerCell(levelId, isOntop, startX, startY, replacement);

    const int dx[4] = { 1, -1, 0, 0 }, dy[4] = { 0, 0, 1, -1 };
    while (!q.empty()) {
        wxPoint p = q.front(); q.pop();
        for (int d = 0; d < 4; ++d) {
            int nx = p.x + dx[d], ny = p.y + dy[d];
            if (nx >= 0 && nx < 100 && ny >= 0 && ny < 80 && GetLayerCell(levelId, isOntop, nx, ny) == target) {
                if (isOntop && replacement != '0' && GetLayerCell(levelId, false, nx, ny) != '1') continue;
                SetLayerCell(levelId, isOntop, nx, ny, replacement);
                q.push(wxPoint(nx, ny));
            }
        }
    }
}

int MiniGameAssembly0Editor::FindTeleportIndexAt(const PacmanLevel& lvl, int gX, int gY) const {
    int tpIdx = 0;
    for (const auto& [y, line] : lvl.ontop) {
        for (int x = 0; x < (int)line.size(); ++x) {
            if (line[x] == '3') {
                if (x == gX && y == gY) return tpIdx;
                tpIdx++;
            }
        }
    }
    return -1;
}

void MiniGameAssembly0Editor::HandleCanvasAction(int gX, int gY, float worldX, float worldY, bool isRightClick, bool isDrag) {
    if (!m_canvas || !m_isActive) return;
    int curId = GetActiveLevelId();

    if (isRightClick) {
        m_selectedTpIndex = -1;
        m_canvas->SetMga0SelectedCell(wxPoint(-1, -1));
        m_canvas->SetPacmanSelectedInspectorItem("none");
        m_canvas->Refresh(false);
        return;
    }

    if (gX < 0 || gY < 0 || gX >= 100 || gY >= 80) return;
    auto& lvl = m_canvas->GetPacmanConfigMutable().levels[curId];

    auto selectInCB = [&](int category, char iniChar, int entityType) {
        if (!m_contentBrowser) return;
        m_isUpdatingUI = true;
        long sel = m_contentBrowser->GetNextItem(-1, wxLIST_NEXT_ALL, wxLIST_STATE_SELECTED);
        while (sel != -1) {
            m_contentBrowser->SetItemState(sel, 0, wxLIST_STATE_SELECTED | wxLIST_STATE_FOCUSED);
            sel = m_contentBrowser->GetNextItem(sel, wxLIST_NEXT_ALL, wxLIST_STATE_SELECTED);
        }
        for (size_t i = 0; i < m_browserMeta.size(); ++i) {
            bool match = (m_browserMeta[i].category == category) &&
                ((category == 2) ? (m_browserMeta[i].entityType == entityType) : (m_browserMeta[i].iniChar == iniChar));
            if (match) {
                m_contentBrowser->SetItemState((long)i, wxLIST_STATE_SELECTED | wxLIST_STATE_FOCUSED, wxLIST_STATE_SELECTED | wxLIST_STATE_FOCUSED);
                m_contentBrowser->EnsureVisible((long)i);
                break;
            }
        }
        m_isUpdatingUI = false;
        };

    // Layer 2: Entities (Player & Creatures — restricted to ground '1')
    if (m_activeLayer == 2) {
        if (m_toolMode == 0 && !isDrag) {
            if (std::hypot(worldX - lvl.plrX, worldY - lvl.plrY) < 20.0) {
                m_selectedEntityType = 0;
                m_selectedEntityIndex = -1;
                m_canvas->SetPacmanSelectedInspectorItem("player");
                RefreshEntityInspectorUI();
                m_canvas->Refresh(false);
                return;
            }
            for (size_t i = 0; i < lvl.creatures.size(); ++i) {
                if (std::hypot(worldX - lvl.creatures[i].x, worldY - lvl.creatures[i].y) < 20.0) {
                    m_selectedEntityType = 1;
                    m_selectedEntityIndex = (int)i;
                    m_selectedCreatureTypeToPlace = lvl.creatures[i].type;
                    m_canvas->SetPacmanSelectedInspectorItem("creature_" + std::to_string(i));
                    selectInCB(2, '0', lvl.creatures[i].type);
                    RefreshEntityInspectorUI();
                    RefreshLayerNotebookPage();
                    m_canvas->Refresh(false);
                    return;
                }
            }
            m_canvas->SetPacmanSelectedInspectorItem("none");
            m_canvas->Refresh(false);
            return;
        }

        if (m_toolMode == 2 && !isDrag) {
            for (size_t i = 0; i < lvl.creatures.size(); ++i) {
                if (std::hypot(worldX - lvl.creatures[i].x, worldY - lvl.creatures[i].y) < 20.0) {
                    Mga0Snapshot before = CaptureSnapshot();
                    lvl.creatures.erase(lvl.creatures.begin() + i);
                    m_selectedEntityIndex = -2;
                    m_canvas->SetPacmanSelectedInspectorItem("none");
                    Mga0Snapshot after = CaptureSnapshot();
                    PushHistory("Smazání potvory gumou", before, after);
                    RefreshEntityInspectorUI();
                    RefreshLevelDropdown();
                    m_canvas->Refresh(false);
                    return;
                }
            }
            return;
        }

        if (m_toolMode == 6) {
            int tileW = std::max(1, m_canvas->GetPacmanConfig().wallXSz);
            int px = m_canvas->IsMga0SnapEnabled() ? (gX * tileW + tileW / 2) : (int)std::round(worldX);
            int py = m_canvas->IsMga0SnapEnabled() ? (gY * tileW + tileW / 2) : (int)std::round(worldY);

            if (!isDrag && !m_hasDragSnapshot) {
                m_dragStartSnapshot = CaptureSnapshot();
                m_hasDragSnapshot = true;
            }

            if (m_selectedEntityType == 0) {
                if (GetLayerCell(curId, false, gX, gY) != '1') {
                    if (!isDrag) {
                        m_hasDragSnapshot = false;
                        wxMessageBox(L"Hráče lze umístit pouze na trávu (podlaha '1' z Vrstvy 1)!", L"Neplatné umístění", wxOK | wxICON_WARNING);
                    }
                    return;
                }
                m_selectedEntityIndex = -1;
                lvl.plrX = px;
                lvl.plrY = py;
                m_canvas->SetPacmanSelectedInspectorItem("player");
                RefreshEntityInspectorUI();
                m_canvas->Refresh(false);
                return;
            }

            if (isDrag) {
                if (GetLayerCell(curId, false, gX, gY) != '1') return;
                if (m_selectedEntityIndex >= 0 && m_selectedEntityIndex < (int)lvl.creatures.size()) {
                    lvl.creatures[m_selectedEntityIndex].x = px;
                    lvl.creatures[m_selectedEntityIndex].y = py;
                    RefreshEntityInspectorUI();
                }
                return;
            }

            for (size_t i = 0; i < lvl.creatures.size(); ++i) {
                if (std::hypot(worldX - lvl.creatures[i].x, worldY - lvl.creatures[i].y) < 20.0) {
                    m_selectedEntityIndex = (int)i;
                    m_selectedCreatureTypeToPlace = lvl.creatures[i].type;
                    m_canvas->SetPacmanSelectedInspectorItem("creature_" + std::to_string(i));
                    selectInCB(2, '0', lvl.creatures[i].type);
                    RefreshEntityInspectorUI();
                    return;
                }
            }

            if (GetLayerCell(curId, false, gX, gY) != '1') {
                m_hasDragSnapshot = false;
                wxMessageBox(L"Entitu lze umístit pouze na trávu (podlaha '1' z Vrstvy 1)!", L"Neplatné umístění", wxOK | wxICON_WARNING);
                return;
            }

            PacmanCreature nc{ m_selectedCreatureTypeToPlace, px, py, 0 };
            lvl.creatures.push_back(nc);
            m_selectedEntityIndex = (int)lvl.creatures.size() - 1;
            m_canvas->SetPacmanSelectedInspectorItem("creature_" + std::to_string(m_selectedEntityIndex));
            RefreshEntityInspectorUI();
            RefreshLevelDropdown();
            return;
        }
        return;
    }

    // Layer 3: Teleport destination links (targets restricted to ground '1')
    if (m_activeLayer == 3) {
        if (m_toolMode == 0 && !isDrag) {
            int hitTp = FindTeleportIndexAt(lvl, gX, gY);
            if (hitTp >= 0) {
                m_selectedTpIndex = hitTp;
                m_canvas->SetPacmanSelectedInspectorItem("teleport_" + std::to_string(hitTp));
                RefreshTeleportListUI();
            }
            else {
                m_selectedTpIndex = -1;
                m_canvas->SetPacmanSelectedInspectorItem("none");
            }
            m_canvas->Refresh(false);
            return;
        }

        if (m_toolMode == 2 && !isDrag) {
            int hitTp = FindTeleportIndexAt(lvl, gX, gY);
            if (hitTp >= 0 && lvl.ontopData2.count(hitTp)) {
                Mga0Snapshot before = CaptureSnapshot();
                lvl.ontopData2.erase(hitTp);
                Mga0Snapshot after = CaptureSnapshot();
                PushHistory("Smazání vazby teleportu gumou", before, after);
                RefreshTeleportListUI();
                m_canvas->Refresh(false);
            }
            return;
        }

        if (m_toolMode == 7 && !isDrag) {
            int hitTp = FindTeleportIndexAt(lvl, gX, gY);
            if (hitTp >= 0) {
                m_selectedTpIndex = hitTp;
                m_canvas->SetPacmanSelectedInspectorItem("teleport_" + std::to_string(hitTp));
                RefreshTeleportListUI();
                if (m_statusBar) m_statusBar->SetStatusText(wxString::Format(L"Vybrán Teleport T%d. Nyní klikněte na cílovou buňku!", hitTp));
            }
            else if (m_selectedTpIndex >= 0) {
                if (GetLayerCell(curId, false, gX, gY) != '1') {
                    wxMessageBox(L"Cíl teleportu lze umístit pouze na trávu (podlaha '1' z Vrstvy 1)!", L"Neplatné umístění", wxOK | wxICON_WARNING);
                    return;
                }
                Mga0Snapshot before = CaptureSnapshot();
                lvl.ontopData2[m_selectedTpIndex] = { gX, gY };
                Mga0Snapshot after = CaptureSnapshot();
                PushHistory("Propojení cíle teleportu", before, after);
                RefreshTeleportListUI();
            }
            m_canvas->Refresh(false);
            return;
        }
        return;
    }

    // Layer 0 (Ground/Walls) & Layer 1 (Ontop)
    bool isOntop = (m_activeLayer == 1);

    if (m_toolMode == 0 && !isDrag) {
        m_canvas->SetMga0SelectedCell(wxPoint(gX, gY));
        char cellChar = GetLayerCell(curId, isOntop, gX, gY);
        if (cellChar != '0') {
            if (isOntop) m_selectedOntopChar = cellChar;
            else m_selectedGroundChar = cellChar;
            selectInCB(isOntop ? 1 : 0, cellChar, 0);
            RefreshLayerNotebookPage();
        }
        m_canvas->Refresh(false);
        return;
    }

    if (m_toolMode == 5 && !isDrag) {
        char sampled = GetLayerCell(curId, isOntop, gX, gY);
        if (sampled != '0') {
            if (isOntop) m_selectedOntopChar = sampled;
            else m_selectedGroundChar = sampled;
            selectInCB(isOntop ? 1 : 0, sampled, 0);
            RefreshLayerNotebookPage();
            SetToolMode(1);
        }
        return;
    }

    if (isOntop && !isDrag && (m_toolMode == 1 || m_toolMode == 3)) {
        if (GetLayerCell(curId, false, gX, gY) != '1') {
            wxMessageBox(L"Objekty z Vrstvy 2 (OnTop) lze umístit pouze na trávu (podlaha '1' z Vrstvy 1)!", L"Neplatné umístění", wxOK | wxICON_WARNING);
            return;
        }
    }

    if (!isDrag && !m_hasDragSnapshot) {
        m_dragStartSnapshot = CaptureSnapshot();
        m_hasDragSnapshot = true;
    }

    char paintVal = (m_toolMode == 2) ? '0' : (isOntop ? m_selectedOntopChar : m_selectedGroundChar);
    if (m_toolMode == 1 || m_toolMode == 2) {
        int bw = std::max(1, m_panel->SpnCtrl_XSizeBrush->GetValue());
        int bh = std::max(1, m_panel->SpnCtrl_YSizeBrush->GetValue());
        for (int dy = 0; dy < bh; ++dy)
            for (int dx = 0; dx < bw; ++dx)
                SetLayerCell(curId, isOntop, gX + dx, gY + dy, paintVal);
        if (isOntop) RefreshTeleportListUI();
    }
    else if (m_toolMode == 3 && !isDrag) {
        FloodFillLayer(curId, isOntop, gX, gY, paintVal);
        if (isOntop) RefreshTeleportListUI();
    }
}

void MiniGameAssembly0Editor::HandleCanvasMouseUp(int gX, int gY, float worldX, float worldY) {
    (void)worldX; (void)worldY;
    if (!m_canvas || !m_isActive) return;
    int curId = GetActiveLevelId();

    // Finalize rectangle fill on Layer 0 or Layer 1
    if (m_toolMode == 4 && (m_activeLayer == 0 || m_activeLayer == 1)) {
        wxPoint start = m_canvas->GetMga0RectStart();
        if (start.x >= 0 && start.y >= 0) {
            bool isOntop = (m_activeLayer == 1);
            char paintVal = isOntop ? m_selectedOntopChar : m_selectedGroundChar;
            int x1 = std::max(0, std::min(start.x, gX)), y1 = std::max(0, std::min(start.y, gY));
            int x2 = std::min(99, std::max(start.x, gX)), y2 = std::min(79, std::max(start.y, gY));
            for (int y = y1; y <= y2; ++y)
                for (int x = x1; x <= x2; ++x)
                    SetLayerCell(curId, isOntop, x, y, paintVal);
            if (isOntop) RefreshTeleportListUI();
        }
    }

    if (m_hasDragSnapshot) {
        m_hasDragSnapshot = false;
        Mga0Snapshot after = CaptureSnapshot();
        PushHistory("Úprava v plátně Assembly 0", m_dragStartSnapshot, after);
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh(false);
    }
}

// ============================================================================
// Tool Toggles, Deletion, Save & Revert
// ============================================================================

void MiniGameAssembly0Editor::SetToolMode(int mode) {
    m_toolMode = mode;
    if (m_canvas) m_canvas->SetMga0ToolMode(mode);
    if (mode == 6 && m_activeLayer != 2) { m_activeLayer = 2; RefreshLayerNotebookPage(); PopulateContentBrowserForLayer(); }
    else if (mode == 7 && m_activeLayer != 3) { m_activeLayer = 3; RefreshLayerNotebookPage(); PopulateContentBrowserForLayer(); }
}

void MiniGameAssembly0Editor::ToggleLinkTeleportTool() { SetToolMode(m_toolMode == 7 ? 0 : 7); }
void MiniGameAssembly0Editor::ToggleGrid() { if (m_canvas) m_canvas->SetMga0ShowGrid(!m_canvas->IsMga0GridShown()); }
void MiniGameAssembly0Editor::ToggleSnap() { if (m_canvas) m_canvas->SetMga0SnapToGrid(!m_canvas->IsMga0SnapEnabled()); }

void MiniGameAssembly0Editor::DeleteSelected() {
    if (!m_canvas) return;
    int curId = GetActiveLevelId();
    auto& lvl = m_canvas->GetPacmanConfigMutable().levels[curId];

    if (m_activeLayer == 2 && m_selectedEntityType == 1 && m_selectedEntityIndex >= 0 && m_selectedEntityIndex < (int)lvl.creatures.size()) {
        Mga0Snapshot before = CaptureSnapshot();
        lvl.creatures.erase(lvl.creatures.begin() + m_selectedEntityIndex);
        m_selectedEntityIndex = -2;
        m_canvas->SetPacmanSelectedInspectorItem("none");
        Mga0Snapshot after = CaptureSnapshot();
        PushHistory("Smazání potvory Assembly 0", before, after);
        RefreshEntityInspectorUI();
        RefreshLevelDropdown();
        m_canvas->Refresh(false);
        return;
    }

    wxPoint sel = m_canvas->GetMga0SelectedCell();
    if (sel.x >= 0 && sel.y >= 0 && (m_activeLayer == 0 || m_activeLayer == 1)) {
        Mga0Snapshot before = CaptureSnapshot();
        SetLayerCell(curId, m_activeLayer == 1, sel.x, sel.y, '0');
        Mga0Snapshot after = CaptureSnapshot();
        PushHistory("Smazání dlaždice Assembly 0", before, after);
        if (m_activeLayer == 1) RefreshTeleportListUI();
        m_canvas->Refresh(false);
    }
}

bool MiniGameAssembly0Editor::SilentSave() {
    if (!m_projectManager || !m_canvas) return false;
    std::filesystem::path editRoot = m_projectManager->GetCurrentProject().projectRoot / "Edit";
    std::string cdrIssue = m_projectManager->GetCurrentProject().cdrIssue;
    std::string relPath = PacmanEncoder::ResolveValidatedRelativePath(m_minigameName, editRoot, cdrIssue);

    std::filesystem::path origPath = m_projectManager->GetOriginalFilePath(relPath);
    std::filesystem::path targetEditedPath = m_projectManager->GetEditedFilePath(relPath);

    if (PacmanEncoder::Encode(m_canvas->GetPacmanConfig(), origPath, targetEditedPath)) {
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

bool MiniGameAssembly0Editor::Save() {
    if (!m_isDirty) { wxMessageBox(L"Nejsou k dispozici žádné neuložené změny.", L"Info", wxOK | wxICON_INFORMATION); return true; }
    if (SilentSave()) {
        if (m_statusBar) m_statusBar->SetStatusText(L"Minihra Assembly 0 (Houbař) uložena do Edited a DB.");
        wxMessageBox(L"Změny v minihře Assembly 0 (Houbař) byly úspěšně uloženy!", L"Uloženo", wxOK | wxICON_INFORMATION);
        return true;
    }
    return false;
}

void MiniGameAssembly0Editor::RevertChanges() {
    if (!m_projectManager || !m_canvas) return;
    if (wxMessageBox(L"Obnovit původní INI soubor minihry Assembly 0 a zahodit úpravy?", L"Obnovit", wxYES_NO | wxICON_WARNING) != wxYES) return;

    std::filesystem::path editRoot = m_projectManager->GetCurrentProject().projectRoot / "Edit";
    std::string relPath = PacmanEncoder::ResolveValidatedRelativePath(m_minigameName, editRoot, m_projectManager->GetCurrentProject().cdrIssue);
    m_projectManager->ClearIniModifications(relPath);
    std::filesystem::path editedPath = m_projectManager->GetEditedFilePath(relPath);
    if (std::filesystem::exists(editedPath)) { std::error_code ec; std::filesystem::remove(editedPath, ec); }

    GlobalHistory::GetInstance().ClearHistory();
    m_canvas->SetSelectedMazeIndex(m_canvas->GetSelectedMazeIndex());
    m_isDirty = false;
    UpdateTitleDirtyState();
    RefreshAllUI();
    if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
    m_canvas->Refresh(false);
}
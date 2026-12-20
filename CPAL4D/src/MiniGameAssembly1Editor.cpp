#include "MiniGameAssembly1Editor.h"
#include "RomCanvas.h"
#include "ProjectManager.h"
#include "GlobalHistory.h"
#include "SpindaEncoder.h"
#include "PlatfusEncoder.h"
#include "MinigameUtils.h"
#include <wx/msgdlg.h>
#include <wx/imaglist.h>
#include <wx/dcmemory.h>
#include <fstream>
#include <sstream>
#include <queue>
#include <cmath>
#include <algorithm>
#include <cctype>

// Undo/redo command wrapping full MiniGameAssembly1Editor state snapshots (Spinda/Platfus config, active level, medals).
class Mga1EditCommand : public ICommand {
private:
    std::string m_desc;
    std::function<void()> m_undo;
    std::function<void()> m_redo;
public:
    Mga1EditCommand(std::string desc, std::function<void()> undo, std::function<void()> redo)
        : m_desc(std::move(desc)), m_undo(std::move(undo)), m_redo(std::move(redo)) {}
    void Execute() override { if (m_redo) m_redo(); }
    void Undo() override { if (m_undo) m_undo(); }
    std::string GetModuleName() const override { return "ROM Editor"; }
    std::string GetDescription() const override { return m_desc; }
};

// ============================================================================
// Tile & Collision Validation Helpers
// ============================================================================

static void ToLowerAscii(std::string& s) {
    std::transform(s.begin(), s.end(), s.begin(),
        [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
}

// Sliding platforms in Platfus ('N'..'T') may only be placed in void ('0').
static bool IsPlatfusPlatformChar(char c) {
    return (c >= 'N' && c <= 'T');
}

// Walkable floor check for creatures and waypoints: Platfus='1' only; Spinda='1'..'9', ':', '~', ';', '<', '='.
static bool IsWalkableCreatureFloor(MiniGameAssembly1Editor::GameKind kind, const RomCanvas* canvas, char c) {
    (void)canvas;
    if (c == '0' || c == ' ') return false;
    if (kind == MiniGameAssembly1Editor::GameKind::Platfus) return (c == '1');
    if (kind == MiniGameAssembly1Editor::GameKind::Spinda) {
        if (c >= '1' && c <= '9') return true;
        if (c == ':' || c == '~' || c == ';' || c == '<' || c == '=') return true;
        return false;
    }
    return (c == '1');
}

// Allowed tiles for player placement (walkable floor or Start/Exit blocks).
static bool IsValidPlayerTile(MiniGameAssembly1Editor::GameKind kind, const RomCanvas* canvas, char c) {
    if (IsWalkableCreatureFloor(kind, canvas, c)) return true;
    if (c == 'U' || c == 'V') return true;
    if (kind == MiniGameAssembly1Editor::GameKind::Spinda && canvas) {
        const auto& cfg = canvas->GetSpindaConfig();
        int fr = (int)(unsigned char)c - 46;
        return (fr >= cfg.gfxExit0 && fr < cfg.gfxExit0 + cfg.gfxExits);
    }
    return false;
}

// Keys and locks must sit strictly on walkable floor (never void, walls, or Start/Exit).
static bool IsValidKeyLockTile(MiniGameAssembly1Editor::GameKind kind, const RomCanvas* canvas, char c) {
    return IsWalkableCreatureFloor(kind, canvas, c);
}

// Checks whether cell [cx, cy] collides with another creature or any segment of its waypoint path.
static bool IsCellUsedByOtherCreatureOrPath(
    MiniGameAssembly1Editor::GameKind kind,
    const RomCanvas* canvas,
    int levelId,
    int ignoreCreatureIdx,
    int cx,
    int cy)
{
    if (!canvas) return false;

    auto segHitsCell = [&](int x0, int y0, int x1, int y1) -> bool {
        int c0x = x0 / 30, c0y = y0 / 30;
        int c1x = x1 / 30, c1y = y1 / 30;
        int steps = std::max(std::abs(c1x - c0x), std::abs(c1y - c0y));
        if (steps == 0) return (c0x == cx && c0y == cy);
        for (int s = 0; s <= steps; ++s) {
            int sx = (int)std::round(c0x + (c1x - c0x) * (double)s / steps);
            int sy = (int)std::round(c0y + (c1y - c0y) * (double)s / steps);
            if (sx == cx && sy == cy) return true;
        }
        return false;
        };

    auto checkCreatureList = [&](const auto& creatures) -> bool {
        for (size_t i = 0; i < creatures.size(); ++i) {
            if ((int)i == ignoreCreatureIdx) continue;
            const auto& cr = creatures[i];
            if ((cr.x / 30) == cx && (cr.y / 30) == cy) return true;

            if (!cr.ways.empty()) {
                if (segHitsCell(cr.x, cr.y, cr.ways[0].x, cr.ways[0].y)) return true;
                for (size_t w = 0; w + 1 < cr.ways.size(); ++w) {
                    if (segHitsCell(cr.ways[w].x, cr.ways[w].y, cr.ways[w + 1].x, cr.ways[w + 1].y)) return true;
                }
                if (cr.ways.size() > 2) {
                    if (segHitsCell(cr.ways.back().x, cr.ways.back().y, cr.ways.front().x, cr.ways.front().y)) return true;
                }
            }
        }
        return false;
        };

    if (kind == MiniGameAssembly1Editor::GameKind::Spinda && canvas->GetSpindaConfig().levels.count(levelId)) {
        const auto& lvl = canvas->GetSpindaConfig().levels.at(levelId);
        if (ignoreCreatureIdx >= 0 && (lvl.plrX / 30) == cx && (lvl.plrY / 30) == cy) return true;
        return checkCreatureList(lvl.creatures);
    }
    if (kind == MiniGameAssembly1Editor::GameKind::Platfus && canvas->GetPlatfusConfig().levels.count(levelId)) {
        const auto& lvl = canvas->GetPlatfusConfig().levels.at(levelId);
        if (ignoreCreatureIdx >= 0 && (lvl.plrX / 30) == cx && (lvl.plrY / 30) == cy) return true;
        return checkCreatureList(lvl.creatures);
    }
    return false;
}

// Checks whether cell [cx, cy] is occupied by the player, any key/lock, creature, or waypoint path.
// Sets outIsPlayerOnly = true when only the player occupies the cell (allowing Start/Exit tiles).
static bool IsCellRequiredByAnyEntityOrPath(
    MiniGameAssembly1Editor::GameKind kind,
    const RomCanvas* canvas,
    int levelId,
    int cx,
    int cy,
    bool& outIsPlayerOnly)
{
    outIsPlayerOnly = false;
    if (!canvas) return false;

    if (IsCellUsedByOtherCreatureOrPath(kind, canvas, levelId, -1, cx, cy)) return true;

    if (kind == MiniGameAssembly1Editor::GameKind::Spinda && canvas->GetSpindaConfig().levels.count(levelId)) {
        const auto& lvl = canvas->GetSpindaConfig().levels.at(levelId);
        for (const auto& k : lvl.keys) {
            if ((k.x / 30) == cx && (k.y / 30) == cy) return true;
        }
        if ((lvl.plrX / 30) == cx && (lvl.plrY / 30) == cy) { outIsPlayerOnly = true; return true; }
    }
    else if (kind == MiniGameAssembly1Editor::GameKind::Platfus && canvas->GetPlatfusConfig().levels.count(levelId)) {
        const auto& lvl = canvas->GetPlatfusConfig().levels.at(levelId);
        for (const auto& k : lvl.keys) {
            if ((k.x / 30) == cx && (k.y / 30) == cy) return true;
        }
        if ((lvl.plrX / 30) == cx && (lvl.plrY / 30) == cy) { outIsPlayerOnly = true; return true; }
    }
    return false;
}

// ============================================================================
// Construction, Game Detection & Active Level Accessors
// ============================================================================

MiniGameAssembly1Editor::MiniGameAssembly1Editor(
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
        m_panel = new P_MiniGameAssembly1Panel(m_toolsContainer);
        m_panel->Hide();
        BindPanelEvents();
    }
}

MiniGameAssembly1Editor::~MiniGameAssembly1Editor() {}

MiniGameAssembly1Editor::GameKind MiniGameAssembly1Editor::DetectActiveGameKind() const {
    if (!m_canvas) return GameKind::None;
    if (m_canvas->GetSpindaConfig().isSpinda) return GameKind::Spinda;
    if (m_canvas->GetPlatfusConfig().isPlatfus) return GameKind::Platfus;
    return GameKind::None;
}

std::string MiniGameAssembly1Editor::DetectActiveMinigameName() const {
    if (!m_canvas) return "";
    int idx = m_canvas->GetSelectedMazeIndex();
    const auto& vars = m_canvas->GetMazeVariants();
    if (idx > 0 && idx < (int)vars.size()) return vars[idx].name;
    if (m_canvas->GetSpindaConfig().isSpinda) return "spinda_2";
    if (m_canvas->GetPlatfusConfig().isPlatfus) return "platfus";
    return "";
}

int MiniGameAssembly1Editor::GetActiveLevelId() const {
    if (!m_canvas) return 1;
    if (m_gameKind == GameKind::Spinda) return m_canvas->GetSpindaSelectedLevel();
    if (m_gameKind == GameKind::Platfus) return m_canvas->GetPlatfusSelectedLevel();
    return 1;
}

void MiniGameAssembly1Editor::SetActiveLevelId(int lvl) {
    if (!m_canvas) return;
    if (m_gameKind == GameKind::Spinda) m_canvas->SetSpindaSelectedLevel(lvl);
    else if (m_gameKind == GameKind::Platfus) m_canvas->SetPlatfusSelectedLevel(lvl);
    m_canvas->Refresh(false);
}

// ============================================================================
// Snapshot & History Management
// ============================================================================

MiniGameAssembly1Editor::Mga1Snapshot MiniGameAssembly1Editor::CaptureSnapshot() const {
    Mga1Snapshot snap;
    snap.kind = m_gameKind;
    if (m_canvas) {
        snap.spindaCfg = m_canvas->GetSpindaConfig();
        snap.platfusCfg = m_canvas->GetPlatfusConfig();
        snap.selectedLevel = GetActiveLevelId();
    }
    snap.bronzeMedal = m_bronzeMedal;
    snap.silverMedal = m_silverMedal;
    snap.goldMedal = m_goldMedal;
    return snap;
}

void MiniGameAssembly1Editor::ApplySnapshot(const Mga1Snapshot& snap) {
    if (!m_canvas) return;
    m_gameKind = snap.kind;
    if (snap.kind == GameKind::Spinda) {
        m_canvas->GetSpindaConfigMutable() = snap.spindaCfg;
        m_canvas->SetSpindaSelectedLevel(snap.selectedLevel);
        RecalculateSpindaAutoEdges(snap.selectedLevel);
    }
    else if (snap.kind == GameKind::Platfus) {
        m_canvas->GetPlatfusConfigMutable() = snap.platfusCfg;
        m_canvas->SetPlatfusSelectedLevel(snap.selectedLevel);
    }
    m_bronzeMedal = snap.bronzeMedal;
    m_silverMedal = snap.silverMedal;
    m_goldMedal = snap.goldMedal;

    MarkDirty();
    RefreshAllUI();
    if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
    m_canvas->Refresh(false);
}

void MiniGameAssembly1Editor::PushHistory(const std::string& desc, const Mga1Snapshot& before, const Mga1Snapshot& after) {
    MarkDirty();
    GlobalHistory::GetInstance().AddCommand(std::make_shared<Mga1EditCommand>(
        desc,
        [this, before]() { ApplySnapshot(before); },
        [this, after]() { ApplySnapshot(after); }
    ));
}

void MiniGameAssembly1Editor::MarkDirty() {
    m_isDirty = true;
    UpdateTitleDirtyState();
}

void MiniGameAssembly1Editor::UpdateTitleDirtyState() {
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
// Edit Mode Activation / Deactivation
// ============================================================================

void MiniGameAssembly1Editor::EnterEditMode() {
    if (!m_canvas || !m_panel || !m_toolsContainer) return;

    m_gameKind = DetectActiveGameKind();
    if (m_gameKind == GameKind::None) return;

    m_minigameName = DetectActiveMinigameName();
    m_isActive = true;

    m_canvas->SetMga1EditMode(true);
    m_canvas->SetMga1SelectedCell(wxPoint(-1, -1));
    m_canvas->cb_OnMga1CanvasAction = [this](int gX, int gY, float wX, float wY, bool isRight, bool isDrag) {
        HandleCanvasAction(gX, gY, wX, wY, isRight, isDrag);
        };
    m_canvas->cb_OnMga1CanvasMouseUp = [this](int gX, int gY, float wX, float wY) {
        HandleCanvasMouseUp(gX, gY, wX, wY);
        };

    // Configure grid, coordinate, and brush spinbox ranges (100x80 tiles @ 30x30 px)
    m_panel->SpnCtrl_XGrid->SetRange(10, 200);
    m_panel->SpnCtrl_YGrid->SetRange(10, 200);
    m_panel->SpnCtrl_XGrid->SetValue(100);
    m_panel->SpnCtrl_YGrid->SetValue(80);
    m_panel->SpnCtrl_XGrid->Enable(true);
    m_panel->SpnCtrl_YGrid->Enable(true);

    m_panel->SpnCtrl_XPos->SetRange(0, 3000);
    m_panel->SpnCtrl_YPos->SetRange(0, 2400);
    m_panel->SpnCtrl_TargetX->SetRange(0, 3000);
    m_panel->SpnCtrl_TargetY->SetRange(0, 2400);
    m_panel->SpnCtrl_XSizeBrush->SetRange(1, 15);
    m_panel->SpnCtrl_YSizeBrush->SetRange(1, 15);
    if (m_panel->SpnCtrl_XSizeBrush->GetValue() < 1) m_panel->SpnCtrl_XSizeBrush->SetValue(1);
    if (m_panel->SpnCtrl_YSizeBrush->GetValue() < 1) m_panel->SpnCtrl_YSizeBrush->SetValue(1);

    m_panel->ChC_LayerType->SetSelection(0);
    m_activeLayer = 0;

    m_panel->ChcB_AutoEdge->Enable(true);
    if (m_gameKind == GameKind::Spinda) {
        m_panel->ChcB_AutoEdge->SetValue(m_canvas->GetSpindaShowOntop());
        RecalculateSpindaAutoEdges(GetActiveLevelId());
    }
    else {
        m_canvas->SetPlatfusShowShadows(true);
        m_panel->ChcB_AutoEdge->SetValue(m_canvas->GetPlatfusShowShadows());
    }

    PopulateMusicDropdown();
    LoadMedalsFromCdromekIni();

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

    SetToolMode(0);
    RefreshAllUI();
    PopulateContentBrowserForLayer();
    m_toolsContainer->Layout();
    m_toolsContainer->FitInside();

    // Focus the tools notebook tab automatically
    wxWindow* pagePanel = m_toolsContainer->GetParent();
    if (pagePanel) {
        if (auto* nb = dynamic_cast<wxBookCtrlBase*>(pagePanel->GetParent())) {
            for (size_t i = 0; i < nb->GetPageCount(); ++i) {
                if (nb->GetPage(i) == pagePanel) { nb->SetSelection(i); break; }
            }
        }
    }

    m_canvas->FocusOnActiveMinigamePlayer();

    if (m_statusBar) {
        m_statusBar->SetStatusText(wxString::Format(L"Režim úprav minihry Assembly 1 (%s) AKTIVOVÁN.", m_minigameName));
    }
}

void MiniGameAssembly1Editor::ExitEditMode() {
    if (!m_isActive) return;
    m_isActive = false;

    if (m_canvas) {
        m_canvas->SetMga1EditMode(false);
        m_canvas->SetMga1SelectedCell(wxPoint(-1, -1));
        m_canvas->SetSpindaSelectedInspectorItem("none");
        m_canvas->SetPlatfusSelectedInspectorItem("none");
        m_canvas->Refresh(false);
    }
    if (m_panel) m_panel->Hide();
    if (cb_OnExitMinigameEdit) cb_OnExitMinigameEdit();
}

// ============================================================================
// Panel Event Bindings
// ============================================================================

void MiniGameAssembly1Editor::BindPanelEvents() {
    if (!m_panel) return;

    m_panel->Btn_BackToRom->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { ExitEditMode(); });

    // --- Level selection & CRUD ---
    m_panel->ChC_LevelSelect->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) {
        if (m_isUpdatingUI) return;
        int sel = m_panel->ChC_LevelSelect->GetSelection();
        if (sel != wxNOT_FOUND) {
            int lvlId = sel + 1;
            if (m_gameKind == GameKind::Platfus) {
                int idx = 0;
                for (const auto& [id, lvl] : m_canvas->GetPlatfusConfig().levels) {
                    if (idx == sel) { lvlId = id; break; }
                    idx++;
                }
            }
            else if (m_gameKind == GameKind::Spinda) {
                int idx = 0;
                for (const auto& [id, lvl] : m_canvas->GetSpindaConfig().levels) {
                    if (idx == sel) { lvlId = id; break; }
                    idx++;
                }
            }
            SetActiveLevelId(lvlId);
            m_canvas->FocusOnActiveMinigamePlayer();
            if (m_gameKind == GameKind::Spinda) RecalculateSpindaAutoEdges(lvlId);
            if (m_canvas) m_canvas->SetMga1SelectedCell(wxPoint(-1, -1));
            m_selectedEntityIndex = -1;
            m_selectedWaypointIndex = -1;
            RefreshAllUI();
            if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        }
        });

    m_panel->Btn_AddLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        Mga1Snapshot before = CaptureSnapshot();
        int newId = 1;
        if (m_gameKind == GameKind::Spinda) {
            auto& cfg = m_canvas->GetSpindaConfigMutable();
            newId = cfg.levels.empty() ? 1 : (cfg.levels.rbegin()->first + 1);
            SpindaLevel lvl;
            lvl.id = newId;
            lvl.plrX = 135; lvl.plrY = 135; lvl.plrDir = 1;
            for (int r = 0; r < 80; ++r) {
                lvl.lines[r] = std::string(100, '0');
                lvl.ontop[r] = std::string(100, '0');
            }
            for (int r = 2; r <= 16; ++r)
                for (int c = 2; c <= 20; ++c)
                    lvl.lines[r][c] = (r == 2 || r == 16 || c == 2 || c == 20) ? 'N' : '1';
            cfg.levels[newId] = lvl;
            cfg.numLevels = (int)cfg.levels.size();
            cfg.extraParams["numlevels"] = std::to_string(cfg.numLevels);
            RecalculateSpindaAutoEdges(newId);
            m_canvas->SetSpindaSelectedLevel(newId);
        }
        else if (m_gameKind == GameKind::Platfus) {
            auto& cfg = m_canvas->GetPlatfusConfigMutable();
            newId = cfg.levels.empty() ? 1 : (cfg.levels.rbegin()->first + 1);
            PlatfusLevel lvl;
            lvl.id = newId;
            lvl.plrX = 135; lvl.plrY = 135; lvl.plrDir = 1;
            for (int r = 0; r < 80; ++r) lvl.lines[r] = std::string(100, '0');
            for (int r = 2; r <= 16; ++r)
                for (int c = 2; c <= 20; ++c)
                    lvl.lines[r][c] = (r == 2 || r == 16 || c == 2 || c == 20) ? 'E' : '1';
            cfg.levels[newId] = lvl;
            cfg.numLevels = (int)cfg.levels.size();
            cfg.extraParams["numlevels"] = std::to_string(cfg.numLevels);
            m_canvas->SetPlatfusSelectedLevel(newId);
        }
        PushHistory("Přidání nové úrovně", before, CaptureSnapshot());
        RefreshAllUI();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh(false);
        });

    m_panel->Btn_DuplicateLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        int curId = GetActiveLevelId();
        Mga1Snapshot before = CaptureSnapshot();
        if (m_gameKind == GameKind::Spinda) {
            auto& cfg = m_canvas->GetSpindaConfigMutable();
            if (!cfg.levels.count(curId)) return;
            int newId = cfg.levels.rbegin()->first + 1;
            SpindaLevel copyLvl = cfg.levels[curId];
            copyLvl.id = newId;
            cfg.levels[newId] = copyLvl;
            cfg.numLevels = (int)cfg.levels.size();
            cfg.extraParams["numlevels"] = std::to_string(cfg.numLevels);
            RecalculateSpindaAutoEdges(newId);
            m_canvas->SetSpindaSelectedLevel(newId);
        }
        else if (m_gameKind == GameKind::Platfus) {
            auto& cfg = m_canvas->GetPlatfusConfigMutable();
            if (!cfg.levels.count(curId)) return;
            int newId = cfg.levels.rbegin()->first + 1;
            PlatfusLevel copyLvl = cfg.levels[curId];
            copyLvl.id = newId;
            cfg.levels[newId] = copyLvl;
            cfg.numLevels = (int)cfg.levels.size();
            cfg.extraParams["numlevels"] = std::to_string(cfg.numLevels);
            m_canvas->SetPlatfusSelectedLevel(newId);
        }
        PushHistory("Duplikování úrovně", before, CaptureSnapshot());
        RefreshAllUI();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh(false);
        });

    m_panel->Btn_RemoveLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        int curId = GetActiveLevelId();
        if (m_gameKind == GameKind::Spinda && m_canvas->GetSpindaConfig().levels.size() <= 1) {
            wxMessageBox(L"Nelze smazat poslední úroveň v minihře!", L"Upozornění", wxOK | wxICON_WARNING);
            return;
        }
        if (m_gameKind == GameKind::Platfus && m_canvas->GetPlatfusConfig().levels.size() <= 1) {
            wxMessageBox(L"Nelze smazat poslední úroveň v minihře!", L"Upozornění", wxOK | wxICON_WARNING);
            return;
        }
        if (wxMessageBox(wxString::Format(L"Opravdu chcete smazat úroveň %d?", curId), L"Smazat úroveň", wxYES_NO | wxICON_WARNING) != wxYES) return;

        Mga1Snapshot before = CaptureSnapshot();
        if (m_gameKind == GameKind::Spinda) {
            auto& cfg = m_canvas->GetSpindaConfigMutable();
            cfg.levels.erase(curId);
            std::map<int, SpindaLevel> reindexed;
            int idx = 1;
            for (auto& [oldId, lvl] : cfg.levels) { lvl.id = idx; reindexed[idx++] = lvl; }
            cfg.levels = reindexed;
            cfg.numLevels = (int)cfg.levels.size();
            cfg.extraParams["numlevels"] = std::to_string(cfg.numLevels);
            int nextLvl = std::min(curId, cfg.numLevels);
            RecalculateSpindaAutoEdges(nextLvl);
            m_canvas->SetSpindaSelectedLevel(nextLvl);
        }
        else if (m_gameKind == GameKind::Platfus) {
            auto& cfg = m_canvas->GetPlatfusConfigMutable();
            cfg.levels.erase(curId);
            std::map<int, PlatfusLevel> reindexed;
            int idx = 1;
            for (auto& [oldId, lvl] : cfg.levels) { lvl.id = idx; reindexed[idx++] = lvl; }
            cfg.levels = reindexed;
            cfg.numLevels = (int)cfg.levels.size();
            cfg.extraParams["numlevels"] = std::to_string(cfg.numLevels);
            m_canvas->SetPlatfusSelectedLevel(std::min(curId, cfg.numLevels));
        }
        PushHistory("Smazání úrovně", before, CaptureSnapshot());
        RefreshAllUI();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh(false);
        });

    m_panel->Btn_DeleteLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        int curId = GetActiveLevelId();
        if (wxMessageBox(wxString::Format(L"Opravdu chcete vymazat celou mapu úrovně %d?", curId), L"Vymazat mapu", wxYES_NO | wxICON_WARNING) != wxYES) return;

        Mga1Snapshot before = CaptureSnapshot();
        if (m_gameKind == GameKind::Spinda) {
            auto& lvl = m_canvas->GetSpindaConfigMutable().levels[curId];
            for (int r = 0; r < 80; ++r) {
                lvl.lines[r] = std::string(100, '0');
                lvl.ontop[r] = std::string(100, '0');
            }
            lvl.keys.clear();
            lvl.creatures.clear();
        }
        else if (m_gameKind == GameKind::Platfus) {
            auto& lvl = m_canvas->GetPlatfusConfigMutable().levels[curId];
            for (int r = 0; r < 80; ++r) lvl.lines[r] = std::string(100, '0');
            lvl.keys.clear();
            lvl.creatures.clear();
        }
        PushHistory("Vymazání mapy úrovně", before, CaptureSnapshot());
        RefreshAllUI();
        m_canvas->Refresh(false);
        });

    // --- Time limit, music & medals ---
    m_panel->SpnCtrl_TimeLimit->Bind(wxEVT_SPINCTRL, [this](wxSpinEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        int curId = GetActiveLevelId();
        int newTime = m_panel->SpnCtrl_TimeLimit->GetValue();
        if (m_gameKind == GameKind::Spinda) {
            Mga1Snapshot before = CaptureSnapshot();
            m_canvas->GetSpindaConfigMutable().levels[curId].timeMs = newTime;
            PushHistory("Změna časového limitu", before, CaptureSnapshot());
        }
        });

    m_panel->ChC_MusicFile->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        wxString sel = m_panel->ChC_MusicFile->GetStringSelection();
        if (sel.IsEmpty() || sel == "--- Žádná ---" || sel.StartsWith("Definováno v EXE")) return;
        std::string mus = sel.ToStdString();
        std::replace(mus.begin(), mus.end(), '/', '\\');
        Mga1Snapshot before = CaptureSnapshot();
        if (m_gameKind == GameKind::Spinda) m_canvas->GetSpindaConfigMutable().extraParams["music"] = mus;
        else if (m_gameKind == GameKind::Platfus) m_canvas->GetPlatfusConfigMutable().extraParams["music"] = mus;
        PushHistory("Změna hudby minihry", before, CaptureSnapshot());
        RefreshFilesAndPropertiesGrid();
        });

    auto onMedalSpin = [this](wxSpinEvent&) {
        if (m_isUpdatingUI) return;
        Mga1Snapshot before = CaptureSnapshot();
        m_bronzeMedal = m_panel->SpnCtrl_BronzeMedal->GetValue();
        m_silverMedal = m_panel->SpnCtrl_SilverMedal->GetValue();
        m_goldMedal = m_panel->SpnCtrl_GoldMedal->GetValue();
        PushHistory("Změna medailí (medalsafter)", before, CaptureSnapshot());
        };
    m_panel->SpnCtrl_BronzeMedal->Bind(wxEVT_SPINCTRL, onMedalSpin);
    m_panel->SpnCtrl_SilverMedal->Bind(wxEVT_SPINCTRL, onMedalSpin);
    m_panel->SpnCtrl_GoldMedal->Bind(wxEVT_SPINCTRL, onMedalSpin);

    // --- Layer switcher, auto-edges, brush size & visibility toggles ---
    m_panel->ChC_LayerType->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) {
        if (m_isUpdatingUI) return;
        m_activeLayer = m_panel->ChC_LayerType->GetSelection();
        if (m_activeLayer == 1 && m_toolMode != 0 && m_toolMode != 2 && m_toolMode != 6) SetToolMode(6);
        else if (m_activeLayer == 2 && m_toolMode != 0 && m_toolMode != 2 && m_toolMode != 7) SetToolMode(7);
        else if (m_activeLayer == 0 && (m_toolMode == 6 || m_toolMode == 7)) SetToolMode(1);
        RefreshLayerNotebookPage();
        PopulateContentBrowserForLayer();
        });

    m_panel->ChcB_AutoEdge->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent& e) {
        if (!m_canvas) return;
        if (m_gameKind == GameKind::Spinda) {
            m_canvas->SetSpindaShowOntop(e.IsChecked());
            if (e.IsChecked()) RecalculateSpindaAutoEdges(GetActiveLevelId());
            m_canvas->Refresh(false);
            if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        }
        else if (m_gameKind == GameKind::Platfus) {
            m_canvas->SetPlatfusShowShadows(e.IsChecked());
            m_canvas->Refresh(false);
        }
        });

    m_panel->SpnCtrl_XSizeBrush->Bind(wxEVT_SPINCTRL, [this](wxSpinEvent&) {
        if (m_canvas) m_canvas->SetMga1BrushSize(m_panel->SpnCtrl_XSizeBrush->GetValue(), m_panel->SpnCtrl_YSizeBrush->GetValue());
        });
    m_panel->SpnCtrl_YSizeBrush->Bind(wxEVT_SPINCTRL, [this](wxSpinEvent&) {
        if (m_canvas) m_canvas->SetMga1BrushSize(m_panel->SpnCtrl_XSizeBrush->GetValue(), m_panel->SpnCtrl_YSizeBrush->GetValue());
        });

    m_panel->ChB_MainLayer->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent& e) {
        if (!m_canvas) return;
        if (m_gameKind == GameKind::Spinda) m_canvas->SetSpindaShowBackground(e.IsChecked());
        else if (m_gameKind == GameKind::Platfus) m_canvas->SetPlatfusShowBg(e.IsChecked());
        m_canvas->Refresh(false);
        });

    m_panel->ChB_OnTopLayer->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent& e) {
        if (!m_canvas) return;
        if (m_gameKind == GameKind::Spinda) m_canvas->SetSpindaShowGround(e.IsChecked());
        else if (m_gameKind == GameKind::Platfus) m_canvas->SetPlatfusShowGrid(e.IsChecked());
        m_canvas->Refresh(false);
        });

    m_panel->ChcB_ShowLogic->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent& e) {
        if (!m_canvas) return;
        if (m_gameKind == GameKind::Spinda) m_canvas->SetSpindaShowPaths(e.IsChecked());
        else if (m_gameKind == GameKind::Platfus) m_canvas->SetPlatfusShowLinks(e.IsChecked());
        m_canvas->Refresh(false);
        });

    m_panel->ChcB_ShowLinks->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent& e) {
        if (!m_canvas) return;
        if (m_gameKind == GameKind::Spinda) {
            m_canvas->SetSpindaShowLinks(e.IsChecked());
            m_canvas->SetSpindaShowPaths(e.IsChecked());
        }
        else if (m_gameKind == GameKind::Platfus) {
            m_canvas->SetPlatfusShowLinks(e.IsChecked());
        }
        m_canvas->Refresh(false);
        });

    // --- Page 2: Entity Inspector (0 = Player, 1 = Keys/Locks, 2 = Creatures) ---
    m_panel->ChC_EntitType->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) {
        if (m_isUpdatingUI) return;
        m_selectedEntityCategory = m_panel->ChC_EntitType->GetSelection();
        m_selectedEntityIndex = 0;
        RefreshEntityInspectorUI();
        PopulateContentBrowserForLayer();
        });

    m_panel->ChC_Entit->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) {
        if (m_isUpdatingUI) return;
        wxString selStr = m_panel->ChC_Entit->GetStringSelection();
        if (selStr.StartsWith(L"Žádn") || selStr.StartsWith(L"Prázdno")) return;

        m_selectedEntityIndex = m_panel->ChC_Entit->GetSelection();
        RefreshEntityInspectorUI();
        if (m_canvas) {
            if (m_selectedEntityCategory == 0) {
                if (m_gameKind == GameKind::Spinda) m_canvas->SetSpindaSelectedInspectorItem("player");
                else m_canvas->SetPlatfusSelectedInspectorItem("player");
            }
            else if (m_selectedEntityCategory == 1) {
                if (m_gameKind == GameKind::Spinda) m_canvas->SetSpindaSelectedInspectorItem("key_" + std::to_string(m_selectedEntityIndex));
                else m_canvas->SetPlatfusSelectedInspectorItem("key_" + std::to_string(m_selectedEntityIndex));
            }
            else if (m_selectedEntityCategory == 2) {
                if (m_gameKind == GameKind::Spinda) m_canvas->SetSpindaSelectedInspectorItem("creature_" + std::to_string(m_selectedEntityIndex));
                else m_canvas->SetPlatfusSelectedInspectorItem("creature_" + std::to_string(m_selectedEntityIndex));
            }
            m_canvas->Refresh(false);
        }
        });

    m_panel->ChC_PlayerOrient->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) {
        if (m_isUpdatingUI || !m_canvas || m_selectedEntityCategory != 0) return;
        int curId = GetActiveLevelId();
        int dir = m_panel->ChC_PlayerOrient->GetSelection();
        Mga1Snapshot before = CaptureSnapshot();
        if (m_gameKind == GameKind::Spinda) m_canvas->GetSpindaConfigMutable().levels[curId].plrDir = dir;
        else if (m_gameKind == GameKind::Platfus) m_canvas->GetPlatfusConfigMutable().levels[curId].plrDir = dir;
        PushHistory("Změna směru hráče (plr_dir)", before, CaptureSnapshot());
        m_canvas->Refresh(false);
        });

    auto onEntityPosSpin = [this](wxSpinEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        int curId = GetActiveLevelId();
        int nx = m_panel->SpnCtrl_XPos->GetValue();
        int ny = m_panel->SpnCtrl_YPos->GetValue();

        int cellX = nx / 30, cellY = ny / 30;
        char cellCh = GetLevelCell(curId, 0, cellX, cellY);

        auto hasOtherKeyAt = [&](int ignoreKeyIdx, int cx, int cy) -> bool {
            if (m_gameKind == GameKind::Spinda && m_canvas->GetSpindaConfig().levels.count(curId)) {
                const auto& keys = m_canvas->GetSpindaConfig().levels.at(curId).keys;
                for (size_t i = 0; i < keys.size(); ++i)
                    if ((int)i != ignoreKeyIdx && (keys[i].x / 30) == cx && (keys[i].y / 30) == cy) return true;
            }
            else if (m_gameKind == GameKind::Platfus && m_canvas->GetPlatfusConfig().levels.count(curId)) {
                const auto& keys = m_canvas->GetPlatfusConfig().levels.at(curId).keys;
                for (size_t i = 0; i < keys.size(); ++i)
                    if ((int)i != ignoreKeyIdx && (keys[i].x / 30) == cx && (keys[i].y / 30) == cy) return true;
            }
            return false;
            };

        auto isPlayerAt = [&](int cx, int cy) -> bool {
            if (m_gameKind == GameKind::Spinda && m_canvas->GetSpindaConfig().levels.count(curId)) {
                const auto& lvl = m_canvas->GetSpindaConfig().levels.at(curId);
                return ((lvl.plrX / 30) == cx && (lvl.plrY / 30) == cy);
            }
            if (m_gameKind == GameKind::Platfus && m_canvas->GetPlatfusConfig().levels.count(curId)) {
                const auto& lvl = m_canvas->GetPlatfusConfig().levels.at(curId);
                return ((lvl.plrX / 30) == cx && (lvl.plrY / 30) == cy);
            }
            return false;
            };

        // Enforce tile and non-overlap constraints before committing manual coordinate edits
        if (m_selectedEntityCategory == 0) {
            if (!IsValidPlayerTile(m_gameKind, m_canvas, cellCh) ||
                hasOtherKeyAt(-1, cellX, cellY) ||
                IsCellUsedByOtherCreatureOrPath(m_gameKind, m_canvas, curId, -1, cellX, cellY))
            {
                wxMessageBox(m_gameKind == GameKind::Platfus
                    ? L"Hráče (Platfuse) lze umístit pouze na volnou podlahu ('1') nebo Start/Cíl ('U' / 'V') mimo klíče, zámky a trasy potvor!"
                    : L"Hráče (Pinďu) lze umístit pouze na volnou podlahu, most, žebřík nebo Start/Cíl ('U' / 'V') mimo klíče, zámky a trasy potvor!",
                    L"Nepovolená pozice", wxOK | wxICON_WARNING);
                RefreshEntityInspectorUI();
                return;
            }
        }
        else if (m_selectedEntityCategory == 1) {
            if (!IsValidKeyLockTile(m_gameKind, m_canvas, cellCh) ||
                isPlayerAt(cellX, cellY) ||
                hasOtherKeyAt(m_selectedEntityIndex, cellX, cellY) ||
                IsCellUsedByOtherCreatureOrPath(m_gameKind, m_canvas, curId, -1, cellX, cellY))
            {
                wxMessageBox(m_gameKind == GameKind::Platfus
                    ? L"Klíče a zámky lze umístit pouze na volnou podlahu ('1') mimo hráče, jiné klíče, potvory, jejich trasy a Start/Cíl ('U' / 'V')!"
                    : L"Klíče a zámky lze umístit pouze na volnou pochozí podlahu, most nebo žebřík ('1'..'9', ':', '~', '<', '=') mimo hráče, jiné klíče, potvory, jejich trasy a Start/Cíl ('U' / 'V')!",
                    L"Nepovolená pozice klíče / zámku", wxOK | wxICON_WARNING);
                RefreshEntityInspectorUI();
                return;
            }
        }
        else if (m_selectedEntityCategory == 2) {
            if (!IsWalkableCreatureFloor(m_gameKind, m_canvas, cellCh) ||
                isPlayerAt(cellX, cellY) ||
                hasOtherKeyAt(-1, cellX, cellY))
            {
                wxMessageBox(m_gameKind == GameKind::Platfus
                    ? L"Potvory lze umístit pouze na volnou základní podlahu ('1') mimo hráče, klíče a zámky!"
                    : L"Potvory lze umístit pouze na volnou pochozí podlahu, most nebo žebřík ('1'..'9', ':', '~', '<', '=') mimo hráče, klíče a zámky!",
                    L"Nepovolená pozice", wxOK | wxICON_WARNING);
                RefreshEntityInspectorUI();
                return;
            }
            if (IsCellUsedByOtherCreatureOrPath(m_gameKind, m_canvas, curId, m_selectedEntityIndex, cellX, cellY)) {
                wxMessageBox(L"Pozice potvory koliduje s jinou potvorou nebo její navigační trasou!", L"Kolize s jinou potvorou", wxOK | wxICON_WARNING);
                RefreshEntityInspectorUI();
                return;
            }
        }

        Mga1Snapshot before = CaptureSnapshot();
        if (m_gameKind == GameKind::Spinda) {
            auto& lvl = m_canvas->GetSpindaConfigMutable().levels[curId];
            if (m_selectedEntityCategory == 0) { lvl.plrX = nx; lvl.plrY = ny; }
            else if (m_selectedEntityCategory == 1 && m_selectedEntityIndex >= 0 && m_selectedEntityIndex < (int)lvl.keys.size()) {
                lvl.keys[m_selectedEntityIndex].x = nx; lvl.keys[m_selectedEntityIndex].y = ny;
            }
            else if (m_selectedEntityCategory == 2 && m_selectedEntityIndex >= 0 && m_selectedEntityIndex < (int)lvl.creatures.size()) {
                lvl.creatures[m_selectedEntityIndex].x = nx; lvl.creatures[m_selectedEntityIndex].y = ny;
            }
        }
        else if (m_gameKind == GameKind::Platfus) {
            auto& lvl = m_canvas->GetPlatfusConfigMutable().levels[curId];
            if (m_selectedEntityCategory == 0) { lvl.plrX = nx; lvl.plrY = ny; }
            else if (m_selectedEntityCategory == 1 && m_selectedEntityIndex >= 0 && m_selectedEntityIndex < (int)lvl.keys.size()) {
                lvl.keys[m_selectedEntityIndex].x = nx; lvl.keys[m_selectedEntityIndex].y = ny;
            }
            else if (m_selectedEntityCategory == 2 && m_selectedEntityIndex >= 0 && m_selectedEntityIndex < (int)lvl.creatures.size()) {
                lvl.creatures[m_selectedEntityIndex].x = nx; lvl.creatures[m_selectedEntityIndex].y = ny;
            }
        }
        PushHistory("Změna pozice entity", before, CaptureSnapshot());
        RefreshEntityInspectorUI();
        m_canvas->Refresh(false);
        };
    m_panel->SpnCtrl_XPos->Bind(wxEVT_SPINCTRL, onEntityPosSpin);
    m_panel->SpnCtrl_YPos->Bind(wxEVT_SPINCTRL, onEntityPosSpin);

    m_panel->SpnCtrl_EntitSpeed->Bind(wxEVT_SPINCTRL, [this](wxSpinEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        int curId = GetActiveLevelId();
        int crType = m_selectedCreatType;
        if (m_selectedEntityCategory == 0) {
            crType = (m_gameKind == GameKind::Spinda) ? m_canvas->GetSpindaConfig().plrCrType : m_canvas->GetPlatfusConfig().plrCrType;
        }
        else if (m_selectedEntityCategory == 2) {
            if (m_gameKind == GameKind::Spinda) {
                const auto& crs = m_canvas->GetSpindaConfig().levels.at(curId).creatures;
                if (m_selectedEntityIndex >= 0 && m_selectedEntityIndex < (int)crs.size()) crType = crs[m_selectedEntityIndex].type;
            }
            else if (m_gameKind == GameKind::Platfus) {
                const auto& crs = m_canvas->GetPlatfusConfig().levels.at(curId).creatures;
                if (m_selectedEntityIndex >= 0 && m_selectedEntityIndex < (int)crs.size()) crType = crs[m_selectedEntityIndex].type;
            }
        }
        Mga1Snapshot before = CaptureSnapshot();
        SetCreatureSpeed(crType, m_panel->SpnCtrl_EntitSpeed->GetValue());
        PushHistory("Změna rychlosti entity", before, CaptureSnapshot());
        RefreshFilesAndPropertiesGrid();
        });

    m_panel->Btn_DeleteEntit->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        int prevLayer = m_activeLayer;
        m_activeLayer = 1;
        DeleteSelectedEntity();
        m_activeLayer = prevLayer;
        });

    // --- Page 3: Creature Waypoint Paths (wayXX) ---
    m_panel->ChC_ActiveEntite->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) {
        if (m_isUpdatingUI) return;
        wxString selStr = m_panel->ChC_ActiveEntite->GetStringSelection();
        if (selStr.StartsWith(L"Žádn") || selStr.StartsWith(L"Prázdno")) return;

        m_selectedEntityCategory = 2;
        m_selectedEntityIndex = m_panel->ChC_ActiveEntite->GetSelection();
        m_selectedWaypointIndex = 0;
        RefreshWaypointsUI();
        if (m_canvas) {
            if (m_gameKind == GameKind::Spinda) m_canvas->SetSpindaSelectedInspectorItem("creature_" + std::to_string(m_selectedEntityIndex));
            else if (m_gameKind == GameKind::Platfus) m_canvas->SetPlatfusSelectedInspectorItem("creature_" + std::to_string(m_selectedEntityIndex));
            m_canvas->Refresh(false);
        }
        });

    m_panel->LstB_LinksPointsList->Bind(wxEVT_LISTBOX, [this](wxCommandEvent&) {
        if (m_isUpdatingUI) return;
        wxString selStr = m_panel->LstB_LinksPointsList->GetStringSelection();
        if (selStr.StartsWith(L"Prázdno")) return;
        m_selectedWaypointIndex = m_panel->LstB_LinksPointsList->GetSelection();
        RefreshWaypointsUI();
        });

    auto onWaypointSpin = [this](wxSpinEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        int curId = GetActiveLevelId();
        int crIdx = m_panel->ChC_ActiveEntite->GetSelection();
        int wpIdx = m_panel->LstB_LinksPointsList->GetSelection();
        if (crIdx < 0 || wpIdx < 0) return;

        int wx = m_panel->SpnCtrl_TargetX->GetValue();
        int wy = m_panel->SpnCtrl_TargetY->GetValue();

        if (!IsWalkableCreatureFloor(m_gameKind, m_canvas, GetLevelCell(curId, 0, wx / 30, wy / 30))) {
            wxMessageBox(m_gameKind == GameKind::Platfus
                ? L"Bod navigační trasy (wayXX) musí ležet na základní podlaze ('1')!"
                : L"Bod navigační trasy (wayXX) musí ležet na základní podlaze, mostě nebo žebříku!",
                L"Nepovolená pozice", wxOK | wxICON_WARNING);
            RefreshWaypointsUI();
            return;
        }
        bool hitKeySpin = false;
        if (m_gameKind == GameKind::Spinda && m_canvas->GetSpindaConfig().levels.count(curId)) {
            for (const auto& k : m_canvas->GetSpindaConfig().levels.at(curId).keys)
                if ((k.x / 30) == (wx / 30) && (k.y / 30) == (wy / 30)) hitKeySpin = true;
        }
        else if (m_gameKind == GameKind::Platfus && m_canvas->GetPlatfusConfig().levels.count(curId)) {
            for (const auto& k : m_canvas->GetPlatfusConfig().levels.at(curId).keys)
                if ((k.x / 30) == (wx / 30) && (k.y / 30) == (wy / 30)) hitKeySpin = true;
        }
        if (hitKeySpin) {
            wxMessageBox(L"Bod navigační trasy (wayXX) nesmí ležet na klíči ani zámku!", L"Kolize s klíčem / zámkem", wxOK | wxICON_WARNING);
            RefreshWaypointsUI();
            return;
        }
        if (IsCellUsedByOtherCreatureOrPath(m_gameKind, m_canvas, curId, crIdx, wx / 30, wy / 30)) {
            wxMessageBox(L"Bod navigační trasy (wayXX) nesmí ležet na jiné potvoře ani křížit její trasu!", L"Kolize s jinou potvorou / trasou", wxOK | wxICON_WARNING);
            RefreshWaypointsUI();
            return;
        }

        Mga1Snapshot before = CaptureSnapshot();
        if (m_gameKind == GameKind::Spinda) {
            auto& crs = m_canvas->GetSpindaConfigMutable().levels[curId].creatures;
            if (crIdx < (int)crs.size() && wpIdx < (int)crs[crIdx].ways.size()) {
                crs[crIdx].ways[wpIdx].x = wx; crs[crIdx].ways[wpIdx].y = wy;
            }
        }
        else if (m_gameKind == GameKind::Platfus) {
            auto& crs = m_canvas->GetPlatfusConfigMutable().levels[curId].creatures;
            if (crIdx < (int)crs.size() && wpIdx < (int)crs[crIdx].ways.size()) {
                crs[crIdx].ways[wpIdx].x = wx; crs[crIdx].ways[wpIdx].y = wy;
            }
        }
        PushHistory("Úprava bodu trasy (wayXX)", before, CaptureSnapshot());
        RefreshWaypointsUI();
        m_canvas->Refresh(false);
        };
    m_panel->SpnCtrl_TargetX->Bind(wxEVT_SPINCTRL, onWaypointSpin);
    m_panel->SpnCtrl_TargetY->Bind(wxEVT_SPINCTRL, onWaypointSpin);

    m_panel->Btn_AddLinkOrWay->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        SetToolMode(7);
        if (m_statusBar) m_statusBar->SetStatusText(L"Režim kreslení trasy: Klikejte levým tlačítkem na pochozí podlahu pro přidání bodů wayXX (min. 2 body). Pravé tlačítko ukončí kreslení.");
        });

    m_panel->Btn_DeleteLinkOrWay->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        int curId = GetActiveLevelId();
        int crIdx = m_panel->ChC_ActiveEntite->GetSelection();
        int wpIdx = m_panel->LstB_LinksPointsList->GetSelection();
        if (crIdx < 0 || wpIdx < 0) return;

        Mga1Snapshot before = CaptureSnapshot();
        if (m_gameKind == GameKind::Spinda) {
            auto& crs = m_canvas->GetSpindaConfigMutable().levels[curId].creatures;
            if (crIdx < (int)crs.size() && wpIdx < (int)crs[crIdx].ways.size()) crs[crIdx].ways.erase(crs[crIdx].ways.begin() + wpIdx);
        }
        else if (m_gameKind == GameKind::Platfus) {
            auto& crs = m_canvas->GetPlatfusConfigMutable().levels[curId].creatures;
            if (crIdx < (int)crs.size() && wpIdx < (int)crs[crIdx].ways.size()) crs[crIdx].ways.erase(crs[crIdx].ways.begin() + wpIdx);
        }
        PushHistory("Smazání bodu navigační trasy", before, CaptureSnapshot());
        m_selectedWaypointIndex = std::max(0, wpIdx - 1);
        RefreshWaypointsUI();
        m_canvas->Refresh(false);
        });

    m_panel->Btn_RemovePath->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        int curId = GetActiveLevelId();
        int crIdx = m_panel->ChC_ActiveEntite->GetSelection();
        if (crIdx < 0) return;

        Mga1Snapshot before = CaptureSnapshot();
        if (m_gameKind == GameKind::Spinda) {
            auto& crs = m_canvas->GetSpindaConfigMutable().levels[curId].creatures;
            if (crIdx < (int)crs.size()) crs[crIdx].ways.clear();
        }
        else if (m_gameKind == GameKind::Platfus) {
            auto& crs = m_canvas->GetPlatfusConfigMutable().levels[curId].creatures;
            if (crIdx < (int)crs.size()) crs[crIdx].ways.clear();
        }
        PushHistory("Smazání celé trasy potvory", before, CaptureSnapshot());
        m_selectedWaypointIndex = -1;
        RefreshWaypointsUI();
        m_canvas->Refresh(false);
        });

    // --- Embedded PropertyGrid ([general]) ---
    m_panel->PG_FilesAndProperties->Bind(wxEVT_PG_CHANGED, [this](wxPropertyGridEvent& e) {
        if (m_isUpdatingUI || !m_canvas) return;
        wxPGProperty* prop = e.GetProperty();
        if (!prop) return;
        std::string key = prop->GetName().ToStdString();
        std::string val = prop->GetValueAsString().ToStdString();

        Mga1Snapshot before = CaptureSnapshot();
        if (m_gameKind == GameKind::Spinda) {
            auto& cfg = m_canvas->GetSpindaConfigMutable();
            cfg.extraParams[key] = val;
            if (key == "startlevel") { try { cfg.startLevel = std::stoi(val); } catch (...) {} }
            else if (key == "fallenable") { try { cfg.fallEnable = std::stoi(val); } catch (...) {} }
            else if (key == "cursorenable") { try { cfg.cursorEnable = std::stoi(val); } catch (...) {} }
            else if (key == "plrcrtype") { try { cfg.plrCrType = std::stoi(val); } catch (...) {} }
        }
        else if (m_gameKind == GameKind::Platfus) {
            auto& cfg = m_canvas->GetPlatfusConfigMutable();
            cfg.extraParams[key] = val;
            if (key == "startlevel") { try { cfg.startLevel = std::stoi(val); } catch (...) {} }
            else if (key == "plrcrtype") { try { cfg.plrCrType = std::stoi(val); } catch (...) {} }
        }
        PushHistory("Změna INI vlastnosti: " + key, before, CaptureSnapshot());
        m_canvas->Refresh(false);
        });
}

// ============================================================================
// Speed, Audio & Master INI Medal Helpers
// ============================================================================

int MiniGameAssembly1Editor::GetCreatureSpeed(int crType) const {
    if (!m_canvas) return 5;
    std::string key = "creat" + std::to_string(crType) + "_speed";
    if (m_gameKind == GameKind::Spinda) {
        const auto& ep = m_canvas->GetSpindaConfig().extraParams;
        if (ep.count(key)) { try { return std::stoi(ep.at(key)); } catch (...) {} }
    }
    else if (m_gameKind == GameKind::Platfus) {
        const auto& ep = m_canvas->GetPlatfusConfig().extraParams;
        if (ep.count(key)) { try { return std::stoi(ep.at(key)); } catch (...) {} }
    }
    return 5;
}

void MiniGameAssembly1Editor::SetCreatureSpeed(int crType, int speed) {
    if (!m_canvas) return;
    std::string key = "creat" + std::to_string(crType) + "_speed";
    if (m_gameKind == GameKind::Spinda) m_canvas->GetSpindaConfigMutable().extraParams[key] = std::to_string(speed);
    else if (m_gameKind == GameKind::Platfus) m_canvas->GetPlatfusConfigMutable().extraParams[key] = std::to_string(speed);
}

void MiniGameAssembly1Editor::PopulateMusicDropdown() {
    if (!m_panel || !m_projectManager) return;
    m_isUpdatingUI = true;
    m_panel->ChC_MusicFile->Clear();

    std::string currentMusic;
    if (m_gameKind == GameKind::Spinda && m_canvas->GetSpindaConfig().extraParams.count("music"))
        currentMusic = m_canvas->GetSpindaConfig().extraParams.at("music");
    else if (m_gameKind == GameKind::Platfus && m_canvas->GetPlatfusConfig().extraParams.count("music"))
        currentMusic = m_canvas->GetPlatfusConfig().extraParams.at("music");

    // Older Platfus builds hardcode background music in the executable
    if (m_gameKind == GameKind::Platfus && currentMusic.empty()) {
        m_panel->ChC_MusicFile->Append(L"Definováno v EXE (Hardcoded)");
        m_panel->ChC_MusicFile->SetSelection(0);
        m_panel->ChC_MusicFile->Enable(false);
        m_isUpdatingUI = false;
        return;
    }

    m_panel->ChC_MusicFile->Enable(true);
    m_panel->ChC_MusicFile->Append("--- Žádná ---");

    std::filesystem::path editRoot = m_projectManager->GetCurrentProject().projectRoot / "Edit";
    std::vector<std::string> tracks;

    auto scanDir = [&](const std::filesystem::path& dir) {
        if (!std::filesystem::exists(dir)) return;
        for (const auto& entry : std::filesystem::recursive_directory_iterator(dir)) {
            if (entry.is_regular_file()) {
                std::string ext = entry.path().extension().string();
                ToLowerAscii(ext);
                if (ext == ".wav" || ext == ".ogg" || ext == ".mp3") {
                    std::string rel = std::filesystem::relative(entry.path(), dir).string();
                    std::replace(rel.begin(), rel.end(), '\\', '/');
                    if (std::find(tracks.begin(), tracks.end(), rel) == tracks.end()) tracks.push_back(rel);
                }
            }
        }
        };
    scanDir(editRoot / "Exported-cdromek.res");
    scanDir(editRoot / "Exported-speech.res");
    scanDir(editRoot / "Edited");

    std::string normCur = currentMusic;
    std::replace(normCur.begin(), normCur.end(), '\\', '/');
    ToLowerAscii(normCur);

    int selIdx = 0;
    for (size_t i = 0; i < tracks.size(); ++i) {
        m_panel->ChC_MusicFile->Append(tracks[i]);
        std::string tl = tracks[i];
        ToLowerAscii(tl);
        if (tl == normCur) selIdx = (int)i + 1;
    }
    m_panel->ChC_MusicFile->SetSelection(selIdx);
    m_isUpdatingUI = false;
}

void MiniGameAssembly1Editor::LoadMedalsFromCdromekIni() {
    m_bronzeMedal = 5; m_silverMedal = 10; m_goldMedal = 15;
    if (!m_projectManager) return;

    std::filesystem::path editRoot = m_projectManager->GetCurrentProject().projectRoot / "Edit";
    std::filesystem::path cdrPath = ResolveRomAssetPath("cdromek.ini", editRoot);
    if (!std::filesystem::exists(cdrPath)) return;

    std::string targetSec = m_minigameName;
    if (m_gameKind == GameKind::Spinda && !m_canvas->GetSpindaConfig().cdromekSectionName.empty())
        targetSec = m_canvas->GetSpindaConfig().cdromekSectionName;
    else if (m_gameKind == GameKind::Platfus && !m_canvas->GetPlatfusConfig().cdromekSectionName.empty())
        targetSec = m_canvas->GetPlatfusConfig().cdromekSectionName;
    ToLowerAscii(targetSec);

    std::ifstream in(cdrPath);
    std::string line, curSec;
    while (std::getline(in, line)) {
        size_t f = line.find_first_not_of(" \t\r\n");
        if (f == std::string::npos) continue;
        std::string trimmed = line.substr(f, line.find_last_not_of(" \t\r\n") - f + 1);
        if (trimmed.empty() || trimmed[0] == ';') continue;
        if (trimmed.front() == '[' && trimmed.back() == ']') {
            curSec = trimmed.substr(1, trimmed.size() - 2);
            ToLowerAscii(curSec);
        }
        else if (curSec == targetSec ||
            (m_gameKind == GameKind::Spinda && (targetSec == "spinda_2" || targetSec == "blud2") && curSec == "blud") ||
            (m_gameKind == GameKind::Platfus && (targetSec == "blud" || targetSec == "platfus") && curSec == "platfus")) {
            size_t eq = trimmed.find('=');
            if (eq != std::string::npos) {
                std::string k = trimmed.substr(0, eq);
                std::string v = trimmed.substr(eq + 1);
                ToLowerAscii(k);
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

void MiniGameAssembly1Editor::SaveMedalsAndParamsToCdromekIni() {
    if (!m_projectManager || !m_canvas) return;
    std::filesystem::path editRoot = m_projectManager->GetCurrentProject().projectRoot / "Edit";
    std::filesystem::path origCdr = ResolveRomAssetPath("cdromek.ini", editRoot);
    if (!std::filesystem::exists(origCdr)) return;

    std::string targetSec = m_minigameName;
    if (m_gameKind == GameKind::Spinda && !m_canvas->GetSpindaConfig().cdromekSectionName.empty())
        targetSec = m_canvas->GetSpindaConfig().cdromekSectionName;
    else if (m_gameKind == GameKind::Platfus && !m_canvas->GetPlatfusConfig().cdromekSectionName.empty())
        targetSec = m_canvas->GetPlatfusConfig().cdromekSectionName;
    ToLowerAscii(targetSec);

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
            ToLowerAscii(curSec);
            lines.push_back(line);
            continue;
        }

        bool isTarget = (curSec == targetSec) ||
            (curSec.find(targetSec + "_ed") == 0) ||
            (m_gameKind == GameKind::Spinda && (targetSec == "blud2" || targetSec == "spinda_2") && (curSec == "blud" || curSec.find("blud_ed") == 0)) ||
            (m_gameKind == GameKind::Platfus && (targetSec == "blud" || targetSec == "platfus") && (curSec == "platfus" || curSec.find("platfus_ed") == 0));

        if (isTarget) {
            size_t eq = trimmed.find('=');
            if (eq != std::string::npos && trimmed[0] != ';') {
                std::string k = trimmed.substr(0, eq);
                ToLowerAscii(k);
                if (k == "medalsafter") { lines.push_back("medalsafter=" + medalsVal); continue; }
                if (m_gameKind == GameKind::Spinda && m_canvas->GetSpindaConfig().paramsFromCdromekIni) {
                    const auto& ep = m_canvas->GetSpindaConfig().extraParams;
                    if (ep.count(k)) { lines.push_back(k + "=" + ep.at(k)); continue; }
                }
                else if (m_gameKind == GameKind::Platfus && m_canvas->GetPlatfusConfig().paramsFromCdromekIni) {
                    const auto& ep = m_canvas->GetPlatfusConfig().extraParams;
                    if (ep.count(k)) { lines.push_back(k + "=" + ep.at(k)); continue; }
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

// ============================================================================
// UI Synchronization & Content Browser
// ============================================================================

void MiniGameAssembly1Editor::RefreshAllUI() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;

    std::string relPath = (m_gameKind == GameKind::Spinda)
        ? SpindaEncoder::ResolveValidatedRelativePath(m_minigameName, m_projectManager->GetCurrentProject().projectRoot / "Edit")
        : PlatfusEncoder::ResolveValidatedRelativePath(m_minigameName, m_projectManager->GetCurrentProject().projectRoot / "Edit");

    m_panel->Txt_ActiveFileTitle->SetLabel(wxString::Format(L"Aktivní soubor: %s", std::filesystem::path(relPath).filename().string()));

    m_panel->SpnCtrl_BronzeMedal->SetValue(m_bronzeMedal);
    m_panel->SpnCtrl_SilverMedal->SetValue(m_silverMedal);
    m_panel->SpnCtrl_GoldMedal->SetValue(m_goldMedal);

    m_panel->ChcB_AutoEdge->Enable(true);
    if (m_gameKind == GameKind::Spinda) {
        int curId = GetActiveLevelId();
        int t = m_canvas->GetSpindaConfig().levels.count(curId) ? m_canvas->GetSpindaConfig().levels.at(curId).timeMs : 0;
        m_panel->SpnCtrl_TimeLimit->Enable(true);
        m_panel->SpnCtrl_TimeLimit->SetValue(t);
        m_panel->SpnCtrl_TimeLimit->SetToolTip(L"Časový limit úrovně v milisekundách (ms).");
        m_panel->ChcB_AutoEdge->SetValue(m_canvas->GetSpindaShowOntop());
        m_panel->ChB_MainLayer->SetValue(m_canvas->GetSpindaShowBackground());
        m_panel->ChB_OnTopLayer->SetValue(m_canvas->GetSpindaShowGround());
        m_panel->ChcB_ShowLogic->SetValue(m_canvas->GetSpindaShowPaths());
        m_panel->ChcB_ShowLinks->SetValue(m_canvas->GetSpindaShowLinks());
    }
    else if (m_gameKind == GameKind::Platfus) {
        m_panel->SpnCtrl_TimeLimit->SetValue(0);
        m_panel->SpnCtrl_TimeLimit->Enable(false);
        m_panel->SpnCtrl_TimeLimit->SetToolTip(L"Bez časového limitu (Platfus nepoužívá časovač)");
        m_panel->ChcB_AutoEdge->SetValue(m_canvas->GetPlatfusShowShadows());
        m_panel->ChB_MainLayer->SetValue(m_canvas->GetPlatfusShowBg());
        m_panel->ChB_OnTopLayer->SetValue(m_canvas->GetPlatfusShowGrid());
        m_panel->ChcB_ShowLogic->SetValue(m_canvas->GetPlatfusShowLinks());
        m_panel->ChcB_ShowLinks->SetValue(m_canvas->GetPlatfusShowLinks());
    }

    m_isUpdatingUI = false;

    PopulateMusicDropdown();
    RefreshLevelDropdown();
    RefreshLayerNotebookPage();
    RefreshEntityInspectorUI();
    RefreshWaypointsUI();
    RefreshFilesAndPropertiesGrid();
}

void MiniGameAssembly1Editor::RefreshLevelDropdown() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;
    m_panel->ChC_LevelSelect->Clear();

    int activeId = GetActiveLevelId(), selIdx = 0, idx = 0;

    if (m_gameKind == GameKind::Spinda) {
        for (const auto& [id, lvl] : m_canvas->GetSpindaConfig().levels) {
            m_panel->ChC_LevelSelect->Append(wxString::Format(L"Úroveň %d (%zu klíčů, %zu potvor)", id, lvl.keys.size(), lvl.creatures.size()));
            if (id == activeId) selIdx = idx;
            idx++;
        }
    }
    else if (m_gameKind == GameKind::Platfus) {
        for (const auto& [id, lvl] : m_canvas->GetPlatfusConfig().levels) {
            m_panel->ChC_LevelSelect->Append(wxString::Format(L"Úroveň %d (%zu klíčů, %zu potvor)", id, lvl.keys.size(), lvl.creatures.size()));
            if (id == activeId) selIdx = idx;
            idx++;
        }
    }
    if (m_panel->ChC_LevelSelect->GetCount() > 0) m_panel->ChC_LevelSelect->SetSelection(selIdx);
    m_isUpdatingUI = false;
}

void MiniGameAssembly1Editor::RefreshLayerNotebookPage() {
    if (!m_panel) return;
    m_isUpdatingUI = true;
    m_panel->ChC_LayerType->SetSelection(m_activeLayer);

    if (m_activeLayer == 0) {
        m_panel->SB_ToolsNotebook->SetSelection(0);
        char ch = m_selectedGroundChar;
        m_panel->TxtCtrl_Ini->SetValue(wxString::Format("'%c' (ASCII %d)", ch, (int)(unsigned char)ch));
    }
    else if (m_activeLayer == 1) m_panel->SB_ToolsNotebook->SetSelection(1);
    else if (m_activeLayer == 2) m_panel->SB_ToolsNotebook->SetSelection(2);
    m_panel->Layout();
    if (m_toolsContainer) { m_toolsContainer->Layout(); m_toolsContainer->FitInside(); }
    m_isUpdatingUI = false;
}

void MiniGameAssembly1Editor::RefreshEntityInspectorUI() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;

    m_panel->ChC_EntitType->SetSelection(m_selectedEntityCategory);
    m_panel->ChC_Entit->Clear();
    m_panel->ChC_PlayerOrient->Clear();

    int curId = GetActiveLevelId();

    auto populatePlayerOrientNormal = [&]() {
        m_panel->ChC_PlayerOrient->Append(L"0 - Doprava");
        m_panel->ChC_PlayerOrient->Append(L"1 - Dolů");
        m_panel->ChC_PlayerOrient->Append(L"2 - Doleva");
        m_panel->ChC_PlayerOrient->Append(L"3 - Nahoru");
        m_panel->ChC_PlayerOrient->Enable(true);
        };

    auto populatePlayerOrientNonRelevant = [&](const wxString& reason) {
        m_panel->ChC_PlayerOrient->Append(reason);
        m_panel->ChC_PlayerOrient->SetSelection(0);
        m_panel->ChC_PlayerOrient->Enable(false);
        };

    if (m_gameKind == GameKind::Spinda && m_canvas->GetSpindaConfig().levels.count(curId)) {
        const auto& lvl = m_canvas->GetSpindaConfig().levels.at(curId);
        if (m_selectedEntityCategory == 0) {
            m_panel->ChC_Entit->Append(wxString::Format(L"Hráč (Pinďa) [%d, %d]", lvl.plrX, lvl.plrY));
            m_panel->ChC_Entit->SetSelection(0);
            m_panel->ChC_Entit->Enable(true);
            m_panel->SpnCtrl_XPos->Enable(true); m_panel->SpnCtrl_YPos->Enable(true);
            m_panel->SpnCtrl_XPos->SetValue(lvl.plrX); m_panel->SpnCtrl_YPos->SetValue(lvl.plrY);
            populatePlayerOrientNormal();
            m_panel->ChC_PlayerOrient->SetSelection(std::clamp(lvl.plrDir, 0, 3));
            m_panel->SpnCtrl_EntitSpeed->Enable(true);
            m_panel->SpnCtrl_EntitSpeed->SetValue(GetCreatureSpeed(m_canvas->GetSpindaConfig().plrCrType));
            m_panel->SpnCtrl_EntitSpeed->SetToolTip(L"Rychlost hráče (creat_speed)");
        }
        else if (m_selectedEntityCategory == 1) {
            populatePlayerOrientNonRelevant(L"Nerelevantní (Klíč / Zámek)");
            m_panel->SpnCtrl_EntitSpeed->SetValue(0);
            m_panel->SpnCtrl_EntitSpeed->Enable(false);
            m_panel->SpnCtrl_EntitSpeed->SetToolTip(L"Nerelevantní (Klíč ani zámek nemá rychlost)");

            if (lvl.keys.empty()) {
                m_panel->ChC_Entit->Append(L"Žádný klíč/zámek v úrovni");
                m_panel->ChC_Entit->SetSelection(0); m_panel->ChC_Entit->Enable(false);
                m_panel->SpnCtrl_XPos->SetValue(0); m_panel->SpnCtrl_YPos->SetValue(0);
                m_panel->SpnCtrl_XPos->Enable(false); m_panel->SpnCtrl_YPos->Enable(false);
            }
            else {
                m_panel->ChC_Entit->Enable(true);
                m_panel->SpnCtrl_XPos->Enable(true); m_panel->SpnCtrl_YPos->Enable(true);
                for (size_t i = 0; i < lvl.keys.size(); ++i) {
                    const auto& k = lvl.keys[i];
                    wxString kName = (k.type == 0) ? L"Červený klíč" : (k.type == 1) ? L"Fialový klíč" : (k.type == 2) ? L"Žlutý klíč" :
                        (k.type == 3) ? L"Červený zámek" : (k.type == 4) ? L"Fialový zámek" : L"Žlutý zámek";
                    m_panel->ChC_Entit->Append(wxString::Format(L"key%02zu: %s [%d, %d]", i, kName, k.x, k.y));
                }
                m_selectedEntityIndex = std::clamp(m_selectedEntityIndex, 0, (int)lvl.keys.size() - 1);
                m_panel->ChC_Entit->SetSelection(m_selectedEntityIndex);
                m_panel->SpnCtrl_XPos->SetValue(lvl.keys[m_selectedEntityIndex].x);
                m_panel->SpnCtrl_YPos->SetValue(lvl.keys[m_selectedEntityIndex].y);
            }
        }
        else if (m_selectedEntityCategory == 2) {
            populatePlayerOrientNonRelevant(L"Automaticky (Podle trasy)");

            if (lvl.creatures.empty()) {
                m_panel->ChC_Entit->Append(L"Žádná entita v úrovni");
                m_panel->ChC_Entit->SetSelection(0); m_panel->ChC_Entit->Enable(false);
                m_panel->SpnCtrl_XPos->SetValue(0); m_panel->SpnCtrl_YPos->SetValue(0);
                m_panel->SpnCtrl_XPos->Enable(false); m_panel->SpnCtrl_YPos->Enable(false);
                m_panel->SpnCtrl_EntitSpeed->SetValue(0); m_panel->SpnCtrl_EntitSpeed->Enable(false);
                m_panel->SpnCtrl_EntitSpeed->SetToolTip(L"Žádná entita v úrovni");
            }
            else {
                m_panel->ChC_Entit->Enable(true);
                m_panel->SpnCtrl_XPos->Enable(true); m_panel->SpnCtrl_YPos->Enable(true);
                m_panel->SpnCtrl_EntitSpeed->Enable(true);
                for (size_t i = 0; i < lvl.creatures.size(); ++i) {
                    const auto& cr = lvl.creatures[i];
                    wxString cName = (cr.type == 0) ? L"Pavouk" : (cr.type == 1) ? L"Pinďík" : (cr.type == 2) ? L"Slizoun" : L"Pinďa";
                    m_panel->ChC_Entit->Append(wxString::Format(L"cr%02zu: %s [%d, %d] (%zu bodů)", i, cName, cr.x, cr.y, cr.ways.size()));
                }
                m_selectedEntityIndex = std::clamp(m_selectedEntityIndex, 0, (int)lvl.creatures.size() - 1);
                m_panel->ChC_Entit->SetSelection(m_selectedEntityIndex);
                m_panel->SpnCtrl_XPos->SetValue(lvl.creatures[m_selectedEntityIndex].x);
                m_panel->SpnCtrl_YPos->SetValue(lvl.creatures[m_selectedEntityIndex].y);
                m_panel->SpnCtrl_EntitSpeed->SetValue(GetCreatureSpeed(lvl.creatures[m_selectedEntityIndex].type));
                m_panel->SpnCtrl_EntitSpeed->SetToolTip(L"Rychlost potvory (creat_speed)");
            }
        }
    }
    else if (m_gameKind == GameKind::Platfus && m_canvas->GetPlatfusConfig().levels.count(curId)) {
        const auto& lvl = m_canvas->GetPlatfusConfig().levels.at(curId);
        if (m_selectedEntityCategory == 0) {
            m_panel->ChC_Entit->Append(wxString::Format(L"Hráč (Platfus) [%d, %d]", lvl.plrX, lvl.plrY));
            m_panel->ChC_Entit->SetSelection(0); m_panel->ChC_Entit->Enable(true);
            m_panel->SpnCtrl_XPos->Enable(true); m_panel->SpnCtrl_YPos->Enable(true);
            m_panel->SpnCtrl_XPos->SetValue(lvl.plrX); m_panel->SpnCtrl_YPos->SetValue(lvl.plrY);
            populatePlayerOrientNormal();
            m_panel->ChC_PlayerOrient->SetSelection(std::clamp(lvl.plrDir, 0, 3));
            m_panel->SpnCtrl_EntitSpeed->Enable(true);
            m_panel->SpnCtrl_EntitSpeed->SetValue(GetCreatureSpeed(m_canvas->GetPlatfusConfig().plrCrType));
            m_panel->SpnCtrl_EntitSpeed->SetToolTip(L"Rychlost hráče");
        }
        else if (m_selectedEntityCategory == 1) {
            populatePlayerOrientNonRelevant(L"Nerelevantní (Klíč / Zámek)");
            m_panel->SpnCtrl_EntitSpeed->SetValue(0);
            m_panel->SpnCtrl_EntitSpeed->Enable(false);
            m_panel->SpnCtrl_EntitSpeed->SetToolTip(L"Nerelevantní (Klíč ani zámek nemá rychlost)");

            if (lvl.keys.empty()) {
                m_panel->ChC_Entit->Append(L"Žádný klíč/zámek v úrovni");
                m_panel->ChC_Entit->SetSelection(0); m_panel->ChC_Entit->Enable(false);
                m_panel->SpnCtrl_XPos->SetValue(0); m_panel->SpnCtrl_YPos->SetValue(0);
                m_panel->SpnCtrl_XPos->Enable(false); m_panel->SpnCtrl_YPos->Enable(false);
            }
            else {
                m_panel->ChC_Entit->Enable(true);
                m_panel->SpnCtrl_XPos->Enable(true); m_panel->SpnCtrl_YPos->Enable(true);
                for (size_t i = 0; i < lvl.keys.size(); ++i) {
                    const auto& k = lvl.keys[i];
                    wxString kName = (k.type == 0) ? L"Červený klíč" : (k.type == 1) ? L"Fialový klíč" : (k.type == 2) ? L"Žlutý klíč" :
                        (k.type == 3) ? L"Červený zámek" : (k.type == 4) ? L"Fialový zámek" : L"Žlutý zámek";
                    m_panel->ChC_Entit->Append(wxString::Format(L"key%02zu: %s [%d, %d]", i, kName, k.x, k.y));
                }
                m_selectedEntityIndex = std::clamp(m_selectedEntityIndex, 0, (int)lvl.keys.size() - 1);
                m_panel->ChC_Entit->SetSelection(m_selectedEntityIndex);
                m_panel->SpnCtrl_XPos->SetValue(lvl.keys[m_selectedEntityIndex].x);
                m_panel->SpnCtrl_YPos->SetValue(lvl.keys[m_selectedEntityIndex].y);
            }
        }
        else if (m_selectedEntityCategory == 2) {
            populatePlayerOrientNonRelevant(L"Automaticky (Podle trasy)");

            if (lvl.creatures.empty()) {
                m_panel->ChC_Entit->Append(L"Žádná entita v úrovni");
                m_panel->ChC_Entit->SetSelection(0); m_panel->ChC_Entit->Enable(false);
                m_panel->SpnCtrl_XPos->SetValue(0); m_panel->SpnCtrl_YPos->SetValue(0);
                m_panel->SpnCtrl_XPos->Enable(false); m_panel->SpnCtrl_YPos->Enable(false);
                m_panel->SpnCtrl_EntitSpeed->SetValue(0); m_panel->SpnCtrl_EntitSpeed->Enable(false);
                m_panel->SpnCtrl_EntitSpeed->SetToolTip(L"Žádná entita v úrovni");
            }
            else {
                m_panel->ChC_Entit->Enable(true);
                m_panel->SpnCtrl_XPos->Enable(true); m_panel->SpnCtrl_YPos->Enable(true);
                m_panel->SpnCtrl_EntitSpeed->Enable(true);
                for (size_t i = 0; i < lvl.creatures.size(); ++i) {
                    const auto& cr = lvl.creatures[i];
                    wxString cName = (cr.type == 0) ? L"Pavouk" : (cr.type == 1) ? L"Pinďík" : (cr.type == 2) ? L"Slizoun" :
                        (cr.type == 6) ? L"Robot" : (cr.type == 8) ? L"Pero" :
                        (cr.type == 9) ? L"Golem" : L"Golem zničený";
                    m_panel->ChC_Entit->Append(wxString::Format(L"cr%02zu: %s [%d, %d] (%zu bodů)", i, cName, cr.x, cr.y, cr.ways.size()));
                }
                m_selectedEntityIndex = std::clamp(m_selectedEntityIndex, 0, (int)lvl.creatures.size() - 1);
                m_panel->ChC_Entit->SetSelection(m_selectedEntityIndex);
                m_panel->SpnCtrl_XPos->SetValue(lvl.creatures[m_selectedEntityIndex].x);
                m_panel->SpnCtrl_YPos->SetValue(lvl.creatures[m_selectedEntityIndex].y);
                m_panel->SpnCtrl_EntitSpeed->SetValue(GetCreatureSpeed(lvl.creatures[m_selectedEntityIndex].type));
                m_panel->SpnCtrl_EntitSpeed->SetToolTip(L"Rychlost potvory");
            }
        }
    }
    m_isUpdatingUI = false;
}

void MiniGameAssembly1Editor::RefreshWaypointsUI() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;

    m_panel->ChC_ActiveEntite->Clear();
    m_panel->LstB_LinksPointsList->Clear();

    int curId = GetActiveLevelId();
    if (m_gameKind == GameKind::Spinda && m_canvas->GetSpindaConfig().levels.count(curId)) {
        const auto& crs = m_canvas->GetSpindaConfig().levels.at(curId).creatures;
        if (crs.empty()) {
            m_panel->ChC_ActiveEntite->Append(L"Žádná entita v úrovni");
            m_panel->ChC_ActiveEntite->SetSelection(0); m_panel->ChC_ActiveEntite->Enable(false);
            m_panel->LstB_LinksPointsList->Append(L"Prázdno (Žádná entita v úrovni)");
            m_panel->SpnCtrl_TargetX->SetValue(0); m_panel->SpnCtrl_TargetY->SetValue(0);
            m_panel->SpnCtrl_TargetX->Enable(false); m_panel->SpnCtrl_TargetY->Enable(false);
        }
        else {
            m_panel->ChC_ActiveEntite->Enable(true);
            for (size_t i = 0; i < crs.size(); ++i) {
                wxString cName = (crs[i].type == 0) ? L"Pavouk" : (crs[i].type == 1) ? L"Pinďík" : (crs[i].type == 2) ? L"Slizoun" : L"Pinďa";
                m_panel->ChC_ActiveEntite->Append(wxString::Format(L"cr%02zu: %s [%d, %d]", i, cName, crs[i].x, crs[i].y));
            }
            int crIdx = (m_selectedEntityCategory == 2 && m_selectedEntityIndex >= 0 && m_selectedEntityIndex < (int)crs.size())
                ? m_selectedEntityIndex : 0;
            m_panel->ChC_ActiveEntite->SetSelection(crIdx);
            const auto& ways = crs[crIdx].ways;
            if (ways.empty()) {
                m_panel->LstB_LinksPointsList->Append(L"Prázdno (Žádné body trasy)");
                m_panel->SpnCtrl_TargetX->SetValue(crs[crIdx].x); m_panel->SpnCtrl_TargetY->SetValue(crs[crIdx].y);
                m_panel->SpnCtrl_TargetX->Enable(false); m_panel->SpnCtrl_TargetY->Enable(false);
            }
            else {
                m_panel->SpnCtrl_TargetX->Enable(true); m_panel->SpnCtrl_TargetY->Enable(true);
                for (size_t w = 0; w < ways.size(); ++w) {
                    m_panel->LstB_LinksPointsList->Append(wxString::Format(L"Bod %zu (way%02zu): X=%d, Y=%d (Buňka [%d, %d])",
                        w, w, ways[w].x, ways[w].y, ways[w].x / 30, ways[w].y / 30));
                }
                m_selectedWaypointIndex = std::clamp(m_selectedWaypointIndex, 0, (int)ways.size() - 1);
                m_panel->LstB_LinksPointsList->SetSelection(m_selectedWaypointIndex);
                m_panel->SpnCtrl_TargetX->SetValue(ways[m_selectedWaypointIndex].x);
                m_panel->SpnCtrl_TargetY->SetValue(ways[m_selectedWaypointIndex].y);
            }
        }
    }
    else if (m_gameKind == GameKind::Platfus && m_canvas->GetPlatfusConfig().levels.count(curId)) {
        const auto& crs = m_canvas->GetPlatfusConfig().levels.at(curId).creatures;
        if (crs.empty()) {
            m_panel->ChC_ActiveEntite->Append(L"Žádná entita v úrovni");
            m_panel->ChC_ActiveEntite->SetSelection(0); m_panel->ChC_ActiveEntite->Enable(false);
            m_panel->LstB_LinksPointsList->Append(L"Prázdno (Žádná entita v úrovni)");
            m_panel->SpnCtrl_TargetX->SetValue(0); m_panel->SpnCtrl_TargetY->SetValue(0);
            m_panel->SpnCtrl_TargetX->Enable(false); m_panel->SpnCtrl_TargetY->Enable(false);
        }
        else {
            m_panel->ChC_ActiveEntite->Enable(true);
            for (size_t i = 0; i < crs.size(); ++i) {
                wxString cName = (crs[i].type == 0) ? L"Pavouk" : (crs[i].type == 1) ? L"Pinďík" : (crs[i].type == 2) ? L"Slizoun" :
                    (crs[i].type == 6) ? L"Robot" : (crs[i].type == 8) ? L"Pero" :
                    (crs[i].type == 9) ? L"Golem" : L"Golem zničený";
                m_panel->ChC_ActiveEntite->Append(wxString::Format(L"cr%02zu: %s [%d, %d]", i, cName, crs[i].x, crs[i].y));
            }
            int crIdx = (m_selectedEntityCategory == 2 && m_selectedEntityIndex >= 0 && m_selectedEntityIndex < (int)crs.size())
                ? m_selectedEntityIndex : 0;
            m_panel->ChC_ActiveEntite->SetSelection(crIdx);
            const auto& ways = crs[crIdx].ways;
            if (ways.empty()) {
                m_panel->LstB_LinksPointsList->Append(L"Prázdno (Žádné body trasy)");
                m_panel->SpnCtrl_TargetX->SetValue(crs[crIdx].x); m_panel->SpnCtrl_TargetY->SetValue(crs[crIdx].y);
                m_panel->SpnCtrl_TargetX->Enable(false); m_panel->SpnCtrl_TargetY->Enable(false);
            }
            else {
                m_panel->SpnCtrl_TargetX->Enable(true); m_panel->SpnCtrl_TargetY->Enable(true);
                for (size_t w = 0; w < ways.size(); ++w) {
                    m_panel->LstB_LinksPointsList->Append(wxString::Format(L"Bod %zu (way%02zu): X=%d, Y=%d (Buňka [%d, %d])",
                        w, w, ways[w].x, ways[w].y, ways[w].x / 30, ways[w].y / 30));
                }
                m_selectedWaypointIndex = std::clamp(m_selectedWaypointIndex, 0, (int)ways.size() - 1);
                m_panel->LstB_LinksPointsList->SetSelection(m_selectedWaypointIndex);
                m_panel->SpnCtrl_TargetX->SetValue(ways[m_selectedWaypointIndex].x);
                m_panel->SpnCtrl_TargetY->SetValue(ways[m_selectedWaypointIndex].y);
            }
        }
    }
    m_isUpdatingUI = false;
}

void MiniGameAssembly1Editor::RefreshFilesAndPropertiesGrid() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;
    wxPropertyGrid* pg = m_panel->PG_FilesAndProperties;
    pg->Clear();

    wxPGProperty* catGen = pg->Append(new wxPropertyCategory(L"Sekce [general] (INI parametry)", "mga1_cat_gen"));
    const std::map<std::string, std::string>* extraPtr = nullptr;
    if (m_gameKind == GameKind::Spinda) extraPtr = &m_canvas->GetSpindaConfig().extraParams;
    else if (m_gameKind == GameKind::Platfus) extraPtr = &m_canvas->GetPlatfusConfig().extraParams;

    if (extraPtr) {
        for (const auto& [k, v] : *extraPtr) {
            wxPGProperty* p = pg->AppendIn(catGen, new wxStringProperty(k, k, v));
            if (k == "numlevels" || k == "assemblytype") pg->SetPropertyReadOnly(p, true);
        }
    }
    m_isUpdatingUI = false;
}

void MiniGameAssembly1Editor::PopulateContentBrowserForLayer() {
    if (!m_contentBrowser || !m_canvas) return;
    m_contentBrowser->DeleteAllItems();
    m_browserMeta.clear();

    wxImageList* imgList = new wxImageList(64, 64, true);

    auto makeThumb = [](const wxBitmap& bmp) -> wxBitmap {
        wxImage canvasImg(64, 64, true);
        canvasImg.InitAlpha();
        for (int y = 0; y < 64; ++y)
            for (int x = 0; x < 64; ++x)
                canvasImg.SetAlpha(x, y, 0);

        if (bmp.IsOk()) {
            wxImage src = bmp.ConvertToImage();
            if (src.IsOk()) {
                if (!src.HasAlpha()) src.InitAlpha();
                int sw = src.GetWidth(), sh = src.GetHeight();
                float sc = std::min(56.0f / std::max(1, sw), 56.0f / std::max(1, sh));
                int nw = std::max(1, (int)(sw * sc)), nh = std::max(1, (int)(sh * sc));
                wxImage scaled = src.Scale(nw, nh, wxIMAGE_QUALITY_NEAREST);
                canvasImg.Paste(scaled, (64 - nw) / 2, (64 - nh) / 2);
            }
        }
        return wxBitmap(canvasImg);
        };

    // Placeholder icon for newer-issue creatures (potvory3.gfx) unavailable in older CD-ROMek builds
    auto makeMissingThumb = []() -> wxBitmap {
        wxBitmap bmp(64, 64, 32);
        wxMemoryDC dc(bmp);
        dc.SetBackground(wxBrush(wxColour(45, 15, 15)));
        dc.Clear();
        dc.SetPen(wxPen(wxColour(255, 50, 50), 2));
        dc.SetBrush(*wxTRANSPARENT_BRUSH);
        dc.DrawRectangle(2, 2, 60, 60);
        dc.SetPen(wxPen(wxColour(255, 40, 40), 4));
        dc.DrawLine(14, 10, 50, 42);
        dc.DrawLine(50, 10, 14, 42);
        dc.SetFont(wxFont(7, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD));
        dc.SetTextForeground(wxColour(255, 220, 220));
        dc.DrawText(L"Novější díl", 7, 46);
        dc.SelectObject(wxNullBitmap);
        return bmp;
        };

    const std::vector<wxBitmap>& mainBmps = (m_gameKind == GameKind::Spinda)
        ? m_canvas->GetSpindaMainBmps() : m_canvas->GetPlatfusMainBmps();
    const std::vector<wxBitmap>& creatBmps = (m_gameKind == GameKind::Spinda)
        ? m_canvas->GetSpindaCreatureBmps() : m_canvas->GetPlatfusCreatureBmps();
    const std::vector<wxBitmap>& creat3Bmps = m_canvas->GetPlatfusCreature3Bmps();

    auto getMainFrameSafe = [&](int fr) -> wxBitmap {
        return (fr >= 0 && fr < (int)mainBmps.size() && mainBmps[fr].IsOk()) ? mainBmps[fr] : wxNullBitmap;
        };
    auto getCreatFrameSafe = [&](int fr) -> wxBitmap {
        return (fr >= 0 && fr < (int)creatBmps.size() && creatBmps[fr].IsOk()) ? creatBmps[fr] : getMainFrameSafe(fr);
        };

    if (m_activeLayer == 0) {
        if (m_gameKind == GameKind::Spinda) {
            const auto& cfg = m_canvas->GetSpindaConfig();
            for (int i = 0; i < cfg.gfxIns; ++i) {
                int fr = cfg.gfxIn0 + i;
                char rawC = static_cast<char>(fr + 46);
                char safeC = (rawC == ';') ? '~' : rawC;
                wxString name = (rawC == ';')
                    ? wxString::Format(L"Most '%c' [Fr %d]", safeC, fr)
                    : wxString::Format(L"Podlaha '%c' [Fr %d]", safeC, fr);
                m_browserMeta.push_back({ 0, safeC, 0, fr, name });
            }
            for (int i = 0; i < cfg.gfxWalls; ++i) {
                int fr = cfg.gfxWall0 + i;
                char c = static_cast<char>(fr + 46);
                m_browserMeta.push_back({ 0, c, 0, fr, wxString::Format(L"Zeď '%c' [Fr %d]", c, fr) });
            }
            for (int i = 0; i < cfg.gfxExits; ++i) {
                int fr = cfg.gfxExit0 + i;
                char c = static_cast<char>(fr + 46);
                m_browserMeta.push_back({ 0, c, 0, fr, wxString::Format(L"Cíl '%c' [Fr %d]", c, fr) });
            }
        }
        else if (m_gameKind == GameKind::Platfus) {
            m_browserMeta.push_back({ 0, '1', 0, 6,  L"Země (Ground) '1' [ID 6]" });

            m_browserMeta.push_back({ 0, '2', 0, 7,  L"Oranž. trubka H '2' [ID 7]" });
            m_browserMeta.push_back({ 0, '3', 0, 8,  L"Oranž. trubka H '3' [ID 8]" });
            m_browserMeta.push_back({ 0, '4', 0, 9,  L"Oranž. trubka H '4' [ID 9]" });

            m_browserMeta.push_back({ 0, '5', 0, 10, L"Oranž. trubka V '5' [ID 10]" });
            m_browserMeta.push_back({ 0, '6', 0, 11, L"Oranž. trubka V '6' [ID 11]" });
            m_browserMeta.push_back({ 0, '7', 0, 12, L"Oranž. trubka V '7' [ID 12]" });

            m_browserMeta.push_back({ 0, '8', 0, 13, L"Zelená trubka H '8' [ID 13]" });
            m_browserMeta.push_back({ 0, '9', 0, 14, L"Zelená trubka H '9' [ID 14]" });
            m_browserMeta.push_back({ 0, ':', 0, 15, L"Zelená trubka H ':' [ID 15]" });

            m_browserMeta.push_back({ 0, '~', 0, 16, L"Zelená trubka V '~' [ID 16]" });
            m_browserMeta.push_back({ 0, '<', 0, 17, L"Zelená trubka V '<' [ID 17]" });
            m_browserMeta.push_back({ 0, '=', 0, 18, L"Zelená trubka V '=' [ID 18]" });

            m_browserMeta.push_back({ 0, '>', 0, 19, L"Zeď vertikální '>' [ID 19]" });
            m_browserMeta.push_back({ 0, '?', 0, 20, L"Zeď vertikální '?' [ID 20]" });
            m_browserMeta.push_back({ 0, '@', 0, 21, L"Zeď vertikální '@' [ID 21]" });

            m_browserMeta.push_back({ 0, 'A', 0, 22, L"Zeď 'A' [ID 22]" });
            m_browserMeta.push_back({ 0, 'B', 0, 23, L"Zeď 'B' [ID 23]" });
            m_browserMeta.push_back({ 0, 'C', 0, 24, L"Zeď 'C' [ID 24]" });

            for (char c = 'D'; c <= 'I'; ++c) {
                int fr = (int)(unsigned char)c - 43;
                m_browserMeta.push_back({ 0, c, 0, fr, wxString::Format(L"Blok zdi '%c' [ID %d]", c, fr) });
            }

            m_browserMeta.push_back({ 0, 'J', 0, 31, L"Roh zdi P->Dolů 'J' [ID 31]" });
            m_browserMeta.push_back({ 0, 'K', 0, 32, L"Roh zdi L->Dolů 'K' [ID 32]" });
            m_browserMeta.push_back({ 0, 'L', 0, 33, L"Roh zdi H->Doprava 'L' [ID 33]" });
            m_browserMeta.push_back({ 0, 'M', 0, 34, L"Roh zdi H->Doleva 'M' [ID 34]" });

            // Sliding platforms ('N'..'T') — void-only placement
            m_browserMeta.push_back({ 0, 'N', 0, 35, L"Plošina: Šipka Doprava 'N' [ID 35]" });
            m_browserMeta.push_back({ 0, 'O', 0, 36, L"Plošina: Šipka Dolů 'O' [ID 36]" });
            m_browserMeta.push_back({ 0, 'P', 0, 37, L"Plošina: Šipka Doleva 'P' [ID 37]" });
            m_browserMeta.push_back({ 0, 'Q', 0, 38, L"Plošina: Šipka Nahoru 'Q' [ID 38]" });
            m_browserMeta.push_back({ 0, 'R', 0, 39, L"Plošina: Šipka Nahoru/Dolů 'R' [ID 39]" });
            m_browserMeta.push_back({ 0, 'S', 0, 40, L"Plošina: Šipka L/P 'S' [ID 40]" });
            m_browserMeta.push_back({ 0, 'T', 0, 41, L"Plošina: Všechny směry 'T' [ID 41]" });

            bool isOlderBludIni = (m_canvas->GetPlatfusConfig().resolvedIniRelPath.find("platfus") == std::string::npos);
            wxString vSuffix = isOlderBludIni ? L" [Jen v platfus2 a více]" : L"";
            m_browserMeta.push_back({ 0, 'U', 0, 51, L"Cíl / Start blok 'U' [ID 51]" });
            m_browserMeta.push_back({ 0, 'V', 0, 43, L"Zavřený Start 'V' [ID 43]" + vSuffix });
        }

        for (const auto& item : m_browserMeta) imgList->Add(makeThumb(getMainFrameSafe(item.frameIndex)));
    }
    else {
        if (m_gameKind == GameKind::Spinda) {
            m_browserMeta.push_back({ 3, 0, -1, 218, L"Hráč - Pinďa (plr_pos) [Fr 218]" });

            int keyBase = m_canvas->GetSpindaConfig().gfxKey0;
            int lockBase = m_canvas->GetSpindaConfig().gfxLock0;
            m_browserMeta.push_back({ 2, 0, 0, keyBase + 0, L"Červený klíč (Typ 0)" });
            m_browserMeta.push_back({ 2, 0, 1, keyBase + 1, L"Fialový klíč (Typ 1)" });
            m_browserMeta.push_back({ 2, 0, 2, keyBase + 2, L"Žlutý klíč (Typ 2)" });
            m_browserMeta.push_back({ 2, 0, 3, lockBase + 0, L"Červený zámek (Typ 3)" });
            m_browserMeta.push_back({ 2, 0, 4, lockBase + 1, L"Fialový zámek (Typ 4)" });
            m_browserMeta.push_back({ 2, 0, 5, lockBase + 2, L"Žlutý zámek (Typ 5)" });

            m_browserMeta.push_back({ 3, 0, 0, 16,  L"Pavouk (cr Typ 0) [Fr 16]" });
            m_browserMeta.push_back({ 3, 0, 1, 90,  L"Pinďík (cr Typ 1) [Fr 90]" });
            m_browserMeta.push_back({ 3, 0, 2, 144, L"Slizoun (cr Typ 2) [Fr 144]" });
        }
        else if (m_gameKind == GameKind::Platfus) {
            m_browserMeta.push_back({ 3, 0, -1, 113, L"Hráč - Platfus (plr_pos) [ID 113]" });

            m_browserMeta.push_back({ 2, 0, 0, 52, L"Červený klíč (Typ 0) [ID 52]" });
            m_browserMeta.push_back({ 2, 0, 1, 53, L"Fialový klíč (Typ 1) [ID 53]" });
            m_browserMeta.push_back({ 2, 0, 2, 54, L"Žlutý klíč (Typ 2) [ID 54]" });
            m_browserMeta.push_back({ 2, 0, 3, 55, L"Červený zámek (Typ 3) [ID 55]" });
            m_browserMeta.push_back({ 2, 0, 4, 56, L"Fialový zámek (Typ 4) [ID 56]" });
            m_browserMeta.push_back({ 2, 0, 5, 57, L"Žlutý zámek (Typ 5) [ID 57]" });

            m_browserMeta.push_back({ 3, 0, 0, 68,  L"Pavouk (cr Typ 0) [ID 68]" });
            m_browserMeta.push_back({ 3, 0, 1, 113, L"Pinďík (cr Typ 1) [ID 113]" });
            m_browserMeta.push_back({ 3, 0, 2, 145, L"Slizoun (cr Typ 2) [ID 145]" });

            bool hasPotvory3 = !creat3Bmps.empty();
            wxString suffix = hasPotvory3 ? L"" : L" [Chybí potvory3.gfx]";
            m_browserMeta.push_back({ 3, 0, 6,  46, L"Robot (cr Typ 6) [Fr 46]" + suffix });
            m_browserMeta.push_back({ 3, 0, 8,  58, L"Pero (cr Typ 8) [Fr 58]" + suffix });
            m_browserMeta.push_back({ 3, 0, 9,  64, L"Golem (cr Typ 9) [Fr 64]" + suffix });
            m_browserMeta.push_back({ 3, 0, 10, 70, L"Golem zničený (cr Typ 10) [Fr 70]" + suffix });
        }

        for (const auto& item : m_browserMeta) {
            if (item.category == 2) imgList->Add(makeThumb(getMainFrameSafe(item.frameIndex)));
            else if (m_gameKind == GameKind::Platfus && item.subType > 4) {
                if (item.frameIndex >= 0 && item.frameIndex < (int)creat3Bmps.size() && creat3Bmps[item.frameIndex].IsOk())
                    imgList->Add(makeThumb(creat3Bmps[item.frameIndex]));
                else
                    imgList->Add(makeMissingThumb());
            }
            else imgList->Add(makeThumb(getCreatFrameSafe(item.frameIndex)));
        }
    }

    m_contentBrowser->AssignImageList(imgList, wxIMAGE_LIST_NORMAL);
    for (size_t i = 0; i < m_browserMeta.size(); ++i) {
        wxListItem li;
        li.SetId((long)i); li.SetImage((int)i); li.SetText(m_browserMeta[i].label);
        m_contentBrowser->InsertItem(li);
    }
}

void MiniGameAssembly1Editor::OnContentBrowserItemSelected(long itemIndex) {
    if (itemIndex < 0 || itemIndex >= (long)m_browserMeta.size() || m_isUpdatingUI) return;
    const auto& meta = m_browserMeta[itemIndex];

    if (m_gameKind == GameKind::Platfus && meta.category == 3 && meta.subType > 4 && m_canvas->GetPlatfusCreature3Bmps().empty()) {
        wxMessageBox(L"Tento objekt vyžaduje soubor 'potvory3.gfx', který je dostupný až v novějším vydání hry. V této verzi jej nelze umístit!", L"Nedostupný objekt", wxOK | wxICON_WARNING);
        return;
    }

    if (meta.category == 0) {
        if (m_gameKind == GameKind::Platfus && meta.asciiChar == 'V') {
            std::string relIni = m_canvas->GetPlatfusConfig().resolvedIniRelPath;
            ToLowerAscii(relIni);
            if (relIni.find("platfus") == std::string::npos) {
                wxMessageBox(
                    L"Zavřený startovní blok 'V' (ID 43) se používá až v novějším vydání (platfus2 a výše).\n"
                    L"Ve starším vydání (CDR-18 / blud.ini) hra používá blok 'U' pro Start i Cíl (startovní blok se pod hráčem zavře automaticky)!",
                    L"Verze hry (CDR-18)", wxOK | wxICON_INFORMATION);
                return;
            }
        }
        m_selectedGroundChar = meta.asciiChar;
        if (m_toolMode == 0) SetToolMode(1);
        RefreshLayerNotebookPage();
    }
    else if (meta.category == 2) {
        m_selectedKeyType = meta.subType;
        m_selectedEntityCategory = 1;
        SetToolMode(6);
        RefreshEntityInspectorUI();
    }
    else if (meta.category == 3) {
        if (meta.subType == -1) m_selectedEntityCategory = 0;
        else { m_selectedCreatType = meta.subType; m_selectedEntityCategory = 2; }
        SetToolMode(6);
        RefreshEntityInspectorUI();
    }
}

// ============================================================================
// Grid Access, Spinda Auto-Edges & Flood Fill
// ============================================================================

char MiniGameAssembly1Editor::GetLevelCell(int levelId, int layer, int gX, int gY) const {
    (void)layer;
    if (!m_canvas || gX < 0 || gX >= 100 || gY < 0 || gY >= 80) return '0';
    if (m_gameKind == GameKind::Spinda) {
        const auto& lvls = m_canvas->GetSpindaConfig().levels;
        if (!lvls.count(levelId)) return '0';
        const auto& mapRef = lvls.at(levelId).lines;
        if (mapRef.count(gY) && gX < (int)mapRef.at(gY).size()) return mapRef.at(gY)[gX];
    }
    else if (m_gameKind == GameKind::Platfus) {
        const auto& lvls = m_canvas->GetPlatfusConfig().levels;
        if (!lvls.count(levelId)) return '0';
        const auto& mapRef = lvls.at(levelId).lines;
        if (mapRef.count(gY) && gX < (int)mapRef.at(gY).size()) return mapRef.at(gY)[gX];
    }
    return '0';
}

void MiniGameAssembly1Editor::SetLevelCell(int levelId, int layer, int gX, int gY, char ch) {
    (void)layer;
    if (!m_canvas || gX < 0 || gX >= 100 || gY < 0 || gY >= 80) return;
    if (m_gameKind == GameKind::Spinda) {
        auto& lvl = m_canvas->GetSpindaConfigMutable().levels[levelId];
        if (!lvl.lines.count(gY) || lvl.lines[gY].size() < 100) lvl.lines[gY].resize(100, '0');
        lvl.lines[gY][gX] = ch;
    }
    else if (m_gameKind == GameKind::Platfus) {
        auto& lvl = m_canvas->GetPlatfusConfigMutable().levels[levelId];
        if (!lvl.lines.count(gY) || lvl.lines[gY].size() < 100) lvl.lines[gY].resize(100, '0');
        lvl.lines[gY][gX] = ch;
    }
}

// Recomputes the 4-neighbor bitmask auto-edge preview layer (ontopXX) for Spinda walls.
void MiniGameAssembly1Editor::RecalculateSpindaAutoEdges(int levelId) {
    if (!m_canvas || m_gameKind != GameKind::Spinda) return;
    auto& cfg = m_canvas->GetSpindaConfigMutable();
    if (!cfg.levels.count(levelId)) return;
    auto& lvl = cfg.levels[levelId];

    auto isWallChar = [&](int x, int y) -> bool {
        if (x < 0 || x >= 100 || y < 0 || y >= 80) return false;
        if (!lvl.lines.count(y) || x >= (int)lvl.lines[y].size()) return false;
        char c = lvl.lines[y][x];
        int raw = c - '1';
        return (raw >= cfg.gfxIns && raw < cfg.gfxIns + cfg.gfxWalls);
        };

    for (int y = 0; y < 80; ++y) {
        if (!lvl.ontop.count(y) || lvl.ontop[y].size() < 100) lvl.ontop[y].resize(100, '0');
        for (int x = 0; x < 100; ++x) {
            if (!isWallChar(x, y)) { lvl.ontop[y][x] = '0'; continue; }
            int mask = 0;
            if (isWallChar(x, y + 1)) mask |= 1;
            if (isWallChar(x + 1, y)) mask |= 2;
            if (isWallChar(x, y - 1)) mask |= 4;
            if (isWallChar(x - 1, y)) mask |= 8;
            lvl.ontop[y][x] = static_cast<char>('1' + mask);
        }
    }
}

void MiniGameAssembly1Editor::FloodFillLayer(int levelId, int layer, int startX, int startY, char replacement) {
    if (startX < 0 || startX >= 100 || startY < 0 || startY >= 80) return;
    char target = GetLevelCell(levelId, layer, startX, startY);
    if (target == replacement) return;

    if (m_gameKind == GameKind::Platfus && IsPlatfusPlatformChar(replacement) && target != '0') {
        wxMessageBox(L"Posuvné plošiny ('N'..'T') lze umístit pouze do prázdného prostoru ('0')!", L"Nepovolené umístění", wxOK | wxICON_WARNING);
        return;
    }

    auto canReplaceCell = [&](int cx, int cy) -> bool {
        bool isPlrOnly = false;
        if (IsCellRequiredByAnyEntityOrPath(m_gameKind, m_canvas, levelId, cx, cy, isPlrOnly)) {
            return isPlrOnly
                ? IsValidPlayerTile(m_gameKind, m_canvas, replacement)
                : IsWalkableCreatureFloor(m_gameKind, m_canvas, replacement);
        }
        return true;
        };

    if (!canReplaceCell(startX, startY)) {
        wxMessageBox(L"Nelze přepsat podlahu, na které stojí Hráč, Klíč/Zámek, Potvora nebo přes ni vede navigační trasa (wayXX)!",
            L"Kolize s entitou nebo trasou", wxOK | wxICON_WARNING);
        return;
    }

    std::queue<wxPoint> q;
    q.push(wxPoint(startX, startY));
    SetLevelCell(levelId, layer, startX, startY, replacement);

    const int dx[4] = { 1, -1, 0, 0 }, dy[4] = { 0, 0, 1, -1 };
    while (!q.empty()) {
        wxPoint p = q.front(); q.pop();
        for (int d = 0; d < 4; ++d) {
            int nx = p.x + dx[d], ny = p.y + dy[d];
            if (nx >= 0 && nx < 100 && ny >= 0 && ny < 80 && GetLevelCell(levelId, layer, nx, ny) == target && canReplaceCell(nx, ny)) {
                SetLevelCell(levelId, layer, nx, ny, replacement);
                q.push(wxPoint(nx, ny));
            }
        }
    }
}

// ============================================================================
// Canvas Interaction (Waypoints, Entities, Tile Painting)
// ============================================================================

void MiniGameAssembly1Editor::HandleCanvasAction(int gX, int gY, float worldX, float worldY, bool isRightClick, bool isDrag) {
    if (!m_canvas) return;
    int curId = GetActiveLevelId();

    if (isRightClick) {
        m_canvas->SetMga1SelectedCell(wxPoint(-1, -1));
        if (m_toolMode == 7) {
            m_activeLayer = 1;
            m_toolMode = 0;
            m_canvas->SetMga1ToolMode(0);
            RefreshLayerNotebookPage();
            RefreshEntityInspectorUI();
            PopulateContentBrowserForLayer();
            if (m_statusBar) m_statusBar->SetStatusText(L"Kreslení trasy dokončeno. Přepnuto na Vrstvu 2 (Entity) pro výběr další entity.");
        }
        else {
            m_canvas->SetSpindaSelectedInspectorItem("none");
            m_canvas->SetPlatfusSelectedInspectorItem("none");
        }
        m_canvas->Refresh(false);
        return;
    }

    if (!isDrag && !m_hasDragSnapshot) {
        m_dragStartSnapshot = CaptureSnapshot();
        m_hasDragSnapshot = true;
    }

    bool snap = m_canvas->IsMga1SnapEnabled();
    int keySnapX = snap ? (gX * 30) : (int)std::round(worldX);
    int keySnapY = snap ? (gY * 30) : (int)std::round(worldY);
    int entSnapX = snap ? (gX * 30 + 15) : (int)std::round(worldX);
    int entSnapY = snap ? (gY * 30 + 15) : (int)std::round(worldY);

    auto hasKeyOrLockAtCell = [&](int cx, int cy) -> bool {
        if (m_gameKind == GameKind::Spinda && m_canvas->GetSpindaConfig().levels.count(curId)) {
            for (const auto& k : m_canvas->GetSpindaConfig().levels.at(curId).keys)
                if ((k.x / 30) == cx && (k.y / 30) == cy) return true;
        }
        else if (m_gameKind == GameKind::Platfus && m_canvas->GetPlatfusConfig().levels.count(curId)) {
            for (const auto& k : m_canvas->GetPlatfusConfig().levels.at(curId).keys)
                if ((k.x / 30) == cx && (k.y / 30) == cy) return true;
        }
        return false;
        };

    // 1. Waypoint drawing tool (Tool 7 / Layer 3)
    if (m_toolMode == 7) {
        if (isDrag) return;
        if (m_activeLayer != 2) {
            m_activeLayer = 2;
            RefreshLayerNotebookPage();
            PopulateContentBrowserForLayer();
        }

        int crIdx = m_panel->ChC_ActiveEntite->GetSelection();
        if (crIdx < 0) crIdx = 0;

        int targetCellX = entSnapX / 30, targetCellY = entSnapY / 30;

        if (!IsWalkableCreatureFloor(m_gameKind, m_canvas, GetLevelCell(curId, 0, targetCellX, targetCellY))) {
            m_hasDragSnapshot = false;
            wxMessageBox(m_gameKind == GameKind::Platfus
                ? L"Navigační trasa potvory může vést pouze po základní podlaze ('1')!\nKliknutý bod byl zrušen — můžete pokračovat v kreslení trasy."
                : L"Navigační trasa potvory může vést pouze po pochozí podlaze, mostě nebo žebříku ('1'..'9', ':', '~', '<', '=')!\nKliknutý bod byl zrušen — můžete pokračovat v kreslení trasy.",
                L"Nepovolený bod trasy", wxOK | wxICON_WARNING);
            return;
        }

        if (hasKeyOrLockAtCell(targetCellX, targetCellY)) {
            m_hasDragSnapshot = false;
            wxMessageBox(L"Navigační trasa potvory nemůže vést přes klíč ani zámek!\nKliknutý bod byl zrušen — můžete pokračovat v kreslení trasy.",
                L"Kolize s klíčem / zámkem", wxOK | wxICON_WARNING);
            return;
        }

        if (IsCellUsedByOtherCreatureOrPath(m_gameKind, m_canvas, curId, crIdx, targetCellX, targetCellY)) {
            m_hasDragSnapshot = false;
            wxMessageBox(L"Navigační trasa potvory nemůže vést přes jinou potvoru ani křížit její trasu!\nKliknutý bod byl zrušen — můžete pokračovat v kreslení trasy.",
                L"Kolize s jinou potvorou / trasou", wxOK | wxICON_WARNING);
            return;
        }

        // Verify every cell along the straight segment from the previous waypoint to the new point
        auto isPathSegmentClear = [&](int x0, int y0, int x1, int y1, int& reasonOut) -> bool {
            reasonOut = 0;
            int cx0 = x0 / 30, cy0 = y0 / 30, cx1 = x1 / 30, cy1 = y1 / 30;
            int steps = std::max(std::abs(cx1 - cx0), std::abs(cy1 - cy0));
            if (steps == 0) return true;
            for (int s = 1; s <= steps; ++s) {
                int cx = (int)std::round(cx0 + (cx1 - cx0) * (double)s / steps);
                int cy = (int)std::round(cy0 + (cy1 - cy0) * (double)s / steps);
                if (!IsWalkableCreatureFloor(m_gameKind, m_canvas, GetLevelCell(curId, 0, cx, cy))) { reasonOut = 1; return false; }
                if (hasKeyOrLockAtCell(cx, cy)) { reasonOut = 2; return false; }
                if (IsCellUsedByOtherCreatureOrPath(m_gameKind, m_canvas, curId, crIdx, cx, cy)) { reasonOut = 3; return false; }
            }
            return true;
            };

        if (m_gameKind == GameKind::Spinda) {
            auto& crs = m_canvas->GetSpindaConfigMutable().levels[curId].creatures;
            if (crIdx >= 0 && crIdx < (int)crs.size()) {
                int prevX = crs[crIdx].ways.empty() ? crs[crIdx].x : crs[crIdx].ways.back().x;
                int prevY = crs[crIdx].ways.empty() ? crs[crIdx].y : crs[crIdx].ways.back().y;
                int failReason = 0;
                if (!isPathSegmentClear(prevX, prevY, entSnapX, entSnapY, failReason)) {
                    m_hasDragSnapshot = false;
                    wxString msg = (failReason == 2)
                        ? L"Spojnice trasy prochází přes klíč nebo zámek!\nKliknutý bod byl zrušen — můžete pokračovat v kreslení trasy."
                        : (failReason == 3)
                        ? L"Spojnice trasy kříží jinou potvoru nebo její navigační trasu!\nKliknutý bod byl zrušen — můžete pokračovat v kreslení trasy."
                        : L"Spojnice trasy prochází mimo pochozí podlahu, most nebo žebřík (přes zeď nebo prázdno)!\nKliknutý bod byl zrušen — můžete pokračovat v kreslení trasy.";
                    wxMessageBox(msg, L"Nepovolený úsek trasy", wxOK | wxICON_WARNING);
                    return;
                }
                crs[crIdx].ways.push_back({ entSnapX, entSnapY });
                m_selectedWaypointIndex = (int)crs[crIdx].ways.size() - 1;
            }
        }
        else if (m_gameKind == GameKind::Platfus) {
            auto& crs = m_canvas->GetPlatfusConfigMutable().levels[curId].creatures;
            if (crIdx >= 0 && crIdx < (int)crs.size()) {
                int prevX = crs[crIdx].ways.empty() ? crs[crIdx].x : crs[crIdx].ways.back().x;
                int prevY = crs[crIdx].ways.empty() ? crs[crIdx].y : crs[crIdx].ways.back().y;
                int failReason = 0;
                if (!isPathSegmentClear(prevX, prevY, entSnapX, entSnapY, failReason)) {
                    m_hasDragSnapshot = false;
                    wxString msg = (failReason == 2)
                        ? L"Spojnice trasy prochází přes klíč nebo zámek!\nKliknutý bod byl zrušen — můžete pokračovat v kreslení trasy."
                        : (failReason == 3)
                        ? L"Spojnice trasy kříží jinou potvoru nebo její navigační trasu!\nKliknutý bod byl zrušen — můžete pokračovat v kreslení trasy."
                        : L"Spojnice trasy prochází mimo základní podlahu ('1') (přes zeď nebo prázdno)!\nKliknutý bod byl zrušen — můžete pokračovat v kreslení trasy.";
                    wxMessageBox(msg, L"Nepovolený úsek trasy", wxOK | wxICON_WARNING);
                    return;
                }
                crs[crIdx].ways.push_back({ entSnapX, entSnapY });
                m_selectedWaypointIndex = (int)crs[crIdx].ways.size() - 1;
            }
        }
        RefreshWaypointsUI();
        m_canvas->Refresh(false);
        return;
    }

    // 2. Entity placement / move tool (Tool 6 / Layer 2)
    if (m_toolMode == 6) {
        if (m_activeLayer != 1) {
            if (m_statusBar) m_statusBar->SetStatusText(L"Pro umísťování a posun entit (Hráč, klíče, potvory) musíte být na Vrstvě 2 (Entity)!");
            return;
        }

        int targetCellX = entSnapX / 30, targetCellY = entSnapY / 30;
        char targetCellCh = GetLevelCell(curId, 0, targetCellX, targetCellY);

        auto isPlayerAtCell = [&](int cx, int cy) -> bool {
            if (m_gameKind == GameKind::Spinda && m_canvas->GetSpindaConfig().levels.count(curId)) {
                const auto& lvl = m_canvas->GetSpindaConfig().levels.at(curId);
                return ((lvl.plrX / 30) == cx && (lvl.plrY / 30) == cy);
            }
            if (m_gameKind == GameKind::Platfus && m_canvas->GetPlatfusConfig().levels.count(curId)) {
                const auto& lvl = m_canvas->GetPlatfusConfig().levels.at(curId);
                return ((lvl.plrX / 30) == cx && (lvl.plrY / 30) == cy);
            }
            return false;
            };

        if (m_selectedEntityCategory == 0) {
            if (!IsValidPlayerTile(m_gameKind, m_canvas, targetCellCh) ||
                hasKeyOrLockAtCell(targetCellX, targetCellY) ||
                IsCellUsedByOtherCreatureOrPath(m_gameKind, m_canvas, curId, -1, targetCellX, targetCellY))
            {
                if (!isDrag) {
                    m_hasDragSnapshot = false;
                    wxMessageBox(m_gameKind == GameKind::Platfus
                        ? L"Hráče (Platfuse) lze umístit pouze na volnou základní podlahu ('1') nebo na blok Start/Cíl ('U' / 'V') mimo klíče, zámky a trasy potvor!"
                        : L"Hráče (Pinďu) lze umístit pouze na volnou pochozí podlahu, most, žebřík nebo blok Start/Cíl ('U' / 'V') mimo klíče, zámky a trasy potvor!",
                        L"Nepovolené umístění hráče", wxOK | wxICON_WARNING);
                }
                return;
            }
            if (m_gameKind == GameKind::Spinda) {
                m_canvas->GetSpindaConfigMutable().levels[curId].plrX = entSnapX;
                m_canvas->GetSpindaConfigMutable().levels[curId].plrY = entSnapY;
                m_canvas->SetSpindaSelectedInspectorItem("player");
            }
            else if (m_gameKind == GameKind::Platfus) {
                m_canvas->GetPlatfusConfigMutable().levels[curId].plrX = entSnapX;
                m_canvas->GetPlatfusConfigMutable().levels[curId].plrY = entSnapY;
                m_canvas->SetPlatfusSelectedInspectorItem("player");
            }
        }
        else if (!isDrag && m_selectedEntityCategory == 1) {
            int keyCellX = keySnapX / 30, keyCellY = keySnapY / 30;
            char keyCellCh = GetLevelCell(curId, 0, keyCellX, keyCellY);

            if (!IsValidKeyLockTile(m_gameKind, m_canvas, keyCellCh) ||
                isPlayerAtCell(keyCellX, keyCellY) ||
                hasKeyOrLockAtCell(keyCellX, keyCellY) ||
                IsCellUsedByOtherCreatureOrPath(m_gameKind, m_canvas, curId, -1, keyCellX, keyCellY))
            {
                m_hasDragSnapshot = false;
                wxMessageBox(m_gameKind == GameKind::Platfus
                    ? L"Klíče a zámky lze umístit pouze na volnou základní podlahu ('1') mimo hráče, jiné klíče, potvory, jejich trasy a bloky Start/Cíl ('U' / 'V')!"
                    : L"Klíče a zámky lze umístit pouze na volnou pochozí podlahu, most nebo žebřík ('1'..'9', ':', '~', '<', '=') mimo hráče, jiné klíče, potvory, jejich trasy a bloky Start/Cíl ('U' / 'V')!",
                    L"Nepovolené umístění klíče / zámku", wxOK | wxICON_WARNING);
                return;
            }

            if (m_gameKind == GameKind::Spinda) {
                auto& keys = m_canvas->GetSpindaConfigMutable().levels[curId].keys;
                keys.push_back({ m_selectedKeyType, keySnapX, keySnapY });
                m_selectedEntityIndex = (int)keys.size() - 1;
                m_canvas->SetSpindaSelectedInspectorItem("key_" + std::to_string(m_selectedEntityIndex));
            }
            else if (m_gameKind == GameKind::Platfus) {
                auto& keys = m_canvas->GetPlatfusConfigMutable().levels[curId].keys;
                keys.push_back({ m_selectedKeyType, keySnapX, keySnapY });
                m_selectedEntityIndex = (int)keys.size() - 1;
                m_canvas->SetPlatfusSelectedInspectorItem("key_" + std::to_string(m_selectedEntityIndex));
            }
        }
        else if (!isDrag && m_selectedEntityCategory == 2) {
            if (m_gameKind == GameKind::Platfus && m_selectedCreatType > 4 && m_canvas->GetPlatfusCreature3Bmps().empty()) {
                m_hasDragSnapshot = false;
                wxMessageBox(L"Tento objekt vyžaduje soubor 'potvory3.gfx', který je dostupný až v novějším vydání hry!", L"Nedostupný objekt", wxOK | wxICON_WARNING);
                return;
            }
            if (!IsWalkableCreatureFloor(m_gameKind, m_canvas, targetCellCh) ||
                isPlayerAtCell(targetCellX, targetCellY) ||
                hasKeyOrLockAtCell(targetCellX, targetCellY) ||
                IsCellUsedByOtherCreatureOrPath(m_gameKind, m_canvas, curId, -1, targetCellX, targetCellY))
            {
                m_hasDragSnapshot = false;
                wxMessageBox(m_gameKind == GameKind::Platfus
                    ? L"Potvory lze umístit pouze na volnou základní podlahu ('1') mimo hráče, klíče, zámky a trasy ostatních potvor!"
                    : L"Potvory lze umístit pouze na volnou pochozí podlahu, most nebo žebřík ('1'..'9', ':', '~', '<', '=') mimo hráče, klíče, zámky a trasy ostatních potvor!",
                    L"Nepovolené umístění potvory", wxOK | wxICON_WARNING);
                return;
            }
            if (m_gameKind == GameKind::Spinda) {
                auto& crs = m_canvas->GetSpindaConfigMutable().levels[curId].creatures;
                SpindaCreature nc; nc.type = m_selectedCreatType; nc.x = entSnapX; nc.y = entSnapY;
                crs.push_back(nc);
                m_selectedEntityIndex = (int)crs.size() - 1;
                m_canvas->SetSpindaSelectedInspectorItem("creature_" + std::to_string(m_selectedEntityIndex));
            }
            else if (m_gameKind == GameKind::Platfus) {
                auto& crs = m_canvas->GetPlatfusConfigMutable().levels[curId].creatures;
                PlatfusCreature nc; nc.type = m_selectedCreatType; nc.x = entSnapX; nc.y = entSnapY;
                crs.push_back(nc);
                m_selectedEntityIndex = (int)crs.size() - 1;
                m_canvas->SetPlatfusSelectedInspectorItem("creature_" + std::to_string(m_selectedEntityIndex));
            }
        }
        RefreshEntityInspectorUI();
        RefreshWaypointsUI();
        RefreshLevelDropdown();
        m_canvas->Refresh(false);
        return;
    }

    // 3. Select tool (Tool 0)
    if (m_toolMode == 0) {
        if (!isDrag) {
            if (m_activeLayer == 1) {
                m_canvas->SetMga1SelectedCell(wxPoint(-1, -1));
                if (m_gameKind == GameKind::Spinda && m_canvas->GetSpindaConfig().levels.count(curId)) {
                    const auto& lvl = m_canvas->GetSpindaConfig().levels.at(curId);
                    if (std::hypot(worldX - lvl.plrX, worldY - lvl.plrY) <= 20.0f) {
                        m_selectedEntityCategory = 0; m_selectedEntityIndex = 0;
                        m_canvas->SetSpindaSelectedInspectorItem("player");
                        RefreshEntityInspectorUI();
                        return;
                    }
                    for (size_t i = 0; i < lvl.creatures.size(); ++i) {
                        if (std::hypot(worldX - lvl.creatures[i].x, worldY - lvl.creatures[i].y) <= 20.0f) {
                            m_selectedEntityCategory = 2; m_selectedEntityIndex = (int)i;
                            m_canvas->SetSpindaSelectedInspectorItem("creature_" + std::to_string(i));
                            RefreshEntityInspectorUI(); RefreshWaypointsUI();
                            return;
                        }
                    }
                    for (size_t i = 0; i < lvl.keys.size(); ++i) {
                        if (worldX >= lvl.keys[i].x && worldX <= lvl.keys[i].x + 30 &&
                            worldY >= lvl.keys[i].y && worldY <= lvl.keys[i].y + 30) {
                            m_selectedEntityCategory = 1; m_selectedEntityIndex = (int)i;
                            m_canvas->SetSpindaSelectedInspectorItem("key_" + std::to_string(i));
                            RefreshEntityInspectorUI();
                            return;
                        }
                    }
                    m_canvas->SetSpindaSelectedInspectorItem("none");
                }
                else if (m_gameKind == GameKind::Platfus && m_canvas->GetPlatfusConfig().levels.count(curId)) {
                    const auto& lvl = m_canvas->GetPlatfusConfig().levels.at(curId);
                    if (std::hypot(worldX - lvl.plrX, worldY - lvl.plrY) <= 20.0f) {
                        m_selectedEntityCategory = 0; m_selectedEntityIndex = 0;
                        m_canvas->SetPlatfusSelectedInspectorItem("player");
                        RefreshEntityInspectorUI();
                        return;
                    }
                    for (size_t i = 0; i < lvl.creatures.size(); ++i) {
                        if (std::hypot(worldX - lvl.creatures[i].x, worldY - lvl.creatures[i].y) <= 20.0f) {
                            m_selectedEntityCategory = 2; m_selectedEntityIndex = (int)i;
                            m_canvas->SetPlatfusSelectedInspectorItem("creature_" + std::to_string(i));
                            RefreshEntityInspectorUI(); RefreshWaypointsUI();
                            return;
                        }
                    }
                    for (size_t i = 0; i < lvl.keys.size(); ++i) {
                        if (worldX >= lvl.keys[i].x && worldX <= lvl.keys[i].x + 30 &&
                            worldY >= lvl.keys[i].y && worldY <= lvl.keys[i].y + 30) {
                            m_selectedEntityCategory = 1; m_selectedEntityIndex = (int)i;
                            m_canvas->SetPlatfusSelectedInspectorItem("key_" + std::to_string(i));
                            RefreshEntityInspectorUI();
                            return;
                        }
                    }
                    m_canvas->SetPlatfusSelectedInspectorItem("none");
                }
                return;
            }
            else if (m_activeLayer == 2) {
                m_canvas->SetMga1SelectedCell(wxPoint(-1, -1));
                if (m_gameKind == GameKind::Spinda && m_canvas->GetSpindaConfig().levels.count(curId)) {
                    const auto& crs = m_canvas->GetSpindaConfig().levels.at(curId).creatures;
                    for (size_t i = 0; i < crs.size(); ++i) {
                        if (std::hypot(worldX - crs[i].x, worldY - crs[i].y) <= 20.0f) {
                            m_selectedEntityCategory = 2; m_selectedEntityIndex = (int)i; m_selectedWaypointIndex = 0;
                            m_canvas->SetSpindaSelectedInspectorItem("creature_" + std::to_string(i));
                            RefreshEntityInspectorUI(); RefreshWaypointsUI();
                            return;
                        }
                        for (size_t w = 0; w < crs[i].ways.size(); ++w) {
                            if (std::hypot(worldX - crs[i].ways[w].x, worldY - crs[i].ways[w].y) <= 16.0f) {
                                m_selectedEntityCategory = 2; m_selectedEntityIndex = (int)i; m_selectedWaypointIndex = (int)w;
                                m_canvas->SetSpindaSelectedInspectorItem("creature_" + std::to_string(i));
                                RefreshEntityInspectorUI(); RefreshWaypointsUI();
                                return;
                            }
                        }
                    }
                }
                else if (m_gameKind == GameKind::Platfus && m_canvas->GetPlatfusConfig().levels.count(curId)) {
                    const auto& crs = m_canvas->GetPlatfusConfig().levels.at(curId).creatures;
                    for (size_t i = 0; i < crs.size(); ++i) {
                        if (std::hypot(worldX - crs[i].x, worldY - crs[i].y) <= 20.0f) {
                            m_selectedEntityCategory = 2; m_selectedEntityIndex = (int)i; m_selectedWaypointIndex = 0;
                            m_canvas->SetPlatfusSelectedInspectorItem("creature_" + std::to_string(i));
                            RefreshEntityInspectorUI(); RefreshWaypointsUI();
                            return;
                        }
                        for (size_t w = 0; w < crs[i].ways.size(); ++w) {
                            if (std::hypot(worldX - crs[i].ways[w].x, worldY - crs[i].ways[w].y) <= 16.0f) {
                                m_selectedEntityCategory = 2; m_selectedEntityIndex = (int)i; m_selectedWaypointIndex = (int)w;
                                m_canvas->SetPlatfusSelectedInspectorItem("creature_" + std::to_string(i));
                                RefreshEntityInspectorUI(); RefreshWaypointsUI();
                                return;
                            }
                        }
                    }
                }
                return;
            }

            m_canvas->SetSpindaSelectedInspectorItem("none");
            m_canvas->SetPlatfusSelectedInspectorItem("none");
            m_canvas->SetMga1SelectedCell(wxPoint(gX, gY));

            char ch = GetLevelCell(curId, 0, gX, gY);
            if (ch != '0') {
                if (ch == ';') ch = '~';
                m_selectedGroundChar = ch;
                RefreshLayerNotebookPage();

                if (m_contentBrowser && m_activeLayer == 0) {
                    m_isUpdatingUI = true;
                    for (size_t i = 0; i < m_browserMeta.size(); ++i) {
                        if (m_browserMeta[i].category == 0 && m_browserMeta[i].asciiChar == ch) {
                            m_contentBrowser->SetItemState((long)i, wxLIST_STATE_SELECTED | wxLIST_STATE_FOCUSED, wxLIST_STATE_SELECTED | wxLIST_STATE_FOCUSED);
                            m_contentBrowser->EnsureVisible((long)i);
                        }
                        else m_contentBrowser->SetItemState((long)i, 0, wxLIST_STATE_SELECTED);
                    }
                    m_isUpdatingUI = false;
                }
            }
        }
        return;
    }

    char paintChar = (m_toolMode == 2) ? '0' : m_selectedGroundChar;

    // 4. Brush (Tool 1) & Eraser (Tool 2)
    if (m_toolMode == 1 || m_toolMode == 2) {
        if (m_activeLayer == 1) {
            if (m_toolMode == 2 && !isDrag) {
                if (m_gameKind == GameKind::Spinda && m_canvas->GetSpindaConfig().levels.count(curId)) {
                    auto& lvl = m_canvas->GetSpindaConfigMutable().levels[curId];
                    for (size_t i = 0; i < lvl.creatures.size(); ++i) {
                        if (std::hypot(worldX - lvl.creatures[i].x, worldY - lvl.creatures[i].y) <= 20.0f) {
                            lvl.creatures.erase(lvl.creatures.begin() + i);
                            m_canvas->SetSpindaSelectedInspectorItem("none");
                            RefreshEntityInspectorUI(); RefreshWaypointsUI(); RefreshLevelDropdown();
                            return;
                        }
                    }
                    for (size_t i = 0; i < lvl.keys.size(); ++i) {
                        if (worldX >= lvl.keys[i].x && worldX <= lvl.keys[i].x + 30 &&
                            worldY >= lvl.keys[i].y && worldY <= lvl.keys[i].y + 30) {
                            lvl.keys.erase(lvl.keys.begin() + i);
                            m_canvas->SetSpindaSelectedInspectorItem("none");
                            RefreshEntityInspectorUI(); RefreshLevelDropdown();
                            return;
                        }
                    }
                }
                else if (m_gameKind == GameKind::Platfus && m_canvas->GetPlatfusConfig().levels.count(curId)) {
                    auto& lvl = m_canvas->GetPlatfusConfigMutable().levels[curId];
                    for (size_t i = 0; i < lvl.creatures.size(); ++i) {
                        if (std::hypot(worldX - lvl.creatures[i].x, worldY - lvl.creatures[i].y) <= 20.0f) {
                            lvl.creatures.erase(lvl.creatures.begin() + i);
                            m_canvas->SetPlatfusSelectedInspectorItem("none");
                            RefreshEntityInspectorUI(); RefreshWaypointsUI(); RefreshLevelDropdown();
                            return;
                        }
                    }
                    for (size_t i = 0; i < lvl.keys.size(); ++i) {
                        if (worldX >= lvl.keys[i].x && worldX <= lvl.keys[i].x + 30 &&
                            worldY >= lvl.keys[i].y && worldY <= lvl.keys[i].y + 30) {
                            lvl.keys.erase(lvl.keys.begin() + i);
                            m_canvas->SetPlatfusSelectedInspectorItem("none");
                            RefreshEntityInspectorUI(); RefreshLevelDropdown();
                            return;
                        }
                    }
                }
            }
            return;
        }

        if (m_activeLayer == 2) {
            if (m_toolMode == 2 && !isDrag) {
                if (m_gameKind == GameKind::Spinda && m_canvas->GetSpindaConfig().levels.count(curId)) {
                    auto& crs = m_canvas->GetSpindaConfigMutable().levels[curId].creatures;
                    for (size_t i = 0; i < crs.size(); ++i) {
                        bool hit = (std::hypot(worldX - crs[i].x, worldY - crs[i].y) <= 20.0f);
                        for (size_t w = 0; !hit && w < crs[i].ways.size(); ++w)
                            if (std::hypot(worldX - crs[i].ways[w].x, worldY - crs[i].ways[w].y) <= 16.0f) hit = true;
                        if (hit) {
                            crs[i].ways.clear();
                            m_selectedEntityCategory = 2; m_selectedEntityIndex = (int)i; m_selectedWaypointIndex = -1;
                            m_canvas->SetSpindaSelectedInspectorItem("creature_" + std::to_string(i));
                            RefreshEntityInspectorUI(); RefreshWaypointsUI();
                            return;
                        }
                    }
                }
                else if (m_gameKind == GameKind::Platfus && m_canvas->GetPlatfusConfig().levels.count(curId)) {
                    auto& crs = m_canvas->GetPlatfusConfigMutable().levels[curId].creatures;
                    for (size_t i = 0; i < crs.size(); ++i) {
                        bool hit = (std::hypot(worldX - crs[i].x, worldY - crs[i].y) <= 20.0f);
                        for (size_t w = 0; !hit && w < crs[i].ways.size(); ++w)
                            if (std::hypot(worldX - crs[i].ways[w].x, worldY - crs[i].ways[w].y) <= 16.0f) hit = true;
                        if (hit) {
                            crs[i].ways.clear();
                            m_selectedEntityCategory = 2; m_selectedEntityIndex = (int)i; m_selectedWaypointIndex = -1;
                            m_canvas->SetPlatfusSelectedInspectorItem("creature_" + std::to_string(i));
                            RefreshEntityInspectorUI(); RefreshWaypointsUI();
                            return;
                        }
                    }
                }
            }
            return;
        }

        if (m_activeLayer != 0) return;

        int bw = m_panel->SpnCtrl_XSizeBrush->GetValue();
        int bh = m_panel->SpnCtrl_YSizeBrush->GetValue();
        bool blockedByNonVoid = false;
        bool blockedByEntityOrPath = false;

        for (int dy = 0; dy < bh; ++dy) {
            for (int dx = 0; dx < bw; ++dx) {
                int tx = gX + dx, ty = gY + dy;

                if (m_toolMode == 1 && m_gameKind == GameKind::Platfus && IsPlatfusPlatformChar(paintChar)) {
                    char existing = GetLevelCell(curId, 0, tx, ty);
                    if (existing != '0' && !IsPlatfusPlatformChar(existing)) { blockedByNonVoid = true; continue; }
                }

                bool isPlrOnly = false;
                if (IsCellRequiredByAnyEntityOrPath(m_gameKind, m_canvas, curId, tx, ty, isPlrOnly)) {
                    bool newTileValid = isPlrOnly
                        ? IsValidPlayerTile(m_gameKind, m_canvas, paintChar)
                        : IsWalkableCreatureFloor(m_gameKind, m_canvas, paintChar);
                    if (!newTileValid) { blockedByEntityOrPath = true; continue; }
                }

                SetLevelCell(curId, 0, tx, ty, paintChar);
            }
        }
        if (blockedByNonVoid && !isDrag) {
            wxMessageBox(L"Posuvné plošiny ('N'..'T') lze umísťovat pouze do prázdného prostoru ('0'), nikoliv na podlahu nebo zeď!",
                L"Nepovolené umístění plošiny", wxOK | wxICON_WARNING);
        }
        if (blockedByEntityOrPath && !isDrag) {
            wxMessageBox(L"Nelze smazat nebo zneprůchodnit podlahu, na které stojí Hráč, Klíč/Zámek, Potvora nebo přes ni vede navigační trasa (wayXX)!",
                L"Kolize s entitou nebo trasou", wxOK | wxICON_WARNING);
        }
        RecalculateSpindaAutoEdges(curId);
    }
    else if (m_toolMode == 3 && !isDrag && m_activeLayer == 0) {
        FloodFillLayer(curId, 0, gX, gY, paintChar);
        RecalculateSpindaAutoEdges(curId);
    }
    else if (m_toolMode == 5 && !isDrag && m_activeLayer == 0) {
        char sampled = GetLevelCell(curId, 0, gX, gY);
        if (sampled != '0') {
            if (sampled == ';') sampled = '~';
            m_selectedGroundChar = sampled;
            RefreshLayerNotebookPage();
            SetToolMode(1);
        }
    }
}

void MiniGameAssembly1Editor::HandleCanvasMouseUp(int gX, int gY, float worldX, float worldY) {
    (void)worldX; (void)worldY;
    if (!m_canvas) return;
    int curId = GetActiveLevelId();

    // Finalize rectangle fill on Layer 0
    if (m_toolMode == 4 && m_activeLayer == 0) {
        wxPoint start = m_canvas->GetMga1RectStart();
        if (start.x >= 0 && start.y >= 0) {
            int x1 = std::max(0, std::min(start.x, gX)), y1 = std::max(0, std::min(start.y, gY));
            int x2 = std::min(99, std::max(start.x, gX)), y2 = std::min(79, std::max(start.y, gY));
            bool blockedByNonVoid = false;
            bool blockedByEntityOrPath = false;
            for (int y = y1; y <= y2; ++y) {
                for (int x = x1; x <= x2; ++x) {
                    if (m_gameKind == GameKind::Platfus && IsPlatfusPlatformChar(m_selectedGroundChar)) {
                        char existing = GetLevelCell(curId, 0, x, y);
                        if (existing != '0' && !IsPlatfusPlatformChar(existing)) { blockedByNonVoid = true; continue; }
                    }

                    bool isPlrOnly = false;
                    if (IsCellRequiredByAnyEntityOrPath(m_gameKind, m_canvas, curId, x, y, isPlrOnly)) {
                        bool newTileValid = isPlrOnly
                            ? IsValidPlayerTile(m_gameKind, m_canvas, m_selectedGroundChar)
                            : IsWalkableCreatureFloor(m_gameKind, m_canvas, m_selectedGroundChar);
                        if (!newTileValid) { blockedByEntityOrPath = true; continue; }
                    }

                    SetLevelCell(curId, 0, x, y, m_selectedGroundChar);
                }
            }
            if (blockedByNonVoid) {
                wxMessageBox(L"Posuvné plošiny ('N'..'T') byly umístěny pouze do prázdných buněk ('0') — na existující podlahu či zdi je umístit nelze!",
                    L"Info", wxOK | wxICON_INFORMATION);
            }
            if (blockedByEntityOrPath) {
                wxMessageBox(L"Některé buňky nebyly přepsány, protože na nich stojí Hráč, Klíč/Zámek, Potvora nebo přes ně vede navigační trasa!",
                    L"Kolize s entitou nebo trasou", wxOK | wxICON_WARNING);
            }
            RecalculateSpindaAutoEdges(curId);
        }
    }

    if (m_hasDragSnapshot) {
        m_hasDragSnapshot = false;
        PushHistory("Úprava v plátně Assembly 1", m_dragStartSnapshot, CaptureSnapshot());
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
    }
}

// ============================================================================
// Tool Toggles, Deletion, Save & Revert
// ============================================================================

void MiniGameAssembly1Editor::SetToolMode(int mode) {
    m_toolMode = mode;
    if (m_canvas) m_canvas->SetMga1ToolMode(mode);

    if (mode == 6 && m_activeLayer != 1) {
        m_activeLayer = 1;
        RefreshLayerNotebookPage();
        RefreshEntityInspectorUI();
        PopulateContentBrowserForLayer();
    }
    else if (mode == 7 && m_activeLayer != 2) {
        m_activeLayer = 2;
        RefreshLayerNotebookPage();
        RefreshWaypointsUI();
        PopulateContentBrowserForLayer();
    }
}

void MiniGameAssembly1Editor::ToggleDrawPathTool() { SetToolMode(m_toolMode == 7 ? 0 : 7); }
void MiniGameAssembly1Editor::ToggleGrid() { if (m_canvas) m_canvas->SetMga1ShowGrid(!m_canvas->IsMga1GridShown()); }
void MiniGameAssembly1Editor::ToggleSnap() { if (m_canvas) m_canvas->SetMga1SnapToGrid(!m_canvas->IsMga1SnapEnabled()); }

void MiniGameAssembly1Editor::DeleteSelectedEntity() {
    if (!m_canvas) return;
    int curId = GetActiveLevelId();

    // Layer 1: Delete selected tile
    if (m_activeLayer == 0) {
        wxPoint selCell = m_canvas->GetMga1SelectedCell();
        if (selCell.x >= 0 && selCell.x < 100 && selCell.y >= 0 && selCell.y < 80) {
            bool isPlrOnly = false;
            if (IsCellRequiredByAnyEntityOrPath(m_gameKind, m_canvas, curId, selCell.x, selCell.y, isPlrOnly)) {
                wxMessageBox(L"Nelze smazat podlahu, na které stojí Hráč, Klíč/Zámek, Potvora nebo přes ni vede navigační trasa (wayXX)!",
                    L"Kolize s entitou nebo trasou", wxOK | wxICON_WARNING);
                return;
            }
            Mga1Snapshot before = CaptureSnapshot();
            SetLevelCell(curId, 0, selCell.x, selCell.y, '0');
            RecalculateSpindaAutoEdges(curId);
            PushHistory("Smazání dlaždice", before, CaptureSnapshot());
            m_canvas->Refresh(false);
        }
        return;
    }

    // Layer 3: Clear entire waypoint path of selected creature
    if (m_activeLayer == 2) {
        int crIdx = m_panel->ChC_ActiveEntite->GetSelection();
        if (crIdx < 0) return;

        Mga1Snapshot before = CaptureSnapshot();
        if (m_gameKind == GameKind::Spinda && m_canvas->GetSpindaConfig().levels.count(curId)) {
            auto& crs = m_canvas->GetSpindaConfigMutable().levels[curId].creatures;
            if (crIdx < (int)crs.size()) crs[crIdx].ways.clear();
        }
        else if (m_gameKind == GameKind::Platfus && m_canvas->GetPlatfusConfig().levels.count(curId)) {
            auto& crs = m_canvas->GetPlatfusConfigMutable().levels[curId].creatures;
            if (crIdx < (int)crs.size()) crs[crIdx].ways.clear();
        }
        PushHistory("Smazání celé trasy potvory", before, CaptureSnapshot());
        m_selectedWaypointIndex = -1;
        RefreshEntityInspectorUI();
        RefreshWaypointsUI();
        m_canvas->Refresh(false);
        return;
    }

    // Layer 2: Delete selected key/lock or creature
    if (m_selectedEntityCategory == 0) {
        wxMessageBox(L"Startovní pozici hráče nelze smazat, pouze přesunout!", L"Info", wxOK | wxICON_INFORMATION);
        return;
    }

    Mga1Snapshot before = CaptureSnapshot();
    if (m_gameKind == GameKind::Spinda && m_canvas->GetSpindaConfig().levels.count(curId)) {
        auto& lvl = m_canvas->GetSpindaConfigMutable().levels[curId];
        if (m_selectedEntityCategory == 1 && m_selectedEntityIndex >= 0 && m_selectedEntityIndex < (int)lvl.keys.size()) {
            lvl.keys.erase(lvl.keys.begin() + m_selectedEntityIndex);
            m_canvas->SetSpindaSelectedInspectorItem("none");
        }
        else if (m_selectedEntityCategory == 2 && m_selectedEntityIndex >= 0 && m_selectedEntityIndex < (int)lvl.creatures.size()) {
            lvl.creatures.erase(lvl.creatures.begin() + m_selectedEntityIndex);
            m_canvas->SetSpindaSelectedInspectorItem("none");
        }
    }
    else if (m_gameKind == GameKind::Platfus && m_canvas->GetPlatfusConfig().levels.count(curId)) {
        auto& lvl = m_canvas->GetPlatfusConfigMutable().levels[curId];
        if (m_selectedEntityCategory == 1 && m_selectedEntityIndex >= 0 && m_selectedEntityIndex < (int)lvl.keys.size()) {
            lvl.keys.erase(lvl.keys.begin() + m_selectedEntityIndex);
            m_canvas->SetPlatfusSelectedInspectorItem("none");
        }
        else if (m_selectedEntityCategory == 2 && m_selectedEntityIndex >= 0 && m_selectedEntityIndex < (int)lvl.creatures.size()) {
            lvl.creatures.erase(lvl.creatures.begin() + m_selectedEntityIndex);
            m_canvas->SetPlatfusSelectedInspectorItem("none");
        }
    }
    PushHistory("Smazání vybrané entity", before, CaptureSnapshot());
    RefreshEntityInspectorUI();
    RefreshWaypointsUI();
    RefreshLevelDropdown();
    if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
    m_canvas->Refresh(false);
}

// Validates that every creature has at least 2 waypoints, then encodes the active game INI and updates master INI medals.
bool MiniGameAssembly1Editor::SilentSave() {
    if (!m_projectManager || !m_canvas) return false;

    if (m_gameKind == GameKind::Spinda) {
        for (const auto& [lvlId, lvl] : m_canvas->GetSpindaConfig().levels) {
            for (size_t i = 0; i < lvl.creatures.size(); ++i) {
                if (lvl.creatures[i].ways.size() < 2) {
                    wxMessageBox(wxString::Format(
                        L"Nelze uložit ani spustit test hry!\n\n"
                        L"V úrovni %d má potvora cr%02zu pouze %zu bodů trasy (wayXX).\n"
                        L"Každá potvora musí mít vytvořené alespoň 2 body trasy!",
                        lvlId, i, lvl.creatures[i].ways.size()),
                        L"Chybějící trasa potvory", wxOK | wxICON_ERROR);
                    return false;
                }
            }
        }
    }
    else if (m_gameKind == GameKind::Platfus) {
        for (const auto& [lvlId, lvl] : m_canvas->GetPlatfusConfig().levels) {
            for (size_t i = 0; i < lvl.creatures.size(); ++i) {
                if (lvl.creatures[i].ways.size() < 2) {
                    wxMessageBox(wxString::Format(
                        L"Nelze uložit ani spustit test hry!\n\n"
                        L"V úrovni %d má potvora cr%02zu pouze %zu bodů trasy (wayXX).\n"
                        L"Každá potvora musí mít vytvořené alespoň 2 body trasy!",
                        lvlId, i, lvl.creatures[i].ways.size()),
                        L"Chybějící trasa potvory", wxOK | wxICON_ERROR);
                    return false;
                }
            }
        }
    }

    std::filesystem::path editRoot = m_projectManager->GetCurrentProject().projectRoot / "Edit";
    std::string cdrIssue = m_projectManager->GetCurrentProject().cdrIssue;

    bool ok = false;
    std::string relPath;

    if (m_gameKind == GameKind::Spinda) {
        relPath = SpindaEncoder::ResolveValidatedRelativePath(m_minigameName, editRoot, cdrIssue);
        std::filesystem::path origPath = m_projectManager->GetOriginalFilePath(relPath);
        std::filesystem::path targetEditedPath = m_projectManager->GetEditedFilePath(relPath);
        ok = SpindaEncoder::Encode(m_canvas->GetSpindaConfig(), origPath, targetEditedPath);
    }
    else if (m_gameKind == GameKind::Platfus) {
        relPath = PlatfusEncoder::ResolveValidatedRelativePath(m_minigameName, editRoot, cdrIssue);
        std::filesystem::path origPath = m_projectManager->GetOriginalFilePath(relPath);
        std::filesystem::path targetEditedPath = m_projectManager->GetEditedFilePath(relPath);
        ok = PlatfusEncoder::Encode(m_canvas->GetPlatfusConfig(), origPath, targetEditedPath);
    }

    if (ok && !relPath.empty()) {
        std::filesystem::path targetEditedPath = m_projectManager->GetEditedFilePath(relPath);
        std::ifstream in(targetEditedPath, std::ios::binary);
        std::ostringstream ss; ss << in.rdbuf();
        m_projectManager->SaveIniModification(relPath, ss.str());

        SaveMedalsAndParamsToCdromekIni();
        m_isDirty = false;
        UpdateTitleDirtyState();
    }
    return ok;
}

bool MiniGameAssembly1Editor::Save() {
    if (!m_isDirty) {
        wxMessageBox(L"Nejsou k dispozici žádné neuložené změny.", L"Info", wxOK | wxICON_INFORMATION);
        return true;
    }
    if (SilentSave()) {
        if (m_statusBar) m_statusBar->SetStatusText(L"Minihra Assembly 1 byla úspěšně uložena do složky Edited a DB.");
        wxMessageBox(L"Změny v minihře Assembly 1 byly úspěšně uloženy!", L"Uloženo", wxOK | wxICON_INFORMATION);
        return true;
    }
    return false;
}

void MiniGameAssembly1Editor::RevertChanges() {
    if (!m_projectManager || !m_canvas) return;
    if (wxMessageBox(L"Opravdu chcete obnovit původní INI soubor minihry a zahodit všechny úpravy?",
        L"Obnovit původní soubor", wxYES_NO | wxICON_WARNING) != wxYES) return;

    std::filesystem::path editRoot = m_projectManager->GetCurrentProject().projectRoot / "Edit";
    std::string cdrIssue = m_projectManager->GetCurrentProject().cdrIssue;
    std::string relPath = (m_gameKind == GameKind::Spinda)
        ? SpindaEncoder::ResolveValidatedRelativePath(m_minigameName, editRoot, cdrIssue)
        : PlatfusEncoder::ResolveValidatedRelativePath(m_minigameName, editRoot, cdrIssue);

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
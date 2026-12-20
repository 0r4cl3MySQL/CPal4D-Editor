#pragma once
#include "RomCanvas.h"
#include "ProjectManager.h"
#include "MiniGameAssembly2ToolsPage.h"
#include "GlobalHistory.h"
#include <wx/listctrl.h>
#include <wx/statusbr.h>
#include <wx/propgrid/propgrid.h>
#include <functional>
#include <map>
#include <vector>
#include <string>
#include <array>

/// Interactive editor controller for Assembly 2 minigames (Bomber: ground/ontop painting, creatures, keys, and medals).
class MiniGameAssembly2Editor : public wxEvtHandler {
private:
    RomCanvas* m_canvas = nullptr;
    ProjectManager* m_projectManager = nullptr;
    wxListCtrl* m_contentBrowser = nullptr;
    wxStatusBar* m_statusBar = nullptr;
    wxStaticText* m_editorTitle = nullptr;
    wxScrolledWindow* m_toolsContainer = nullptr;
    P_MiniGameAssembly2Panel* m_panel = nullptr;

    bool m_isActive = false;
    bool m_isDirty = false;
    bool m_isUpdatingUI = false;
    bool m_isSyncingBrowser = false;
    int m_ignoreBrowserEventCount = 0;
    bool m_isDraggingEntity = false;

    // Active painting and entity selection state
    int m_lastTileLayer = 0;          // 0 = lineXX, 1 = ontopXX
    int m_selectedBrowserIndex = 0;
    char m_activeTileChar = '1';
    int m_selectedEntityCategory = 0; // 0=Player, 1=Creature, 2=Key/Lock
    int m_selectedEntityIndex = -1;   // Index in lvl.creatures or lvl.keys (-1 = None / Spawn Mode)
    int m_spawnCreatureType = 6;      // 6=Robot, 7=Flyer, 8=Spring, 9=Golem1, 10=Golem2, 11=Sphere
    int m_spawnKeyType = 0;           // 0..2=Keys, 3..5=Locks
    wxPoint m_rectStartCell = wxPoint(-1, -1);

    // Medals (medalsafter=Bronze,Silver,Gold in cdromek.ini)
    std::array<int, 3> m_medalsAfter = { 5, 10, 15 };
    bool m_medalsDirty = false;

    std::vector<std::string> m_cachedAudioFiles;
    std::map<wxString, bool> m_pgExpandStates;

    // Undo/redo snapshot for the active paint/drag stroke
    BomberConfig m_strokeSnapshot;
    bool m_hasStrokeSnapshot = false;
    bool m_strokeChanged = false;

    void BindPanelEvents();
    void ScanAudioFilesOnce();
    void LoadMedalsFromCdromekIni();
    bool SaveMedalsToCdromekIni();
    void PopulateContentBrowserForLayer();
    void SyncContentBrowserSelection();
    bool IsGroundTileOnly(const BomberLevel& lvl, int gx, int gy) const;
    bool IsValidCellForOntop(const BomberLevel& lvl, int gx, int gy) const;
    bool IsValidCellForEntity(const BomberLevel& lvl, int gx, int gy) const;
    void PopulatePropertyGrid();
    void SyncPropertyGridValues();
    void OnPropertyGridChanged(wxPropertyGridEvent& e);
    void PushHistoryState(const std::string& actionDesc, const BomberConfig& beforeState, const BomberConfig& afterState);
    void ApplyTileAt(BomberLevel& lvl, int gx, int gy, char tileChar, int layer);
    void FloodFillLayer(BomberLevel& lvl, int startX, int startY, char replacementChar, int layer);

public:
    std::function<void()> cb_OnExitMinigameEdit;
    std::function<void()> cb_OnRebuildPropertyGrid;

    MiniGameAssembly2Editor(
        RomCanvas* canvas,
        ProjectManager* pm,
        wxListCtrl* contentBrowser,
        wxStatusBar* statusBar,
        wxStaticText* editorTitle,
        wxScrolledWindow* toolsContainer
    );
    ~MiniGameAssembly2Editor();

    bool IsActive() const { return m_isActive; }
    bool IsDirty() const { return m_isDirty || m_medalsDirty; }
    void SetDirty(bool dirty);

    /// Activates the Assembly 2 tools panel and binds canvas/browser interactions.
    void EnterEditMode();
    /// Deactivates the editor and restores standard ROM preview controls.
    void ExitEditMode();

    void SetToolMode(int mode);
    int GetToolMode() const { return m_canvas ? m_canvas->GetMga2ToolMode() : 0; }

    void ToggleGrid();
    void ToggleSnap();
    void DeleteSelectedEntity();
    void ClearSelection();

    /// Updates the active tile or entity brush when an item is clicked in the Content Browser.
    void OnContentBrowserItemSelected(long itemIndex);
    /// Processes canvas clicks and drags according to the active tool mode.
    void OnCanvasAction(int gridX, int gridY, float worldX, float worldY, bool isRightClick, bool isDrag);
    /// Commits a batched drag operation to the undo history on mouse release.
    void OnCanvasMouseUp(int gridX, int gridY, float worldX, float worldY);

    void UpdateUI(bool rebuildPG = false);
    /// Saves modified Bomber INI data and medals with user feedback.
    bool Save();
    /// Saves modified Bomber INI data and medals without confirmation dialogs.
    bool SilentSave();
    /// Discards all edits and reloads the original Bomber configuration.
    void RevertChanges();
};

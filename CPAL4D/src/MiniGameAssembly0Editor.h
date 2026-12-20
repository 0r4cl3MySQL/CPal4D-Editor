#pragma once
#include "MiniGameAssembly0ToolsPage.h"
#include "PacmanDecoder.h"
#include <wx/listctrl.h>
#include <wx/statusbr.h>
#include <wx/scrolwin.h>
#include <functional>
#include <vector>
#include <string>

class RomCanvas;
class ProjectManager;

/// Interactive editor controller for Assembly 0 minigames (Pacman: ground/ontop layers, creatures, and teleport links).
class MiniGameAssembly0Editor {
public:
    /// Undo/redo state snapshot capturing the Pacman config, active level, and medal thresholds.
    struct Mga0Snapshot {
        PacmanConfig cfg;
        int selectedLevel = 1;
        int bronzeMedal = 5;
        int silverMedal = 10;
        int goldMedal = 15;
    };

    /// Metadata for a tile or entity entry displayed in the Content Browser.
    struct BrowserItemMeta {
        int category = 0; // 0 = Ground/Wall (lineXX), 1 = Ontop (ontopXX), 2 = Entity (crXX)
        char iniChar = '1';
        int entityType = 15;
        int frameIndex = 0;
        wxString label;
    };

private:
    RomCanvas* m_canvas = nullptr;
    ProjectManager* m_projectManager = nullptr;
    wxListCtrl* m_contentBrowser = nullptr;
    wxStatusBar* m_statusBar = nullptr;
    wxStaticText* m_editorTitle = nullptr;
    wxScrolledWindow* m_toolsContainer = nullptr;
    P_MiniGameAssembly0Panel* m_panel = nullptr;

    bool m_isActive = false;
    bool m_isDirty = false;
    bool m_medalsDirty = false;
    bool m_isUpdatingUI = false;

    std::string m_minigameName = "pac";
    int m_activeLayer = 0; // 0=Ground, 1=Ontop, 2=Entities, 3=Teleports
    int m_toolMode = 0;    // 0=Select, 1=Brush, 2=Erase, 3=Fill, 4=Rect, 5=Eyedropper, 6=PlaceEnt, 7=LinkTp

    char m_selectedGroundChar = '2';
    char m_selectedOntopChar = '1';
    int m_selectedEntityType = 0;   // 0 = Player, 1 = Creatures, 2 = Teleports
    int m_selectedEntityIndex = -1; // -1 = Player, 0..N-1 = Creature
    int m_selectedCreatureTypeToPlace = 15;
    int m_selectedTpIndex = -1;

    int m_bronzeMedal = 5;
    int m_silverMedal = 10;
    int m_goldMedal = 15;

    bool m_hasDragSnapshot = false;
    Mga0Snapshot m_dragStartSnapshot;
    std::vector<BrowserItemMeta> m_browserMeta;

    void BindPanelEvents();
    Mga0Snapshot CaptureSnapshot() const;
    void ApplySnapshot(const Mga0Snapshot& snap);
    void PushHistory(const std::string& desc, const Mga0Snapshot& before, const Mga0Snapshot& after);
    void MarkDirty();
    void UpdateTitleDirtyState();

    void LoadMedalsFromCdromekIni();
    void SaveMedalsToCdromekIni();
    void PopulateMusicDropdown();

    void RefreshAllUI();
    void RefreshLevelDropdown();
    void RefreshLayerNotebookPage();
    void RefreshEntityInspectorUI();
    void RefreshTeleportListUI();
    void RefreshFilesAndPropertiesGrid();
    void PopulateContentBrowserForLayer();

    char GetLayerCell(int levelId, bool isOntop, int gX, int gY) const;
    void SetLayerCell(int levelId, bool isOntop, int gX, int gY, char val);
    void FloodFillLayer(int levelId, bool isOntop, int startX, int startY, char replacement);
    int FindTeleportIndexAt(const PacmanLevel& lvl, int gX, int gY) const;

public:
    MiniGameAssembly0Editor(
        RomCanvas* canvas,
        ProjectManager* pm,
        wxListCtrl* contentBrowser,
        wxStatusBar* statusBar,
        wxStaticText* editorTitle,
        wxScrolledWindow* toolsContainer);
    ~MiniGameAssembly0Editor();

    /// Activates the Assembly 0 tools panel and binds canvas/browser interactions.
    void EnterEditMode();
    /// Deactivates the editor and restores standard ROM preview controls.
    void ExitEditMode();
    bool IsActive() const { return m_isActive; }
    bool IsDirty() const { return m_isDirty; }

    int GetActiveLevelId() const;
    void SetActiveLevelId(int lvl);

    /// Sets the active editing tool (0=Select .. 7=LinkTp).
    void SetToolMode(int mode);
    void ToggleLinkTeleportTool();
    void ToggleGrid();
    void ToggleSnap();
    void DeleteSelected();

    /// Updates the active brush or creature type when an item is clicked in the Content Browser.
    void OnContentBrowserItemSelected(long itemIndex);
    /// Processes canvas clicks and drags according to the active layer and tool mode.
    void HandleCanvasAction(int gX, int gY, float worldX, float worldY, bool isRightClick, bool isDrag);
    /// Commits a batched drag operation to the undo history on mouse release.
    void HandleCanvasMouseUp(int gX, int gY, float worldX, float worldY);

    /// Saves modified Pacman INI data and medals without confirmation dialogs.
    bool SilentSave();
    /// Saves modified Pacman INI data and medals with user feedback.
    bool Save();
    /// Discards all edits and reloads the original Pacman configuration.
    void RevertChanges();

    std::function<void()> cb_OnExitMinigameEdit;
    std::function<void()> cb_OnRebuildPropertyGrid;
};

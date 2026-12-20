#pragma once
#include <wx/wx.h>
#include <wx/listctrl.h>
#include <wx/scrolwin.h>
#include <wx/propgrid/propgrid.h>
#include <filesystem>
#include <functional>
#include <string>
#include <vector>
#include <map>
#include "MiniGameAssembly1ToolsPage.h"
#include "SpindaDecoder.h"
#include "PlatfusDecoder.h"

class RomCanvas;
class ProjectManager;

/// Interactive editor controller for Assembly 1 minigames (Spinda and Platfus: terrain, keys, creatures, and patrol waypoints).
class MiniGameAssembly1Editor : public wxEvtHandler {
public:
    /// Identifies which Assembly 1 game engine variant is currently active.
    enum class GameKind {
        None,
        Spinda,
        Platfus
    };

    MiniGameAssembly1Editor(
        RomCanvas* canvas,
        ProjectManager* pm,
        wxListCtrl* contentBrowser,
        wxStatusBar* statusBar,
        wxStaticText* editorTitle,
        wxScrolledWindow* toolsContainer
    );
    ~MiniGameAssembly1Editor();

    /// Activates the Assembly 1 tools panel and detects the active game variant.
    void EnterEditMode();
    /// Deactivates the editor and restores standard ROM preview controls.
    void ExitEditMode();
    bool IsActive() const { return m_isActive; }

    bool IsDirty() const { return m_isDirty; }
    /// Saves modified Spinda/Platfus INI data and medals with user feedback.
    bool Save();
    /// Saves modified Spinda/Platfus INI data and medals without confirmation dialogs.
    bool SilentSave();
    /// Discards all edits and reloads the original level file.
    void RevertChanges();

    /// Sets the active editing tool (0=Select .. 7=DrawPath).
    void SetToolMode(int mode);
    int GetToolMode() const { return m_toolMode; }

    void ToggleDrawPathTool();
    void ToggleGrid();
    void ToggleSnap();
    void DeleteSelectedEntity();

    /// Updates the active tile, key, or creature brush when an item is clicked in the Content Browser.
    void OnContentBrowserItemSelected(long itemIndex);

    std::function<void()> cb_OnExitMinigameEdit;
    std::function<void()> cb_OnRebuildPropertyGrid;

private:
    struct Mga1Snapshot {
        GameKind kind = GameKind::None;
        SpindaConfig spindaCfg;
        PlatfusConfig platfusCfg;
        int selectedLevel = 1;
        int bronzeMedal = 5;
        int silverMedal = 10;
        int goldMedal = 15;
    };

    struct BrowserItemMeta {
        int category = 0; // 0=Ground tile, 1=Ontop edge, 2=Key/Lock, 3=Creature/Player
        char asciiChar = '0';
        int subType = 0;  // Key type (0..5), creature type, or -1 for player
        int frameIndex = 0;
        wxString label;
    };

    RomCanvas* m_canvas = nullptr;
    ProjectManager* m_projectManager = nullptr;
    wxListCtrl* m_contentBrowser = nullptr;
    wxStatusBar* m_statusBar = nullptr;
    wxStaticText* m_editorTitle = nullptr;
    wxScrolledWindow* m_toolsContainer = nullptr;
    P_MiniGameAssembly1Panel* m_panel = nullptr;

    bool m_isActive = false;
    bool m_isDirty = false;
    bool m_isUpdatingUI = false;

    GameKind m_gameKind = GameKind::None;
    std::string m_minigameName;

    int m_toolMode = 0;       // 0=Select, 1=Brush, 2=Erase, 3=Fill, 4=Rect, 5=Eyedropper, 6=PlaceEntity, 7=DrawPath
    int m_activeLayer = 0;    // 0=lineXX, 1=ontopXX, 2=Entities, 3=Waypoints
    char m_selectedGroundChar = '1';
    char m_selectedOntopChar = '1';
    int m_selectedKeyType = 0;
    int m_selectedCreatType = 0;

    int m_selectedEntityCategory = 0; // 0=Player, 1=Key/Lock, 2=Creature
    int m_selectedEntityIndex = -1;
    int m_selectedWaypointIndex = -1;

    int m_bronzeMedal = 5;
    int m_silverMedal = 10;
    int m_goldMedal = 15;

    bool m_hasDragSnapshot = false;
    Mga1Snapshot m_dragStartSnapshot;

    std::vector<BrowserItemMeta> m_browserMeta;

    void BindPanelEvents();
    GameKind DetectActiveGameKind() const;
    std::string DetectActiveMinigameName() const;

    Mga1Snapshot CaptureSnapshot() const;
    void ApplySnapshot(const Mga1Snapshot& snap);
    void PushHistory(const std::string& desc, const Mga1Snapshot& before, const Mga1Snapshot& after);
    void MarkDirty();
    void UpdateTitleDirtyState();

    void PopulateMusicDropdown();
    void LoadMedalsFromCdromekIni();
    void SaveMedalsAndParamsToCdromekIni();

    void RefreshAllUI();
    void RefreshLevelDropdown();
    void RefreshLayerNotebookPage();
    void RefreshEntityInspectorUI();
    void RefreshWaypointsUI();
    void RefreshFilesAndPropertiesGrid();
    void PopulateContentBrowserForLayer();

    void RecalculateSpindaAutoEdges(int levelId);

    void HandleCanvasAction(int gX, int gY, float worldX, float worldY, bool isRightClick, bool isDrag);
    void HandleCanvasMouseUp(int gX, int gY, float worldX, float worldY);

    char GetLevelCell(int levelId, int layer, int gX, int gY) const;
    void SetLevelCell(int levelId, int layer, int gX, int gY, char ch);
    void FloodFillLayer(int levelId, int layer, int startX, int startY, char replacement);

    int GetActiveLevelId() const;
    void SetActiveLevelId(int lvl);
    int GetCreatureSpeed(int crType) const;
    void SetCreatureSpeed(int crType, int speed);
};

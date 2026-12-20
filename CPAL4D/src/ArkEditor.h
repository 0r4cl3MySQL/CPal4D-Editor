#pragma once
#include "ArkToolsPage.h"
#include "ArkDecoder.h"
#include <wx/listctrl.h>
#include <wx/statusbr.h>
#include <wx/scrolwin.h>
#include <functional>
#include <vector>
#include <string>

class RomCanvas;
class ProjectManager;

/// Interactive editor controller for Arkanoid/Ark (brick grid painting, brick/bonus properties, and ball/paddle physics).
class ArkEditor {
public:
    /// Undo/redo state snapshot capturing the Ark config, active level, and medal thresholds.
    struct ArkSnapshot {
        ArkConfig cfg;
        int selectedLevel = 0;
        int bronzeMedal = 0;
        int silverMedal = 0;
        int goldMedal = 0;
    };

    /// Metadata for a single brick entry displayed in the Content Browser.
    struct BrowserBrickMeta {
        int brickId = 0;
        wxString label;
    };

private:
    RomCanvas* m_canvas = nullptr;
    ProjectManager* m_projectManager = nullptr;
    wxListCtrl* m_contentBrowser = nullptr;
    wxStatusBar* m_statusBar = nullptr;
    wxStaticText* m_editorTitle = nullptr;
    wxScrolledWindow* m_toolsContainer = nullptr;
    P_MiniGameArkPanel* m_panel = nullptr;

    bool m_isActive = false;
    bool m_isDirty = false;
    bool m_medalsDirty = false;
    bool m_isUpdatingUI = false;

    std::string m_minigameName = "ark";
    int m_activeLayer = 0; // 0=Bricks, 1=Brick properties, 2=Ball/Paddle, 3=Bonuses
    int m_toolMode = 0;    // 0=Select, 1=Brush, 2=Erase, 3=Fill, 4=Rect, 5=Eyedropper
    int m_selectedBrickId = 0;
    int m_selectedBonusId = 0;

    int m_bronzeMedal = 0;
    int m_silverMedal = 0;
    int m_goldMedal = 0;

    bool m_hasDragSnapshot = false;
    ArkSnapshot m_dragStartSnapshot;
    std::vector<BrowserBrickMeta> m_browserMeta;

    void BindPanelEvents();
    ArkSnapshot CaptureSnapshot() const;
    void ApplySnapshot(const ArkSnapshot& snap);
    void PushHistory(const std::string& desc, const ArkSnapshot& before, const ArkSnapshot& after);
    void MarkDirty();
    void UpdateTitleDirtyState();

    std::string ResolveMasterIniRelPath() const;
    void LoadMedalsFromCdromekIni();
    void SaveMedalsToCdromekIni();

    void RefreshAllUI();
    void RefreshLevelDropdown();
    void RefreshLayerNotebookPage();
    void RefreshBrickInspectorUI();
    void RefreshBallShipUI();
    void RefreshBonusInspectorUI();
    void RefreshGeneralGrid();
    void PopulateContentBrowser();
    void PopulateGfxChoices();
    void SelectBrickInContentBrowser(int brickId);

    int GetCell(int levelId, int gX, int gY) const;
    void SetCell(int levelId, int gX, int gY, int val);
    void FloodFill(int levelId, int startX, int startY, int replacement);

public:
    ArkEditor(
        RomCanvas* canvas,
        ProjectManager* pm,
        wxListCtrl* contentBrowser,
        wxStatusBar* statusBar,
        wxStaticText* editorTitle,
        wxScrolledWindow* toolsContainer);
    ~ArkEditor();

    /// Activates the Ark tools panel and binds canvas/browser interactions.
    void EnterEditMode();
    /// Deactivates the Ark editor and restores standard ROM preview controls.
    void ExitEditMode();
    bool IsActive() const { return m_isActive; }
    bool IsDirty() const { return m_isDirty; }

    int GetActiveLevelId() const;
    void SetActiveLevelId(int lvl);

    /// Sets the active brick editing tool (0=Select, 1=Brush, 2=Erase, 3=Fill, 4=Rect, 5=Eyedropper).
    void SetToolMode(int mode);
    void ToggleGrid();
    void ToggleSnap();
    void DeleteSelected();

    /// Selects the corresponding brick type when an item is clicked in the Content Browser.
    void OnContentBrowserItemSelected(long itemIndex);
    /// Processes canvas clicks and drags according to the active tool mode.
    void HandleCanvasAction(int gX, int gY, float worldX, float worldY, bool isRightClick, bool isDrag);
    /// Commits a batched drag operation to the undo history on mouse release.
    void HandleCanvasMouseUp(int gX, int gY, float worldX, float worldY);

    /// Saves modified Ark INI data and medals without showing confirmation dialogs.
    bool SilentSave();
    /// Saves modified Ark INI data and medals with user feedback.
    bool Save();
    /// Discards all edits and reloads the original Ark configuration.
    void RevertChanges();

    std::function<void()> cb_OnExitMinigameEdit;
    std::function<void()> cb_OnRebuildPropertyGrid;
};

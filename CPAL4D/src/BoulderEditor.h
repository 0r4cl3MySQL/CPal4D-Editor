#pragma once
#include "BoulderToolsPage.h"
#include "BoulderDecoder.h"
#include <wx/listctrl.h>
#include <wx/statusbr.h>
#include <wx/scrolwin.h>
#include <functional>
#include <vector>
#include <string>

class RomCanvas;
class ProjectManager;

/// Interactive editor controller for Boulder (cave tile painting, hero placement, and automatic diamond counting).
class BoulderEditor {
public:
    /// Undo/redo state snapshot capturing the Boulder config, active level, and medal thresholds.
    struct BoulderSnapshot {
        BoulderConfig cfg;
        int selectedLevel = 1;
        int bronzeMedal = 0;
        int silverMedal = 0;
        int goldMedal = 0;
    };

    /// Metadata for a single tile entry displayed in the Content Browser.
    struct BrowserTileMeta {
        int tileId = -1;
        wxString label;
    };

private:
    RomCanvas* m_canvas = nullptr;
    ProjectManager* m_projectManager = nullptr;
    wxListCtrl* m_contentBrowser = nullptr;
    wxStatusBar* m_statusBar = nullptr;
    wxStaticText* m_editorTitle = nullptr;
    wxScrolledWindow* m_toolsContainer = nullptr;
    P_MiniGameBoulderPanel* m_panel = nullptr;

    bool m_isActive = false;
    bool m_isDirty = false;
    bool m_medalsDirty = false;
    bool m_isUpdatingUI = false;

    std::string m_minigameName = "boulder";
    int m_toolMode = 0; // 0=Select, 1=Brush, 2=Erase, 3=Fill, 4=Rect, 5=Eyedropper, 6=PlaceHero
    int m_selectedTileId = 24;

    int m_bronzeMedal = 0;
    int m_silverMedal = 0;
    int m_goldMedal = 0;

    bool m_hasDragSnapshot = false;
    BoulderSnapshot m_dragStartSnapshot;
    std::vector<BrowserTileMeta> m_browserMeta;

    void BindPanelEvents();
    BoulderSnapshot CaptureSnapshot() const;
    void ApplySnapshot(const BoulderSnapshot& snap);
    void PushHistory(const std::string& desc, const BoulderSnapshot& before, const BoulderSnapshot& after);
    void MarkDirty();
    void UpdateTitleDirtyState();

    std::string ResolveMasterIniRelPath() const;
    void LoadMedalsFromCdromekIni();
    void SaveMedalsToCdromekIni();

    void RefreshAllUI();
    void RefreshLevelDropdown();
    void RefreshGeneralGrid();
    void PopulateContentBrowser();
    void SelectTileInContentBrowser(int tileId);

    int GetCell(int levelId, int gX, int gY) const;
    void SetCell(int levelId, int gX, int gY, int val);
    void FloodFill(int levelId, int startX, int startY, int replacement);
    void RecalculateDiamonds(int levelId);
    void MoveHeroTo(int levelId, int newX, int newY);

public:
    BoulderEditor(
        RomCanvas* canvas,
        ProjectManager* pm,
        wxListCtrl* contentBrowser,
        wxStatusBar* statusBar,
        wxStaticText* editorTitle,
        wxScrolledWindow* toolsContainer);
    ~BoulderEditor();

    /// Activates the Boulder tools panel and binds canvas/browser interactions.
    void EnterEditMode();
    /// Deactivates the Boulder editor and restores standard ROM preview controls.
    void ExitEditMode();
    bool IsActive() const { return m_isActive; }
    bool IsDirty() const { return m_isDirty; }

    int GetActiveLevelId() const;
    void SetActiveLevelId(int lvl);

    /// Sets the active editing tool (0=Select .. 6=PlaceHero).
    void SetToolMode(int mode);
    void ToggleGrid();
    void ToggleSnap();
    void DeleteSelected();

    /// Selects the corresponding cave tile when an item is clicked in the Content Browser.
    void OnContentBrowserItemSelected(long itemIndex);
    /// Processes canvas clicks and drags according to the active tool mode.
    void HandleCanvasAction(int gX, int gY, float worldX, float worldY, bool isRightClick, bool isDrag);
    /// Commits a batched drag operation to the undo history on mouse release.
    void HandleCanvasMouseUp(int gX, int gY, float worldX, float worldY);

    /// Saves modified Boulder INI data and medals without showing confirmation dialogs.
    bool SilentSave();
    /// Saves modified Boulder INI data and medals with user feedback.
    bool Save();
    /// Discards all edits and reloads the original Boulder configuration.
    void RevertChanges();

    std::function<void()> cb_OnExitMinigameEdit;
    std::function<void()> cb_OnRebuildPropertyGrid;
};

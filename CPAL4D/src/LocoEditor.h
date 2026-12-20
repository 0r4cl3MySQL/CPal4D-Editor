#pragma once
#include "LocoToolsPage.h"
#include "LocoDecoder.h"
#include <wx/listctrl.h>
#include <wx/statusbr.h>
#include <wx/scrolwin.h>
#include <functional>
#include <vector>
#include <string>

class RomCanvas;
class ProjectManager;

/// Interactive editor controller for the Loco minigame (tile painting, flood fill, and medal settings).
class LocoEditor {
public:
    /// Undo/redo state snapshot capturing the Loco config, active level, and medal thresholds.
    struct LocoSnapshot {
        LocoConfig cfg;
        int selectedLevel = 1;
        int bronzeMedal = 5;
        int silverMedal = 10;
        int goldMedal = 15;
    };

    /// Metadata for a single tile entry displayed in the Content Browser.
    struct BrowserItemMeta {
        int tileId = 8;
        int frameIndex = 8;
        wxString label;
    };

private:
    RomCanvas* m_canvas = nullptr;
    ProjectManager* m_projectManager = nullptr;
    wxListCtrl* m_contentBrowser = nullptr;
    wxStatusBar* m_statusBar = nullptr;
    wxStaticText* m_editorTitle = nullptr;
    wxScrolledWindow* m_toolsContainer = nullptr;
    P_MiniGameLocoPanel* m_panel = nullptr;

    bool m_isActive = false;
    bool m_isDirty = false;
    bool m_medalsDirty = false;
    bool m_isUpdatingUI = false;

    std::string m_minigameName = "loco";
    int m_toolMode = 0;        // 0=Select, 1=Brush, 2=Erase(08), 3=Fill, 4=Rect, 5=Eyedropper
    int m_selectedTileVal = 7; // Default straight track tile (07)

    int m_bronzeMedal = 5;
    int m_silverMedal = 10;
    int m_goldMedal = 15;

    bool m_hasDragSnapshot = false;
    LocoSnapshot m_dragStartSnapshot;
    std::vector<BrowserItemMeta> m_browserMeta;

    void BindPanelEvents();
    LocoSnapshot CaptureSnapshot() const;
    void ApplySnapshot(const LocoSnapshot& snap);
    void PushHistory(const std::string& desc, const LocoSnapshot& before, const LocoSnapshot& after);
    void MarkDirty();
    void UpdateTitleDirtyState();

    void LoadMedalsFromCdromekIni();
    void SaveMedalsToCdromekIni();

    void RefreshAllUI();
    void RefreshLevelDropdown();
    void RefreshActiveTileUI();
    void RefreshFilesAndPropertiesGrid();
    void PopulateContentBrowser();

    int GetLevelCell(int levelId, int gX, int gY) const;
    void SetLevelCell(int levelId, int gX, int gY, int val);
    void SyncLevelLines(int levelId);
    void FloodFillLayer(int levelId, int startX, int startY, int replacement);

public:
    LocoEditor(
        RomCanvas* canvas,
        ProjectManager* pm,
        wxListCtrl* contentBrowser,
        wxStatusBar* statusBar,
        wxStaticText* editorTitle,
        wxScrolledWindow* toolsContainer);
    ~LocoEditor();

    /// Activates the Loco tools panel and binds canvas/browser interactions.
    void EnterEditMode();
    /// Deactivates the Loco editor and restores standard ROM preview controls.
    void ExitEditMode();
    bool IsActive() const { return m_isActive; }
    bool IsDirty() const { return m_isDirty; }

    int GetActiveLevelId() const;
    void SetActiveLevelId(int lvl);

    /// Sets the active drawing tool (0=Select, 1=Brush, 2=Erase, 3=Fill, 4=Rect, 5=Eyedropper).
    void SetToolMode(int mode);
    void ToggleGrid();
    void ToggleSnap();
    void DeleteSelected();

    /// Selects the corresponding track tile when an item is clicked in the Content Browser.
    void OnContentBrowserItemSelected(long itemIndex);
    /// Processes canvas clicks and drags according to the active tool mode.
    void HandleCanvasAction(int gX, int gY, float worldX, float worldY, bool isRightClick, bool isDrag);
    /// Commits a batched drag operation to the undo history on mouse release.
    void HandleCanvasMouseUp(int gX, int gY, float worldX, float worldY);

    /// Saves modified Loco INI data and medals without showing confirmation dialogs.
    bool SilentSave();
    /// Saves modified Loco INI data and medals with user feedback.
    bool Save();
    /// Discards all edits and reloads the original Loco level file.
    void RevertChanges();

    std::function<void()> cb_OnExitMinigameEdit;
    std::function<void()> cb_OnRebuildPropertyGrid;
};

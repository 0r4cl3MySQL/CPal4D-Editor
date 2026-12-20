#pragma once
#include "UghToolsPage.h"
#include "UghDecoder.h"
#include <wx/listctrl.h>
#include <wx/statusbr.h>
#include <wx/scrolwin.h>
#include <functional>
#include <vector>
#include <string>

class RomCanvas;
class ProjectManager;

/// Interactive editor controller for Ugh (cave terrain painting, passenger assignments, and bubble stream zones).
class UghEditor {
public:
    /// Undo/redo state snapshot capturing the Ugh config, active level, and medal thresholds.
    struct UghSnapshot {
        UghConfig cfg;
        int selectedLevel = 0;
        int bronzeMedal = 0;
        int silverMedal = 0;
        int goldMedal = 0;
    };

    /// Metadata for a single terrain tile entry displayed in the Content Browser.
    struct BrowserTileMeta {
        char iniChar = '1';
        int tileId = 0;
        wxString label;
    };

private:
    RomCanvas* m_canvas = nullptr;
    ProjectManager* m_projectManager = nullptr;
    wxListCtrl* m_contentBrowser = nullptr;
    wxStatusBar* m_statusBar = nullptr;
    wxStaticText* m_editorTitle = nullptr;
    wxScrolledWindow* m_toolsContainer = nullptr;
    P_MiniGameUghPanel* m_panel = nullptr;

    bool m_isActive = false;
    bool m_isDirty = false;
    bool m_medalsDirty = false;
    bool m_isUpdatingUI = false;
    bool m_hasGreenBack = false;
    bool m_hasGreenTiles = false;

    std::string m_minigameName = "ugh";
    int m_activeLayer = 0; // 0=Terrain, 1=Entities (Player/perXX), 2=Bubbles (bsXX)
    int m_toolMode = 0;    // 0=Select, 1=Brush, 2=Erase, 3=Fill, 4=Rect, 5=Eyedropper, 6=DrawBubbles, 7=PersonMode
    char m_selectedTileChar = '1';

    int m_selectedEntityType = 0; // 0=Player, 1=Persons
    int m_selectedPersonIdx = 0;
    int m_selectedBubbleIdx = -1;

    int m_bronzeMedal = 0;
    int m_silverMedal = 0;
    int m_goldMedal = 0;

    bool m_isDrawingNewBubble = false;
    float m_bubbleDrawStartX = 0.0f;
    float m_bubbleDrawStartY = 0.0f;

    bool m_hasDragSnapshot = false;
    UghSnapshot m_dragStartSnapshot;
    std::vector<BrowserTileMeta> m_browserMeta;

    void BindPanelEvents();
    UghSnapshot CaptureSnapshot() const;
    void ApplySnapshot(const UghSnapshot& snap);
    void PushHistory(const std::string& desc, const UghSnapshot& before, const UghSnapshot& after);
    void MarkDirty();
    void UpdateTitleDirtyState();

    void CheckAvailableThemes();
    std::string ResolveMasterIniRelPath() const;
    void LoadMedalsFromCdromekIni();
    void SaveMedalsToCdromekIni();

    void RefreshAllUI();
    void RefreshLevelDropdown();
    void RefreshLayerNotebookPage();
    void RefreshEntityInspectorUI();
    void RefreshBubblesUI();
    void RefreshFilesAndPropertiesGrid();
    void PopulateContentBrowser();

    char GetCell(int levelId, int gX, int gY) const;
    void SetCell(int levelId, int gX, int gY, char val);
    void FloodFill(int levelId, int startX, int startY, char replacement);

    int GetPersonCount(const UghLevel& lvl) const;

public:
    UghEditor(
        RomCanvas* canvas,
        ProjectManager* pm,
        wxListCtrl* contentBrowser,
        wxStatusBar* statusBar,
        wxStaticText* editorTitle,
        wxScrolledWindow* toolsContainer);
    ~UghEditor();

    /// Activates the Ugh tools panel and binds canvas/browser interactions.
    void EnterEditMode();
    /// Deactivates the Ugh editor and restores standard ROM preview controls.
    void ExitEditMode();
    bool IsActive() const { return m_isActive; }
    bool IsDirty() const { return m_isDirty; }

    int GetActiveLevelId() const;
    void SetActiveLevelId(int lvl);
    /// Validates all levels (e.g. cave/passenger consistency) and writes diagnostics to outReport.
    bool ValidateAllLevels(wxString& outReport) const;

    /// Sets the active editing tool (0=Select .. 7=PersonMode).
    void SetToolMode(int mode);
    void ToggleGrid();
    void ToggleSnap();
    void DeleteSelected();

    /// Selects the corresponding terrain tile when an item is clicked in the Content Browser.
    void OnContentBrowserItemSelected(long itemIndex);
    /// Processes canvas clicks and drags according to the active layer and tool mode.
    void HandleCanvasAction(int gX, int gY, float worldX, float worldY, bool isRightClick, bool isDrag);
    /// Commits a batched drag or bubble-drawing operation to the undo history on mouse release.
    void HandleCanvasMouseUp(int gX, int gY, float worldX, float worldY);

    /// Saves modified Ugh INI data and medals without confirmation dialogs.
    bool SilentSave();
    /// Saves modified Ugh INI data and medals with user feedback.
    bool Save();
    /// Discards all edits and reloads the original Ugh configuration.
    void RevertChanges();

    std::function<void()> cb_OnExitMinigameEdit;
    std::function<void()> cb_OnRebuildPropertyGrid;
};

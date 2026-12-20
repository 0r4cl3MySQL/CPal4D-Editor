#pragma once
#include "QuixyToolsPage.h"
#include "QuixyDecoder.h"
#include <wx/listctrl.h>
#include <wx/statusbr.h>
#include <wx/scrolwin.h>
#include <functional>
#include <vector>
#include <string>

class RomCanvas;
class ProjectManager;

/// Interactive editor controller for Quixy (obstacle block drawing/moving, background artwork, enemies, bonuses, and medals).
class QuixyEditor {
public:
    /// Undo/redo state snapshot capturing the Quixy config, active level, selected block, medals, and high score.
    struct QuixySnapshot {
        QuixyConfig cfg;
        int selectedLevel = 1;
        int selectedBlock = -1;
        int bronzeMedal = 0;
        int silverMedal = 0;
        int goldMedal = 0;
        int hiScore = 0;
    };

private:
    RomCanvas* m_canvas = nullptr;
    ProjectManager* m_projectManager = nullptr;
    wxListCtrl* m_contentBrowser = nullptr;
    wxStatusBar* m_statusBar = nullptr;
    wxStaticText* m_editorTitle = nullptr;
    wxScrolledWindow* m_toolsContainer = nullptr;
    P_MiniGameQuixyPanel* m_panel = nullptr;

    bool m_isActive = false;
    bool m_isDirty = false;
    bool m_masterDirty = false;
    bool m_isUpdatingUI = false;

    std::string m_minigameName = "quixy";
    int m_activeLayer = 0; // 0=Blocks, 1=Target/Background, 2=Enemies, 3=Bonuses
    int m_toolMode = 0;    // 0=Select/Move, 1=DrawBlock, 2=EraseBlock
    int m_selectedBlock = -1;

    int m_bronzeMedal = 0;
    int m_silverMedal = 0;
    int m_goldMedal = 0;
    int m_hiScore = 0;

    bool m_hasDragSnapshot = false;
    bool m_isMovingBlock = false;
    float m_dragOffX = 0.0f;
    float m_dragOffY = 0.0f;
    float m_drawStartX = 0.0f;
    float m_drawStartY = 0.0f;
    QuixySnapshot m_dragStartSnapshot;

    std::vector<int> m_txfChoiceIds;

    void BindPanelEvents();
    QuixySnapshot CaptureSnapshot() const;
    void ApplySnapshot(const QuixySnapshot& snap);
    void PushHistory(const std::string& desc, const QuixySnapshot& before, const QuixySnapshot& after);
    void MarkDirty();
    void UpdateTitleDirtyState();

    std::string ResolveMasterIniRelPath() const;
    void LoadMasterParamsFromCdromekIni();
    void SaveMasterParamsToCdromekIni();

    int SnapCoord(float val) const;
    int HitTestBlock(int levelId, float wx, float wy) const;
    wxString ResolveTxfText(int textId) const;

    void RefreshAllUI();
    void PopulateTxfDropdown();
    void SyncTxfDropdownSelection();

    void RefreshLevelDropdown();
    void RefreshLayerNotebookPage();
    void RefreshBlockInspectorUI();
    void RefreshTargetBackUI();
    void RefreshCreaturesUI();
    void RefreshBonusUI();
    void RefreshGeneralGrid();
    void PopulateContentBrowser();
    void SelectBackInContentBrowser(int backIdx);

public:
    QuixyEditor(
        RomCanvas* canvas,
        ProjectManager* pm,
        wxListCtrl* contentBrowser,
        wxStatusBar* statusBar,
        wxStaticText* editorTitle,
        wxScrolledWindow* toolsContainer);
    ~QuixyEditor();

    /// Activates the Quixy tools panel and binds canvas/browser interactions.
    void EnterEditMode();
    /// Deactivates the Quixy editor and restores standard ROM preview controls.
    void ExitEditMode();
    bool IsActive() const { return m_isActive; }
    bool IsDirty() const { return m_isDirty; }

    int GetActiveLevelId() const;
    void SetActiveLevelId(int lvl);

    /// Sets the active block editing tool (0=Select/Move, 1=DrawBlock, 2=EraseBlock).
    void SetToolMode(int mode);
    void ToggleGrid();
    void ToggleSnap();
    void DeleteSelected();

    /// Assigns the selected background artwork frame when clicked in the Content Browser.
    void OnContentBrowserItemSelected(long itemIndex);
    /// Processes canvas clicks and drags for selecting, moving, drawing, or erasing blocks.
    void HandleCanvasAction(float worldX, float worldY, bool isRightClick, bool isDrag);
    /// Commits a block move/draw operation to the undo history on mouse release.
    void HandleCanvasMouseUp(float worldX, float worldY);

    /// Saves modified Quixy INI data and master parameters without confirmation dialogs.
    bool SilentSave();
    /// Saves modified Quixy INI data and master parameters with user feedback.
    bool Save();
    /// Discards all edits and reloads the original Quixy configuration.
    void RevertChanges();

    std::function<void()> cb_OnExitMinigameEdit;
    std::function<void()> cb_OnRebuildPropertyGrid;
};

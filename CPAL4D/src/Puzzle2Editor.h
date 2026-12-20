#pragma once
#include "Puzzle2ToolsPage.h"
#include "Puzzle2Decoder.h"
#include "SprCanvas.h"
#include <wx/statusbr.h>
#include <wx/scrolwin.h>
#include <wx/listctrl.h>
#include <functional>
#include <string>
#include <vector>

class RomCanvas;
class ProjectManager;

/// Interactive editor controller for Puzzle2 (SPR-backed jigsaw piece placement, snapping, and screen management).
class Puzzle2Editor {
public:
    /// Undo/redo state snapshot capturing the Puzzle2 config, active screen, SPR frames, and selected piece.
    struct Puzzle2Snapshot {
        Puzzle2Config cfg;
        std::string selectedScreen;
        std::vector<LoadedSprFrame> sprFrames;
        int selectedPiece = -1;
    };

private:
    RomCanvas* m_canvas = nullptr;
    ProjectManager* m_projectManager = nullptr;
    wxListCtrl* m_contentBrowser = nullptr;
    wxStatusBar* m_statusBar = nullptr;
    wxStaticText* m_editorTitle = nullptr;
    wxScrolledWindow* m_toolsContainer = nullptr;
    P_MiniGamePuzzle2Panel* m_panel = nullptr;

    bool m_isActive = false;
    bool m_isDirty = false;
    bool m_isSprDirty = false;
    bool m_isUpdatingUI = false;
    int m_selectedPiece = -1;
    int m_selectedCbFrame = 0;

    // Drag state for Select (0) and Offset (2) modes
    bool m_isDraggingPiece = false;
    int m_dragStartMouseX = 0;
    int m_dragStartMouseY = 0;
    int m_dragOrigX = 0;
    int m_dragOrigY = 0;
    Puzzle2Snapshot m_dragBeforeSnap;

    void BindPanelEvents();
    Puzzle2Snapshot CaptureSnapshot() const;
    void ApplySnapshot(const Puzzle2Snapshot& snap);
    void PushHistory(const std::string& desc, const Puzzle2Snapshot& before, const Puzzle2Snapshot& after, bool marksSprDirty = false);
    void MarkDirty(bool sprChanged = false);
    void UpdateTitleDirtyState();

    Puzzle2ScreenDef* GetActiveScreen();
    const Puzzle2ScreenDef* GetActiveScreen() const;
    int SnapCoord(float val) const;
    void SnapPiecePosition(int& x, int& y, int w, int h, int offX, int offY, int ignoreIdx) const;
    void ReindexPieceIds();

    void RefreshAllUI();
    void RefreshLevelDropdown();
    void RefreshPiecesList();
    void RefreshSelectedPieceFields();
    void RefreshPropertiesGrid();
    void PopulateContentBrowser();
    void UpdateAddPreview();

    void OnCanvasAction(float worldX, float worldY, bool isRightClick, bool isDrag);
    void OnCanvasMouseUp(float worldX, float worldY);
    void OnCanvasHover(float worldX, float worldY);

public:
    Puzzle2Editor(
        RomCanvas* canvas,
        ProjectManager* pm,
        wxListCtrl* contentBrowser,
        wxStatusBar* statusBar,
        wxStaticText* editorTitle,
        wxScrolledWindow* toolsContainer);
    ~Puzzle2Editor();

    /// Activates the Puzzle2 tools panel and binds canvas/browser interactions.
    void EnterEditMode();
    /// Deactivates the Puzzle2 editor and restores standard ROM preview controls.
    void ExitEditMode();
    bool IsActive() const { return m_isActive; }
    bool IsDirty() const { return m_isDirty || m_isSprDirty; }

    void SetToolMode(int mode);
    void ToggleDebug();
    void ToggleGrid();
    void ToggleSnap();
    void ToggleRulers();
    void DeleteSelectedPiece();
    /// Selects the GFX frame to place in Add Piece mode when clicked in the Content Browser.
    void OnContentBrowserItemSelected(long itemIndex);

    /// Saves modified Puzzle2 INI and .spr data without confirmation dialogs.
    bool SilentSave();
    /// Saves modified Puzzle2 INI and .spr data with user feedback.
    bool Save();
    /// Discards all edits and reloads the original Puzzle2 configuration and .spr file.
    void RevertChanges();

    std::function<void()> cb_OnExitMinigameEdit;
    std::function<void()> cb_OnRebuildPropertyGrid;
};

#pragma once
#include "PuzzleToolsPage.h"
#include "PuzzleDecoder.h"
#include <wx/statusbr.h>
#include <wx/scrolwin.h>
#include <functional>
#include <string>
#include <random>

class RomCanvas;
class ProjectManager;

/// Interactive editor controller for 2D Puzzle (rectangular box slicing, shared-edge dragging, and random cut generation).
class PuzzleEditor {
public:
    /// Undo/redo state snapshot capturing the Puzzle config, active level, and selected box index.
    struct PuzzleSnapshot {
        PuzzleConfig cfg;
        int selectedLevel = 0;
        int selectedBox = -1;
    };

private:
    RomCanvas* m_canvas = nullptr;
    ProjectManager* m_projectManager = nullptr;
    wxStatusBar* m_statusBar = nullptr;
    wxStaticText* m_editorTitle = nullptr;
    wxScrolledWindow* m_toolsContainer = nullptr;
    P_MiniGamePuzzlePanel* m_panel = nullptr;

    bool m_isActive = false;
    bool m_isDirty = false;
    bool m_isUpdatingUI = false;
    int m_selectedBox = -1;

    // Drag state for Cut (1) and Rectangle (2) tools
    bool m_isDragging = false;
    float m_dragStartX = 0.0f;
    float m_dragStartY = 0.0f;

    // Shared-edge drag state for Select (0): slides a cut line between adjacent boxes
    bool m_isDraggingEdge = false;
    bool m_dragEdgeIsVertical = false; // true = moving an X cut, false = moving a Y cut
    int m_dragEdgeOrigPos = 0;
    int m_dragEdgeMinPos = 0;
    int m_dragEdgeMaxPos = 0;
    std::vector<int> m_dragLeftBoxes;  // Boxes whose x2 (or y2) == origPos
    std::vector<int> m_dragRightBoxes; // Boxes whose x1 (or y1) == origPos
    PuzzleSnapshot m_moveBeforeSnap;

    std::mt19937 m_rng;

    static constexpr int MIN_PIECE_PX = 15;
    static constexpr int MAX_PUZZLE_PIECES = 26;

    void BindPanelEvents();
    PuzzleSnapshot CaptureSnapshot() const;
    void ApplySnapshot(const PuzzleSnapshot& snap);
    void PushHistory(const std::string& desc, const PuzzleSnapshot& before, const PuzzleSnapshot& after);
    void MarkDirty();
    void UpdateTitleDirtyState();

    PuzzleLevel* GetActiveLevel();
    const PuzzleLevel* GetActiveLevel() const;
    void GetImageBounds(int& outW, int& outH) const;
    int SnapCoord(float val) const;

    int SnapXToBoxes(int x, int ignoreIdx = -1) const;
    int SnapYToBoxes(int y, int ignoreIdx = -1) const;
    bool OverlapsAnyBox(const PuzzleBox& candidate, int ignoreIdx = -1) const;
    void UpdateGeneratorSpinRanges();

    void RefreshAllUI();
    void RefreshLevelDropdown();
    void RefreshBoxesList();
    void RefreshSelectedBoxFields();
    void RefreshPropertiesGrid();

    void OnCanvasAction(float worldX, float worldY, bool isRightClick, bool isDrag);
    void OnCanvasMouseUp(float worldX, float worldY);
    void GenerateRandomCuts(int cols, int rows);

public:
    PuzzleEditor(
        RomCanvas* canvas,
        ProjectManager* pm,
        wxStatusBar* statusBar,
        wxStaticText* editorTitle,
        wxScrolledWindow* toolsContainer);
    ~PuzzleEditor();

    /// Activates the Puzzle tools panel and binds canvas box editing.
    void EnterEditMode();
    /// Deactivates the Puzzle editor and restores standard ROM preview controls.
    void ExitEditMode();
    bool IsActive() const { return m_isActive; }
    bool IsDirty() const { return m_isDirty; }

    void SetToolMode(int mode);
    void ToggleGrid();
    void ToggleSnap();
    void ToggleRulers();
    void DeleteSelectedBox();

    /// Saves modified Puzzle INI sections without confirmation dialogs.
    bool SilentSave();
    /// Saves modified Puzzle INI sections with user feedback.
    bool Save();
    /// Discards all edits and reloads the original Puzzle configuration.
    void RevertChanges();

    std::function<void()> cb_OnExitMinigameEdit;
    std::function<void()> cb_OnRebuildPropertyGrid;
};

#pragma once

#include <wx/wx.h>
#include <vector>
#include <string>
#include <filesystem>
#include <wx/bitmap.h>
#include "PthDecoder.h"

/// Identifies a single selected vertex inside a PTH path contour.
struct PthSelectedNode {
    int pathId;
    int contourIdx;
    int pointIdx;
    bool operator==(const PthSelectedNode& o) const {
        return pathId == o.pathId && contourIdx == o.contourIdx && pointIdx == o.pointIdx;
    }
};

/// Interactive 2D viewport for inspecting, drawing, editing, and dummy-testing .pth walkable paths and NO-GO holes.
class PthCanvas : public wxPanel {
private:
    // Scene data & room backdrop
    std::vector<PthPath> m_paths;
    bool m_isLoaded = false;
    wxBitmap m_defaultBackground;
    wxBitmap m_customBackground;
    bool m_useWhiteBackground = false;
    std::filesystem::path m_editRoot;
    PthScene m_baseScene;

    // Viewport camera zoom/pan state
    float m_zoom = 1.0f;
    float m_camX = 0;
    float m_camY = 0;
    bool m_needsAutoFit = false;
    int m_roomWidth = 800;
    int m_roomHeight = 600;

    std::filesystem::path ResolvePath(const std::string& internalPath);

public:
    /// Initializes the PTH viewport and binds paint, mouse, and keyboard handlers.
    PthCanvas(wxWindow* parent);
    ~PthCanvas();

    /// Decodes a .pth file (loading sibling .lay/.spr backdrop from originalPath) and fits the camera.
    void LoadPthFile(const std::filesystem::path& dataPath, const std::filesystem::path& originalPath, const std::filesystem::path& editRoot);
    /// Clears all paths, selections, dummy test state, and camera offsets.
    void ClearCanvas();
    /// Fits and centers the room backdrop and all path vertices within the viewport.
    void AutoFit();

    /// Overrides the room backdrop with a custom bitmap or a solid white test background.
    void SetCustomBackground(const wxBitmap& bmp);
    void SetWhiteBackground(bool enable);

    int GetPathCount() const { return (int)m_paths.size(); }
    /// Returns a pointer to the path matching id, or nullptr if not found.
    PthPath* GetPathById(int id);
    void SetPathVisibility(int id, bool visible);

    /// Unlocks or locks interactive node editing and path drawing.
    void SetEditMode(bool edit) {
        m_editMode = edit;
        if (!edit) {
            m_selectedNodes.clear();
            m_drawingContour.clear();
            if (cb_SelectionChanged) cb_SelectionChanged();
        }
        Refresh();
    }
    bool IsEditMode() const { return m_editMode; }

    /// Returns or replaces the active PthScene directly (used by undo/redo and PropertyGrid edits).
    PthScene GetScene() const { PthScene s = m_baseScene; s.paths = m_paths; return s; }
    void SetSceneDirect(const PthScene& scene) { m_paths = scene.paths; m_baseScene = scene; m_hasUnsavedChanges = true; Refresh(); }

    bool HasUnsavedChanges() const { return m_hasUnsavedChanges; }
    void MarkSaved() { m_hasUnsavedChanges = false; }

    /// Callbacks consumed by PthEditor to sync undo history, selection, and PropertyGrid updates.
    std::function<void(const PthScene& oldScene, const PthScene& newScene, const std::string& actionDesc)> cb_PushHistory;
    std::function<void()> cb_SelectionChanged;
    std::function<void()> cb_PathsChanged;

    /// Sets the active tool mode (0 = Select, 1 = Draw Polygon, 2 = Draw Line, 3 = Draw NO-GO Hole).
    void SetToolMode(int mode) { m_toolMode = mode; Refresh(); }
    int GetToolMode() const { return m_toolMode; }

    /// Controls alignment grid visibility, snap-to-grid, and grid spacing.
    void SetGridShown(bool shown) { m_showGrid = shown; Refresh(); }
    bool IsGridShown() const { return m_showGrid; }
    void SetSnapEnabled(bool snap) { m_snapGrid = snap; }
    bool IsSnapEnabled() const { return m_snapGrid; }
    void SetGridSize(int size) { m_gridSize = size; Refresh(); }
    int GetGridSize() const { return m_gridSize; }

    bool HasSelectedNode() const { return !m_selectedNodes.empty(); }
    bool HasSelectedPolygon() const;
    /// Deletes all currently selected vertices (pruning degenerate contours/paths and dead links).
    void DeleteSelectedNode();
    void SetSelectedWindingOrder(bool makeClockwise);
    /// Finalizes the active drawn polygon, line, or NO-GO hole and records undo history.
    void FinishDrawing();

    /// Toggles interactive character scale/walkability preview (Myšpulín dummy sprite).
    void ToggleDummyTest();
    bool IsDummyTestEnabled() const { return m_showDummyTest; }

    int GetSelectedPathId() const;
    int GetSelectedContourIdx() const;
    void SelectPathContour(int pathId, int contourIdx);
    void SelectPath(int pathId);

    /// Enables or disables automatic bidirectional nav-link binding between touching paths.
    void SetAutoBindEnabled(bool enable) { m_autoBind = enable; }
    bool IsAutoBindEnabled() const { return m_autoBind; }

private:
    void OnPaint(wxPaintEvent& event);
    void OnSize(wxSizeEvent& event);
    void OnMouseWheel(wxMouseEvent& event);
    void OnMouseDrag(wxMouseEvent& event);
    void OnMouseLeftDown(wxMouseEvent& event);
    void OnMouseLeftUp(wxMouseEvent& event);
    void OnMouseRightDown(wxMouseEvent& event);
    void OnKeyDown(wxKeyEvent& event);

    // Selection, marquee, and node-drag state
    std::vector<PthSelectedNode> m_selectedNodes;
    bool m_isMarquee = false;
    wxPoint2DDouble m_marqueeStart;
    wxPoint2DDouble m_marqueeEnd;
    bool m_isDraggingNodes = false;
    float m_dragStartX = 0;
    float m_dragStartY = 0;

    // Active contour being drawn
    std::vector<wxPoint2DDouble> m_drawingContour;

    PthScene m_preDragScene;
    bool m_hasUnsavedChanges = false;
    bool m_editMode = false;

    int m_toolMode = -1;
    bool m_showGrid = false;
    bool m_snapGrid = false;
    int m_gridSize = 10;

    // Hit-tests lines, polygons, and NO-GO holes at (x, y); returns {pathId, contourIdx} or {-1, -1}.
    std::pair<int, int> HitTestPath(float x, float y) const;

    // Interactive character scale/walkability test state
    bool m_showDummyTest = false;
    wxBitmap m_dummySprite;
    wxPoint2DDouble m_dummyPos = { 0, 0 };
    int m_dummyPathId = -1;

    bool m_autoBind = true;

    void AutoBindPaths();
    void CleanupDeadLinks();
    bool PointInsidePolygonWalkable(const PthPath& poly, const wxPoint2DDouble& pt, float edgeTolerance) const;
};
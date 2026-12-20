#pragma once

#include <wx/wx.h>
#include <vector>
#include <string>
#include <filesystem>
#include <map>
#include <functional>
#include "AnsDecoder.h"
#include "PidDecoder.h"

/// Visual layout data for the root scene node in Node Graph mode.
struct AnsUiRoot {
    wxRect2DDouble bounds;
    wxPoint2DDouble outPin;
};

/// Visual layout and routing state for a single Answerer channel node in Node Graph mode.
struct AnsUiNode {
    int objIndex;
    wxRect2DDouble bounds;
    std::vector<wxPoint2DDouble> rootReroutes;
    bool isExpanded = false;
};

/// Resizable comment box placed on the Node Graph canvas.
struct AnsUiComment {
    wxRect2DDouble bounds;
    wxString text;
    wxColour color = wxColour(200, 200, 200);
};

/// Complete snapshot of scene data and graph layout used for undo/redo history.
struct AnsCanvasState {
    AnsScene scene;
    AnsUiRoot rootNode;
    std::vector<AnsUiNode> uiNodes;
    std::vector<AnsUiComment> uiComments;
};

/// Active mouse interaction state on the canvas.
enum class AnsInteractMode {
    None,
    Panning,
    DraggingNode,
    DraggingRoot,
    DraggingComment,
    ResizingComment,
    MarqueeSelection,
    DraggingReroute,
    DraggingVisualMarker
};

/// Edge or corner handle currently targeted when resizing a comment box.
enum class ResizeEdge {
    None,
    Top,
    Bottom,
    Left,
    Right,
    TopLeft,
    TopRight,
    BottomLeft,
    BottomRight
};

/// Dual-mode interactive canvas for .ans files: Visual Room preview (subtitle/pan markers) and Node Graph editor.
class AnsCanvas : public wxPanel {
private:
    // Scene data & dirty state
    AnsScene m_scene;
    std::string m_filename;
    bool m_isLoaded = false;
    bool m_hasUnsavedChanges = false;

    // View & editing mode flags
    bool m_editMode = false;
    bool m_showNodeGraph = false;
    bool m_showGrid = false;
    bool m_snapToGrid = false;
    int m_gridSize = 10;
    bool m_useWhiteBackground = false;

    // Visual Room mode assets & selection
    wxBitmap m_bgBitmap;
    int m_visualSelectedIdx = -1;
    std::map<int, wxFont> m_customFonts;

    // Node Graph layout elements
    AnsUiRoot m_uiRootNode;
    std::vector<AnsUiNode> m_uiNodes;
    std::vector<AnsUiComment> m_uiComments;

    // Person metadata loaded from persons.pid (maps personId -> name/color/font)
    std::map<int, PidEntry> m_pidEntries;

    // Active drag/resize interaction state
    AnsInteractMode m_mode = AnsInteractMode::None;
    ResizeEdge m_resizeEdge = ResizeEdge::None;
    wxStockCursor m_currentCursor = wxCURSOR_ARROW;

    int m_dragTargetIdx = -1;
    int m_dragRerouteIdx = -1;
    bool m_dragIsRootReroute = false;
    wxPoint2DDouble m_dragOffset;

    // Marquee selection & multi-node drag state
    wxPoint2DDouble m_marqueeStart;
    wxPoint2DDouble m_marqueeCurrent;
    std::vector<int> m_selectedNodes;
    int m_selectedCommentIdx = -1;
    std::vector<int> m_draggedNodes;

    // Mouse tracking & context-menu spawn position
    int m_lastMouseX = 0;
    int m_lastMouseY = 0;
    double m_contextX = 0;
    double m_contextY = 0;
    wxPoint2DDouble m_contextClickPt;

    // Camera zoom/pan & room dimensions
    float m_zoom = 1.0f;
    float m_camX = 0;
    float m_camY = 0;
    bool m_needsAutoFit = false;
    int m_roomWidth = 800;
    int m_roomHeight = 600;

    // Pre-drag snapshot committed to undo history on mouse release
    AnsCanvasState m_dragBeginState;
    bool m_stateModified = false;

    void SaveDragBeginState();

    // Renders a single graph node card with header, pin, and property lines.
    void DrawNode(
        wxGraphicsContext* gc,
        double x,
        double y,
        double width,
        double height,
        const wxString& title,
        const wxColour& headerColor,
        const std::vector<wxString>& lines,
        bool isSelected,
        bool isExpanded,
        bool isRoot
    );

    // Renders a bezier connection wire between two graph coordinates.
    void DrawWire(
        wxGraphicsContext* gc,
        double startX,
        double startY,
        double endX,
        double endY,
        const wxColour& color
    );

    void PaintVisualMode(wxGraphicsContext* gc, const wxSize& size);
    void PaintNodeGraphMode(wxGraphicsContext* gc, const wxSize& size);

public:
    /// Initializes the double-buffered ANS canvas and binds input/paint handlers.
    AnsCanvas(wxWindow* parent);
    ~AnsCanvas();

    /// Callbacks consumed by AnsEditor to sync undo history, dirty state, and PropertyGrid selection.
    std::function<void(const AnsCanvasState&, const AnsCanvasState&, const std::string&)> cb_PushHistory;
    std::function<void()> cb_PathsChanged;
    std::function<void()> cb_SelectionChanged;

    /// Supplies decoded persons.pid entries used to display character names, colors, and fonts.
    void SetupPidTargets(const std::map<int, PidEntry>& pidEntries);
    /// Supplies loaded .fti fonts keyed by legacy font ID for subtitle preview rendering.
    void SetupFonts(const std::map<int, wxFont>& fonts);
    /// Sets the room background image shown in Visual Mode.
    void SetBackgroundBitmap(const wxBitmap& bmp);
    /// Toggles a solid white background in Visual Mode for inspecting dark subtitle colors.
    void SetWhiteBackground(bool enable);
    bool IsWhiteBackground() const { return m_useWhiteBackground; }

    /// Loads an already-decoded AnsScene and builds its initial Node Graph layout.
    void LoadAnsScene(const AnsScene& scene, const std::string& filename);
    /// Decodes and loads an .ans file directly from disk.
    void LoadAnsFile(const std::filesystem::path& filepath);
    /// Resets scene data, selection, graph nodes, and camera state.
    void ClearCanvas();
    /// Fits and centers the active room or graph within the viewport.
    void AutoFit();

    int GetRoomWidth() const { return m_bgBitmap.IsOk() ? m_bgBitmap.GetWidth() : 800; }
    int GetRoomHeight() const { return m_bgBitmap.IsOk() ? m_bgBitmap.GetHeight() : 600; }

    bool HasUnsavedChanges() const { return m_hasUnsavedChanges; }
    void MarkSaved() { m_hasUnsavedChanges = false; }

    /// Enables or disables interactive editing (dragging markers/nodes).
    bool IsEditMode() const { return m_editMode; }
    void SetEditMode(bool enable);

    /// Switches between Visual Room preview and Node Graph view.
    bool IsGraphShown() const { return m_showNodeGraph; }
    void ToggleNodeGraph();

    /// Controls grid overlay visibility and snap-to-grid behavior.
    bool IsGridShown() const { return m_showGrid; }
    void SetGridShown(bool show) { m_showGrid = show; Refresh(); }
    void ToggleGrid() { SetGridShown(!m_showGrid); }

    bool IsSnapEnabled() const { return m_snapToGrid; }
    void SetSnapEnabled(bool snap) { m_snapToGrid = snap; Refresh(); }
    void ToggleSnap() { SetSnapEnabled(!m_snapToGrid); }

    int GetGridSize() const { return m_gridSize; }
    void SetGridSize(int size) { m_gridSize = size; Refresh(); }

    /// Returns or updates the currently selected Answerer channel index.
    int GetSelectedChannelIndex() const { return m_visualSelectedIdx; }
    void SelectChannelByIndex(int index);

    /// Modifies channel flags or coordinates by index (pushed to undo history).
    void SetNodeVisibilityByIndex(int index, bool visible);
    void SetNodeDefaultByIndex(int index, bool isDefault);
    void SetNodePositionByIndex(int index, int x, int y);

    /// Captures or restores a full canvas snapshot for undo/redo commands.
    AnsCanvasState CaptureState() const;
    void SetStateDirect(const AnsCanvasState& state);
    /// Replaces scene data directly without rebuilding graph node positions.
    void SetSceneDirect(const AnsScene& scene);

    const AnsScene& GetScene() const {
        return m_scene;
    }

private:
    void OnPaint(wxPaintEvent& event);
    void OnSize(wxSizeEvent& event);
    void OnMouseWheel(wxMouseEvent& event);
    void OnLeftDown(wxMouseEvent& event);
    void OnLeftUp(wxMouseEvent& event);
    void OnLeftDClick(wxMouseEvent& event);
    void OnMouseMotion(wxMouseEvent& event);
    void OnRightUp(wxMouseEvent& event);
    void OnKeyDown(wxKeyEvent& event);
    void OnAddComment(wxCommandEvent& event);
};
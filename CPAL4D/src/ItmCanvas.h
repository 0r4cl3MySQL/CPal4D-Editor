#pragma once

#include <wx/wx.h>
#include <wx/listctrl.h>
#include <wx/splitter.h>
#include <vector>
#include <map>
#include "ItmDecoder.h"
#include "CrsDecoder.h"

/// Logical node categories displayed in the ITM item flow graph.
enum class ItmNodeType {
    Start,
    Gfx,
    Logic,
    End
};

/// Visual layout and preview metadata for a single node card in the ITM graph.
struct ItmUiNode {
    int id;
    ItmNodeType type;
    wxRect2DDouble bounds;
    wxPoint2DDouble inPin;
    wxPoint2DDouble outPin;
    wxString title;
    wxColor headerColor;
    std::vector<wxString> lines;
    int frame1 = -1; // Cursor ID (CRS)
    int frame2 = -1; // Inventory icon frame index (GFX)
};

/// Directed connection wire between two ITM graph node IDs.
struct ItmUiWire {
    int fromNodeId;
    int toNodeId;
    wxColor color;
};

/// Cached node graph layout for a specific ITM entry ID.
struct ItmGraphState {
    bool isInitialized = false;
    std::vector<ItmUiNode> nodes;
    std::vector<ItmUiWire> wires;
};

/// Active mouse interaction state inside ItmNodeView.
enum class ItmInteractMode {
    None,
    DraggingNode,
    MarqueeSelection
};

/// Interactive node-graph viewport displaying an item's ID, cursor/icon previews, and action links.
class ItmNodeView : public wxPanel {
public:
    /// Initializes the double-buffered node graph panel and binds input/paint handlers.
    ItmNodeView(wxWindow* parent);

    /// Displays the cached graph for item, supplying GFX inventory bitmaps and CRS cursor bitmaps for previews.
    void SetState(
        ItmGraphState* state,
        const ItmEntry* item,
        const std::vector<wxBitmap>& gfxBitmaps,
        const CrsScene* crsScene,
        const std::vector<wxBitmap>& crsBitmaps
    );

    /// Fits and centers the active node graph within the viewport.
    void AutoFit();

private:
    void BuildInitialLayout(ItmGraphState& state, const ItmEntry* item);
    void DrawWire(wxGraphicsContext* gc, double startX, double startY, double endX, double endY, const wxColour& color);

    void OnPaint(wxPaintEvent& event);
    void OnMouseWheel(wxMouseEvent& event);
    void OnMouseMotion(wxMouseEvent& event);
    void OnLeftDown(wxMouseEvent& event);
    void OnLeftUp(wxMouseEvent& event);
    void OnKeyDown(wxKeyEvent& event);
    void OnSize(wxSizeEvent& event);

private:
    // Active graph state & cached preview bitmaps
    ItmGraphState* m_state = nullptr;
    const std::vector<wxBitmap>* m_gfxBitmaps = nullptr;
    const CrsScene* m_crsScene = nullptr;
    const std::vector<wxBitmap>* m_crsBitmaps = nullptr;
    int m_currentItemId = -1;
    std::vector<int> m_selectedNodes;

    // Camera zoom/pan & interaction state
    float m_zoom = 1.0f;
    float m_camX = 0;
    float m_camY = 0;
    int m_lastMouseX = 0;
    int m_lastMouseY = 0;
    ItmInteractMode m_mode = ItmInteractMode::None;
    wxPoint2DDouble m_marqueeStart, m_marqueeCurrent;
    wxStockCursor m_currentCursor = wxCURSOR_ARROW;

    // Pre-drag positions used to record undo history on mouse release
    std::vector<std::pair<int, wxPoint2DDouble>> m_dragStartPositions;
    bool m_didDragMove = false;
};

/// Split-view panel for inspecting .itm item databases: virtual item table on the left and ItmNodeView on the right.
class ItmCanvas : public wxPanel {
public:
    /// Initializes the split layout, virtual item list, and node-graph viewport.
    ItmCanvas(wxWindow* parent);
    ~ItmCanvas();

    /// Populates the virtual list and caches both inventory GFX bitmaps and CRS cursor bitmaps.
    void LoadItmScene(
        const ItmScene& scene,
        const std::vector<wxImage>& gfxFrames,
        const CrsScene& crsScene,
        const std::vector<wxImage>& crsFrames
    );
    /// Clears the virtual list safely and resets cached entries, bitmaps, and graph layouts.
    void ClearCanvas();
    /// Selects and scrolls to the row matching the given item ID, refreshing the node graph.
    void SetSelectedItemId(int id);

    /// Updates a single item row in-place without losing scroll position, invalidating its cached graph.
    void UpdateEntry(int index, const ItmEntry& newEntry);

    wxListCtrl* GetList() const { return m_list; }

    void SetEditMode(bool edit) { m_editMode = edit; Refresh(); }
    bool IsEditMode() const { return m_editMode; }

private:
    wxSplitterWindow* m_splitter;
    wxListCtrl* m_list;
    ItmNodeView* m_nodeView;

    std::vector<ItmEntry> m_entries;
    std::vector<wxBitmap> m_gfxBitmaps;
    std::map<int, ItmGraphState> m_graphCache;
    CrsScene m_crsScene;
    std::vector<wxBitmap> m_crsBitmaps;

    void OnSize(wxSizeEvent& event);
    void OnListItemSelected(wxListEvent& event);

    bool m_editMode = false;
};
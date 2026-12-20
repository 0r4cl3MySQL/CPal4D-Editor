#pragma once

#include <wx/wx.h>
#include <vector>
#include "CinDecoder.h"

/// Logical node categories displayed in the CIN configuration graph.
enum class CinNodeType {
    Start,
    Params,
    Files,
    End
};

/// Visual layout and text content for a single node card in the CIN graph.
struct CinNodeView {
    wxString title;
    std::vector<wxString> lines;
    float x;
    float y;
    float width;
    float height;
    wxColour color;
    bool isSelected = false;
    bool hasInPin = true;
    bool hasOutPin = true;
};

/// Interactive node-graph canvas for visualizing and rearranging decoded .cin configuration data.
class CinCanvas : public wxPanel {
public:
    /// Initializes the double-buffered CIN graph canvas and binds mouse/paint handlers.
    CinCanvas(wxWindow* parent);

    /// Populates the graph from a decoded CinScene and builds the default node layout.
    void LoadCinScene(const CinScene& scene);
    /// Clears the loaded scene, graph nodes, and selection state.
    void ClearCanvas();

    /// Enables or disables interactive node dragging.
    void SetEditMode(bool edit) { m_editMode = edit; Refresh(); }
    bool IsEditMode() const { return m_editMode; }

private:
    // Event handlers
    void OnPaint(wxPaintEvent& event);
    void OnMouseWheel(wxMouseEvent& event);
    void OnMouseMotion(wxMouseEvent& event);
    void OnLeftDown(wxMouseEvent& event);
    void OnLeftUp(wxMouseEvent& event);
    void OnSize(wxSizeEvent& event);

    // Generates the visual node cards from m_scene
    void BuildGraph();

    // Rendering helpers
    void DrawNode(wxGraphicsContext* gc, CinNodeView& node);
    void DrawConnection(wxGraphicsContext* gc, float x1, float y1, float x2, float y2, wxColour color);
    void DrawGrid(wxGraphicsContext* gc, int width, int height);

    // Scene data & graph nodes
    CinScene m_scene;
    bool m_isLoaded = false;
    std::vector<CinNodeView> m_nodes;

    // Camera zoom/pan & node drag state
    float m_zoom = 1.0f;
    float m_camX = -50.0f;
    float m_camY = -50.0f;
    int m_lastMouseX = 0;
    int m_lastMouseY = 0;
    int m_draggedNodeIdx = -1;
    float m_dragOffsetX = 0.0f;
    float m_dragOffsetY = 0.0f;
    float m_dragStartX = 0.0f;
    float m_dragStartY = 0.0f;
    bool m_didDragMove = false;

    bool m_editMode = false;
};
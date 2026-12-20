#pragma once

#include <wx/wx.h>
#include <wx/panel.h>
#include <wx/graphics.h>
#include <vector>
#include <map>
#include <set>
#include <functional>
#include "TlkDecoder.h"
#include "TxfDecoder.h"
#include "ProjectManager.h"

// Fired when a node or inline audio button is clicked on the TLK graph canvas.
wxDECLARE_EVENT(wxEVT_TLK_AUDIO_SELECTED, wxCommandEvent);

enum class TlkUiNodeType { Init, TypeA, TypeB, TypeC, End };

/// Visual representation of a single choice/branch row and its audio preview buttons inside a TlkUiNode.
struct TlkUiChoice {
    wxString text;
    wxPoint2DDouble outPin;
    int nextNodeId;
    int choiceIndex;

    std::vector<std::string> audioPathsRep;
    std::vector<std::string> audioPathsOdp;
    std::vector<wxString> linesRep;
    std::vector<wxString> linesOdp;
    std::vector<wxRect2DDouble> btnRepList;
    std::vector<wxRect2DDouble> btnOdpList;

    wxRect2DDouble btnRepPlayAll;
    wxRect2DDouble btnOdpPlayAll;
};

/// Visual node card rendered on TlkCanvas (Init, TypeA, TypeB, TypeC router, or End).
struct TlkUiNode {
    int id;
    TlkUiNodeType type;
    wxRect2DDouble bounds;
    wxPoint2DDouble inPin;
    wxPoint2DDouble outPin;
    wxString title;
    wxColor headerColor;
    wxColor bodyColor;
    wxString stateText;

    bool isExpanded = false;
    bool isModified = false;
    double lastShiftAmount = 0.0;
    wxRect2DDouble expandBtnBounds;

    std::vector<TlkUiChoice> uiChoices;
};

/// Bezier connection wire linking an output pin to an input pin (or the End node).
struct TlkUiWire {
    wxPoint2DDouble from;
    wxPoint2DDouble to;
    wxColor color;
    int sourceNodeId;
    int targetNodeId;
    int choiceIndex;
};

/// Interactive node-graph canvas for inspecting, expanding, dragging, and editing .tlk dialogue trees.
class TlkCanvas : public wxPanel {
public:
    /// Initializes the double-buffered TLK graph canvas and binds mouse, wheel, size, and keyboard handlers.
    TlkCanvas(wxWindow* parent);
    ~TlkCanvas();

    /// Loads a TlkScene and paired TxfScene, applies DB modifications and saved node layouts, and builds the graph.
    void LoadTlkScene(
        const TlkScene& scene,
        const TxfScene& txfScene,
        const std::string& filename,
        const std::vector<ProjectManager::DbTlkRow>& dbMods,
        const std::vector<ProjectManager::DbTlkLayoutRow>& dbLayouts = {}
    );
    /// Resets the graph, selection, camera, and loaded scene state.
    void ClearCanvas();

    /// Returns pipe-delimited audio file paths associated with the currently selected node or button.
    std::string GetSelectedAudioPath() const { return m_selectedAudio; }
    /// Callback triggered when an audio preview button or Spacebar is activated.
    std::function<void()> cb_PlaySound;

    void ExitEditModeAndClear();
    void MarkSaved() { m_hasUnsavedChanges = false; }
    bool HasUnsavedChanges() const { return m_hasUnsavedChanges; }

    TlkScene GetCurrentScene() const { return m_scene; }
    /// Returns only nodes modified since load for SQLite persistence.
    std::vector<ProjectManager::DbTlkRow> GetModifiedRows() const;
    /// Returns current canvas coordinates for all UI nodes for SQLite layout persistence.
    std::vector<ProjectManager::DbTlkLayoutRow> GetNodeLayouts() const;

    bool ToggleEditMode() { m_editMode = !m_editMode; Refresh(); return m_editMode; }
    bool IsEditMode() const { return m_editMode; }

    /// Callbacks consumed by TlkEditor for Add (Ctrl+N), Save (Ctrl+S), and PropertyGrid refresh.
    std::function<void()> cb_AddString;
    std::function<void()> cb_Save;
    std::function<void()> cb_GraphChanged;

    /// Returns the underlying TlkNode for the primary selected UI node, or nullptr for Init/End/empty selection.
    TlkNode* GetSelectedNode();
    /// Updates an existing node or inserts a new one with undo/redo history and rebuilds the graph.
    bool InjectOrUpdateNode(const TlkNode& newNode);
    const std::vector<TlkUiNode>& GetUiNodes() const { return m_uiNodes; }
    /// Aggregates multi-part TXF entries per text ID into decoded display strings.
    std::map<int, wxString> GetAvailableTexts() const;
    /// Deletes the currently selected dialogue node (as long as at least one node remains) with undo/redo history.
    void DeleteSelectedNode();

private:
    TlkScene m_scene;
    TxfScene m_txfScene;
    bool m_isLoaded = false;
    bool m_hasUnsavedChanges = false;
    std::string m_filename;
    std::string m_selectedAudio;

    std::vector<TlkUiNode> m_uiNodes;
    std::vector<TlkUiWire> m_uiWires;

    std::vector<int> m_selectedNodes;
    std::map<int, bool> m_modifiedNodes;

    std::vector<std::pair<int, wxPoint2DDouble>> m_dragStartNodePos;
    bool m_didDragMove = false;

    bool m_editMode = false;

    // Camera zoom/pan and drag/marquee state
    float m_zoom = 1.0f;
    float m_camX = 50.0f;
    float m_camY = 50.0f;
    int m_lastMouseX = 0;
    int m_lastMouseY = 0;
    bool m_isDragging = false;

    wxPoint2DDouble m_marqueeStart;
    wxPoint2DDouble m_marqueeCurrent;
    bool m_isMarquee = false;

    void OnCharHook(wxKeyEvent& event);
    void BuildGraph(const std::vector<ProjectManager::DbTlkLayoutRow>& savedLayouts = {});
    void RecalculateLayouts();
    void UpdateWires();
    void DrawWire(wxGraphicsContext* gc, double startX, double startY, double endX, double endY, const wxColour& color);

    void OnPaint(wxPaintEvent& event);
    void OnSize(wxSizeEvent& event);
    void OnMouseWheel(wxMouseEvent& event);
    void OnMouseMotion(wxMouseEvent& event);
    void OnLeftDown(wxMouseEvent& event);
    void OnLeftUp(wxMouseEvent& event);
};
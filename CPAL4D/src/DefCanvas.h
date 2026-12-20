#pragma once

#include <wx/wx.h>
#include <wx/listbox.h>
#include <vector>
#include <string>
#include <filesystem>
#include <functional>
#include <map>
#include "DefDecoder.h"
#include "PaDecoder.h"
#include "AniDecoder.h"
#include "GfxDecoder.h"

/// Logical node categories displayed in the DEF lip-sync / phoneme node graph.
enum class DefNodeType {
    Root,
    Emotion,
    Phoneme,
    Output
};

/// Visual layout and metadata for a single node card in the DEF graph.
struct DefUiNode {
    int id;
    DefNodeType type;
    int emotionIndex = -1;
    int phonemeIndex = -1;
    wxString title;
    wxString subtitle;
    wxColour color;
    wxRect2DDouble bounds;
    wxPoint2DDouble inPin;
    wxPoint2DDouble outPin;

    bool isExpanded = false;
    wxRect2DDouble expandBtnBounds;
};

/// Directed connection wire between two DEF graph node IDs.
struct DefUiWire {
    int fromId;
    int toId;
    wxColour color;
};

/// Split-view panel for inspecting and editing .def lip-sync definitions: entry list on the left and an interactive emotion/phoneme node graph on the right.
class DefCanvas : public wxPanel {
public:
    /// Initializes the entry list, graph panel, and input/paint event bindings.
    DefCanvas(wxWindow* parent);

    /// Loads a decoded DefScene, populates the entry list, and builds the initial node graph.
    void LoadDefScene(const DefScene& scene, const std::string& fileName, const std::filesystem::path& editRoot);
    /// Clears the loaded scene, cached GFX bitmaps, graph nodes, and selection state.
    void ClearCanvas();

    /// Replaces the active DefScene directly (used by undo/redo) and rebuilds the graph.
    void SetSceneDirect(const DefScene& scene);

    const DefScene& GetScene() const { return m_scene; }
    int GetSelectedNodeId() const { return m_selectedNodeId; }
    int GetSelectedIndex() const { return m_selectedIndex; }

    /// Returns cached GFX bitmaps and frame-index mapping for the currently selected DEF entry.
    const std::vector<wxBitmap>& GetGfxCache() const { return m_gfxCache; }
    const std::vector<int>& GetFrameToGfxMap() const { return m_frameToGfxMap; }

    /// Callbacks consumed by DefEditor to trigger add-entry dialogs, saves, and PropertyGrid sync.
    std::function<void()> cb_AddDef;
    std::function<void()> cb_Save;
    std::function<void()> cb_SelectionChanged;
    /// Handles double-click on graph nodes to open quick-edit dialogs.
    void OnLeftDClick(wxMouseEvent& event);

    /// Enables or disables interactive editing in the graph viewport.
    void SetEditMode(bool edit) { m_editMode = edit; m_graphPanel->Refresh(); }
    bool IsEditMode() const { return m_editMode; }
    bool HasUnsavedChanges() const { return m_hasUnsavedChanges; }
    void MarkSaved() { m_hasUnsavedChanges = false; }

    /// Updates a full DEF entry, its root asset reference, or a single emotion/phoneme frame index.
    void UpdateEntry(int index, const DefEntry& entry);
    void UpdateRootNode(const std::string& newName, int newType);
    void UpdatePhonemeFrame(int emotionIdx, int phonemeIdx, int newFrame);
    /// Returns a pointer to the currently selected graph node, or nullptr if none is selected.
    const DefUiNode* GetSelectedNode() const;

private:
    // Scene data & linked GFX frame cache
    DefScene m_scene;
    std::string m_fileName;
    std::filesystem::path m_editRoot;
    std::vector<wxBitmap> m_gfxCache;
    std::vector<int> m_frameToGfxMap;
    std::map<int, bool> m_expandedNodes;

    // Split UI controls & active entry index
    wxListBox* m_fileList;
    wxPanel* m_graphPanel;
    int m_selectedIndex = -1;

    // Graph nodes & connecting wires
    std::vector<DefUiNode> m_nodes;
    std::vector<DefUiWire> m_wires;

    // Camera zoom/pan state
    float m_zoom = 1.0f;
    float m_camX = 0.0f;
    float m_camY = 0.0f;
    int m_lastMouseX = 0;
    int m_lastMouseY = 0;

    // Node selection & drag state
    int m_selectedNodeId = -1;
    int m_draggedNodeId = -1;
    bool m_needsAutoFit = false;

    bool m_editMode = false;
    bool m_hasUnsavedChanges = false;

    wxPoint2DDouble m_dragStartBounds;
    bool m_didDragMove = false;
    void OnKeyDown(wxKeyEvent& event);

    void OnFileSelected(wxCommandEvent& event);
    void RebuildGraph(bool forceAutoFit = false);
    void AutoFit();

    void OnPaint(wxPaintEvent& event);
    void OnSize(wxSizeEvent& event);
    void OnMouseWheel(wxMouseEvent& event);
    void OnLeftDown(wxMouseEvent& event);
    void OnLeftUp(wxMouseEvent& event);
    void OnMouseMotion(wxMouseEvent& event);

    // Rendering helpers
    void DrawNode(wxGraphicsContext* gc, const DefUiNode& node, bool isSelected);
    void DrawWire(wxGraphicsContext* gc, double startX, double startY, double endX, double endY, const wxColour& color);
};
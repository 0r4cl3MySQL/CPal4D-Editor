#pragma once

#include <wx/wx.h>
#include <wx/stc/stc.h>
#include "IniDecoder.h"
#include <functional>
#include <vector>

class IniSearchDialogImpl;

/// Visual layout and text content for a single node card in the INI Node Graph view.
struct IniNodeView {
    wxString title;
    std::vector<wxString> lines;
    float x, y, width, height;
    wxColour color;
    bool isSelected = false;
    bool hasInPin = true;
    bool hasOutPin = true;
};

/// Dual-mode canvas for .ini files: a searchable dark-mode text editor (wxStyledTextCtrl) and a read-only categorized Node Graph view.
class IniCanvas : public wxPanel {
public:
    /// Initializes the text editor control and binds Node Graph paint/camera/drag handlers.
    IniCanvas(wxWindow* parent);

    /// Loads decoded INI text into the editor, resets the undo buffer, and builds the Node Graph.
    void LoadIniScene(const IniScene& scene);
    /// Closes any open search dialog and resets text, graph nodes, and dirty state.
    void ClearCanvas();
    /// Returns the current text content of the editor.
    wxString GetText() const;

    /// Unlocks or locks the text editor for modification and toggles caret visibility.
    void SetEditMode(bool editable);
    bool IsEditMode() const;
    bool HasUnsavedChanges() const;
    void MarkSaved();

    /// Switches between the text editor and the categorized Node Graph view.
    void ToggleNodeGraph();
    bool IsGraphShown() const { return m_showGraph; }

    /// Callback invoked when the Node Graph toggle shortcut is triggered.
    std::function<void()> cb_ShowNodeGraph;

    /// Opens or focuses the modeless Find/Find-All search dialog.
    void ShowSearchDialog();
    void CloseSearchDialog();
    bool IsSearchDialogOpen() const { return m_searchDialog != nullptr; }
    /// Finds the next occurrence of query (wrapping around) and highlights it.
    bool PerformSearch(const wxString& query, bool searchDown);
    /// Collects all occurrences of query with their line previews, byte offsets, and lengths.
    void PerformSearchAll(const wxString& query, std::vector<wxString>& outResults, std::vector<int>& outPositions, std::vector<int>& outLengths);
    /// Moves the caret to pos and selects len bytes.
    void JumpToMatch(int pos, int len);

private:
    // Text editor & document state
    wxStyledTextCtrl* m_textCtrl;
    IniScene m_scene;
    bool m_isDirty = false;

    // Node Graph layout, connections, and camera/drag state
    bool m_showGraph = false;
    std::vector<IniNodeView> m_nodes;
    std::vector<std::pair<int, int>> m_connections;
    float m_camX = 0, m_camY = 0, m_zoom = 1.0f;
    int m_lastMouseX = 0, m_lastMouseY = 0;
    int m_draggedNodeIdx = -1;
    float m_dragOffsetX = 0, m_dragOffsetY = 0;

    IniSearchDialogImpl* m_searchDialog = nullptr;

    // Node Graph construction & rendering helpers
    void BuildGraph();
    void DrawNode(wxGraphicsContext* gc, IniNodeView& node);
    void DrawConnection(wxGraphicsContext* gc, float x1, float y1, float x2, float y2, wxColour color);
    void DrawGrid(wxGraphicsContext* gc, int width, int height);

    void OnSize(wxSizeEvent& event);
    void OnTextChanged(wxStyledTextEvent& event);
    void OnPaint(wxPaintEvent& event);
    void OnMouseWheel(wxMouseEvent& event);
    void OnMouseMotion(wxMouseEvent& event);
    void OnLeftDown(wxMouseEvent& event);
    void OnLeftUp(wxMouseEvent& event);
};
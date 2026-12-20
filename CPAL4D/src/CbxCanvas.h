#pragma once

#include "CbxDecoder.h"
#include <wx/wx.h>
#include <vector>
#include <string>
#include <filesystem>
#include <wx/bitmap.h>
#include <functional>

/// Interactive 2D viewport for viewing, drawing, and editing .cbx collision polygons over room backgrounds.
class CbxCanvas : public wxPanel {
private:
    // Polygon data & dirty state
    std::vector<CbxPolygon> m_polygons;
    bool m_isLoaded = false;
    bool m_hasUnsavedChanges = false;

    // Room background & display options
    wxBitmap m_defaultBackground;
    wxBitmap m_customBackground;
    bool m_useWhiteBackground = false;

    std::filesystem::path m_editRoot;

    // Camera zoom/pan & room dimensions
    float m_zoom = 1.0f;
    float m_camX = 0;
    float m_camY = 0;
    int m_lastCamX = -1;
    int m_lastCamY = -1;
    bool m_needsAutoFit = false;
    int m_roomWidth = 800;
    int m_roomHeight = 600;

    // Active editing mode & tool
    bool m_isEditMode = false;
    int m_toolMode = -1; // 0 = Select/Move, 1 = Draw

    // Grid overlay & snap-to-grid settings
    bool m_showGrid = false;
    bool m_snapGrid = false;
    int m_gridSize = 10;

    // Polygon/vertex selection & drag state
    int m_selectedPolyId = -1;
    int m_selectedPointIdx = -1; // -1 means the entire polygon is selected
    bool m_isDragging = false;
    wxPoint2DDouble m_lastDragPos;
    CbxScene m_preDragScene;

    // In-progress polygon vertices when using the Draw tool
    std::vector<wxPoint2DDouble> m_tempPoints;
    wxPoint2DDouble m_mousePos;

    // Resolves a game-internal asset path against the project's Edit directory.
    std::filesystem::path ResolvePath(const std::string& internalPath);
    // Renders a filled polygon, vertex handles, and non-overlapping ID label.
    void DrawCleanPolygon(wxGraphicsContext* gc, const std::vector<wxPoint2DDouble>& pts, const wxColour& color, int id, std::vector<wxPoint2DDouble>& drawnLabels, bool isSelected);

    wxPoint2DDouble SnapToGrid(wxPoint2DDouble pt);
    wxPoint2DDouble ScreenToWorld(const wxPoint& pt);
    int GenerateNextPolyId();
    int GenerateNextTrueId();

public:
    /// Initializes the double-buffered CBX viewport and binds mouse/keyboard handlers.
    CbxCanvas(wxWindow* parent);
    ~CbxCanvas();

    /// Decodes a .cbx file, resolves its matching room background, and fits the camera.
    void LoadCbxFile(const std::filesystem::path& filepath, const std::filesystem::path& originalPath, const std::filesystem::path& editRoot);
    /// Resets all polygons, backgrounds, selection, and camera state.
    void ClearCanvas();
    /// Fits and centers the room bounds within the viewport.
    void AutoFit();
    /// Overrides the auto-detected room background with a custom bitmap.
    void SetCustomBackground(const wxBitmap& bmp);
    /// Toggles a solid white background for inspecting dark polygon outlines.
    void SetWhiteBackground(bool enable);
    bool IsWhiteBackground() const { return m_useWhiteBackground; }

    /// Polygon accessors and editor visibility/selection helpers.
    int GetPolygonCount() const { return (int)m_polygons.size(); }
    CbxPolygon* GetPolygon(int index) { return &m_polygons[index]; }
    CbxPolygon* GetPolygonById(int id);
    void SetPolygonVisibility(int id, bool visible);
    void SelectPolygon(int id);

    /// Callbacks consumed by CbxEditor to sync undo history, dirty state, and UI controls.
    std::function<void(const CbxScene&, const CbxScene&, const std::string&)> cb_PushHistory;
    std::function<void()> cb_PathsChanged;
    std::function<void()> cb_SelectionChanged;

    /// Captures or restores the full polygon scene for undo/redo commands.
    CbxScene GetScene() const;
    void SetSceneDirect(const CbxScene& scene);

    bool HasUnsavedChanges() const { return m_hasUnsavedChanges; }
    void MarkSaved() { m_hasUnsavedChanges = false; }

    /// Enables or disables interactive polygon editing.
    bool IsEditMode() const { return m_isEditMode; }
    void SetEditMode(bool enable);

    /// Sets the active editing tool (0 = Select/Move, 1 = Draw).
    int GetToolMode() const { return m_toolMode; }
    void SetToolMode(int mode);

    /// Controls grid overlay visibility, snap-to-grid, and grid spacing.
    bool IsGridShown() const { return m_showGrid; }
    void SetGridShown(bool show) { m_showGrid = show; Refresh(); }

    bool IsSnapEnabled() const { return m_snapGrid; }
    void SetSnapEnabled(bool snap) { m_snapGrid = snap; }

    int GetGridSize() const { return m_gridSize; }
    void SetGridSize(int size) { m_gridSize = size; Refresh(); }

    /// Deletes the currently selected vertex (or entire polygon if no vertex is active).
    void DeleteSelectedNode();
    int GetSelectedPolygonId() const { return m_selectedPolyId; }
    bool HasSelectedNode() const { return m_selectedPolyId != -1; }

private:
    void OnPaint(wxPaintEvent& event);
    void OnSize(wxSizeEvent& event);
    void OnMouseWheel(wxMouseEvent& event);
    void OnMouseLeftDown(wxMouseEvent& event);
    void OnMouseLeftUp(wxMouseEvent& event);
    void OnMouseMove(wxMouseEvent& event);
    void OnMouseRightDown(wxMouseEvent& event);
    void OnKeyDown(wxKeyEvent& event);
};
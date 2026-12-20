#pragma once

#include "FltDecoder.h"
#include "PthDecoder.h"
#include <wx/wx.h>
#include <vector>
#include <string>
#include <filesystem>
#include <wx/bitmap.h>
#include <wx/image.h>
#include <functional>

/// Interactive 2D viewport for viewing, drawing, and editing .flt lighting/color filter polygons over room backgrounds.
class FltCanvas : public wxPanel {
private:
    // Filter & overlay path data
    std::vector<FltPolygon> m_filters;
    std::vector<PthPath> m_paths;
    bool m_isLoaded = false;
    bool m_hasUnsavedChanges = false;

    // Room background & eyedropper source image
    wxBitmap m_defaultBackground;
    wxBitmap m_customBackground;
    wxImage m_bgImage;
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

    // Active editing mode & tool state
    bool m_isEditMode = false;
    int m_toolMode = -1;
    bool m_eyedropperMode = false;

    // Dummy character preview & walk-path overlay state
    bool m_dummyMode = false;
    bool m_showPaths = false;
    wxImage m_dummyImageBase;
    wxPoint2DDouble m_dummyPos;
    int m_dummyPathId = -1;
    int m_dummyCharIdx = 0;
    int m_dummyBlendMode = 0;
    void UpdateDummyImage();

    // Grid overlay & snap-to-grid settings
    bool m_showGrid = false;
    bool m_snapGrid = false;
    int m_gridSize = 10;

    // Polygon/vertex selection & drag state
    int m_selectedPolyId = -1;
    int m_selectedPointIdx = -1;
    bool m_isDragging = false;
    wxPoint2DDouble m_lastDragPos;
    FltScene m_preDragScene;

    // In-progress polygon vertices when using the Draw tool
    std::vector<wxPoint2DDouble> m_tempPoints;
    wxPoint2DDouble m_mousePos;

    // Resolves a game-internal asset path against the project's Edit directory.
    std::filesystem::path ResolvePath(const std::string& internalPath);
    // Renders a filter polygon, vertex handles, and non-overlapping ID label.
    void DrawCleanPolygon(wxGraphicsContext* gc, const std::vector<wxPoint2DDouble>& pts, const wxColour& color, int id, std::vector<wxPoint2DDouble>& drawnLabels, bool isSelected);

    wxPoint2DDouble SnapToGrid(wxPoint2DDouble pt);
    wxPoint2DDouble ScreenToWorld(const wxPoint& pt);
    int GenerateNextPolyId();
    int GenerateNextTrueId();
    wxColour GetBackgroundColorAt(wxPoint2DDouble worldPt);

    // Geometry hit-testing helpers
    bool PointInPolygon(wxPoint2DDouble pt, const std::vector<wxPoint2DDouble>& poly);
    std::pair<int, int> HitTestPath(float x, float y) const;

public:
    /// Initializes the FLT viewport and binds mouse, keyboard, and paint handlers.
    FltCanvas(wxWindow* parent);
    ~FltCanvas();

    /// Decodes a .flt file, loads matching room background and sibling .pth paths, and fits the camera.
    void LoadFltFile(const std::filesystem::path& filepath, const std::filesystem::path& originalPath, const std::filesystem::path& editRoot);
    /// Resets all filters, paths, backgrounds, selection, and camera state.
    void ClearCanvas();
    /// Fits and centers the room bounds within the viewport.
    void AutoFit();
    /// Overrides the auto-detected room background with a custom bitmap.
    void SetCustomBackground(const wxBitmap& bmp);
    /// Toggles a solid white background for inspecting dark filter outlines.
    void SetWhiteBackground(bool enable);
    bool IsWhiteBackground() const { return m_useWhiteBackground; }

    /// Filter polygon accessors and editor visibility/selection helpers.
    int GetFilterCount() const { return (int)m_filters.size(); }
    FltPolygon* GetFilter(int index) { return &m_filters[index]; }
    FltPolygon* GetFilterById(int id);
    void SetFilterVisibility(int id, bool visible);
    void SelectFilter(int id);

    /// Callbacks consumed by FltEditor to sync undo history, UI controls, eyedropper picks, and preview toggles.
    std::function<void(const FltScene&, const FltScene&, const std::string&)> cb_PushHistory;
    std::function<void()> cb_PathsChanged;
    std::function<void()> cb_SelectionChanged;
    std::function<void(wxColour)> cb_ColorPicked;
    std::function<void()> cb_ToggleDummyMode;
    std::function<void()> cb_ToggleShowPaths;

    /// Captures or restores the full filter scene for undo/redo commands.
    FltScene GetScene() const;
    void SetSceneDirect(const FltScene& scene);

    bool HasUnsavedChanges() const { return m_hasUnsavedChanges; }
    void MarkSaved() { m_hasUnsavedChanges = false; }

    /// Enables or disables interactive polygon editing.
    bool IsEditMode() const { return m_isEditMode; }
    void SetEditMode(bool enable);

    /// Sets the active editing tool (0 = Select/Move, 1 = Draw).
    int GetToolMode() const { return m_toolMode; }
    void SetToolMode(int mode);

    /// Enables or disables background color sampling mode (eyedropper).
    void SetEyedropperMode(bool enable);

    /// Toggles the live tinted dummy-character preview overlay.
    bool IsDummyModeEnabled() const { return m_dummyMode; }
    void SetDummyModeEnabled(bool enable);

    /// Selects which character sprite is rendered in Dummy Preview mode.
    void SetDummyCharacter(int index);

    /// Toggles visibility of the sibling room .pth walk paths overlay.
    bool IsShowPathsEnabled() const { return m_showPaths; }
    void SetShowPathsEnabled(bool enable) { m_showPaths = enable; Refresh(); }

    /// Controls grid overlay visibility, snap-to-grid, and grid spacing.
    bool IsGridShown() const { return m_showGrid; }
    void SetGridShown(bool show) { m_showGrid = show; Refresh(); }

    bool IsSnapEnabled() const { return m_snapGrid; }
    void SetSnapEnabled(bool snap) { m_snapGrid = snap; }

    int GetGridSize() const { return m_gridSize; }
    void SetGridSize(int size) { m_gridSize = size; Refresh(); }

    /// Deletes the currently selected vertex (or entire filter polygon if no vertex is active).
    void DeleteSelectedNode();
    int GetSelectedFilterId() const { return m_selectedPolyId; }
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
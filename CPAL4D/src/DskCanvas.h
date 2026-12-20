#pragma once

#include <wx/wx.h>
#include "DskDecoder.h"

/// Interactive 2D viewport for visualizing, moving, and resizing .dsk interface layout zones.
class DskCanvas : public wxPanel {
public:
    /// Initializes the DSK viewport and binds paint, mouse, and keyboard handlers.
    DskCanvas(wxWindow* parent);

    /// Loads a decoded DskScene and resets the viewport camera.
    void LoadDskScene(const DskScene& scene);
    /// Clears the loaded scene, selection, and camera state.
    void ClearCanvas();

    /// Toggles visibility for a specific zone index (0 = Top, 1 = Extended, 2 = Left, 3 = Right, 4 = Bottom).
    void SetZoneVisibility(int zoneIndex, bool isVisible);
    /// Toggles a solid white background for inspecting dark zone outlines.
    void SetWhiteBackground(bool isWhite);

    /// Enables or disables interactive zone editing.
    void SetEditMode(bool edit) { m_isEditMode = edit; Refresh(); }
    bool IsEditMode() const { return m_isEditMode; }

    /// Controls grid overlay visibility, snap-to-grid, and grid spacing.
    void SetGridShown(bool shown) { m_showGrid = shown; Refresh(); }
    bool IsGridShown() const { return m_showGrid; }

    void SetSnapEnabled(bool snap) { m_snapGrid = snap; }
    bool IsSnapEnabled() const { return m_snapGrid; }

    void SetGridSize(int size) { m_gridSize = size; Refresh(); }
    int GetGridSize() const { return m_gridSize; }

    /// Enables or disables free-transform resize handles on the selected zone.
    void SetFreeTransform(bool free) { m_freeTransform = free; Refresh(false); }
    bool IsFreeTransform() const { return m_freeTransform; }

    bool IsZoneVisible(int zoneIndex) const {
        if (zoneIndex >= 0 && zoneIndex < 5) return m_zoneVis[zoneIndex];
        return false;
    }

    /// Callback invoked when the user selects a zone on the canvas.
    std::function<void(int)> cb_ZoneSelected;
    /// Selects a zone by index and refreshes the viewport.
    void SetSelectedZone(int zone) { m_selectedZone = zone; Refresh(); }
    int GetSelectedZone() const { return m_selectedZone; }

    bool HasUnsavedChanges() const { return m_hasUnsavedChanges; }
    void MarkSaved() { m_hasUnsavedChanges = false; }

    /// Replaces the active DskScene directly (used by undo/redo) and marks the canvas dirty.
    void SetSceneDirect(const DskScene& scene) {
        m_scene = scene;
        m_hasUnsavedChanges = true;
        Refresh(false);
    }

    const DskScene& GetScene() const { return m_scene; }

    /// Callback invoked to push a completed drag or resize operation to global undo history.
    std::function<void(const DskScene& oldScene, const DskScene& newScene, const std::string& actionDesc)> cb_PushHistory;

private:
    // Event handlers
    void OnPaint(wxPaintEvent& event);
    void OnSize(wxSizeEvent& event);
    void OnCharHook(wxKeyEvent& event);
    void OnKeyDown(wxKeyEvent& event);
    void OnMouseWheel(wxMouseEvent& event);
    void OnMiddleDown(wxMouseEvent& event);
    void OnMiddleUp(wxMouseEvent& event);
    void OnMouseMotion(wxMouseEvent& event);
    void OnLeftDown(wxMouseEvent& event);
    void OnLeftUp(wxMouseEvent& event);

    // Renders a single labeled interface zone rectangle and optional resize handles.
    void DrawZone(wxGraphicsContext* gc, const wxRect2DDouble& rect, const wxString& label, const wxColour& color, float offsetX, float offsetY);
    // Returns a pointer to the zone rectangle for index 0..4, or nullptr if out of range.
    wxRect2DDouble* GetZoneByIndex(int index);
    // Hit-tests the 8 resize handles of rect at the given world coordinates.
    int GetHandleUnderMouse(float worldX, float worldY, const wxRect2DDouble& rect);

    // Scene data & per-zone visibility (0 = Top, 1 = Extended, 2 = Left, 3 = Right, 4 = Bottom)
    DskScene m_scene;
    bool m_isLoaded = false;
    bool m_zoneVis[5] = { true, true, true, true, true };
    bool m_bgWhite = false;

    // Camera zoom/pan state
    float m_zoom = 1.0f;
    float m_panX = 0.0f;
    float m_panY = 0.0f;
    bool m_isPanning = false;
    wxPoint m_lastMousePos;

    // Tool & editing state
    bool m_isEditMode = false;
    bool m_showGrid = false;
    bool m_snapGrid = false;
    bool m_freeTransform = false;
    int m_gridSize = 10;

    // Zone selection, drag, and free-transform handle state
    int m_selectedZone = -1;
    bool m_isDragging = false;
    bool m_isMoved = false;
    wxPoint2DDouble m_dragOffset;
    bool m_hasUnsavedChanges = false;

    int m_draggedHandle = -1;
    int m_hoveredHandle = -1;
    float m_origX1 = 0, m_origY1 = 0, m_origX2 = 0, m_origY2 = 0;
    float m_dragStartX = 0, m_dragStartY = 0;
    DskScene m_preDragScene;
};
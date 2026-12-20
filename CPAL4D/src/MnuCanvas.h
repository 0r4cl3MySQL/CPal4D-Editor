#pragma once

#include <wx/wx.h>
#include <wx/panel.h>
#include <functional>
#include "MnuDecoder.h"

/// Interactive 2D viewport for visualizing, drawing, moving, and free-transforming .mnu menu hitboxes over an 800x600 backdrop.
class MnuCanvas : public wxPanel {
public:
    /// Initializes the double-buffered MNU viewport and binds paint, mouse, and keyboard handlers.
    MnuCanvas(wxWindow* parent);

    /// Resets the loaded scene, background bitmap, selection, tool state, and camera.
    void ClearCanvas();
    /// Loads a decoded MnuScene and flags the viewport to auto-center on the next paint.
    void LoadMnuScene(const MnuScene& scene, const std::string& fileName);
    /// Sets the menu background image decoded from the linked .gfx file.
    void SetBackgroundImage(const wxImage& img);
    /// Replaces the active MnuScene directly (used by undo/redo and PropertyGrid edits) and marks dirty.
    void SetSceneDirect(const MnuScene& scene);

    /// Controls alignment grid visibility, spacing, and snap-to-grid.
    void SetGridShown(bool shown) { m_showGrid = shown; Refresh(); }
    bool IsGridShown() const { return m_showGrid; }

    void SetGridSize(int size) { m_gridSize = size; Refresh(); }
    int GetGridSize() const { return m_gridSize; }

    void SetSnapEnabled(bool snap) { m_snapGrid = snap; }
    bool IsSnapEnabled() const { return m_snapGrid; }

    /// Sets the active editing tool (0 = Select/Move, 1 = Draw New Hitbox).
    void SetToolMode(int mode) { m_toolMode = mode; }
    int GetToolMode() const { return m_toolMode; }

    int GetSelectedButtonId() const { return m_selectedButtonId; }
    /// Enables or disables 8-handle Free Transform resizing on the selected hitbox.
    bool IsFreeTransform() const { return m_freeTransform; }
    void SetFreeTransform(bool ft) { m_freeTransform = ft; Refresh(); }

    const MnuScene& GetScene() const { return m_scene; }
    bool HasUnsavedChanges() const { return m_hasUnsavedChanges; }
    void MarkSaved() { m_hasUnsavedChanges = false; }

    /// Toggles visibility for a specific button ID.
    void SetButtonVisibility(int id, bool visible);
    /// Deactivates and hides the currently selected hitbox.
    void DeleteSelectedButton();

    /// Camera state accessors and direct setter (used to preserve view across revert/reload).
    float GetCamX() const { return m_camX; }
    float GetCamY() const { return m_camY; }
    float GetZoom() const { return m_zoom; }
    void SetCamera(float cx, float cy, float z) {
        m_camX = cx; m_camY = cy; m_zoom = z;
        m_needsCentering = false;
        Refresh(false);
    }

    /// Callbacks consumed by MnuEditor to sync PropertyGrid, tools UI, shortcuts, and undo history.
    std::function<void()> cb_SelectionChanged;
    std::function<void()> cb_AddString;
    std::function<void()> cb_Save;
    std::function<void(const MnuScene& oldScene, const MnuScene& newScene, const std::string& actionDesc)> cb_PushHistory;

    /// Unlocks or locks interactive editing on the canvas.
    void SetEditMode(bool mode) {
        m_editMode = mode;
        if (!mode) { m_selectedButtonId = -1; m_freeTransform = false; }
        Refresh(false);
    }
    bool IsEditMode() const { return m_editMode; }

private:
    // Scene data & backdrop
    MnuScene m_scene;
    std::string m_fileName;
    bool m_isLoaded = false;
    bool m_needsCentering = false;
    wxBitmap m_bgBitmap;

    // Camera zoom/pan state
    float m_camX = 0.0f;
    float m_camY = 0.0f;
    float m_zoom = 1.0f;
    int m_lastMouseX = 0;
    int m_lastMouseY = 0;

    // Grid overlay & snap settings
    bool m_showGrid = false;
    int m_gridSize = 10;
    bool m_snapGrid = false;

    // Draw-tool state
    int m_toolMode = 0;
    bool m_isDrawing = false;
    float m_drawStartX = 0, m_drawStartY = 0;
    float m_drawEndX = 0, m_drawEndY = 0;

    // Selection & drag state
    int m_hoveredButtonId = -1;
    int m_selectedButtonId = -1;
    int m_draggedButtonId = -1;
    float m_dragStartX = 0;
    float m_dragStartY = 0;

    // Free Transform resize handle state
    bool m_freeTransform = false;
    int m_hoveredHandle = -1;
    int m_draggedHandle = -1;
    float m_origX1 = 0, m_origY1 = 0, m_origX2 = 0, m_origY2 = 0;

    bool m_hasUnsavedChanges = false;
    bool m_editMode = false;

    // Pre-drag snapshot for undo history
    MnuScene m_preDragScene;
    bool m_isDraggingOrResizing = false;
    std::string m_historyActionDesc;

    // Hit-tests the 8 Free Transform handles of btn at (worldX, worldY).
    int GetHandleUnderMouse(float worldX, float worldY, const MnuButton& btn);

    void OnPaint(wxPaintEvent& event);
    void OnMouseMotion(wxMouseEvent& event);
    void OnMouseWheel(wxMouseEvent& event);
    void OnMouseLeftDown(wxMouseEvent& event);
    void OnMouseLeftUp(wxMouseEvent& event);
    void OnCharHook(wxKeyEvent& event);
};
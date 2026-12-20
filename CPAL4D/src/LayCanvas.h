#pragma once

#include <wx/wx.h>
#include <filesystem>
#include <vector>
#include <functional>
#include <string>
#include "LayDecoder.h"
#include "SprDecoder.h"
#include "GfxDecoder.h"

/// Snapshot of the LAY scene and active selection used for undo/redo history.
struct LayCanvasState {
    LayScene scene;
    int selectedLayerIdx = -1;
};

/// Decoded room sprite from the sibling .spr/.gfx files rendered in the LAY parallax preview.
struct LayPreviewSprite {
    CpalSpriteDef def;
    wxBitmap bitmap;
    int width = 0;
    int height = 0;
    int offsetX = 0;
    int offsetY = 0;
};

/// Interactive 2D viewport for inspecting, editing, and camera-testing .lay parallax layers over room sprites.
class LayCanvas : public wxPanel {
private:
    // Scene data & dirty state
    LayScene m_scene;
    bool m_isLoaded = false;
    bool m_editMode = false;
    bool m_hasUnsavedChanges = false;
    std::string m_filename;
    std::filesystem::path m_currentFilePath;
    std::filesystem::path m_editRoot;

    // Active tool (0 = Select Layer, 1 = Create Layer) & camera test mode
    int m_toolMode = 0;
    bool m_cameraTestEnabled = false;

    // Sibling room sprites loaded from .spr + .gfx for visual parallax preview
    std::vector<LayPreviewSprite> m_roomSprites;
    int m_roomWidth = 800;
    int m_roomHeight = 600;
    bool m_showHiddenSprites = false;

    // Simulated camera scroll offset for testing parallax multipliers
    int m_testCamX = 0;
    int m_testCamY = 0;
    bool m_isDraggingTestCam = false;

    // Active layer & sprite highlight indices
    int m_selectedLayerIdx = -1;
    int m_highlightedSpriteIdx = -1;

    // Viewport camera zoom/pan state
    float m_zoom = 1.0f;
    float m_camX = 0.0f;
    float m_camY = 0.0f;
    int m_lastMouseX = 0;
    int m_lastMouseY = 0;

    // Alignment grid & snap-to-grid settings
    bool m_showGrid = false;
    bool m_snapToGrid = false;
    int m_gridSize = 20;

    // Loads and decodes all sprites from the room's sibling .spr file.
    void LoadRoomSprites(const std::filesystem::path& layPath, const std::filesystem::path& editRoot);

    void OnPaint(wxPaintEvent& event);
    void OnSize(wxSizeEvent& event);
    void OnMouseWheel(wxMouseEvent& event);
    void OnLeftDown(wxMouseEvent& event);
    void OnLeftUp(wxMouseEvent& event);
    void OnRightDown(wxMouseEvent& event);
    void OnMouseDrag(wxMouseEvent& event);
    void OnKeyDown(wxKeyEvent& event);
    void OnKeyUp(wxKeyEvent& event);

public:
    /// Initializes the LAY viewport and binds paint, mouse, and keyboard handlers.
    LayCanvas(wxWindow* parent);
    ~LayCanvas();

    /// Callbacks consumed by LayEditor to sync selection, layer edits, camera offset, and undo history.
    std::function< void() > cb_SelectionChanged;
    std::function< void() > cb_LayersChanged;
    std::function< void() > cb_CamOffsetChanged;
    std::function< void(const LayCanvasState&, const LayCanvasState&, const std::string&) > cb_PushHistory;

    /// Decodes a .lay file, loads its sibling room sprites, and fits the camera.
    void LoadLayFile(const std::filesystem::path& filepath, const std::filesystem::path& editRoot);
    /// Clears all layers, room sprites, selection, and camera state.
    void ClearCanvas();
    /// Fits and centers the room bounds within the viewport.
    void ZoomToFit();

    /// Finds the active layer for spriteZ using engine backward-scan rules (<= thresholdId).
    int FindMatchingLayerIndex(int spriteZ) const;
    /// Finds the layer whose thresholdId equals spriteZ exactly, or -1 if none exists.
    int FindExactLayerIndex(int spriteZ) const;
    /// Computes the truncated pixel parallax offset for spriteZ at camera scroll (camX, camY).
    void ComputeParallaxOffset(int spriteZ, int camX, int camY, int& outOffsetX, int& outOffsetY) const;
    const std::vector<LayPreviewSprite>& GetRoomSprites() const { return m_roomSprites; }

    /// Captures or restores a full canvas snapshot for undo/redo commands.
    LayCanvasState CaptureState() const;
    void RestoreState(const LayCanvasState& state);

    const LayScene& GetScene() const { return m_scene; }
    int GetRoomWidth() const { return m_roomWidth; }
    int GetRoomHeight() const { return m_roomHeight; }

    /// Enables or disables interactive layer editing.
    bool IsEditMode() const { return m_editMode; }
    void SetEditMode(bool enable);

    /// Sets the active tool mode (0 = Select Layer, 1 = Create Layer).
    int GetToolMode() const { return m_toolMode; }
    void SetToolMode(int mode);

    /// Enables or disables interactive left-drag parallax camera testing.
    bool IsCameraTestEnabled() const { return m_cameraTestEnabled; }
    void SetCameraTestEnabled(bool enable);

    bool HasUnsavedChanges() const { return m_hasUnsavedChanges; }
    void MarkSaved() { m_hasUnsavedChanges = false; Refresh(); }

    bool HasSelectedLayer() const { return m_selectedLayerIdx >= 0 && m_selectedLayerIdx < static_cast<int>(m_scene.layers.size()); }
    int GetSelectedLayerIndex() const { return m_selectedLayerIdx; }
    void SelectLayerByIndex(int index);

    int GetHighlightedSpriteIndex() const { return m_highlightedSpriteIdx; }
    void SetHighlightedSpriteIndex(int sprIdx);

    /// Layer modifiers that automatically record undo/redo history.
    void AddNewLayer(int preferredZ = -1);
    void DeleteSelectedLayer();
    void SetLayerVisibilityByIndex(int index, bool visible);
    void SetLayerThresholdByIndex(int index, int thresholdZ);
    void SetLayerScaleXByIndex(int index, float scaleX);
    void SetLayerScaleYByIndex(int index, float scaleY);

    /// Toggles rendering of stationary/hidden room sprites alongside active parallax layers.
    bool IsShowingHiddenSprites() const { return m_showHiddenSprites; }
    void SetShowHiddenSprites(bool show) { m_showHiddenSprites = show; Refresh(); }

    int GetTestCamX() const { return m_testCamX; }
    int GetTestCamY() const { return m_testCamY; }
    /// Updates the simulated camera scroll offset (snapped to grid when snap is enabled).
    void SetTestCamOffset(int camX, int camY);

    /// Controls alignment grid visibility, snap-to-grid, and grid spacing.
    bool IsGridShown() const { return m_showGrid; }
    void SetGridShown(bool show) { m_showGrid = show; Refresh(); }

    bool IsSnapEnabled() const { return m_snapToGrid; }
    void SetSnapEnabled(bool snap) { m_snapToGrid = snap; Refresh(); }

    int GetGridSize() const { return m_gridSize; }
    void SetGridSize(int size) { if (size >= 4) { m_gridSize = size; Refresh(); } }
};
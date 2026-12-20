#pragma once

#include <wx/wx.h>
#include <string>
#include <vector>
#include <filesystem>
#include <wx/bitmap.h>
#include <functional>
#include "SprDecoder.h"

/// Runtime sprite instance combining .spr manifest fields with its decoded .gfx bitmap and pixel offsets.
struct LoadedSprFrame {
    int id;          // Internal editor instance ID
    int sprId;       // Engine sprite ID written to .spr
    int vis;         // Raw visibility flag (0/1)
    int z;           // Z-depth / layer threshold

    wxBitmap bmp;
    int x;           // Pivot X coordinate
    int y;           // Pivot Y coordinate
    int offsetX;     // Frame X offset from .gfx metadata
    int offsetY;     // Frame Y offset from .gfx metadata

    int frameIndex;
    std::string gfxPath;
    bool isVisible = true;
};

/// Interactive 2D viewport for inspecting, selecting, dragging, and placing sprites from a .spr manifest.
class SprCanvas : public wxPanel {
private:
    std::vector<LoadedSprFrame> m_frames;
    bool m_isLoaded = false;
    bool m_hasUnsavedChanges = false;
    std::filesystem::path m_editRoot;

    // Camera zoom/pan state
    float m_zoom = 1.0f;
    float m_camX = 0;
    float m_camY = 0;
    int m_lastCamX = -1;
    int m_lastCamY = -1;
    bool m_needsAutoFit = false;
    int m_roomWidth = 800;
    int m_roomHeight = 600;

    // Edit mode, grid, and selection/drag state
    bool m_isEditMode = false;
    int m_toolMode = -1;
    bool m_showGrid = false;
    bool m_snapGrid = false;
    int m_gridSize = 10;

    int m_selectedSprId = -1;
    bool m_isDragging = false;
    wxPoint2DDouble m_lastDragPos;
    std::vector<LoadedSprFrame> m_preDragState;

    // Ghost preview state for Create Sprite mode (toolMode == 1)
    std::string m_addGfxPath;
    int m_addFrameIdx = 0;
    wxBitmap m_addBmp;
    int m_addOffsetX = 0;
    int m_addOffsetY = 0;
    wxPoint2DDouble m_mousePos;

    std::filesystem::path ResolvePath(const std::string& internalPath);
    wxPoint2DDouble ScreenToWorld(const wxPoint& pt);
    wxPoint2DDouble SnapToGrid(wxPoint2DDouble pt);

public:
    /// Initializes the SPR viewport and binds paint, mouse, and keyboard handlers.
    SprCanvas(wxWindow* parent);
    ~SprCanvas();

    /// Decodes a .spr manifest and all referenced .gfx frames, then fits the camera to the scene bounds.
    void LoadSprFile(const std::filesystem::path& filepath, const std::filesystem::path& editRoot);
    /// Clears all loaded sprites, selection, and camera state.
    void ClearCanvas();
    /// Fits and centers the scene bounds within the viewport.
    void AutoFit();

    int GetSpriteCount() const { return static_cast<int>(m_frames.size()); }
    LoadedSprFrame* GetSprite(int index) { return &m_frames[index]; }
    /// Returns a pointer to the sprite matching internal editor id, or nullptr if not found.
    LoadedSprFrame* GetSpriteById(int id);

    std::vector<LoadedSprFrame> GetFrames() const { return m_frames; }
    /// Replaces the sprite list directly (used by undo/redo and sidebar property edits).
    void SetFramesDirect(const std::vector<LoadedSprFrame>& frames);

    bool HasUnsavedChanges() const { return m_hasUnsavedChanges; }
    void MarkSaved() { m_hasUnsavedChanges = false; }
    bool IsEditMode() const { return m_isEditMode; }
    void SetEditMode(bool enable);
    int GetToolMode() const { return m_toolMode; }
    void SetToolMode(int mode);

    bool IsGridShown() const { return m_showGrid; }
    void SetGridShown(bool show) { m_showGrid = show; Refresh(); }
    bool IsSnapEnabled() const { return m_snapGrid; }
    void SetSnapEnabled(bool snap) { m_snapGrid = snap; }
    int GetGridSize() const { return m_gridSize; }
    void SetGridSize(int size) { m_gridSize = size; Refresh(); }

    int GetSelectedSpriteId() const { return m_selectedSprId; }
    bool HasSelectedNode() const { return m_selectedSprId != -1; }
    void SelectSprite(int id);
    void SetSpriteVisibility(int id, bool visible);
    /// Deletes the currently selected sprite and pushes an undo command.
    void DeleteSelectedNode();

    /// Sets the semi-transparent ghost preview used when placing a new sprite (toolMode == 1).
    void SetAddPreview(const std::string& gfxPath, int frameIdx, const wxImage& img, int ox, int oy);

    /// Callbacks consumed by SprEditor for undo history, selection sync, and right-click add cancellation.
    std::function<void(const std::vector<LoadedSprFrame>&, const std::vector<LoadedSprFrame>&, const std::string&)> cb_PushHistory;
    std::function<void()> cb_SelectionChanged;
    std::function<void()> cb_CancelAddMode;

private:
    void OnPaint(wxPaintEvent& event);
    void OnSize(wxSizeEvent& event);
    void OnMouseWheel(wxMouseEvent& event);
    void OnMouseLeftDown(wxMouseEvent& event);
    void OnMouseLeftUp(wxMouseEvent& event);
    void OnMouseMove(wxMouseEvent& event);
    void OnMouseRightDown(wxMouseEvent& event);
    void OnKeyDown(wxKeyEvent& event);
    void OnKeyUp(wxKeyEvent& event);
};
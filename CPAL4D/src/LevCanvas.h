#pragma once

#include <wx/wx.h>
#include <vector>
#include <map>
#include <string>
#include <functional>
#include "LevDecoder.h"

/// Interactive 2D tile-map viewport for inspecting and editing Flappy .lev mazes, walls, and entities.
class LevCanvas : public wxPanel {
public:
    /// Initializes the double-buffered LEV canvas and binds paint, camera, and mouse handlers.
    LevCanvas(wxWindow* parent);

    /// Loads a decoded LevScene along with its wall, background, and entity sprite bitmaps.
    void LoadLevScene(
        const LevScene& scene,
        const std::vector<wxImage>& walls,
        const std::vector<wxImage>& backgrounds,
        const std::map<std::string, std::vector<wxImage>>& extraGfx
    );

    /// Resets the loaded scene, cached bitmaps, selection, and camera state.
    void ClearCanvas();
    LevScene& GetSceneMutable() { return m_scene; }
    const LevScene& GetScene() const { return m_scene; }
    /// Rebuilds the raw binary buffer and logical maze cache bitmap, then repaints.
    void RebuildAndRefresh();

    /// Computes an entity's or wall's tile footprint (in grid cells) from its decoded sprite dimensions.
    void GetEntityTileFootprint(uint8_t id, int& outW, int& outH) const;

    /// Enables or disables interactive map editing.
    void SetEditMode(bool enable) { m_isEditMode = enable; Refresh(false); }
    bool IsEditMode() const { return m_isEditMode; }

    /// Sets the active editing tool (0=Select, 1=Brush, 2=Erase, 3=Fill, 4=Rect, 5=Eyedropper, 6=PlaceEntity).
    void SetToolMode(int mode) { m_toolMode = mode; Refresh(false); }
    int GetToolMode() const { return m_toolMode; }

    /// Sets the brush dimensions in grid cells (minimum 1x1).
    void SetBrushSize(int w, int h) { m_brushW = std::max(1, w); m_brushH = std::max(1, h); Refresh(false); }
    void SetGridShown(bool show) { m_showGrid = show; Refresh(false); }
    bool IsGridShown() const { return m_showGrid; }
    void SetSnapEnabled(bool snap) { m_snapToGrid = snap; Refresh(false); }
    bool IsSnapEnabled() const { return m_snapToGrid; }

    /// Visibility toggles for the room background and entity sprites.
    void SetShowBackground(bool show) { m_showBackground = show; Refresh(false); }
    bool GetShowBackground() const { return m_showBackground; }
    void SetShowEntities(bool show) { m_showEntities = show; Refresh(false); }
    bool GetShowEntities() const { return m_showEntities; }

    void SetSelectedEntityIndex(int idx) { m_selectedEntityIdx = idx; Refresh(false); }
    int GetSelectedEntityIndex() const { return m_selectedEntityIdx; }
    wxPoint GetRectStart() const { return m_rectStart; }

    /// Callbacks consumed by LevEditor to handle grid clicks/drags and stroke completion.
    std::function<void(int gX, int gY, bool isRightClick, bool isDrag)> cb_OnCanvasAction;
    std::function<void(int gX, int gY)> cb_OnCanvasMouseUp;

    // Grid configuration accessors
    int GetGridWidth() const { return m_gridW; }
    int GetGridHeight() const { return m_gridH; }
    int GetDataOffset() const { return m_dataOffset; }
    int GetTileSize() const { return m_tileSize; }
    float GetGridOffsetX() const { return m_gridOffsetX; }
    float GetGridOffsetY() const { return m_gridOffsetY; }
    int GetBackgroundIndex() const { return m_bgIndex; }
    size_t GetBackgroundCount() const { return m_backgrounds.size(); }

    // Entity parsing configuration accessors
    int GetEntityStride() const { return m_entStride; }
    int GetEntityIdOffset() const { return m_entIdOffset; }
    int GetEntityXOffset() const { return m_entXOffset; }
    int GetEntityYOffset() const { return m_entYOffset; }

    /// Player spawn coordinates (1-based grid position, default 1,1).
    int GetPlayerStartX() const { return m_playerStartX; }
    int GetPlayerStartY() const { return m_playerStartY; }
    void SetPlayerStartX(int x) { m_playerStartX = std::clamp(x, 1, m_gridW); Refresh(false); }
    void SetPlayerStartY(int y) { m_playerStartY = std::clamp(y, 1, m_gridH); Refresh(false); }

    /// Visibility toggles for the logical wall (orange) and walkable path (green) overlays.
    bool GetShowLogicalWalls() const { return m_showLogicalWalls; }
    bool GetShowLogicalPaths() const { return m_showLogicalPaths; }
    void SetShowLogicalWalls(bool show) { m_showLogicalWalls = show; BuildMazeCache(); Refresh(false); }
    void SetShowLogicalPaths(bool show) { m_showLogicalPaths = show; BuildMazeCache(); Refresh(false); }

    /// Grid layout and debug tuning setters (rebuilds the cached maze bitmap).
    void SetGridWidth(int w) { m_gridW = w; BuildMazeCache(); Refresh(false); }
    void SetGridHeight(int h) { m_gridH = h; BuildMazeCache(); Refresh(false); }
    void SetDataOffset(int o) { m_dataOffset = o; BuildMazeCache(); Refresh(false); }
    void SetTileSize(int s) { m_tileSize = s; BuildMazeCache(); Refresh(false); }

    void SetEntityStride(int s) { m_entStride = s; BuildMazeCache(); Refresh(false); }
    void SetEntityIdOffset(int off) { m_entIdOffset = off; BuildMazeCache(); Refresh(false); }
    void SetEntityXOffset(int x) { m_entXOffset = x; BuildMazeCache(); Refresh(false); }
    void SetEntityYOffset(int y) { m_entYOffset = y; BuildMazeCache(); Refresh(false); }

    void SetGridOffsetX(float x) { m_gridOffsetX = x; Refresh(false); }
    void SetGridOffsetY(float y) { m_gridOffsetY = y; Refresh(false); }
    void SetBackgroundIndex(int i) { m_bgIndex = i; Refresh(false); }

private:
    // Scene data & cached bitmaps
    LevScene m_scene;
    std::vector<wxBitmap> m_walls;
    std::vector<wxBitmap> m_backgrounds;
    std::map<std::string, std::vector<wxBitmap>> m_extraGfx;
    wxBitmap m_cachedMaze;

    // Pre-renders the logical wall/path grid overlay into m_cachedMaze.
    void BuildMazeCache();
    // Converts screen pixel coordinates into 0-based grid cell coordinates.
    void ScreenToGrid(int sx, int sy, int& outX, int& outY) const;

    // Grid dimensions & entity offset parameters
    int m_gridW = 38;
    int m_gridH = 20;
    int m_dataOffset = 6;
    int m_tileSize = 16;
    int m_bgIndex = 0;

    int m_entStride = 3;
    int m_entIdOffset = 1;
    int m_entXOffset = -1;
    int m_entYOffset = -1;

    // Camera zoom/pan & grid alignment offsets
    float m_gridOffsetX = 0.0f;
    float m_gridOffsetY = -20.0f;
    float m_zoom = 1.0f;
    float m_camX = 0.0f;
    float m_camY = 0.0f;

    int m_playerStartX = 1;
    int m_playerStartY = 1;

    // Display flags
    bool m_showBackground = true;
    bool m_showLogicalWalls = true;
    bool m_showLogicalPaths = true;
    bool m_showEntities = true;

    // Interactive editing state
    bool m_isEditMode = false;
    bool m_isDraggingEdit = false;
    bool m_showGrid = true;
    bool m_snapToGrid = true;
    int m_toolMode = 0; // 0=Select, 1=Brush, 2=Erase, 3=Fill, 4=Rect, 5=Eyedropper, 6=PlaceEntity
    int m_brushW = 1, m_brushH = 1;
    int m_selectedEntityIdx = -1;
    wxPoint m_hoverCell = wxPoint(-1, -1);
    wxPoint m_rectStart = wxPoint(-1, -1);
    int m_lastX = -1, m_lastY = -1;

    void OnPaint(wxPaintEvent& event);
    void OnSize(wxSizeEvent& event);
    void OnMouseWheel(wxMouseEvent& event);
    void OnMouseDrag(wxMouseEvent& event);
    void OnMouseLeftDown(wxMouseEvent& event);
    void OnMouseLeftUp(wxMouseEvent& event);
    void OnMouseRightDown(wxMouseEvent& event);
};
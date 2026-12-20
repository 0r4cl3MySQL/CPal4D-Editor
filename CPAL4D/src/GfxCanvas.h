#pragma once

#include <wx/wx.h>
#include <functional>
#include "IGfxTool.h"
#include <memory>
#include <vector>

/// Single composited raster layer within a GFX frame.
struct GfxLayer {
    wxString name;
    wxImage image;
    wxBitmap bitmap;
    bool isVisible = true;
    bool isLocked = false;
    int x = 0; // Local X offset within the frame
    int y = 0; // Local Y offset within the frame
};

/// Interactive multi-layer raster canvas for inspecting and editing .gfx sprite frames with pluggable drawing, selection, and transform tools.
class GfxCanvas : public wxPanel {
private:
    // Composited layer stack & active frame dimensions
    std::vector<GfxLayer> m_layers;
    int m_activeLayerIdx = 0;
    int m_frameWidth = 0;
    int m_frameHeight = 0;
    bool m_isLoaded = false;

    // Sprite pivot offsets (OffsetX / OffsetY)
    int m_offsetX = 0;
    int m_offsetY = 0;

    // Camera zoom/pan state
    float m_zoom = 1.0f;
    float m_camX = 0.0f;
    float m_camY = 0.0f;
    bool m_needsAutoFit = false;

    // Mouse tracking & hovered pixel coordinates
    int m_mouseScreenX = -1;
    int m_mouseScreenY = -1;
    int m_hoverPixelX = -1;
    int m_hoverPixelY = -1;

    // Viewport display overlays
    bool m_showRulers = true;
    bool m_showChecker = true;
    bool m_showPivot = true;
    bool m_showPixelGrid = false;

    // Alignment grid & snap-to-grid settings
    bool m_showGrid = false;
    bool m_snapToGrid = false;
    int m_gridSize = 10;

    bool m_highQualityZoom = false;

    // Cached tool instances indexed by tool mode (0..9)
    std::unique_ptr<IGfxTool> m_toolCache[10];
    IGfxTool* m_currentTool = nullptr;

    static constexpr int RULER_THICKNESS = 24;

    // Renders top and left pixel rulers with live cursor tick indicators.
    void DrawRulers(wxDC& dc, const wxSize& size);

public:
    /// Initializes the double-buffered GFX canvas, tool cache, and input/paint handlers.
    GfxCanvas(wxWindow* parent);
    ~GfxCanvas();

    /// Replaces the displayed layer stack, active layer index, and logical frame dimensions.
    void SetLayers(const std::vector<GfxLayer>& layers, int activeIdx, int width, int height);
    void SetActiveLayer(int idx) { m_activeLayerIdx = idx; Refresh(false); }
    int GetActiveLayer() const { return m_activeLayerIdx; }

    /// Clears all layers, active tool state, and resets camera state.
    void ClearCanvas();
    /// Fits and centers the frame within the viewport area inside the rulers.
    void AutoFit();
    /// Resets zoom to 100% (1:1 pixels) and centers the frame.
    void ZoomTo100();

    int GetOffsetX() const { return m_offsetX; }
    int GetOffsetY() const { return m_offsetY; }

    /// Updates sprite pivot offsets and notifies listeners via cb_OffsetChanged.
    void SetFrameOffsets(int ox, int oy) {
        m_offsetX = ox;
        m_offsetY = oy;
        Refresh(false);
        if (cb_OffsetChanged) cb_OffsetChanged(ox, oy);
    }

    /// Viewport overlay toggles (rulers, transparency checkerboard, pivot crosshair, pixel grid).
    bool IsRulersShown() const { return m_showRulers; }
    void SetShowRulers(bool show) { m_showRulers = show; Refresh(); }

    bool IsCheckerShown() const { return m_showChecker; }
    void SetShowChecker(bool show) { m_showChecker = show; Refresh(); }

    bool IsPivotShown() const { return m_showPivot; }
    void SetShowPivot(bool show) { m_showPivot = show; Refresh(); }

    bool IsPixelGridShown() const { return m_showPixelGrid; }
    void SetShowPixelGrid(bool show) { m_showPixelGrid = show; Refresh(); }

    /// Alignment grid and snap-to-grid controls.
    bool IsGridShown() const { return m_showGrid; }
    void SetShowGrid(bool show) { m_showGrid = show; Refresh(); }
    bool IsSnapEnabled() const { return m_snapToGrid; }
    void SetSnapToGrid(bool snap) { m_snapToGrid = snap; }
    int GetGridSize() const { return m_gridSize; }
    void SetGridSize(int size) { m_gridSize = size > 0 ? size : 1; Refresh(); }

    bool m_isEditMode = false;
    int m_toolMode = -1; // 0=Select, 1=Marquee, 2=Wand, 3=Brush, 4=Eraser, 5=Healing, 6=Clone, 7=Eyedrop, 8=Fill, 9=FreeTransform

    /// Toggles smooth interpolation vs. nearest-neighbor crisp pixel zoom.
    bool IsHighQualityZoom() const { return m_highQualityZoom; }
    void SetHighQualityZoom(bool hq) { m_highQualityZoom = hq; Refresh(); }

    /// Enables or disables interactive raster editing.
    bool IsEditMode() const { return m_isEditMode; }
    void SetEditMode(bool enable);

    /// Switches the active raster tool (0..9) and notifies listeners.
    int GetToolMode() const { return m_toolMode; }
    void SetToolMode(int mode);

    float GetZoom() const { return m_zoom; }
    void OnMouseUp(wxMouseEvent& e);

    /// Callbacks consumed by GfxEditor to sync offsets, layer moves, tool switches, and undo history.
    std::function<void(int, int)> cb_OffsetChanged;
    std::function<void(int, int, int, int)> cb_OffsetCommit;
    std::function<void(int, int)> cb_LayerMoveCommit;
    std::function<void(int)> cb_ActiveLayerSelectedFromCanvas;
    std::function<void(int)> cb_ToolModeChanged;

    // Live drag delta applied to the active layer while moving
    int m_layerDragX = 0;
    int m_layerDragY = 0;
    void SetLayerDragOffset(int dx, int dy) { m_layerDragX = dx; m_layerDragY = dy; Refresh(false); }

    float GetCamX() const { return m_camX; }
    float GetCamY() const { return m_camY; }

    void SetCamX(float x) { m_camX = x; }
    void SetCamY(float y) { m_camY = y; }

    /// Returns the top-most visible non-transparent layer index at (worldX, worldY), or -1.
    int GetHitLayer(int worldX, int worldY) const;
    bool IsLayerLocked(int idx) const;

    const GfxLayer* GetLayer(int idx) const { return (idx >= 0 && idx < m_layers.size()) ? &m_layers[idx] : nullptr; }

    int GetFrameWidth() const { return m_frameWidth; }
    int GetFrameHeight() const { return m_frameHeight; }

    /// Callback invoked when a raster tool commits a modified layer image/bitmap.
    std::function<void(wxImage, wxBitmap, int, int, wxString)> cb_LayerReplace;

    /// Commits or cancels the currently active interactive tool (e.g. Free Transform).
    void CommitActiveTool() { if (m_currentTool) m_currentTool->OnCommit(this); }
    void CancelActiveTool() { if (m_currentTool) m_currentTool->OnCancel(this); }

    /// Free Transform preview and undo-recording callbacks (scaleX, scaleY, rot, skewX, skewY, ox, oy).
    std::function<void(double, double, double, double, double, int, int)> cb_TransformPreviewChanged;
    std::function<void(wxString, double, double, double, double, double, int, int, double, double, double, double, double, int, int)> cb_TransformStateRecord;

    /// Updates the active Free Transform tool parameters from the sidebar controls.
    void UpdateTransformPreview(double scaleX, double scaleY, double rot, double skewX, double skewY, int ox, int oy);

    /// Rectangular/elliptical Marquee selection callbacks and controls.
    std::function<void(bool, wxRect, bool, wxRect, int)> cb_SelectionChanged;
    void UpdateMarqueeMode(int mode);
    void ForceSelection(const wxRect& rect, int mode);

    /// Magic Wand selection parameters, callback, and mask restoration helper.
    int m_wandTolerance = 30;
    bool m_wandContiguous = true;
    void SetWandTolerance(int tol);
    void SetWandContiguous(bool contig);
    std::function<void(bool, wxImage, wxRect, wxBitmap, bool, wxImage, wxRect, wxBitmap)> cb_WandSelectionChanged;
    void ForceWandSelection(const wxImage& mask, const wxRect& bounds, const wxBitmap& overlay);

    /// Returns true if layer-local pixel (lx, ly) lies inside the active Marquee or Magic Wand selection.
    bool IsPixelSelected(int lx, int ly) const;
    /// Applies the active selection region as a clipping mask on gc relative to (layerX, layerY).
    void ApplySelectionClip(wxGraphicsContext* gc, int layerX, int layerY) const;

    /// Clears any active Marquee or Magic Wand selection.
    void ClearSelection();
    /// Extracts the selected pixels from the active layer into outImg with their top-left coordinates.
    bool ExtractSelection(wxImage& outImg, int& outX, int& outY) const;
    /// Clears pixels inside the active selection on the active layer and commits via replaceCb.
    bool DeleteSelectionPixels(std::function<void(wxImage, wxBitmap, int, int, wxString)> replaceCb);

    // Active raster tool settings (Brush, Eraser, Healing, Eyedropper, Flood Fill)
    int m_brushType = 0;
    int m_brushSize = 5;
    int m_brushHardness = 100;
    int m_brushOpacity = 100;
    int m_healType = 0;
    int m_eyedropperMatrix = 0;
    int m_floodTolerance = 0;
    bool m_floodContiguous = true;
    wxColour m_primaryColor = wxColour(255, 255, 255);

    /// Tool parameter setters synced from the GFX tools sidebar.
    void SetBrushType(int type);
    void SetBrushSize(int size);
    void SetBrushHardness(int hardness);
    void SetBrushOpacity(int opacity);
    void SetHealType(int type);
    void SetEyedropperMatrix(int matrix);
    void SetFloodTolerance(int tol);
    void SetFloodContiguous(bool contig);
    void SetPrimaryColor(wxColour c);

    wxColour GetPrimaryColor() const { return m_primaryColor; }

    /// Callbacks invoked when brush settings or primary color change from canvas shortcuts/eyedropper.
    std::function<void(int, int, int)> cb_BrushSettingsChanged;
    std::function<void(wxColour)> cb_PrimaryColorChanged;

    bool IsSpaceDown() const { return wxGetKeyState(WXK_SPACE); }

private:
    void OnPaint(wxPaintEvent& event);
    void OnSize(wxSizeEvent& event);
    void OnMouseWheel(wxMouseEvent& event);
    void OnMouseDrag(wxMouseEvent& event);
    void OnMouseLeave(wxMouseEvent& event);
    void OnKeyDown(wxKeyEvent& event);
};
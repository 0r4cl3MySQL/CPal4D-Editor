#pragma once

#include "IGfxTool.h"
#include <wx/graphics.h>
#include <wx/image.h>

/// Clone stamp tool that samples a source anchor via Alt+Click and paints offset copies onto the active layer.
class GfxToolCloneStamp : public IGfxTool {
private:
    int m_type = 0;
    int m_size = 5;
    int m_hardness = 100;
    int m_opacity = 100;

    bool m_isDrawing = false;
    bool m_isResizing = false;

    // Clone source anchor and cached layer snapshot
    bool m_hasSource = false;
    double m_sourceX = 0;
    double m_sourceY = 0;
    double m_deltaX = 0;
    double m_deltaY = 0;
    wxImage m_sourceImgCache;
    wxImage m_alphaMask;

    double m_lastX = 0;
    double m_lastY = 0;
    double m_cursorX = 0;
    double m_cursorY = 0;

    bool m_hasLastPoint = false;
    double m_lastClickX = 0;
    double m_lastClickY = 0;

    double m_strokeStartX = 0;
    double m_strokeStartY = 0;
    bool m_wasShiftDownOnDown = false;

    float m_exactSize = 0;
    float m_exactHardness = 0;
    int m_lastMouseX = 0;
    int m_lastMouseY = 0;

    wxBitmap m_strokeBitmap;
    int m_layerX = 0;
    int m_layerY = 0;
    int m_layerW = 0;
    int m_layerH = 0;
    wxRect m_strokeDirtyRect;

    void UpdateAlphaMask();
    void DrawStamp(wxGraphicsContext* gc, double x, double y);
    void CommitStroke(GfxCanvas* canvas);

public:
    void OnActivate(GfxCanvas* canvas) override;
    void OnDeactivate(GfxCanvas* canvas) override;

    void OnMouseDown(wxMouseEvent& e, GfxCanvas* canvas) override;
    void OnMouseMove(wxMouseEvent& e, GfxCanvas* canvas) override;
    void OnMouseUp(wxMouseEvent& e, GfxCanvas* canvas) override;
    void OnDrawOverlay(wxGraphicsContext* gc, GfxCanvas* canvas) override;

    void SetBrushType(int type) { m_type = type; }
    void SetBrushSize(int size) { m_size = size; }
    void SetBrushHardness(int hardness) { m_hardness = hardness; }
    void SetBrushOpacity(int opacity) { m_opacity = opacity; }
};
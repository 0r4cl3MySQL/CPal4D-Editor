#pragma once

#include "IGfxTool.h"
#include <wx/graphics.h>
#include <wx/image.h>

/// Color sampler tool supporting 1x1, 3x3, and 5x5 pixel averaging with a live comparison ring overlay.
class GfxToolEyeDropper : public IGfxTool {
private:
    int m_matrixMode = 0; // 0 = 1x1, 1 = 3x3, 2 = 5x5
    bool m_isSampling = false;

    wxColour m_sampledColor;
    wxColour m_previousColor;

    double m_cursorX = 0;
    double m_cursorY = 0;

    void SampleColor(wxMouseEvent& e, GfxCanvas* canvas);

public:
    void OnActivate(GfxCanvas* canvas) override;
    void OnDeactivate(GfxCanvas* canvas) override;

    void OnMouseDown(wxMouseEvent& e, GfxCanvas* canvas) override;
    void OnMouseMove(wxMouseEvent& e, GfxCanvas* canvas) override;
    void OnMouseUp(wxMouseEvent& e, GfxCanvas* canvas) override;
    void OnDrawOverlay(wxGraphicsContext* gc, GfxCanvas* canvas) override;

    void SetMatrixMode(int mode) { m_matrixMode = mode; }
};
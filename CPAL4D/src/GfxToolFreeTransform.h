#pragma once

#include "IGfxTool.h"
#include <wx/graphics.h>

/// Interactive scale, rotate, skew, and translate cage tool for transforming the active layer or selection.
class GfxToolFreeTransform : public IGfxTool {
private:
    bool m_isDragging = false;
    int m_dragStartX = 0;
    int m_dragStartY = 0;

    double m_scaleX = 1.0;
    double m_scaleY = 1.0;
    double m_rotationAngle = 0.0;
    double m_skewX = 0.0;
    double m_skewY = 0.0;
    int m_offsetX = 0;
    int m_offsetY = 0;

    double m_initScaleX = 1.0;
    double m_initScaleY = 1.0;
    double m_initRot = 0.0;
    double m_initSkewX = 0.0;
    double m_initSkewY = 0.0;
    int m_initOffsetX = 0;
    int m_initOffsetY = 0;

    wxRect m_srcRect;
    bool m_isValid = false;

    enum DragMode { NONE, MOVE, SCALE_TL, SCALE_TR, SCALE_BL, SCALE_BR, SCALE_T, SCALE_B, SCALE_L, SCALE_R, ROTATE };
    DragMode m_currentMode = NONE;

    void GetTransformCorners(GfxCanvas* canvas, wxPoint2DDouble outCorners[4]) const;
    DragMode HitTestHandles(int mouseX, int mouseY, GfxCanvas* canvas) const;

public:
    void OnActivate(GfxCanvas* canvas) override;
    void OnDeactivate(GfxCanvas* canvas) override;

    void OnMouseDown(wxMouseEvent& e, GfxCanvas* canvas) override;
    void OnMouseMove(wxMouseEvent& e, GfxCanvas* canvas) override;
    void OnMouseUp(wxMouseEvent& e, GfxCanvas* canvas) override;
    void OnDrawOverlay(wxGraphicsContext* gc, GfxCanvas* canvas) override;

    void OnCommit(GfxCanvas* canvas) override;
    void OnCancel(GfxCanvas* canvas) override;

    void UpdateState(double sx, double sy, double rot, double skewX, double skewY, int ox, int oy) {
        m_scaleX = sx; m_scaleY = sy; m_rotationAngle = rot; m_skewX = skewX; m_skewY = skewY; m_offsetX = ox; m_offsetY = oy;
    }
};
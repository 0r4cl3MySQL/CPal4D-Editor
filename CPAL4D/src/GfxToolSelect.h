#pragma once

#include "IGfxTool.h"

/// Layer move/nudge tool for dragging the active GFX layer (with Alt-drag duplication support).
class GfxToolSelect : public IGfxTool {
private:
    bool m_isDragging = false;
    bool m_isAltDown = false;
    int m_dragStartX = 0;
    int m_dragStartY = 0;
    int m_initialOffsetX = 0;
    int m_initialOffsetY = 0;

public:
    void OnMouseDown(wxMouseEvent& e, GfxCanvas* canvas) override;
    void OnMouseMove(wxMouseEvent& e, GfxCanvas* canvas) override;
    void OnMouseUp(wxMouseEvent& e, GfxCanvas* canvas) override;
};
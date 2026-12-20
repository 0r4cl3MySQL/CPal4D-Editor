#pragma once

#include "IGfxTool.h"
#include <wx/graphics.h>
#include <wx/event.h>
#include <wx/timer.h>

/// Rectangular and elliptical selection tool with animated marching-ants overlay.
class GfxToolMarquee : public wxEvtHandler, public IGfxTool {
private:
    bool m_isDragging = false;
    int m_startX = 0;
    int m_startY = 0;
    int m_endX = 0;
    int m_endY = 0;

    int m_selectionMode = 0; // 0 = Rectangle, 1 = Ellipse
    bool m_hasSelection = false;
    wxRect m_selectionRect;

    // Marching-ants animation timer
    wxTimer m_antsTimer;
    int m_antPhase = 0;
    GfxCanvas* m_canvas = nullptr;

    bool m_oldHasSelection = false;
    wxRect m_oldSelectionRect;

public:
    GfxToolMarquee();
    ~GfxToolMarquee();

    void OnActivate(GfxCanvas* canvas) override;
    void OnDeactivate(GfxCanvas* canvas) override;

    void OnMouseDown(wxMouseEvent& e, GfxCanvas* canvas) override;
    void OnMouseMove(wxMouseEvent& e, GfxCanvas* canvas) override;
    void OnMouseUp(wxMouseEvent& e, GfxCanvas* canvas) override;
    void OnDrawOverlay(wxGraphicsContext* gc, GfxCanvas* canvas) override;

    void SetSelectionMode(int mode) { m_selectionMode = mode; }
    int GetSelectionMode() const { return m_selectionMode; }
    bool HasSelection() const { return m_hasSelection; }
    wxRect GetSelectionRect() const { return m_selectionRect; }

    void ForceSelection(const wxRect& rect) {
        m_selectionRect = rect;
        m_hasSelection = !rect.IsEmpty();
    }

    void ClearSelection() {
        m_hasSelection = false;
        m_selectionRect = wxRect();
    }
};
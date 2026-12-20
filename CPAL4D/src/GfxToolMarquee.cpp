#include "GfxToolMarquee.h"
#include "GfxCanvas.h"
#include <cmath>

GfxToolMarquee::GfxToolMarquee() {
    m_antsTimer.Bind(wxEVT_TIMER, [this](wxTimerEvent&) {
        if ((m_hasSelection || m_isDragging) && m_canvas) {
            m_antPhase = (m_antPhase + 1) % 2;
            m_canvas->Refresh(false);
        }
        });
}

GfxToolMarquee::~GfxToolMarquee() {
    m_antsTimer.Stop();
}

void GfxToolMarquee::OnActivate(GfxCanvas* canvas) {
    m_hasSelection = false;
    m_isDragging = false;
    m_canvas = canvas;

    if (canvas) {
        int activeIdx = canvas->GetActiveLayer();
        if (canvas->IsLayerLocked(activeIdx)) {
            wxMessageBox(L"Vybraná vrstva je uzamčena, nástroj nelze použít!", L"Uzamčená vrstva", wxICON_WARNING);
            canvas->SetToolMode(0);
            return;
        }

        m_antsTimer.Start(150);
        canvas->Refresh(false);
    }
}

void GfxToolMarquee::OnDeactivate(GfxCanvas* canvas) {
    m_isDragging = false;
    m_canvas = nullptr;
    if (canvas) {
        canvas->SetCursor(wxNullCursor);
        canvas->Refresh(false);
    }
}

void GfxToolMarquee::OnMouseDown(wxMouseEvent& e, GfxCanvas* canvas) {
    if (!canvas) return;
    if (e.LeftDown()) {
        m_oldHasSelection = m_hasSelection;
        m_oldSelectionRect = m_selectionRect;

        m_isDragging = true;
        double worldX = (e.GetX() / canvas->GetZoom()) - canvas->GetCamX();
        double worldY = (e.GetY() / canvas->GetZoom()) - canvas->GetCamY();

        m_startX = static_cast<int>(std::round(worldX));
        m_startY = static_cast<int>(std::round(worldY));
        m_endX = m_startX;
        m_endY = m_startY;
        m_hasSelection = false;
    }
}

void GfxToolMarquee::OnMouseMove(wxMouseEvent& e, GfxCanvas* canvas) {
    if (!canvas) return;
    canvas->SetCursor(wxCursor(wxCURSOR_CROSS));

    if (m_isDragging && e.LeftIsDown()) {
        double worldX = (e.GetX() / canvas->GetZoom()) - canvas->GetCamX();
        double worldY = (e.GetY() / canvas->GetZoom()) - canvas->GetCamY();

        int endX = static_cast<int>(std::round(worldX));
        int endY = static_cast<int>(std::round(worldY));

        // Shift constrains selection to a 1:1 square or circle
        if (e.ShiftDown()) {
            int dx = endX - m_startX;
            int dy = endY - m_startY;
            int size = std::max(std::abs(dx), std::abs(dy));
            endX = m_startX + (dx < 0 ? -size : size);
            endY = m_startY + (dy < 0 ? -size : size);
        }

        m_endX = endX;
        m_endY = endY;

        int x = std::min(m_startX, m_endX);
        int y = std::min(m_startY, m_endY);
        int w = std::abs(m_endX - m_startX);
        int h = std::abs(m_endY - m_startY);

        m_selectionRect = wxRect(x, y, w, h);
        m_hasSelection = (w > 0 && h > 0);
        canvas->Refresh(false);
    }
}

void GfxToolMarquee::OnMouseUp(wxMouseEvent& e, GfxCanvas* canvas) {
    if (m_isDragging) {
        m_isDragging = false;

        if ((m_hasSelection || m_oldHasSelection) && canvas && canvas->cb_SelectionChanged) {
            canvas->cb_SelectionChanged(m_oldHasSelection, m_oldSelectionRect, m_hasSelection, m_selectionRect, m_selectionMode);
        }
    }
}

void GfxToolMarquee::OnDrawOverlay(wxGraphicsContext* gc, GfxCanvas* canvas) {
    if ((!m_hasSelection && !m_isDragging) || !canvas) return;

    wxRect rectToDraw = m_hasSelection
        ? m_selectionRect
        : wxRect(std::min(m_startX, m_endX), std::min(m_startY, m_endY), std::abs(m_endX - m_startX), std::abs(m_endY - m_startY));
    if (rectToDraw.IsEmpty()) return;

    gc->PushState();
    gc->Scale(canvas->GetZoom(), canvas->GetZoom());
    gc->Translate(canvas->GetCamX(), canvas->GetCamY());

    // Alternate black/white solid + dashed outline for marching-ants animation
    wxColour color1 = (m_antPhase == 0) ? wxColour(0, 0, 0) : wxColour(255, 255, 255);
    wxColour color2 = (m_antPhase == 0) ? wxColour(255, 255, 255) : wxColour(0, 0, 0);

    gc->SetPen(wxPen(color1, 1 / canvas->GetZoom(), wxPENSTYLE_SOLID));
    gc->SetBrush(*wxTRANSPARENT_BRUSH);
    if (m_selectionMode == 0) gc->DrawRectangle(rectToDraw.x, rectToDraw.y, rectToDraw.width, rectToDraw.height);
    else gc->DrawEllipse(rectToDraw.x, rectToDraw.y, rectToDraw.width, rectToDraw.height);

    wxPen dashPen(color2, 1 / canvas->GetZoom(), wxPENSTYLE_USER_DASH);
    wxDash dashes[2] = { 4, 4 };
    dashPen.SetDashes(2, dashes);
    gc->SetPen(dashPen);

    if (m_selectionMode == 0) gc->DrawRectangle(rectToDraw.x, rectToDraw.y, rectToDraw.width, rectToDraw.height);
    else gc->DrawEllipse(rectToDraw.x, rectToDraw.y, rectToDraw.width, rectToDraw.height);

    gc->PopState();
}
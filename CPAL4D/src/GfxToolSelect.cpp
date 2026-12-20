#include "GfxToolSelect.h"
#include "GfxCanvas.h"
#include <wx/msgdlg.h>
#include <cmath>

// Auto-selects the topmost clicked layer (unless Alt is held to move frame offsets) and begins dragging.
void GfxToolSelect::OnMouseDown(wxMouseEvent& e, GfxCanvas* canvas) {
    if (e.LeftDown()) {
        m_isAltDown = e.AltDown();

        int worldX = static_cast<int>(std::floor((e.GetX() / canvas->GetZoom()) - canvas->GetCamX()));
        int worldY = static_cast<int>(std::floor((e.GetY() / canvas->GetZoom()) - canvas->GetCamY()));

        if (!m_isAltDown) {
            int hitIdx = canvas->GetHitLayer(worldX, worldY);
            if (hitIdx != -1 && hitIdx != canvas->GetActiveLayer()) {
                canvas->SetActiveLayer(hitIdx);
                if (canvas->cb_ActiveLayerSelectedFromCanvas) {
                    canvas->cb_ActiveLayerSelectedFromCanvas(hitIdx);
                }
            }
        }

        if (!m_isAltDown && canvas->IsLayerLocked(canvas->GetActiveLayer())) {
            wxMessageBox(L"Vybraná vrstva je uzamčena a nelze s ní hýbat!", L"Uzamčeno", wxICON_WARNING);
            m_isDragging = false;
            return;
        }

        m_isDragging = true;
        m_dragStartX = e.GetX();
        m_dragStartY = e.GetY();

        if (m_isAltDown) {
            m_initialOffsetX = canvas->GetOffsetX();
            m_initialOffsetY = canvas->GetOffsetY();
        }
        else {
            canvas->SetLayerDragOffset(0, 0);
        }
    }
}

void GfxToolSelect::OnMouseMove(wxMouseEvent& e, GfxCanvas* canvas) {
    if (m_isDragging && e.LeftIsDown()) {
        int deltaX = e.GetX() - m_dragStartX;
        int deltaY = e.GetY() - m_dragStartY;
        int worldDeltaX = static_cast<int>(std::round(deltaX / canvas->GetZoom()));
        int worldDeltaY = static_cast<int>(std::round(deltaY / canvas->GetZoom()));

        if (!m_isAltDown && canvas->IsSnapEnabled() && canvas->GetGridSize() > 0) {
            int gs = canvas->GetGridSize();
            worldDeltaX = (worldDeltaX / gs) * gs;
            worldDeltaY = (worldDeltaY / gs) * gs;
        }

        if (m_isAltDown) {
            canvas->SetFrameOffsets(m_initialOffsetX + worldDeltaX, m_initialOffsetY + worldDeltaY);
        }
        else {
            canvas->SetLayerDragOffset(worldDeltaX, worldDeltaY);
        }
    }
}

void GfxToolSelect::OnMouseUp(wxMouseEvent& e, GfxCanvas* canvas) {
    if (m_isDragging) {
        m_isDragging = false;

        int deltaX = e.GetX() - m_dragStartX;
        int deltaY = e.GetY() - m_dragStartY;
        int worldDeltaX = static_cast<int>(std::round(deltaX / canvas->GetZoom()));
        int worldDeltaY = static_cast<int>(std::round(deltaY / canvas->GetZoom()));

        if (!m_isAltDown && canvas->IsSnapEnabled() && canvas->GetGridSize() > 0) {
            int gs = canvas->GetGridSize();
            worldDeltaX = (worldDeltaX / gs) * gs;
            worldDeltaY = (worldDeltaY / gs) * gs;
        }

        if (m_isAltDown) {
            if (canvas->cb_OffsetCommit && (worldDeltaX != 0 || worldDeltaY != 0)) {
                canvas->cb_OffsetCommit(m_initialOffsetX, m_initialOffsetY, canvas->GetOffsetX(), canvas->GetOffsetY());
            }
        }
        else {
            canvas->SetLayerDragOffset(0, 0);
            if (canvas->cb_LayerMoveCommit && (worldDeltaX != 0 || worldDeltaY != 0)) {
                canvas->cb_LayerMoveCommit(worldDeltaX, worldDeltaY);
            }
        }
    }
}
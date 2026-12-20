#include "GfxToolEyeDropper.h"
#include "GfxCanvas.h"
#include <wx/msgdlg.h>
#include <cmath>

void GfxToolEyeDropper::OnActivate(GfxCanvas* canvas) {
    m_isSampling = false;
    if (canvas) {
        canvas->SetCursor(wxCursor(wxCURSOR_CROSS));
        canvas->Refresh(false);
    }
}

void GfxToolEyeDropper::OnDeactivate(GfxCanvas* canvas) {
    m_isSampling = false;
    if (canvas) {
        canvas->SetCursor(wxNullCursor);
        canvas->Refresh(false);
    }
}

// Averages the topmost visible opaque pixels in a 1x1, 3x3, or 5x5 neighborhood and updates the primary color.
void GfxToolEyeDropper::SampleColor(wxMouseEvent& e, GfxCanvas* canvas) {
    double worldX = (e.GetX() / canvas->GetZoom()) - canvas->GetCamX();
    double worldY = (e.GetY() / canvas->GetZoom()) - canvas->GetCamY();

    int r = 0, g = 0, b = 0;
    int count = 0;
    int radius = (m_matrixMode == 1) ? 1 : ((m_matrixMode == 2) ? 2 : 0);

    int layerCount = 0;
    while (canvas->GetLayer(layerCount) != nullptr) layerCount++;

    for (int dy = -radius; dy <= radius; ++dy) {
        for (int dx = -radius; dx <= radius; ++dx) {
            int targetX = static_cast<int>(std::floor(worldX)) + dx;
            int targetY = static_cast<int>(std::floor(worldY)) + dy;

            for (int i = layerCount - 1; i >= 0; --i) {
                const GfxLayer* layer = canvas->GetLayer(i);
                if (!layer || !layer->isVisible || !layer->image.IsOk()) continue;

                int lx = targetX - layer->x;
                int ly = targetY - layer->y;

                if (lx >= 0 && lx < layer->image.GetWidth() && ly >= 0 && ly < layer->image.GetHeight()) {
                    unsigned char alpha = layer->image.HasAlpha() ? layer->image.GetAlpha(lx, ly) : 255;
                    if (alpha > 0) {
                        r += layer->image.GetRed(lx, ly);
                        g += layer->image.GetGreen(lx, ly);
                        b += layer->image.GetBlue(lx, ly);
                        count++;
                        break;
                    }
                }
            }
        }
    }

    if (count > 0) {
        m_sampledColor = wxColour(r / count, g / count, b / count);
        if (canvas->cb_PrimaryColorChanged) {
            canvas->cb_PrimaryColorChanged(m_sampledColor);
        }
    }
}

void GfxToolEyeDropper::OnMouseDown(wxMouseEvent& e, GfxCanvas* canvas) {
    if (!canvas) return;

    if (e.LeftDown() || e.LeftDClick()) {
        if (!canvas->HasCapture()) canvas->CaptureMouse();

        m_isSampling = true;
        m_previousColor = canvas->GetPrimaryColor();

        m_cursorX = (e.GetX() / canvas->GetZoom()) - canvas->GetCamX();
        m_cursorY = (e.GetY() / canvas->GetZoom()) - canvas->GetCamY();

        SampleColor(e, canvas);
        canvas->Refresh(false);
    }
}

void GfxToolEyeDropper::OnMouseMove(wxMouseEvent& e, GfxCanvas* canvas) {
    if (!canvas) return;

    m_cursorX = (e.GetX() / canvas->GetZoom()) - canvas->GetCamX();
    m_cursorY = (e.GetY() / canvas->GetZoom()) - canvas->GetCamY();

    if (m_isSampling && e.LeftIsDown()) {
        SampleColor(e, canvas);
    }

    canvas->Refresh(false);
}

void GfxToolEyeDropper::OnMouseUp(wxMouseEvent& e, GfxCanvas* canvas) {
    if (canvas && canvas->HasCapture()) canvas->ReleaseMouse();

    if (m_isSampling) {
        m_isSampling = false;
        if (canvas) canvas->Refresh(false);
    }
}

void GfxToolEyeDropper::OnDrawOverlay(wxGraphicsContext* gc, GfxCanvas* canvas) {
    if (!canvas || !m_isSampling) return;

    gc->PushState();
    gc->SetAntialiasMode(wxANTIALIAS_DEFAULT);
    gc->Scale(canvas->GetZoom(), canvas->GetZoom());
    gc->Translate(canvas->GetCamX(), canvas->GetCamY());

    double cx = m_cursorX;
    double cy = m_cursorY;
    double rOuter = 40.0 / canvas->GetZoom();
    double rInner = 20.0 / canvas->GetZoom();

    // Top half = newly sampled color; bottom half = previous primary color
    wxGraphicsPath topPath = gc->CreatePath();
    topPath.AddArc(cx, cy, rOuter, M_PI, 2 * M_PI, true);
    topPath.AddArc(cx, cy, rInner, 2 * M_PI, M_PI, false);
    topPath.CloseSubpath();

    gc->SetBrush(wxBrush(m_sampledColor));
    gc->SetPen(*wxTRANSPARENT_PEN);
    gc->FillPath(topPath);

    wxGraphicsPath bottomPath = gc->CreatePath();
    bottomPath.AddArc(cx, cy, rOuter, 0, M_PI, true);
    bottomPath.AddArc(cx, cy, rInner, M_PI, 0, false);
    bottomPath.CloseSubpath();

    gc->SetBrush(wxBrush(m_previousColor));
    gc->SetPen(*wxTRANSPARENT_PEN);
    gc->FillPath(bottomPath);

    gc->SetPen(wxPen(wxColour(60, 60, 60), 2 / canvas->GetZoom(), wxPENSTYLE_SOLID));
    gc->SetBrush(*wxTRANSPARENT_BRUSH);
    gc->DrawEllipse(cx - rOuter, cy - rOuter, rOuter * 2, rOuter * 2);
    gc->DrawEllipse(cx - rInner, cy - rInner, rInner * 2, rInner * 2);

    gc->PopState();
}
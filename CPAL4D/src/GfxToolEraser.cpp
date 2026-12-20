#include "GfxToolEraser.h"
#include "GfxCanvas.h"
#include <wx/msgdlg.h>
#include <wx/dcmemory.h>
#include <cmath>
#include <algorithm>

extern wxCursor GetInvisibleCursor();

void GfxToolEraser::OnActivate(GfxCanvas* canvas) {
    m_isDrawing = false;
    m_isResizing = false;
    m_hasLastPoint = false;
    m_strokeDirtyRect = wxRect();

    if (canvas) {
        int activeIdx = canvas->GetActiveLayer();
        if (canvas->IsLayerLocked(activeIdx)) {
            wxMessageBox(L"Vybraná vrstva je uzamčena, nástroj nelze použít!", L"Uzamčená vrstva", wxICON_WARNING);
            canvas->SetToolMode(0);
            return;
        }
        canvas->SetCursor(GetInvisibleCursor());
        canvas->Refresh(false);
    }
}

void GfxToolEraser::OnDeactivate(GfxCanvas* canvas) {
    m_isDrawing = false;
    m_isResizing = false;
    m_strokeDirtyRect = wxRect();
    if (canvas) {
        canvas->SetCursor(wxNullCursor);
        canvas->Refresh(false);
    }
}

// Generates a pixel-accurate alpha stamp (circle, square, rectangle, or triangle) with sinusoidal feathering.
void GfxToolEraser::UpdateBrushStamp(GfxCanvas* canvas) {
    int s = std::max(1, m_size);
    wxImage stampImg(s, s, true);
    stampImg.InitAlpha();

    double cx = s / 2.0;
    double cy = s / 2.0;
    double maxDist = s / 2.0;
    int effectiveHardness = (m_size <= 1) ? 100 : m_hardness;
    double hardRadius = maxDist * (effectiveHardness / 100.0);
    double featherRange = maxDist - hardRadius;

    for (int y = 0; y < s; ++y) {
        for (int x = 0; x < s; ++x) {
            stampImg.SetRGB(x, y, 255, 60, 60);

            double dx = std::abs((x + 0.5) - cx);
            double dyAbs = std::abs((y + 0.5) - cy);
            double dyRaw = (y + 0.5) - cy;
            double dist = 0.0;

            if (m_type == 0) dist = std::hypot(dx, dyAbs);
            else if (m_type == 1) dist = std::max(dx, dyAbs);
            else if (m_type == 2) dist = std::max(dx, dyAbs * 2.0);
            else if (m_type == 3) dist = std::max(dyRaw, 2.0 * dx - dyRaw);

            if (effectiveHardness >= 99) {
                stampImg.SetAlpha(x, y, (dist <= maxDist) ? 255 : 0);
            }
            else if (dist <= hardRadius) {
                stampImg.SetAlpha(x, y, 255);
            }
            else if (dist >= maxDist) {
                stampImg.SetAlpha(x, y, 0);
            }
            else {
                double t = 1.0 - ((dist - hardRadius) / featherRange);
                t = (std::sin(t * M_PI - M_PI / 2.0) + 1.0) / 2.0;
                stampImg.SetAlpha(x, y, static_cast<unsigned char>(t * 255.0));
            }
        }
    }

    m_brushStamp = wxBitmap(stampImg);
}

void GfxToolEraser::DrawStamp(wxGraphicsContext* gc, double x, double y) {
    if (m_brushStamp.IsOk()) {
        double bx = x - m_size / 2.0;
        double by = y - m_size / 2.0;

        int effectiveHardness = (m_size <= 1) ? 100 : m_hardness;
        if (effectiveHardness >= 99) {
            bx = std::floor(x - (m_size - 1) / 2.0);
            by = std::floor(y - (m_size - 1) / 2.0);
        }

        gc->DrawBitmap(m_brushStamp, bx, by, m_size, m_size);

        wxRect stampRect(static_cast<int>(bx), static_cast<int>(by), m_size, m_size);
        if (m_strokeDirtyRect.IsEmpty()) m_strokeDirtyRect = stampRect;
        else m_strokeDirtyRect.Union(stampRect);
    }
}

// Subtracts the stroke alpha mask from the active layer within the dirty rect (respecting selection) and commits history.
void GfxToolEraser::CommitStroke(GfxCanvas* canvas) {
    if (!canvas) return;

    int activeIdx = canvas->GetActiveLayer();
    const GfxLayer* layer = canvas->GetLayer(activeIdx);
    if (!layer || !layer->image.IsOk() || !m_strokeBitmap.IsOk()) return;

    wxRect r = m_strokeDirtyRect;
    r.Intersect(wxRect(0, 0, m_layerW, m_layerH));
    if (r.IsEmpty() || r.width <= 0 || r.height <= 0) {
        m_strokeBitmap = wxNullBitmap;
        return;
    }

    wxImage strokeImg = m_strokeBitmap.GetSubBitmap(r).ConvertToImage();
    wxImage newImg = layer->image.Copy();
    if (!newImg.HasAlpha()) newImg.InitAlpha();

    double alphaScale = m_opacity / 100.0;

    for (int y = 0; y < r.height; ++y) {
        for (int x = 0; x < r.width; ++x) {
            unsigned char sa = strokeImg.GetAlpha(x, y);
            if (sa > 0) {
                double eraseFactor = (sa / 255.0) * alphaScale;

                int imgX = r.x + x;
                int imgY = r.y + y;
                if (!canvas->IsPixelSelected(imgX, imgY)) continue;

                unsigned char da = newImg.GetAlpha(imgX, imgY);
                double newA = (da / 255.0) * (1.0 - eraseFactor);
                newImg.SetAlpha(imgX, imgY, static_cast<unsigned char>(std::clamp(newA * 255.0, 0.0, 255.0)));

                if (newA <= 0.01) {
                    newImg.SetRGB(imgX, imgY, 0, 0, 0);
                }
            }
        }
    }

    if (canvas->cb_LayerReplace) {
        canvas->cb_LayerReplace(newImg, wxBitmap(newImg), layer->x, layer->y, L"Nástroj Guma");
    }

    m_strokeBitmap = wxNullBitmap;
}

void GfxToolEraser::OnMouseDown(wxMouseEvent& e, GfxCanvas* canvas) {
    if (!canvas) return;

    bool isLeft = e.LeftDown() || e.LeftDClick();
    bool isRight = e.RightDown() || e.RightDClick();

    if (isRight && e.AltDown()) {
        if (!canvas->HasCapture()) canvas->CaptureMouse();
        m_isResizing = true;
        m_lastMouseX = e.GetX();
        m_lastMouseY = e.GetY();
        m_exactSize = static_cast<float>(m_size);
        m_exactHardness = static_cast<float>(m_hardness);
        m_cursorX = (e.GetX() / canvas->GetZoom()) - canvas->GetCamX();
        m_cursorY = (e.GetY() / canvas->GetZoom()) - canvas->GetCamY();
        return;
    }

    if (isLeft && !m_isResizing) {
        if (!canvas->HasCapture()) canvas->CaptureMouse();

        int activeIdx = canvas->GetActiveLayer();
        const GfxLayer* layer = canvas->GetLayer(activeIdx);
        if (!layer || !layer->image.IsOk()) return;

        m_layerX = layer->x;
        m_layerY = layer->y;
        m_layerW = layer->image.GetWidth();
        m_layerH = layer->image.GetHeight();

        UpdateBrushStamp(canvas);

        wxImage tempImg(m_layerW, m_layerH, true);
        tempImg.InitAlpha();
        for (int y = 0; y < m_layerH; y++) for (int x = 0; x < m_layerW; x++) tempImg.SetAlpha(x, y, 0);
        m_strokeBitmap = wxBitmap(tempImg);
        m_strokeDirtyRect = wxRect();

        double currentX = (e.GetX() / canvas->GetZoom()) - canvas->GetCamX() - m_layerX;
        double currentY = (e.GetY() / canvas->GetZoom()) - canvas->GetCamY() - m_layerY;

        m_wasShiftDownOnDown = e.ShiftDown();
        m_strokeStartX = currentX;
        m_strokeStartY = currentY;

        bool isShiftLine = e.ShiftDown() && m_hasLastPoint;

        wxMemoryDC memDC(m_strokeBitmap);
        wxGraphicsContext* gc = wxGraphicsContext::Create(memDC);
        if (gc) {
            canvas->ApplySelectionClip(gc, m_layerX, m_layerY);

            int effectiveHardness = (m_size <= 1) ? 100 : m_hardness;
            if (effectiveHardness >= 99) {
                gc->SetAntialiasMode(wxANTIALIAS_NONE);
                gc->SetInterpolationQuality(wxINTERPOLATION_NONE);
            }
            else {
                gc->SetAntialiasMode(wxANTIALIAS_DEFAULT);
                gc->SetInterpolationQuality(wxINTERPOLATION_BEST);
            }
            gc->SetCompositionMode(wxCOMPOSITION_OVER);

            if (isShiftLine) {
                double dx = currentX - m_lastClickX;
                double dy = currentY - m_lastClickY;
                double dist = std::hypot(dx, dy);
                double spacing = std::max(1.0, m_size * 0.15);
                int steps = static_cast<int>(std::ceil(dist / spacing));
                if (steps == 0) steps = 1;

                for (int i = 0; i <= steps; ++i) {
                    double tx = m_lastClickX + dx * (static_cast<double>(i) / steps);
                    double ty = m_lastClickY + dy * (static_cast<double>(i) / steps);
                    DrawStamp(gc, tx, ty);
                }
            }
            else {
                DrawStamp(gc, currentX, currentY);
            }
            delete gc;
        }

        if (isShiftLine) {
            CommitStroke(canvas);
            m_lastClickX = currentX;
            m_lastClickY = currentY;
            m_isDrawing = false;
        }
        else {
            m_lastX = currentX;
            m_lastY = currentY;
            m_isDrawing = true;
        }

        canvas->Refresh(false);
    }
}

void GfxToolEraser::OnMouseMove(wxMouseEvent& e, GfxCanvas* canvas) {
    if (!canvas) return;

    canvas->SetCursor(GetInvisibleCursor());

    int mx = e.GetX();
    int my = e.GetY();
    wxSize canvasSize = canvas->GetClientSize();

    if (m_isDrawing && e.LeftIsDown()) {
        float panSpeed = 15.0f / canvas->GetZoom();
        if (mx < 0) canvas->SetCamX(canvas->GetCamX() - panSpeed);
        else if (mx > canvasSize.GetWidth()) canvas->SetCamX(canvas->GetCamX() + panSpeed);

        if (my < 0) canvas->SetCamY(canvas->GetCamY() - panSpeed);
        else if (my > canvasSize.GetHeight()) canvas->SetCamY(canvas->GetCamY() + panSpeed);
    }

    if (!m_isResizing) {
        m_cursorX = (mx / canvas->GetZoom()) - canvas->GetCamX();
        m_cursorY = (my / canvas->GetZoom()) - canvas->GetCamY();
    }

    if (m_isResizing) {
        int dx = mx - m_lastMouseX;
        int dy = m_lastMouseY - my;
        if (dx == 0 && dy == 0) return;

        if (std::abs(dx) > std::abs(dy) * 1.5) dy = 0;
        else if (std::abs(dy) > std::abs(dx) * 1.5) dx = 0;

        m_exactSize += dx;
        if (e.ShiftDown()) {
            m_opacity = std::clamp(m_opacity + static_cast<int>(dy * 0.5f), 1, 100);
        }
        else {
            m_exactHardness += (dy * 0.5f);
            m_hardness = std::clamp(static_cast<int>(m_exactHardness), 0, 100);
        }

        m_size = std::clamp(static_cast<int>(m_exactSize), 1, 100);
        m_exactSize = static_cast<float>(m_size);

        canvas->WarpPointer(m_lastMouseX, m_lastMouseY);
        if (canvas->cb_BrushSettingsChanged) canvas->cb_BrushSettingsChanged(m_size, m_hardness, m_opacity);
        canvas->Refresh(false);
        return;
    }

    if (m_isDrawing && e.LeftIsDown()) {
        double currentX = m_cursorX - m_layerX;
        double currentY = m_cursorY - m_layerY;
        double targetX = currentX;
        double targetY = currentY;

        if (e.ShiftDown() && !m_wasShiftDownOnDown) {
            if (std::abs(currentX - m_strokeStartX) > std::abs(currentY - m_strokeStartY)) targetY = m_strokeStartY;
            else targetX = m_strokeStartX;
        }

        double dx = targetX - m_lastX;
        double dy = targetY - m_lastY;
        double dist = std::hypot(dx, dy);

        if (dist > 0) {
            double spacing = std::max(1.0, m_size * 0.15);
            int steps = static_cast<int>(std::ceil(dist / spacing));

            wxMemoryDC memDC(m_strokeBitmap);
            wxGraphicsContext* gc = wxGraphicsContext::Create(memDC);
            if (gc) {
                canvas->ApplySelectionClip(gc, m_layerX, m_layerY);

                int effectiveHardness = (m_size <= 1) ? 100 : m_hardness;
                if (effectiveHardness >= 99) {
                    gc->SetAntialiasMode(wxANTIALIAS_NONE);
                    gc->SetInterpolationQuality(wxINTERPOLATION_NONE);
                }
                else {
                    gc->SetAntialiasMode(wxANTIALIAS_DEFAULT);
                    gc->SetInterpolationQuality(wxINTERPOLATION_BEST);
                }
                gc->SetCompositionMode(wxCOMPOSITION_OVER);

                for (int i = 1; i <= steps; ++i) {
                    double tx = m_lastX + dx * (static_cast<double>(i) / steps);
                    double ty = m_lastY + dy * (static_cast<double>(i) / steps);
                    DrawStamp(gc, tx, ty);
                }
                delete gc;
            }

            m_lastX = targetX;
            m_lastY = targetY;
        }
    }

    canvas->Refresh(false);
}

void GfxToolEraser::OnMouseUp(wxMouseEvent& e, GfxCanvas* canvas) {
    if (canvas && canvas->HasCapture()) canvas->ReleaseMouse();

    if (m_isResizing) {
        m_isResizing = false;
        if (canvas) canvas->Refresh(false);
        return;
    }

    if (m_isDrawing) {
        m_isDrawing = false;
        CommitStroke(canvas);

        m_lastClickX = m_lastX;
        m_lastClickY = m_lastY;
        m_hasLastPoint = true;

        if (canvas) canvas->Refresh(false);
    }
}

void GfxToolEraser::OnDrawOverlay(wxGraphicsContext* gc, GfxCanvas* canvas) {
    if (!canvas) return;

    gc->PushState();

    int effectiveHardness = (m_size <= 1) ? 100 : m_hardness;
    bool isHQ = canvas->IsHighQualityZoom();
    gc->SetAntialiasMode((effectiveHardness >= 99) ? wxANTIALIAS_NONE : (isHQ ? wxANTIALIAS_DEFAULT : wxANTIALIAS_NONE));
    gc->SetInterpolationQuality((effectiveHardness >= 99) ? wxINTERPOLATION_NONE : (isHQ ? wxINTERPOLATION_BEST : wxINTERPOLATION_NONE));

    gc->Scale(canvas->GetZoom(), canvas->GetZoom());
    gc->Translate(canvas->GetCamX(), canvas->GetCamY());

    double previewCX = m_cursorX;
    double previewCY = m_cursorY;
    if (effectiveHardness >= 99) {
        previewCX = std::floor(m_cursorX - (m_size - 1) / 2.0) + m_size / 2.0;
        previewCY = std::floor(m_cursorY - (m_size - 1) / 2.0) + m_size / 2.0;
    }

    if (m_isDrawing && m_strokeBitmap.IsOk()) {
        wxRect r = m_strokeDirtyRect;
        r.Intersect(wxRect(0, 0, m_layerW, m_layerH));

        if (!r.IsEmpty() && r.width > 0 && r.height > 0) {
            gc->Translate(m_layerX, m_layerY);
            canvas->ApplySelectionClip(gc, m_layerX, m_layerY);

            wxImage transImg = m_strokeBitmap.GetSubBitmap(r).ConvertToImage();
            unsigned char* rgb = transImg.GetData();
            unsigned char* alpha = transImg.GetAlpha();

            if (rgb && alpha) {
                int count = r.width * r.height;
                double factor = m_opacity / 100.0;
                for (int i = 0; i < count; i++) {
                    rgb[i * 3] = 255;
                    rgb[i * 3 + 1] = 60;
                    rgb[i * 3 + 2] = 60;
                    alpha[i] = static_cast<unsigned char>(alpha[i] * factor * 0.6);
                }
            }
            gc->DrawBitmap(wxBitmap(transImg), r.x, r.y, r.width, r.height);
            gc->Translate(-m_layerX, -m_layerY);
        }
    }

    if (m_isResizing) {
        wxColour redCenter(255, 60, 60, 200);
        wxGraphicsBrush brush;

        if (effectiveHardness >= 99) {
            brush = gc->CreateBrush(wxBrush(redCenter));
        }
        else {
            wxColour transRed(255, 60, 60, 0);
            wxGraphicsGradientStops stops(redCenter, transRed);
            double h = m_hardness / 100.0;
            stops.Add(redCenter, h);
            if (h < 0.99) {
                wxColour softColor(255, 60, 60, 64);
                stops.Add(softColor, h + (1.0 - h) * 0.4);
            }
            double radius = (m_type == 0) ? (m_size / 2.0) : (m_size * 0.75);
            brush = gc->CreateRadialGradientBrush(previewCX, previewCY, previewCX, previewCY, radius, stops);
        }

        gc->SetBrush(brush);
        gc->SetPen(*wxTRANSPARENT_PEN);

        if (m_type == 0) gc->DrawEllipse(previewCX - m_size / 2.0, previewCY - m_size / 2.0, m_size, m_size);
        else if (m_type == 1) gc->DrawRectangle(previewCX - m_size / 2.0, previewCY - m_size / 2.0, m_size, m_size);
        else if (m_type == 2) gc->DrawRectangle(previewCX - m_size / 2.0, previewCY - m_size / 4.0, m_size, m_size / 2.0);
        else if (m_type == 3) {
            wxPoint2DDouble pts[4];
            pts[0] = wxPoint2DDouble(previewCX, previewCY - m_size / 2.0);
            pts[1] = wxPoint2DDouble(previewCX + m_size / 2.0, previewCY + m_size / 2.0);
            pts[2] = wxPoint2DDouble(previewCX - m_size / 2.0, previewCY + m_size / 2.0);
            pts[3] = pts[0];
            gc->DrawLines(4, pts);
        }
    }
    else if (!m_isDrawing && !canvas->IsSpaceDown()) {
        wxPen dashPenWhite(wxColour(255, 255, 255), 1 / canvas->GetZoom(), wxPENSTYLE_SOLID);
        wxPen dashPenBlack(wxColour(0, 0, 0), 1 / canvas->GetZoom(), wxPENSTYLE_SHORT_DASH);

        gc->SetBrush(*wxTRANSPARENT_BRUSH);

        auto drawCursorShape = [&](wxPen pen) {
            gc->SetPen(pen);
            if (m_type == 0) gc->DrawEllipse(previewCX - m_size / 2.0, previewCY - m_size / 2.0, m_size, m_size);
            else if (m_type == 1) gc->DrawRectangle(previewCX - m_size / 2.0, previewCY - m_size / 2.0, m_size, m_size);
            else if (m_type == 2) gc->DrawRectangle(previewCX - m_size / 2.0, previewCY - m_size / 4.0, m_size, m_size / 2.0);
            else if (m_type == 3) {
                wxPoint2DDouble pts[4];
                pts[0] = wxPoint2DDouble(previewCX, previewCY - m_size / 2.0);
                pts[1] = wxPoint2DDouble(previewCX + m_size / 2.0, previewCY + m_size / 2.0);
                pts[2] = wxPoint2DDouble(previewCX - m_size / 2.0, previewCY + m_size / 2.0);
                pts[3] = pts[0];
                gc->DrawLines(4, pts);
            }
            };

        drawCursorShape(dashPenWhite);
        drawCursorShape(dashPenBlack);
    }

    gc->PopState();
}
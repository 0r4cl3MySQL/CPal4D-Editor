#include "GfxToolHealingBrush.h"
#include "GfxCanvas.h"
#include <wx/msgdlg.h>
#include <wx/dcmemory.h>
#include <cmath>
#include <algorithm>

extern wxCursor GetInvisibleCursor();

void GfxToolHealingBrush::OnActivate(GfxCanvas* canvas) {
    m_isDrawing = false;
    m_isResizing = false;
    m_hasSource = false;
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

void GfxToolHealingBrush::OnDeactivate(GfxCanvas* canvas) {
    m_isDrawing = false;
    m_isResizing = false;
    m_strokeDirtyRect = wxRect();
    if (canvas) {
        canvas->SetCursor(wxNullCursor);
        canvas->Refresh(false);
    }
}

// Generates a black alpha mask stamp for previewing and accumulating the healing stroke via wxGraphicsContext.
void GfxToolHealingBrush::UpdateBrushStamp(GfxCanvas* canvas) {
    int s = std::max(1, m_size);
    wxImage stampImg(s, s, true);
    stampImg.InitAlpha();
    for (int y = 0; y < s; ++y) {
        for (int x = 0; x < s; ++x) {
            stampImg.SetRGB(x, y, 0, 0, 0);
            stampImg.SetAlpha(x, y, 0);
        }
    }

    wxBitmap bmp(stampImg);
    wxMemoryDC memDC(bmp);
    wxGraphicsContext* gc = wxGraphicsContext::Create(memDC);
    if (gc) {
        int effectiveHardness = (m_size <= 1) ? 100 : m_hardness;

        if (effectiveHardness >= 99) {
            gc->SetAntialiasMode(wxANTIALIAS_NONE);
            gc->SetInterpolationQuality(wxINTERPOLATION_NONE);
        }
        else {
            gc->SetAntialiasMode(wxANTIALIAS_DEFAULT);
            gc->SetInterpolationQuality(wxINTERPOLATION_BEST);
        }

        double cx = s / 2.0;
        double cy = s / 2.0;

        wxGraphicsBrush brush;
        wxColour c(0, 0, 0, 255);

        if (effectiveHardness >= 99) {
            brush = gc->CreateBrush(wxBrush(c));
        }
        else {
            wxColour transColor(0, 0, 0, 0);
            wxGraphicsGradientStops stopsGrad(c, transColor);
            double h = effectiveHardness / 100.0;
            stopsGrad.Add(c, h);
            if (h < 0.99) {
                wxColour softColor(0, 0, 0, 64);
                stopsGrad.Add(softColor, h + (1.0 - h) * 0.4);
            }
            double radius = (m_type == 0) ? (s / 2.0) : (s * 0.75);
            brush = gc->CreateRadialGradientBrush(cx, cy, cx, cy, radius, stopsGrad);
        }

        gc->SetBrush(brush);
        gc->SetPen(*wxTRANSPARENT_PEN);

        if (m_type == 0) gc->DrawEllipse(0, 0, s, s);
        else if (m_type == 1) gc->DrawRectangle(0, 0, s, s);
        else if (m_type == 2) gc->DrawRectangle(0, s / 4.0, s, s / 2.0);
        else if (m_type == 3) {
            wxPoint2DDouble pts[4];
            pts[0] = wxPoint2DDouble(cx, 0);
            pts[1] = wxPoint2DDouble(s, s);
            pts[2] = wxPoint2DDouble(0, s);
            pts[3] = pts[0];
            gc->DrawLines(4, pts);
        }
        delete gc;
    }
    m_brushStamp = bmp;
}

void GfxToolHealingBrush::DrawStamp(wxGraphicsContext* gc, double x, double y) {
    if (!m_brushStamp.IsOk()) return;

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

// Matches the average RGB delta between target and source border pixels, then blends the tone-shifted
// source texture onto the selected area of the active layer and commits history.
void GfxToolHealingBrush::CommitStroke(GfxCanvas* canvas) {
    if (!canvas) return;

    int activeIdx = canvas->GetActiveLayer();
    const GfxLayer* layer = canvas->GetLayer(activeIdx);
    if (!layer || !layer->image.IsOk() || !m_strokeBitmap.IsOk() || !m_sourceImgCache.IsOk()) return;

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
    double tSumR = 0, tSumG = 0, tSumB = 0;
    double sSumR = 0, sSumG = 0, sSumB = 0;
    int bndCount = 0;

    double effDeltaX = m_deltaX;
    double effDeltaY = m_deltaY;

    // Spot Healing: automatically pick a nearby in-bounds source offset
    if (m_healType == 0) {
        effDeltaX = m_size * 1.2;
        effDeltaY = 0;
        if (r.x + r.width + effDeltaX >= m_layerW) effDeltaX = -m_size * 1.2;
        if (r.x + effDeltaX < 0) { effDeltaX = 0; effDeltaY = m_size * 1.2; }
        if (r.y + r.height + effDeltaY >= m_layerH) effDeltaY = -m_size * 1.2;
    }

    // 1. Sample boundary pixels around the stroke mask to compute average color offset
    for (int y = -1; y <= r.height; ++y) {
        for (int x = -1; x <= r.width; ++x) {
            bool isInside = (x >= 0 && x < r.width && y >= 0 && y < r.height && strokeImg.GetAlpha(x, y) > 0);
            if (!isInside) {
                int imgX = r.x + x;
                int imgY = r.y + y;

                if (imgX >= 0 && imgX < m_layerW && imgY >= 0 && imgY < m_layerH) {
                    bool isBoundary = false;
                    for (int dy = -1; dy <= 1; ++dy) {
                        for (int dx = -1; dx <= 1; ++dx) {
                            int nx = x + dx;
                            int ny = y + dy;
                            if (nx >= 0 && nx < r.width && ny >= 0 && ny < r.height && strokeImg.GetAlpha(nx, ny) > 0) {
                                isBoundary = true;
                                break;
                            }
                        }
                        if (isBoundary) break;
                    }

                    if (isBoundary) {
                        int srcX = static_cast<int>(std::round(imgX + effDeltaX));
                        int srcY = static_cast<int>(std::round(imgY + effDeltaY));

                        if (srcX >= 0 && srcX < m_layerW && srcY >= 0 && srcY < m_layerH) {
                            tSumR += m_sourceImgCache.GetRed(imgX, imgY);
                            tSumG += m_sourceImgCache.GetGreen(imgX, imgY);
                            tSumB += m_sourceImgCache.GetBlue(imgX, imgY);

                            sSumR += m_sourceImgCache.GetRed(srcX, srcY);
                            sSumG += m_sourceImgCache.GetGreen(srcX, srcY);
                            sSumB += m_sourceImgCache.GetBlue(srcX, srcY);
                            bndCount++;
                        }
                    }
                }
            }
        }
    }

    double diffR = 0, diffG = 0, diffB = 0;
    if (bndCount > 0) {
        diffR = (tSumR - sSumR) / bndCount;
        diffG = (tSumG - sSumG) / bndCount;
        diffB = (tSumB - sSumB) / bndCount;
    }

    // 2. Blend tone-adjusted source pixels into the selected region
    for (int y = 0; y < r.height; ++y) {
        for (int x = 0; x < r.width; ++x) {
            unsigned char sa = strokeImg.GetAlpha(x, y);
            if (sa > 0) {
                double appliedAlpha = (sa / 255.0) * alphaScale;

                int imgX = r.x + x;
                int imgY = r.y + y;
                if (!canvas->IsPixelSelected(imgX, imgY)) continue;

                unsigned char dr = m_sourceImgCache.GetRed(imgX, imgY);
                unsigned char dg = m_sourceImgCache.GetGreen(imgX, imgY);
                unsigned char db = m_sourceImgCache.GetBlue(imgX, imgY);
                unsigned char da = m_sourceImgCache.HasAlpha() ? m_sourceImgCache.GetAlpha(imgX, imgY) : 255;

                int srcX = static_cast<int>(std::round(imgX + effDeltaX));
                int srcY = static_cast<int>(std::round(imgY + effDeltaY));

                double outR = dr, outG = dg, outB = db;
                if (srcX >= 0 && srcX < m_layerW && srcY >= 0 && srcY < m_layerH) {
                    unsigned char sr = m_sourceImgCache.GetRed(srcX, srcY);
                    unsigned char sg = m_sourceImgCache.GetGreen(srcX, srcY);
                    unsigned char sb = m_sourceImgCache.GetBlue(srcX, srcY);

                    outR = std::clamp(sr + diffR, 0.0, 255.0);
                    outG = std::clamp(sg + diffG, 0.0, 255.0);
                    outB = std::clamp(sb + diffB, 0.0, 255.0);
                }

                double outA = appliedAlpha + (da / 255.0) * (1.0 - appliedAlpha);
                if (outA > 0) {
                    newImg.SetRGB(imgX, imgY,
                        static_cast<unsigned char>(outR * appliedAlpha + dr * (1.0 - appliedAlpha)),
                        static_cast<unsigned char>(outG * appliedAlpha + dg * (1.0 - appliedAlpha)),
                        static_cast<unsigned char>(outB * appliedAlpha + db * (1.0 - appliedAlpha))
                    );
                    newImg.SetAlpha(imgX, imgY, static_cast<unsigned char>(outA * 255.0));
                }
            }
        }
    }

    if (canvas->cb_LayerReplace) {
        canvas->cb_LayerReplace(newImg, wxBitmap(newImg), layer->x, layer->y, L"Retušovací štětec");
    }

    m_strokeBitmap = wxNullBitmap;
}

void GfxToolHealingBrush::OnMouseDown(wxMouseEvent& e, GfxCanvas* canvas) {
    if (!canvas) return;

    bool isLeft = e.LeftDown() || e.LeftDClick();
    bool isRight = e.RightDown() || e.RightDClick();

    // Alt+RMB: live brush size / hardness / opacity adjustment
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

    // Alt+LMB: set healing source anchor (Normal Healing mode only)
    if (isLeft && e.AltDown() && !isRight) {
        if (m_healType == 1) {
            int activeIdx = canvas->GetActiveLayer();
            const GfxLayer* layer = canvas->GetLayer(activeIdx);
            if (layer && layer->image.IsOk()) {
                m_sourceX = (e.GetX() / canvas->GetZoom()) - canvas->GetCamX() - layer->x;
                m_sourceY = (e.GetY() / canvas->GetZoom()) - canvas->GetCamY() - layer->y;
                m_hasSource = true;
                canvas->Refresh(false);
            }
        }
        return;
    }

    if (isLeft && !m_isResizing) {
        if (m_healType == 1 && !m_hasSource) {
            static bool isShowingMsg = false;
            if (!isShowingMsg && e.LeftDown()) {
                isShowingMsg = true;
                wxMessageBox(L"Nejprve vyberte zdrojovou oblast pomocí Alt + Kliknutí.", L"Retušovací štětec", wxICON_INFORMATION);
                isShowingMsg = false;
            }
            if (canvas->HasCapture()) canvas->ReleaseMouse();
            return;
        }

        if (!canvas->HasCapture()) canvas->CaptureMouse();

        int activeIdx = canvas->GetActiveLayer();
        const GfxLayer* layer = canvas->GetLayer(activeIdx);
        if (!layer || !layer->image.IsOk()) return;

        m_layerX = layer->x;
        m_layerY = layer->y;
        m_layerW = layer->image.GetWidth();
        m_layerH = layer->image.GetHeight();

        m_sourceImgCache = layer->image.Copy();
        UpdateBrushStamp(canvas);

        wxImage tempImg(m_layerW, m_layerH, true);
        tempImg.InitAlpha();
        for (int y = 0; y < m_layerH; y++) {
            for (int x = 0; x < m_layerW; x++) tempImg.SetAlpha(x, y, 0);
        }
        m_strokeBitmap = wxBitmap(tempImg);
        m_strokeDirtyRect = wxRect();

        double currentX = (e.GetX() / canvas->GetZoom()) - canvas->GetCamX() - m_layerX;
        double currentY = (e.GetY() / canvas->GetZoom()) - canvas->GetCamY() - m_layerY;

        if (m_healType == 0) {
            m_deltaX = 0;
            m_deltaY = 0;
        }
        else {
            m_deltaX = m_sourceX - currentX;
            m_deltaY = m_sourceY - currentY;
        }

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

void GfxToolHealingBrush::OnMouseMove(wxMouseEvent& e, GfxCanvas* canvas) {
    if (!canvas) return;

    canvas->SetCursor(GetInvisibleCursor());

    int mx = e.GetX();
    int my = e.GetY();
    wxSize canvasSize = canvas->GetClientSize();

    // Auto-scroll when dragging past viewport edges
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

        // Shift axis-lock during freehand stroke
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

void GfxToolHealingBrush::OnMouseUp(wxMouseEvent& e, GfxCanvas* canvas) {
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

void GfxToolHealingBrush::OnDrawOverlay(wxGraphicsContext* gc, GfxCanvas* canvas) {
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
            unsigned char* alpha = transImg.GetAlpha();
            if (alpha) {
                int count = r.width * r.height;
                for (int i = 0; i < count; i++) {
                    alpha[i] = static_cast<unsigned char>(alpha[i] * 0.5);
                }
            }
            gc->DrawBitmap(wxBitmap(transImg), r.x, r.y, r.width, r.height);
            gc->Translate(-m_layerX, -m_layerY);
        }
    }

    // Draw source crosshair in Normal Healing mode (tracks live offset while dragging)
    if (m_healType == 1 && m_hasSource) {
        double crossX = m_sourceX + m_layerX;
        double crossY = m_sourceY + m_layerY;

        if (m_isDrawing) {
            double currentX = m_cursorX - m_layerX;
            double currentY = m_cursorY - m_layerY;
            crossX = (currentX + m_deltaX) + m_layerX;
            crossY = (currentY + m_deltaY) + m_layerY;
        }

        gc->SetPen(wxPen(wxColour(255, 255, 255), 1.5 / canvas->GetZoom(), wxPENSTYLE_SOLID));
        gc->StrokeLine(crossX - 5 / canvas->GetZoom(), crossY, crossX + 5 / canvas->GetZoom(), crossY);
        gc->StrokeLine(crossX, crossY - 5 / canvas->GetZoom(), crossX, crossY + 5 / canvas->GetZoom());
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
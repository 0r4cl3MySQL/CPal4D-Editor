#include "GfxToolFreeTransform.h"
#include "GfxCanvas.h"
#include "GlobalHistory.h"
#include <wx/msgdlg.h>
#include <wx/dcmemory.h>
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// Undo/redo command for individual interactive transform handle drags before final commit.
class GfxTransformDragCommand : public ICommand {
private:
    std::function<void()> m_undo;
    std::function<void()> m_execute;
    std::string m_desc;
public:
    GfxTransformDragCommand(std::string desc, std::function<void()> undo, std::function<void()> execute)
        : m_desc(std::move(desc)), m_undo(std::move(undo)), m_execute(std::move(execute)) {}

    void Execute() override { m_execute(); }
    void Undo() override { m_undo(); }
    std::string GetModuleName() const override { return "GFX Editor"; }
    std::string GetDescription() const override { return m_desc; }
};

void GfxToolFreeTransform::OnActivate(GfxCanvas* canvas) {
    m_isValid = false;
    if (!canvas) return;

    int activeIdx = canvas->GetActiveLayer();
    const GfxLayer* layer = canvas->GetLayer(activeIdx);

    if (!layer || !layer->image.IsOk()) {
        canvas->SetToolMode(0);
        return;
    }

    int w = layer->image.GetWidth();
    int h = layer->image.GetHeight();
    int minX = w, maxX = 0, minY = h, maxY = 0;
    bool found = false;

    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            if (layer->image.HasAlpha() ? layer->image.GetAlpha(x, y) > 0 : true) {
                if (x < minX) minX = x;
                if (x > maxX) maxX = x;
                if (y < minY) minY = y;
                if (y > maxY) maxY = y;
                found = true;
            }
        }
    }

    if (!found) {
        wxMessageBox(L"Vybraná vrstva je prázdná!", L"Nelze transformovat", wxICON_INFORMATION);
        canvas->SetToolMode(0);
        return;
    }

    m_srcRect = wxRect(minX + layer->x, minY + layer->y, maxX - minX + 1, maxY - minY + 1);
    m_scaleX = 1.0; m_scaleY = 1.0;
    m_rotationAngle = 0.0;
    m_skewX = 0.0; m_skewY = 0.0;
    m_offsetX = 0; m_offsetY = 0;

    if (canvas->cb_TransformPreviewChanged) {
        canvas->cb_TransformPreviewChanged(100.0, 100.0, 0.0, 0.0, 0.0, 0, 0);
    }

    m_isValid = true;
    canvas->Refresh(false);
}

void GfxToolFreeTransform::OnDeactivate(GfxCanvas* canvas) {
    m_isValid = false;
    if (canvas) {
        canvas->SetCursor(wxNullCursor);
        canvas->Refresh(false);
    }
}

void GfxToolFreeTransform::GetTransformCorners(GfxCanvas* canvas, wxPoint2DDouble outCorners[4]) const {
    if (!m_isValid || !canvas) return;

    double cx = m_srcRect.x + m_srcRect.width / 2.0 + m_offsetX;
    double cy = m_srcRect.y + m_srcRect.height / 2.0 + m_offsetY;
    double hw = (m_srcRect.width / 2.0) * m_scaleX;
    double hh = (m_srcRect.height / 2.0) * m_scaleY;

    wxPoint2DDouble localPts[4] = {
        wxPoint2DDouble(-hw, -hh),
        wxPoint2DDouble(hw, -hh),
        wxPoint2DDouble(hw, hh),
        wxPoint2DDouble(-hw, hh)
    };

    double rad = m_rotationAngle * (M_PI / 180.0);
    double cosA = std::cos(rad), sinA = std::sin(rad);
    double tanX = std::tan(m_skewX * (M_PI / 180.0));
    double tanY = std::tan(m_skewY * (M_PI / 180.0));

    float zoom = canvas->GetZoom();
    float camX = canvas->GetCamX();
    float camY = canvas->GetCamY();

    for (int i = 0; i < 4; ++i) {
        double sx = localPts[i].m_x + localPts[i].m_y * tanX;
        double sy = localPts[i].m_x * tanY + localPts[i].m_y;
        double rx = sx * cosA - sy * sinA;
        double ry = sx * sinA + sy * cosA;

        outCorners[i].m_x = (cx + rx + camX) * zoom;
        outCorners[i].m_y = (cy + ry + camY) * zoom;
    }
}

GfxToolFreeTransform::DragMode GfxToolFreeTransform::HitTestHandles(int mouseX, int mouseY, GfxCanvas* canvas) const {
    if (!m_isValid) return NONE;

    wxPoint2DDouble corners[4];
    GetTransformCorners(canvas, corners);

    wxPoint2DDouble midpoints[4] = {
        wxPoint2DDouble((corners[0].m_x + corners[1].m_x) / 2, (corners[0].m_y + corners[1].m_y) / 2),
        wxPoint2DDouble((corners[1].m_x + corners[2].m_x) / 2, (corners[1].m_y + corners[2].m_y) / 2),
        wxPoint2DDouble((corners[2].m_x + corners[3].m_x) / 2, (corners[2].m_y + corners[3].m_y) / 2),
        wxPoint2DDouble((corners[3].m_x + corners[0].m_x) / 2, (corners[3].m_y + corners[0].m_y) / 2)
    };

    auto distSq = [mouseX, mouseY](const wxPoint2DDouble& pt) {
        return (mouseX - pt.m_x) * (mouseX - pt.m_x) + (mouseY - pt.m_y) * (mouseY - pt.m_y);
        };

    double grabRadius = 10.0 * 10.0;
    double rotateRadius = 25.0 * 25.0;

    if (distSq(corners[0]) <= grabRadius) return SCALE_TL;
    if (distSq(corners[1]) <= grabRadius) return SCALE_TR;
    if (distSq(corners[2]) <= grabRadius) return SCALE_BR;
    if (distSq(corners[3]) <= grabRadius) return SCALE_BL;

    if (distSq(midpoints[0]) <= grabRadius) return SCALE_T;
    if (distSq(midpoints[1]) <= grabRadius) return SCALE_R;
    if (distSq(midpoints[2]) <= grabRadius) return SCALE_B;
    if (distSq(midpoints[3]) <= grabRadius) return SCALE_L;

    if (distSq(corners[0]) <= rotateRadius || distSq(corners[1]) <= rotateRadius ||
        distSq(corners[2]) <= rotateRadius || distSq(corners[3]) <= rotateRadius) return ROTATE;

    return MOVE;
}

void GfxToolFreeTransform::OnMouseDown(wxMouseEvent& e, GfxCanvas* canvas) {
    if (!m_isValid || !canvas) return;

    if (e.LeftDown()) {
        m_currentMode = HitTestHandles(e.GetX(), e.GetY(), canvas);
        if (m_currentMode != NONE) {
            m_isDragging = true;
            m_dragStartX = e.GetX();
            m_dragStartY = e.GetY();

            m_initOffsetX = m_offsetX; m_initOffsetY = m_offsetY;
            m_initScaleX = m_scaleX; m_initScaleY = m_scaleY;
            m_initRot = m_rotationAngle;
            m_initSkewX = m_skewX; m_initSkewY = m_skewY;
        }
    }
}

void GfxToolFreeTransform::OnMouseMove(wxMouseEvent& e, GfxCanvas* canvas) {
    if (!m_isValid || !canvas) return;

    DragMode hoverMode = m_isDragging ? m_currentMode : HitTestHandles(e.GetX(), e.GetY(), canvas);

    if (e.ControlDown() && (hoverMode == SCALE_T || hoverMode == SCALE_B)) canvas->SetCursor(wxCursor(wxCURSOR_SIZEWE));
    else if (e.ControlDown() && (hoverMode == SCALE_L || hoverMode == SCALE_R)) canvas->SetCursor(wxCursor(wxCURSOR_SIZENS));
    else if (hoverMode == ROTATE) canvas->SetCursor(wxCursor(wxCURSOR_CROSS));
    else if (hoverMode == MOVE) canvas->SetCursor(wxCursor(wxCURSOR_HAND));
    else if (hoverMode == SCALE_TL || hoverMode == SCALE_BR) canvas->SetCursor(wxCursor(wxCURSOR_SIZENWSE));
    else if (hoverMode == SCALE_TR || hoverMode == SCALE_BL) canvas->SetCursor(wxCursor(wxCURSOR_SIZENESW));
    else if (hoverMode == SCALE_T || hoverMode == SCALE_B) canvas->SetCursor(wxCursor(wxCURSOR_SIZENS));
    else if (hoverMode == SCALE_L || hoverMode == SCALE_R) canvas->SetCursor(wxCursor(wxCURSOR_SIZEWE));
    else canvas->SetCursor(wxNullCursor);

    if (m_isDragging && e.LeftIsDown()) {
        double dx = (e.GetX() - m_dragStartX) / canvas->GetZoom();
        double dy = (e.GetY() - m_dragStartY) / canvas->GetZoom();

        if (m_currentMode == MOVE) {
            m_offsetX = m_initOffsetX + static_cast<int>(dx);
            m_offsetY = m_initOffsetY + static_cast<int>(dy);
        }
        else if (m_currentMode == ROTATE) {
            double zoom = canvas->GetZoom();
            double screenCx = (m_srcRect.x + m_srcRect.width / 2.0 + m_offsetX + canvas->GetCamX()) * zoom;
            double screenCy = (m_srcRect.y + m_srcRect.height / 2.0 + m_offsetY + canvas->GetCamY()) * zoom;

            double startAngle = std::atan2(m_dragStartY - screenCy, m_dragStartX - screenCx);
            double currentAngle = std::atan2(e.GetY() - screenCy, e.GetX() - screenCx);

            double newRot = m_initRot + (currentAngle - startAngle) * (180.0 / M_PI);
            if (e.ShiftDown()) newRot = std::round(newRot / 5.0) * 5.0;

            while (newRot > 360.0) newRot -= 360.0;
            while (newRot < -360.0) newRot += 360.0;
            m_rotationAngle = newRot;
        }
        else if (e.ControlDown() && (m_currentMode == SCALE_T || m_currentMode == SCALE_B || m_currentMode == SCALE_L || m_currentMode == SCALE_R)) {
            double newSkewX = m_initSkewX;
            double newSkewY = m_initSkewY;

            if (m_currentMode == SCALE_T) newSkewX = m_initSkewX - (dx * 0.25);
            if (m_currentMode == SCALE_B) newSkewX = m_initSkewX + (dx * 0.25);
            if (m_currentMode == SCALE_L) newSkewY = m_initSkewY - (dy * 0.25);
            if (m_currentMode == SCALE_R) newSkewY = m_initSkewY + (dy * 0.25);

            if (e.ShiftDown()) {
                newSkewX = std::round(newSkewX / 5.0) * 5.0;
                newSkewY = std::round(newSkewY / 5.0) * 5.0;
            }
            m_skewX = newSkewX;
            m_skewY = newSkewY;
        }
        else {
            double dxScale = dx / static_cast<double>(m_srcRect.width);
            double dyScale = dy / static_cast<double>(m_srcRect.height);

            if (e.AltDown()) { dxScale *= 2.0; dyScale *= 2.0; }

            double newScaleX = m_initScaleX;
            double newScaleY = m_initScaleY;

            if (m_currentMode == SCALE_R || m_currentMode == SCALE_TR || m_currentMode == SCALE_BR) newScaleX = m_initScaleX + dxScale;
            if (m_currentMode == SCALE_L || m_currentMode == SCALE_TL || m_currentMode == SCALE_BL) newScaleX = m_initScaleX - dxScale;
            if (m_currentMode == SCALE_B || m_currentMode == SCALE_BL || m_currentMode == SCALE_BR) newScaleY = m_initScaleY + dyScale;
            if (m_currentMode == SCALE_T || m_currentMode == SCALE_TL || m_currentMode == SCALE_TR) newScaleY = m_initScaleY - dyScale;

            if (e.ShiftDown()) {
                double ratio = m_initScaleX / (m_initScaleY == 0 ? 1 : m_initScaleY);
                newScaleY = newScaleX / ratio;
            }

            m_scaleX = newScaleX;
            m_scaleY = newScaleY;

            if (!e.AltDown()) {
                double diffX = (m_scaleX - m_initScaleX) * (m_srcRect.width / 2.0);
                double diffY = (m_scaleY - m_initScaleY) * (m_srcRect.height / 2.0);

                if (m_currentMode == SCALE_R || m_currentMode == SCALE_TR || m_currentMode == SCALE_BR) m_offsetX = m_initOffsetX + diffX;
                if (m_currentMode == SCALE_L || m_currentMode == SCALE_TL || m_currentMode == SCALE_BL) m_offsetX = m_initOffsetX - diffX;
                if (m_currentMode == SCALE_B || m_currentMode == SCALE_BL || m_currentMode == SCALE_BR) m_offsetY = m_initOffsetY + diffY;
                if (m_currentMode == SCALE_T || m_currentMode == SCALE_TL || m_currentMode == SCALE_TR) m_offsetY = m_initOffsetY - diffY;
            }
            else {
                m_offsetX = m_initOffsetX;
                m_offsetY = m_initOffsetY;
            }
        }

        if (canvas->cb_TransformPreviewChanged) {
            canvas->cb_TransformPreviewChanged(m_scaleX * 100.0, m_scaleY * 100.0, m_rotationAngle, m_skewX, m_skewY, m_offsetX, m_offsetY);
        }
        canvas->Refresh(false);
    }
}

void GfxToolFreeTransform::OnMouseUp(wxMouseEvent& e, GfxCanvas* canvas) {
    if (m_isDragging) {
        if (m_scaleX != m_initScaleX || m_scaleY != m_initScaleY || m_rotationAngle != m_initRot ||
            m_skewX != m_initSkewX || m_skewY != m_initSkewY || m_offsetX != m_initOffsetX || m_offsetY != m_initOffsetY) {

            wxString desc = L"Úprava transformace";
            if (m_currentMode == ROTATE) desc = L"Rotace objektu";
            else if (m_currentMode == MOVE) desc = L"Posun objektu";
            else desc = L"Škálování / Zkosení objektu";

            double oSx = m_initScaleX, oSy = m_initScaleY, oRot = m_initRot, oSkewX = m_initSkewX, oSkewY = m_initSkewY;
            int oOx = m_initOffsetX, oOy = m_initOffsetY;
            double nSx = m_scaleX, nSy = m_scaleY, nRot = m_rotationAngle, nSkewX = m_skewX, nSkewY = m_skewY;
            int nOx = m_offsetX, nOy = m_offsetY;

            auto execute = [canvas, nSx, nSy, nRot, nSkewX, nSkewY, nOx, nOy]() {
                if (canvas) {
                    if (canvas->GetToolMode() != 9) canvas->SetToolMode(9);
                    canvas->UpdateTransformPreview(nSx, nSy, nRot, nSkewX, nSkewY, nOx, nOy);
                    if (canvas->cb_TransformPreviewChanged) canvas->cb_TransformPreviewChanged(nSx * 100.0, nSy * 100.0, nRot, nSkewX, nSkewY, nOx, nOy);
                }
                };

            auto undo = [canvas, oSx, oSy, oRot, oSkewX, oSkewY, oOx, oOy]() {
                if (canvas) {
                    if (canvas->GetToolMode() != 9) canvas->SetToolMode(9);
                    canvas->UpdateTransformPreview(oSx, oSy, oRot, oSkewX, oSkewY, oOx, oOy);
                    if (canvas->cb_TransformPreviewChanged) canvas->cb_TransformPreviewChanged(oSx * 100.0, oSy * 100.0, oRot, oSkewX, oSkewY, oOx, oOy);
                }
                };

            GlobalHistory::GetInstance().AddCommand(std::make_shared<GfxTransformDragCommand>(desc.ToStdString(), undo, execute));
        }

        m_isDragging = false;
        m_currentMode = NONE;
    }
}

void GfxToolFreeTransform::OnDrawOverlay(wxGraphicsContext* gc, GfxCanvas* canvas) {
    if (!m_isValid || !canvas || !gc) return;

    int activeIdx = canvas->GetActiveLayer();
    const GfxLayer* layer = canvas->GetLayer(activeIdx);

    if (layer && layer->bitmap.IsOk()) {
        gc->PushState();
        gc->Scale(canvas->GetZoom(), canvas->GetZoom());
        gc->Translate(canvas->GetCamX(), canvas->GetCamY());

        double cx = m_srcRect.x + m_srcRect.width / 2.0 + m_offsetX;
        double cy = m_srcRect.y + m_srcRect.height / 2.0 + m_offsetY;

        wxGraphicsMatrix mat = gc->CreateMatrix();
        mat.Translate(cx, cy);
        mat.Rotate(m_rotationAngle * (M_PI / 180.0));
        wxGraphicsMatrix skewMat = gc->CreateMatrix(1.0, std::tan(m_skewY * M_PI / 180.0), std::tan(m_skewX * M_PI / 180.0), 1.0, 0.0, 0.0);
        mat.Concat(skewMat);
        mat.Scale(m_scaleX, m_scaleY);
        mat.Translate(-cx, -cy);

        gc->ConcatTransform(mat);
        gc->DrawBitmap(layer->bitmap, layer->x + m_offsetX, layer->y + m_offsetY, layer->bitmap.GetWidth(), layer->bitmap.GetHeight());
        gc->PopState();
    }

    wxPoint2DDouble corners[4];
    GetTransformCorners(canvas, corners);

    gc->SetPen(wxPen(wxColour(0, 0, 0), 1, wxPENSTYLE_SOLID));
    wxGraphicsPath path = gc->CreatePath();
    path.MoveToPoint(corners[0]);
    path.AddLineToPoint(corners[1]);
    path.AddLineToPoint(corners[2]);
    path.AddLineToPoint(corners[3]);
    path.CloseSubpath();

    gc->StrokePath(path);
    gc->SetPen(wxPen(wxColour(255, 255, 255), 1, wxPENSTYLE_SHORT_DASH));
    gc->StrokePath(path);

    wxPoint2DDouble midpoints[4] = {
        wxPoint2DDouble((corners[0].m_x + corners[1].m_x) / 2, (corners[0].m_y + corners[1].m_y) / 2),
        wxPoint2DDouble((corners[1].m_x + corners[2].m_x) / 2, (corners[1].m_y + corners[2].m_y) / 2),
        wxPoint2DDouble((corners[2].m_x + corners[3].m_x) / 2, (corners[2].m_y + corners[3].m_y) / 2),
        wxPoint2DDouble((corners[3].m_x + corners[0].m_x) / 2, (corners[3].m_y + corners[0].m_y) / 2)
    };

    gc->SetBrush(wxBrush(wxColour(255, 255, 255)));
    gc->SetPen(wxPen(wxColour(0, 0, 0), 1));

    double hs = 3.0;
    for (int i = 0; i < 4; ++i) {
        gc->DrawRectangle(corners[i].m_x - hs, corners[i].m_y - hs, 6, 6);
        gc->DrawRectangle(midpoints[i].m_x - hs, midpoints[i].m_y - hs, 6, 6);
    }

    double cx = (corners[0].m_x + corners[2].m_x) / 2.0;
    double cy = (corners[0].m_y + corners[2].m_y) / 2.0;
    gc->DrawEllipse(cx - 3, cy - 3, 6, 6);
    gc->StrokeLine(cx - 5, cy, cx + 5, cy);
    gc->StrokeLine(cx, cy - 5, cx, cy + 5);
}

// Rasterizes the transformed layer into an oversized padded buffer, trims transparent borders, and replaces the layer.
void GfxToolFreeTransform::OnCommit(GfxCanvas* canvas) {
    if (!m_isValid || !canvas || !canvas->cb_LayerReplace) return;

    int activeIdx = canvas->GetActiveLayer();
    const GfxLayer* layer = canvas->GetLayer(activeIdx);
    if (!layer || !layer->bitmap.IsOk()) return;

    wxString histDesc = L"Transformace:";
    bool changed = false;
    if (m_scaleX != 1.0 || m_scaleY != 1.0) { histDesc += wxString::Format(L" Zvětšení (%.0f%%, %.0f%%)", m_scaleX * 100.0, m_scaleY * 100.0); changed = true; }
    if (m_rotationAngle != 0.0) { histDesc += wxString::Format(L" Rotace (%.1f°)", m_rotationAngle); changed = true; }
    if (m_skewX != 0.0 || m_skewY != 0.0) { histDesc += wxString::Format(L" Zkosení (%.1f°, %.1f°)", m_skewX, m_skewY); changed = true; }
    if (m_offsetX != 0 || m_offsetY != 0) { histDesc += wxString::Format(L" Posun (%d, %d)", m_offsetX, m_offsetY); changed = true; }

    if (!changed) {
        OnCancel(canvas);
        return;
    }

    int fw = canvas->GetFrameWidth();
    int fh = canvas->GetFrameHeight();
    int padX = std::max(fw, layer->image.GetWidth()) * 4;
    int padY = std::max(fh, layer->image.GetHeight()) * 4;
    int bufferW = fw + (padX * 2);
    int bufferH = fh + (padY * 2);

    wxBitmap resultBmp(bufferW, bufferH, 32);
    resultBmp.UseAlpha();

    {
        wxMemoryDC memDC(resultBmp);
        wxGraphicsContext* gc = wxGraphicsContext::Create(memDC);
        if (gc) {
            gc->SetAntialiasMode(wxANTIALIAS_DEFAULT);
            gc->SetInterpolationQuality(wxINTERPOLATION_BEST);

            gc->SetCompositionMode(wxCOMPOSITION_SOURCE);
            gc->SetBrush(*wxTRANSPARENT_BRUSH);
            gc->DrawRectangle(0, 0, bufferW, bufferH);

            gc->SetCompositionMode(wxCOMPOSITION_OVER);

            wxGraphicsMatrix mat = gc->CreateMatrix();
            mat.Translate(padX, padY);

            double cx = m_srcRect.x + m_srcRect.width / 2.0 + m_offsetX;
            double cy = m_srcRect.y + m_srcRect.height / 2.0 + m_offsetY;

            mat.Translate(cx, cy);
            mat.Rotate(m_rotationAngle * (M_PI / 180.0));
            wxGraphicsMatrix skewMat = gc->CreateMatrix(1.0, std::tan(m_skewY * M_PI / 180.0), std::tan(m_skewX * M_PI / 180.0), 1.0, 0.0, 0.0);
            mat.Concat(skewMat);
            mat.Scale(m_scaleX, m_scaleY);
            mat.Translate(-cx, -cy);

            gc->ConcatTransform(mat);
            gc->DrawBitmap(layer->bitmap, layer->x + m_offsetX, layer->y + m_offsetY, layer->bitmap.GetWidth(), layer->bitmap.GetHeight());
            delete gc;
        }
    }

    wxImage newImg = resultBmp.ConvertToImage();
    if (!newImg.HasAlpha()) newImg.InitAlpha();

    int minX = bufferW, maxX = 0, minY = bufferH, maxY = 0;
    bool found = false;

    for (int y = 0; y < bufferH; y++) {
        for (int x = 0; x < bufferW; x++) {
            if (newImg.GetAlpha(x, y) > 0) {
                if (x < minX) minX = x;
                if (x > maxX) maxX = x;
                if (y < minY) minY = y;
                if (y > maxY) maxY = y;
                found = true;
            }
        }
    }

    if (found) {
        wxImage cropped = newImg.GetSubImage(wxRect(minX, minY, maxX - minX + 1, maxY - minY + 1));
        wxBitmap croppedBmp(cropped);
        canvas->cb_LayerReplace(cropped, croppedBmp, minX - padX, minY - padY, histDesc);
    }
    else {
        wxImage empty(1, 1, true);
        empty.InitAlpha();
        empty.SetAlpha(0, 0, 0);
        canvas->cb_LayerReplace(empty, wxBitmap(empty), 0, 0, L"Smazání vrstvy (Transformace zmizela)");
    }

    m_isValid = false;
}

void GfxToolFreeTransform::OnCancel(GfxCanvas* canvas) {
    m_scaleX = 1.0; m_scaleY = 1.0; m_rotationAngle = 0.0; m_skewX = 0.0; m_skewY = 0.0; m_offsetX = 0; m_offsetY = 0;
    m_isValid = false;
    if (canvas) {
        canvas->SetToolMode(0);
        canvas->Refresh(false);
    }
}
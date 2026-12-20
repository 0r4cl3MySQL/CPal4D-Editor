#include "GfxToolFloodFill.h"
#include "GfxCanvas.h"
#include <wx/msgdlg.h>
#include <queue>
#include <cmath>
#include <vector>

bool GfxToolFloodFill::ColorsSimilar(unsigned char r1, unsigned char g1, unsigned char b1, unsigned char a1,
    unsigned char r2, unsigned char g2, unsigned char b2, unsigned char a2) const {
    if (a1 == 0 && a2 == 0) return true;
    if (std::abs(r1 - r2) > m_tolerance) return false;
    if (std::abs(g1 - g2) > m_tolerance) return false;
    if (std::abs(b1 - b2) > m_tolerance) return false;
    if (std::abs(a1 - a2) > m_tolerance) return false;
    return true;
}

void GfxToolFloodFill::OnActivate(GfxCanvas* canvas) {
    if (canvas) {
        int activeIdx = canvas->GetActiveLayer();
        if (canvas->IsLayerLocked(activeIdx)) {
            wxMessageBox(L"Vybraná vrstva je uzamčena, nástroj nelze použít!", L"Uzamčená vrstva", wxICON_WARNING);
            canvas->SetToolMode(0);
            return;
        }
        canvas->SetCursor(wxCursor(wxCURSOR_CROSS));
    }
}

void GfxToolFloodFill::OnDeactivate(GfxCanvas* canvas) {
    if (canvas) canvas->SetCursor(wxNullCursor);
}

// Fills matching pixels (contiguous BFS or global scan) within the active selection and commits to layer history.
void GfxToolFloodFill::OnMouseDown(wxMouseEvent& e, GfxCanvas* canvas) {
    if (!canvas || !e.LeftDown()) return;

    int activeIdx = canvas->GetActiveLayer();
    const GfxLayer* layer = canvas->GetLayer(activeIdx);
    if (!layer || !layer->image.IsOk()) return;

    double worldX = (e.GetX() / canvas->GetZoom()) - canvas->GetCamX();
    double worldY = (e.GetY() / canvas->GetZoom()) - canvas->GetCamY();

    int lx = static_cast<int>(std::floor(worldX)) - layer->x;
    int ly = static_cast<int>(std::floor(worldY)) - layer->y;

    int w = layer->image.GetWidth();
    int h = layer->image.GetHeight();

    if (lx < 0 || lx >= w || ly < 0 || ly >= h) return;
    if (!canvas->IsPixelSelected(lx, ly)) return;

    unsigned char targetR = layer->image.GetRed(lx, ly);
    unsigned char targetG = layer->image.GetGreen(lx, ly);
    unsigned char targetB = layer->image.GetBlue(lx, ly);
    unsigned char targetA = layer->image.HasAlpha() ? layer->image.GetAlpha(lx, ly) : 255;

    if (m_tolerance == 0 && targetR == m_color.Red() && targetG == m_color.Green() &&
        targetB == m_color.Blue() && targetA == 255) return;

    wxImage newImg = layer->image.Copy();
    if (!newImg.HasAlpha()) newImg.InitAlpha();

    bool changed = false;

    if (m_contiguous) {
        std::vector<bool> visited(w * h, false);
        std::queue<wxPoint> q;

        q.push(wxPoint(lx, ly));
        visited[ly * w + lx] = true;

        while (!q.empty()) {
            wxPoint p = q.front();
            q.pop();

            if (!canvas->IsPixelSelected(p.x, p.y)) continue;

            unsigned char r = newImg.GetRed(p.x, p.y);
            unsigned char g = newImg.GetGreen(p.x, p.y);
            unsigned char b = newImg.GetBlue(p.x, p.y);
            unsigned char a = newImg.GetAlpha(p.x, p.y);

            if (ColorsSimilar(targetR, targetG, targetB, targetA, r, g, b, a)) {
                newImg.SetRGB(p.x, p.y, m_color.Red(), m_color.Green(), m_color.Blue());
                newImg.SetAlpha(p.x, p.y, 255);
                changed = true;

                if (p.x > 0 && !visited[p.y * w + (p.x - 1)]) { visited[p.y * w + (p.x - 1)] = true; q.push(wxPoint(p.x - 1, p.y)); }
                if (p.x < w - 1 && !visited[p.y * w + (p.x + 1)]) { visited[p.y * w + (p.x + 1)] = true; q.push(wxPoint(p.x + 1, p.y)); }
                if (p.y > 0 && !visited[(p.y - 1) * w + p.x]) { visited[(p.y - 1) * w + p.x] = true; q.push(wxPoint(p.x, p.y - 1)); }
                if (p.y < h - 1 && !visited[(p.y + 1) * w + p.x]) { visited[(p.y + 1) * w + p.x] = true; q.push(wxPoint(p.x, p.y + 1)); }
            }
        }
    }
    else {
        for (int y = 0; y < h; ++y) {
            for (int x = 0; x < w; ++x) {
                if (!canvas->IsPixelSelected(x, y)) continue;

                unsigned char r = newImg.GetRed(x, y);
                unsigned char g = newImg.GetGreen(x, y);
                unsigned char b = newImg.GetBlue(x, y);
                unsigned char a = newImg.GetAlpha(x, y);

                if (ColorsSimilar(targetR, targetG, targetB, targetA, r, g, b, a)) {
                    newImg.SetRGB(x, y, m_color.Red(), m_color.Green(), m_color.Blue());
                    newImg.SetAlpha(x, y, 255);
                    changed = true;
                }
            }
        }
    }

    if (changed && canvas->cb_LayerReplace) {
        canvas->cb_LayerReplace(newImg, wxBitmap(newImg), layer->x, layer->y, L"Plechovka (Vyplnění)");
        canvas->Refresh(false);
    }
}

void GfxToolFloodFill::OnMouseMove(wxMouseEvent& e, GfxCanvas* canvas) {}
void GfxToolFloodFill::OnMouseUp(wxMouseEvent& e, GfxCanvas* canvas) {}
void GfxToolFloodFill::OnDrawOverlay(wxGraphicsContext* gc, GfxCanvas* canvas) {}
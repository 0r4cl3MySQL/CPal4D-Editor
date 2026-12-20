#include "GfxToolMagicWand.h"
#include "GfxCanvas.h"
#include <wx/msgdlg.h>
#include <queue>
#include <cmath>
#include <vector>

bool GfxToolMagicWand::ColorsSimilar(unsigned char r1, unsigned char g1, unsigned char b1, unsigned char a1,
    unsigned char r2, unsigned char g2, unsigned char b2, unsigned char a2) const {
    if (a1 == 0 && a2 == 0) return true;
    if (std::abs(r1 - r2) > m_tolerance) return false;
    if (std::abs(g1 - g2) > m_tolerance) return false;
    if (std::abs(b1 - b2) > m_tolerance) return false;
    if (std::abs(a1 - a2) > m_tolerance) return false;
    return true;
}

void GfxToolMagicWand::OnActivate(GfxCanvas* canvas) {
    m_hasSelection = false;
    if (canvas) {
        int activeIdx = canvas->GetActiveLayer();
        if (canvas->IsLayerLocked(activeIdx)) {
            wxMessageBox(L"Vybraná vrstva je uzamčena, nástroj nelze použít!", L"Uzamčená vrstva", wxICON_WARNING);
            canvas->SetToolMode(0);
            return;
        }
        canvas->Refresh(false);
    }
}

void GfxToolMagicWand::OnDeactivate(GfxCanvas* canvas) {
    if (canvas) {
        canvas->SetCursor(wxNullCursor);
        canvas->Refresh(false);
    }
}

// Builds a color-similarity selection mask (contiguous BFS or global scan), cyan overlay bitmap, and wxRegion.
void GfxToolMagicWand::OnMouseDown(wxMouseEvent& e, GfxCanvas* canvas) {
    if (!canvas) return;

    int activeIdx = canvas->GetActiveLayer();
    const GfxLayer* layer = canvas->GetLayer(activeIdx);
    if (!layer || !layer->image.IsOk()) return;

    double worldX = (e.GetX() / canvas->GetZoom()) - canvas->GetCamX();
    double worldY = (e.GetY() / canvas->GetZoom()) - canvas->GetCamY();

    int lx = static_cast<int>(std::floor(worldX)) - layer->x;
    int ly = static_cast<int>(std::floor(worldY)) - layer->y;

    int w = layer->image.GetWidth();
    int h = layer->image.GetHeight();

    bool oldHas = m_hasSelection;
    wxImage oldMask = m_selectionMask;
    wxRect oldBounds = m_selectionBounds;
    wxBitmap oldOverlay = m_overlayBitmap;

    ClearSelection();

    if (lx < 0 || lx >= w || ly < 0 || ly >= h) {
        if (oldHas && canvas->cb_WandSelectionChanged) {
            canvas->cb_WandSelectionChanged(oldHas, oldMask, oldBounds, oldOverlay, false, wxImage(), wxRect(), wxNullBitmap);
        }
        canvas->Refresh(false);
        return;
    }

    m_layerX = layer->x;
    m_layerY = layer->y;

    unsigned char targetR = layer->image.GetRed(lx, ly);
    unsigned char targetG = layer->image.GetGreen(lx, ly);
    unsigned char targetB = layer->image.GetBlue(lx, ly);
    unsigned char targetA = layer->image.HasAlpha() ? layer->image.GetAlpha(lx, ly) : 255;

    m_selectionMask = wxImage(w, h, true);
    m_selectionMask.InitAlpha();
    for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) m_selectionMask.SetAlpha(x, y, 0);

    int minX = w, maxX = 0, minY = h, maxY = 0;

    if (m_contiguous) {
        std::vector<bool> visited(w * h, false);
        std::queue<wxPoint> q;

        q.push(wxPoint(lx, ly));
        visited[ly * w + lx] = true;

        while (!q.empty()) {
            wxPoint p = q.front();
            q.pop();

            unsigned char r = layer->image.GetRed(p.x, p.y);
            unsigned char g = layer->image.GetGreen(p.x, p.y);
            unsigned char b = layer->image.GetBlue(p.x, p.y);
            unsigned char a = layer->image.HasAlpha() ? layer->image.GetAlpha(p.x, p.y) : 255;

            if (ColorsSimilar(targetR, targetG, targetB, targetA, r, g, b, a)) {
                m_selectionMask.SetRGB(p.x, p.y, 255, 255, 255);
                m_selectionMask.SetAlpha(p.x, p.y, 255);
                m_hasSelection = true;

                if (p.x < minX) minX = p.x;
                if (p.x > maxX) maxX = p.x;
                if (p.y < minY) minY = p.y;
                if (p.y > maxY) maxY = p.y;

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
                unsigned char r = layer->image.GetRed(x, y);
                unsigned char g = layer->image.GetGreen(x, y);
                unsigned char b = layer->image.GetBlue(x, y);
                unsigned char a = layer->image.HasAlpha() ? layer->image.GetAlpha(x, y) : 255;

                if (ColorsSimilar(targetR, targetG, targetB, targetA, r, g, b, a)) {
                    m_selectionMask.SetRGB(x, y, 255, 255, 255);
                    m_selectionMask.SetAlpha(x, y, 255);
                    m_hasSelection = true;

                    if (x < minX) minX = x;
                    if (x > maxX) maxX = x;
                    if (y < minY) minY = y;
                    if (y > maxY) maxY = y;
                }
            }
        }
    }

    if (m_hasSelection) {
        m_selectionBounds = wxRect(minX, minY, maxX - minX + 1, maxY - minY + 1);

        wxImage overlayImg(w, h, true);
        overlayImg.InitAlpha();
        for (int y = 0; y < h; ++y) {
            for (int x = 0; x < w; ++x) {
                if (m_selectionMask.GetAlpha(x, y) > 0) {
                    overlayImg.SetRGB(x, y, 0, 200, 255);
                    overlayImg.SetAlpha(x, y, 120);
                }
                else {
                    overlayImg.SetAlpha(x, y, 0);
                }
            }
        }
        m_overlayBitmap = wxBitmap(overlayImg);

        wxImage regionImg = m_selectionMask.Copy();
        regionImg.ConvertAlphaToMask(128);
        m_selectionRegion = wxRegion(wxBitmap(regionImg));
    }

    if ((m_hasSelection || oldHas) && canvas->cb_WandSelectionChanged) {
        canvas->cb_WandSelectionChanged(oldHas, oldMask, oldBounds, oldOverlay, m_hasSelection, m_selectionMask, m_selectionBounds, m_overlayBitmap);
    }

    canvas->Refresh(false);
}

void GfxToolMagicWand::OnMouseMove(wxMouseEvent& e, GfxCanvas* canvas) {
    if (canvas) canvas->SetCursor(wxCursor(wxCURSOR_CROSS));
}

void GfxToolMagicWand::OnMouseUp(wxMouseEvent& e, GfxCanvas* canvas) {}

void GfxToolMagicWand::OnDrawOverlay(wxGraphicsContext* gc, GfxCanvas* canvas) {
    if (!m_hasSelection || !m_overlayBitmap.IsOk() || !canvas) return;

    gc->PushState();
    gc->Scale(canvas->GetZoom(), canvas->GetZoom());
    gc->Translate(canvas->GetCamX() + m_layerX, canvas->GetCamY() + m_layerY);
    gc->DrawBitmap(m_overlayBitmap, 0, 0, m_overlayBitmap.GetWidth(), m_overlayBitmap.GetHeight());
    gc->PopState();
}
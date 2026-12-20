#pragma once

#include "IGfxTool.h"
#include <wx/graphics.h>
#include <wx/image.h>
#include <wx/region.h>

/// Color-similarity selection tool supporting contiguous/global flood selection and hardware wxRegion clipping.
class GfxToolMagicWand : public IGfxTool {
private:
    int m_tolerance = 30;
    bool m_contiguous = true;

    bool m_hasSelection = false;
    wxImage m_selectionMask;
    wxBitmap m_overlayBitmap;
    wxRegion m_selectionRegion;
    wxRect m_selectionBounds;
    int m_layerX = 0;
    int m_layerY = 0;

    bool ColorsSimilar(unsigned char r1, unsigned char g1, unsigned char b1, unsigned char a1,
        unsigned char r2, unsigned char g2, unsigned char b2, unsigned char a2) const;

public:
    void OnActivate(GfxCanvas* canvas) override;
    void OnDeactivate(GfxCanvas* canvas) override;

    void OnMouseDown(wxMouseEvent& e, GfxCanvas* canvas) override;
    void OnMouseMove(wxMouseEvent& e, GfxCanvas* canvas) override;
    void OnMouseUp(wxMouseEvent& e, GfxCanvas* canvas) override;
    void OnDrawOverlay(wxGraphicsContext* gc, GfxCanvas* canvas) override;

    void SetTolerance(int tol) { m_tolerance = tol; }
    void SetContiguous(bool contig) { m_contiguous = contig; }

    bool HasSelection() const { return m_hasSelection; }
    const wxImage& GetSelectionMask() const { return m_selectionMask; }
    wxRect GetSelectionBounds() const { return m_selectionBounds; }
    const wxRegion& GetSelectionRegion() const { return m_selectionRegion; }

    void ClearSelection() {
        m_hasSelection = false;
        m_selectionMask = wxImage();
        m_overlayBitmap = wxNullBitmap;
        m_selectionRegion.Clear();
    }

    void ForceSelection(bool hasSel, const wxImage& mask, const wxRect& bounds, const wxBitmap& overlay) {
        m_hasSelection = hasSel;
        m_selectionMask = mask;
        m_selectionBounds = bounds;
        m_overlayBitmap = overlay;

        if (hasSel) {
            wxImage maskImg = mask.Copy();
            maskImg.ConvertAlphaToMask(128);
            m_selectionRegion = wxRegion(wxBitmap(maskImg));
        }
        else {
            m_selectionRegion.Clear();
        }
    }
};
#pragma once

#include "IGfxTool.h"
#include <wx/graphics.h>
#include <wx/image.h>

/// Paint bucket flood-fill tool with configurable color tolerance and contiguous/global fill mode.
class GfxToolFloodFill : public IGfxTool {
private:
    int m_tolerance = 0;
    bool m_contiguous = true;
    wxColour m_color = wxColour(255, 255, 255);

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
    void SetColor(wxColour c) { m_color = c; }
};
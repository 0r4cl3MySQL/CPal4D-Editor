#pragma once

#include <wx/dc.h>
#include <wx/graphics.h>
#include <memory>

/// Creates a hardware-accelerated Direct2D wxGraphicsContext on Windows, falling back to the default renderer.
template <typename DC>
inline std::unique_ptr<wxGraphicsContext> CreateGpuContext(const DC& dc) {
    wxGraphicsContext* rawGc = nullptr;
#ifdef __WXMSW__
#if wxUSE_GRAPHICS_DIRECT2D
    if (auto* d2d = wxGraphicsRenderer::GetDirect2DRenderer()) {
        rawGc = d2d->CreateContext(dc);
    }
#endif
#endif
    if (!rawGc) rawGc = wxGraphicsContext::Create(dc);
    return std::unique_ptr<wxGraphicsContext>(rawGc);
}
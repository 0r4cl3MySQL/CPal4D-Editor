#pragma once

#include <wx/event.h>
#include <wx/graphics.h>

class GfxCanvas;

/// Base interface for interactive GFX editor tools (brush, eraser, marquee, magic wand, transform, etc.).
class IGfxTool {
public:
    virtual ~IGfxTool() = default;

    // Tool lifecycle
    virtual void OnActivate(GfxCanvas* canvas) {}
    virtual void OnDeactivate(GfxCanvas* canvas) {}

    // Mouse event routing from GfxCanvas
    virtual void OnMouseDown(wxMouseEvent& e, GfxCanvas* canvas) {}
    virtual void OnMouseMove(wxMouseEvent& e, GfxCanvas* canvas) {}
    virtual void OnMouseUp(wxMouseEvent& e, GfxCanvas* canvas) {}
    virtual void OnMouseLeave(wxMouseEvent& e, GfxCanvas* canvas) {}

    // Tool-specific viewport overlay (cursor preview, marching ants, transform cage)
    virtual void OnDrawOverlay(wxGraphicsContext* gc, GfxCanvas* canvas) {}

    // Commit / cancel hooks for multi-step tools (e.g., Free Transform)
    virtual void OnCommit(GfxCanvas* canvas) {}
    virtual void OnCancel(GfxCanvas* canvas) {}
};
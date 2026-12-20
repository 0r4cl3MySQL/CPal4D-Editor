#include "GfxCanvas.h"
#include "CanvasRenderUtils.h"
#include <wx/dcclient.h>
#include <wx/graphics.h>
#include <algorithm>
#include <cmath>
#include "GfxToolSelect.h"
#include "GfxToolFreeTransform.h"
#include "GfxToolMarquee.h"
#include "GfxToolMagicWand.h"
#include "GfxToolBrush.h"
#include "GfxToolEraser.h"
#include "GfxToolCloneStamp.h"
#include "GfxToolHealingBrush.h"
#include "GfxToolEyeDropper.h"
#include "GfxToolFloodFill.h"

namespace {
    constexpr float kZoomSteps[] = {
        0.10f, 0.25f, 0.3333f, 0.50f, 0.6667f, 0.75f,
        1.00f,
        1.25f, 1.50f, 2.00f, 3.00f, 4.00f, 5.00f, 6.00f, 8.00f, 12.00f, 16.00f, 24.00f, 32.00f
    };
    constexpr int kNumZoomSteps = static_cast<int>(sizeof(kZoomSteps) / sizeof(kZoomSteps[0]));
}

// Initializes the double-buffered raster canvas and binds mouse, keyboard, and tool-dispatch handlers.
GfxCanvas::GfxCanvas(wxWindow* parent)
    : wxPanel(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxFULL_REPAINT_ON_RESIZE | wxWANTS_CHARS)
{
    SetDoubleBuffered(true);
    SetBackgroundStyle(wxBG_STYLE_PAINT);

    // Unified click handlers for both single and rapid double-clicks
    auto onLeftDown = [this](wxMouseEvent& e) {
        SetFocus();
        if (IsSpaceDown()) { e.Skip(); return; } // Space + Left-Drag pans the canvas without invoking the active tool
        if (m_currentTool && m_isEditMode) m_currentTool->OnMouseDown(e, this);
        e.Skip();
        };

    auto onRightDown = [this](wxMouseEvent& e) {
        SetFocus();
        if (m_currentTool && m_isEditMode) m_currentTool->OnMouseDown(e, this);
        e.Skip();
        };

    Bind(wxEVT_LEFT_DOWN, onLeftDown);
    Bind(wxEVT_LEFT_DCLICK, onLeftDown);

    Bind(wxEVT_RIGHT_DOWN, onRightDown);
    Bind(wxEVT_RIGHT_DCLICK, onRightDown);

    Bind(wxEVT_PAINT, &GfxCanvas::OnPaint, this);
    Bind(wxEVT_SIZE, &GfxCanvas::OnSize, this);
    Bind(wxEVT_MOUSEWHEEL, &GfxCanvas::OnMouseWheel, this);
    Bind(wxEVT_MOTION, &GfxCanvas::OnMouseDrag, this);
    Bind(wxEVT_LEAVE_WINDOW, &GfxCanvas::OnMouseLeave, this);
    Bind(wxEVT_KEY_DOWN, &GfxCanvas::OnKeyDown, this);

    // Swallow bare Alt key presses so Windows does not activate the main menu bar during Alt+Click/Drag
    Bind(wxEVT_CHAR_HOOK, [](wxKeyEvent& e) {
        if (e.GetKeyCode() == WXK_ALT) {
            return;
        }
        e.Skip();
        });

    Bind(wxEVT_LEFT_UP, &GfxCanvas::OnMouseUp, this);
    Bind(wxEVT_RIGHT_UP, &GfxCanvas::OnMouseUp, this);
    Bind(wxEVT_ENTER_WINDOW, [this](wxMouseEvent& e) { SetFocus(); e.Skip(); });
}

GfxCanvas::~GfxCanvas() {}

// Resets all layers, cached tool instances, offsets, and camera state.
void GfxCanvas::ClearCanvas() {
    m_layers.clear();
    m_frameWidth = 0;
    m_frameHeight = 0;
    m_offsetX = 0;
    m_offsetY = 0;
    m_zoom = 1.0f;
    m_camX = 0.0f;
    m_camY = 0.0f;
    m_isLoaded = false;
    m_needsAutoFit = false;

    for (int i = 0; i < 10; i++) m_toolCache[i].reset();
    m_currentTool = nullptr;

    Refresh();
}

// Replaces the displayed layer stack and re-fits the camera if the frame dimensions changed.
void GfxCanvas::SetLayers(const std::vector<GfxLayer>& layers, int activeIdx, int width, int height) {
    bool sizeChanged = (m_frameWidth != width || m_frameHeight != height);

    m_layers = layers;
    m_activeLayerIdx = activeIdx;
    m_frameWidth = width;
    m_frameHeight = height;

    m_offsetX = 0;
    m_offsetY = 0;
    if (!m_layers.empty() && m_layers[0].image.IsOk()) {
        m_offsetX = m_layers[0].image.HasOption("OffsetX") ? m_layers[0].image.GetOptionInt("OffsetX") : 0;
        m_offsetY = m_layers[0].image.HasOption("OffsetY") ? m_layers[0].image.GetOptionInt("OffsetY") : 0;
    }

    m_isLoaded = !layers.empty();

    if (sizeChanged) {
        m_needsAutoFit = true;
        AutoFit();
    }
    else {
        Refresh(false);
    }
}

// Resets zoom to 100% (1:1 pixel ratio) and centers the frame inside the ruler margins.
void GfxCanvas::ZoomTo100() {
    if (!m_isLoaded || m_frameWidth == 0) return;
    wxSize size = GetClientSize();
    int rulerPad = m_showRulers ? RULER_THICKNESS : 0;
    int availW = std::max(50, size.GetWidth() - rulerPad);
    int availH = std::max(50, size.GetHeight() - rulerPad);

    m_needsAutoFit = false;
    m_zoom = 1.0f;

    float targetW = static_cast<float>(m_frameWidth);
    float targetH = static_cast<float>(m_frameHeight);

    m_camX = static_cast<float>(rulerPad) + (static_cast<float>(availW) - targetW) / 2.0f;
    m_camY = static_cast<float>(rulerPad) + (static_cast<float>(availH) - targetH) / 2.0f;

    Refresh();
}

// Fits and centers the frame within the viewport area inside the rulers, snapping near-100% fits to 100%.
void GfxCanvas::AutoFit() {
    if (!m_isLoaded || m_frameWidth == 0) return;
    wxSize size = GetClientSize();
    int rulerPad = m_showRulers ? RULER_THICKNESS : 0;
    int availW = size.GetWidth() - rulerPad;
    int availH = size.GetHeight() - rulerPad;
    if (availW < 50 || availH < 50) return;

    m_needsAutoFit = false;

    float targetW = static_cast<float>(m_frameWidth);
    float targetH = static_cast<float>(m_frameHeight);

    float rawFit = std::min(static_cast<float>(availW) / targetW, static_cast<float>(availH) / targetH) * 0.90f;

    int pct = static_cast<int>(std::round(rawFit * 50.0f)) * 2;
    if (std::abs(pct - 100) <= 6) pct = 100;
    pct = std::clamp(pct, 10, 800);

    m_zoom = static_cast<float>(pct) / 100.0f;

    m_camX = (static_cast<float>(rulerPad) / m_zoom) + (static_cast<float>(availW) / m_zoom - targetW) / 2.0f;
    m_camY = (static_cast<float>(rulerPad) / m_zoom) + (static_cast<float>(availH) / m_zoom - targetH) / 2.0f;

    Refresh();
}

void GfxCanvas::OnSize(wxSizeEvent& event) {
    if (m_needsAutoFit) AutoFit();
    Refresh();
    event.Skip();
}

// Steps zoom cleanly by percentage increments (5%..100%) anchored around the mouse cursor.
void GfxCanvas::OnMouseWheel(wxMouseEvent& event) {
    float oldZoom = m_zoom;
    int curPct = static_cast<int>(std::round(m_zoom * 100.0f));
    bool zoomIn = (event.GetWheelRotation() > 0);

    int step = 10;
    if (curPct < 50 || (curPct == 50 && !zoomIn)) step = 5;
    else if (curPct < 200 || (curPct == 200 && !zoomIn)) step = 10;
    else if (curPct < 500 || (curPct == 500 && !zoomIn)) step = 25;
    else if (curPct < 1000 || (curPct == 1000 && !zoomIn)) step = 50;
    else step = 100;

    int nextPct = curPct;
    if (zoomIn) nextPct = ((curPct / step) + 1) * step;
    else nextPct = ((curPct - 1) / step) * step;

    nextPct = std::clamp(nextPct, 10, 3200);
    m_zoom = static_cast<float>(nextPct) / 100.0f;

    float mouseX = static_cast<float>(event.GetX());
    float mouseY = static_cast<float>(event.GetY());

    float worldX = (mouseX / oldZoom) - m_camX;
    float worldY = (mouseY / oldZoom) - m_camY;

    m_camX = (mouseX / m_zoom) - worldX;
    m_camY = (mouseY / m_zoom) - worldY;

    Refresh(false);
}

// Handles viewport zoom shortcuts (1 = 100%, 0 = Fit) and active tool Commit (Enter) / Cancel (Escape).
void GfxCanvas::OnKeyDown(wxKeyEvent& event) {
    int key = event.GetKeyCode();
    if (key == '1' || key == WXK_NUMPAD1) {
        ZoomTo100();
        return;
    }
    if (key == '0' || key == WXK_NUMPAD0) {
        AutoFit();
        return;
    }
    if (key == WXK_RETURN || key == WXK_NUMPAD_ENTER) {
        CommitActiveTool();
        return;
    }
    if (key == WXK_ESCAPE) {
        CancelActiveTool();
        return;
    }
    event.Skip();
}

// Updates hovered pixel coordinates, handles camera panning (Middle, Right without Alt, or Space+Left),
// and forwards motion to the active raster tool.
void GfxCanvas::OnMouseDrag(wxMouseEvent& event) {
    static int lastX = -1, lastY = -1;
    m_mouseScreenX = event.GetX();
    m_mouseScreenY = event.GetY();

    bool isSpace = IsSpaceDown();

    if (m_isLoaded) {
        float worldX = (static_cast<float>(m_mouseScreenX) / m_zoom) - m_camX;
        float worldY = (static_cast<float>(m_mouseScreenY) / m_zoom) - m_camY;
        m_hoverPixelX = static_cast<int>(std::floor(worldX));
        m_hoverPixelY = static_cast<int>(std::floor(worldY));
    }

    if (event.MiddleIsDown() || (event.RightIsDown() && !event.AltDown()) || (isSpace && event.LeftIsDown())) {
        if (lastX != -1 && lastY != -1) {
            m_camX += static_cast<float>(event.GetX() - lastX) / m_zoom;
            m_camY += static_cast<float>(event.GetY() - lastY) / m_zoom;
        }
    }
    lastX = event.GetX();
    lastY = event.GetY();;

    if (m_currentTool && m_isEditMode) {
        if (!isSpace || !event.LeftIsDown()) {
            m_currentTool->OnMouseMove(event, this);
        }
    }

    Refresh(false);
}

void GfxCanvas::OnMouseUp(wxMouseEvent& e) {
    if (m_currentTool && m_isEditMode) m_currentTool->OnMouseUp(e, this);
    e.Skip();
}

// Lazily instantiates and activates the requested tool (0..9), syncing current brush/wand/fill parameters.
void GfxCanvas::SetToolMode(int mode) {
    if (m_toolMode == mode) return;

    if (m_currentTool) m_currentTool->OnDeactivate(this);

    m_toolMode = mode;
    if (cb_ToolModeChanged) cb_ToolModeChanged(mode);

    if (mode >= 0 && mode <= 9) {
        if (!m_toolCache[mode]) {
            if (mode == 0) m_toolCache[0] = std::make_unique<GfxToolSelect>();
            else if (mode == 1) m_toolCache[1] = std::make_unique<GfxToolMarquee>();
            else if (mode == 2) m_toolCache[2] = std::make_unique<GfxToolMagicWand>();
            else if (mode == 3) m_toolCache[3] = std::make_unique<GfxToolBrush>();
            else if (mode == 4) m_toolCache[4] = std::make_unique<GfxToolEraser>();
            else if (mode == 5) m_toolCache[5] = std::make_unique<GfxToolHealingBrush>();
            else if (mode == 6) m_toolCache[6] = std::make_unique<GfxToolCloneStamp>();
            else if (mode == 7) m_toolCache[7] = std::make_unique<GfxToolEyeDropper>();
            else if (mode == 8) m_toolCache[8] = std::make_unique<GfxToolFloodFill>();
            else if (mode == 9) m_toolCache[9] = std::make_unique<GfxToolFreeTransform>();
        }

        m_currentTool = m_toolCache[mode].get();

        // Sync current UI tool settings onto the activated tool
        if (mode == 2) {
            auto wand = static_cast<GfxToolMagicWand*>(m_currentTool);
            wand->SetTolerance(m_wandTolerance);
            wand->SetContiguous(m_wandContiguous);
        }
        else if (mode == 3 || mode == 4 || mode == 5 || mode == 6) {
            SetBrushType(m_brushType);
            SetBrushSize(m_brushSize);
            SetBrushHardness(m_brushHardness);
            SetBrushOpacity(m_brushOpacity);
            if (mode == 5) static_cast<GfxToolHealingBrush*>(m_currentTool)->SetHealType(m_healType);
            if (mode == 3) static_cast<GfxToolBrush*>(m_currentTool)->SetBrushColor(m_primaryColor);
        }
        else if (mode == 7) {
            static_cast<GfxToolEyeDropper*>(m_currentTool)->SetMatrixMode(m_eyedropperMatrix);
        }
        else if (mode == 8) {
            auto fill = static_cast<GfxToolFloodFill*>(m_currentTool);
            fill->SetTolerance(m_floodTolerance);
            fill->SetContiguous(m_floodContiguous);
            fill->SetColor(m_primaryColor);
        }
    }
    else {
        m_currentTool = nullptr;
    }

    if (m_currentTool) m_currentTool->OnActivate(this);

    Refresh(false);
}

// Tests whether layer-local pixel (lx, ly) is inside the active Marquee or Magic Wand selection (true if no selection).
bool GfxCanvas::IsPixelSelected(int lx, int ly) const {
    bool hasMarquee = m_toolCache[1] && static_cast<GfxToolMarquee*>(m_toolCache[1].get())->HasSelection();
    bool hasWand = m_toolCache[2] && static_cast<GfxToolMagicWand*>(m_toolCache[2].get())->HasSelection();

    if (!hasMarquee && !hasWand) return true;

    const GfxLayer* layer = GetLayer(m_activeLayerIdx);
    if (!layer) return false;

    if (hasMarquee) {
        auto* t = static_cast<GfxToolMarquee*>(m_toolCache[1].get());
        wxRect sel = t->GetSelectionRect();
        wxRect localSel(sel.x - layer->x, sel.y - layer->y, sel.width, sel.height);

        if (!localSel.Contains(lx, ly)) return false;

        if (t->GetSelectionMode() == 1) { // Elliptical marquee
            double cx = sel.width / 2.0; double cy = sel.height / 2.0;
            double dx = lx - (localSel.x + cx);
            double dy = ly - (localSel.y + cy);
            if ((dx * dx) / (cx * cx) + (dy * dy) / (cy * cy) > 1.0) return false;
        }
        return true;
    }

    if (hasWand) {
        auto* t = static_cast<GfxToolMagicWand*>(m_toolCache[2].get());
        const wxImage& mask = t->GetSelectionMask();
        if (lx >= 0 && ly >= 0 && lx < mask.GetWidth() && ly < mask.GetHeight()) {
            return mask.GetAlpha(lx, ly) > 0;
        }
        return false;
    }

    return true;
}

// Clips drawing operations on gc to the active Marquee rectangle or Magic Wand region.
void GfxCanvas::ApplySelectionClip(wxGraphicsContext* gc, int layerX, int layerY) const {
    bool hasMarquee = m_toolCache[1] && static_cast<GfxToolMarquee*>(m_toolCache[1].get())->HasSelection();
    bool hasWand = m_toolCache[2] && static_cast<GfxToolMagicWand*>(m_toolCache[2].get())->HasSelection();

    if (!hasMarquee && !hasWand) return;

    if (hasMarquee) {
        auto* t = static_cast<GfxToolMarquee*>(m_toolCache[1].get());
        wxRect sel = t->GetSelectionRect();
        gc->Clip(sel.x - layerX, sel.y - layerY, sel.width, sel.height);
    }
    else if (hasWand) {
        auto* t = static_cast<GfxToolMagicWand*>(m_toolCache[2].get());
        gc->Clip(t->GetSelectionRegion());
    }
}

void GfxCanvas::OnMouseLeave(wxMouseEvent& event) {
    m_mouseScreenX = -1;
    m_mouseScreenY = -1;
    Refresh(false);
    event.Skip();
}

// Renders top and left pixel rulers with zoom-adaptive major/minor ticks and cyan cursor markers.
void GfxCanvas::DrawRulers(wxDC& dc, const wxSize& size) {
    const int R = RULER_THICKNESS;

    const int steps[] = { 1, 2, 5, 10, 20, 25, 50, 100, 200, 500, 1000, 2000 };
    int majorStep = 100;
    for (int s : steps) {
        if (s * m_zoom >= 55.0f) {
            majorStep = s;
            break;
        }
    }
    int minorStep = std::max(1, majorStep / 5);

    bool isDark = wxSystemSettings::GetAppearance().IsDark();
    wxColour rulerBg = isDark ? wxColour(38, 38, 42) : wxColour(235, 237, 240);
    wxColour rulerBorder = isDark ? wxColour(70, 70, 75) : wxColour(195, 200, 208);
    wxColour rulerText = isDark ? wxColour(200, 200, 205) : wxColour(55, 60, 68);
    wxColour tickMajor = isDark ? wxColour(170, 170, 175) : wxColour(110, 115, 125);
    wxColour tickMinor = isDark ? wxColour(95, 95, 100) : wxColour(175, 180, 188);

    dc.SetBrush(wxBrush(rulerBg));
    dc.SetPen(*wxTRANSPARENT_PEN);
    dc.DrawRectangle(0, 0, size.GetWidth(), R);
    dc.DrawRectangle(0, 0, R, size.GetHeight());

    dc.SetPen(wxPen(rulerBorder, 1));
    dc.DrawLine(R, R, size.GetWidth(), R);
    dc.DrawLine(R, R, R, size.GetHeight());

    dc.SetFont(wxFont(8, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_NORMAL));
    dc.SetTextForeground(rulerText);

    int startWorldX = static_cast<int>(std::floor((static_cast<float>(R) / m_zoom) - m_camX));
    int endWorldX = static_cast<int>(std::ceil((static_cast<float>(size.GetWidth()) / m_zoom) - m_camX));
    int firstTickX = (startWorldX / minorStep) * minorStep;

    for (int wx = firstTickX; wx <= endWorldX; wx += minorStep) {
        int sx = static_cast<int>(std::round((static_cast<float>(wx) + m_camX) * m_zoom));
        if (sx < R || sx >= size.GetWidth()) continue;

        bool isMajor = (wx % majorStep == 0);
        dc.SetPen(wxPen(isMajor ? tickMajor : tickMinor, 1));
        dc.DrawLine(sx, isMajor ? 4 : (R - 6), sx, R);

        if (isMajor) {
            dc.DrawText(wxString::Format("%d", wx), sx + 3, 2);
        }
    }

    int startWorldY = static_cast<int>(std::floor((static_cast<float>(R) / m_zoom) - m_camY));
    int endWorldY = static_cast<int>(std::ceil((static_cast<float>(size.GetHeight()) / m_zoom) - m_camY));
    int firstTickY = (startWorldY / minorStep) * minorStep;

    for (int wy = firstTickY; wy <= endWorldY; wy += minorStep) {
        int sy = static_cast<int>(std::round((static_cast<float>(wy) + m_camY) * m_zoom));
        if (sy < R || sy >= size.GetHeight()) continue;

        bool isMajor = (wy % majorStep == 0);
        dc.SetPen(wxPen(isMajor ? tickMajor : tickMinor, 1));
        dc.DrawLine(isMajor ? 4 : (R - 6), sy, R, sy);

        if (isMajor) {
            dc.DrawText(wxString::Format("%d", wy), 2, sy + 2);
        }
    }

    if (m_mouseScreenX >= R && m_mouseScreenY >= R) {
        dc.SetPen(wxPen(isDark ? wxColour(0, 210, 255) : wxColour(0, 130, 215), 1));
        dc.DrawLine(m_mouseScreenX, 0, m_mouseScreenX, R);
        dc.DrawLine(0, m_mouseScreenY, R, m_mouseScreenY);
    }

    dc.SetBrush(wxBrush(isDark ? wxColour(48, 48, 54) : wxColour(225, 228, 234)));
    dc.SetPen(wxPen(rulerBorder, 1));
    dc.DrawRectangle(0, 0, R + 1, R + 1);
    dc.SetTextForeground(isDark ? wxColour(140, 140, 145) : wxColour(90, 95, 105));
    dc.DrawText("px", 5, 5);
}

// Renders transparency checkerboard, composited layers, grids, offset pivot, active tool overlays, rulers, and HUD.
void GfxCanvas::OnPaint(wxPaintEvent& event) {
    wxPaintDC dc(this);
    wxSize size = GetClientSize();

    bool isDark = wxSystemSettings::GetAppearance().IsDark();

    dc.SetBrush(wxBrush(isDark ? wxColour(30, 30, 30) : wxColour(242, 244, 248)));
    dc.SetPen(*wxTRANSPARENT_PEN);
    dc.DrawRectangle(0, 0, size.GetWidth(), size.GetHeight());

    if (!m_isLoaded || m_frameWidth == 0) {
        dc.SetTextForeground(isDark ? wxColour(150, 150, 150) : wxColour(100, 105, 115));
        wxString msg = L"Zvolte .gfx soubor k zobrazení snímku";
        wxSize textSize = dc.GetTextExtent(msg);
        dc.DrawText(msg, (size.GetWidth() - textSize.GetWidth()) / 2, (size.GetHeight() - textSize.GetHeight()) / 2);
        return;
    }

    int w = m_frameWidth;
    int h = m_frameHeight;

    int imgScreenX0 = static_cast<int>(std::round(m_camX * m_zoom));
    int imgScreenY0 = static_cast<int>(std::round(m_camY * m_zoom));
    int imgScreenX1 = static_cast<int>(std::round((static_cast<float>(w) + m_camX) * m_zoom));
    int imgScreenY1 = static_cast<int>(std::round((static_cast<float>(h) + m_camY) * m_zoom));

    int visX0 = std::clamp(imgScreenX0, 0, size.GetWidth());
    int visY0 = std::clamp(imgScreenY0, 0, size.GetHeight());
    int visX1 = std::clamp(imgScreenX1, 0, size.GetWidth());
    int visY1 = std::clamp(imgScreenY1, 0, size.GetHeight());

    // 1. Transparency checkerboard clipped to visible frame bounds
    if (visX1 > visX0 && visY1 > visY0) {
        constexpr int CHECK_SIZE = 12;
        dc.SetBrush(wxBrush(isDark ? wxColour(48, 48, 48) : wxColour(220, 222, 226)));
        dc.SetPen(*wxTRANSPARENT_PEN);
        dc.DrawRectangle(visX0, visY0, visX1 - visX0, visY1 - visY0);

        dc.SetBrush(wxBrush(isDark ? wxColour(68, 68, 68) : wxColour(242, 244, 248)));
        int startTx = (visX0 - imgScreenX0) / CHECK_SIZE;
        int startTy = (visY0 - imgScreenY0) / CHECK_SIZE;
        int endTx = (visX1 - imgScreenX0) / CHECK_SIZE;
        int endTy = (visY1 - imgScreenY0) / CHECK_SIZE;

        for (int ty = startTy; ty <= endTy; ++ty) {
            int sy0 = std::max(visY0, imgScreenY0 + ty * CHECK_SIZE);
            int sy1 = std::min(visY1, imgScreenY0 + (ty + 1) * CHECK_SIZE);
            if (sy1 <= sy0) continue;

            for (int tx = startTx; tx <= endTx; ++tx) {
                if (((tx + ty) & 1) == 0) continue;
                int sx0 = std::max(visX0, imgScreenX0 + tx * CHECK_SIZE);
                int sx1 = std::min(visX1, imgScreenX0 + (tx + 1) * CHECK_SIZE);
                if (sx1 > sx0) {
                    dc.DrawRectangle(sx0, sy0, sx1 - sx0, sy1 - sy0);
                }
            }
        }
    }

    // 2. Visible raster layers, alignment grid, and sprite pivot indicator
    if (auto gc = CreateGpuContext(dc)) {
        gc->SetInterpolationQuality(m_highQualityZoom ? wxINTERPOLATION_BEST : wxINTERPOLATION_NONE);
        gc->PushState();
        gc->Scale(m_zoom, m_zoom);
        gc->Translate(m_camX, m_camY);

        gc->Clip(0, 0, w, h);

        for (size_t i = 0; i < m_layers.size(); ++i) {
            const auto& layer = m_layers[i];
            if (layer.isVisible && layer.bitmap.IsOk()) {
                // Skip drawing the active layer while Free Transform renders its own live preview
                if (m_isEditMode && m_toolMode == 9 && static_cast<int>(i) == m_activeLayerIdx) {
                    continue;
                }

                double drawX = layer.x;
                double drawY = layer.y;

                if (m_isEditMode && static_cast<int>(i) == m_activeLayerIdx) {
                    drawX += m_layerDragX;
                    drawY += m_layerDragY;
                }
                gc->DrawBitmap(layer.bitmap, drawX, drawY, layer.bitmap.GetWidth(), layer.bitmap.GetHeight());
            }
        }

        if (m_showGrid && m_gridSize > 0) {
            gc->SetPen(wxPen(wxColour(150, 150, 150, 100), 1.0 / m_zoom, wxPENSTYLE_SOLID));
            wxGraphicsPath gridPath = gc->CreatePath();
            for (int x = 0; x <= w; x += m_gridSize) { gridPath.MoveToPoint(x, 0); gridPath.AddLineToPoint(x, h); }
            for (int y = 0; y <= h; y += m_gridSize) { gridPath.MoveToPoint(0, y); gridPath.AddLineToPoint(w, y); }
            gc->StrokePath(gridPath);
        }

        if (m_showPivot && (m_offsetX != 0 || m_offsetY != 0)) {
            double anchorX = -static_cast<double>(m_offsetX);
            double anchorY = -static_cast<double>(m_offsetY);
            gc->SetPen(wxPen(wxColour(255, 60, 60, 200), 1.5 / m_zoom, wxPENSTYLE_SHORT_DASH));
            gc->StrokeLine(anchorX, anchorY, 0, 0);

            double r = 4.0 / m_zoom;
            gc->SetBrush(wxBrush(wxColour(255, 60, 60, 230)));
            gc->DrawEllipse(anchorX - r, anchorY - r, r * 2.0, r * 2.0);
        }

        gc->PopState();
    }

    // 3. 1px pixel grid when zoomed in >= 400%
    if (m_showPixelGrid && m_zoom >= 4.0f && visX1 > visX0 && visY1 > visY0) {
        dc.SetPen(wxPen(wxColour(90, 90, 95), 1));

        int startPx = std::max(1, static_cast<int>(std::floor((static_cast<float>(visX0) / m_zoom) - m_camX)));
        int endPx = std::min(w - 1, static_cast<int>(std::ceil((static_cast<float>(visX1) / m_zoom) - m_camX)));
        for (int x = startPx; x <= endPx; ++x) {
            int sx = static_cast<int>(std::round((static_cast<float>(x) + m_camX) * m_zoom));
            if (sx >= visX0 && sx <= visX1) {
                dc.DrawLine(sx, visY0, sx, visY1);
            }
        }

        int startPy = std::max(1, static_cast<int>(std::floor((static_cast<float>(visY0) / m_zoom) - m_camY)));
        int endPy = std::min(h - 1, static_cast<int>(std::ceil((static_cast<float>(visY1) / m_zoom) - m_camY)));
        for (int y = startPy; y <= endPy; ++y) {
            int sy = static_cast<int>(std::round((static_cast<float>(y) + m_camY) * m_zoom));
            if (sy >= visY0 && sy <= visY1) {
                dc.DrawLine(visX0, sy, visX1, sy);
            }
        }
    }

    // 4. Active tool overlay + persistent Marquee/Wand marching-ants selection overlays
    if (m_isEditMode) {
        if (auto overlayGc = CreateGpuContext(dc)) {
            if (m_currentTool) m_currentTool->OnDrawOverlay(overlayGc.get(), this);

            if (m_toolMode != 1 && m_toolCache[1] && static_cast<GfxToolMarquee*>(m_toolCache[1].get())->HasSelection()) {
                m_toolCache[1]->OnDrawOverlay(overlayGc.get(), this);
            }
            if (m_toolMode != 2 && m_toolCache[2] && static_cast<GfxToolMagicWand*>(m_toolCache[2].get())->HasSelection()) {
                m_toolCache[2]->OnDrawOverlay(overlayGc.get(), this);
            }
        }
    }

    // 5. Frame border, pixel rulers, and bottom status HUD
    dc.SetBrush(*wxTRANSPARENT_BRUSH);
    dc.SetPen(wxPen(wxColour(120, 120, 120), 1, wxPENSTYLE_DOT));
    dc.DrawRectangle(imgScreenX0, imgScreenY0, imgScreenX1 - imgScreenX0, imgScreenY1 - imgScreenY0);

    if (m_showRulers) {
        DrawRulers(dc, size);
    }

    int textLeft = (m_showRulers ? RULER_THICKNESS : 0) + 10;
    wxString cursorInfo = L"Mimo snímek";

    if (!m_layers.empty() && m_layers[0].image.IsOk()) {
        const GfxLayer& bgLayer = m_layers[0];

        int lx = m_hoverPixelX - bgLayer.x;
        int ly = m_hoverPixelY - bgLayer.y;

        if (lx >= 0 && lx < bgLayer.image.GetWidth() && ly >= 0 && ly < bgLayer.image.GetHeight()) {
            unsigned char r = bgLayer.image.GetRed(lx, ly);
            unsigned char g = bgLayer.image.GetGreen(lx, ly);
            unsigned char b = bgLayer.image.GetBlue(lx, ly);
            unsigned char a = bgLayer.image.HasAlpha() ? bgLayer.image.GetAlpha(lx, ly) : 255;
            cursorInfo = wxString::Format("X: %d, Y: %d | RGBA(%d, %d, %d, %d)", m_hoverPixelX, m_hoverPixelY, r, g, b, a);
        }
        else if (m_hoverPixelX >= 0 && m_hoverPixelX < w && m_hoverPixelY >= 0 && m_hoverPixelY < h) {
            cursorInfo = wxString::Format("X: %d, Y: %d | Prázdno", m_hoverPixelX, m_hoverPixelY);
        }
    }

    dc.SetTextForeground(isDark ? *wxWHITE : wxColour(30, 35, 45));
    dc.SetFont(wxFont(9, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD));
    dc.DrawText(
        wxString::Format(L"Rozměr: %d×%d px | Offset: [%+d, %+d] | Lupa: %d%% (1 = 100%%, 0 = Fit) | Kurzor: %s",
            w, h, m_offsetX, m_offsetY, static_cast<int>(std::round(m_zoom * 100.0f)), cursorInfo),
        textLeft,
        size.GetHeight() - 22
    );
}

void GfxCanvas::SetEditMode(bool enable) {
    m_isEditMode = enable;
    if (!enable) m_toolMode = -1;
    Refresh(false);
}

// Returns the top-most visible, unlocked layer with a non-transparent pixel at (worldX, worldY), or -1.
int GfxCanvas::GetHitLayer(int worldX, int worldY) const {
    for (int i = static_cast<int>(m_layers.size()) - 1; i >= 0; --i) {
        const auto& layer = m_layers[i];
        if (!layer.isVisible || layer.isLocked) continue;

        int lx = worldX - layer.x;
        int ly = worldY - layer.y;

        if (lx >= 0 && lx < layer.image.GetWidth() && ly >= 0 && ly < layer.image.GetHeight()) {
            if (layer.image.HasAlpha()) {
                if (layer.image.GetAlpha(lx, ly) > 0) return i;
            }
            else {
                return i;
            }
        }
    }
    return -1;
}

bool GfxCanvas::IsLayerLocked(int idx) const {
    if (idx >= 0 && idx < m_layers.size()) return m_layers[idx].isLocked;
    return false;
}

void GfxCanvas::UpdateTransformPreview(double scaleX, double scaleY, double rot, double skewX, double skewY, int ox, int oy) {
    if (m_toolMode == 9 && m_currentTool) {
        auto* tf = static_cast<GfxToolFreeTransform*>(m_currentTool);
        tf->UpdateState(scaleX, scaleY, rot, skewX, skewY, ox, oy);
        Refresh(false);
    }
}

void GfxCanvas::UpdateMarqueeMode(int mode) {
    if (m_toolCache[1]) {
        static_cast<GfxToolMarquee*>(m_toolCache[1].get())->SetSelectionMode(mode);
        Refresh(false);
    }
}

void GfxCanvas::ForceWandSelection(const wxImage& mask, const wxRect& bounds, const wxBitmap& overlay) {
    if (m_toolMode != 2) SetToolMode(2);
    if (m_currentTool) {
        auto* t = static_cast<GfxToolMagicWand*>(m_currentTool);
        t->ForceSelection(true, mask, bounds, overlay);
    }
    Refresh(false);
}

void GfxCanvas::ForceSelection(const wxRect& rect, int mode) {
    if (m_toolMode != 1) SetToolMode(1);
    if (m_currentTool) {
        auto* t = static_cast<GfxToolMarquee*>(m_currentTool);
        t->SetSelectionMode(mode);
        t->ForceSelection(rect);
    }
    Refresh(false);
}

void GfxCanvas::SetWandTolerance(int tol) {
    m_wandTolerance = tol;
    if (m_toolCache[2]) static_cast<GfxToolMagicWand*>(m_toolCache[2].get())->SetTolerance(tol);
}

void GfxCanvas::SetWandContiguous(bool contig) {
    m_wandContiguous = contig;
    if (m_toolCache[2]) static_cast<GfxToolMagicWand*>(m_toolCache[2].get())->SetContiguous(contig);
}

void GfxCanvas::ClearSelection() {
    if (m_toolCache[1]) static_cast<GfxToolMarquee*>(m_toolCache[1].get())->ClearSelection();
    if (m_toolCache[2]) static_cast<GfxToolMagicWand*>(m_toolCache[2].get())->ClearSelection();
    Refresh(false);
}

// Copies pixels inside the active Marquee or Magic Wand selection from the active layer into outImg.
bool GfxCanvas::ExtractSelection(wxImage& outImg, int& outX, int& outY) const {
    const GfxLayer* layer = GetLayer(m_activeLayerIdx);
    if (!layer || !layer->image.IsOk()) return false;

    bool hasMarquee = m_toolCache[1] && static_cast<GfxToolMarquee*>(m_toolCache[1].get())->HasSelection();
    bool hasWand = m_toolCache[2] && static_cast<GfxToolMagicWand*>(m_toolCache[2].get())->HasSelection();

    if (hasMarquee) {
        auto* t = static_cast<GfxToolMarquee*>(m_toolCache[1].get());
        wxRect sel = t->GetSelectionRect();
        wxRect localSel(sel.x - layer->x, sel.y - layer->y, sel.width, sel.height);
        wxRect imgRect(0, 0, layer->image.GetWidth(), layer->image.GetHeight());
        wxRect intersect = localSel.Intersect(imgRect);

        if (intersect.IsEmpty()) return false;

        outImg = layer->image.GetSubImage(intersect);
        if (t->GetSelectionMode() == 1) {
            if (!outImg.HasAlpha()) outImg.InitAlpha();
            double cx = sel.width / 2.0; double cy = sel.height / 2.0;

            for (int y = 0; y < intersect.height; ++y) {
                for (int x = 0; x < intersect.width; ++x) {
                    double lx = (intersect.x + x) - (localSel.x + cx);
                    double ly = (intersect.y + y) - (localSel.y + cy);
                    if ((lx * lx) / (cx * cx) + (ly * ly) / (cy * cy) > 1.0) outImg.SetAlpha(x, y, 0);
                }
            }
        }
        outX = layer->x + intersect.x; outY = layer->y + intersect.y;
        return true;
    }
    else if (hasWand) {
        auto* t = static_cast<GfxToolMagicWand*>(m_toolCache[2].get());
        wxRect bounds = t->GetSelectionBounds();
        const wxImage& mask = t->GetSelectionMask();

        outImg = layer->image.GetSubImage(bounds);
        if (!outImg.HasAlpha()) outImg.InitAlpha();

        for (int y = 0; y < bounds.height; ++y) {
            for (int x = 0; x < bounds.width; ++x) {
                if (mask.GetAlpha(bounds.x + x, bounds.y + y) == 0) outImg.SetAlpha(x, y, 0);
            }
        }

        outX = layer->x + bounds.x; outY = layer->y + bounds.y;
        return true;
    }
    return false;
}

// Sets alpha = 0 for all pixels inside the active selection on the active layer and commits via replaceCb.
bool GfxCanvas::DeleteSelectionPixels(std::function<void(wxImage, wxBitmap, int, int, wxString)> replaceCb) {
    if (!replaceCb) return false;
    const GfxLayer* layer = GetLayer(m_activeLayerIdx);
    if (!layer || !layer->image.IsOk() || layer->isLocked) return false;

    bool hasMarquee = m_toolCache[1] && static_cast<GfxToolMarquee*>(m_toolCache[1].get())->HasSelection();
    bool hasWand = m_toolCache[2] && static_cast<GfxToolMagicWand*>(m_toolCache[2].get())->HasSelection();

    if (!hasMarquee && !hasWand) return false;

    wxImage newImg = layer->image.Copy();
    if (!newImg.HasAlpha()) newImg.InitAlpha();
    bool changed = false;

    if (hasMarquee) {
        auto* t = static_cast<GfxToolMarquee*>(m_toolCache[1].get());
        wxRect sel = t->GetSelectionRect();
        wxRect localSel(sel.x - layer->x, sel.y - layer->y, sel.width, sel.height);
        wxRect imgRect(0, 0, layer->image.GetWidth(), layer->image.GetHeight());
        wxRect intersect = localSel.Intersect(imgRect);

        if (intersect.IsEmpty()) return false;

        if (t->GetSelectionMode() == 0) {
            for (int y = intersect.y; y < intersect.y + intersect.height; ++y) {
                for (int x = intersect.x; x < intersect.x + intersect.width; ++x) newImg.SetAlpha(x, y, 0);
            }
        }
        else {
            double cx = sel.width / 2.0; double cy = sel.height / 2.0;
            for (int y = intersect.y; y < intersect.y + intersect.height; ++y) {
                for (int x = intersect.x; x < intersect.x + intersect.width; ++x) {
                    double lx = x - (localSel.x + cx); double ly = y - (localSel.y + cy);
                    if ((lx * lx) / (cx * cx) + (ly * ly) / (cy * cy) <= 1.0) newImg.SetAlpha(x, y, 0);
                }
            }
        }
        changed = true;
    }
    else if (hasWand) {
        auto* t = static_cast<GfxToolMagicWand*>(m_toolCache[2].get());
        const wxImage& mask = t->GetSelectionMask();
        wxRect bounds = t->GetSelectionBounds();

        for (int y = bounds.y; y < bounds.y + bounds.height; ++y) {
            for (int x = bounds.x; x < bounds.x + bounds.width; ++x) {
                if (mask.GetAlpha(x, y) > 0) {
                    newImg.SetAlpha(x, y, 0);
                    changed = true;
                }
            }
        }
    }

    if (changed) {
        replaceCb(newImg, wxBitmap(newImg), layer->x, layer->y, L"Smazání pixelů (Výběr)");
        return true;
    }
    return false;
}

void GfxCanvas::SetBrushType(int type) {
    m_brushType = type;
    if (m_toolCache[3]) static_cast<GfxToolBrush*>(m_toolCache[3].get())->SetBrushType(type);
    if (m_toolCache[4]) static_cast<GfxToolEraser*>(m_toolCache[4].get())->SetBrushType(type);
    if (m_toolCache[5]) static_cast<GfxToolHealingBrush*>(m_toolCache[5].get())->SetBrushType(type);
    if (m_toolCache[6]) static_cast<GfxToolCloneStamp*>(m_toolCache[6].get())->SetBrushType(type);
}

void GfxCanvas::SetBrushSize(int size) {
    m_brushSize = size;
    if (m_toolCache[3]) static_cast<GfxToolBrush*>(m_toolCache[3].get())->SetBrushSize(size);
    if (m_toolCache[4]) static_cast<GfxToolEraser*>(m_toolCache[4].get())->SetBrushSize(size);
    if (m_toolCache[5]) static_cast<GfxToolHealingBrush*>(m_toolCache[5].get())->SetBrushSize(size);
    if (m_toolCache[6]) static_cast<GfxToolCloneStamp*>(m_toolCache[6].get())->SetBrushSize(size);
}

void GfxCanvas::SetBrushHardness(int hardness) {
    m_brushHardness = hardness;
    if (m_toolCache[3]) static_cast<GfxToolBrush*>(m_toolCache[3].get())->SetBrushHardness(hardness);
    if (m_toolCache[4]) static_cast<GfxToolEraser*>(m_toolCache[4].get())->SetBrushHardness(hardness);
    if (m_toolCache[5]) static_cast<GfxToolHealingBrush*>(m_toolCache[5].get())->SetBrushHardness(hardness);
    if (m_toolCache[6]) static_cast<GfxToolCloneStamp*>(m_toolCache[6].get())->SetBrushHardness(hardness);
}

void GfxCanvas::SetBrushOpacity(int opacity) {
    m_brushOpacity = opacity;
    if (m_toolCache[3]) static_cast<GfxToolBrush*>(m_toolCache[3].get())->SetBrushOpacity(opacity);
    if (m_toolCache[4]) static_cast<GfxToolEraser*>(m_toolCache[4].get())->SetBrushOpacity(opacity);
    if (m_toolCache[5]) static_cast<GfxToolHealingBrush*>(m_toolCache[5].get())->SetBrushOpacity(opacity);
    if (m_toolCache[6]) static_cast<GfxToolCloneStamp*>(m_toolCache[6].get())->SetBrushOpacity(opacity);
}

void GfxCanvas::SetHealType(int type) {
    m_healType = type;
    if (m_toolCache[5]) static_cast<GfxToolHealingBrush*>(m_toolCache[5].get())->SetHealType(type);
}

void GfxCanvas::SetEyedropperMatrix(int matrix) {
    m_eyedropperMatrix = matrix;
    if (m_toolCache[7]) static_cast<GfxToolEyeDropper*>(m_toolCache[7].get())->SetMatrixMode(matrix);
}

void GfxCanvas::SetFloodTolerance(int tol) {
    m_floodTolerance = tol;
    if (m_toolCache[8]) static_cast<GfxToolFloodFill*>(m_toolCache[8].get())->SetTolerance(tol);
}

void GfxCanvas::SetFloodContiguous(bool contig) {
    m_floodContiguous = contig;
    if (m_toolCache[8]) static_cast<GfxToolFloodFill*>(m_toolCache[8].get())->SetContiguous(contig);
}

void GfxCanvas::SetPrimaryColor(wxColour c) {
    m_primaryColor = c;
    if (m_toolCache[3]) static_cast<GfxToolBrush*>(m_toolCache[3].get())->SetBrushColor(c);
    if (m_toolCache[8]) static_cast<GfxToolFloodFill*>(m_toolCache[8].get())->SetColor(c);
}
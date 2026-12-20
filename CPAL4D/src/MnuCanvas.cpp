#include "MnuCanvas.h"
#include "CanvasRenderUtils.h"
#include <wx/dcbuffer.h>
#include <wx/graphics.h>
#include <cmath>

// Initializes the double-buffered MNU viewport and binds paint, camera, mouse, and keyboard events.
MnuCanvas::MnuCanvas(wxWindow* parent)
    : wxPanel(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxFULL_REPAINT_ON_RESIZE | wxWANTS_CHARS)
{
    SetBackgroundStyle(wxBG_STYLE_PAINT);
    SetDoubleBuffered(true);

    Bind(wxEVT_PAINT, &MnuCanvas::OnPaint, this);
    Bind(wxEVT_MOTION, &MnuCanvas::OnMouseMotion, this);
    Bind(wxEVT_MOUSEWHEEL, &MnuCanvas::OnMouseWheel, this);
    Bind(wxEVT_LEFT_DOWN, &MnuCanvas::OnMouseLeftDown, this);
    Bind(wxEVT_LEFT_UP, &MnuCanvas::OnMouseLeftUp, this);
    Bind(wxEVT_CHAR_HOOK, &MnuCanvas::OnCharHook, this);
}

// Returns the index (0..7, clockwise from top-left) of the Free Transform handle under (worldX, worldY), or -1.
int MnuCanvas::GetHandleUnderMouse(float worldX, float worldY, const MnuButton& btn) {
    if (!m_freeTransform) return -1;
    float hs = 4.0f / m_zoom;
    float cx = (btn.rectX1 + btn.rectX2) / 2.0f;
    float cy = (btn.rectY1 + btn.rectY2) / 2.0f;

    struct Handle { int id; float x; float y; };
    Handle handles[8] = {
        { 0, btn.rectX1, btn.rectY1 },{ 1, cx, btn.rectY1 },{ 2, btn.rectX2, btn.rectY1 },
        { 3, btn.rectX2, cy },{ 4, btn.rectX2, btn.rectY2 },{ 5, cx, btn.rectY2 },
        { 6, btn.rectX1, btn.rectY2 },{ 7, btn.rectX1, cy }
    };

    for (const auto& h : handles) {
        if (worldX >= h.x - hs && worldX <= h.x + hs && worldY >= h.y - hs && worldY <= h.y + hs)
            return h.id;
    }
    return -1;
}

// Resets scene data, backdrop, selection, editing flags, and camera state.
void MnuCanvas::ClearCanvas() {
    m_scene = MnuScene();
    m_fileName = "";
    m_isLoaded = false;
    m_needsCentering = false;
    m_hoveredButtonId = -1;
    m_selectedButtonId = -1;
    m_bgBitmap = wxNullBitmap;
    m_hasUnsavedChanges = false;
    m_camX = 0.0f; m_camY = 0.0f; m_zoom = 1.0f;

    m_toolMode = 0;
    m_editMode = false;
    m_isDrawing = false;
    m_isDraggingOrResizing = false;

    Refresh();
}

void MnuCanvas::LoadMnuScene(const MnuScene& scene, const std::string& fileName) {
    m_scene = scene;
    m_fileName = fileName;
    m_isLoaded = true;
    m_needsCentering = true;
    Refresh();
}

void MnuCanvas::SetBackgroundImage(const wxImage& img) {
    if (img.IsOk()) m_bgBitmap = wxBitmap(img);
    else m_bgBitmap = wxNullBitmap;
    Refresh();
}

void MnuCanvas::SetSceneDirect(const MnuScene& scene) {
    m_scene = scene;
    m_hasUnsavedChanges = true;
    Refresh();
}

void MnuCanvas::SetButtonVisibility(int id, bool visible) {
    for (auto& btn : m_scene.buttons) {
        if (btn.id == id) {
            btn.isVisible = visible;
            Refresh(false);
            return;
        }
    }
}

void MnuCanvas::DeleteSelectedButton() {
    if (m_selectedButtonId == -1) return;
    for (auto& btn : m_scene.buttons) {
        if (btn.id == m_selectedButtonId) {
            btn.isVisible = false;
            btn.isActive = false;
            m_hasUnsavedChanges = true;
            m_selectedButtonId = -1;
            m_hoveredButtonId = -1;
            Refresh(false);
            return;
        }
    }
}

// Handles Edit Mode keyboard shortcuts: Escape (exit Free Transform), Tab (toggle Select/Draw),
// Delete/Backspace (remove hitbox), and Arrow keys (move, or Ctrl+Arrow to resize).
void MnuCanvas::OnCharHook(wxKeyEvent& event) {
    if (!m_editMode) {
        event.Skip();
        return;
    }

    int keyCode = event.GetKeyCode();

    if (keyCode == WXK_ESCAPE) {
        if (m_freeTransform) {
            m_freeTransform = false;
            Refresh(false);
            return;
        }
    }

    if (keyCode == WXK_TAB) {
        m_toolMode = (m_toolMode == 0) ? 1 : 0;
        m_selectedButtonId = -1;
        if (cb_SelectionChanged) cb_SelectionChanged();
        Refresh(false);
        return;
    }

    if (keyCode == WXK_DELETE || keyCode == WXK_NUMPAD_DELETE || keyCode == WXK_BACK) {
        if (m_selectedButtonId != -1) {
            std::string btnName = "Hitbox";
            for (const auto& b : m_scene.buttons) {
                if (b.id == m_selectedButtonId) { btnName = b.name; break; }
            }

            MnuScene oldScene = m_scene;
            DeleteSelectedButton();
            if (cb_PushHistory) cb_PushHistory(oldScene, m_scene, "Odstranění hitboxu '" + btnName + "'");
            if (cb_SelectionChanged) cb_SelectionChanged();
        }
        return;
    }
    else if (m_selectedButtonId != -1 && (keyCode == WXK_UP || keyCode == WXK_DOWN || keyCode == WXK_LEFT || keyCode == WXK_RIGHT)) {
        MnuScene oldScene = m_scene;
        bool isResize = event.ControlDown();
        bool bypassSnap = event.AltDown();

        int step = event.ShiftDown() ? 10 : 1;
        if (m_snapGrid && m_gridSize >= 4 && !bypassSnap) step = m_gridSize;

        int dx = 0, dy = 0;
        if (keyCode == WXK_UP) dy = -step;
        if (keyCode == WXK_DOWN) dy = step;
        if (keyCode == WXK_LEFT) dx = -step;
        if (keyCode == WXK_RIGHT) dx = step;

        for (auto& btn : m_scene.buttons) {
            if (btn.id == m_selectedButtonId) {
                if (isResize) {
                    btn.rectX2 += dx;
                    btn.rectY2 += dy;
                    if (btn.rectX2 < btn.rectX1 + 2) btn.rectX2 = btn.rectX1 + 2;
                    if (btn.rectY2 < btn.rectY1 + 2) btn.rectY2 = btn.rectY1 + 2;
                }
                else {
                    btn.rectX1 += dx; btn.rectX2 += dx;
                    btn.rectY1 += dy; btn.rectY2 += dy;
                }

                m_hasUnsavedChanges = true;
                Refresh(false);

                std::string desc = (isResize ? "Změna velikosti '" : "Posunutí hitboxu '") + btn.name + "'";
                if (cb_PushHistory) cb_PushHistory(oldScene, m_scene, desc);
                if (cb_SelectionChanged) cb_SelectionChanged();
                break;
            }
        }
    }
    else {
        event.Skip();
    }
}

void MnuCanvas::OnMouseWheel(wxMouseEvent& event) {
    if (!m_isLoaded) return;
    float oldZoom = m_zoom;
    if (event.GetWheelRotation() > 0) m_zoom *= 1.15f;
    else m_zoom *= 0.85f;
    if (m_zoom < 0.1f) m_zoom = 0.1f;
    if (m_zoom > 5.0f) m_zoom = 5.0f;

    float mouseX = (float)event.GetX();
    float mouseY = (float)event.GetY();
    m_camX = (mouseX / m_zoom) - ((mouseX / oldZoom) - m_camX);
    m_camY = (mouseY / m_zoom) - ((mouseY / oldZoom) - m_camY);
    Refresh(false);
}

// Handles Free Transform handle grabs, new-hitbox drawing initiation, and hitbox selection/dragging.
void MnuCanvas::OnMouseLeftDown(wxMouseEvent& event) {
    if (!m_isLoaded) return;
    SetFocus();

    if (!m_editMode) return;

    m_preDragScene = m_scene;
    m_isDraggingOrResizing = false;

    float worldX = (event.GetX() / m_zoom) - m_camX;
    float worldY = (event.GetY() / m_zoom) - m_camY;

    if (m_toolMode == 0 && m_selectedButtonId != -1 && m_freeTransform) {
        for (const auto& btn : m_scene.buttons) {
            if (btn.id == m_selectedButtonId) {
                m_draggedHandle = GetHandleUnderMouse(worldX, worldY, btn);
                if (m_draggedHandle != -1) {
                    m_isDraggingOrResizing = true;
                    m_historyActionDesc = "Změna velikosti '" + btn.name + "'";
                    m_dragStartX = worldX; m_dragStartY = worldY;
                    m_origX1 = btn.rectX1; m_origY1 = btn.rectY1;
                    m_origX2 = btn.rectX2; m_origY2 = btn.rectY2;
                    return;
                }
            }
        }
    }

    if (m_snapGrid && m_gridSize >= 4 && !event.AltDown()) {
        worldX = std::round(worldX / (float)m_gridSize) * (float)m_gridSize;
        worldY = std::round(worldY / (float)m_gridSize) * (float)m_gridSize;
    }

    if (m_toolMode == 1) {
        m_isDrawing = true;
        m_drawStartX = worldX; m_drawStartY = worldY;
        m_drawEndX = worldX; m_drawEndY = worldY;
        m_selectedButtonId = -1;
        if (cb_SelectionChanged) cb_SelectionChanged();
    }
    else {
        m_selectedButtonId = m_hoveredButtonId;
        m_draggedButtonId = m_hoveredButtonId;
        if (m_draggedButtonId != -1) {
            m_isDraggingOrResizing = true;
            for (const auto& b : m_scene.buttons) {
                if (b.id == m_draggedButtonId) {
                    m_historyActionDesc = "Posunutí hitboxu '" + b.name + "'";
                    break;
                }
            }
        }
        m_dragStartX = worldX;
        m_dragStartY = worldY;
        if (cb_SelectionChanged) cb_SelectionChanged();
    }
    Refresh(false);
}

// Commits completed drags/resizes to undo history and creates new custom hitboxes (min 4x4) on draw release.
void MnuCanvas::OnMouseLeftUp(wxMouseEvent& event) {
    if (!m_editMode) return;

    if (m_isDraggingOrResizing) {
        if (cb_PushHistory) cb_PushHistory(m_preDragScene, m_scene, m_historyActionDesc);
        if (cb_SelectionChanged) cb_SelectionChanged();
        m_isDraggingOrResizing = false;
    }

    m_draggedHandle = -1;

    if (m_isDrawing) {
        m_isDrawing = false;
        int x1 = std::min(m_drawStartX, m_drawEndX);
        int x2 = std::max(m_drawStartX, m_drawEndX);
        int y1 = std::min(m_drawStartY, m_drawEndY);
        int y2 = std::max(m_drawStartY, m_drawEndY);

        if (x2 - x1 >= 4 && y2 - y1 >= 4) {
            MnuScene oldScene = m_scene;

            MnuButton btn;
            btn.id = 9000;
            for (auto& b : m_scene.buttons) if (b.id >= btn.id) btn.id = b.id + 1;

            btn.name = "Nový Hitbox";
            btn.rectX1 = x1; btn.rectY1 = y1;
            btn.rectX2 = x2; btn.rectY2 = y2;
            btn.isVisible = true; btn.isActive = true; btn.group = 3;

            m_scene.buttons.push_back(btn);
            m_selectedButtonId = btn.id;
            m_hasUnsavedChanges = true;

            if (cb_PushHistory) cb_PushHistory(oldScene, m_scene, "Vytvoření nového hitboxu");

            m_toolMode = 0;
            if (cb_SelectionChanged) cb_SelectionChanged();
        }
    }
    m_draggedButtonId = -1;
    Refresh(false);
}

// Handles camera panning, draw-box preview, Free Transform resizing (Shift = aspect, Alt = center),
// hitbox dragging, and hover/cursor updates.
void MnuCanvas::OnMouseMotion(wxMouseEvent& event) {
    if (!m_isLoaded) return;

    if (event.MiddleIsDown() || event.RightIsDown()) {
        m_camX += (float)(event.GetX() - m_lastMouseX) / m_zoom;
        m_camY += (float)(event.GetY() - m_lastMouseY) / m_zoom;
        Refresh(false);
    }
    else {
        if (!m_editMode) {
            m_lastMouseX = event.GetX();
            m_lastMouseY = event.GetY();
            return;
        }

        float worldX = (event.GetX() / m_zoom) - m_camX;
        float worldY = (event.GetY() / m_zoom) - m_camY;

        if (m_snapGrid && m_gridSize >= 4 && !event.AltDown()) {
            worldX = std::round(worldX / (float)m_gridSize) * (float)m_gridSize;
            worldY = std::round(worldY / (float)m_gridSize) * (float)m_gridSize;
        }

        if (m_isDrawing) {
            m_drawEndX = worldX;
            m_drawEndY = worldY;
            Refresh(false);
        }
        else if (event.LeftIsDown() && m_draggedHandle != -1) {
            float dx = worldX - m_dragStartX;
            float dy = worldY - m_dragStartY;

            for (auto& btn : m_scene.buttons) {
                if (btn.id == m_selectedButtonId) {
                    float nx1 = m_origX1, ny1 = m_origY1, nx2 = m_origX2, ny2 = m_origY2;

                    if (m_draggedHandle == 0 || m_draggedHandle == 6 || m_draggedHandle == 7) nx1 += dx;
                    if (m_draggedHandle == 2 || m_draggedHandle == 3 || m_draggedHandle == 4) nx2 += dx;
                    if (m_draggedHandle == 0 || m_draggedHandle == 1 || m_draggedHandle == 2) ny1 += dy;
                    if (m_draggedHandle == 4 || m_draggedHandle == 5 || m_draggedHandle == 6) ny2 += dy;

                    if (event.ShiftDown()) {
                        float origW = m_origX2 - m_origX1;
                        float origH = m_origY2 - m_origY1;
                        if (origH != 0) {
                            float aspect = origW / origH;
                            float newW = nx2 - nx1;
                            float newH = ny2 - ny1;
                            if (std::abs(newW) > std::abs(newH * aspect)) {
                                float targetH = newW / aspect;
                                if (m_draggedHandle <= 2) ny1 = ny2 - targetH; else ny2 = ny1 + targetH;
                            }
                            else {
                                float targetW = newH * aspect;
                                if (m_draggedHandle == 0 || m_draggedHandle >= 6) nx1 = nx2 - targetW; else nx2 = nx1 + targetW;
                            }
                        }
                    }

                    if (event.AltDown()) {
                        if (nx1 != m_origX1) nx2 = m_origX2 - (nx1 - m_origX1);
                        else if (nx2 != m_origX2) nx1 = m_origX1 - (nx2 - m_origX2);

                        if (ny1 != m_origY1) ny2 = m_origY2 - (ny1 - m_origY1);
                        else if (ny2 != m_origY2) ny1 = m_origY1 - (ny2 - m_origY2);
                    }

                    btn.rectX1 = std::min(nx1, nx2); btn.rectX2 = std::max(nx1, nx2);
                    btn.rectY1 = std::min(ny1, ny2); btn.rectY2 = std::max(ny1, ny2);

                    m_hasUnsavedChanges = true;
                    Refresh(false);
                    break;
                }
            }
        }
        else if (event.LeftIsDown() && m_draggedButtonId != -1) {
            float dx = worldX - m_dragStartX;
            float dy = worldY - m_dragStartY;

            for (auto& btn : m_scene.buttons) {
                if (btn.id == m_draggedButtonId) {
                    btn.rectX1 += dx; btn.rectX2 += dx;
                    btn.rectY1 += dy; btn.rectY2 += dy;
                    m_hasUnsavedChanges = true;
                    break;
                }
            }
            m_dragStartX = worldX;
            m_dragStartY = worldY;
            Refresh(false);
        }
        else {
            int oldHover = m_hoveredButtonId;
            m_hoveredButtonId = -1;
            m_hoveredHandle = -1;

            for (const auto& btn : m_scene.buttons) {
                if (!btn.isVisible) continue;
                if (worldX >= btn.rectX1 && worldX <= btn.rectX2 &&
                    worldY >= btn.rectY1 && worldY <= btn.rectY2) {
                    m_hoveredButtonId = btn.id;
                    break;
                }
            }

            if (m_freeTransform && m_selectedButtonId != -1) {
                for (const auto& btn : m_scene.buttons) {
                    if (btn.id == m_selectedButtonId) {
                        m_hoveredHandle = GetHandleUnderMouse(worldX, worldY, btn);
                        if (m_hoveredHandle == 0 || m_hoveredHandle == 4) SetCursor(wxCURSOR_SIZENWSE);
                        else if (m_hoveredHandle == 2 || m_hoveredHandle == 6) SetCursor(wxCURSOR_SIZENESW);
                        else if (m_hoveredHandle == 1 || m_hoveredHandle == 5) SetCursor(wxCURSOR_SIZENS);
                        else if (m_hoveredHandle == 3 || m_hoveredHandle == 7) SetCursor(wxCURSOR_SIZEWE);
                        else SetCursor(wxCURSOR_ARROW);
                        break;
                    }
                }
            }
            else {
                SetCursor(wxCURSOR_ARROW);
            }

            if (oldHover != m_hoveredButtonId) Refresh(false);
        }
    }
    m_lastMouseX = event.GetX();
    m_lastMouseY = event.GetY();
}

// Renders the 800x600 menu frame, centered GFX backdrop, optional grid, hitboxes with labels/handles, and pixel rulers.
void MnuCanvas::OnPaint(wxPaintEvent& event) {
    wxAutoBufferedPaintDC dc(this);
    wxSize size = GetClientSize();

    if (m_needsCentering && size.GetWidth() > 50 && size.GetHeight() > 50) {
        m_camX = (size.GetWidth() - (800.0f * m_zoom)) / 2.0f;
        m_camY = (size.GetHeight() - (600.0f * m_zoom)) / 2.0f;
        m_needsCentering = false;
    }

    bool isDark = wxSystemSettings::GetAppearance().IsDark();
    dc.SetBackground(wxBrush(isDark ? wxColour(30, 30, 30) : wxColour(242, 244, 248)));
    dc.Clear();
    if (!m_isLoaded) return;

    auto gc = CreateGpuContext(dc);
    if (!gc) return;

    gc->SetAntialiasMode(wxANTIALIAS_DEFAULT);

    gc->PushState();
    gc->Scale(m_zoom, m_zoom);
    gc->Translate(m_camX, m_camY);

    // 1. 800x600 menu canvas & centered GFX backdrop
    gc->SetBrush(wxBrush(isDark ? wxColour(15, 15, 15) : wxColour(225, 228, 234)));
    gc->SetPen(wxPen(isDark ? wxColour(80, 80, 80) : wxColour(160, 165, 175), 2, wxPENSTYLE_DOT));
    gc->DrawRectangle(0, 0, 800, 600);

    if (m_bgBitmap.IsOk()) {
        int bgX = (800 - m_bgBitmap.GetWidth()) / 2;
        int bgY = (600 - m_bgBitmap.GetHeight()) / 2;
        gc->DrawBitmap(m_bgBitmap, bgX, bgY, m_bgBitmap.GetWidth(), m_bgBitmap.GetHeight());
    }

    // 2. Optional alignment grid
    if (m_showGrid && m_gridSize >= 4) {
        gc->SetPen(wxPen(wxColour(100, 100, 100, 50), 1, wxPENSTYLE_SOLID));

        wxGraphicsPath gridPath = gc->CreatePath();
        for (int x = 0; x <= 800; x += m_gridSize) {
            gridPath.MoveToPoint(x, 0);
            gridPath.AddLineToPoint(x, 600);
        }
        for (int y = 0; y <= 600; y += m_gridSize) {
            gridPath.MoveToPoint(0, y);
            gridPath.AddLineToPoint(800, y);
        }
        gc->StrokePath(gridPath);
    }

    // 3. Visible hitboxes, Free Transform handles, and auto-placed labels
    for (const auto& btn : m_scene.buttons) {
        if (!btn.isVisible) continue;
        int width = btn.rectX2 - btn.rectX1;
        int height = btn.rectY2 - btn.rectY1;

        if (btn.id == m_selectedButtonId) {
            gc->SetBrush(wxBrush(wxColour(0, 200, 255, 80)));
            gc->SetPen(wxPen(wxColour(0, 200, 255), 2));

            if (m_freeTransform) {
                float cx = (btn.rectX1 + btn.rectX2) / 2.0f;
                float cy = (btn.rectY1 + btn.rectY2) / 2.0f;
                float px[8] = { btn.rectX1, cx, btn.rectX2, btn.rectX2, btn.rectX2, cx, btn.rectX1, btn.rectX1 };
                float py[8] = { btn.rectY1, btn.rectY1, btn.rectY1, cy, btn.rectY2, btn.rectY2, btn.rectY2, cy };

                gc->SetBrush(wxBrush(wxColour(0, 200, 255, 100)));
                gc->SetPen(wxPen(wxColour(0, 200, 255), 1));
                float hs = 6.0f / m_zoom;
                for (int i = 0; i < 8; i++) gc->DrawRectangle(px[i] - hs / 2, py[i] - hs / 2, hs, hs);
            }
        }
        else if (btn.id == m_hoveredButtonId) {
            gc->SetBrush(wxBrush(wxColour(255, 200, 0, 80)));
            gc->SetPen(wxPen(wxColour(255, 200, 0), 2));
        }
        else if (btn.group == 1) {
            gc->SetBrush(wxBrush(wxColour(200, 50, 200, 60)));
            gc->SetPen(wxPen(wxColour(200, 50, 200), 1));
        }
        else {
            gc->SetBrush(wxBrush(wxColour(0, 255, 100, 15)));
            gc->SetPen(wxPen(wxColour(0, 255, 100), 1, wxPENSTYLE_DOT));
        }

        gc->DrawRectangle(btn.rectX1, btn.rectY1, width, height);

        gc->SetFont(wxFont(9, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_NORMAL), *wxWHITE);
        double textW, textH;
        gc->GetTextExtent(btn.name, &textW, &textH);
        double drawX = btn.rectX1 + 2;
        double drawY = btn.rectY1 + 2;

        // Place label above the box with a dark pill if it is wider than the hitbox
        if (textW > (width - 4)) {
            drawY = btn.rectY1 - textH - 2;
            gc->SetBrush(wxBrush(wxColour(0, 0, 0, 180)));
            gc->SetPen(wxPen(wxColour(0, 0, 0, 0)));
            gc->DrawRectangle(drawX - 2, drawY - 1, textW + 4, textH + 2);
        }
        gc->DrawText(btn.name, drawX, drawY);
    }

    // 4. Draft rectangle while drawing a new hitbox
    if (m_isDrawing) {
        gc->SetBrush(wxBrush(wxColour(50, 255, 50, 80)));
        gc->SetPen(wxPen(wxColour(50, 255, 50), 2, wxPENSTYLE_DOT));
        int x = std::min(m_drawStartX, m_drawEndX);
        int y = std::min(m_drawStartY, m_drawEndY);
        int w = std::abs(m_drawEndX - m_drawStartX);
        int h = std::abs(m_drawEndY - m_drawStartY);
        gc->DrawRectangle(x, y, w, h);
    }

    gc->PopState();

    // 5. Screen-space top and left pixel rulers
    int rulerSize = 20;
    gc->SetBrush(wxBrush(isDark ? wxColour(45, 45, 45) : wxColour(235, 237, 240)));
    gc->SetPen(wxPen(isDark ? wxColour(30, 30, 30) : wxColour(195, 200, 208), 1));
    gc->DrawRectangle(0, 0, size.GetWidth(), rulerSize);
    gc->DrawRectangle(0, 0, rulerSize, size.GetHeight());
    gc->DrawRectangle(0, 0, rulerSize, rulerSize);

    gc->SetPen(wxPen(isDark ? wxColour(180, 180, 180) : wxColour(110, 115, 125), 1));
    gc->SetFont(wxFont(7, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_NORMAL),
        isDark ? wxColour(200, 200, 200) : wxColour(55, 60, 68));

    int step = 10;
    if (m_zoom < 0.4f) step = 50;
    if (m_zoom < 0.15f) step = 100;

    int startWorldX = (int)(-m_camX) / step * step - 100;
    int endWorldX = (int)((size.GetWidth() / m_zoom) - m_camX) / step * step + 100;
    int startWorldY = (int)(-m_camY) / step * step - 100;
    int endWorldY = (int)((size.GetHeight() / m_zoom) - m_camY) / step * step + 100;

    for (int worldX = startWorldX; worldX <= endWorldX; worldX += step) {
        float screenX = (worldX + m_camX) * m_zoom;
        if (screenX > rulerSize) {
            int tickLen = (worldX % 100 == 0) ? rulerSize : ((worldX % 50 == 0) ? 10 : 5);
            gc->StrokeLine(screenX, rulerSize - tickLen, screenX, rulerSize);
            if (worldX % 100 == 0) gc->DrawText(std::to_string(worldX), screenX + 3, 2);
        }
    }
    for (int worldY = startWorldY; worldY <= endWorldY; worldY += step) {
        float screenY = (worldY + m_camY) * m_zoom;
        if (screenY > rulerSize) {
            int tickLen = (worldY % 100 == 0) ? rulerSize : ((worldY % 50 == 0) ? 10 : 5);
            gc->StrokeLine(rulerSize - tickLen, screenY, rulerSize, screenY);
            if (worldY % 100 == 0) gc->DrawText(std::to_string(worldY), 2, screenY + 2);
        }
    }
}
#include "DskCanvas.h"
#include <wx/dcbuffer.h>
#include <wx/graphics.h>

// Initializes the double-buffered DSK viewport and binds paint, camera, mouse, and keyboard events.
DskCanvas::DskCanvas(wxWindow* parent)
    : wxPanel(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxFULL_REPAINT_ON_RESIZE | wxWANTS_CHARS)
{
    SetBackgroundStyle(wxBG_STYLE_PAINT);
    SetDoubleBuffered(true);

    Bind(wxEVT_PAINT, &DskCanvas::OnPaint, this);
    Bind(wxEVT_SIZE, &DskCanvas::OnSize, this);

    Bind(wxEVT_MOUSEWHEEL, &DskCanvas::OnMouseWheel, this);
    Bind(wxEVT_MIDDLE_DOWN, &DskCanvas::OnMiddleDown, this);
    Bind(wxEVT_MIDDLE_UP, &DskCanvas::OnMiddleUp, this);
    Bind(wxEVT_MOTION, &DskCanvas::OnMouseMotion, this);

    Bind(wxEVT_LEFT_DOWN, &DskCanvas::OnLeftDown, this);
    Bind(wxEVT_LEFT_UP, &DskCanvas::OnLeftUp, this);
    Bind(wxEVT_KEY_DOWN, &DskCanvas::OnKeyDown, this);
}

// Zooms toward/away from the mouse cursor by adjusting pan offsets to keep the world point under the cursor fixed.
void DskCanvas::OnMouseWheel(wxMouseEvent& event) {
    float oldZoom = m_zoom;

    if (event.GetWheelRotation() > 0) m_zoom *= 1.1f;
    else m_zoom /= 1.1f;

    wxPoint mousePos = event.GetPosition();
    float worldX = (mousePos.x - m_panX) / oldZoom;
    float worldY = (mousePos.y - m_panY) / oldZoom;

    m_panX = mousePos.x - (worldX * m_zoom);
    m_panY = mousePos.y - (worldY * m_zoom);

    Refresh();
}

// Begins middle-button camera panning and captures the mouse so panning continues outside window bounds.
void DskCanvas::OnMiddleDown(wxMouseEvent& event) {
    m_isPanning = true;
    m_lastMousePos = event.GetPosition();
    CaptureMouse();
}

void DskCanvas::OnMiddleUp(wxMouseEvent& event) {
    if (m_isPanning) {
        m_isPanning = false;
        if (HasCapture()) ReleaseMouse();
    }
}

// Resets the loaded scene, disables Edit Mode, and restores default visibility for all 5 zones.
void DskCanvas::ClearCanvas() {
    m_scene = DskScene();
    m_isLoaded = false;
    m_isEditMode = false;
    for (int i = 0; i < 5; i++) m_zoneVis[i] = true;
    Refresh();
}

void DskCanvas::LoadDskScene(const DskScene& scene) {
    m_scene = scene;
    m_isLoaded = true;
    for (int i = 0; i < 5; i++) m_zoneVis[i] = true;
    Refresh();
}

void DskCanvas::SetZoneVisibility(int zoneIndex, bool isVisible) {
    if (zoneIndex >= 0 && zoneIndex < 5) {
        m_zoneVis[zoneIndex] = isVisible;
        Refresh();
    }
}

void DskCanvas::OnSize(wxSizeEvent& event) {
    Refresh();
    event.Skip();
}

// Renders a translucent UI zone rectangle with its label and pixel dimensions (WxH).
void DskCanvas::DrawZone(wxGraphicsContext* gc, const wxRect2DDouble& rect, const wxString& label, const wxColour& color, float offsetX, float offsetY) {
    if (rect.m_width <= 0 || rect.m_height <= 0) return;

    gc->SetBrush(wxBrush(wxColour(color.Red(), color.Green(), color.Blue(), 80)));
    gc->SetPen(wxPen(color, 2));

    float x = offsetX + rect.m_x;
    float y = offsetY + rect.m_y;

    gc->DrawRectangle(x, y, rect.m_width, rect.m_height);

    bool isDark = wxSystemSettings::GetAppearance().IsDark();
    gc->SetFont(wxFont(9, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD),
        isDark ? *wxWHITE : wxColour(25, 30, 40));
    gc->DrawText(label, x + 5, y + 5);

    gc->SetFont(wxFont(8, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_NORMAL),
        isDark ? wxColour(200, 200, 200) : wxColour(65, 70, 80));
    gc->DrawText(wxString::Format("%.0fx%.0f", rect.m_width, rect.m_height), x + 5, y + 20);
}

void DskCanvas::SetWhiteBackground(bool isWhite) {
    m_bgWhite = isWhite;
    Refresh();
}

// Renders the centered 640x480 logical game screen, optional alignment grid, visible UI zones, and selection/transform handles.
void DskCanvas::OnPaint(wxPaintEvent& event) {
    wxAutoBufferedPaintDC dc(this);
    wxSize size = GetClientSize();

    bool isDark = wxSystemSettings::GetAppearance().IsDark();
    dc.SetBackground(wxBrush(isDark ? wxColour(30, 30, 32) : wxColour(242, 244, 248)));
    dc.Clear();
    if (!m_isLoaded) return;

    wxGraphicsContext* gc = wxGraphicsContext::Create(dc);
    if (!gc) return;

    gc->Translate(m_panX, m_panY);
    gc->Scale(m_zoom, m_zoom);

    // Center the 640x480 logical game screen within the viewport
    float screenW = 640.0f;
    float screenH = 480.0f;
    float offsetX = (size.GetWidth() - screenW) / 2.0f;
    float offsetY = (size.GetHeight() - screenH) / 2.0f;

    if (m_bgWhite || !isDark) {
        gc->SetBrush(wxBrush(wxColour(255, 255, 255)));
        gc->SetPen(wxPen(wxColour(170, 175, 185), 2, wxPENSTYLE_DOT));
        gc->SetFont(wxFont(14, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), wxColour(150, 155, 165));
    }
    else {
        gc->SetBrush(wxBrush(wxColour(15, 15, 15)));
        gc->SetPen(wxPen(wxColour(100, 100, 100), 2, wxPENSTYLE_DOT));
        gc->SetFont(wxFont(14, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), wxColour(80, 80, 80));
    }

    gc->DrawRectangle(offsetX, offsetY, screenW, screenH);
    gc->DrawText("Logická Herní Obrazovka (640x480)", offsetX + 200, offsetY + 230);

    // Alignment grid overlay
    if (m_showGrid && m_gridSize > 0) {
        gc->SetPen(wxPen(wxColour(150, 150, 150, 60), 1, wxPENSTYLE_SOLID));
        for (float x = 0; x <= screenW; x += m_gridSize) {
            gc->StrokeLine(offsetX + x, offsetY, offsetX + x, offsetY + screenH);
        }
        for (float y = 0; y <= screenH; y += m_gridSize) {
            gc->StrokeLine(offsetX, offsetY + y, offsetX + screenW, offsetY + y);
        }
    }

    // Draw visible interface zones (extendedBar drawn behind topBar)
    if (m_zoneVis[1]) DrawZone(gc, m_scene.extendedBar, "1. Lišta detekce inventáře", wxColour(100, 100, 255), offsetX, offsetY);
    if (m_zoneVis[0]) DrawZone(gc, m_scene.topBar, "0. Lišta inventáře", wxColour(60, 180, 100), offsetX, offsetY);
    if (m_zoneVis[2]) DrawZone(gc, m_scene.leftZone, "2. Levý okraj", wxColour(255, 150, 50), offsetX, offsetY);
    if (m_zoneVis[3]) DrawZone(gc, m_scene.rightZone, "3. Pravý okraj", wxColour(255, 80, 80), offsetX, offsetY);
    if (m_zoneVis[4]) DrawZone(gc, m_scene.bottomZone, "4. Lišta při sebrání předmětu", wxColour(200, 50, 200), offsetX, offsetY);

    // Selection highlight and 8 Free Transform resize handles (clockwise from top-left)
    if (m_isEditMode && m_selectedZone != -1 && m_zoneVis[m_selectedZone]) {
        wxRect2DDouble* selZone = GetZoneByIndex(m_selectedZone);
        if (selZone) {
            gc->SetPen(wxPen(wxColour(0, 200, 255), 2, wxPENSTYLE_SOLID));
            gc->SetBrush(*wxTRANSPARENT_BRUSH);
            gc->DrawRectangle(offsetX + selZone->m_x, offsetY + selZone->m_y, selZone->m_width, selZone->m_height);

            if (m_freeTransform) {
                float cx = offsetX + selZone->m_x + selZone->m_width / 2.0f;
                float cy = offsetY + selZone->m_y + selZone->m_height / 2.0f;
                float px[8] = {
                    (float)(offsetX + selZone->m_x), cx, (float)(offsetX + selZone->m_x + selZone->m_width),
                    (float)(offsetX + selZone->m_x + selZone->m_width), (float)(offsetX + selZone->m_x + selZone->m_width),
                    cx, (float)(offsetX + selZone->m_x), (float)(offsetX + selZone->m_x)
                };
                float py[8] = {
                    (float)(offsetY + selZone->m_y), (float)(offsetY + selZone->m_y), (float)(offsetY + selZone->m_y),
                    cy, (float)(offsetY + selZone->m_y + selZone->m_height), (float)(offsetY + selZone->m_y + selZone->m_height),
                    (float)(offsetY + selZone->m_y + selZone->m_height), cy
                };

                gc->SetBrush(wxBrush(wxColour(0, 200, 255, 100)));
                gc->SetPen(wxPen(wxColour(0, 200, 255), 1));
                float hs = 6.0f / m_zoom;
                for (int i = 0; i < 8; i++) gc->DrawRectangle(px[i] - hs / 2, py[i] - hs / 2, hs, hs);
            }
        }
    }
    delete gc;
}

// Maps a zone index (0..4) to its corresponding rectangle in m_scene.
wxRect2DDouble* DskCanvas::GetZoneByIndex(int index) {
    switch (index) {
    case 0: return &m_scene.topBar;
    case 1: return &m_scene.extendedBar;
    case 2: return &m_scene.leftZone;
    case 3: return &m_scene.rightZone;
    case 4: return &m_scene.bottomZone;
    default: return nullptr;
    }
}

// Hit-tests Free Transform handles first, then visible UI zones (top-most first) to start dragging.
void DskCanvas::OnLeftDown(wxMouseEvent& event) {
    if (!m_isEditMode || !m_isLoaded) return;
    SetFocus();

    m_preDragScene = m_scene;

    wxPoint pos = event.GetPosition();
    float worldX = (pos.x - m_panX) / m_zoom;
    float worldY = (pos.y - m_panY) / m_zoom;

    wxSize size = GetClientSize();
    float offsetX = (size.GetWidth() - 640.0f) / 2.0f;
    float offsetY = (size.GetHeight() - 480.0f) / 2.0f;
    float logicX = worldX - offsetX;
    float logicY = worldY - offsetY;

    // 1. Check Free Transform resize handles on the currently selected zone
    if (m_freeTransform && m_selectedZone != -1 && m_zoneVis[m_selectedZone]) {
        wxRect2DDouble* selZone = GetZoneByIndex(m_selectedZone);
        if (selZone) {
            m_draggedHandle = GetHandleUnderMouse(logicX, logicY, *selZone);
            if (m_draggedHandle != -1) {
                m_isDragging = true;
                m_dragStartX = logicX;
                m_dragStartY = logicY;
                m_origX1 = selZone->m_x;
                m_origY1 = selZone->m_y;
                m_origX2 = selZone->m_x + selZone->m_width;
                m_origY2 = selZone->m_y + selZone->m_height;
                return;
            }
        }
    }

    // 2. Select and begin dragging a visible zone
    int previousZone = m_selectedZone;
    m_selectedZone = -1;
    m_draggedHandle = -1;
    m_isMoved = false;

    for (int i = 4; i >= 0; i--) {
        if (!m_zoneVis[i]) continue;
        wxRect2DDouble* zone = GetZoneByIndex(i);
        if (zone && zone->Contains(wxPoint2DDouble(logicX, logicY))) {
            m_selectedZone = i;
            m_isDragging = true;
            m_dragOffset.m_x = logicX - zone->m_x;
            m_dragOffset.m_y = logicY - zone->m_y;

            if (previousZone != m_selectedZone && cb_PushHistory) {
                cb_PushHistory(m_preDragScene, m_scene, "Výběr vrstvy");
            }
            break;
        }
    }

    if (cb_ZoneSelected) cb_ZoneSelected(m_selectedZone);
    Refresh();
}

// Nudges the selected zone with arrow keys (1px, or gridSize when Shift is held) and pushes to undo history.
void DskCanvas::OnCharHook(wxKeyEvent& event) {
    if (!m_isEditMode || m_selectedZone == -1) {
        event.Skip();
        return;
    }

    int key = event.GetKeyCode();
    if (key == WXK_UP || key == WXK_DOWN || key == WXK_LEFT || key == WXK_RIGHT) {
        DskScene oldScene = m_scene;

        wxRect2DDouble* zone = GetZoneByIndex(m_selectedZone);
        if (zone) {
            float step = event.ShiftDown() ? (m_gridSize > 0 ? m_gridSize : 10.0f) : 1.0f;

            if (key == WXK_UP) zone->m_y -= step;
            if (key == WXK_DOWN) zone->m_y += step;
            if (key == WXK_LEFT) zone->m_x -= step;
            if (key == WXK_RIGHT) zone->m_x += step;

            m_hasUnsavedChanges = true;
            Refresh(false);

            if (cb_PushHistory) cb_PushHistory(oldScene, m_scene, "Přesun vrstvy (Šipky)");
        }
        return;
    }
    event.Skip();
}

// Finalizes an active drag or resize and records an undo command only if the zone actually moved.
void DskCanvas::OnLeftUp(wxMouseEvent& event) {
    if (m_isDragging) {
        m_isDragging = false;

        if (m_isMoved) {
            std::string actionName = (m_draggedHandle != -1) ? "Změna velikosti vrstvy" : "Přesun vrstvy (Myš)";
            if (cb_PushHistory) cb_PushHistory(m_preDragScene, m_scene, actionName);
        }
        m_draggedHandle = -1;
        m_isMoved = false;
    }
}

// Handles middle-button panning, Free Transform resizing (Shift = aspect lock, Alt = scale from center),
// standard zone dragging (with optional grid snap), and resize cursor feedback on hover.
void DskCanvas::OnMouseMotion(wxMouseEvent& event) {
    if (m_isPanning && event.Dragging() && event.MiddleIsDown()) {
        wxPoint currentPos = event.GetPosition();
        m_panX += (currentPos.x - m_lastMousePos.x);
        m_panY += (currentPos.y - m_lastMousePos.y);
        m_lastMousePos = currentPos;
        Refresh();
    }
    else if (m_isEditMode && m_isDragging && event.LeftIsDown() && m_selectedZone != -1) {
        float worldX = (event.GetX() - m_panX) / m_zoom;
        float worldY = (event.GetY() - m_panY) / m_zoom;

        wxSize size = GetClientSize();
        float offsetX = (size.GetWidth() - 640.0f) / 2.0f;
        float offsetY = (size.GetHeight() - 480.0f) / 2.0f;
        float logicX = worldX - offsetX;
        float logicY = worldY - offsetY;

        wxRect2DDouble* zone = GetZoneByIndex(m_selectedZone);
        if (zone) {
            m_isMoved = true;

            if (m_draggedHandle != -1) {
                // Free Transform handle resize (Alt temporarily bypasses grid snap)
                if (m_snapGrid && m_gridSize > 0 && !event.AltDown()) {
                    logicX = std::round(logicX / m_gridSize) * m_gridSize;
                    logicY = std::round(logicY / m_gridSize) * m_gridSize;
                }

                float dx = logicX - m_dragStartX;
                float dy = logicY - m_dragStartY;

                float nx1 = m_origX1, ny1 = m_origY1, nx2 = m_origX2, ny2 = m_origY2;

                if (m_draggedHandle == 0 || m_draggedHandle == 6 || m_draggedHandle == 7) nx1 += dx;
                if (m_draggedHandle == 2 || m_draggedHandle == 3 || m_draggedHandle == 4) nx2 += dx;
                if (m_draggedHandle == 0 || m_draggedHandle == 1 || m_draggedHandle == 2) ny1 += dy;
                if (m_draggedHandle == 4 || m_draggedHandle == 5 || m_draggedHandle == 6) ny2 += dy;

                // Shift constrains aspect ratio during resize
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

                // Alt mirrors the resize symmetrically around the original center
                if (event.AltDown()) {
                    if (nx1 != m_origX1) nx2 = m_origX2 - (nx1 - m_origX1);
                    else if (nx2 != m_origX2) nx1 = m_origX1 - (nx2 - m_origX2);

                    if (ny1 != m_origY1) ny2 = m_origY2 - (ny1 - m_origY1);
                    else if (ny2 != m_origY2) ny1 = m_origY1 - (ny2 - m_origY2);
                }

                zone->m_x = std::min(nx1, nx2);
                zone->m_y = std::min(ny1, ny2);
                zone->m_width = std::max(1.0, static_cast<double>(std::max(nx1, nx2)) - zone->m_x);
                zone->m_height = std::max(1.0, static_cast<double>(std::max(ny1, ny2)) - zone->m_y);
            }
            else {
                // Standard zone translation
                float newX = logicX - m_dragOffset.m_x;
                float newY = logicY - m_dragOffset.m_y;

                if (m_snapGrid && m_gridSize > 0 && !event.AltDown()) {
                    newX = std::round(newX / m_gridSize) * m_gridSize;
                    newY = std::round(newY / m_gridSize) * m_gridSize;
                }

                zone->m_x = newX;
                zone->m_y = newY;
            }

            m_hasUnsavedChanges = true;
            Refresh(false);
        }
    }
    else {
        // Update mouse cursor when hovering over Free Transform resize handles
        float worldX = (event.GetX() - m_panX) / m_zoom;
        float worldY = (event.GetY() - m_panY) / m_zoom;
        wxSize size = GetClientSize();
        float offsetX = (size.GetWidth() - 640.0f) / 2.0f;
        float offsetY = (size.GetHeight() - 480.0f) / 2.0f;

        if (m_freeTransform && m_selectedZone != -1 && m_zoneVis[m_selectedZone]) {
            wxRect2DDouble* zone = GetZoneByIndex(m_selectedZone);
            if (zone) {
                m_hoveredHandle = GetHandleUnderMouse(worldX - offsetX, worldY - offsetY, *zone);
                if (m_hoveredHandle == 0 || m_hoveredHandle == 4) SetCursor(wxCURSOR_SIZENWSE);
                else if (m_hoveredHandle == 2 || m_hoveredHandle == 6) SetCursor(wxCURSOR_SIZENESW);
                else if (m_hoveredHandle == 1 || m_hoveredHandle == 5) SetCursor(wxCURSOR_SIZENS);
                else if (m_hoveredHandle == 3 || m_hoveredHandle == 7) SetCursor(wxCURSOR_SIZEWE);
                else SetCursor(wxCURSOR_ARROW);
            }
        }
        else {
            SetCursor(wxCURSOR_ARROW);
        }
    }
    m_lastMousePos = event.GetPosition();
}

// Nudges the selected zone with arrow keys (respecting grid snap unless Alt is held) and records undo history.
void DskCanvas::OnKeyDown(wxKeyEvent& event) {
    if (!m_isEditMode || m_selectedZone == -1) {
        event.Skip();
        return;
    }

    int key = event.GetKeyCode();
    if (key == WXK_UP || key == WXK_DOWN || key == WXK_LEFT || key == WXK_RIGHT) {
        DskScene oldScene = m_scene;

        wxRect2DDouble* zone = GetZoneByIndex(m_selectedZone);
        if (zone) {
            float step = 1.0f;
            if (m_snapGrid && m_gridSize > 0 && !event.AltDown()) {
                step = (float)m_gridSize;
            }
            else {
                step = event.ShiftDown() ? (m_gridSize > 0 ? (float)m_gridSize : 10.0f) : 1.0f;
            }

            if (key == WXK_UP) zone->m_y -= step;
            if (key == WXK_DOWN) zone->m_y += step;
            if (key == WXK_LEFT) zone->m_x -= step;
            if (key == WXK_RIGHT) zone->m_x += step;

            m_hasUnsavedChanges = true;
            Refresh(false);

            if (cb_PushHistory) cb_PushHistory(oldScene, m_scene, "Přesun vrstvy (Šipky)");
        }
        return;
    }
    event.Skip();
}

// Returns the index (0..7, clockwise from top-left) of the Free Transform handle under (logicX, logicY), or -1.
int DskCanvas::GetHandleUnderMouse(float logicX, float logicY, const wxRect2DDouble& rect) {
    if (!m_freeTransform) return -1;
    float hs = 5.0f / m_zoom;
    float cx = rect.m_x + rect.m_width / 2.0f;
    float cy = rect.m_y + rect.m_height / 2.0f;

    struct Handle { int id; float x; float y; };
    Handle handles[8] = {
        { 0, rect.m_x, rect.m_y },{ 1, cx, rect.m_y },{ 2, rect.m_x + rect.m_width, rect.m_y },
        { 3, rect.m_x + rect.m_width, cy },{ 4, rect.m_x + rect.m_width, rect.m_y + rect.m_height },
        { 5, cx, rect.m_y + rect.m_height },{ 6, rect.m_x, rect.m_y + rect.m_height },{ 7, rect.m_x, cy }
    };

    for (const auto& h : handles) {
        if (logicX >= h.x - hs && logicX <= h.x + hs && logicY >= h.y - hs && logicY <= h.y + hs)
            return h.id;
    }
    return -1;
}
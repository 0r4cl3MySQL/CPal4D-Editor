#include "LevCanvas.h"
#include <wx/dcbuffer.h>
#include <wx/graphics.h>
#include <algorithm>
#include <cmath>

// Initializes the double-buffered LEV viewport and binds paint, zoom, pan, and click/drag events.
LevCanvas::LevCanvas(wxWindow* parent) : wxPanel(parent, wxID_ANY) {
    SetBackgroundStyle(wxBG_STYLE_PAINT);
    SetDoubleBuffered(true);

    Bind(wxEVT_PAINT, &LevCanvas::OnPaint, this);
    Bind(wxEVT_SIZE, &LevCanvas::OnSize, this);
    Bind(wxEVT_MOUSEWHEEL, &LevCanvas::OnMouseWheel, this);
    Bind(wxEVT_MOTION, &LevCanvas::OnMouseDrag, this);
    Bind(wxEVT_LEFT_DOWN, &LevCanvas::OnMouseLeftDown, this);
    Bind(wxEVT_LEFT_UP, &LevCanvas::OnMouseLeftUp, this);
    Bind(wxEVT_RIGHT_DOWN, &LevCanvas::OnMouseRightDown, this);
}

// Resets scene data, cached sprite bitmaps, grid tuning defaults, selection, and camera state.
void LevCanvas::ClearCanvas() {
    m_scene = LevScene();
    m_walls.clear();
    m_backgrounds.clear();
    m_extraGfx.clear();
    m_cachedMaze = wxBitmap();
    m_bgIndex = 0;

    m_gridW = 38; m_gridH = 20; m_dataOffset = 6; m_tileSize = 16;
    m_entStride = 3; m_entIdOffset = 1; m_entXOffset = -1; m_entYOffset = -1;
    m_playerStartX = 1; m_playerStartY = 1;

    m_showBackground = true; m_showLogicalWalls = true; m_showLogicalPaths = true; m_showEntities = true;
    m_isEditMode = false; m_isDraggingEdit = false; m_selectedEntityIdx = -1;
    m_hoverCell = wxPoint(-1, -1); m_rectStart = wxPoint(-1, -1);

    m_gridOffsetX = 0.0f; m_gridOffsetY = -20.0f;
    m_zoom = 1.0f; m_camX = 0.0f; m_camY = 0.0f;
    Refresh();
}

// Loads a decoded LevScene, converts wall/background/entity images to bitmaps, and builds the maze cache.
void LevCanvas::LoadLevScene(const LevScene& scene, const std::vector<wxImage>& walls, const std::vector<wxImage>& backgrounds, const std::map<std::string, std::vector<wxImage>>& extraGfx) {
    ClearCanvas();
    m_scene = scene;

    for (const auto& img : walls) m_walls.push_back(wxBitmap(img));
    for (const auto& img : backgrounds) m_backgrounds.push_back(wxBitmap(img));
    for (const auto& pair : extraGfx) {
        for (const auto& img : pair.second) m_extraGfx[pair.first].push_back(wxBitmap(img));
    }

    m_dataOffset = m_scene.isTextFormat ? 0 : 6;
    m_playerStartX = 1;
    m_playerStartY = 1;

    BuildMazeCache();
    Refresh();
}

void LevCanvas::RebuildAndRefresh() {
    m_scene.RebuildRawData();
    BuildMazeCache();
    Refresh(false);
}

// Computes the width and height (in grid tiles) of a wall or entity sprite from its decoded bitmap size.
void LevCanvas::GetEntityTileFootprint(uint8_t id, int& outW, int& outH) const {
    outW = 1; outH = 1;
    int ts = std::max(1, m_tileSize);
    auto fromBmp = [&](const wxBitmap& b) {
        if (b.IsOk()) {
            outW = std::max(1, (int)std::round(b.GetWidth() / (float)ts));
            outH = std::max(1, (int)std::round(b.GetHeight() / (float)ts));
        }
        };

    if (id == 100 && m_extraGfx.count("houba.gfx") && !m_extraGfx.at("houba.gfx").empty()) fromBmp(m_extraGfx.at("houba.gfx")[0]);
    else if (id == 101 && m_extraGfx.count("koule.gfx") && m_extraGfx.at("koule.gfx").size() > 11) fromBmp(m_extraGfx.at("koule.gfx")[11]);
    else if (id == 102 && m_extraGfx.count("koule.gfx") && !m_extraGfx.at("koule.gfx").empty()) fromBmp(m_extraGfx.at("koule.gfx")[0]);
    else if (id == 103 && m_extraGfx.count("zaba.gfx") && !m_extraGfx.at("zaba.gfx").empty()) fromBmp(m_extraGfx.at("zaba.gfx")[0]);
    else if (id == 104 && m_extraGfx.count("slepice.gfx") && !m_extraGfx.at("slepice.gfx").empty()) fromBmp(m_extraGfx.at("slepice.gfx")[0]);
    else {
        int frameIdx = (int)id - m_entIdOffset;
        if (frameIdx >= 0 && frameIdx < (int)m_walls.size()) fromBmp(m_walls[frameIdx]);
    }
}

// Converts screen pixel coordinates into 0-based maze grid coordinates.
void LevCanvas::ScreenToGrid(int sx, int sy, int& outX, int& outY) const {
    float cx = GetClientSize().GetWidth() / 2.0f;
    float cy = GetClientSize().GetHeight() / 2.0f;
    float mx = (sx - cx) / m_zoom - m_camX;
    float my = (sy - cy) / m_zoom - m_camY;
    float offsetX = -(m_gridW * m_tileSize) / 2.0f + m_gridOffsetX;
    float offsetY = -(m_gridH * m_tileSize) / 2.0f + m_gridOffsetY;
    outX = (int)std::floor((mx - offsetX) / m_tileSize);
    outY = (int)std::floor((my - offsetY) / m_tileSize);
}

// Pre-renders the logical wall (orange) and walkable path (green) cells into m_cachedMaze for fast repainting.
void LevCanvas::BuildMazeCache() {
    if (m_gridW <= 0 || m_gridH <= 0 || m_tileSize <= 0 || m_scene.rawData.empty()) {
        m_cachedMaze = wxBitmap();
        return;
    }

    int pW = m_gridW * m_tileSize;
    int pH = m_gridH * m_tileSize;

    wxImage transImg(pW, pH);
    transImg.InitAlpha();
    memset(transImg.GetAlpha(), 0, pW * pH);
    memset(transImg.GetData(), 0, pW * pH * 3);
    m_cachedMaze = wxBitmap(transImg);

    wxMemoryDC memDC;
    memDC.SelectObject(m_cachedMaze);
    wxGraphicsContext* gc = wxGraphicsContext::Create(memDC);
    if (!gc) { memDC.SelectObject(wxNullBitmap); return; }

    gc->SetAntialiasMode(wxANTIALIAS_NONE);
    gc->SetInterpolationQuality(wxINTERPOLATION_NONE);

    wxBrush wallBrush(wxColour(255, 128, 0, 80));
    wxPen wallPen(wxColour(255, 128, 0, 150), 1.0f);
    wxBrush pathBrush(wxColour(50, 255, 50, 20));
    wxPen pathPen(wxColour(50, 255, 50, 40), 1.0f);

    for (int y = 0; y < m_gridH; y++) {
        for (int x = 0; x < m_gridW; x++) {
            size_t memIndex = m_dataOffset + (y * m_gridW) + x;
            if (memIndex >= m_scene.rawData.size()) break;

            uint8_t tileId = m_scene.rawData[memIndex];
            float tx = x * m_tileSize;
            float ty = y * m_tileSize;

            if (tileId == 0 && m_showLogicalWalls) {
                gc->SetBrush(wallBrush); gc->SetPen(wallPen);
                gc->DrawRectangle(tx, ty, m_tileSize, m_tileSize);
            }
            else if (tileId == 1 && m_showLogicalPaths) {
                gc->SetBrush(pathBrush); gc->SetPen(pathPen);
                gc->DrawRectangle(tx, ty, m_tileSize, m_tileSize);
            }
        }
    }

    gc->SetBrush(*wxTRANSPARENT_BRUSH);
    gc->SetPen(wxPen(wxColour(255, 255, 0, 150), 2.0f));
    gc->DrawRectangle(0, 0, pW, pH);

    delete gc;
    memDC.SelectObject(wxNullBitmap);
}

void LevCanvas::OnSize(wxSizeEvent& event) { Refresh(); event.Skip(); }

// Zooms toward/away from the mouse cursor around the viewport center.
void LevCanvas::OnMouseWheel(wxMouseEvent& event) {
    float oldZoom = m_zoom;
    m_zoom *= (event.GetWheelRotation() > 0) ? 1.1f : 0.9f;
    m_zoom = std::clamp(m_zoom, 0.1f, 15.0f);

    wxSize size = GetClientSize();
    float cx = size.GetWidth() / 2.0f, cy = size.GetHeight() / 2.0f;
    float mx = event.GetX() - cx, my = event.GetY() - cy;
    float worldX = (mx / oldZoom) - m_camX, worldY = (my / oldZoom) - m_camY;
    m_camX = (mx / m_zoom) - worldX;
    m_camY = (my / m_zoom) - worldY;
    Refresh(false);
}

void LevCanvas::OnMouseLeftDown(wxMouseEvent& event) {
    SetFocus();
    m_lastX = event.GetX(); m_lastY = event.GetY();
    if (m_isEditMode && !m_scene.isTextFormat) {
        int gX, gY;
        ScreenToGrid(event.GetX(), event.GetY(), gX, gY);
        m_hoverCell = wxPoint(gX, gY);
        m_rectStart = wxPoint(gX, gY);
        m_isDraggingEdit = true;
        if (cb_OnCanvasAction) cb_OnCanvasAction(gX, gY, false, false);
        Refresh(false);
        return;
    }
    event.Skip();
}

void LevCanvas::OnMouseLeftUp(wxMouseEvent& event) {
    if (m_isEditMode && m_isDraggingEdit) {
        m_isDraggingEdit = false;
        int gX, gY;
        ScreenToGrid(event.GetX(), event.GetY(), gX, gY);
        if (cb_OnCanvasMouseUp) cb_OnCanvasMouseUp(gX, gY);
        m_rectStart = wxPoint(-1, -1);
        Refresh(false);
        return;
    }
    event.Skip();
}

void LevCanvas::OnMouseRightDown(wxMouseEvent& event) {
    SetFocus();
    m_lastX = event.GetX(); m_lastY = event.GetY();
    if (m_isEditMode && !m_scene.isTextFormat) {
        int gX, gY;
        ScreenToGrid(event.GetX(), event.GetY(), gX, gY);
        if (cb_OnCanvasAction) cb_OnCanvasAction(gX, gY, true, false);
        Refresh(false);
    }
    event.Skip();
}

// Handles camera panning, edit-mode brush/entity dragging, view-mode grid offset dragging, and status bar readout.
void LevCanvas::OnMouseDrag(wxMouseEvent& event) {
    if (event.MiddleIsDown() || (!m_isEditMode && event.RightIsDown())) {
        if (m_lastX != -1 && m_lastY != -1) {
            m_camX += (float)(event.GetX() - m_lastX) / m_zoom;
            m_camY += (float)(event.GetY() - m_lastY) / m_zoom;
            Refresh(false);
        }
    }
    else if (m_isEditMode && !m_scene.isTextFormat) {
        int gX, gY;
        ScreenToGrid(event.GetX(), event.GetY(), gX, gY);
        bool changed = (m_hoverCell.x != gX || m_hoverCell.y != gY);
        m_hoverCell = wxPoint(gX, gY);
        if (event.LeftIsDown() && m_isDraggingEdit && changed) {
            if (cb_OnCanvasAction) cb_OnCanvasAction(gX, gY, false, true);
            Refresh(false);
        }
        else if (changed) {
            Refresh(false);
        }
    }
    else if (event.LeftIsDown()) {
        if (m_lastX != -1 && m_lastY != -1) {
            m_gridOffsetX += (float)(event.GetX() - m_lastX) / m_zoom;
            m_gridOffsetY += (float)(event.GetY() - m_lastY) / m_zoom;
            Refresh(false);
        }
    }

    // Update parent frame status bar with hovered grid cell coordinates and logical wall/path value
    if (m_gridW > 0 && m_gridH > 0 && !m_scene.rawData.empty() && !m_scene.isTextFormat) {
        int gX, gY;
        ScreenToGrid(event.GetX(), event.GetY(), gX, gY);
        if (gX >= 0 && gX < m_gridW && gY >= 0 && gY < m_gridH) {
            size_t memIndex = m_dataOffset + (gY * m_gridW) + gX;
            if (memIndex < m_scene.rawData.size()) {
                uint8_t tileId = m_scene.rawData[memIndex];
                wxFrame* parentFrame = wxDynamicCast(wxGetTopLevelParent(this), wxFrame);
                if (parentFrame) {
                    parentFrame->SetStatusText(wxString::Format(L"Mřížka [X: %d, Y: %d]  |  Buňka: %d (0=Zeď, 1=Cesta)", gX, gY, tileId));
                }
            }
        }
    }
    m_lastX = event.GetX(); m_lastY = event.GetY();
}

// Renders either raw text-format .lev content or the layered binary maze (background, logical grid, walls, entities, player, cursor).
void LevCanvas::OnPaint(wxPaintEvent& event) {
    wxAutoBufferedPaintDC dc(this);
    wxSize size = GetClientSize();
    dc.SetBackground(wxBrush(wxColour(30, 30, 32)));
    dc.Clear();

    if (m_scene.rawData.empty()) return;

    if (m_scene.isTextFormat) {
        dc.SetTextForeground(wxColour(200, 200, 200));
        dc.SetFont(wxFont(10, wxFONTFAMILY_TELETYPE, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_NORMAL));
        std::string rawStr(reinterpret_cast<const char*>(m_scene.rawData.data()), m_scene.rawData.size());
        wxArrayString lines = wxSplit(wxString(rawStr.c_str(), wxConvUTF8), '\n');
        for (size_t i = 0; i < lines.GetCount(); i++) dc.DrawText(lines[i], 10, 10 + i * 15);
        return;
    }

    wxGraphicsContext* gc = wxGraphicsContext::Create(dc);
    if (!gc) return;

    gc->SetAntialiasMode(wxANTIALIAS_NONE);
    gc->SetInterpolationQuality(wxINTERPOLATION_NONE);
    gc->SetFont(wxFont(8, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), *wxWHITE);

    gc->Translate(size.GetWidth() / 2.0f, size.GetHeight() / 2.0f);
    gc->Scale(m_zoom, m_zoom);
    gc->Translate(m_camX, m_camY);

    // 1. Background image (back2.gfx)
    if (m_showBackground && m_bgIndex >= 0 && m_bgIndex < (int)m_backgrounds.size()) {
        wxBitmap& bg = m_backgrounds[m_bgIndex];
        if (bg.IsOk()) gc->DrawBitmap(bg, -bg.GetWidth() / 2.0f, -bg.GetHeight() / 2.0f, bg.GetWidth(), bg.GetHeight());
    }

    float offsetX = -(m_gridW * m_tileSize) / 2.0f + m_gridOffsetX;
    float offsetY = -(m_gridH * m_tileSize) / 2.0f + m_gridOffsetY;

    // 2. Cached logical wall/path overlay and edit grid
    if (m_cachedMaze.IsOk() && m_gridW > 0 && m_gridH > 0) {
        gc->DrawBitmap(m_cachedMaze, offsetX, offsetY, m_cachedMaze.GetWidth(), m_cachedMaze.GetHeight());
    }

    if (m_isEditMode && m_showGrid) {
        gc->SetPen(wxPen(wxColour(255, 255, 255, 35), 1));
        wxGraphicsPath gp = gc->CreatePath();
        for (int x = 0; x <= m_gridW; ++x) { gp.MoveToPoint(offsetX + x * m_tileSize, offsetY); gp.AddLineToPoint(offsetX + x * m_tileSize, offsetY + m_gridH * m_tileSize); }
        for (int y = 0; y <= m_gridH; ++y) { gp.MoveToPoint(offsetX, offsetY + y * m_tileSize); gp.AddLineToPoint(offsetX + m_gridW * m_tileSize, offsetY + y * m_tileSize); }
        gc->StrokePath(gp);
    }

    // 3. Walls (id < 100, always drawn) and Entities (id >= 100, gated by m_showEntities)
    for (size_t idx = 0; idx < m_scene.entities.size(); ++idx) {
        const auto& e = m_scene.entities[idx];
        if (e.id >= 100 && !m_showEntities) continue;

        float tx = offsetX + (e.x + m_entXOffset) * m_tileSize;
        float ty = offsetY + (e.y + m_entYOffset) * m_tileSize;
        bool drawn = false;
        int drawW = m_tileSize, drawH = m_tileSize;

        auto drawBmp = [&](const wxBitmap& bmp) {
            gc->DrawBitmap(bmp, tx, ty, bmp.GetWidth(), bmp.GetHeight());
            drawW = bmp.GetWidth(); drawH = bmp.GetHeight(); drawn = true;
            };

        if (e.id == 100 && m_extraGfx.count("houba.gfx") && !m_extraGfx["houba.gfx"].empty()) drawBmp(m_extraGfx["houba.gfx"][0]);
        else if (e.id == 101 && m_extraGfx.count("koule.gfx") && m_extraGfx["koule.gfx"].size() > 11) drawBmp(m_extraGfx["koule.gfx"][11]);
        else if (e.id == 102 && m_extraGfx.count("koule.gfx") && !m_extraGfx["koule.gfx"].empty()) drawBmp(m_extraGfx["koule.gfx"][0]);
        else if (e.id == 103 && m_extraGfx.count("zaba.gfx") && !m_extraGfx["zaba.gfx"].empty()) drawBmp(m_extraGfx["zaba.gfx"][0]);
        else if (e.id == 104 && m_extraGfx.count("slepice.gfx") && !m_extraGfx["slepice.gfx"].empty()) drawBmp(m_extraGfx["slepice.gfx"][0]);
        else {
            int frameIdx = e.id - m_entIdOffset;
            if (frameIdx >= 0 && frameIdx < (int)m_walls.size() && m_walls[frameIdx].IsOk()) drawBmp(m_walls[frameIdx]);
        }

        if (!drawn) {
            gc->SetBrush(wxBrush(wxColour(200, 50, 255, 150)));
            gc->SetPen(wxPen(*wxWHITE, 1.0f));
            gc->DrawRectangle(tx, ty, m_tileSize, m_tileSize);
            gc->DrawText(wxString::Format("%d", e.id), tx + 2, ty + 2);
        }

        if (m_isEditMode && (int)idx == m_selectedEntityIdx) {
            gc->SetPen(wxPen(wxColour(255, 230, 0, 255), 2));
            gc->SetBrush(wxBrush(wxColour(255, 230, 0, 40)));
            gc->DrawRectangle(tx - 1, ty - 1, drawW + 2, drawH + 2);
        }
    }

    // 4. Player spawn marker (hero.gfx frame 5)
    if (m_showEntities) {
        float ptx = offsetX + (m_playerStartX + m_entXOffset) * m_tileSize;
        float pty = offsetY + (m_playerStartY + m_entYOffset) * m_tileSize;
        if (m_extraGfx.count("hero.gfx") && m_extraGfx["hero.gfx"].size() > 5) {
            wxBitmap& bmp = m_extraGfx["hero.gfx"][5];
            gc->DrawBitmap(bmp, ptx, pty, bmp.GetWidth(), bmp.GetHeight());
        }
        else {
            gc->SetBrush(wxBrush(wxColour(255, 255, 0, 200)));
            gc->SetPen(wxPen(*wxWHITE, 2.0f));
            gc->DrawEllipse(ptx + 2, pty + 2, m_tileSize - 4, m_tileSize - 4);
            gc->DrawText("P1", ptx + 3, pty + 2);
        }
    }

    // 5. Brush cursor and rectangle-fill preview in Edit Mode
    if (m_isEditMode) {
        if (m_hoverCell.x >= 0 && m_hoverCell.y >= 0 && m_hoverCell.x < m_gridW && m_hoverCell.y < m_gridH) {
            int bw = (m_toolMode == 1 || m_toolMode == 2) ? m_brushW : 1;
            int bh = (m_toolMode == 1 || m_toolMode == 2) ? m_brushH : 1;
            gc->SetPen(wxPen(wxColour(0, 220, 255, 220), 2));
            gc->SetBrush(wxBrush(wxColour(0, 220, 255, 45)));
            gc->DrawRectangle(offsetX + m_hoverCell.x * m_tileSize, offsetY + m_hoverCell.y * m_tileSize, bw * m_tileSize, bh * m_tileSize);
        }
        if (m_isDraggingEdit && m_toolMode == 4 && m_rectStart.x >= 0) {
            int x1 = std::max(0, std::min(m_rectStart.x, m_hoverCell.x));
            int y1 = std::max(0, std::min(m_rectStart.y, m_hoverCell.y));
            int x2 = std::min(m_gridW - 1, std::max(m_rectStart.x, m_hoverCell.x));
            int y2 = std::min(m_gridH - 1, std::max(m_rectStart.y, m_hoverCell.y));
            gc->SetPen(wxPen(wxColour(255, 215, 0, 240), 2, wxPENSTYLE_SHORT_DASH));
            gc->SetBrush(wxBrush(wxColour(255, 215, 0, 60)));
            gc->DrawRectangle(offsetX + x1 * m_tileSize, offsetY + y1 * m_tileSize, (x2 - x1 + 1) * m_tileSize, (y2 - y1 + 1) * m_tileSize);
        }
    }

    delete gc;
}
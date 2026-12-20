#include "SprCanvas.h"
#include "GfxDecoder.h"
#include "CanvasRenderUtils.h"
#include <wx/dcclient.h>
#include <wx/graphics.h>
#include <algorithm>
#include <cmath>

// Initializes the SPR viewport and binds paint, mouse, and keyboard handlers.
SprCanvas::SprCanvas(wxWindow* parent)
    : wxPanel(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxFULL_REPAINT_ON_RESIZE | wxWANTS_CHARS)
{
    SetBackgroundStyle(wxBG_STYLE_PAINT);
    Bind(wxEVT_PAINT, &SprCanvas::OnPaint, this);
    Bind(wxEVT_SIZE, &SprCanvas::OnSize, this);
    Bind(wxEVT_MOUSEWHEEL, &SprCanvas::OnMouseWheel, this);
    Bind(wxEVT_LEFT_DOWN, &SprCanvas::OnMouseLeftDown, this);
    Bind(wxEVT_LEFT_UP, &SprCanvas::OnMouseLeftUp, this);
    Bind(wxEVT_MOTION, &SprCanvas::OnMouseMove, this);

    Bind(wxEVT_RIGHT_DOWN, [this](wxMouseEvent& e) {
        if (m_isLoaded && m_isEditMode && m_toolMode == 1) {
            if (cb_CancelAddMode) cb_CancelAddMode();
        }
        else {
            e.Skip();
        }
        });

    Bind(wxEVT_CHAR_HOOK, &SprCanvas::OnKeyDown, this);
    Bind(wxEVT_KEY_UP, &SprCanvas::OnKeyUp, this);

    Bind(wxEVT_ENTER_WINDOW, [this](wxMouseEvent& e) { SetFocus(); e.Skip(); });
}

SprCanvas::~SprCanvas() {}

void SprCanvas::ClearCanvas() {
    m_frames.clear();
    m_zoom = 1.0f; m_camX = 0; m_camY = 0;
    m_lastCamX = -1; m_lastCamY = -1;
    m_roomWidth = 800; m_roomHeight = 600;
    m_isLoaded = false; m_needsAutoFit = false;
    m_hasUnsavedChanges = false;
    m_isEditMode = false; m_toolMode = -1;
    m_selectedSprId = -1; m_isDragging = false;
    Refresh();
}

void SprCanvas::SetFramesDirect(const std::vector<LoadedSprFrame>& frames) {
    m_frames = frames;
    m_hasUnsavedChanges = true;
    bool found = false;
    for (const auto& f : m_frames) { if (f.id == m_selectedSprId) { found = true; break; } }
    if (!found) m_selectedSprId = -1;
    Refresh();
}

LoadedSprFrame* SprCanvas::GetSpriteById(int id) {
    for (auto& f : m_frames) { if (f.id == id) return &f; }
    return nullptr;
}

void SprCanvas::SetEditMode(bool enable) {
    m_isEditMode = enable;
    if (!enable) {
        m_toolMode = -1;
        m_selectedSprId = -1;
    }
    Refresh();
}

void SprCanvas::SetToolMode(int mode) {
    m_toolMode = mode;
    Refresh();
}

void SprCanvas::SelectSprite(int id) {
    m_selectedSprId = id;
    if (cb_SelectionChanged) cb_SelectionChanged();
    Refresh();
}

void SprCanvas::SetSpriteVisibility(int id, bool visible) {
    for (auto& f : m_frames) {
        if (f.id == id) {
            f.isVisible = visible;
            f.vis = visible ? 1 : 0;
            Refresh();
            break;
        }
    }
}

void SprCanvas::DeleteSelectedNode() {
    if (m_selectedSprId == -1) return;
    std::vector<LoadedSprFrame> oldState = m_frames;
    bool modified = false;

    for (auto it = m_frames.begin(); it != m_frames.end(); ++it) {
        if (it->id == m_selectedSprId) {
            m_frames.erase(it);
            modified = true;
            m_selectedSprId = -1;
            break;
        }
    }

    if (modified) {
        m_hasUnsavedChanges = true;
        if (cb_PushHistory) cb_PushHistory(oldState, m_frames, "Smazán Sprite");
        if (cb_SelectionChanged) cb_SelectionChanged();
        Refresh();
    }
}

// Resolves a relative .gfx path, prioritizing Edited/ over exported archive folders.
std::filesystem::path SprCanvas::ResolvePath(const std::string& internalPath) {
    if (internalPath.empty()) return std::filesystem::path();
    std::string normalized = internalPath;
    std::replace(normalized.begin(), normalized.end(), '\\', '/');

    std::filesystem::path tryEdited = m_editRoot / "Edited" / normalized;
    if (std::filesystem::exists(tryEdited)) return tryEdited;

    std::filesystem::path tryCdromek = m_editRoot / "Exported-cdromek.res" / normalized;
    if (std::filesystem::exists(tryCdromek)) return tryCdromek;

    std::filesystem::path trySpeech = m_editRoot / "Exported-speech.res" / normalized;
    if (std::filesystem::exists(trySpeech)) return trySpeech;

    std::filesystem::path tryDirect = m_editRoot / normalized;
    if (std::filesystem::exists(tryDirect)) return tryDirect;

    return std::filesystem::path();
}

// Decodes a .spr manifest and all referenced .gfx frames, computes room bounds, and auto-fits the viewport.
void SprCanvas::LoadSprFile(const std::filesystem::path& filepath, const std::filesystem::path& editRoot) {
    ClearCanvas();
    m_editRoot = editRoot;

    auto sprites = SprDecoder::GetGfxPaths(filepath);
    if (sprites.empty()) return;

    m_roomWidth = 800; m_roomHeight = 600;
    int currentId = 0;

    for (const auto& sprDef : sprites) {
        std::filesystem::path realGfx = ResolvePath(sprDef.gfxPath);
        if (std::filesystem::exists(realGfx)) {
            auto decodedFrames = GfxDecoder::DecodeInRAM(realGfx);

            if (sprDef.frameIndex >= 0 && sprDef.frameIndex < static_cast<int>(decodedFrames.size())) {
                const wxImage& img = decodedFrames[sprDef.frameIndex];
                if (img.IsOk()) {
                    LoadedSprFrame lf;
                    lf.id = currentId++;
                    lf.sprId = sprDef.id;
                    lf.vis = sprDef.vis;
                    lf.z = sprDef.z;
                    lf.bmp = wxBitmap(img);
                    lf.x = sprDef.x;
                    lf.y = sprDef.y;

                    lf.offsetX = 0; lf.offsetY = 0;
                    if (img.HasOption("OffsetX")) lf.offsetX = img.GetOptionInt("OffsetX");
                    if (img.HasOption("OffsetY")) lf.offsetY = img.GetOptionInt("OffsetY");

                    lf.frameIndex = sprDef.frameIndex;
                    lf.gfxPath = sprDef.gfxPath;
                    lf.isVisible = (lf.vis != 0);
                    m_frames.push_back(lf);

                    int right = lf.x + lf.offsetX + img.GetWidth();
                    int bottom = lf.y + lf.offsetY + img.GetHeight();
                    if (right > m_roomWidth) m_roomWidth = right;
                    if (bottom > m_roomHeight) m_roomHeight = bottom;

                    if (img.GetWidth() >= 640 && img.GetHeight() >= 480 && lf.x == 0 && lf.y == 0) {
                        if (img.GetWidth() > m_roomWidth) m_roomWidth = img.GetWidth();
                        if (img.GetHeight() > m_roomHeight) m_roomHeight = img.GetHeight();
                    }
                }
            }
        }
    }

    m_isLoaded = true;
    m_needsAutoFit = true;
    AutoFit();
}

void SprCanvas::AutoFit() {
    if (!m_isLoaded) return;
    wxSize size = GetClientSize();
    if (size.GetWidth() < 100 || size.GetHeight() < 100) return;
    m_needsAutoFit = false;

    float zoomX = static_cast<float>(size.GetWidth()) / static_cast<float>(m_roomWidth);
    float zoomY = static_cast<float>(size.GetHeight()) / static_cast<float>(m_roomHeight);

    m_zoom = std::min(zoomX, zoomY) * 0.95f;
    if (m_zoom < 0.1f) m_zoom = 0.1f;
    if (m_zoom > 5.0f) m_zoom = 5.0f;

    m_camX = (static_cast<float>(size.GetWidth()) / m_zoom - static_cast<float>(m_roomWidth)) / 2.0f;
    m_camY = (static_cast<float>(size.GetHeight()) / m_zoom - static_cast<float>(m_roomHeight)) / 2.0f;
    Refresh();
}

wxPoint2DDouble SprCanvas::ScreenToWorld(const wxPoint& pt) {
    double wx = (pt.x / m_zoom) - m_camX;
    double wy = (pt.y / m_zoom) - m_camY;
    return wxPoint2DDouble(wx, wy);
}

wxPoint2DDouble SprCanvas::SnapToGrid(wxPoint2DDouble pt) {
    if (!m_snapGrid || m_gridSize <= 0) return pt;
    double sx = std::round(pt.m_x / m_gridSize) * m_gridSize;
    double sy = std::round(pt.m_y / m_gridSize) * m_gridSize;
    return wxPoint2DDouble(sx, sy);
}

void SprCanvas::OnSize(wxSizeEvent& event) {
    if (m_needsAutoFit) AutoFit();
    Refresh();
    event.Skip();
}

void SprCanvas::OnMouseWheel(wxMouseEvent& event) {
    float oldZoom = m_zoom;
    if (event.GetWheelRotation() > 0) m_zoom *= 1.1f;
    else m_zoom *= 0.9f;

    if (m_zoom < 0.1f) m_zoom = 0.1f;
    if (m_zoom > 5.0f) m_zoom = 5.0f;

    float mouseX = static_cast<float>(event.GetX());
    float mouseY = static_cast<float>(event.GetY());

    m_camX = (mouseX / m_zoom) - ((mouseX / oldZoom) - m_camX);
    m_camY = (mouseY / m_zoom) - ((mouseY / oldZoom) - m_camY);
    Refresh();
}

void SprCanvas::SetAddPreview(const std::string& gfxPath, int frameIdx, const wxImage& img, int ox, int oy) {
    m_addGfxPath = gfxPath;
    m_addFrameIdx = frameIdx;
    m_addBmp = wxBitmap(img);
    m_addOffsetX = ox;
    m_addOffsetY = oy;
    Refresh();
}

// Nudges the selected sprite with arrow keys (1px or grid step) and triggers Alt overlay-hide refresh.
void SprCanvas::OnKeyDown(wxKeyEvent& event) {
    int key = event.GetKeyCode();

    if (key == WXK_ALT) {
        Refresh();
        event.Skip();
        return;
    }

    if (!m_isLoaded || !m_isEditMode || m_toolMode != 0 || m_selectedSprId == -1) {
        event.Skip();
        return;
    }

    double dx = 0, dy = 0;
    double step = (m_snapGrid && m_gridSize > 0) ? m_gridSize : 1.0;

    if (key == WXK_UP) dy = -step;
    else if (key == WXK_DOWN) dy = step;
    else if (key == WXK_LEFT) dx = -step;
    else if (key == WXK_RIGHT) dx = step;
    else {
        event.Skip();
        return;
    }

    LoadedSprFrame* f = GetSpriteById(m_selectedSprId);
    if (f) {
        auto oldState = m_frames;
        f->x += static_cast<int>(dx);
        f->y += static_cast<int>(dy);
        m_hasUnsavedChanges = true;
        if (cb_PushHistory) cb_PushHistory(oldState, m_frames, "Klávesový posun spritu");
        if (cb_SelectionChanged) cb_SelectionChanged();
        Refresh();
    }
}

void SprCanvas::OnKeyUp(wxKeyEvent& event) {
    if (event.GetKeyCode() == WXK_ALT) {
        Refresh();
    }
    event.Skip();
}

void SprCanvas::OnMouseMove(wxMouseEvent& event) {
    if (!m_isLoaded) { event.Skip(); return; }

    wxPoint2DDouble worldPt = ScreenToWorld(event.GetPosition());
    m_mousePos = SnapToGrid(worldPt);

    if (event.MiddleIsDown()) {
        if (m_lastCamX != -1 && m_lastCamY != -1) {
            m_camX += static_cast<float>(event.GetX() - m_lastCamX) / m_zoom;
            m_camY += static_cast<float>(event.GetY() - m_lastCamY) / m_zoom;
            Refresh();
        }
    }
    m_lastCamX = event.GetX(); m_lastCamY = event.GetY();

    if (!m_isEditMode) return;

    if (m_isDragging && m_toolMode == 0 && m_selectedSprId != -1) {
        LoadedSprFrame* f = GetSpriteById(m_selectedSprId);
        if (f) {
            double dx = worldPt.m_x - m_lastDragPos.m_x;
            double dy = worldPt.m_y - m_lastDragPos.m_y;

            if (m_snapGrid && m_gridSize > 0) {
                wxPoint2DDouble snappedPos = SnapToGrid(wxPoint2DDouble(f->x + dx, f->y + dy));
                double snapDx = snappedPos.m_x - f->x;
                double snapDy = snappedPos.m_y - f->y;

                if (snapDx != 0 || snapDy != 0) {
                    f->x += static_cast<int>(snapDx);
                    f->y += static_cast<int>(snapDy);
                    m_lastDragPos.m_x += snapDx;
                    m_lastDragPos.m_y += snapDy;

                    if (cb_SelectionChanged) cb_SelectionChanged();
                    Refresh();
                }
            }
            else {
                f->x += static_cast<int>(dx);
                f->y += static_cast<int>(dy);
                m_lastDragPos = worldPt;

                if (cb_SelectionChanged) cb_SelectionChanged();
                Refresh();
            }
        }
    }

    if (m_toolMode == 1) Refresh();
}

// Selects topmost visible sprite (toolMode == 0) or places a new sprite instance (toolMode == 1).
void SprCanvas::OnMouseLeftDown(wxMouseEvent& event) {
    SetFocus();
    if (!m_isLoaded || !m_isEditMode) { event.Skip(); return; }

    wxPoint2DDouble worldPt = ScreenToWorld(event.GetPosition());
    wxPoint2DDouble snappedPt = SnapToGrid(worldPt);

    if (m_toolMode == 0) {
        auto sortedFrames = m_frames;
        std::sort(sortedFrames.begin(), sortedFrames.end(), [](const LoadedSprFrame& a, const LoadedSprFrame& b) {
            if (a.z == b.z) return a.id < b.id;
            return a.z > b.z;
            });

        int hitId = -1;
        for (auto it = sortedFrames.rbegin(); it != sortedFrames.rend(); ++it) {
            if (!it->isVisible || !it->bmp.IsOk()) continue;

            double drawX = it->x + it->offsetX;
            double drawY = it->y + it->offsetY;
            double width = it->bmp.GetWidth();
            double height = it->bmp.GetHeight();

            if (worldPt.m_x >= drawX && worldPt.m_x <= drawX + width &&
                worldPt.m_y >= drawY && worldPt.m_y <= drawY + height) {
                hitId = it->id;
                break;
            }
        }

        if (hitId != -1) {
            m_selectedSprId = hitId;
            m_isDragging = true;
            m_lastDragPos = worldPt;
            m_preDragState = m_frames;
            if (cb_SelectionChanged) cb_SelectionChanged();
            Refresh();
        }
        else {
            if (m_selectedSprId != -1) {
                m_selectedSprId = -1;
                if (cb_SelectionChanged) cb_SelectionChanged();
                Refresh();
            }
        }
    }
    else if (m_toolMode == 1 && m_addBmp.IsOk()) {
        LoadedSprFrame f;
        f.id = 0;
        f.sprId = 0;
        f.z = 1;
        f.vis = 1;

        for (const auto& existing : m_frames) {
            if (existing.id >= f.id) f.id = existing.id + 1;
            if (existing.sprId >= f.sprId) f.sprId = existing.sprId + 1;
        }

        f.x = static_cast<int>(snappedPt.m_x);
        f.y = static_cast<int>(snappedPt.m_y);
        f.gfxPath = m_addGfxPath;
        f.frameIndex = m_addFrameIdx;
        f.bmp = m_addBmp;
        f.offsetX = m_addOffsetX;
        f.offsetY = m_addOffsetY;
        f.isVisible = true;

        auto oldState = m_frames;
        m_frames.push_back(f);
        m_hasUnsavedChanges = true;
        m_selectedSprId = f.id;

        if (cb_PushHistory) cb_PushHistory(oldState, m_frames, "Vložen nový sprite");
        if (cb_SelectionChanged) cb_SelectionChanged();
        Refresh();
    }
}

void SprCanvas::OnMouseLeftUp(wxMouseEvent& event) {
    if (!m_isLoaded || !m_isEditMode) { event.Skip(); return; }

    if (m_isDragging && m_toolMode == 0) {
        m_isDragging = false;
        m_hasUnsavedChanges = true;
        if (cb_PushHistory) cb_PushHistory(m_preDragState, m_frames, "Přesun spritu");
        Refresh();
    }
}

// Renders room bounds, Z-sorted sprites with bounding boxes/pivots/ID badges, optional grid, and placement ghost.
void SprCanvas::OnPaint(wxPaintEvent& event) {
    wxPaintDC dc(this);
    wxSize size = GetClientSize();

    bool isDark = wxSystemSettings::GetAppearance().IsDark();
    dc.SetBrush(wxBrush(isDark ? wxColour(30, 30, 30) : wxColour(242, 244, 248)));
    dc.SetPen(*wxTRANSPARENT_PEN);
    dc.DrawRectangle(0, 0, size.GetWidth(), size.GetHeight());

    if (!m_isLoaded) return;

    auto gc = CreateGpuContext(dc);
    if (!gc) return;

    gc->Scale(m_zoom, m_zoom);
    gc->Translate(m_camX, m_camY);

    gc->SetPen(wxPen(wxColour(255, 50, 50, 150), 2, wxPENSTYLE_SHORT_DASH));
    gc->SetBrush(*wxTRANSPARENT_BRUSH);
    gc->DrawRectangle(0, 0, m_roomWidth, m_roomHeight);

    auto sortedFrames = m_frames;
    std::sort(sortedFrames.begin(), sortedFrames.end(), [](const LoadedSprFrame& a, const LoadedSprFrame& b) {
        if (a.z == b.z) return a.id < b.id;
        return a.z > b.z;
        });

    bool isAltHeld = wxGetKeyState(WXK_ALT);

    for (const auto& f : sortedFrames) {
        if (f.isVisible && f.bmp.IsOk()) {
            int drawX = f.x + f.offsetX;
            int drawY = f.y + f.offsetY;

            gc->DrawBitmap(f.bmp, drawX, drawY, f.bmp.GetWidth(), f.bmp.GetHeight());

            bool hideOverlays = (m_isEditMode && m_selectedSprId == f.id && (m_isDragging || isAltHeld));

            if (!hideOverlays) {
                if (m_isEditMode && m_selectedSprId == f.id) {
                    gc->SetPen(wxPen(wxColour(255, 255, 0, 255), 3, wxPENSTYLE_SOLID));
                    gc->SetBrush(wxBrush(wxColour(255, 255, 0, 30)));
                }
                else {
                    gc->SetPen(wxPen(wxColour(50, 255, 50, 200), 2, wxPENSTYLE_DOT_DASH));
                    gc->SetBrush(*wxTRANSPARENT_BRUSH);
                }
                gc->DrawRectangle(drawX, drawY, f.bmp.GetWidth(), f.bmp.GetHeight());

                gc->SetPen(wxPen(wxColour(255, 50, 50, 255), 1, wxPENSTYLE_SOLID));
                gc->SetBrush(wxBrush(wxColour(255, 50, 50, 255)));
                gc->DrawEllipse(f.x - 3, f.y - 3, 6, 6);

                wxString idText = wxString::Format("[%d]", f.sprId);
                gc->SetFont(wxFont(10, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), wxColour(255, 255, 255));
                double textW, textH;
                gc->GetTextExtent(idText, &textW, &textH);

                gc->SetBrush(wxBrush(wxColour(0, 0, 0, 180)));
                gc->SetPen(*wxTRANSPARENT_PEN);
                gc->DrawRectangle(f.x + 5, f.y + 5, textW + 6, textH + 4);
                gc->DrawText(idText, f.x + 8, f.y + 7);
            }
        }
    }

    // Batched solid-line alignment grid
    if (m_showGrid && m_gridSize > 0) {
        gc->SetPen(wxPen(wxColour(255, 255, 255, 80), 1, wxPENSTYLE_SOLID));
        wxGraphicsPath gridPath = gc->CreatePath();
        for (int x = 0; x < m_roomWidth; x += m_gridSize) { gridPath.MoveToPoint(x, 0); gridPath.AddLineToPoint(x, m_roomHeight); }
        for (int y = 0; y < m_roomHeight; y += m_gridSize) { gridPath.MoveToPoint(0, y); gridPath.AddLineToPoint(m_roomWidth, y); }
        gc->StrokePath(gridPath);
    }

    // Semi-transparent placement preview in Create Sprite mode
    if (m_isEditMode && m_toolMode == 1 && m_addBmp.IsOk()) {
        int drawX = m_mousePos.m_x + m_addOffsetX;
        int drawY = m_mousePos.m_y + m_addOffsetY;

        wxImage img = m_addBmp.ConvertToImage();
        unsigned char* alpha = img.GetAlpha();
        if (alpha) {
            for (int i = 0; i < img.GetWidth() * img.GetHeight(); i++) {
                alpha[i] = alpha[i] / 2;
            }
        }
        gc->DrawBitmap(wxBitmap(img), drawX, drawY, img.GetWidth(), img.GetHeight());

        gc->SetPen(wxPen(wxColour(0, 255, 255, 200), 2, wxPENSTYLE_DOT));
        gc->SetBrush(*wxTRANSPARENT_BRUSH);
        gc->DrawRectangle(drawX, drawY, img.GetWidth(), img.GetHeight());
    }

    gc.reset();

    dc.SetTextForeground(isDark ? *wxWHITE : wxColour(30, 35, 45));
    dc.SetFont(wxFont(9, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_NORMAL));
    dc.DrawText(wxString::Format("Načteno %d spritů ze scény.", static_cast<int>(m_frames.size())), 10, 10);
}
#include "FltCanvas.h"
#include "GfxDecoder.h"
#include "SprDecoder.h"
#include "CanvasRenderUtils.h"
#include <wx/dcclient.h>
#include <wx/graphics.h>
#include <fstream>
#include <algorithm>
#include <cmath>

// Initializes the FLT viewport and binds paint, camera, mouse, and keyboard handlers.
FltCanvas::FltCanvas(wxWindow* parent)
    : wxPanel(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxFULL_REPAINT_ON_RESIZE | wxWANTS_CHARS)
{
    SetBackgroundStyle(wxBG_STYLE_PAINT);
    Bind(wxEVT_PAINT, &FltCanvas::OnPaint, this);
    Bind(wxEVT_SIZE, &FltCanvas::OnSize, this);
    Bind(wxEVT_MOUSEWHEEL, &FltCanvas::OnMouseWheel, this);

    Bind(wxEVT_LEFT_DOWN, &FltCanvas::OnMouseLeftDown, this);
    Bind(wxEVT_LEFT_UP, &FltCanvas::OnMouseLeftUp, this);
    Bind(wxEVT_MOTION, &FltCanvas::OnMouseMove, this);
    Bind(wxEVT_RIGHT_DOWN, &FltCanvas::OnMouseRightDown, this);

    Bind(wxEVT_CHAR_HOOK, &FltCanvas::OnKeyDown, this);
}

FltCanvas::~FltCanvas() {}

// Resets all filter polygons, walk paths, backgrounds, preview modes, selection, and camera state.
void FltCanvas::ClearCanvas() {
    m_filters.clear();
    m_paths.clear();
    m_defaultBackground = wxNullBitmap;
    m_customBackground = wxNullBitmap;
    m_bgImage = wxImage();
    m_useWhiteBackground = false;
    m_zoom = 1.0f; m_camX = 0; m_camY = 0;
    m_lastCamX = -1; m_lastCamY = -1;
    m_roomWidth = 800; m_roomHeight = 600;
    m_isLoaded = false; m_needsAutoFit = false; m_hasUnsavedChanges = false;
    m_tempPoints.clear();
    m_selectedPolyId = -1; m_selectedPointIdx = -1;
    m_eyedropperMode = false;
    m_dummyMode = false; m_showPaths = false; m_dummyPathId = -1;
    Refresh();
}

FltScene FltCanvas::GetScene() const {
    FltScene scene; scene.polygons = m_filters; return scene;
}

// Replaces the filter list directly (used by undo/redo and PropertyGrid edits) and validates selection.
void FltCanvas::SetSceneDirect(const FltScene& scene) {
    m_filters = scene.polygons;
    m_hasUnsavedChanges = true;
    bool found = false;
    for (const auto& p : m_filters) { if (p.id == m_selectedPolyId) { found = true; break; } }
    if (!found) { m_selectedPolyId = -1; m_selectedPointIdx = -1; }
    Refresh();
}

void FltCanvas::SetEditMode(bool enable) {
    m_isEditMode = enable;
    if (!enable) {
        m_toolMode = -1; m_tempPoints.clear();
        m_selectedPolyId = -1; m_selectedPointIdx = -1; m_eyedropperMode = false;
    }
    Refresh();
}

void FltCanvas::SetToolMode(int mode) {
    m_toolMode = mode; m_tempPoints.clear(); m_eyedropperMode = false;
    if (mode == 1) { m_selectedPolyId = -1; m_selectedPointIdx = -1; }
    Refresh();
}

void FltCanvas::SetEyedropperMode(bool enable) {
    m_eyedropperMode = enable;
    if (enable) SetCursor(wxCURSOR_CROSS);
    else SetCursor(wxNullCursor);
}

// Loads the standing sprite frame for the selected dummy preview character (Myšpulín, Bobík, Fifinka, Pinďa).
void FltCanvas::UpdateDummyImage() {
    std::string filename;
    int frameIdx = 0;
    switch (m_dummyCharIdx) {
    case 0: filename = "adv/mys_stat.gfx"; frameIdx = 9; break;
    case 1: filename = "adv/bobik_stat.gfx"; frameIdx = 11; break;
    case 2: filename = "adv/fifi_stat.gfx"; frameIdx = 0; break;
    case 3: filename = "adv/pinda_stat.gfx"; frameIdx = 0; break;
    default: filename = "adv/mys_stat.gfx"; frameIdx = 9; break;
    }

    std::filesystem::path dummyPath = ResolvePath(filename);
    if (std::filesystem::exists(dummyPath)) {
        auto frames = GfxDecoder::DecodeInRAM(dummyPath);
        if (frames.size() > frameIdx && frames[frameIdx].IsOk()) {
            m_dummyImageBase = frames[frameIdx];
            if (!m_dummyImageBase.HasAlpha()) m_dummyImageBase.InitAlpha();
        }
    }
}

void FltCanvas::SetDummyCharacter(int index) {
    m_dummyCharIdx = index;
    if (m_dummyMode) {
        UpdateDummyImage();
        Refresh();
    }
}

void FltCanvas::SetDummyModeEnabled(bool enable) {
    m_dummyMode = enable;

    if (enable) {
        m_selectedPolyId = -1;
        m_selectedPointIdx = -1;
        m_tempPoints.clear();
        if (cb_SelectionChanged) cb_SelectionChanged();

        if (!m_dummyImageBase.IsOk()) {
            UpdateDummyImage();
        }
    }
    else {
        m_dummyPathId = -1;
    }
    Refresh();
}

// Samples the RGB pixel color from the loaded room background at worldPt (used by eyedropper).
wxColour FltCanvas::GetBackgroundColorAt(wxPoint2DDouble worldPt) {
    int x = (int)std::round(worldPt.m_x); int y = (int)std::round(worldPt.m_y);
    if (m_bgImage.IsOk() && x >= 0 && x < m_bgImage.GetWidth() && y >= 0 && y < m_bgImage.GetHeight()) {
        return wxColour(m_bgImage.GetRed(x, y), m_bgImage.GetGreen(x, y), m_bgImage.GetBlue(x, y));
    }
    return *wxWHITE;
}

void FltCanvas::SelectFilter(int id) {
    m_selectedPolyId = id; m_selectedPointIdx = -1;
    if (cb_SelectionChanged) cb_SelectionChanged();
    Refresh();
}

FltPolygon* FltCanvas::GetFilterById(int id) {
    for (auto& p : m_filters) if (p.id == id) return &p;
    return nullptr;
}

int FltCanvas::GenerateNextPolyId() {
    int maxId = 0; for (const auto& p : m_filters) if (p.id >= maxId) maxId = p.id + 1;
    return maxId;
}

int FltCanvas::GenerateNextTrueId() {
    int maxId = 0; for (const auto& p : m_filters) if (p.filterId >= maxId) maxId = p.filterId + 1;
    return maxId > 0 ? maxId : 1;
}

wxPoint2DDouble FltCanvas::ScreenToWorld(const wxPoint& pt) {
    double wx = (pt.x / m_zoom) - m_camX; double wy = (pt.y / m_zoom) - m_camY;
    return wxPoint2DDouble(wx, wy);
}

wxPoint2DDouble FltCanvas::SnapToGrid(wxPoint2DDouble pt) {
    if (!m_snapGrid || m_gridSize <= 0) return pt;
    double sx = std::round(pt.m_x / m_gridSize) * m_gridSize; double sy = std::round(pt.m_y / m_gridSize) * m_gridSize;
    return wxPoint2DDouble(sx, sy);
}

// Ray-casting point-in-polygon test.
bool FltCanvas::PointInPolygon(wxPoint2DDouble pt, const std::vector<wxPoint2DDouble>& poly) {
    if (poly.size() < 3) return false;
    bool inside = false;
    for (size_t i = 0, j = poly.size() - 1; i < poly.size(); j = i++) {
        if (((poly[i].m_y > pt.m_y) != (poly[j].m_y > pt.m_y)) &&
            (pt.m_x < (poly[j].m_x - poly[i].m_x) * (pt.m_y - poly[i].m_y) / (poly[j].m_y - poly[i].m_y) + poly[i].m_x)) {
            inside = !inside;
        }
    }
    return inside;
}

// Hit-tests sibling .pth walk paths (line paths first, then polygonal walkable areas with holes)
// to determine where and at what perspective scale the dummy character should be drawn.
std::pair<int, int> FltCanvas::HitTestPath(float x, float y) const {
    float hitThresholdSq = (10.0f / m_zoom) * (10.0f / m_zoom);

    for (auto it = m_paths.rbegin(); it != m_paths.rend(); ++it) {
        if (!it->isVisible || it->pathHeader.empty()) continue;
        if (it->pathHeader[1] == 1 && !it->contours.empty()) {
            for (const auto& contour : it->contours) {
                if (contour.size() < 2) continue;
                for (size_t i = 0; i < contour.size() - 1; ++i) {
                    auto p1 = contour[i]; auto p2 = contour[i + 1];
                    float l2 = (p1.m_x - p2.m_x) * (p1.m_x - p2.m_x) + (p1.m_y - p2.m_y) * (p1.m_y - p2.m_y);
                    if (l2 == 0.0) continue;
                    float dot = (float)(((x - p1.m_x) * (p2.m_x - p1.m_x) + (y - p1.m_y) * (p2.m_y - p1.m_y)) / l2);
                    float t = dot < 0.0f ? 0.0f : (dot > 1.0f ? 1.0f : dot);
                    float projX = p1.m_x + t * (p2.m_x - p1.m_x); float projY = p1.m_y + t * (p2.m_y - p1.m_y);
                    if ((x - projX) * (x - projX) + (y - projY) * (y - projY) < hitThresholdSq) return { it->id, 0 };
                }
            }
        }
    }

    for (auto it = m_paths.rbegin(); it != m_paths.rend(); ++it) {
        if (!it->isVisible || it->pathHeader.empty()) continue;
        if (it->pathHeader[1] != 1 && !it->contours.empty()) {
            bool insideMain = false;
            const auto& mainContour = it->contours[0];
            for (size_t i = 0, j = mainContour.size() - 1; i < mainContour.size(); j = i++) {
                if (((mainContour[i].m_y > y) != (mainContour[j].m_y > y)) &&
                    (x < (mainContour[j].m_x - mainContour[i].m_x) * (y - mainContour[i].m_y) / (mainContour[j].m_y - mainContour[i].m_y) + mainContour[i].m_x)) {
                    insideMain = !insideMain;
                }
            }

            if (insideMain) {
                for (size_t c = 1; c < it->contours.size(); ++c) {
                    bool insideHole = false;
                    const auto& holeContour = it->contours[c];
                    for (size_t i = 0, j = holeContour.size() - 1; i < holeContour.size(); j = i++) {
                        if (((holeContour[i].m_y > y) != (holeContour[j].m_y > y)) &&
                            (x < (holeContour[j].m_x - holeContour[i].m_x) * (y - holeContour[i].m_y) / (holeContour[j].m_y - holeContour[i].m_y) + holeContour[i].m_x)) {
                            insideHole = !insideHole;
                        }
                    }
                    if (insideHole) return { it->id, (int)c };
                }
                return { it->id, 0 };
            }
        }
    }
    return { -1, -1 };
}

// Deletes the selected vertex (or entire filter polygon if no vertex is selected or < 3 vertices remain).
void FltCanvas::DeleteSelectedNode() {
    if (m_selectedPolyId == -1) return;
    FltScene oldScene = GetScene(); bool modified = false;

    for (auto it = m_filters.begin(); it != m_filters.end(); ++it) {
        if (it->id == m_selectedPolyId) {
            if (m_selectedPointIdx == -1) {
                m_filters.erase(it); modified = true;
                m_selectedPolyId = -1; m_selectedPointIdx = -1;
            }
            else if (m_selectedPointIdx >= 0 && m_selectedPointIdx < it->points.size()) {
                it->points.erase(it->points.begin() + m_selectedPointIdx); modified = true;
                if (it->points.size() < 3) {
                    m_filters.erase(it); m_selectedPolyId = -1; m_selectedPointIdx = -1;
                }
                else { m_selectedPointIdx = -1; }
            }
            break;
        }
    }

    if (modified) {
        m_hasUnsavedChanges = true;
        if (cb_PushHistory) cb_PushHistory(oldScene, GetScene(), "Filtr smazán");
        if (cb_PathsChanged) cb_PathsChanged();
        if (cb_SelectionChanged) cb_SelectionChanged();
        Refresh();
    }
}

void FltCanvas::SetCustomBackground(const wxBitmap& bmp) {
    m_customBackground = bmp; m_bgImage = bmp.ConvertToImage();
    m_needsAutoFit = true; AutoFit(); Refresh();
}

void FltCanvas::SetWhiteBackground(bool enable) {
    m_useWhiteBackground = enable; Refresh();
}

std::filesystem::path FltCanvas::ResolvePath(const std::string& internalPath) {
    if (internalPath.empty()) return std::filesystem::path();
    std::string normalized = internalPath; std::replace(normalized.begin(), normalized.end(), '\\', '/');
    std::filesystem::path tryCdromek = m_editRoot / "Exported-cdromek.res" / normalized;
    if (std::filesystem::exists(tryCdromek)) return tryCdromek;
    std::filesystem::path trySpeech = m_editRoot / "Exported-speech.res" / normalized;
    if (std::filesystem::exists(trySpeech)) return trySpeech;
    std::filesystem::path tryDirect = m_editRoot / normalized;
    if (std::filesystem::exists(tryDirect)) return tryDirect;
    return std::filesystem::path();
}

// Fits and centers the active background (or default room dimensions) within the viewport.
void FltCanvas::AutoFit() {
    if (!m_isLoaded) return;
    wxSize size = GetClientSize();
    if (size.GetWidth() < 100 || size.GetHeight() < 100) return;
    m_needsAutoFit = false;
    float targetW = (float)m_roomWidth; float targetH = (float)m_roomHeight;

    if (m_customBackground.IsOk()) { targetW = (float)m_customBackground.GetWidth(); targetH = (float)m_customBackground.GetHeight(); }
    else if (m_defaultBackground.IsOk()) { targetW = (float)m_defaultBackground.GetWidth(); targetH = (float)m_defaultBackground.GetHeight(); }

    float zoomX = (float)size.GetWidth() / targetW; float zoomY = (float)size.GetHeight() / targetH;
    m_zoom = std::min(zoomX, zoomY) * 0.95f;
    if (m_zoom < 0.1f) m_zoom = 0.1f; if (m_zoom > 5.0f) m_zoom = 5.0f;

    m_camX = ((float)size.GetWidth() / m_zoom - targetW) / 2.0f;
    m_camY = ((float)size.GetHeight() / m_zoom - targetH) / 2.0f;
    Refresh();
}

void FltCanvas::SetFilterVisibility(int id, bool visible) {
    for (auto& flt : m_filters) { if (flt.id == id) { flt.isVisible = visible; Refresh(); break; } }
}

// Decodes the .flt file along with sibling .pth walk paths and room background (.lay or .spr).
void FltCanvas::LoadFltFile(const std::filesystem::path& filepath, const std::filesystem::path& originalPath, const std::filesystem::path& editRoot) {
    ClearCanvas();
    m_editRoot = editRoot;

    std::string baseName = originalPath.stem().string();
    std::filesystem::path tryLay = originalPath.parent_path() / (baseName + ".lay");
    std::filesystem::path trySpr = originalPath.parent_path() / (baseName + ".spr");
    std::filesystem::path tryPth = originalPath.parent_path() / (baseName + ".pth");

    if (std::filesystem::exists(tryPth)) {
        PthScene pthScene = PthDecoder::Decode(tryPth);
        m_paths = pthScene.paths;
    }

    if (std::filesystem::exists(tryLay)) {
        auto frames = GfxDecoder::DecodeInRAM(tryLay);
        if (!frames.empty() && frames[0].IsOk()) {
            m_defaultBackground = wxBitmap(frames[0]); m_bgImage = frames[0];
            m_roomWidth = m_defaultBackground.GetWidth(); m_roomHeight = m_defaultBackground.GetHeight();
        }
    }
    if (!m_defaultBackground.IsOk() && std::filesystem::exists(trySpr)) {
        auto sprites = SprDecoder::GetGfxPaths(trySpr);
        for (const auto& spr : sprites) {
            std::filesystem::path realGfx = ResolvePath(spr.gfxPath);
            if (std::filesystem::exists(realGfx)) {
                auto frames = GfxDecoder::DecodeInRAM(realGfx);
                if (spr.frameIndex >= 0 && spr.frameIndex < frames.size()) {
                    const wxImage& img = frames[spr.frameIndex];
                    if (img.IsOk() && img.GetWidth() >= 640 && img.GetHeight() >= 480 && spr.x == 0 && spr.y == 0) {
                        m_defaultBackground = wxBitmap(img); m_bgImage = img;
                        m_roomWidth = m_defaultBackground.GetWidth(); m_roomHeight = m_defaultBackground.GetHeight();
                        break;
                    }
                }
            }
        }
    }

    FltScene scene = FltDecoder::Decode(filepath);
    m_filters = scene.polygons;

    // Allow editing even when the .flt file currently has 0 polygons
    if (std::filesystem::exists(filepath)) {
        m_isLoaded = true;
        m_needsAutoFit = true;
        AutoFit();
    }
}

void FltCanvas::OnSize(wxSizeEvent& event) { if (m_needsAutoFit) AutoFit(); Refresh(); event.Skip(); }

// Zooms toward/away from the mouse cursor while keeping the world point under the cursor fixed.
void FltCanvas::OnMouseWheel(wxMouseEvent& event) {
    float oldZoom = m_zoom;
    if (event.GetWheelRotation() > 0) m_zoom *= 1.1f; else m_zoom *= 0.9f;

    if (m_zoom < 0.1f) m_zoom = 0.1f; if (m_zoom > 5.0f) m_zoom = 5.0f;
    float mouseX = (float)event.GetX(); float mouseY = (float)event.GetY();

    m_camX = (mouseX / m_zoom) - ((mouseX / oldZoom) - m_camX);
    m_camY = (mouseY / m_zoom) - ((mouseY / oldZoom) - m_camY);
    Refresh();
}

// Handles dummy placement, eyedropper color sampling, vertex/polygon selection, and draw-tool vertex placement.
void FltCanvas::OnMouseLeftDown(wxMouseEvent& event) {
    SetFocus();
    if (!m_isLoaded || (!m_isEditMode && !m_dummyMode)) { event.Skip(); return; }
    wxPoint2DDouble worldPt = ScreenToWorld(event.GetPosition());

    if (m_dummyMode) {
        auto hit = HitTestPath(worldPt.m_x, worldPt.m_y);
        if (hit.first != -1 && hit.second == 0) m_dummyPathId = hit.first;
        else m_dummyPathId = -1;

        m_dummyPos = worldPt;
        Refresh();
        return;
    }

    // Eyedropper samples the top-most visible filter polygon first, falling back to the room background
    if (m_eyedropperMode) {
        wxColour picked = *wxWHITE; bool hitPolygon = false;
        for (auto it = m_filters.rbegin(); it != m_filters.rend(); ++it) {
            if (!it->isVisible || it->points.size() < 3) continue;
            if (PointInPolygon(worldPt, it->points)) {
                picked = wxColour(it->color.Red(), it->color.Green(), it->color.Blue(), it->color.Alpha());
                hitPolygon = true; break;
            }
        }
        if (!hitPolygon) picked = GetBackgroundColorAt(worldPt);
        if (cb_ColorPicked) cb_ColorPicked(picked);
        SetEyedropperMode(false);
        return;
    }

    if (!m_isEditMode) return;
    wxPoint2DDouble snappedPt = SnapToGrid(worldPt);

    if (m_toolMode == 0) {
        double hitRadius = 10.0 / m_zoom; int hitPoly = -1; int hitNode = -1; double bestDist = hitRadius * hitRadius;

        for (auto& flt : m_filters) {
            if (!flt.isVisible) continue;
            for (size_t i = 0; i < flt.points.size(); ++i) {
                double dx = flt.points[i].m_x - worldPt.m_x; double dy = flt.points[i].m_y - worldPt.m_y;
                double distSq = dx * dx + dy * dy;
                if (distSq < bestDist) { bestDist = distSq; hitPoly = flt.id; hitNode = (int)i; }
            }
        }

        if (hitPoly == -1) {
            for (auto it = m_filters.rbegin(); it != m_filters.rend(); ++it) {
                if (!it->isVisible) continue;
                if (PointInPolygon(worldPt, it->points)) { hitPoly = it->id; hitNode = -1; break; }
            }
        }

        if (hitPoly != -1) {
            m_selectedPolyId = hitPoly; m_selectedPointIdx = hitNode; m_isDragging = true;
            m_lastDragPos = worldPt; m_preDragScene = GetScene();
            if (cb_SelectionChanged) cb_SelectionChanged();
            Refresh();
        }
        else {
            if (m_selectedPolyId != -1) { m_selectedPolyId = -1; m_selectedPointIdx = -1; if (cb_SelectionChanged) cb_SelectionChanged(); Refresh(); }
        }
    }
    else if (m_toolMode == 1) {
        if (m_tempPoints.size() >= 3) {
            double dx = m_tempPoints[0].m_x - worldPt.m_x; double dy = m_tempPoints[0].m_y - worldPt.m_y;
            if (dx * dx + dy * dy < (15.0 / m_zoom) * (15.0 / m_zoom)) {
                wxMouseEvent fakeEvent(wxEVT_RIGHT_DOWN); OnMouseRightDown(fakeEvent); return;
            }
        }
        m_tempPoints.push_back(snappedPt); Refresh();
    }
}

// Commits a completed vertex or polygon drag to undo history.
void FltCanvas::OnMouseLeftUp(wxMouseEvent& event) {
    if (!m_isLoaded || !m_isEditMode) { event.Skip(); return; }
    if (m_isDragging && m_toolMode == 0) {
        m_isDragging = false; m_hasUnsavedChanges = true;
        if (cb_PushHistory) cb_PushHistory(m_preDragScene, GetScene(), "Posun filtru");
        if (cb_PathsChanged) cb_PathsChanged();
        Refresh();
    }
}

// Updates dummy character tracking along paths, camera panning, active polygon/vertex drags, and draw-tool preview.
void FltCanvas::OnMouseMove(wxMouseEvent& event) {
    if (!m_isLoaded) { event.Skip(); return; }
    if (m_eyedropperMode) SetCursor(wxCURSOR_CROSS);
    else SetCursor(wxNullCursor);

    wxPoint2DDouble worldPt = ScreenToWorld(event.GetPosition());
    m_mousePos = SnapToGrid(worldPt);

    if (m_dummyMode) {
        auto hit = HitTestPath(worldPt.m_x, worldPt.m_y);
        if (hit.first != -1 && hit.second == 0) m_dummyPathId = hit.first;
        else m_dummyPathId = -1;

        if (m_dummyPathId != -1) {
            PthPath* activePath = nullptr;
            for (auto& p : m_paths) if (p.id == m_dummyPathId) { activePath = &p; break; }

            if (activePath && activePath->pathHeader.size() >= 5) {
                // Constrain dummy position to the line segment for 1D linear paths
                if (activePath->pathHeader[1] == 1 && !activePath->contours.empty() && activePath->contours[0].size() == 2) {
                    auto p1 = activePath->contours[0][0]; auto p2 = activePath->contours[0][1];
                    float l2 = (p1.m_x - p2.m_x) * (p1.m_x - p2.m_x) + (p1.m_y - p2.m_y) * (p1.m_y - p2.m_y);
                    if (l2 > 0.0f) {
                        float dot = (float)(((worldPt.m_x - p1.m_x) * (p2.m_x - p1.m_x) + (worldPt.m_y - p1.m_y) * (p2.m_y - p1.m_y)) / l2);
                        float t = dot < 0.0f ? 0.0f : (dot > 1.0f ? 1.0f : dot);
                        m_dummyPos = wxPoint2DDouble(p1.m_x + t * (p2.m_x - p1.m_x), p1.m_y + t * (p2.m_y - p1.m_y));
                    }
                }
                else {
                    m_dummyPos = worldPt;
                }
            }
        }
        Refresh();
    }

    if (event.MiddleIsDown() || (event.RightIsDown() && m_toolMode == 0)) {
        if (m_lastCamX != -1 && m_lastCamY != -1) {
            m_camX += (float)(event.GetX() - m_lastCamX) / m_zoom;
            m_camY += (float)(event.GetY() - m_lastCamY) / m_zoom;
            Refresh();
        }
    }
    m_lastCamX = event.GetX(); m_lastCamY = event.GetY();

    if (!m_isEditMode) return;

    if (m_isDragging && m_toolMode == 0 && m_selectedPolyId != -1) {
        FltPolygon* flt = GetFilterById(m_selectedPolyId);
        if (flt) {
            if (m_selectedPointIdx == -1) {
                double dx = worldPt.m_x - m_lastDragPos.m_x; double dy = worldPt.m_y - m_lastDragPos.m_y;
                if (m_snapGrid && m_gridSize > 0) {
                    wxPoint2DDouble newPt0 = SnapToGrid(wxPoint2DDouble(flt->points[0].m_x + dx, flt->points[0].m_y + dy));
                    double snapDx = newPt0.m_x - flt->points[0].m_x; double snapDy = newPt0.m_y - flt->points[0].m_y;
                    if (snapDx != 0 || snapDy != 0) {
                        for (auto& pt : flt->points) { pt.m_x += snapDx; pt.m_y += snapDy; }
                        m_lastDragPos.m_x += snapDx; m_lastDragPos.m_y += snapDy; Refresh();
                    }
                }
                else {
                    for (auto& pt : flt->points) { pt.m_x += dx; pt.m_y += dy; }
                    m_lastDragPos = worldPt; Refresh();
                }
            }
            else if (m_selectedPointIdx < flt->points.size()) { flt->points[m_selectedPointIdx] = m_mousePos; Refresh(); }
        }
    }

    if (m_toolMode == 1 && !m_dummyMode) {
        if (m_tempPoints.size() >= 3) {
            double dx = m_tempPoints[0].m_x - worldPt.m_x; double dy = m_tempPoints[0].m_y - worldPt.m_y;
            if (dx * dx + dy * dy < (15.0 / m_zoom) * (15.0 / m_zoom)) { m_mousePos = m_tempPoints[0]; }
        }
        if (!m_tempPoints.empty()) Refresh();
    }
}

// Handles Ctrl+D (Dummy Mode), Ctrl+P (Show Paths), Escape (cancel eyedropper), and arrow-key nudging.
void FltCanvas::OnKeyDown(wxKeyEvent& event) {
    if (event.GetModifiers() == wxMOD_CONTROL && event.GetKeyCode() == 'D') {
        if (cb_ToggleDummyMode) cb_ToggleDummyMode();
        return;
    }
    if (event.GetModifiers() == wxMOD_CONTROL && event.GetKeyCode() == 'P') {
        if (cb_ToggleShowPaths) cb_ToggleShowPaths();
        return;
    }

    if (m_eyedropperMode && event.GetKeyCode() == WXK_ESCAPE) { SetEyedropperMode(false); return; }

    if (!m_isEditMode || m_toolMode != 0 || m_selectedPolyId == -1 || m_dummyMode) { event.Skip(); return; }

    int key = event.GetKeyCode(); double dx = 0, dy = 0; double step = (m_snapGrid && m_gridSize > 0) ? m_gridSize : 1.0;
    if (key == WXK_UP) dy = -step; else if (key == WXK_DOWN) dy = step;
    else if (key == WXK_LEFT) dx = -step; else if (key == WXK_RIGHT) dx = step;
    else { event.Skip(); return; }

    FltPolygon* flt = GetFilterById(m_selectedPolyId);
    if (flt) {
        FltScene oldScene = GetScene();
        if (m_selectedPointIdx == -1) { for (auto& pt : flt->points) { pt.m_x += dx; pt.m_y += dy; } }
        else if (m_selectedPointIdx >= 0 && m_selectedPointIdx < flt->points.size()) {
            flt->points[m_selectedPointIdx].m_x += dx; flt->points[m_selectedPointIdx].m_y += dy;
        }
        m_hasUnsavedChanges = true;
        if (cb_PushHistory) cb_PushHistory(oldScene, GetScene(), "Klávesový posun filtru");
        if (cb_PathsChanged) cb_PathsChanged();
        Refresh();
    }
}

// Cancels eyedropper mode, or finalizes and commits a newly drawn filter polygon (if >= 3 vertices).
void FltCanvas::OnMouseRightDown(wxMouseEvent& event) {
    if (m_eyedropperMode) { SetEyedropperMode(false); return; }
    if (!m_isLoaded || !m_isEditMode || m_dummyMode) { event.Skip(); return; }

    if (m_toolMode == 1) {
        if (m_tempPoints.size() >= 3) {
            FltScene oldScene = GetScene();
            FltPolygon newFlt;
            newFlt.id = GenerateNextPolyId();
            newFlt.filterId = GenerateNextTrueId();

            int maxType = 0;
            for (const auto& p : m_filters) { if (p.type > maxType) maxType = p.type; }

            newFlt.type = maxType + 1;
            newFlt.unk1 = 1;
            newFlt.blendMode = 0;
            newFlt.flag = -1;
            newFlt.unk2 = 0;
            newFlt.unk3 = 0;
            newFlt.points = m_tempPoints;

            newFlt.colorFlag = 16;
            newFlt.colorEdgeFlag = 0;

            newFlt.color = wxColour(255, 50, 50, 0);
            newFlt.colorEdge = wxColour(0, 0, 0, 0);

            newFlt.isGradient = false;
            newFlt.isVisible = true;

            m_filters.push_back(newFlt);
            m_tempPoints.clear();
            m_hasUnsavedChanges = true;

            if (cb_PushHistory) cb_PushHistory(oldScene, GetScene(), "Vytvořen polygon filtru");
            if (cb_PathsChanged) cb_PathsChanged();
        }
        else { m_tempPoints.clear(); }
        Refresh();
    }
}

// Renders a filter polygon with solid or radial-gradient fill, vertex handles, and non-overlapping labels.
void FltCanvas::DrawCleanPolygon(wxGraphicsContext* gc, const std::vector<wxPoint2DDouble>& pts, const wxColour& color, int id, std::vector<wxPoint2DDouble>& drawnLabels, bool isSelected) {
    if (pts.size() < 3) return;
    double cx = 0, cy = 0; for (const auto& p : pts) { cx += p.m_x; cy += p.m_y; }
    cx /= pts.size(); cy /= pts.size();

    FltPolygon* flt = GetFilterById(id);
    bool isGradient = (flt && flt->isGradient);

    wxGraphicsPath path = gc->CreatePath();
    path.MoveToPoint(pts[0]);
    for (size_t p = 1; p < pts.size(); ++p) path.AddLineToPoint(pts[p]);
    path.CloseSubpath();

    int displayAlpha = color.Alpha(); if (displayAlpha == 0) displayAlpha = 120;
    wxColour renderColor = wxColour(color.Red(), color.Green(), color.Blue(), displayAlpha);

    if (isSelected) gc->SetPen(wxPen(wxColour(255, 255, 0, 255), 4, wxPENSTYLE_DOT));
    else gc->SetPen(wxPen(wxColour(renderColor.Red(), renderColor.Green(), renderColor.Blue(), 255), 3, wxPENSTYLE_DOT));

    if (isGradient) {
        double maxR = 0;
        for (const auto& p : pts) {
            double r = std::sqrt((p.m_x - cx) * (p.m_x - cx) + (p.m_y - cy) * (p.m_y - cy));
            if (r > maxR) maxR = r;
        }

        wxColour centerCol = flt->color;
        wxColour edgeCol = flt->colorEdge;

        if (edgeCol.Alpha() == 0) edgeCol = wxColour(edgeCol.Red(), edgeCol.Green(), edgeCol.Blue(), 120);
        if (centerCol.Alpha() == 0) centerCol = wxColour(centerCol.Red(), centerCol.Green(), centerCol.Blue(), 120);

        gc->SetBrush(gc->CreateRadialGradientBrush(cx, cy, cx, cy, maxR, centerCol, edgeCol));
    }
    else {
        gc->SetBrush(wxBrush(renderColor));
    }

    gc->FillPath(path); gc->StrokePath(path);

    if (isGradient) {
        gc->SetPen(wxPen(wxColour(255, 255, 255, 180), 2, wxPENSTYLE_SOLID));
        gc->StrokeLine(cx - 10, cy, cx + 10, cy);
        gc->StrokeLine(cx, cy - 10, cx, cy + 10);
    }

    for (size_t i = 0; i < pts.size(); ++i) {
        bool isNodeSelected = (isSelected && m_selectedPointIdx == (int)i);
        if (isNodeSelected) {
            gc->SetBrush(wxBrush(wxColour(255, 255, 0, 255))); gc->DrawEllipse(pts[i].m_x - 5, pts[i].m_y - 5, 10, 10);
        }
        else {
            gc->SetBrush(wxBrush(wxColour(255, 255, 255, 200))); gc->DrawEllipse(pts[i].m_x - 3, pts[i].m_y - 3, 6, 6);
        }

        int overlap = 0;
        for (const auto& dl : drawnLabels) if (std::abs(dl.m_x - pts[i].m_x) < 15.0 && std::abs(dl.m_y - pts[i].m_y) < 15.0) overlap++;
        drawnLabels.push_back(pts[i]);

        gc->SetFont(wxFont(9, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), wxColour(200, 200, 200));
        gc->DrawText(std::to_string(i), pts[i].m_x + 5, pts[i].m_y + 5 + (overlap * 12));
    }

    int centerOverlap = 0;
    for (const auto& dl : drawnLabels) if (std::abs(dl.m_x - cx) < 15.0 && std::abs(dl.m_y - cy) < 15.0) centerOverlap++;
    drawnLabels.push_back(wxPoint2DDouble(cx, cy));

    gc->SetFont(wxFont(12, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), wxColour(255, 255, 255));
    gc->DrawText(wxString::Format("[%d]", flt->filterId), cx - 10, cy - 10 + (centerOverlap * 14));
}

// Main paint entry point: renders background, edit grid, optional .pth paths, filter polygons,
// live lighting-tinted dummy character preview, and draft draw-tool lines.
void FltCanvas::OnPaint(wxPaintEvent& event) {
    wxPaintDC dc(this); wxSize size = GetClientSize();
    bool isDark = wxSystemSettings::GetAppearance().IsDark();
    dc.SetBrush(wxBrush(isDark ? wxColour(30, 30, 30) : wxColour(242, 244, 248))); dc.SetPen(*wxTRANSPARENT_PEN);
    dc.DrawRectangle(0, 0, size.GetWidth(), size.GetHeight());

    if (!m_isLoaded) {
        dc.SetTextForeground(isDark ? wxColour(150, 150, 150) : wxColour(100, 105, 115)); wxString msg = L"Zvolte .flt soubor k zobrazení filtrů";
        wxSize textSize = dc.GetTextExtent(msg);
        dc.DrawText(msg, (size.GetWidth() - textSize.GetWidth()) / 2, (size.GetHeight() - textSize.GetHeight()) / 2);
        return;
    }

    auto gc = CreateGpuContext(dc);
    if (!gc) return;

    gc->Scale(m_zoom, m_zoom); gc->Translate(m_camX, m_camY);

    // 1. Room background
    if (m_useWhiteBackground) {
        gc->SetBrush(wxBrush(wxColour(255, 255, 255))); gc->SetPen(*wxTRANSPARENT_PEN); gc->DrawRectangle(0, 0, m_roomWidth, m_roomHeight);
    }
    else if (m_customBackground.IsOk()) gc->DrawBitmap(m_customBackground, 0, 0, m_customBackground.GetWidth(), m_customBackground.GetHeight());
    else if (m_defaultBackground.IsOk()) gc->DrawBitmap(m_defaultBackground, 0, 0, m_defaultBackground.GetWidth(), m_defaultBackground.GetHeight());
    else {
        gc->SetPen(wxPen(wxColour(255, 50, 50, 150), 2, wxPENSTYLE_SHORT_DASH)); gc->SetBrush(*wxTRANSPARENT_BRUSH); gc->DrawRectangle(0, 0, m_roomWidth, m_roomHeight);
    }

    // 2. Solid alignment grid in Edit Mode
    if (m_isEditMode && m_showGrid && m_gridSize > 0) {
        gc->SetPen(wxPen(wxColour(255, 255, 255, 50), 1, wxPENSTYLE_SOLID));
        wxGraphicsPath gridPath = gc->CreatePath();
        for (int x = 0; x < m_roomWidth; x += m_gridSize) { gridPath.MoveToPoint(x, 0); gridPath.AddLineToPoint(x, m_roomHeight); }
        for (int y = 0; y < m_roomHeight; y += m_gridSize) { gridPath.MoveToPoint(0, y); gridPath.AddLineToPoint(m_roomWidth, y); }
        gc->StrokePath(gridPath);
    }

    // 3. Optional sibling .pth walk-path overlay
    if (m_showPaths) {
        for (const auto& path : m_paths) {
            if (!path.isVisible || path.contours.empty()) continue;
            gc->SetPen(wxPen(wxColour(path.color.Red(), path.color.Green(), path.color.Blue(), 150), 2, wxPENSTYLE_LONG_DASH));
            gc->SetBrush(wxBrush(wxColour(path.color.Red(), path.color.Green(), path.color.Blue(), 30)));

            wxGraphicsPath gpath = gc->CreatePath();
            for (const auto& contour : path.contours) {
                if (contour.size() > 2) {
                    gpath.MoveToPoint(contour[0]);
                    for (size_t p = 1; p < contour.size(); ++p) gpath.AddLineToPoint(contour[p]);
                    gpath.CloseSubpath();
                }
                else if (contour.size() == 2) {
                    gc->StrokeLine(contour[0].m_x, contour[0].m_y, contour[1].m_x, contour[1].m_y);
                }
            }
            gc->FillPath(gpath, wxODDEVEN_RULE); gc->StrokePath(gpath);
        }
    }

    // 4. Visible filter polygons
    std::vector<wxPoint2DDouble> drawnLabels;
    for (const auto& flt : m_filters) {
        if (flt.isVisible) {
            bool isSelected = (m_isEditMode && m_selectedPolyId == flt.id);
            DrawCleanPolygon(gc.get(), flt.points, flt.color, flt.id, drawnLabels, isSelected);
        }
    }

    // 5. Live dummy character preview (perspective-scaled by active .pth path and tinted by smallest enclosing filter)
    if (m_dummyMode && m_dummyImageBase.IsOk() && m_dummyPathId != -1) {
        PthPath* path = nullptr;
        for (auto& p : m_paths) if (p.id == m_dummyPathId) { path = &p; break; }

        if (path && path->pathHeader.size() >= 5) {
            float ptX = m_dummyPos.m_x; float ptY = m_dummyPos.m_y;
            float scaleFar = path->pathHeader[2] / 1000.0f; float scaleNear = path->pathHeader[3] / 1000.0f;
            float currentScale = scaleFar;

            if (path->pathHeader[1] == 1 && !path->contours.empty() && path->contours[0].size() == 2) {
                float y0 = path->contours[0][0].m_y; float y1 = path->contours[0][1].m_y;
                if (y1 != y0) {
                    float dot = (float)(((ptY - y0) / (y1 - y0)));
                    float t = dot < 0.0f ? 0.0f : (dot > 1.0f ? 1.0f : dot);
                    currentScale = scaleFar + t * (scaleNear - scaleFar);
                }
            }
            else {
                float minY = 999999, maxY = -999999;
                for (const auto& c : path->contours) {
                    for (const auto& p : c) { if (p.m_y < minY) minY = p.m_y; if (p.m_y > maxY) maxY = p.m_y; }
                }
                if (maxY > minY) {
                    float dot = (float)(((ptY - minY) / (maxY - minY)));
                    float t = dot < 0.0f ? 0.0f : (dot > 1.0f ? 1.0f : dot);
                    currentScale = scaleFar + t * (scaleNear - scaleFar);
                }
            }

            // Evaluate lighting multiplier from the smallest-area enclosing filter polygon
            float multR = 1.0f, multG = 1.0f, multB = 1.0f;
            float dummyOverR = 0, dummyOverG = 0, dummyOverB = 0, dummyOverA = 0;
            bool hasAdditive = false; bool hasOverlay = false;

            const FltPolygon* activeFlt = nullptr;
            float smallestArea = 999999999.0f;

            for (const auto& flt : m_filters) {
                if (flt.isVisible && PointInPolygon(m_dummyPos, flt.points)) {
                    float minX = 99999.0f, maxX = -99999.0f, minY = 99999.0f, maxY = -99999.0f;
                    for (const auto& p : flt.points) {
                        if (p.m_x < minX) minX = p.m_x;
                        if (p.m_x > maxX) maxX = p.m_x;
                        if (p.m_y < minY) minY = p.m_y;
                        if (p.m_y > maxY) maxY = p.m_y;
                    }
                    float area = (maxX - minX) * (maxY - minY);

                    if (area < smallestArea) {
                        smallestArea = area;
                        activeFlt = &flt;
                    }
                }
            }

            if (activeFlt) {
                if (activeFlt->color.Alpha() == 0) {
                    float primaryR = activeFlt->color.Red() / 32.0f;
                    float primaryG = activeFlt->color.Green() / 32.0f;
                    float primaryB = activeFlt->color.Blue() / 32.0f;

                    bool forceGradient = (activeFlt->blendMode == 1 || activeFlt->blendMode == 2);

                    if (!activeFlt->isGradient && !forceGradient) {
                        // Mode 0: Hard edge multiplier
                        multR = primaryR; multG = primaryG; multB = primaryB;
                    }
                    else {
                        float edgeR = activeFlt->colorEdge.Red() / 32.0f;
                        float edgeG = activeFlt->colorEdge.Green() / 32.0f;
                        float edgeB = activeFlt->colorEdge.Blue() / 32.0f;

                        float t = 0.0f;

                        if (activeFlt->blendMode == 1) {
                            // Mode 1: X-Axis linear fade
                            float minX = 99999.0f, maxX = -99999.0f;
                            for (const auto& p : activeFlt->points) {
                                if (p.m_x < minX) minX = p.m_x;
                                if (p.m_x > maxX) maxX = p.m_x;
                            }
                            if (maxX > minX) t = (m_dummyPos.m_x - minX) / (maxX - minX);
                        }
                        else if (activeFlt->blendMode == 2) {
                            // Mode 2: Y-Axis linear fade
                            float minY = 99999.0f, maxY = -99999.0f;
                            for (const auto& p : activeFlt->points) {
                                if (p.m_y < minY) minY = p.m_y;
                                if (p.m_y > maxY) maxY = p.m_y;
                            }
                            if (maxY > minY) t = (m_dummyPos.m_y - minY) / (maxY - minY);
                        }
                        else {
                            // Mode 3: Radial distance fade from nearest polygon edge
                            float minDistToEdge = 999999.0f;
                            for (size_t i = 0, j = activeFlt->points.size() - 1; i < activeFlt->points.size(); j = i++) {
                                auto p1 = activeFlt->points[j]; auto p2 = activeFlt->points[i];
                                float l2 = (p1.m_x - p2.m_x) * (p1.m_x - p2.m_x) + (p1.m_y - p2.m_y) * (p1.m_y - p2.m_y);
                                if (l2 > 0.0f) {
                                    float dot = (float)(((m_dummyPos.m_x - p1.m_x) * (p2.m_x - p1.m_x) + (m_dummyPos.m_y - p1.m_y) * (p2.m_y - p1.m_y)) / l2);
                                    float projX = p1.m_x + std::max(0.0f, std::min(1.0f, dot)) * (p2.m_x - p1.m_x);
                                    float projY = p1.m_y + std::max(0.0f, std::min(1.0f, dot)) * (p2.m_y - p1.m_y);
                                    float dist = std::sqrt((m_dummyPos.m_x - projX) * (m_dummyPos.m_x - projX) + (m_dummyPos.m_y - projY) * (m_dummyPos.m_y - projY));
                                    if (dist < minDistToEdge) minDistToEdge = dist;
                                }
                            }

                            float fadeRadius = (float)activeFlt->filterId;
                            if (fadeRadius > 0.0f) {
                                t = minDistToEdge / fadeRadius;
                            }
                        }

                        t = std::max(0.0f, std::min(1.0f, t));

                        multR = edgeR * (1.0f - t) + primaryR * t;
                        multG = edgeG * (1.0f - t) + primaryG * t;
                        multB = edgeB * (1.0f - t) + primaryB * t;
                    }
                    hasAdditive = true;
                }
                else {
                    dummyOverA = activeFlt->color.Alpha() / 255.0f;
                    dummyOverR = activeFlt->color.Red();
                    dummyOverG = activeFlt->color.Green();
                    dummyOverB = activeFlt->color.Blue();
                    hasOverlay = true;
                }
            }
            else {
                hasAdditive = false;
            }

            // Apply computed lighting/overlay tint to the dummy sprite pixels
            wxImage tintedImg = m_dummyImageBase.Copy();
            unsigned char* data = tintedImg.GetData();
            unsigned char* alpha = tintedImg.HasAlpha() ? tintedImg.GetAlpha() : nullptr;
            int pxCount = tintedImg.GetWidth() * tintedImg.GetHeight();

            for (int i = 0; i < pxCount; i++) {
                if (alpha && alpha[i] == 0) continue;

                float r = data[i * 3]; float g = data[i * 3 + 1]; float b = data[i * 3 + 2];

                if (hasOverlay) {
                    r = r * (1.0f - dummyOverA) + dummyOverR;
                    g = g * (1.0f - dummyOverA) + dummyOverG;
                    b = b * (1.0f - dummyOverA) + dummyOverB;
                }
                if (hasAdditive) {
                    r *= multR; g *= multG; b *= multB;
                }

                int finalR = (int)r; if (finalR < 0) finalR = 0; else if (finalR > 255) finalR = 255;
                int finalG = (int)g; if (finalG < 0) finalG = 0; else if (finalG > 255) finalG = 255;
                int finalB = (int)b; if (finalB < 0) finalB = 0; else if (finalB > 255) finalB = 255;

                data[i * 3] = finalR;
                data[i * 3 + 1] = finalG;
                data[i * 3 + 2] = finalB;
            }

            wxBitmap finalBmp(tintedImg);
            double imgW = finalBmp.GetWidth() * currentScale; double imgH = finalBmp.GetHeight() * currentScale;

            gc->DrawBitmap(finalBmp, ptX - (imgW / 2.0), ptY - imgH, imgW, imgH);

            if (hasAdditive || hasOverlay) {
                gc->SetFont(wxFont(10, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), *wxWHITE);
                gc->DrawText(wxString::Format("Násobič světla: %.2fx", multR), ptX + 20, ptY - 20);
            }
        }
    }

    // 6. Draft polygon preview and loop-close snap ring for the Draw tool
    if (m_isEditMode && m_toolMode == 1 && !m_tempPoints.empty() && !m_dummyMode) {
        gc->SetPen(wxPen(wxColour(0, 255, 255, 255), 2, wxPENSTYLE_SHORT_DASH));
        for (size_t i = 0; i < m_tempPoints.size() - 1; ++i) gc->StrokeLine(m_tempPoints[i].m_x, m_tempPoints[i].m_y, m_tempPoints[i + 1].m_x, m_tempPoints[i + 1].m_y);
        gc->StrokeLine(m_tempPoints.back().m_x, m_tempPoints.back().m_y, m_mousePos.m_x, m_mousePos.m_y);

        gc->SetBrush(wxBrush(wxColour(0, 255, 255, 200))); gc->SetPen(*wxTRANSPARENT_PEN);
        for (const auto& pt : m_tempPoints) gc->DrawEllipse(pt.m_x - 3, pt.m_y - 3, 6, 6);

        if (m_tempPoints.size() >= 3) {
            double dx = m_tempPoints[0].m_x - m_mousePos.m_x; double dy = m_tempPoints[0].m_y - m_mousePos.m_y;
            if (dx * dx + dy * dy <= (15.0 / m_zoom) * (15.0 / m_zoom)) {
                gc->SetPen(wxPen(wxColour(255, 255, 0, 255), 2)); gc->SetBrush(*wxTRANSPARENT_BRUSH);
                gc->DrawEllipse(m_tempPoints[0].m_x - 8, m_tempPoints[0].m_y - 8, 16, 16);
            }
        }
    }

    gc.reset();

    // 7. Screen-space HUD status text
    dc.SetTextForeground(isDark ? *wxWHITE : wxColour(30, 35, 45));
    dc.SetFont(wxFont(9, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_NORMAL));
    dc.DrawText(wxString::Format("Načteno %d filtrů.", (int)m_filters.size()), 10, 10);
    if (m_isEditMode && m_toolMode == 1) {
        dc.SetTextForeground(isDark ? wxColour(0, 255, 255) : wxColour(0, 115, 185));
        dc.DrawText("Kreslení: Levý klik pro bod | Pravý klik pro uzavření a uložení", 10, 30);
    }
}
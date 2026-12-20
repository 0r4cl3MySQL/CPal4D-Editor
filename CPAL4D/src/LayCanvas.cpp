#include "LayCanvas.h"
#include <wx/dcclient.h>
#include <wx/graphics.h>
#include <algorithm>
#include <cmath>
#include <map>

// Initializes the LAY viewport and binds paint, mouse, keyboard, and hover-focus handlers.
LayCanvas::LayCanvas(wxWindow* parent)
    : wxPanel(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxFULL_REPAINT_ON_RESIZE | wxWANTS_CHARS)
{
    SetBackgroundStyle(wxBG_STYLE_PAINT);

    Bind(wxEVT_PAINT, &LayCanvas::OnPaint, this);
    Bind(wxEVT_SIZE, &LayCanvas::OnSize, this);
    Bind(wxEVT_MOUSEWHEEL, &LayCanvas::OnMouseWheel, this);
    Bind(wxEVT_LEFT_DOWN, &LayCanvas::OnLeftDown, this);
    Bind(wxEVT_LEFT_UP, &LayCanvas::OnLeftUp, this);
    Bind(wxEVT_RIGHT_DOWN, &LayCanvas::OnRightDown, this);
    Bind(wxEVT_MOTION, &LayCanvas::OnMouseDrag, this);
    Bind(wxEVT_CHAR_HOOK, &LayCanvas::OnKeyDown, this);
    Bind(wxEVT_KEY_UP, &LayCanvas::OnKeyUp, this);

    // Grab focus on mouse enter so Delete/Space/Alt shortcuts work immediately
    Bind(wxEVT_ENTER_WINDOW, [this](wxMouseEvent& e) {
        SetFocus();
        e.Skip();
        });
}

LayCanvas::~LayCanvas() {}

// Resets all layers, room sprites, selection, camera test offsets, and viewport zoom/pan.
void LayCanvas::ClearCanvas() {
    m_scene = LayScene();
    m_roomSprites.clear();
    m_isLoaded = false;
    m_hasUnsavedChanges = false;
    m_filename = "";
    m_selectedLayerIdx = -1;
    m_highlightedSpriteIdx = -1;
    m_toolMode = 0;
    m_cameraTestEnabled = false;
    m_testCamX = 0;
    m_testCamY = 0;
    m_zoom = 1.0f;
    m_camX = 0.0f;
    m_camY = 0.0f;
    Refresh();
}

// Locates the sibling .spr file, decodes all referenced .gfx frames, computes room bounds, and sorts back-to-front by Z.
void LayCanvas::LoadRoomSprites(const std::filesystem::path& layPath, const std::filesystem::path& editRoot) {
    m_roomSprites.clear();
    m_roomWidth = 800;
    m_roomHeight = 600;

    std::filesystem::path sprPath = layPath;
    sprPath.replace_extension(".spr");

    if (!std::filesystem::exists(sprPath)) {
        std::string stemName = layPath.stem().string() + ".spr";
        std::filesystem::path parentName = layPath.parent_path().filename();
        std::filesystem::path tryExported = editRoot / "Exported-cdromek.res" / "adv" / parentName / stemName;
        if (std::filesystem::exists(tryExported)) {
            sprPath = tryExported;
        }
    }

    if (!std::filesystem::exists(sprPath)) return;

    auto defs = SprDecoder::GetGfxPaths(sprPath);
    std::map<std::string, std::vector<wxImage> > gfxCache;

    for (const auto& def : defs) {
        LayPreviewSprite ps;
        ps.def = def;

        if (!def.gfxPath.empty() && def.frameIndex >= 0) {
            std::string normPath = def.gfxPath;
            std::replace(normPath.begin(), normPath.end(), '\\', '/');

            std::filesystem::path gfxFull = editRoot / "Edited" / normPath;
            if (!std::filesystem::exists(gfxFull)) {
                gfxFull = editRoot / "Exported-cdromek.res" / normPath;
            }
            if (!std::filesystem::exists(gfxFull)) {
                gfxFull = editRoot / normPath;
            }
            if (!std::filesystem::exists(gfxFull)) {
                gfxFull = sprPath.parent_path() / std::filesystem::path(normPath).filename();
            }

            if (std::filesystem::exists(gfxFull)) {
                std::string cacheKey = gfxFull.string();
                if (gfxCache.find(cacheKey) == gfxCache.end()) {
                    gfxCache[cacheKey] = GfxDecoder::DecodeInRAM(gfxFull);
                }

                const auto& frames = gfxCache[cacheKey];
                if (def.frameIndex < static_cast<int>(frames.size())) {
                    const wxImage& img = frames[def.frameIndex];
                    if (img.IsOk()) {
                        ps.width = img.GetWidth();
                        ps.height = img.GetHeight();
                        ps.bitmap = wxBitmap(img);

                        ps.offsetX = img.HasOption("OffsetX") ? img.GetOptionInt("OffsetX") : 0;
                        ps.offsetY = img.HasOption("OffsetY") ? img.GetOptionInt("OffsetY") : 0;

                        int right = def.x + ps.offsetX + ps.width;
                        int bottom = def.y + ps.offsetY + ps.height;
                        if (right > m_roomWidth) m_roomWidth = right;
                        if (bottom > m_roomHeight) m_roomHeight = bottom;

                        if (def.x == 0 && def.y == 0 && ps.width >= 640 && ps.height >= 480) {
                            m_roomWidth = std::max(m_roomWidth, ps.width);
                            m_roomHeight = std::max(m_roomHeight, ps.height);
                        }
                    }
                }
            }
        }
        m_roomSprites.push_back(ps);
    }

    // Sort descending by Z so background sprites render first and foreground sprites last
    std::stable_sort(m_roomSprites.begin(), m_roomSprites.end(), [](const LayPreviewSprite& a, const LayPreviewSprite& b) {
        return a.def.z > b.def.z;
        });
}

void LayCanvas::LoadLayFile(const std::filesystem::path& filepath, const std::filesystem::path& editRoot) {
    ClearCanvas();
    if (!std::filesystem::exists(filepath)) return;

    m_currentFilePath = filepath;
    m_editRoot = editRoot;
    m_filename = filepath.filename().string();
    m_scene = LayDecoder::Decode(filepath);
    m_isLoaded = true;
    m_selectedLayerIdx = -1;

    LoadRoomSprites(filepath, editRoot);
    ZoomToFit();
    Refresh();
}

void LayCanvas::ZoomToFit() {
    wxSize size = GetClientSize();
    if (size.GetWidth() < 100 || size.GetHeight() < 100) return;

    float zoomX = static_cast<float>(size.GetWidth()) / static_cast<float>(m_roomWidth);
    float zoomY = static_cast<float>(size.GetHeight()) / static_cast<float>(m_roomHeight);

    m_zoom = std::clamp(std::min(zoomX, zoomY) * 0.95f, 0.1f, 5.0f);

    m_camX = (static_cast<float>(size.GetWidth()) / m_zoom - static_cast<float>(m_roomWidth)) / 2.0f;
    m_camY = (static_cast<float>(size.GetHeight()) / m_zoom - static_cast<float>(m_roomHeight)) / 2.0f;
}

// Replicates engine sub_516400 backward scan to find the active layer for spriteZ (<= thresholdId).
int LayCanvas::FindMatchingLayerIndex(int spriteZ) const {
    if (m_scene.layers.empty()) return -1;

    int idx = static_cast<int>(m_scene.layers.size()) - 1;
    while (idx >= 0 && spriteZ > m_scene.layers[idx].thresholdId) {
        idx--;
    }
    return idx;
}

int LayCanvas::FindExactLayerIndex(int spriteZ) const {
    for (size_t i = 0; i < m_scene.layers.size(); ++i) {
        if (m_scene.layers[i].thresholdId == spriteZ) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

void LayCanvas::ComputeParallaxOffset(int spriteZ, int camX, int camY, int& outOffsetX, int& outOffsetY) const {
    int idx = FindExactLayerIndex(spriteZ);
    if (idx < 0) {
        idx = FindMatchingLayerIndex(spriteZ);
    }
    if (idx < 0 || idx >= static_cast<int>(m_scene.layers.size())) {
        outOffsetX = 0;
        outOffsetY = 0;
        return;
    }
    const auto& lay = m_scene.layers[idx];
    outOffsetX = static_cast<int>(std::trunc(static_cast<float>(camX) * lay.scaleX));
    outOffsetY = static_cast<int>(std::trunc(static_cast<float>(camY) * lay.scaleY));
}

LayCanvasState LayCanvas::CaptureState() const {
    LayCanvasState st;
    st.scene = m_scene;
    st.selectedLayerIdx = m_selectedLayerIdx;
    return st;
}

void LayCanvas::RestoreState(const LayCanvasState& state) {
    m_scene = state.scene;
    m_selectedLayerIdx = state.selectedLayerIdx;
    m_highlightedSpriteIdx = -1;
    m_hasUnsavedChanges = true;
    if (cb_LayersChanged) cb_LayersChanged();
    if (cb_SelectionChanged) cb_SelectionChanged();
    Refresh();
}

void LayCanvas::SetEditMode(bool enable) {
    if (m_editMode == enable) return;
    m_editMode = enable;
    if (!m_editMode) {
        m_toolMode = 0;
        m_cameraTestEnabled = false;
        m_testCamX = 0;
        m_testCamY = 0;
        m_selectedLayerIdx = -1;
        m_highlightedSpriteIdx = -1;
    }
    Refresh();
}

void LayCanvas::SetToolMode(int mode) {
    m_toolMode = mode;
    if (cb_SelectionChanged) cb_SelectionChanged();
    Refresh();
}

void LayCanvas::SetCameraTestEnabled(bool enable) {
    m_cameraTestEnabled = enable;
    if (!m_cameraTestEnabled) {
        m_testCamX = 0;
        m_testCamY = 0;
    }
    if (cb_LayersChanged) cb_LayersChanged();
    Refresh();
}

void LayCanvas::SelectLayerByIndex(int index) {
    if (index < -1 || index >= static_cast<int>(m_scene.layers.size())) index = -1;
    if (m_selectedLayerIdx != index) {
        m_selectedLayerIdx = index;
        if (cb_SelectionChanged) cb_SelectionChanged();
        Refresh();
    }
}

void LayCanvas::SetHighlightedSpriteIndex(int sprIdx) {
    if (sprIdx < -1 || sprIdx >= static_cast<int>(m_roomSprites.size())) sprIdx = -1;
    m_highlightedSpriteIdx = sprIdx;
    Refresh();
}

// Adds a new parallax layer at preferredZ (or the highlighted/first unassigned sprite Z)
// and automatically inserts a 0.00 blocker layer for the next foreground sprite if needed.
void LayCanvas::AddNewLayer(int preferredZ) {
    if (!m_editMode || !m_isLoaded) return;

    int newZ = preferredZ;

    if (newZ < 0 && m_highlightedSpriteIdx >= 0 && m_highlightedSpriteIdx < static_cast<int>(m_roomSprites.size())) {
        newZ = m_roomSprites[m_highlightedSpriteIdx].def.z;
    }

    if (newZ < 0) {
        newZ = 20;
        for (int i = static_cast<int>(m_roomSprites.size()) - 1; i >= 0; --i) {
            int sprZ = m_roomSprites[i].def.z;
            if (FindExactLayerIndex(sprZ) < 0) {
                newZ = sprZ;
                break;
            }
        }
    }

    LayCanvasState oldState = CaptureState();

    // If a 0.00 blocker layer already exists at newZ, activate it with 0.15f instead of duplicating
    int existingIdx = FindExactLayerIndex(newZ);
    if (existingIdx >= 0) {
        if (std::abs(m_scene.layers[existingIdx].scaleX) < 0.0001f && std::abs(m_scene.layers[existingIdx].scaleY) < 0.0001f) {
            m_scene.layers[existingIdx].scaleX = 0.15f;
            m_scene.layers[existingIdx].SyncLegacyAliases();
            m_hasUnsavedChanges = true;
            std::string desc = wxString::Format(L"Aktivována vrstva .lay (Z = %d)", newZ).ToStdString();
            if (cb_PushHistory) cb_PushHistory(oldState, CaptureState(), desc);
            if (cb_LayersChanged) cb_LayersChanged();
        }
        m_toolMode = 0;
        SelectLayerByIndex(existingIdx);
        Refresh();
        return;
    }

    LayLayer newLayer;
    newLayer.layerId = newZ;
    newLayer.thresholdId = newZ;
    newLayer.scaleX = 0.15f;
    newLayer.scaleY = 0.00f;
    newLayer.isVisible = true;
    newLayer.SyncLegacyAliases();
    m_scene.layers.push_back(newLayer);

    // Auto-protect: insert a stationary 0.00 blocker layer for the closest foreground sprite (sprZ < newZ)
    // so it doesn't inherit the new layer's parallax scroll
    int nextFrontZ = -1;
    for (const auto& sp : m_roomSprites) {
        if (sp.def.z < newZ && sp.def.z > nextFrontZ) {
            nextFrontZ = sp.def.z;
        }
    }
    if (nextFrontZ >= 0 && FindExactLayerIndex(nextFrontZ) < 0) {
        int matchBefore = FindMatchingLayerIndex(nextFrontZ);
        bool wasStationary = (matchBefore < 0) ||
            (std::abs(m_scene.layers[matchBefore].scaleX) < 0.0001f && std::abs(m_scene.layers[matchBefore].scaleY) < 0.0001f);

        if (wasStationary) {
            LayLayer blocker;
            blocker.layerId = nextFrontZ;
            blocker.thresholdId = nextFrontZ;
            blocker.scaleX = 0.00f;
            blocker.scaleY = 0.00f;
            blocker.isVisible = true;
            blocker.SyncLegacyAliases();
            m_scene.layers.push_back(blocker);
        }
    }

    std::stable_sort(m_scene.layers.begin(), m_scene.layers.end(), [](const LayLayer& a, const LayLayer& b) {
        return a.thresholdId > b.thresholdId;
        });

    m_scene.layerCount = static_cast<int>(m_scene.layers.size());
    m_selectedLayerIdx = FindExactLayerIndex(newZ);
    m_hasUnsavedChanges = true;
    m_toolMode = 0;

    std::string desc = wxString::Format(L"Přidána nová vrstva .lay (Z = %d, s auto-ochranou)", newZ).ToStdString();
    if (cb_PushHistory) cb_PushHistory(oldState, CaptureState(), desc);
    if (cb_LayersChanged) cb_LayersChanged();
    if (cb_SelectionChanged) cb_SelectionChanged();
    Refresh();
}

// Removes the currently selected layer and pushes an undoable state snapshot.
void LayCanvas::DeleteSelectedLayer() {
    if (!m_editMode || m_selectedLayerIdx < 0 || m_selectedLayerIdx >= static_cast<int>(m_scene.layers.size())) return;

    LayCanvasState oldState = CaptureState();
    int removedZ = m_scene.layers[m_selectedLayerIdx].thresholdId;

    m_scene.layers.erase(m_scene.layers.begin() + m_selectedLayerIdx);
    m_scene.layerCount = static_cast<int>(m_scene.layers.size());

    m_selectedLayerIdx = -1;
    m_highlightedSpriteIdx = -1;
    m_hasUnsavedChanges = true;

    std::string desc = wxString::Format(L"Smazána vrstva Z = %d", removedZ).ToStdString();
    if (cb_PushHistory) cb_PushHistory(oldState, CaptureState(), desc);
    if (cb_LayersChanged) cb_LayersChanged();
    if (cb_SelectionChanged) cb_SelectionChanged();
    Refresh();
}

void LayCanvas::SetLayerVisibilityByIndex(int index, bool visible) {
    if (index >= 0 && index < static_cast<int>(m_scene.layers.size())) {
        m_scene.layers[index].isVisible = visible;
        if (cb_LayersChanged) cb_LayersChanged();
        Refresh();
    }
}

// Updates a layer's Z-depth threshold, re-sorts layers descending, and records undo history.
void LayCanvas::SetLayerThresholdByIndex(int index, int thresholdZ) {
    if (!m_editMode) return;
    if (index >= 0 && index < static_cast<int>(m_scene.layers.size())) {
        if (m_scene.layers[index].thresholdId == thresholdZ) return;

        LayCanvasState oldState = CaptureState();
        m_scene.layers[index].thresholdId = thresholdZ;
        m_scene.layers[index].layerId = thresholdZ;
        m_scene.layers[index].SyncLegacyAliases();

        std::stable_sort(m_scene.layers.begin(), m_scene.layers.end(), [](const LayLayer& a, const LayLayer& b) {
            return a.thresholdId > b.thresholdId;
            });

        m_selectedLayerIdx = FindExactLayerIndex(thresholdZ);

        m_hasUnsavedChanges = true;
        std::string desc = wxString::Format(L"Změna Z-Depth hranice vrstvy na %d", thresholdZ).ToStdString();
        if (cb_PushHistory) cb_PushHistory(oldState, CaptureState(), desc);
        if (cb_LayersChanged) cb_LayersChanged();
        if (cb_SelectionChanged) cb_SelectionChanged();
        Refresh();
    }
}

void LayCanvas::SetLayerScaleXByIndex(int index, float scaleX) {
    if (!m_editMode) return;
    if (index >= 0 && index < static_cast<int>(m_scene.layers.size())) {
        if (std::abs(m_scene.layers[index].scaleX - scaleX) < 0.0001f) return;

        LayCanvasState oldState = CaptureState();
        m_scene.layers[index].scaleX = scaleX;
        m_scene.layers[index].SyncLegacyAliases();
        m_hasUnsavedChanges = true;

        std::string desc = wxString::Format(L"Změna ScaleX vrstvy [%d] na %.2f", index, scaleX).ToStdString();
        if (cb_PushHistory) cb_PushHistory(oldState, CaptureState(), desc);
        if (cb_LayersChanged) cb_LayersChanged();
        Refresh();
    }
}

void LayCanvas::SetLayerScaleYByIndex(int index, float scaleY) {
    if (!m_editMode) return;
    if (index >= 0 && index < static_cast<int>(m_scene.layers.size())) {
        if (std::abs(m_scene.layers[index].scaleY - scaleY) < 0.0001f) return;

        LayCanvasState oldState = CaptureState();
        m_scene.layers[index].scaleY = scaleY;
        m_scene.layers[index].SyncLegacyAliases();
        m_hasUnsavedChanges = true;

        std::string desc = wxString::Format(L"Změna ScaleY vrstvy [%d] na %.2f", index, scaleY).ToStdString();
        if (cb_PushHistory) cb_PushHistory(oldState, CaptureState(), desc);
        if (cb_LayersChanged) cb_LayersChanged();
        Refresh();
    }
}

void LayCanvas::SetTestCamOffset(int camX, int camY) {
    if (m_snapToGrid && m_gridSize > 0) {
        camX = static_cast<int>(std::round(static_cast<float>(camX) / m_gridSize)) * m_gridSize;
        camY = static_cast<int>(std::round(static_cast<float>(camY) / m_gridSize)) * m_gridSize;
    }
    if (m_testCamX == camX && m_testCamY == camY) return;

    m_testCamX = camX;
    m_testCamY = camY;
    if (cb_CamOffsetChanged) cb_CamOffsetChanged();
    Refresh(false);
}

void LayCanvas::OnSize(wxSizeEvent& event) {
    Refresh();
    event.Skip();
}

void LayCanvas::OnMouseWheel(wxMouseEvent& event) {
    float oldZoom = m_zoom;
    if (event.GetWheelRotation() > 0) m_zoom *= 1.1f;
    else m_zoom *= 0.9f;

    m_zoom = std::clamp(m_zoom, 0.1f, 5.0f);

    float mouseX = static_cast<float>(event.GetX());
    float mouseY = static_cast<float>(event.GetY());

    m_camX = (mouseX / m_zoom) - ((mouseX / oldZoom) - m_camX);
    m_camY = (mouseY / m_zoom) - ((mouseY / oldZoom) - m_camY);
    Refresh();
}

void LayCanvas::OnRightDown(wxMouseEvent& event) {
    if (m_isLoaded && m_editMode && m_toolMode == 1) {
        SetToolMode(0);
        return;
    }
    event.Skip();
}

// Handles camera-test drag initiation, 1-click layer creation, and front-to-back sprite hit-testing.
void LayCanvas::OnLeftDown(wxMouseEvent& event) {
    SetFocus();
    wxPoint pt = event.GetPosition();
    m_lastMouseX = pt.x;
    m_lastMouseY = pt.y;

    if (!m_isLoaded) return;

    if (m_cameraTestEnabled) {
        m_isDraggingTestCam = true;
        return;
    }

    if (m_editMode && m_toolMode == 1 && m_highlightedSpriteIdx >= 0 && m_highlightedSpriteIdx < static_cast<int>(m_roomSprites.size())) {
        AddNewLayer(m_roomSprites[m_highlightedSpriteIdx].def.z);
        return;
    }

    float worldX = (pt.x / m_zoom) - m_camX;
    float worldY = (pt.y / m_zoom) - m_camY;

    // Hit-test visible parallax sprites from front to back
    for (int i = static_cast<int>(m_roomSprites.size()) - 1; i >= 0; --i) {
        const auto& sp = m_roomSprites[i];
        if (!sp.bitmap.IsOk()) continue;

        int exactLayIdx = FindExactLayerIndex(sp.def.z);
        bool hasNonZeroParallax = false;
        if (exactLayIdx >= 0) {
            hasNonZeroParallax = (std::abs(m_scene.layers[exactLayIdx].scaleX) > 0.0001f ||
                std::abs(m_scene.layers[exactLayIdx].scaleY) > 0.0001f);
            if (!m_scene.layers[exactLayIdx].isVisible) continue;
        }

        bool isHighlighted = (i == m_highlightedSpriteIdx);
        bool isSelectedLayer = (exactLayIdx >= 0 && exactLayIdx == m_selectedLayerIdx);

        if (!hasNonZeroParallax && !isSelectedLayer && !isHighlighted && !m_showHiddenSprites) {
            continue;
        }

        int offX = 0, offY = 0;
        if (exactLayIdx >= 0) {
            const auto& lay = m_scene.layers[exactLayIdx];
            offX = static_cast<int>(std::trunc(static_cast<float>(m_testCamX) * lay.scaleX));
            offY = static_cast<int>(std::trunc(static_cast<float>(m_testCamY) * lay.scaleY));
        }

        double drawX = sp.def.x + sp.offsetX + offX;
        double drawY = sp.def.y + sp.offsetY + offY;
        wxRect2DDouble spRect(drawX, drawY, sp.width, sp.height);

        if (spRect.Contains(wxPoint2DDouble(worldX, worldY)) && (sp.width < m_roomWidth || hasNonZeroParallax || isSelectedLayer)) {
            m_highlightedSpriteIdx = i;

            if (m_editMode && m_toolMode == 1) {
                AddNewLayer(sp.def.z);
                return;
            }

            if (exactLayIdx >= 0) {
                SelectLayerByIndex(exactLayIdx);
            }
            else {
                SelectLayerByIndex(-1);
                if (cb_SelectionChanged) cb_SelectionChanged();
                Refresh();
            }
            return;
        }
    }

    // Empty-space click clears selection
    m_highlightedSpriteIdx = -1;
    if (m_selectedLayerIdx != -1) {
        SelectLayerByIndex(-1);
    }
    else {
        if (cb_SelectionChanged) cb_SelectionChanged();
        Refresh();
    }
}

void LayCanvas::OnLeftUp(wxMouseEvent& event) {
    m_isDraggingTestCam = false;
    event.Skip();
}

// Handles middle/right-drag viewport panning and left-drag parallax camera testing (Shift unlocks Y axis).
void LayCanvas::OnMouseDrag(wxMouseEvent& event) {
    if (event.MiddleIsDown() || event.RightIsDown()) {
        m_camX += static_cast<float>(event.GetX() - m_lastMouseX) / m_zoom;
        m_camY += static_cast<float>(event.GetY() - m_lastMouseY) / m_zoom;
        Refresh();
    }
    else if (event.LeftIsDown() && m_isDraggingTestCam && m_cameraTestEnabled) {
        int dx = static_cast<int>(std::round(static_cast<float>(event.GetX() - m_lastMouseX) / m_zoom));
        int dy = event.ShiftDown()
            ? static_cast<int>(std::round(static_cast<float>(event.GetY() - m_lastMouseY) / m_zoom))
            : 0;
        SetTestCamOffset(m_testCamX + dx, m_testCamY + dy);
    }

    m_lastMouseX = event.GetX();
    m_lastMouseY = event.GetY();
}

// Handles Alt (hide bounding boxes), Delete/Backspace (remove layer), and Space (reset test camera).
void LayCanvas::OnKeyDown(wxKeyEvent& event) {
    int key = event.GetKeyCode();
    if (key == WXK_ALT) {
        Refresh();
        event.Skip();
        return;
    }
    if (key == WXK_DELETE || key == WXK_BACK) {
        if (m_editMode && m_selectedLayerIdx >= 0 && !m_cameraTestEnabled) {
            DeleteSelectedLayer();
            return;
        }
    }
    else if (key == WXK_SPACE) {
        SetTestCamOffset(0, 0);
        return;
    }
    event.Skip();
}

void LayCanvas::OnKeyUp(wxKeyEvent& event) {
    if (event.GetKeyCode() == WXK_ALT) {
        Refresh();
    }
    event.Skip();
}

// Renders room bounds, parallax-shifted room sprites with pivot/Z badges (hidden while Alt is held),
// optional alignment grid, and the 800x600 camera test viewport frame.
void LayCanvas::OnPaint(wxPaintEvent& event) {
    wxPaintDC dc(this);
    wxSize size = GetClientSize();

    bool isDark = wxSystemSettings::GetAppearance().IsDark();
    dc.SetBrush(wxBrush(isDark ? wxColour(30, 30, 30) : wxColour(242, 244, 248)));
    dc.SetPen(*wxTRANSPARENT_PEN);
    dc.DrawRectangle(0, 0, size.GetWidth(), size.GetHeight());

    if (!m_isLoaded) return;

    wxGraphicsContext* gc = wxGraphicsContext::Create(dc);
    if (!gc) return;

    gc->Scale(m_zoom, m_zoom);
    gc->Translate(m_camX, m_camY);

    // 1. Room boundary outline
    gc->SetPen(wxPen(wxColour(255, 50, 50, 150), 2, wxPENSTYLE_SHORT_DASH));
    gc->SetBrush(*wxTRANSPARENT_BRUSH);
    gc->DrawRectangle(0, 0, m_roomWidth, m_roomHeight);

    bool isAltHeld = wxGetKeyState(WXK_ALT);
    int activeLaySpritesCount = 0;

    // 2. Room backdrop and active parallax sprites
    for (size_t i = 0; i < m_roomSprites.size(); ++i) {
        const auto& sp = m_roomSprites[i];
        if (!sp.bitmap.IsOk()) continue;

        int exactLayIdx = FindExactLayerIndex(sp.def.z);
        bool hasNonZeroParallax = false;
        if (exactLayIdx >= 0) {
            hasNonZeroParallax = (std::abs(m_scene.layers[exactLayIdx].scaleX) > 0.0001f ||
                std::abs(m_scene.layers[exactLayIdx].scaleY) > 0.0001f);
            if (hasNonZeroParallax) activeLaySpritesCount++;
            if (!m_scene.layers[exactLayIdx].isVisible) continue;
        }

        bool isRoomBackdrop = (sp.def.x == 0 && sp.def.y == 0 && sp.width >= 640 && sp.height >= 480 && sp.def.vis != 0);
        bool isHighlighted = (static_cast<int>(i) == m_highlightedSpriteIdx);
        bool isSelectedLayer = (exactLayIdx >= 0 && exactLayIdx == m_selectedLayerIdx);

        if (!hasNonZeroParallax && !isSelectedLayer && !isHighlighted && !isRoomBackdrop && !m_showHiddenSprites) {
            continue;
        }

        int offX = 0, offY = 0;
        if (exactLayIdx >= 0) {
            const auto& lay = m_scene.layers[exactLayIdx];
            offX = static_cast<int>(std::trunc(static_cast<float>(m_testCamX) * lay.scaleX));
            offY = static_cast<int>(std::trunc(static_cast<float>(m_testCamY) * lay.scaleY));
        }

        int pivotX = sp.def.x + offX;
        int pivotY = sp.def.y + offY;
        int drawX = pivotX + sp.offsetX;
        int drawY = pivotY + sp.offsetY;

        gc->DrawBitmap(sp.bitmap, drawX, drawY, sp.width, sp.height);

        if (!hasNonZeroParallax && !isSelectedLayer && !isHighlighted && isRoomBackdrop && !m_showHiddenSprites) {
            continue;
        }

        bool isSelected = isSelectedLayer || isHighlighted;

        if (!isAltHeld) {
            if (m_editMode && m_toolMode == 1 && isHighlighted && exactLayIdx < 0) {
                gc->SetPen(wxPen(wxColour(0, 255, 255, 230), 2, wxPENSTYLE_DOT));
                gc->SetBrush(wxBrush(wxColour(0, 255, 255, 30)));
            }
            else if (m_editMode && isSelected) {
                gc->SetPen(wxPen(wxColour(255, 255, 0, 255), 3, wxPENSTYLE_SOLID));
                gc->SetBrush(wxBrush(wxColour(255, 255, 0, 30)));
            }
            else if (isSelected) {
                gc->SetPen(wxPen(wxColour(255, 255, 0, 220), 2, wxPENSTYLE_SOLID));
                gc->SetBrush(wxBrush(wxColour(255, 255, 0, 20)));
            }
            else {
                gc->SetPen(wxPen(wxColour(50, 255, 50, 200), 2, wxPENSTYLE_DOT_DASH));
                gc->SetBrush(*wxTRANSPARENT_BRUSH);
            }
            gc->DrawRectangle(drawX, drawY, sp.width, sp.height);

            // Pivot dot and [sprId] Z:... badge
            gc->SetPen(wxPen(wxColour(255, 50, 50, 255), 1, wxPENSTYLE_SOLID));
            gc->SetBrush(wxBrush(wxColour(255, 50, 50, 255)));
            gc->DrawEllipse(pivotX - 3, pivotY - 3, 6, 6);

            wxString idText = wxString::Format("[%d] Z:%d", sp.def.id, sp.def.z);
            gc->SetFont(wxFont(10, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), wxColour(255, 255, 255));
            double textW = 0, textH = 0;
            gc->GetTextExtent(idText, &textW, &textH);

            gc->SetBrush(wxBrush(wxColour(0, 0, 0, 180)));
            gc->SetPen(*wxTRANSPARENT_PEN);
            gc->DrawRectangle(pivotX + 5, pivotY + 5, textW + 6, textH + 4);
            gc->DrawText(idText, pivotX + 8, pivotY + 7);
        }
    }

    // 3. Optional alignment grid
    if (m_showGrid && m_gridSize > 0) {
        gc->SetPen(wxPen(wxColour(255, 255, 255, 80), 1, wxPENSTYLE_SOLID));
        for (int x = 0; x < m_roomWidth; x += m_gridSize) gc->StrokeLine(x, 0, x, m_roomHeight);
        for (int y = 0; y < m_roomHeight; y += m_gridSize) gc->StrokeLine(0, y, m_roomWidth, y);
    }

    // 4. 800x600 simulated camera viewport frame
    if (m_cameraTestEnabled || m_testCamX != 0 || m_testCamY != 0) {
        gc->SetPen(wxPen(wxColour(0, 210, 255, 220), 2, wxPENSTYLE_SHORT_DASH));
        gc->SetBrush(*wxTRANSPARENT_BRUSH);
        gc->DrawRectangle(m_testCamX, m_testCamY, 800, 600);
    }

    delete gc;

    dc.SetTextForeground(isDark ? *wxWHITE : wxColour(30, 35, 45));
    dc.SetFont(wxFont(9, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_NORMAL));
    if (m_editMode && m_toolMode == 1 && m_highlightedSpriteIdx >= 0) {
        dc.DrawText(wxString::Format(L"Režim přidání vrstvy: Vybrán SPR #%d (Z=%d) — Klikněte do plátna pro vytvoření vrstvy (Pravé tl. = Zrušit).",
            m_roomSprites[m_highlightedSpriteIdx].def.id,
            m_roomSprites[m_highlightedSpriteIdx].def.z), 10, 10);
    }
    else {
        dc.DrawText(wxString::Format(L"Načteno %d vrstev (.lay) — aktivních %d spritů v .lay (celkem %d v .spr).",
            static_cast<int>(m_scene.layers.size()),
            activeLaySpritesCount,
            static_cast<int>(m_roomSprites.size())), 10, 10);
    }
}
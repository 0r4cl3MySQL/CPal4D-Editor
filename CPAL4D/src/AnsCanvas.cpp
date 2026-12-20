#include "AnsCanvas.h"
#include "CanvasRenderUtils.h"
#include <wx/dcclient.h>
#include <wx/graphics.h>
#include <wx/textdlg.h>
#include <wx/colordlg.h>
#include <algorithm>
#include <cmath>

// Defined in PidCanvas.cpp
extern wxString PidGetCharacterName(int type);

// Computes the shortest Euclidean distance from point p to line segment [v, w].
static double DistancePointLine(wxPoint2DDouble p, wxPoint2DDouble v, wxPoint2DDouble w) {
    double l2 = std::pow(v.m_x - w.m_x, 2) + std::pow(v.m_y - w.m_y, 2);
    if (l2 == 0.0) return std::hypot(p.m_x - v.m_x, p.m_y - v.m_y);
    double t = std::max(0.0, std::min(1.0, ((p.m_x - v.m_x) * (w.m_x - v.m_x) + (p.m_y - v.m_y) * (w.m_y - v.m_y)) / l2));
    wxPoint2DDouble projection(v.m_x + t * (w.m_x - v.m_x), v.m_y + t * (w.m_y - v.m_y));
    return std::hypot(p.m_x - projection.m_x, p.m_y - projection.m_y);
}

// Approximates the distance from point p to a horizontal cubic Bezier wire (used for reroute hit-testing).
static double DistancePointBezier(wxPoint2DDouble p, wxPoint2DDouble start, wxPoint2DDouble end) {
    double distControl = std::max(60.0, std::abs(end.m_x - start.m_x) * 0.5);
    wxPoint2DDouble cp1(start.m_x + distControl, start.m_y);
    wxPoint2DDouble cp2(end.m_x - distControl, end.m_y);

    double minDist = 999999.0;
    wxPoint2DDouble lastPt = start;
    int segments = 30;
    for (int i = 1; i <= segments; ++i) {
        double t = (double)i / segments;
        double u = 1.0 - t;
        double x = u * u * u * start.m_x + 3 * u * u * t * cp1.m_x + 3 * u * t * t * cp2.m_x + t * t * t * end.m_x;
        double y = u * u * u * start.m_y + 3 * u * u * t * cp1.m_y + 3 * u * t * t * cp2.m_y + t * t * t * end.m_y;
        wxPoint2DDouble curvePt(x, y);
        minDist = std::min(minDist, DistancePointLine(p, lastPt, curvePt));
        lastPt = curvePt;
    }
    return minDist;
}

// Initializes the double-buffered canvas and binds all mouse, keyboard, and paint events.
AnsCanvas::AnsCanvas(wxWindow* parent)
    : wxPanel(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxWANTS_CHARS | wxFULL_REPAINT_ON_RESIZE)
{
    SetDoubleBuffered(true);
    SetBackgroundStyle(wxBG_STYLE_PAINT);

    Bind(wxEVT_PAINT, &AnsCanvas::OnPaint, this);
    Bind(wxEVT_SIZE, &AnsCanvas::OnSize, this);
    Bind(wxEVT_MOUSEWHEEL, &AnsCanvas::OnMouseWheel, this);
    Bind(wxEVT_LEFT_DOWN, &AnsCanvas::OnLeftDown, this);
    Bind(wxEVT_LEFT_UP, &AnsCanvas::OnLeftUp, this);
    Bind(wxEVT_LEFT_DCLICK, &AnsCanvas::OnLeftDClick, this);
    Bind(wxEVT_MOTION, &AnsCanvas::OnMouseMotion, this);
    Bind(wxEVT_RIGHT_UP, &AnsCanvas::OnRightUp, this);
    Bind(wxEVT_KEY_DOWN, &AnsCanvas::OnKeyDown, this);
}

AnsCanvas::~AnsCanvas() {}

// Captures a full snapshot of the scene and Node Graph layout for undo/redo history.
AnsCanvasState AnsCanvas::CaptureState() const {
    AnsCanvasState state;
    state.scene = m_scene;
    state.rootNode = m_uiRootNode;
    state.uiNodes = m_uiNodes;
    state.uiComments = m_uiComments;
    return state;
}

void AnsCanvas::SetStateDirect(const AnsCanvasState& state) {
    m_scene = state.scene;
    m_uiRootNode = state.rootNode;
    m_uiNodes = state.uiNodes;
    m_uiComments = state.uiComments;
    m_hasUnsavedChanges = true;
    Refresh();
}

void AnsCanvas::SetSceneDirect(const AnsScene& scene) {
    m_scene = scene;
    m_hasUnsavedChanges = true;
    Refresh();
}

void AnsCanvas::SaveDragBeginState() {
    m_dragBeginState = CaptureState();
    m_stateModified = false;
}

void AnsCanvas::SetupPidTargets(const std::map< int, PidEntry >& pidEntries) {
    m_pidEntries = pidEntries;
}

void AnsCanvas::SetupFonts(const std::map< int, wxFont >& fonts) {
    m_customFonts = fonts;
}

void AnsCanvas::SetBackgroundBitmap(const wxBitmap& bmp) {
    m_bgBitmap = bmp;
    if (!m_showNodeGraph) {
        m_roomWidth = m_bgBitmap.IsOk() ? m_bgBitmap.GetWidth() : 800;
        m_roomHeight = m_bgBitmap.IsOk() ? m_bgBitmap.GetHeight() : 600;
        AutoFit();
    }
    Refresh();
}

void AnsCanvas::SetWhiteBackground(bool enable) {
    m_useWhiteBackground = enable;
    Refresh();
}

// Toggles Edit Mode; selects channel 0 on entry if nothing is selected, or clears selection on exit.
void AnsCanvas::SetEditMode(bool enable) {
    m_editMode = enable;
    m_mode = AnsInteractMode::None;
    if (!enable) {
        m_visualSelectedIdx = -1;
        m_selectedNodes.clear();
        m_selectedCommentIdx = -1;
    }
    else if (m_visualSelectedIdx == -1 && !m_scene.objects.empty()) {
        m_visualSelectedIdx = 0;
        m_selectedNodes.clear();
        m_selectedNodes.push_back(0);
    }
    Refresh();
}

// Switches between Visual Room preview and Node Graph view, recalculating bounds and fitting the camera.
void AnsCanvas::ToggleNodeGraph() {
    m_showNodeGraph = !m_showNodeGraph;
    m_mode = AnsInteractMode::None;

    if (m_showNodeGraph) {
        m_roomWidth = 1500;
        m_roomHeight = std::max(1000, static_cast<int>(m_scene.objects.size() * 150 + 200));
    }
    else {
        m_roomWidth = m_bgBitmap.IsOk() ? m_bgBitmap.GetWidth() : 800;
        m_roomHeight = m_bgBitmap.IsOk() ? m_bgBitmap.GetHeight() : 600;
    }

    AutoFit();
    Refresh();
}

void AnsCanvas::SelectChannelByIndex(int index) {
    if (index >= -1 && index < static_cast<int>(m_scene.objects.size())) {
        m_visualSelectedIdx = index;
        m_selectedNodes.clear();
        if (index >= 0) m_selectedNodes.push_back(index);
        if (cb_SelectionChanged) cb_SelectionChanged();
        Refresh();
    }
}

void AnsCanvas::SetNodeVisibilityByIndex(int index, bool visible) {
    if (index >= 0 && index < static_cast<int>(m_scene.objects.size())) {
        m_scene.objects[index].isVisible = visible ? 1 : 0;
        if (!visible && m_visualSelectedIdx == index) {
            m_visualSelectedIdx = -1;
            if (cb_SelectionChanged) cb_SelectionChanged();
        }
        Refresh();
    }
}

// Updates a channel's isDefault (+0x20) flag and records an undoable history entry.
void AnsCanvas::SetNodeDefaultByIndex(int index, bool isDefault) {
    if (!m_editMode) return;
    if (index >= 0 && index < static_cast<int>(m_scene.objects.size())) {
        AnsCanvasState oldState = CaptureState();
        m_scene.objects[index].rawInts[8] = isDefault ? 1 : 0;
        m_scene.objects[index].SyncAliasesFromRaw();
        m_hasUnsavedChanges = true;

        std::string desc = wxString::Format("Změna výchozího stavu kanálu %d", m_scene.objects[index].channelId).ToStdString();
        if (cb_PushHistory) cb_PushHistory(oldState, CaptureState(), desc);
        if (cb_PathsChanged) cb_PathsChanged();
        Refresh();
    }
}

// Updates a channel's subtitle/pan (x, y) coordinates and records an undoable history entry.
void AnsCanvas::SetNodePositionByIndex(int index, int x, int y) {
    if (!m_editMode) return;
    if (index >= 0 && index < static_cast<int>(m_scene.objects.size())) {
        if (m_scene.objects[index].x == x && m_scene.objects[index].y == y) return;

        AnsCanvasState oldState = CaptureState();
        m_scene.objects[index].rawInts[1] = x;
        m_scene.objects[index].rawInts[2] = y;
        m_scene.objects[index].SyncAliasesFromRaw();
        m_hasUnsavedChanges = true;

        std::string desc = wxString::Format("Posun kanálu %d na [%d, %d]", m_scene.objects[index].channelId, x, y).ToStdString();
        if (cb_PushHistory) cb_PushHistory(oldState, CaptureState(), desc);
        if (cb_PathsChanged) cb_PathsChanged();
        Refresh();
    }
}

// Resets all scene data, graph nodes, comments, selection, and camera state.
void AnsCanvas::ClearCanvas() {
    m_scene = AnsScene();
    m_filename = "";
    m_uiNodes.clear();
    m_uiComments.clear();
    m_draggedNodes.clear();
    m_selectedNodes.clear();
    m_selectedCommentIdx = -1;
    m_visualSelectedIdx = -1;
    m_bgBitmap = wxNullBitmap;
    m_useWhiteBackground = false;
    m_hasUnsavedChanges = false;

    m_editMode = false;
    m_mode = AnsInteractMode::None;
    m_dragIsRootReroute = false;
    m_zoom = 1.0f;
    m_camX = 0;
    m_camY = 0;
    m_roomWidth = 800;
    m_roomHeight = 600;
    m_isLoaded = false;
    m_needsAutoFit = false;
    Refresh();
}

// Populates the canvas from a decoded AnsScene and generates the initial Node Graph layout.
void AnsCanvas::LoadAnsScene(const AnsScene& scene, const std::string& filename) {
    m_filename = filename;
    m_scene = scene;
    m_isLoaded = true;
    m_hasUnsavedChanges = false;
    m_uiNodes.clear();
    m_uiComments.clear();
    m_selectedNodes.clear();
    m_visualSelectedIdx = -1;

    // Position the root node on the left and stack channel nodes vertically to its right
    m_uiRootNode.bounds = wxRect2DDouble(50, 400, 220, 100);
    m_uiRootNode.outPin = wxPoint2DDouble(m_uiRootNode.bounds.m_x + m_uiRootNode.bounds.m_width, m_uiRootNode.bounds.m_y + 50);

    double startX = 350;
    double startY = 100;
    for (size_t i = 0; i < m_scene.objects.size(); i++) {
        AnsUiNode n;
        n.objIndex = static_cast<int>(i);
        n.bounds = wxRect2DDouble(startX, startY + (i * 150), 270, 115);
        n.isExpanded = false;
        m_uiNodes.push_back(n);
    }

    if (m_showNodeGraph) {
        m_roomWidth = 1500;
        m_roomHeight = std::max(1000, static_cast<int>(m_scene.objects.size() * 150 + 200));
    }
    else {
        m_roomWidth = m_bgBitmap.IsOk() ? m_bgBitmap.GetWidth() : 800;
        m_roomHeight = m_bgBitmap.IsOk() ? m_bgBitmap.GetHeight() : 600;
    }

    m_needsAutoFit = true;
    AutoFit();
}

void AnsCanvas::LoadAnsFile(const std::filesystem::path& filepath) {
    if (!std::filesystem::exists(filepath)) return;
    AnsScene decoded = AnsDecoder::Decode(filepath);
    LoadAnsScene(decoded, filepath.filename().string());
}

// Fits and centers the active room or graph bounds within the viewport.
void AnsCanvas::AutoFit() {
    if (!m_isLoaded) return;
    wxSize size = GetClientSize();
    if (size.GetWidth() < 100 || size.GetHeight() < 100) return;

    m_needsAutoFit = false;

    float zoomX = (float)size.GetWidth() / m_roomWidth;
    float zoomY = (float)size.GetHeight() / m_roomHeight;

    m_zoom = std::min(zoomX, zoomY) * 0.95f;
    if (m_zoom < 0.1f) m_zoom = 0.1f;
    if (m_zoom > 5.0f) m_zoom = 5.0f;

    m_camX = ((float)size.GetWidth() / m_zoom - m_roomWidth) / 2.0f;
    m_camY = ((float)size.GetHeight() / m_zoom - m_roomHeight) / 2.0f;

    Refresh();
}

void AnsCanvas::OnSize(wxSizeEvent& event) {
    if (m_needsAutoFit) AutoFit();
    Refresh();
    event.Skip();
}

// Zooms toward/away from the mouse cursor while keeping the world point under the cursor stationary.
void AnsCanvas::OnMouseWheel(wxMouseEvent& event) {
    float oldZoom = m_zoom;
    if (event.GetWheelRotation() > 0) m_zoom *= 1.1f;
    else m_zoom *= 0.9f;

    if (m_zoom < 0.1f) m_zoom = 0.1f;
    if (m_zoom > 5.0f) m_zoom = 5.0f;

    float mouseX = (float)event.GetX();
    float mouseY = (float)event.GetY();

    m_camX = (mouseX / m_zoom) - ((mouseX / oldZoom) - m_camX);
    m_camY = (mouseY / m_zoom) - ((mouseY / oldZoom) - m_camY);

    Refresh();
}

// Handles comment deletion in Node Graph mode and arrow-key nudging in Visual Mode.
void AnsCanvas::OnKeyDown(wxKeyEvent& event) {
    if (!m_editMode) {
        event.Skip();
        return;
    }

    int key = event.GetKeyCode();

    if (m_showNodeGraph && (key == WXK_DELETE || key == WXK_BACK)) {
        if (m_selectedCommentIdx >= 0 && m_selectedCommentIdx < static_cast<int>(m_uiComments.size())) {
            AnsCanvasState oldState = CaptureState();
            m_uiComments.erase(m_uiComments.begin() + m_selectedCommentIdx);
            m_selectedCommentIdx = -1;
            m_hasUnsavedChanges = true;
            if (cb_PushHistory) cb_PushHistory(oldState, CaptureState(), "Smazání komentáře");
            Refresh();
            return;
        }
    }

    if (!m_showNodeGraph && m_visualSelectedIdx >= 0 && m_visualSelectedIdx < static_cast<int>(m_scene.objects.size())) {
        int step = (m_snapToGrid && m_gridSize > 0) ? m_gridSize : 1;
        int dx = 0, dy = 0;
        if (key == WXK_LEFT) dx = -step;
        else if (key == WXK_RIGHT) dx = step;
        else if (key == WXK_UP) dy = -step;
        else if (key == WXK_DOWN) dy = step;

        if (dx != 0 || dy != 0) {
            const auto& obj = m_scene.objects[m_visualSelectedIdx];
            SetNodePositionByIndex(m_visualSelectedIdx, obj.x + dx, obj.y + dy);
            return;
        }
    }

    event.Skip();
}

// Hit-tests visual subtitle markers or Node Graph elements (expand buttons, reroutes, nodes, comments, marquee).
void AnsCanvas::OnLeftDown(wxMouseEvent& event) {
    SetFocus();
    if (!m_isLoaded) return;

    float worldX = (event.GetX() / m_zoom) - m_camX;
    float worldY = (event.GetY() / m_zoom) - m_camY;
    wxPoint2DDouble clickPt(worldX, worldY);

    m_lastMouseX = event.GetX();
    m_lastMouseY = event.GetY();

    SaveDragBeginState();

    // ========================================================================
    // VISUAL ROOM MODE INTERACTION
    // ========================================================================
    if (!m_showNodeGraph) {
        if (!m_editMode) { event.Skip(); return; }

        int hitIdx = -1;
        for (int i = static_cast<int>(m_scene.objects.size()) - 1; i >= 0; --i) {
            const auto& obj = m_scene.objects[i];
            if (!obj.isVisible) continue; // Skip hidden channels when hit-testing

            wxRect2DDouble markerBox(obj.x - 95, obj.y - 20, 190, 40);
            if (markerBox.Contains(clickPt) || std::hypot(worldX - obj.x, worldY - obj.y) <= 16.0) {
                hitIdx = i;
                break;
            }
        }

        m_visualSelectedIdx = hitIdx;
        m_selectedNodes.clear();
        if (hitIdx >= 0) m_selectedNodes.push_back(hitIdx);
        if (cb_SelectionChanged) cb_SelectionChanged();

        if (hitIdx >= 0) {
            m_mode = AnsInteractMode::DraggingVisualMarker;
            m_dragTargetIdx = hitIdx;
            m_dragOffset = wxPoint2DDouble(worldX - m_scene.objects[hitIdx].x, worldY - m_scene.objects[hitIdx].y);
        }
        Refresh();
        return;
    }

    // ========================================================================
    // NODE GRAPH MODE INTERACTION
    // ========================================================================
    m_selectedCommentIdx = -1;

    // 1. Node expand/collapse chevron button
    for (size_t i = 0; i < m_uiNodes.size(); i++) {
        wxRect2DDouble expandBtn(m_uiNodes[i].bounds.m_x + m_uiNodes[i].bounds.m_width - 30, m_uiNodes[i].bounds.m_y, 30, 30);
        if (expandBtn.Contains(clickPt)) {
            double oldHeight = m_uiNodes[i].bounds.m_height;
            m_uiNodes[i].isExpanded = !m_uiNodes[i].isExpanded;
            double newHeight = m_uiNodes[i].isExpanded ? 190.0 : 115.0;
            double deltaY = newHeight - oldHeight;
            m_uiNodes[i].bounds.m_height = newHeight;

            // Shift all nodes underneath down on expand, and back up by the exact same distance on collapse
            double nodeTopY = m_uiNodes[i].bounds.m_y;
            for (size_t j = 0; j < m_uiNodes.size(); j++) {
                if (j != i && m_uiNodes[j].bounds.m_y > nodeTopY) {
                    m_uiNodes[j].bounds.m_y += deltaY;
                }
            }

            Refresh();
            return;
        }
    }

    // 2. Wire reroute control points
    if (m_editMode) {
        for (size_t i = 0; i < m_uiNodes.size(); i++) {
            for (size_t r = 0; r < m_uiNodes[i].rootReroutes.size(); r++) {
                if (std::hypot(worldX - m_uiNodes[i].rootReroutes[r].m_x, worldY - m_uiNodes[i].rootReroutes[r].m_y) < 15.0) {
                    m_mode = AnsInteractMode::DraggingReroute;
                    m_dragTargetIdx = static_cast<int>(i);
                    m_dragRerouteIdx = static_cast<int>(r);
                    m_dragIsRootReroute = true;
                    return;
                }
            }
        }
    }

    // 3. Root scene node
    if (m_uiRootNode.bounds.Contains(clickPt)) {
        if (m_editMode) {
            m_mode = AnsInteractMode::DraggingRoot;
            m_dragOffset = wxPoint2DDouble(worldX - m_uiRootNode.bounds.m_x, worldY - m_uiRootNode.bounds.m_y);
        }
        return;
    }

    // 4. Channel nodes
    for (size_t i = 0; i < m_uiNodes.size(); i++) {
        if (m_uiNodes[i].bounds.Contains(clickPt)) {
            if (std::find(m_selectedNodes.begin(), m_selectedNodes.end(), static_cast<int>(i)) == m_selectedNodes.end()) {
                if (!event.ShiftDown() && !event.ControlDown()) m_selectedNodes.clear();
                m_selectedNodes.push_back(static_cast<int>(i));
            }
            m_visualSelectedIdx = static_cast<int>(i);
            if (cb_SelectionChanged) cb_SelectionChanged();

            if (m_editMode) {
                m_mode = AnsInteractMode::DraggingNode;
            }
            Refresh();
            return;
        }
    }

    // 5. Comment box headers (drag with contained nodes) and bottom-right resize handles
    if (m_editMode) {
        for (size_t i = 0; i < m_uiComments.size(); i++) {
            wxRect2DDouble header(m_uiComments[i].bounds.m_x, m_uiComments[i].bounds.m_y, m_uiComments[i].bounds.m_width, 30);
            wxRect2DDouble resize(m_uiComments[i].bounds.m_x + m_uiComments[i].bounds.m_width - 15,
                m_uiComments[i].bounds.m_y + m_uiComments[i].bounds.m_height - 15, 15, 15);

            if (resize.Contains(clickPt)) {
                m_mode = AnsInteractMode::ResizingComment;
                m_dragTargetIdx = static_cast<int>(i);
                m_resizeEdge = ResizeEdge::BottomRight;
                return;
            }
            if (header.Contains(clickPt)) {
                m_selectedCommentIdx = static_cast<int>(i);
                m_mode = AnsInteractMode::DraggingComment;
                m_dragTargetIdx = static_cast<int>(i);
                m_dragOffset = wxPoint2DDouble(worldX - m_uiComments[i].bounds.m_x, worldY - m_uiComments[i].bounds.m_y);

                // Collect any nodes fully enclosed by the comment box so they move together
                m_draggedNodes.clear();
                for (size_t n = 0; n < m_uiNodes.size(); n++) {
                    if (m_uiComments[i].bounds.Contains(m_uiNodes[n].bounds)) m_draggedNodes.push_back(static_cast<int>(n));
                }
                Refresh();
                return;
            }
        }
    }

    // 6. Empty canvas click starts a marquee selection box
    if (!event.ShiftDown() && !event.ControlDown()) {
        m_selectedNodes.clear();
        m_visualSelectedIdx = -1;
        if (cb_SelectionChanged) cb_SelectionChanged();
    }
    m_mode = AnsInteractMode::MarqueeSelection;
    m_marqueeStart = clickPt;
    m_marqueeCurrent = clickPt;
    Refresh();
}

// Double-clicking a comment header renames it; double-clicking a wire inserts a reroute point.
void AnsCanvas::OnLeftDClick(wxMouseEvent& event) {
    if (!m_showNodeGraph || !m_editMode) return;

    float worldX = (event.GetX() / m_zoom) - m_camX;
    float worldY = (event.GetY() / m_zoom) - m_camY;
    wxPoint2DDouble clickPt(worldX, worldY);

    for (size_t i = 0; i < m_uiComments.size(); ++i) {
        wxRect2DDouble header(m_uiComments[i].bounds.m_x, m_uiComments[i].bounds.m_y, m_uiComments[i].bounds.m_width, 30);
        if (header.Contains(clickPt)) {
            wxTextEntryDialog dlg(this, L"Nový název:", L"Přejmenovat Komentář", m_uiComments[i].text);
            if (dlg.ShowModal() == wxID_OK) {
                AnsCanvasState oldState = CaptureState();
                m_uiComments[i].text = dlg.GetValue();
                m_hasUnsavedChanges = true;
                if (cb_PushHistory) cb_PushHistory(oldState, CaptureState(), "Přejmenování komentáře");
                Refresh();
            }
            return;
        }
    }

    for (size_t i = 0; i < m_uiNodes.size(); ++i) {
        std::vector< wxPoint2DDouble > rPts;
        rPts.push_back(m_uiRootNode.outPin);
        for (auto& r : m_uiNodes[i].rootReroutes) rPts.push_back(r);
        rPts.push_back(wxPoint2DDouble(m_uiNodes[i].bounds.m_x, m_uiNodes[i].bounds.m_y + 15));

        for (size_t j = 0; j < rPts.size() - 1; ++j) {
            if (DistancePointBezier(clickPt, rPts[j], rPts[j + 1]) < 30.0) {
                AnsCanvasState oldState = CaptureState();
                m_uiNodes[i].rootReroutes.insert(m_uiNodes[i].rootReroutes.begin() + j, clickPt);
                m_hasUnsavedChanges = true;
                if (cb_PushHistory) cb_PushHistory(oldState, CaptureState(), "Přidání záchytného bodu");
                Refresh();
                return;
            }
        }
    }
}

// Finalizes marquee selection and commits any completed drag/resize operation to undo history.
void AnsCanvas::OnLeftUp(wxMouseEvent& event) {
    if (!m_isLoaded) { event.Skip(); return; }

    if (m_showNodeGraph && m_mode == AnsInteractMode::MarqueeSelection) {
        double minX = std::min(m_marqueeStart.m_x, m_marqueeCurrent.m_x);
        double minY = std::min(m_marqueeStart.m_y, m_marqueeCurrent.m_y);
        double w = std::abs(m_marqueeStart.m_x - m_marqueeCurrent.m_x);
        double h = std::abs(m_marqueeStart.m_y - m_marqueeCurrent.m_y);
        wxRect2DDouble marquee(minX, minY, w, h);

        for (size_t i = 0; i < m_uiNodes.size(); i++) {
            if (marquee.Intersects(m_uiNodes[i].bounds)) {
                if (std::find(m_selectedNodes.begin(), m_selectedNodes.end(), static_cast<int>(i)) == m_selectedNodes.end()) {
                    m_selectedNodes.push_back(static_cast<int>(i));
                }
            }
        }
    }

    if (m_stateModified) {
        m_hasUnsavedChanges = true;
        std::string desc = (m_mode == AnsInteractMode::DraggingVisualMarker && m_dragTargetIdx >= 0)
            ? wxString::Format("Posun kanálu %d na [%d, %d]",
                m_scene.objects[m_dragTargetIdx].channelId,
                m_scene.objects[m_dragTargetIdx].x,
                m_scene.objects[m_dragTargetIdx].y).ToStdString()
            : "Úprava rozvržení ANS grafu";

        if (cb_PushHistory) cb_PushHistory(m_dragBeginState, CaptureState(), desc);
        if (cb_PathsChanged) cb_PathsChanged();
        m_stateModified = false;
    }

    m_mode = AnsInteractMode::None;
    Refresh();
}

// Updates active marker/node/comment drags, marquee rectangles, or middle/right-button camera panning.
void AnsCanvas::OnMouseMotion(wxMouseEvent& event) {
    if (!m_isLoaded) { event.Skip(); return; }

    float worldX = (event.GetX() / m_zoom) - m_camX;
    float worldY = (event.GetY() / m_zoom) - m_camY;

    double dx = (worldX - ((float)m_lastMouseX / m_zoom - m_camX));
    double dy = (worldY - ((float)m_lastMouseY / m_zoom - m_camY));

    if (m_mode == AnsInteractMode::DraggingVisualMarker && m_editMode && m_dragTargetIdx >= 0) {
        int newX = static_cast<int>(std::round(worldX - m_dragOffset.m_x));
        int newY = static_cast<int>(std::round(worldY - m_dragOffset.m_y));

        if (m_snapToGrid && m_gridSize > 0) {
            newX = static_cast<int>(std::round((double)newX / m_gridSize) * m_gridSize);
            newY = static_cast<int>(std::round((double)newY / m_gridSize) * m_gridSize);
        }

        auto& obj = m_scene.objects[m_dragTargetIdx];
        if (obj.x != newX || obj.y != newY) {
            obj.rawInts[1] = newX;
            obj.rawInts[2] = newY;
            obj.SyncAliasesFromRaw();
            m_stateModified = true;
            if (cb_SelectionChanged) cb_SelectionChanged();
            Refresh();
        }
    }
    else if (m_mode == AnsInteractMode::DraggingNode && m_editMode) {
        for (int nIdx : m_selectedNodes) {
            m_uiNodes[nIdx].bounds.m_x += dx;
            m_uiNodes[nIdx].bounds.m_y += dy;
        }
        m_stateModified = true;
        Refresh();
    }
    else if (m_mode == AnsInteractMode::DraggingReroute && m_editMode) {
        if (m_dragIsRootReroute) {
            m_uiNodes[m_dragTargetIdx].rootReroutes[m_dragRerouteIdx] = wxPoint2DDouble(worldX, worldY);
            m_stateModified = true;
            Refresh();
        }
    }
    else if (m_mode == AnsInteractMode::DraggingRoot && m_editMode) {
        m_uiRootNode.bounds.m_x += dx;
        m_uiRootNode.bounds.m_y += dy;
        m_uiRootNode.outPin.m_x += dx;
        m_uiRootNode.outPin.m_y += dy;
        m_stateModified = true;
        Refresh();
    }
    else if (m_mode == AnsInteractMode::DraggingComment && m_editMode) {
        m_uiComments[m_dragTargetIdx].bounds.m_x += dx;
        m_uiComments[m_dragTargetIdx].bounds.m_y += dy;

        for (int nIdx : m_draggedNodes) {
            m_uiNodes[nIdx].bounds.m_x += dx;
            m_uiNodes[nIdx].bounds.m_y += dy;
        }
        m_stateModified = true;
        Refresh();
    }
    else if (m_mode == AnsInteractMode::ResizingComment && m_editMode) {
        double minW = 100, minH = 50;
        wxRect2DDouble& cb = m_uiComments[m_dragTargetIdx].bounds;
        cb.m_width = std::max(minW, worldX - cb.m_x);
        cb.m_height = std::max(minH, worldY - cb.m_y);
        m_stateModified = true;
        Refresh();
    }
    else if (m_mode == AnsInteractMode::MarqueeSelection) {
        m_marqueeCurrent = wxPoint2DDouble(worldX, worldY);
        Refresh();
    }
    else if (event.MiddleIsDown() || event.RightIsDown()) {
        m_camX += (float)(event.GetX() - m_lastMouseX) / m_zoom;
        m_camY += (float)(event.GetY() - m_lastMouseY) / m_zoom;
        Refresh();
    }

    m_lastMouseX = event.GetX();
    m_lastMouseY = event.GetY();
}

// Opens the Node Graph context menu on a stationary right-click (ignores right-drag pans).
void AnsCanvas::OnRightUp(wxMouseEvent& event) {
    if (!m_showNodeGraph || !m_editMode) return;
    if (m_lastMouseX != event.GetX() || m_lastMouseY != event.GetY()) return;

    m_contextX = (event.GetX() / m_zoom) - m_camX;
    m_contextY = (event.GetY() / m_zoom) - m_camY;
    wxPoint2DDouble clickPt(m_contextX, m_contextY);
    m_contextClickPt = clickPt;

    wxMenu menu;
    menu.Append(1001, L"Přidat komentář (Comment Box)");
    menu.Bind(wxEVT_MENU, &AnsCanvas::OnAddComment, this, 1001);
    PopupMenu(&menu, event.GetPosition());
}

void AnsCanvas::OnAddComment(wxCommandEvent& event) {
    wxTextEntryDialog dialog(this, L"Název skupiny:", L"Nový Komentář", L"Nová Logická Skupina");
    if (dialog.ShowModal() == wxID_OK) {
        AnsCanvasState oldState = CaptureState();
        AnsUiComment c;
        c.text = dialog.GetValue();
        c.color = wxColour(200, 200, 200);
        c.bounds = wxRect2DDouble(m_contextX, m_contextY, 300, 200);
        m_uiComments.push_back(c);
        m_hasUnsavedChanges = true;
        if (cb_PushHistory) cb_PushHistory(oldState, CaptureState(), "Přidání komentáře");
        Refresh();
    }
}

// Strokes a horizontal cubic Bezier curve between two graph pins or reroute points.
void AnsCanvas::DrawWire(wxGraphicsContext* gc, double startX, double startY, double endX, double endY, const wxColour& color) {
    wxGraphicsPath path = gc->CreatePath();
    path.MoveToPoint(startX, startY);

    double dist = std::max(60.0, std::abs(endX - startX) * 0.5);
    path.AddCurveToPoint(startX + dist, startY, endX - dist, endY, endX, endY);

    gc->SetPen(wxPen(color, 3, wxPENSTYLE_SOLID));
    gc->StrokePath(path);
}

// Draws a rounded node card with drop shadow, colored header bar, optional expand chevron, and body lines.
void AnsCanvas::DrawNode(wxGraphicsContext* gc, double x, double y, double width, double height, const wxString& title, const wxColour& headerColor, const std::vector< wxString >& lines, bool isSelected, bool isExpanded, bool isRoot) {
    bool isDark = wxSystemSettings::GetAppearance().IsDark();

    if (isSelected) {
        gc->SetBrush(wxBrush(wxColour(255, 200, 0, 50)));
        gc->SetPen(wxPen(wxColour(255, 200, 0), 3));
        gc->DrawRoundedRectangle(x - 3, y - 3, width + 6, height + 6, 10);
    }

    // Drop shadow & card body
    gc->SetBrush(wxBrush(isDark ? wxColour(0, 0, 0, 100) : wxColour(0, 0, 0, 35)));
    gc->SetPen(*wxTRANSPARENT_PEN);
    gc->DrawRoundedRectangle(x + 5, y + 5, width, height, 8);

    gc->SetBrush(wxBrush(isDark ? wxColour(40, 40, 40, 240) : wxColour(255, 255, 255, 245)));
    gc->SetPen(wxPen(isDark ? wxColour(100, 100, 100) : wxColour(180, 185, 195), 1));
    gc->DrawRoundedRectangle(x, y, width, height, 8);

    // Header bar (two separate primitives)
    gc->SetBrush(wxBrush(headerColor));
    gc->SetPen(*wxTRANSPARENT_PEN);
    gc->DrawRoundedRectangle(x, y, width, 30, 8);
    gc->DrawRectangle(x, y + 15, width, 15);

    gc->SetFont(wxFont(10, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), wxColour(255, 255, 255));
    gc->DrawText(title, x + 10, y + 8);

    // Expand/collapse chevron for non-root channel nodes
    if (!isRoot) {
        wxGraphicsPath expanderPath = gc->CreatePath();
        double bx = x + width - 15;
        double by = y + 15;

        if (isExpanded) {
            expanderPath.MoveToPoint(bx - 5, by - 3);
            expanderPath.AddLineToPoint(bx + 5, by - 3);
            expanderPath.AddLineToPoint(bx, by + 3);
        }
        else {
            expanderPath.MoveToPoint(bx - 3, by - 5);
            expanderPath.AddLineToPoint(bx + 3, by);
            expanderPath.AddLineToPoint(bx - 3, by + 5);
        }
        expanderPath.CloseSubpath();
        gc->SetBrush(wxBrush(*wxWHITE));
        gc->FillPath(expanderPath);
    }

    // Body property lines
    wxColour bodyFg = isDark ? wxColour(200, 200, 200) : wxColour(40, 40, 45);
    wxColour actorFg = isDark ? wxColour(150, 200, 255) : wxColour(0, 95, 190);
    gc->SetFont(wxFont(9, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_NORMAL), bodyFg);
    double textY = y + 40;

    for (size_t i = 0; i < lines.size(); i++) {
        if (lines[i] == "===DIVIDER===") {
            gc->SetPen(wxPen(isDark ? wxColour(100, 100, 100) : wxColour(205, 210, 218), 1));
            gc->StrokeLine(x + 10, textY, x + width - 10, textY);
            textY += 10;
        }
        else if (lines[i].StartsWith("Postava:")) {
            gc->SetFont(wxFont(9, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), actorFg);
            gc->DrawText(lines[i], x + 10, textY);
            textY += 18;
        }
        else {
            gc->SetFont(wxFont(9, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_NORMAL), bodyFg);
            gc->DrawText(lines[i], x + 10, textY);
            textY += 18;
        }
    }
}

// Renders Visual Room mode: room background (or white test fill), edit grid, and styled subtitle anchor markers.
void AnsCanvas::PaintVisualMode(wxGraphicsContext* gc, const wxSize& size) {
    // 1. Room background
    if (m_useWhiteBackground) {
        gc->SetBrush(wxBrush(wxColour(255, 255, 255)));
        gc->SetPen(*wxTRANSPARENT_PEN);
        gc->DrawRectangle(0, 0, m_roomWidth, m_roomHeight);
    }
    else if (m_bgBitmap.IsOk()) {
        gc->DrawBitmap(m_bgBitmap, 0, 0, m_bgBitmap.GetWidth(), m_bgBitmap.GetHeight());
    }
    else {
        gc->SetPen(wxPen(wxColour(255, 50, 50, 150), 2, wxPENSTYLE_SHORT_DASH));
        gc->SetBrush(*wxTRANSPARENT_BRUSH);
        gc->DrawRectangle(0, 0, m_roomWidth, m_roomHeight);
    }

    // 2. Solid alignment grid in Edit Mode
    if (m_editMode && m_showGrid && m_gridSize > 0) {
        gc->SetPen(wxPen(wxColour(255, 255, 255, 50), 1, wxPENSTYLE_SOLID));
        wxGraphicsPath gridPath = gc->CreatePath();
        for (int x = 0; x < m_roomWidth; x += m_gridSize) { gridPath.MoveToPoint(x, 0); gridPath.AddLineToPoint(x, m_roomHeight); }
        for (int y = 0; y < m_roomHeight; y += m_gridSize) { gridPath.MoveToPoint(0, y); gridPath.AddLineToPoint(m_roomWidth, y); }
        gc->StrokePath(gridPath);
    }

    // 3. Subtitle anchor markers (crosshair + character label + coordinates)
    for (size_t i = 0; i < m_scene.objects.size(); ++i) {
        const auto& obj = m_scene.objects[i];
        if (!obj.isVisible) continue;
        bool isSel = (m_editMode && static_cast<int>(i) == m_visualSelectedIdx);
        bool isDef = (obj.isDefault != 0);

        wxColour textColor(255, 255, 255);
        int fontId = obj.legacyFontId;
        if (obj.personId >= 0 && m_pidEntries.count(obj.personId)) {
            textColor = m_pidEntries[obj.personId].color;
            fontId = m_pidEntries[obj.personId].fontId;
        }

        wxString charName = (obj.personId >= 0) ? PidGetCharacterName(obj.personId) : wxString(L"Vlastní (-1)");
        wxString label = wxString::Format(L"[%d] %s", obj.channelId, charName);
        wxString coordStr = wxString::Format("X: %d | Y: %d", obj.x, obj.y);

        double boxW = 190.0;
        double boxH = 38.0;
        double boxX = obj.x - boxW / 2.0;
        double boxY = obj.y - boxH / 2.0;

        if (isSel) {
            gc->SetBrush(wxBrush(wxColour(255, 255, 0, 70)));
            gc->SetPen(wxPen(wxColour(255, 255, 0), 3));
            gc->DrawRoundedRectangle(boxX - 4, boxY - 4, boxW + 8, boxH + 8, 6);
        }

        gc->SetBrush(wxBrush(wxColour(15, 15, 15, 210)));
        gc->SetPen(wxPen(textColor, isDef ? 2 : 1, isDef ? wxPENSTYLE_SOLID : wxPENSTYLE_SHORT_DASH));
        gc->DrawRoundedRectangle(boxX, boxY, boxW, boxH, 5);

        gc->SetPen(wxPen(wxColour(255, 60, 60, 220), 1));
        gc->StrokeLine(obj.x - 8, obj.y, obj.x + 8, obj.y);
        gc->StrokeLine(obj.x, obj.y - 8, obj.x, obj.y + 8);

        wxFont drawFont(9, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD);
        if (m_customFonts.count(fontId) && m_customFonts[fontId].IsOk()) {
            drawFont = m_customFonts[fontId];
        }

        gc->SetFont(drawFont, textColor);
        gc->DrawText(label, boxX + 8, boxY + 4);

        gc->SetFont(wxFont(8, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_NORMAL), wxColour(190, 190, 190));
        gc->DrawText(coordStr, boxX + 8, boxY + 21);
    }
}

// Renders Node Graph mode: infinite background grid, comment boxes, Bezier wires, root card, and channel cards.
void AnsCanvas::PaintNodeGraphMode(wxGraphicsContext* gc, const wxSize& size) {
    // 1. Infinite world-aligned 40px background grid
    double viewX = -m_camX;
    double viewY = -m_camY;
    double viewW = size.GetWidth() / m_zoom;
    double viewH = size.GetHeight() / m_zoom;

    int startX = (int)(std::floor(viewX / 40.0) - 1) * 40;
    int startY = (int)(std::floor(viewY / 40.0) - 1) * 40;
    int endX = startX + (int)viewW + 80;
    int endY = startY + (int)viewH + 80;

    bool isDark = wxSystemSettings::GetAppearance().IsDark();
    gc->SetBrush(*wxTRANSPARENT_BRUSH);
    gc->SetPen(wxPen(isDark ? wxColour(100, 100, 100, 30) : wxColour(160, 165, 175, 65), 1, wxPENSTYLE_SOLID));
    wxGraphicsPath gridPath = gc->CreatePath();
    for (int gx = startX; gx < endX; gx += 40) { gridPath.MoveToPoint(gx, startY); gridPath.AddLineToPoint(gx, endY); }
    for (int gy = startY; gy < endY; gy += 40) { gridPath.MoveToPoint(startX, gy); gridPath.AddLineToPoint(endX, gy); }
    gc->StrokePath(gridPath);

    // 2. Comment boxes (drawn behind wires and nodes)
    for (size_t i = 0; i < m_uiComments.size(); ++i) {
        const auto& c = m_uiComments[i];
        wxColour cColor = c.color;

        if ((int)i == m_selectedCommentIdx) {
            gc->SetBrush(wxBrush(wxColour(255, 200, 0, 50)));
            gc->SetPen(wxPen(wxColour(255, 200, 0), 3));
            gc->DrawRoundedRectangle(c.bounds.m_x - 3, c.bounds.m_y - 3, c.bounds.m_width + 6, c.bounds.m_height + 6, 6);
        }

        gc->SetBrush(wxBrush(wxColour(cColor.Red(), cColor.Green(), cColor.Blue(), 20)));
        gc->SetPen(wxPen(wxColour(cColor.Red(), cColor.Green(), cColor.Blue(), 150), 2, wxPENSTYLE_SOLID));
        gc->DrawRoundedRectangle(c.bounds.m_x, c.bounds.m_y, c.bounds.m_width, c.bounds.m_height, 4);

        gc->SetBrush(wxBrush(wxColour(cColor.Red() / 2, cColor.Green() / 2, cColor.Blue() / 2, 200)));
        gc->DrawRoundedRectangle(c.bounds.m_x, c.bounds.m_y, c.bounds.m_width, 30, 4);

        gc->SetFont(wxFont(12, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), wxColour(255, 255, 255));
        gc->DrawText(c.text, c.bounds.m_x + 10, c.bounds.m_y + 5);
    }

    // 3. Connection wires and reroute control points
    for (size_t i = 0; i < m_uiNodes.size(); ++i) {
        const auto& node = m_uiNodes[i];
        const auto& obj = m_scene.objects[node.objIndex];
        bool isDef = (obj.isDefault != 0);

        wxColour wireColor = isDef ? wxColour(100, 255, 100, 180) : wxColour(100, 180, 255, 180);
        if (m_pidEntries.count(obj.personId)) {
            wxColour pc = m_pidEntries[obj.personId].color;
            wireColor = wxColour(pc.Red(), pc.Green(), pc.Blue(), isDef ? 220 : 120);
        }

        wxPoint2DDouble currentRootStart = m_uiRootNode.outPin;
        for (const auto& rpt : node.rootReroutes) {
            DrawWire(gc, currentRootStart.m_x, currentRootStart.m_y, rpt.m_x, rpt.m_y, wireColor);
            gc->SetBrush(wxBrush(wireColor));
            gc->SetPen(*wxTRANSPARENT_PEN);
            gc->DrawEllipse(rpt.m_x - 6, rpt.m_y - 6, 12, 12);
            currentRootStart = rpt;
        }
        DrawWire(gc, currentRootStart.m_x, currentRootStart.m_y, node.bounds.m_x, node.bounds.m_y + 15, wireColor);
    }

    // 4. Root scene node card
    std::vector< wxString > rootLines = {
        wxString::Format("Soubor: %s", m_filename),
        wxString::Format("Hlavička: %s", m_scene.header),
        wxString::Format("Kanálů: %d", m_scene.masterCount)
    };
    DrawNode(gc, m_uiRootNode.bounds.m_x, m_uiRootNode.bounds.m_y, m_uiRootNode.bounds.m_width, m_uiRootNode.bounds.m_height, "CAnswerer (ANS)", wxColour(0, 100, 200), rootLines, false, false, true);

    // 5. Per-channel node cards
    for (size_t i = 0; i < m_uiNodes.size(); ++i) {
        const auto& node = m_uiNodes[i];
        const auto& obj = m_scene.objects[node.objIndex];

        bool isDef = (obj.isDefault != 0);
        wxColour headerCol = isDef ? wxColour(0, 150, 50) : wxColour(50, 110, 180);
        wxString defStr = isDef ? L"Ano (Hlavní)" : L"Ne (Alternativní)";

        bool hasPid = (obj.personId >= 0 && m_pidEntries.count(obj.personId) > 0);
        wxString personStr = (obj.personId >= 0) ? PidGetCharacterName(obj.personId) : wxString(L"Vlastní (-1)");

        if (hasPid) {
            const PidEntry& pe = m_pidEntries[obj.personId];
            headerCol = wxColour(pe.color.Red() / 2, pe.color.Green() / 2, pe.color.Blue() / 2);
        }

        int roomCenterW = GetRoomWidth() / 2;
        if (roomCenterW <= 0) roomCenterW = 400;
        int pan = std::clamp(obj.x - roomCenterW, -roomCenterW, roomCenterW);

        std::vector< wxString > objLines = {
            wxString::Format(L"Postava: %s", personStr),
            wxString::Format("Pozice titulku: X:%d, Y:%d", obj.x, obj.y),
            wxString::Format(L"Výchozí kanál: %s", defStr)
        };

        if (node.isExpanded) {
            objLines.push_back("===DIVIDER===");
            objLines.push_back(wxString::Format("Stereo Pan: %d", pan));

            if (hasPid) {
                const PidEntry& pe = m_pidEntries[obj.personId];
                objLines.push_back(wxString::Format("PID Barva: RGB(%d, %d, %d)", pe.color.Red(), pe.color.Green(), pe.color.Blue()));
                objLines.push_back(wxString::Format("PID Font ID: %d", pe.fontId));
            }
            else {
                objLines.push_back(wxString::Format("Legacy Barva: #%06X / #%06X", obj.legacyTextColor & 0xFFFFFF, obj.legacyBackColor & 0xFFFFFF));
                objLines.push_back(wxString::Format("Legacy Font ID: %d | Čas: %d", obj.legacyFontId, obj.legacyTimer));
            }
        }

        bool isSel = (std::find(m_selectedNodes.begin(), m_selectedNodes.end(), static_cast<int>(i)) != m_selectedNodes.end());
        wxString title = wxString::Format(L"Kanál ID: %d — %s", obj.channelId, personStr);

        DrawNode(gc, node.bounds.m_x, node.bounds.m_y, node.bounds.m_width, node.bounds.m_height, title, headerCol, objLines, isSel, node.isExpanded, false);
    }
}

// Main paint entry point: applies camera transform, delegates to the active mode, and draws the channel count HUD.
void AnsCanvas::OnPaint(wxPaintEvent& event) {
    wxPaintDC dc(this);
    wxSize size = GetClientSize();

    bool isDark = wxSystemSettings::GetAppearance().IsDark();
    dc.SetBrush(wxBrush(isDark ? wxColour(30, 30, 30) : wxColour(242, 244, 248)));
    dc.SetPen(*wxTRANSPARENT_PEN);
    dc.DrawRectangle(0, 0, size.GetWidth(), size.GetHeight());

    if (!m_isLoaded) {
        dc.SetTextForeground(isDark ? wxColour(150, 150, 150) : wxColour(100, 105, 115));
        wxString msg = L"Zvolte .ans soubor k zobrazení Answerer kanálů";
        wxSize textSize = dc.GetTextExtent(msg);
        dc.DrawText(msg, (size.GetWidth() - textSize.GetWidth()) / 2, (size.GetHeight() - textSize.GetHeight()) / 2);
        return;
    }

    auto gc = CreateGpuContext(dc);
    if (!gc) return;

    gc->Scale(m_zoom, m_zoom);
    gc->Translate(m_camX, m_camY);

    if (m_showNodeGraph) {
        PaintNodeGraphMode(gc.get(), size);
    }
    else {
        PaintVisualMode(gc.get(), size);
    }

    gc.reset();

    dc.SetTextForeground(isDark ? *wxWHITE : wxColour(30, 35, 45));
    dc.SetFont(wxFont(9, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_NORMAL));
    dc.DrawText(wxString::Format(L"Načteno %d Answerer kanálů.", (int)m_scene.objects.size()), 10, 10);
}
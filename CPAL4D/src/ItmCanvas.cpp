#include "ItmCanvas.h"
#include "GlobalHistory.h"
#include <wx/sizer.h>
#include <wx/clipbrd.h>
#include <wx/strconv.h>
#include <wx/graphics.h>
#include <wx/dcbuffer.h>
#include <cmath>
#include <algorithm>

// Generic lambda-backed undo/redo command for ITM node-graph position changes.
class ItmNodeMoveCommand : public ICommand {
private:
    std::function<void()> m_undo, m_execute;
public:
    ItmNodeMoveCommand(std::function<void()> undo, std::function<void()> execute)
        : m_undo(std::move(undo)), m_execute(std::move(execute)) {}
    void Execute() override { m_execute(); }
    void Undo() override { m_undo(); }
    std::string GetModuleName() const override { return "ITM Editor"; }
    std::string GetDescription() const override { return "Posun uzlu ITM"; }
};

// Virtual list control for ITM entries with cyan highlighting on edited rows.
class ItmVirtualList : public wxListCtrl {
private:
    wxListItemAttr m_editedAttr;

public:
    std::vector<ItmEntry>* m_data = nullptr;

    ItmVirtualList(wxWindow* parent)
        : wxListCtrl(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxLC_REPORT | wxLC_SINGLE_SEL | wxLC_HRULES | wxLC_VRULES | wxLC_VIRTUAL) {
        SetDoubleBuffered(true);

        bool isDark = wxSystemSettings::GetAppearance().IsDark();
        m_editedAttr.SetTextColour(isDark ? wxColour(100, 200, 255) : wxColour(0, 75, 130));
        m_editedAttr.SetBackgroundColour(isDark ? wxColour(20, 60, 80) : wxColour(205, 232, 255));
    }

    wxString OnGetItemText(long item, long column) const override {
        if (!m_data || item < 0 || item >= m_data->size()) return "";
        const auto& e = (*m_data)[item];

        switch (column) {
        case 0: return wxString::Format("%d", e.id);
        case 1: return wxString::Format("%d", e.unk1);
        case 2: return wxString::Format("%d", e.frame1);
        case 3: return wxString::Format("%d", e.frame2);
        case 4: return wxString::Format("%d", e.actionId1);
        case 5: return wxString::Format("%d", e.actionId2);
        default: return "";
        }
    }

    wxListItemAttr* OnGetItemAttr(long item) const override {
        if (!m_data || item < 0 || item >= m_data->size()) return nullptr;
        if ((*m_data)[item].isEdited) {
            return const_cast<wxListItemAttr*>(&m_editedAttr);
        }
        return nullptr;
    }
};

// Initializes the double-buffered node graph panel and binds paint, zoom, pan, and drag events.
ItmNodeView::ItmNodeView(wxWindow* parent) : wxPanel(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxWANTS_CHARS | wxFULL_REPAINT_ON_RESIZE) {
    SetDoubleBuffered(true);
    SetBackgroundStyle(wxBG_STYLE_PAINT);

    Bind(wxEVT_PAINT, &ItmNodeView::OnPaint, this);
    Bind(wxEVT_MOUSEWHEEL, &ItmNodeView::OnMouseWheel, this);
    Bind(wxEVT_MOTION, &ItmNodeView::OnMouseMotion, this);
    Bind(wxEVT_LEFT_DOWN, &ItmNodeView::OnLeftDown, this);
    Bind(wxEVT_LEFT_UP, &ItmNodeView::OnLeftUp, this);
    Bind(wxEVT_KEY_DOWN, &ItmNodeView::OnKeyDown, this);
    Bind(wxEVT_SIZE, &ItmNodeView::OnSize, this);
}

// Fits and centers all nodes of the active item graph within the viewport.
void ItmNodeView::AutoFit() {
    if (!m_state || m_state->nodes.empty()) return;
    wxSize size = GetClientSize();
    if (size.GetWidth() < 50 || size.GetHeight() < 50) return;

    double minX = 99999, minY = 99999, maxX = -99999, maxY = -99999;
    for (const auto& n : m_state->nodes) {
        minX = std::min(minX, n.bounds.m_x);
        minY = std::min(minY, n.bounds.m_y);
        maxX = std::max(maxX, n.bounds.m_x + n.bounds.m_width);
        maxY = std::max(maxY, n.bounds.m_y + n.bounds.m_height);
    }

    double w = maxX - minX + 200;
    double h = maxY - minY + 200;

    float zoomX = size.GetWidth() / w;
    float zoomY = size.GetHeight() / h;
    m_zoom = std::min(zoomX, zoomY) * 0.9f;
    if (m_zoom < 0.2f) m_zoom = 0.2f;
    if (m_zoom > 2.0f) m_zoom = 2.0f;

    m_camX = (size.GetWidth() / m_zoom - w) / 2.0f - minX + 100;
    m_camY = (size.GetHeight() / m_zoom - h) / 2.0f - minY + 100;
    Refresh();
}

// Constructs the 4-node pipeline: Start (ID/type) -> GFX Preview (CRS + GFX) -> Logic (Actions) -> Output.
void ItmNodeView::BuildInitialLayout(ItmGraphState& state, const ItmEntry* item) {
    state.nodes.clear();
    state.wires.clear();

    float startX = 50.0f, startY = 150.0f;
    int nextNodeId = 0;

    // 0: Start Node
    ItmUiNode startNode;
    startNode.id = nextNodeId++;
    startNode.type = ItmNodeType::Start;
    startNode.bounds = wxRect2DDouble(startX, startY, 160, 80);
    startNode.outPin = wxPoint2DDouble(startX + 160, startY + 15);
    startNode.title = "Vstup";
    startNode.headerColor = wxColour(60, 160, 100);
    startNode.lines = { wxString::Format("ID Předmětu: %d", item->id), wxString::Format("Typ (Neznámé 1): %d", item->unk1) };
    state.nodes.push_back(startNode);

    // 1: GFX & Cursor Preview Node
    ItmUiNode gfxNode;
    gfxNode.id = nextNodeId++;
    gfxNode.type = ItmNodeType::Gfx;
    gfxNode.bounds = wxRect2DDouble(startX + 250, startY - 20, 160, 150);
    gfxNode.inPin = wxPoint2DDouble(startX + 250, (startY - 20) + 15);
    gfxNode.outPin = wxPoint2DDouble(startX + 410, (startY - 20) + 15);
    gfxNode.title = "GFX Náhled";
    gfxNode.headerColor = wxColour(60, 120, 200);
    gfxNode.lines = { wxString::Format("ID Kurzoru (CRS): %d", item->frame1), wxString::Format("ID Ikony (GFX): %d", item->frame2) };
    gfxNode.frame1 = item->frame1;
    gfxNode.frame2 = item->frame2;
    state.nodes.push_back(gfxNode);
    state.wires.push_back({ startNode.id, gfxNode.id, wxColour(60, 180, 100) });

    // 2: Logic / Action Links Node
    ItmUiNode logicNode;
    logicNode.id = nextNodeId++;
    logicNode.type = ItmNodeType::Logic;
    logicNode.bounds = wxRect2DDouble(startX + 500, startY + 20, 160, 80);
    logicNode.inPin = wxPoint2DDouble(startX + 500, (startY + 20) + 15);
    logicNode.outPin = wxPoint2DDouble(startX + 660, (startY + 20) + 15);
    logicNode.title = "Napojení Akcí";
    logicNode.headerColor = wxColour(150, 80, 200);
    logicNode.lines = { wxString::Format("ID Akce 1: %d", item->actionId1), wxString::Format("ID Akce 2: %d", item->actionId2) };
    state.nodes.push_back(logicNode);
    state.wires.push_back({ gfxNode.id, logicNode.id, wxColour(60, 120, 200) });

    // 3: Output Node
    ItmUiNode endNode;
    endNode.id = nextNodeId++;
    endNode.type = ItmNodeType::End;
    endNode.bounds = wxRect2DDouble(startX + 750, startY + 40, 160, 60);
    endNode.inPin = wxPoint2DDouble(startX + 750, (startY + 40) + 15);
    endNode.title = "Výstup";
    endNode.headerColor = wxColour(200, 80, 80);
    endNode.lines = { "Vykreslení ikon" };
    state.nodes.push_back(endNode);
    state.wires.push_back({ logicNode.id, endNode.id, wxColour(150, 80, 200) });

    state.isInitialized = true;
}

void ItmNodeView::SetState(ItmGraphState* state, const ItmEntry* item, const std::vector<wxBitmap>& gfxBitmaps, const CrsScene* crsScene, const std::vector<wxBitmap>& crsBitmaps) {
    m_state = state;
    m_gfxBitmaps = &gfxBitmaps;
    m_crsScene = crsScene;
    m_crsBitmaps = &crsBitmaps;
    m_selectedNodes.clear();
    m_mode = ItmInteractMode::None;

    if (m_state && item) {
        m_currentItemId = item->id;
        if (!m_state->isInitialized) {
            BuildInitialLayout(*m_state, item);
            AutoFit();
        }
    }
    else {
        m_currentItemId = -1;
    }
    Refresh();
}

void ItmNodeView::DrawWire(wxGraphicsContext* gc, double startX, double startY, double endX, double endY, const wxColour& color) {
    wxGraphicsPath path = gc->CreatePath();
    path.MoveToPoint(startX, startY);

    double dist = std::max(60.0, std::abs(endX - startX) * 0.5);
    path.AddCurveToPoint(startX + dist, startY, endX - dist, endY, endX, endY);

    gc->SetPen(wxPen(color, 4, wxPENSTYLE_SOLID));
    gc->StrokePath(path);
}

// Renders the 40px background grid, Bezier wires, node cards (with inline CRS/GFX icon boxes), and marquee selection.
void ItmNodeView::OnPaint(wxPaintEvent& event) {
    wxAutoBufferedPaintDC dc(this);
    wxSize size = GetClientSize();

    bool isDark = wxSystemSettings::GetAppearance().IsDark();

    dc.SetBrush(wxBrush(isDark ? wxColour(35, 35, 37) : wxColour(242, 244, 248)));
    dc.SetPen(*wxTRANSPARENT_PEN);
    dc.DrawRectangle(0, 0, size.GetWidth(), size.GetHeight());

    if (!m_state || m_currentItemId == -1) {
        dc.SetTextForeground(isDark ? wxColour(150, 150, 150) : wxColour(100, 105, 115));
        wxString msg = L"Vyberte předmět z tabulky vlevo.";
        wxSize textSize = dc.GetTextExtent(msg);
        dc.DrawText(msg, (size.GetWidth() - textSize.GetWidth()) / 2, (size.GetHeight() - textSize.GetHeight()) / 2);
        return;
    }

    std::unique_ptr<wxGraphicsContext> gc(wxGraphicsContext::Create(dc));
    if (!gc) return;

    gc->Scale(m_zoom, m_zoom);
    gc->Translate(m_camX, m_camY);

    double viewX = -m_camX, viewY = -m_camY;
    double viewW = size.GetWidth() / m_zoom, viewH = size.GetHeight() / m_zoom;

    int startX_grid = (int)(std::floor(viewX / 40.0) - 1) * 40;
    int startY_grid = (int)(std::floor(viewY / 40.0) - 1) * 40;
    int endX_grid = startX_grid + (int)viewW + 80;
    int endY_grid = startY_grid + (int)viewH + 80;

    gc->SetBrush(*wxTRANSPARENT_BRUSH);
    gc->SetPen(wxPen(isDark ? wxColour(100, 100, 100, 30) : wxColour(160, 165, 175, 65), 1, wxPENSTYLE_SOLID));
    for (int gx = startX_grid; gx < endX_grid; gx += 40) gc->StrokeLine(gx, startY_grid, gx, endY_grid);
    for (int gy = startY_grid; gy < endY_grid; gy += 40) gc->StrokeLine(startX_grid, gy, endX_grid, gy);

    // Connection wires
    for (const auto& w : m_state->wires) {
        wxPoint2DDouble pt1, pt2;
        for (auto& n : m_state->nodes) {
            if (n.id == w.fromNodeId) pt1 = n.outPin;
            if (n.id == w.toNodeId) pt2 = n.inPin;
        }
        DrawWire(gc.get(), pt1.m_x, pt1.m_y, pt2.m_x, pt2.m_y, w.color);
    }

    wxRect2DDouble liveMarquee;
    bool hasLiveMarquee = (m_mode == ItmInteractMode::MarqueeSelection);
    if (hasLiveMarquee) {
        liveMarquee = wxRect2DDouble(
            std::min(m_marqueeStart.m_x, m_marqueeCurrent.m_x),
            std::min(m_marqueeStart.m_y, m_marqueeCurrent.m_y),
            std::abs(m_marqueeStart.m_x - m_marqueeCurrent.m_x),
            std::abs(m_marqueeStart.m_y - m_marqueeCurrent.m_y)
        );
    }

    // Node cards
    for (size_t i = 0; i < m_state->nodes.size(); ++i) {
        auto& n = m_state->nodes[i];

        bool isSel = (std::find(m_selectedNodes.begin(), m_selectedNodes.end(), i) != m_selectedNodes.end())
            || (hasLiveMarquee && liveMarquee.Intersects(n.bounds));

        if (isSel) {
            gc->SetBrush(wxBrush(wxColour(255, 200, 0, 50)));
            gc->SetPen(wxPen(wxColour(255, 200, 0), 3));
            gc->DrawRoundedRectangle(n.bounds.m_x - 3, n.bounds.m_y - 3, n.bounds.m_width + 6, n.bounds.m_height + 6, 10);
        }

        gc->SetBrush(wxBrush(isDark ? wxColour(0, 0, 0, 100) : wxColour(0, 0, 0, 35)));
        gc->SetPen(*wxTRANSPARENT_PEN);
        gc->DrawRoundedRectangle(n.bounds.m_x + 5, n.bounds.m_y + 5, n.bounds.m_width, n.bounds.m_height, 8);

        gc->SetBrush(wxBrush(isDark ? wxColour(40, 40, 45, 240) : wxColour(255, 255, 255, 245)));
        gc->SetPen(wxPen(isDark ? wxColour(80, 80, 90) : wxColour(180, 185, 195), 1));
        gc->DrawRoundedRectangle(n.bounds.m_x, n.bounds.m_y, n.bounds.m_width, n.bounds.m_height, 8);

        gc->SetBrush(wxBrush(n.headerColor));
        gc->SetPen(*wxTRANSPARENT_PEN);
        gc->DrawRoundedRectangle(n.bounds.m_x, n.bounds.m_y, n.bounds.m_width, 30, 8);
        gc->DrawRectangle(n.bounds.m_x, n.bounds.m_y + 15, n.bounds.m_width, 15);

        gc->SetFont(wxFont(10, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), wxColour(255, 255, 255));
        gc->DrawText(n.title, n.bounds.m_x + 10, n.bounds.m_y + 8);

        gc->SetFont(wxFont(9, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_NORMAL),
            isDark ? wxColour(220, 220, 220) : wxColour(40, 40, 45));
        double tY = n.bounds.m_y + 40;
        for (const auto& line : n.lines) {
            gc->DrawText(line, n.bounds.m_x + 10, tY);
            tY += 18;
        }

        // Inline 60x60 thumbnail previews inside the GFX node (left = CRS cursor, right = GFX inventory icon)
        if (n.type == ItmNodeType::Gfx) {
            gc->SetBrush(wxBrush(isDark ? wxColour(20, 20, 20) : wxColour(232, 235, 242)));
            gc->DrawRectangle(n.bounds.m_x + 10, tY, 60, 60);

            if (m_crsScene && m_crsBitmaps && n.frame1 > 0) {
                int crsFrameIdx = -1;
                for (const auto& c : m_crsScene->cursors) {
                    if (c.id == n.frame1) { crsFrameIdx = c.frameIndex; break; }
                }
                if (crsFrameIdx >= 0 && crsFrameIdx < m_crsBitmaps->size()) {
                    const wxBitmap& bmp = (*m_crsBitmaps)[crsFrameIdx];
                    double scale = std::min(60.0 / bmp.GetWidth(), 60.0 / bmp.GetHeight());
                    if (scale > 1.0) scale = 1.0;
                    gc->DrawBitmap(bmp, n.bounds.m_x + 10 + (60 - bmp.GetWidth() * scale) / 2, tY + (60 - bmp.GetHeight() * scale) / 2,
                        bmp.GetWidth() * scale, bmp.GetHeight() * scale);
                }
            }

            gc->SetBrush(wxBrush(isDark ? wxColour(20, 20, 20) : wxColour(232, 235, 242)));
            gc->DrawRectangle(n.bounds.m_x + 80, tY, 60, 60);

            if (m_gfxBitmaps && n.frame2 >= 0 && n.frame2 < m_gfxBitmaps->size()) {
                const wxBitmap& bmp = (*m_gfxBitmaps)[n.frame2];
                double scale = std::min(60.0 / bmp.GetWidth(), 60.0 / bmp.GetHeight());
                if (scale > 1.0) scale = 1.0;
                gc->DrawBitmap(bmp, n.bounds.m_x + 80 + (60 - bmp.GetWidth() * scale) / 2, tY + (60 - bmp.GetHeight() * scale) / 2,
                    bmp.GetWidth() * scale, bmp.GetHeight() * scale);
            }
        }

        // Connection pins
        if (n.type != ItmNodeType::Start) {
            gc->SetBrush(wxBrush(wxColour(220, 220, 220)));
            gc->SetPen(wxPen(wxColour(0, 0, 0), 1));
            gc->DrawEllipse(n.inPin.m_x - 6, n.inPin.m_y - 6, 12, 12);
        }
        if (n.type != ItmNodeType::End) {
            gc->SetBrush(wxBrush(wxColour(100, 200, 255)));
            gc->SetPen(wxPen(wxColour(0, 0, 0), 1));
            gc->DrawEllipse(n.outPin.m_x - 6, n.outPin.m_y - 6, 12, 12);
        }
    }

    if (m_mode == ItmInteractMode::MarqueeSelection) {
        double mX = std::min(m_marqueeStart.m_x, m_marqueeCurrent.m_x);
        double mY = std::min(m_marqueeStart.m_y, m_marqueeCurrent.m_y);
        double mW = std::abs(m_marqueeStart.m_x - m_marqueeCurrent.m_x);
        double mH = std::abs(m_marqueeStart.m_y - m_marqueeCurrent.m_y);

        gc->SetBrush(wxBrush(wxColour(100, 200, 255, 50)));
        gc->SetPen(wxPen(wxColour(100, 200, 255), 1, wxPENSTYLE_SOLID));
        gc->DrawRectangle(mX, mY, mW, mH);
    }
}

void ItmNodeView::OnMouseWheel(wxMouseEvent& event) {
    if (!m_state) return;
    float oldZoom = m_zoom;
    if (event.GetWheelRotation() > 0) m_zoom *= 1.1f;
    else m_zoom *= 0.9f;

    if (m_zoom < 0.2f) m_zoom = 0.2f;
    if (m_zoom > 3.0f) m_zoom = 3.0f;

    float mouseX = (float)event.GetX();
    float mouseY = (float)event.GetY();

    m_camX = (mouseX / m_zoom) - ((mouseX / oldZoom) - m_camX);
    m_camY = (mouseY / m_zoom) - ((mouseY / oldZoom) - m_camY);
    Refresh();
}

void ItmNodeView::OnMouseMotion(wxMouseEvent& event) {
    if (!m_state) return;
    float worldX = (event.GetX() / m_zoom) - m_camX;
    float worldY = (event.GetY() / m_zoom) - m_camY;

    double dx = (worldX - ((float)m_lastMouseX / m_zoom - m_camX));
    double dy = (worldY - ((float)m_lastMouseY / m_zoom - m_camY));

    if (event.MiddleIsDown() || event.RightIsDown()) {
        m_camX += (float)(event.GetX() - m_lastMouseX) / m_zoom;
        m_camY += (float)(event.GetY() - m_lastMouseY) / m_zoom;
        Refresh();
    }
    else if (m_mode == ItmInteractMode::DraggingNode) {
        if (dx != 0.0 || dy != 0.0) m_didDragMove = true;
        for (int nIdx : m_selectedNodes) {
            m_state->nodes[nIdx].bounds.m_x += dx;
            m_state->nodes[nIdx].bounds.m_y += dy;
            m_state->nodes[nIdx].inPin.m_x += dx;
            m_state->nodes[nIdx].inPin.m_y += dy;
            m_state->nodes[nIdx].outPin.m_x += dx;
            m_state->nodes[nIdx].outPin.m_y += dy;
        }
        Refresh();
    }
    else if (m_mode == ItmInteractMode::MarqueeSelection) {
        m_marqueeCurrent = wxPoint2DDouble(worldX, worldY);
        Refresh();
    }

    m_lastMouseX = event.GetX();
    m_lastMouseY = event.GetY();
}

void ItmNodeView::OnLeftDown(wxMouseEvent& event) {
    if (!m_state) return;
    SetFocus();

    float worldX = (event.GetX() / m_zoom) - m_camX;
    float worldY = (event.GetY() / m_zoom) - m_camY;
    wxPoint2DDouble clickPt(worldX, worldY);

    m_lastMouseX = event.GetX();
    m_lastMouseY = event.GetY();

    for (size_t i = 0; i < m_state->nodes.size(); i++) {
        if (m_state->nodes[i].bounds.Contains(clickPt)) {
            if (std::find(m_selectedNodes.begin(), m_selectedNodes.end(), i) == m_selectedNodes.end()) {
                if (!event.ShiftDown() && !event.ControlDown()) m_selectedNodes.clear();
                m_selectedNodes.push_back((int)i);
            }
            m_dragStartPositions.clear();
            for (int nIdx : m_selectedNodes) {
                m_dragStartPositions.push_back({ nIdx, wxPoint2DDouble(m_state->nodes[nIdx].bounds.m_x, m_state->nodes[nIdx].bounds.m_y) });
            }
            m_didDragMove = false;
            m_mode = ItmInteractMode::DraggingNode;
            Refresh();
            return;
        }
    }

    if (!event.ShiftDown() && !event.ControlDown()) m_selectedNodes.clear();
    m_mode = ItmInteractMode::MarqueeSelection;
    m_marqueeStart = clickPt;
    m_marqueeCurrent = clickPt;
    Refresh();
}

// Commits a completed multi-node drag to undo history, or finalizes a marquee selection.
void ItmNodeView::OnLeftUp(wxMouseEvent& event) {
    if (!m_state) return;
    if (m_mode == ItmInteractMode::DraggingNode && m_didDragMove && !m_dragStartPositions.empty()) {
        ItmGraphState* targetState = m_state;
        auto oldPositions = m_dragStartPositions;
        std::vector<std::pair<int, wxPoint2DDouble>> newPositions;
        for (const auto& p : oldPositions) {
            if (p.first >= 0 && p.first < (int)targetState->nodes.size()) {
                newPositions.push_back({ p.first, wxPoint2DDouble(targetState->nodes[p.first].bounds.m_x, targetState->nodes[p.first].bounds.m_y) });
            }
        }

        auto applyPositions = [this, targetState](const std::vector<std::pair<int, wxPoint2DDouble>>& positions) {
            if (!targetState) return;
            for (const auto& p : positions) {
                if (p.first < 0 || p.first >= (int)targetState->nodes.size()) continue;
                auto& n = targetState->nodes[p.first];
                double dx = p.second.m_x - n.bounds.m_x;
                double dy = p.second.m_y - n.bounds.m_y;
                n.bounds.m_x += dx; n.bounds.m_y += dy;
                n.inPin.m_x += dx;  n.inPin.m_y += dy;
                n.outPin.m_x += dx; n.outPin.m_y += dy;
            }
            Refresh();
            };

        GlobalHistory::GetInstance().AddCommand(std::make_shared<ItmNodeMoveCommand>(
            [applyPositions, oldPositions]() { applyPositions(oldPositions); },
            [applyPositions, newPositions]() { applyPositions(newPositions); }
        ));
    }
    else if (m_mode == ItmInteractMode::MarqueeSelection) {
        double minX = std::min(m_marqueeStart.m_x, m_marqueeCurrent.m_x);
        double minY = std::min(m_marqueeStart.m_y, m_marqueeCurrent.m_y);
        double w = std::abs(m_marqueeStart.m_x - m_marqueeCurrent.m_x);
        double h = std::abs(m_marqueeStart.m_y - m_marqueeCurrent.m_y);
        wxRect2DDouble marquee(minX, minY, w, h);

        for (size_t i = 0; i < m_state->nodes.size(); i++) {
            if (marquee.Intersects(m_state->nodes[i].bounds)) {
                if (std::find(m_selectedNodes.begin(), m_selectedNodes.end(), i) == m_selectedNodes.end()) {
                    m_selectedNodes.push_back((int)i);
                }
            }
        }
    }
    m_mode = ItmInteractMode::None;
    m_didDragMove = false;
    Refresh();
}

void ItmNodeView::OnKeyDown(wxKeyEvent& event) {
    if (!m_state) return;
    if (event.GetKeyCode() == 'F' || event.GetKeyCode() == 'f') {
        AutoFit();
    }
    event.Skip();
}

void ItmNodeView::OnSize(wxSizeEvent& event) {
    Refresh();
    event.Skip();
}

// Builds the vertical split layout (virtual item table on the left, ItmNodeView on the right).
ItmCanvas::ItmCanvas(wxWindow* parent)
    : wxPanel(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize)
{
    wxBoxSizer* sizer = new wxBoxSizer(wxVERTICAL);

    m_splitter = new wxSplitterWindow(this, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxSP_LIVE_UPDATE);
    m_splitter->SetMinimumPaneSize(300);

    m_list = new ItmVirtualList(m_splitter);
    m_list->SetDoubleBuffered(true);

    m_list->InsertColumn(0, "ID");
    m_list->InsertColumn(1, "Nezn1");
    m_list->InsertColumn(2, "Kurzor (CRS)");
    m_list->InsertColumn(3, "Ikona (GFX)");
    m_list->InsertColumn(4, "Akce 1");
    m_list->InsertColumn(5, "Akce 2");

    bool isDark = wxSystemSettings::GetAppearance().IsDark();
    m_list->SetBackgroundColour(isDark ? wxColour(30, 30, 30) : wxSystemSettings::GetColour(wxSYS_COLOUR_LISTBOX));
    m_list->SetTextColour(isDark ? wxColour(220, 220, 220) : wxSystemSettings::GetColour(wxSYS_COLOUR_LISTBOXTEXT));

    m_nodeView = new ItmNodeView(m_splitter);

    m_splitter->SplitVertically(m_list, m_nodeView, 400);

    sizer->Add(m_splitter, 1, wxEXPAND | wxALL, 0);
    SetSizer(sizer);

    Bind(wxEVT_SIZE, &ItmCanvas::OnSize, this);
    m_list->Bind(wxEVT_LIST_ITEM_SELECTED, &ItmCanvas::OnListItemSelected, this);
}

ItmCanvas::~ItmCanvas() {}

// Resets the virtual list count (without DeleteAllItems to avoid ghost rows) and clears cached bitmaps/graphs.
void ItmCanvas::ClearCanvas() {
    ((ItmVirtualList*)m_list)->m_data = nullptr;
    m_list->SetItemCount(0);
    m_list->Refresh();

    m_nodeView->SetState(nullptr, nullptr, m_gfxBitmaps, &m_crsScene, m_crsBitmaps);
    m_entries.clear();
    m_gfxBitmaps.clear();
    m_crsBitmaps.clear();
    m_graphCache.clear();
}

// Binds the virtual list to the decoded items and caches GFX and CRS bitmaps for instant node previews.
void ItmCanvas::LoadItmScene(const ItmScene& scene, const std::vector<wxImage>& gfxFrames, const CrsScene& crsScene, const std::vector<wxImage>& crsFrames) {
    ClearCanvas();
    m_entries = scene.items;
    m_crsScene = crsScene;

    for (const auto& img : gfxFrames) m_gfxBitmaps.push_back(wxBitmap(img));
    for (const auto& img : crsFrames) m_crsBitmaps.push_back(wxBitmap(img));

    if (m_entries.empty()) return;

    ((ItmVirtualList*)m_list)->m_data = &m_entries;
    m_list->SetItemCount(m_entries.size());

    m_nodeView->SetState(nullptr, nullptr, m_gfxBitmaps, &m_crsScene, m_crsBitmaps);
    wxSizeEvent dummy;
    OnSize(dummy);
}

void ItmCanvas::SetSelectedItemId(int id) {
    for (int i = 0; i < m_list->GetItemCount(); i++) {
        if (m_entries[i].id == id) {
            m_list->SetItemState(i, wxLIST_STATE_SELECTED | wxLIST_STATE_FOCUSED, wxLIST_STATE_SELECTED | wxLIST_STATE_FOCUSED);
            m_list->EnsureVisible(i);

            m_nodeView->SetState(&m_graphCache[id], &m_entries[i], m_gfxBitmaps, &m_crsScene, m_crsBitmaps);
            return;
        }
    }
}

void ItmCanvas::OnListItemSelected(wxListEvent& event) {
    int row = event.GetIndex();
    if (row < 0 || row >= m_entries.size()) return;

    int targetId = m_entries[row].id;
    m_nodeView->SetState(&m_graphCache[targetId], &m_entries[row], m_gfxBitmaps, &m_crsScene, m_crsBitmaps);
}

void ItmCanvas::OnSize(wxSizeEvent& event) {
    if (m_list && m_list->GetColumnCount() == 6) {
        int width = m_splitter->GetSashPosition();
        if (width > 50) {
            int colW = (width - 20) / 6;
            if (colW < 40) colW = 40;
            for (int i = 0; i < 6; i++) m_list->SetColumnWidth(i, colW);
        }
    }
    event.Skip();
}

// Updates a single item row in-place and invalidates its cached node graph so previews refresh immediately.
void ItmCanvas::UpdateEntry(int index, const ItmEntry& newEntry) {
    if (index >= 0 && index < m_entries.size()) {
        m_entries[index] = newEntry;
        m_list->RefreshItem(index);

        m_graphCache[newEntry.id].isInitialized = false;
        m_nodeView->SetState(&m_graphCache[newEntry.id], &m_entries[index], m_gfxBitmaps, &m_crsScene, m_crsBitmaps);
    }
}
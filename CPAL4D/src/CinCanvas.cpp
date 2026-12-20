#include "CinCanvas.h"
#include "GlobalHistory.h"
#include <wx/dcbuffer.h>
#include <wx/graphics.h>

// Generic lambda-backed undo/redo command for node position changes in the CIN graph.
class CinNodeMoveCommand : public ICommand {
private:
    std::function<void()> m_undo, m_execute;
public:
    CinNodeMoveCommand(std::function<void()> undo, std::function<void()> execute)
        : m_undo(std::move(undo)), m_execute(std::move(execute)) {}
    void Execute() override { m_execute(); }
    void Undo() override { m_undo(); }
    std::string GetModuleName() const override { return "CIN Editor"; }
    std::string GetDescription() const override { return "Posun uzlu CIN"; }
};

// Initializes the double-buffered CIN graph canvas and binds paint, zoom, pan, and drag handlers.
CinCanvas::CinCanvas(wxWindow* parent)
    : wxPanel(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxFULL_REPAINT_ON_RESIZE)
{
    SetBackgroundStyle(wxBG_STYLE_PAINT);
    SetDoubleBuffered(true);

    Bind(wxEVT_PAINT, &CinCanvas::OnPaint, this);
    Bind(wxEVT_MOUSEWHEEL, &CinCanvas::OnMouseWheel, this);
    Bind(wxEVT_MOTION, &CinCanvas::OnMouseMotion, this);
    Bind(wxEVT_LEFT_DOWN, &CinCanvas::OnLeftDown, this);
    Bind(wxEVT_LEFT_UP, &CinCanvas::OnLeftUp, this);
    Bind(wxEVT_SIZE, &CinCanvas::OnSize, this);
}

// Clears the loaded scene, graph nodes, and resets camera pan/zoom to defaults.
void CinCanvas::ClearCanvas() {
    m_scene = CinScene();
    m_nodes.clear();
    m_isLoaded = false;
    m_camX = -50.0f; m_camY = -50.0f; m_zoom = 1.0f;
    Refresh();
}

// Loads a decoded CinScene, builds its 4-node graph layout, and centers the graph in the viewport.
void CinCanvas::LoadCinScene(const CinScene& scene) {
    m_scene = scene;
    m_isLoaded = true;
    BuildGraph();

    // Center the default graph span (X: 50..1130 -> center 590, Y around 150)
    wxSize size = GetClientSize();
    if (size.GetWidth() > 50 && size.GetHeight() > 50) {
        m_camX = (size.GetWidth() / 2.0f / m_zoom) - 590.0f;
        m_camY = (size.GetHeight() / 2.0f / m_zoom) - 150.0f;
    }

    Refresh();
}

// Constructs the 4 sequential pipeline nodes: Boot Entry -> System Parameters -> Linked Files -> Engine Start.
void CinCanvas::BuildGraph() {
    m_nodes.clear();
    float startX = 50.0f, startY = 150.0f;

    wxString gameNameDisplay = m_scene.gameName.empty() ? "(Neuvedeno)" : m_scene.gameName;

    // 0: Boot entry node
    m_nodes.push_back({
        "Vstup",
        { "Zdroj: " + m_scene.header, "Název hry: " + gameNameDisplay },
        startX, startY, 200, 0, wxColour(60, 160, 100), false, false, true
        });

    // 1: System display, audio, and registry parameters
    wxString resStr = wxString::Format("%dx%d (%d-bit)", m_scene.width, m_scene.height, m_scene.bpp);
    wxString audStr = wxString::Format("%dHz, %d-bit, %d Ch", m_scene.audioSampleRate, m_scene.audioBits, m_scene.audioChannels);
    wxString regDisplay = m_scene.regKey.empty() ? "(Neuvedeno)" : m_scene.regKey;

    m_nodes.push_back({
        "Systémové parametry",
        {
            "Rozlišení: " + resStr,
            "Zvuk: " + audStr,
            "Digitální podpis: " + m_scene.magicString,
            "Okenní titulek: " + m_scene.windowTitle,
            "Registry cesta: " + regDisplay
        },
        startX + 280, startY - 20, 320, 0, wxColour(60, 120, 200), false, true, true
        });

    // 2: Global file dependencies
    std::vector<wxString> deps;
    for (const auto& file : m_scene.linkedFiles) deps.push_back(file);
    if (deps.empty()) deps.push_back("Žádné závislosti");

    m_nodes.push_back({
        "Globální závislost: soubory",
        deps,
        startX + 660, startY - 40, 240, 0, wxColour(150, 80, 200), false, true, true
        });

    // 3: Engine startup output node
    m_nodes.push_back({
        "Výstup",
        { "Načtení hry" },
        startX + 960, startY + 20, 180, 0, wxColour(200, 80, 80), false, true, false
        });
}

// Zooms toward/away from the mouse cursor while keeping the world point under the cursor fixed.
void CinCanvas::OnMouseWheel(wxMouseEvent& event) {
    if (!m_isLoaded) return;
    float oldZoom = m_zoom;
    if (event.GetWheelRotation() > 0) m_zoom *= 1.15f;
    else m_zoom *= 0.85f;

    m_camX = (event.GetX() / m_zoom) - ((event.GetX() / oldZoom) - m_camX);
    m_camY = (event.GetY() / m_zoom) - ((event.GetY() / oldZoom) - m_camY);
    Refresh(false);
}

// Hit-tests graph nodes in reverse draw order (top-most first) to start selection and dragging.
void CinCanvas::OnLeftDown(wxMouseEvent& event) {
    if (!m_isLoaded) return;
    float worldX = (event.GetX() / m_zoom) - m_camX;
    float worldY = (event.GetY() / m_zoom) - m_camY;

    for (int i = (int)m_nodes.size() - 1; i >= 0; --i) {
        auto& node = m_nodes[i];
        if (worldX >= node.x && worldX <= node.x + node.width &&
            worldY >= node.y && worldY <= node.y + node.height) {

            for (auto& n : m_nodes) n.isSelected = false;
            node.isSelected = true;
            m_draggedNodeIdx = i;
            m_dragOffsetX = worldX - node.x;
            m_dragOffsetY = worldY - node.y;
            m_dragStartX = node.x;
            m_dragStartY = node.y;
            m_didDragMove = false;
            Refresh(false);
            return;
        }
    }
    for (auto& n : m_nodes) n.isSelected = false;
    Refresh(false);
}

// Commits a completed node drag to the global undo/redo history.
void CinCanvas::OnLeftUp(wxMouseEvent& event) {
    if (m_draggedNodeIdx >= 0 && m_draggedNodeIdx < (int)m_nodes.size() && m_didDragMove) {
        int idx = m_draggedNodeIdx;
        float oldX = m_dragStartX, oldY = m_dragStartY;
        float newX = m_nodes[idx].x, newY = m_nodes[idx].y;

        GlobalHistory::GetInstance().AddCommand(std::make_shared<CinNodeMoveCommand>(
            [this, idx, oldX, oldY]() {
                if (idx >= 0 && idx < (int)m_nodes.size()) { m_nodes[idx].x = oldX; m_nodes[idx].y = oldY; Refresh(false); }
            },
            [this, idx, newX, newY]() {
                if (idx >= 0 && idx < (int)m_nodes.size()) { m_nodes[idx].x = newX; m_nodes[idx].y = newY; Refresh(false); }
            }
        ));
    }
    m_draggedNodeIdx = -1;
    m_didDragMove = false;
}

// Handles left-drag node movement and middle/right-drag camera panning.
void CinCanvas::OnMouseMotion(wxMouseEvent& event) {
    if (!m_isLoaded) return;
    int ex = event.GetX();
    int ey = event.GetY();

    if (m_draggedNodeIdx != -1 && event.LeftIsDown()) {
        float worldX = (ex / m_zoom) - m_camX;
        float worldY = (ey / m_zoom) - m_camY;
        m_nodes[m_draggedNodeIdx].x = worldX - m_dragOffsetX;
        m_nodes[m_draggedNodeIdx].y = worldY - m_dragOffsetY;
        m_didDragMove = true;
        Refresh(false);
    }
    else if (event.MiddleIsDown() || event.RightIsDown()) {
        m_camX += (float)(ex - m_lastMouseX) / m_zoom;
        m_camY += (float)(ey - m_lastMouseY) / m_zoom;
        Refresh(false);
    }
    m_lastMouseX = ex;
    m_lastMouseY = ey;
}

void CinCanvas::OnSize(wxSizeEvent& event) {
    Refresh();
    event.Skip();
}

// Strokes a horizontal cubic Bezier wire connecting two node pins.
void CinCanvas::DrawConnection(wxGraphicsContext* gc, float x1, float y1, float x2, float y2, wxColour color) {
    gc->SetPen(wxPen(color, 4));
    wxGraphicsPath path = gc->CreatePath();
    path.MoveToPoint(x1, y1);
    float dist = std::abs(x2 - x1) * 0.5f;
    path.AddCurveToPoint(x1 + dist, y1, x2 - dist, y2, x2, y2);
    gc->StrokePath(path);
}

// Renders a rounded node card, dynamically sizing its height to fit all body lines, plus input/output pins.
void CinCanvas::DrawNode(wxGraphicsContext* gc, CinNodeView& node) {
    float headerHeight = 30.0f;
    float lineSpacing = 18.0f;
    node.height = headerHeight + (node.lines.size() * lineSpacing) + 10.0f;

    // Selection highlight
    if (node.isSelected) {
        gc->SetBrush(wxBrush(wxColour(255, 200, 0, 50)));
        gc->SetPen(wxPen(wxColour(255, 200, 0), 3));
        gc->DrawRoundedRectangle(node.x - 3, node.y - 3, node.width + 6, node.height + 6, 10.0);
    }

    bool isDark = wxSystemSettings::GetAppearance().IsDark();

    // Drop shadow and card body
    gc->SetBrush(wxBrush(isDark ? wxColour(0, 0, 0, 100) : wxColour(0, 0, 0, 35)));
    gc->SetPen(*wxTRANSPARENT_PEN);
    gc->DrawRoundedRectangle(node.x + 5, node.y + 5, node.width, node.height, 8.0);

    gc->SetBrush(wxBrush(isDark ? wxColour(40, 40, 40, 240) : wxColour(255, 255, 255, 245)));
    gc->SetPen(wxPen(isDark ? wxColour(100, 100, 100) : wxColour(180, 185, 195), 1));
    gc->DrawRoundedRectangle(node.x, node.y, node.width, node.height, 8.0);

    // Colored header bar (two separate primitives)
    gc->SetBrush(wxBrush(node.color));
    gc->SetPen(*wxTRANSPARENT_PEN);
    gc->DrawRoundedRectangle(node.x, node.y, node.width, headerHeight, 8.0);
    gc->DrawRectangle(node.x, node.y + 15, node.width, 15);

    // Header title
    gc->SetFont(wxFont(10, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), wxColour(255, 255, 255));
    gc->DrawText(node.title, node.x + 10, node.y + 8);

    // Body text lines
    gc->SetFont(wxFont(9, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_NORMAL),
        isDark ? wxColour(200, 200, 200) : wxColour(40, 40, 45));
    float currentY = node.y + headerHeight + 10;
    for (const auto& line : node.lines) {
        gc->DrawText(line, node.x + 10, currentY);
        currentY += lineSpacing;
    }

    // Input/output pins centered vertically on the 30px header
    if (node.hasInPin) {
        gc->SetBrush(wxBrush(wxColour(255, 255, 255)));
        gc->SetPen(wxPen(wxColour(0, 0, 0), 1));
        gc->DrawEllipse(node.x - 6, node.y + 9, 12, 12);
    }
    if (node.hasOutPin) {
        gc->SetBrush(wxBrush(wxColour(100, 200, 255)));
        gc->SetPen(wxPen(wxColour(0, 0, 0), 1));
        gc->DrawEllipse(node.x + node.width - 6, node.y + 9, 12, 12);
    }
}

// Draws an infinite world-aligned 25px background grid covering the visible viewport.
void CinCanvas::DrawGrid(wxGraphicsContext* gc, int width, int height) {
    bool isDark = wxSystemSettings::GetAppearance().IsDark();
    gc->SetPen(wxPen(isDark ? wxColour(45, 45, 47) : wxColour(220, 224, 232), 1));
    float step = 25.0f;
    float startX = -m_camX;
    float startY = -m_camY;
    float endX = startX + width / m_zoom;
    float endY = startY + height / m_zoom;

    float firstX = std::floor(startX / step) * step;
    float firstY = std::floor(startY / step) * step;

    for (float x = firstX; x < endX; x += step) gc->StrokeLine(x, startY, x, endY);
    for (float y = firstY; y < endY; y += step) gc->StrokeLine(startX, y, endX, y);
}

// Main paint entry point: renders the background grid, connecting wires, and all 4 pipeline nodes.
void CinCanvas::OnPaint(wxPaintEvent& event) {
    wxAutoBufferedPaintDC dc(this);
    wxSize size = GetClientSize();

    bool isDark = wxSystemSettings::GetAppearance().IsDark();
    dc.SetBackground(wxBrush(isDark ? wxColour(35, 35, 37) : wxColour(242, 244, 248)));
    dc.Clear();

    if (!m_isLoaded) return;

    wxGraphicsContext* gc = wxGraphicsContext::Create(dc);
    if (!gc) return;

    gc->Scale(m_zoom, m_zoom);
    gc->Translate(m_camX, m_camY);

    DrawGrid(gc, size.GetWidth(), size.GetHeight());

    if (m_nodes.size() == 4) {
        float pOff = 15.0f;

        // Boot -> System Parameters
        DrawConnection(gc, m_nodes[0].x + m_nodes[0].width, m_nodes[0].y + pOff, m_nodes[1].x, m_nodes[1].y + pOff, wxColour(60, 160, 100));
        // System Parameters -> Linked Files
        DrawConnection(gc, m_nodes[1].x + m_nodes[1].width, m_nodes[1].y + pOff, m_nodes[2].x, m_nodes[2].y + pOff, wxColour(60, 120, 200));
        // Linked Files -> Engine Start
        DrawConnection(gc, m_nodes[2].x + m_nodes[2].width, m_nodes[2].y + pOff, m_nodes[3].x, m_nodes[3].y + pOff, wxColour(150, 80, 200));

        for (auto& node : m_nodes) DrawNode(gc, node);
    }

    delete gc;
}
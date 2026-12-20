#include "DefCanvas.h"
#include "CanvasRenderUtils.h"
#include "GlobalHistory.h"
#include <wx/dcbuffer.h>
#include <wx/graphics.h>
#include <cmath>
#include <algorithm>

// Generic lambda-backed undo/redo command for DEF graph node drags and keyboard nudges.
class DefNodeMoveCommand : public ICommand {
private:
    std::function<void()> m_undo, m_execute;
    std::string m_desc;
public:
    DefNodeMoveCommand(std::string desc, std::function<void()> undo, std::function<void()> execute)
        : m_desc(std::move(desc)), m_undo(std::move(undo)), m_execute(std::move(execute)) {}
    void Execute() override { m_execute(); }
    void Undo() override { m_undo(); }
    std::string GetModuleName() const override { return "DEF Editor"; }
    std::string GetDescription() const override { return m_desc; }
};

// Builds the horizontal split layout (character entry listbox on the left, interactive node graph on the right).
DefCanvas::DefCanvas(wxWindow* parent)
    : wxPanel(parent, wxID_ANY)
{
    wxBoxSizer* mainSizer = new wxBoxSizer(wxHORIZONTAL);

    bool isDark = wxSystemSettings::GetAppearance().IsDark();
    m_fileList = new wxListBox(this, wxID_ANY, wxDefaultPosition, wxSize(250, -1));
    m_fileList->SetBackgroundColour(isDark ? wxColour(30, 30, 30) : wxSystemSettings::GetColour(wxSYS_COLOUR_LISTBOX));
    m_fileList->SetForegroundColour(isDark ? wxColour(220, 220, 220) : wxSystemSettings::GetColour(wxSYS_COLOUR_LISTBOXTEXT));
    m_fileList->Bind(wxEVT_LISTBOX, &DefCanvas::OnFileSelected, this);
    mainSizer->Add(m_fileList, 0, wxEXPAND | wxALL, 0);

    m_graphPanel = new wxPanel(this, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxWANTS_CHARS | wxFULL_REPAINT_ON_RESIZE);
    m_graphPanel->SetBackgroundStyle(wxBG_STYLE_PAINT);
    m_graphPanel->SetDoubleBuffered(true);

    m_graphPanel->Bind(wxEVT_PAINT, &DefCanvas::OnPaint, this);
    m_graphPanel->Bind(wxEVT_SIZE, &DefCanvas::OnSize, this);
    m_graphPanel->Bind(wxEVT_MOUSEWHEEL, &DefCanvas::OnMouseWheel, this);
    m_graphPanel->Bind(wxEVT_LEFT_DOWN, &DefCanvas::OnLeftDown, this);
    m_graphPanel->Bind(wxEVT_LEFT_UP, &DefCanvas::OnLeftUp, this);
    m_graphPanel->Bind(wxEVT_MOTION, &DefCanvas::OnMouseMotion, this);
    m_graphPanel->Bind(wxEVT_KEY_DOWN, &DefCanvas::OnKeyDown, this);

    mainSizer->Add(m_graphPanel, 1, wxEXPAND | wxALL, 0);
    SetSizer(mainSizer);
}

// Clears the loaded scene, entry list, graph nodes/wires, cached GFX bitmaps, and camera state.
void DefCanvas::ClearCanvas() {
    m_scene = DefScene();
    m_fileName = "";
    m_fileList->Clear();
    m_selectedIndex = -1;
    m_nodes.clear();
    m_wires.clear();
    m_gfxCache.clear();
    m_frameToGfxMap.clear();
    m_expandedNodes.clear();

    m_camX = -50.0f; m_camY = -150.0f; m_zoom = 0.8f;
    if (m_graphPanel) m_graphPanel->Refresh();
}

// Populates the entry list from a decoded DefScene and builds the graph for entry 0.
void DefCanvas::LoadDefScene(const DefScene& scene, const std::string& fileName, const std::filesystem::path& editRoot) {
    ClearCanvas();
    m_scene = scene;
    m_fileName = fileName;
    m_editRoot = editRoot;

    for (const auto& entry : m_scene.entries) {
        m_fileList->Append(entry.filename);
    }

    if (!m_scene.entries.empty()) {
        m_fileList->SetSelection(0);
        m_selectedIndex = 0;
        RebuildGraph(true);
    }
}

void DefCanvas::OnFileSelected(wxCommandEvent& event) {
    m_selectedIndex = m_fileList->GetSelection();
    RebuildGraph(false);
    if (cb_SelectionChanged) cb_SelectionChanged();
}

const DefUiNode* DefCanvas::GetSelectedNode() const {
    for (const auto& n : m_nodes) {
        if (n.id == m_selectedNodeId) return &n;
    }
    return nullptr;
}

void DefCanvas::UpdateEntry(int index, const DefEntry& entry) {
    if (index >= 0 && index < (int)m_scene.entries.size()) {
        m_scene.entries[index] = entry;
        m_fileList->SetString(index, entry.filename);
        m_hasUnsavedChanges = true;
        RebuildGraph(false);
    }
}

void DefCanvas::UpdateRootNode(const std::string& newName, int newType) {
    if (m_selectedIndex >= 0 && m_selectedIndex < (int)m_scene.entries.size()) {
        m_scene.entries[m_selectedIndex].filename = newName;
        m_scene.entries[m_selectedIndex].fileType = newType;
        m_fileList->SetString(m_selectedIndex, newName);
        m_hasUnsavedChanges = true;
        RebuildGraph(false);
    }
}

void DefCanvas::UpdatePhonemeFrame(int emotionIdx, int phonemeIdx, int newFrame) {
    if (m_selectedIndex >= 0 && m_selectedIndex < (int)m_scene.entries.size()) {
        if (emotionIdx >= 0 && emotionIdx < 5 && phonemeIdx >= 0 && phonemeIdx < 7) {
            m_scene.entries[m_selectedIndex].frames[emotionIdx][phonemeIdx] = newFrame;
            m_hasUnsavedChanges = true;
            RebuildGraph(false);
        }
    }
}

// Decodes the selected entry's linked .pa/.ani and .gfx frames, then constructs the
// 4-column node graph: Root -> 5 Emotions -> 35 Phonemes (7 per emotion) -> Output.
void DefCanvas::RebuildGraph(bool forceAutoFit) {
    m_nodes.clear();
    m_wires.clear();
    m_selectedNodeId = -1;
    m_draggedNodeId = -1;

    auto ResolvePath = [&](const std::string& relPath) -> std::filesystem::path {
        std::string cleanPath = relPath;
        std::replace(cleanPath.begin(), cleanPath.end(), '\\', '/');

        std::filesystem::path p = m_editRoot / "Edited" / cleanPath;
        if (std::filesystem::exists(p)) return p;

        p = m_editRoot / "Exported-cdromek.res" / cleanPath;
        if (std::filesystem::exists(p)) return p;

        return m_editRoot / cleanPath;
        };

    m_gfxCache.clear();
    m_frameToGfxMap.clear();

    // 1. Decode linked animation (.pa or .ani) and cache its GFX sprite bitmaps for expanded phoneme previews
    if (m_selectedIndex >= 0 && m_selectedIndex < (int)m_scene.entries.size()) {
        const auto& entry = m_scene.entries[m_selectedIndex];
        std::string gfxPath = "";

        if (entry.fileType == 0) {
            PaScene pa = PaDecoder::Decode(ResolvePath(entry.filename));
            gfxPath = pa.gfxPath;
            for (const auto& seq : pa.sequences) {
                for (const auto& action : seq) {
                    m_frameToGfxMap.push_back(action.gfxFrameIndex);
                }
            }
        }
        else {
            AniSequence ani = AniDecoder::Decode(ResolvePath(entry.filename));
            gfxPath = ani.gfxPath;
            for (const auto& frame : ani.frames) {
                m_frameToGfxMap.push_back(frame.frameIndex);
            }
        }

        if (!gfxPath.empty()) {
            std::filesystem::path fullGfx = ResolvePath(gfxPath);
            if (std::filesystem::exists(fullGfx)) {
                auto images = GfxDecoder::DecodeInRAM(fullGfx);
                for (const auto& img : images) {
                    if (img.IsOk()) m_gfxCache.push_back(wxBitmap(img));
                }
            }
        }
    }

    if (m_selectedIndex < 0 || m_selectedIndex >= (int)m_scene.entries.size()) {
        m_graphPanel->Refresh();
        return;
    }

    const auto& entry = m_scene.entries[m_selectedIndex];
    int idCounter = 0;

    wxMemoryDC memDC;
    memDC.SetFont(wxFont(9, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_NORMAL));
    wxSize textSize = memDC.GetTextExtent(entry.filename);
    double dynamicWidth = std::max(180.0, (double)textSize.GetWidth() + 40.0);

    const char* emNames[] = { "Normální", "Veselý", "Naštvaný", "Překvapený", "Smutný" };
    const char* phNamesArr[] = { "Hláska: P", "Hláska: M", "Hláska: B", "Hláska: A", "Hláska: E", "Hláska: I", "Hláska: O" };

    double currentY = 100.0;

    // 2. Root character node (vertically centered after all emotion/phoneme rows are laid out)
    DefUiNode rootNode;
    rootNode.id = idCounter++;
    rootNode.type = DefNodeType::Root;
    rootNode.title = "POSTAVA";
    rootNode.subtitle = entry.filename;
    rootNode.bounds = wxRect2DDouble(50, 100, dynamicWidth, 70);
    rootNode.inPin = wxPoint2DDouble(50, 135);
    rootNode.outPin = wxPoint2DDouble(50 + dynamicWidth, 135);
    rootNode.color = wxColour(40, 100, 200);
    m_nodes.push_back(rootNode);
    int rootNodeId = rootNode.id;

    // 3. Emotion nodes and their 7 child phoneme nodes
    for (int e = 0; e < 5; ++e) {
        DefUiNode emNode;
        emNode.id = idCounter++;
        emNode.type = DefNodeType::Emotion;
        emNode.title = emNames[e];
        emNode.subtitle = wxString::Format("Emotion ID: %d", e);
        emNode.color = wxColour(200, 100, 0);
        emNode.emotionIndex = e;
        int emNodeId = emNode.id;

        m_nodes.push_back(emNode);
        m_wires.push_back({ rootNodeId, emNodeId, wxColour(100, 150, 255) });

        double emotionStartY = currentY;

        for (int p = 0; p < 7; ++p) {
            DefUiNode phNode;
            phNode.id = idCounter++;
            phNode.type = DefNodeType::Phoneme;
            phNode.title = phNamesArr[p];

            uint32_t frameVal = entry.frames[e][p];
            if (frameVal == 255 || frameVal == 0xFFFFFFFF) phNode.subtitle = "Snímek: Žádný (255)";
            else phNode.subtitle = wxString::Format("Snímek: %d", frameVal & 0xFF);

            int expandKey = e * 10 + p;
            bool isExp = m_expandedNodes[expandKey];
            double height = isExp ? 200.0 : 75.0;

            phNode.isExpanded = isExp;
            phNode.bounds = wxRect2DDouble(700, currentY, 180, height);
            phNode.expandBtnBounds = wxRect2DDouble(700 + 180 - 25, currentY + 5, 20, 20);
            phNode.inPin = wxPoint2DDouble(700, currentY + height / 2.0);
            phNode.outPin = wxPoint2DDouble(880, currentY + height / 2.0);
            phNode.color = wxColour(0, 150, 80);
            phNode.emotionIndex = e;
            phNode.phonemeIndex = p;

            m_nodes.push_back(phNode);
            m_wires.push_back({ emNodeId, phNode.id, wxColour(200, 150, 50) });

            currentY += height + 15.0;
        }

        double emY = emotionStartY + (currentY - emotionStartY) / 2.0 - 35.0;
        m_nodes[emNodeId].bounds = wxRect2DDouble(350, emY, 160, 70);
        m_nodes[emNodeId].inPin = wxPoint2DDouble(350, emY + 35);
        m_nodes[emNodeId].outPin = wxPoint2DDouble(510, emY + 35);

        currentY += 40.0;
    }

    // 4. Output node connected from all phoneme nodes
    DefUiNode outNode;
    outNode.id = idCounter++;
    outNode.type = DefNodeType::Output;
    outNode.title = "VÝSTUPNÍ SOUBOR";
    outNode.subtitle = entry.fileType == 1 ? "Typ: .ANI (3D Animace)" : "Typ: .PA (2D Sprite)";

    double outY = 100 + (currentY - 100) / 2.0 - 35.0;
    outNode.bounds = wxRect2DDouble(1050, outY, dynamicWidth, 70);
    outNode.inPin = wxPoint2DDouble(1050, outY + 35);
    outNode.outPin = wxPoint2DDouble(1050 + dynamicWidth, outY + 35);
    outNode.color = wxColour(150, 40, 40);
    m_nodes.push_back(outNode);
    int outNodeId = outNode.id;

    for (auto& n : m_nodes) {
        if (n.type == DefNodeType::Phoneme) {
            m_wires.push_back({ n.id, outNodeId, wxColour(0, 200, 100) });
        }
    }

    // Align root node vertically with the output node
    rootNode.bounds.m_y = outY;
    rootNode.inPin.m_y = outY + 35;
    rootNode.outPin.m_y = outY + 35;
    m_nodes[rootNodeId] = rootNode;

    if (forceAutoFit) {
        m_needsAutoFit = true;
        AutoFit();
    }
    else {
        m_graphPanel->Refresh();
    }
}

// Fits and centers the full emotion/phoneme graph within the graph panel.
void DefCanvas::AutoFit() {
    if (m_nodes.empty()) return;
    wxSize size = m_graphPanel->GetClientSize();
    if (size.GetWidth() < 100 || size.GetHeight() < 100) return;

    float roomWidth = 1400.0f;
    float roomHeight = 3100.0f;
    float zoomX = (float)size.GetWidth() / roomWidth;
    float zoomY = (float)size.GetHeight() / roomHeight;

    m_zoom = std::min(zoomX, zoomY) * 0.95f;
    if (m_zoom < 0.1f) m_zoom = 0.1f;
    if (m_zoom > 2.0f) m_zoom = 2.0f;

    m_camX = ((float)size.GetWidth() / m_zoom - roomWidth) / 2.0f;
    m_camY = ((float)size.GetHeight() / m_zoom - roomHeight) / 2.0f + 100.0f;
    m_graphPanel->Refresh();
}

void DefCanvas::OnSize(wxSizeEvent& event) {
    m_graphPanel->Refresh();
    event.Skip();
}

// Strokes a horizontal cubic Bezier wire between two node pins.
void DefCanvas::DrawWire(wxGraphicsContext* gc, double startX, double startY, double endX, double endY, const wxColour& color) {
    wxGraphicsPath path = gc->CreatePath();
    path.MoveToPoint(startX, startY);

    double dist = std::max(60.0, std::abs(endX - startX) * 0.5);
    path.AddCurveToPoint(startX + dist, startY, endX - dist, endY, endX, endY);

    gc->SetPen(wxPen(wxColour(color.Red(), color.Green(), color.Blue(), 180), 3, wxPENSTYLE_SOLID));
    gc->StrokePath(path);
}

// Renders a single node card, including expand chevron and inline GFX mouth preview for expanded phonemes.
void DefCanvas::DrawNode(wxGraphicsContext* gc, const DefUiNode& node, bool isSelected) {
    if (isSelected) {
        gc->SetBrush(wxBrush(wxColour(255, 200, 0, 50)));
        gc->SetPen(wxPen(wxColour(255, 200, 0), 3));
        gc->DrawRoundedRectangle(node.bounds.m_x - 3, node.bounds.m_y - 3, node.bounds.m_width + 6, node.bounds.m_height + 6, 10);
    }

    bool isDark = wxSystemSettings::GetAppearance().IsDark();

    // Drop shadow and card body
    gc->SetBrush(wxBrush(isDark ? wxColour(0, 0, 0, 100) : wxColour(0, 0, 0, 35)));
    gc->SetPen(*wxTRANSPARENT_PEN);
    gc->DrawRoundedRectangle(node.bounds.m_x + 5, node.bounds.m_y + 5, node.bounds.m_width, node.bounds.m_height, 8);

    gc->SetBrush(wxBrush(isDark ? wxColour(40, 40, 40, 240) : wxColour(255, 255, 255, 245)));
    gc->SetPen(wxPen(isDark ? wxColour(100, 100, 100) : wxColour(180, 185, 195), 1));
    gc->DrawRoundedRectangle(node.bounds.m_x, node.bounds.m_y, node.bounds.m_width, node.bounds.m_height, 8);

    // Colored header bar (two separate primitives so Direct2D winding doesn't punch a hole)
    gc->SetBrush(wxBrush(node.color));
    gc->SetPen(*wxTRANSPARENT_PEN);
    gc->DrawRoundedRectangle(node.bounds.m_x, node.bounds.m_y, node.bounds.m_width, 30, 8);
    gc->DrawRectangle(node.bounds.m_x, node.bounds.m_y + 15, node.bounds.m_width, 15);

    gc->SetFont(wxFont(10, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), *wxWHITE);
    gc->DrawText(node.title, node.bounds.m_x + 10, node.bounds.m_y + 8);

    if (!node.subtitle.IsEmpty()) {
        gc->SetFont(wxFont(9, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_NORMAL),
            isDark ? wxColour(200, 200, 200) : wxColour(40, 40, 45));
        gc->DrawText(node.subtitle, node.bounds.m_x + 10, node.bounds.m_y + 40);
    }

    // Expand/collapse button on phoneme cards
    if (node.type == DefNodeType::Phoneme) {
        gc->SetBrush(wxBrush(wxColour(30, 30, 30, 200)));
        gc->SetPen(wxPen(wxColour(150, 150, 150), 1));
        gc->DrawRoundedRectangle(node.expandBtnBounds.m_x, node.expandBtnBounds.m_y, node.expandBtnBounds.m_width, node.expandBtnBounds.m_height, 3);

        wxGraphicsPath arrow = gc->CreatePath();
        if (node.isExpanded) {
            arrow.MoveToPoint(node.expandBtnBounds.m_x + 5, node.expandBtnBounds.m_y + 7);
            arrow.AddLineToPoint(node.expandBtnBounds.m_x + 15, node.expandBtnBounds.m_y + 7);
            arrow.AddLineToPoint(node.expandBtnBounds.m_x + 10, node.expandBtnBounds.m_y + 14);
        }
        else {
            arrow.MoveToPoint(node.expandBtnBounds.m_x + 8, node.expandBtnBounds.m_y + 5);
            arrow.AddLineToPoint(node.expandBtnBounds.m_x + 8, node.expandBtnBounds.m_y + 15);
            arrow.AddLineToPoint(node.expandBtnBounds.m_x + 15, node.expandBtnBounds.m_y + 10);
        }
        gc->SetBrush(wxBrush(wxColour(200, 200, 200)));
        gc->SetPen(*wxTRANSPARENT_PEN);
        gc->FillPath(arrow);
    }

    // Input/output pins
    gc->SetBrush(wxBrush(wxColour(100, 200, 255)));
    gc->SetPen(wxPen(wxColour(0, 0, 0), 1));
    if (node.type != DefNodeType::Root) gc->DrawEllipse(node.inPin.m_x - 6, node.inPin.m_y - 6, 12, 12);
    if (node.type != DefNodeType::Output) gc->DrawEllipse(node.outPin.m_x - 6, node.outPin.m_y - 6, 12, 12);

    // Inline GFX bitmap preview when a phoneme node is expanded
    if (node.type == DefNodeType::Phoneme && node.isExpanded && node.emotionIndex >= 0 && node.phonemeIndex >= 0) {
        if (m_selectedIndex >= 0 && m_selectedIndex < (int)m_scene.entries.size()) {
            uint32_t frameVal = m_scene.entries[m_selectedIndex].frames[node.emotionIndex][node.phonemeIndex];

            if (frameVal != 255 && frameVal != 0xFFFFFFFF) {
                int gfxIndex = -1;
                if ((frameVal & 0xFF) < m_frameToGfxMap.size()) {
                    gfxIndex = m_frameToGfxMap[(frameVal & 0xFF)];
                }

                if (gfxIndex >= 0 && gfxIndex < (int)m_gfxCache.size()) {
                    wxBitmap& bmp = m_gfxCache[gfxIndex];
                    if (bmp.IsOk()) {
                        double maxW = node.bounds.m_width - 20;
                        double maxH = node.bounds.m_height - 65;

                        double scaleX = maxW / bmp.GetWidth();
                        double scaleY = maxH / bmp.GetHeight();
                        double imgScale = std::min({ scaleX, scaleY, 2.0 });

                        double w = bmp.GetWidth() * imgScale;
                        double h = bmp.GetHeight() * imgScale;
                        double drawX = node.bounds.m_x + (node.bounds.m_width - w) / 2.0;
                        double drawY = node.bounds.m_y + 60;

                        gc->DrawBitmap(bmp, drawX, drawY, w, h);
                    }
                }
                else {
                    gc->SetFont(wxFont(9, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), wxColour(255, 100, 100));
                    gc->DrawText(wxString::Format("Chybí GFX (%d)", gfxIndex), node.bounds.m_x + 55, node.bounds.m_y + 100);
                }
            }
        }
    }
}

// Renders the background grid and viewport-culled wires and nodes, plus the bottom shortcut HUD.
void DefCanvas::OnPaint(wxPaintEvent& event) {
    wxAutoBufferedPaintDC dc(m_graphPanel);
    wxSize size = m_graphPanel->GetClientSize();

    bool isDark = wxSystemSettings::GetAppearance().IsDark();

    dc.SetBackground(wxBrush(isDark ? wxColour(25, 25, 25) : wxColour(242, 244, 248)));
    dc.Clear();

    if (m_nodes.empty()) {
        dc.SetTextForeground(isDark ? wxColour(150, 150, 150) : wxColour(100, 105, 115));
        wxString msg = L"Vyberte postavu ze seznamu pro zobrazení Blueprint logiky";
        wxSize textSize = dc.GetTextExtent(msg);
        dc.DrawText(msg, (size.GetWidth() - textSize.GetWidth()) / 2, (size.GetHeight() - textSize.GetHeight()) / 2);
        return;
    }

    auto gc = CreateGpuContext(dc);
    if (!gc) return;

    gc->Scale(m_zoom, m_zoom);
    gc->Translate(m_camX, m_camY);

    double viewX = -m_camX;
    double viewY = -m_camY;
    double viewW = size.GetWidth() / m_zoom;
    double viewH = size.GetHeight() / m_zoom;
    wxRect2DDouble viewport(viewX, viewY, viewW, viewH);

    // 1. Infinite world-aligned 40px background grid
    int startX = (int)(std::floor(viewX / 40.0) - 1) * 40;
    int startY = (int)(std::floor(viewY / 40.0) - 1) * 40;
    int endX = startX + (int)viewW + 80;
    int endY = startY + (int)viewH + 80;

    gc->SetBrush(*wxTRANSPARENT_BRUSH);
    gc->SetPen(wxPen(isDark ? wxColour(100, 100, 100, 30) : wxColour(160, 165, 175, 65), 1, wxPENSTYLE_SOLID));
    wxGraphicsPath gridPath = gc->CreatePath();
    for (int gx = startX; gx < endX; gx += 40) { gridPath.MoveToPoint(gx, startY); gridPath.AddLineToPoint(gx, endY); }
    for (int gy = startY; gy < endY; gy += 40) { gridPath.MoveToPoint(startX, gy); gridPath.AddLineToPoint(endX, gy); }
    gc->StrokePath(gridPath);

    // 2. Viewport-culled connection wires
    for (const auto& wire : m_wires) {
        if (wire.fromId >= 0 && wire.fromId < (int)m_nodes.size() &&
            wire.toId >= 0 && wire.toId < (int)m_nodes.size()) {

            wxPoint2DDouble pt1 = m_nodes[wire.fromId].outPin;
            wxPoint2DDouble pt2 = m_nodes[wire.toId].inPin;

            double minX = std::min(pt1.m_x, pt2.m_x);
            double minY = std::min(pt1.m_y, pt2.m_y);
            double w = std::max(pt1.m_x, pt2.m_x) - minX;
            double h = std::max(pt1.m_y, pt2.m_y) - minY;
            wxRect2DDouble wireBounds(minX - 60, minY - 20, w + 120, h + 40);

            if (viewport.Intersects(wireBounds)) {
                DrawWire(gc.get(), pt1.m_x, pt1.m_y, pt2.m_x, pt2.m_y, wire.color);
            }
        }
    }

    // 3. Viewport-culled node cards
    for (const auto& node : m_nodes) {
        wxRect2DDouble renderBounds(node.bounds.m_x - 10, node.bounds.m_y - 10,
            node.bounds.m_width + 20, node.bounds.m_height + 20);

        if (viewport.Intersects(renderBounds)) {
            DrawNode(gc.get(), node, node.id == m_selectedNodeId);
        }
    }

    gc.reset();

    dc.SetTextForeground(isDark ? *wxWHITE : wxColour(30, 35, 45));
    dc.SetFont(wxFont(9, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_NORMAL));
    dc.DrawText(L"Kolečko Myši: Zoom | Prostřední Tlačítko: Posun | CTRL+E: Otevře editor", 10, size.GetHeight() - 25);
}

// Zooms toward/away from the mouse cursor while keeping the world point under the cursor fixed.
void DefCanvas::OnMouseWheel(wxMouseEvent& event) {
    float oldZoom = m_zoom;
    if (event.GetWheelRotation() > 0) m_zoom *= 1.15f;
    else m_zoom *= 0.85f;

    if (m_zoom < 0.1f) m_zoom = 0.1f;
    if (m_zoom > 5.0f) m_zoom = 5.0f;

    float mouseX = (float)event.GetX();
    float mouseY = (float)event.GetY();

    m_camX = (mouseX / m_zoom) - ((mouseX / oldZoom) - m_camX);
    m_camY = (mouseY / m_zoom) - ((mouseY / oldZoom) - m_camY);

    m_graphPanel->Refresh(false);
}

// Handles phoneme expand/collapse toggles and node selection/drag initiation.
void DefCanvas::OnLeftDown(wxMouseEvent& event) {
    m_graphPanel->SetFocus();
    float worldX = (event.GetX() / m_zoom) - m_camX;
    float worldY = (event.GetY() / m_zoom) - m_camY;
    wxPoint2DDouble clickPt(worldX, worldY);

    for (auto& node : m_nodes) {
        if (node.type == DefNodeType::Phoneme && node.expandBtnBounds.Contains(clickPt)) {
            int key = node.emotionIndex * 10 + node.phonemeIndex;
            m_expandedNodes[key] = !m_expandedNodes[key];
            RebuildGraph(false);
            return;
        }
    }

    m_selectedNodeId = -1;
    m_draggedNodeId = -1;
    m_didDragMove = false;

    for (auto it = m_nodes.rbegin(); it != m_nodes.rend(); ++it) {
        if (it->bounds.Contains(clickPt)) {
            m_selectedNodeId = it->id;
            m_draggedNodeId = it->id;
            m_dragStartBounds = wxPoint2DDouble(it->bounds.m_x, it->bounds.m_y);
            break;
        }
    }

    m_lastMouseX = event.GetX();
    m_lastMouseY = event.GetY();
    m_graphPanel->Refresh(false);

    if (cb_SelectionChanged) cb_SelectionChanged();
}

// Commits a completed node drag to the global undo/redo history.
void DefCanvas::OnLeftUp(wxMouseEvent& event) {
    if (m_draggedNodeId >= 0 && m_draggedNodeId < (int)m_nodes.size() && m_didDragMove) {
        int nodeId = m_draggedNodeId;
        wxPoint2DDouble oldPos = m_dragStartBounds;
        wxPoint2DDouble newPos(m_nodes[nodeId].bounds.m_x, m_nodes[nodeId].bounds.m_y);

        auto applyPos = [this, nodeId](const wxPoint2DDouble& pos) {
            if (nodeId < 0 || nodeId >= (int)m_nodes.size()) return;
            auto& n = m_nodes[nodeId];
            double dx = pos.m_x - n.bounds.m_x;
            double dy = pos.m_y - n.bounds.m_y;
            n.bounds.m_x += dx;          n.bounds.m_y += dy;
            n.inPin.m_x += dx;           n.inPin.m_y += dy;
            n.outPin.m_x += dx;          n.outPin.m_y += dy;
            n.expandBtnBounds.m_x += dx; n.expandBtnBounds.m_y += dy;
            m_graphPanel->Refresh(false);
            };

        GlobalHistory::GetInstance().AddCommand(std::make_shared<DefNodeMoveCommand>(
            "Posun uzlu DEF",
            [applyPos, oldPos]() { applyPos(oldPos); },
            [applyPos, newPos]() { applyPos(newPos); }
        ));
    }
    m_draggedNodeId = -1;
    m_didDragMove = false;
}

// Handles middle/right-drag camera panning and left-drag node movement.
void DefCanvas::OnMouseMotion(wxMouseEvent& event) {
    if (event.MiddleIsDown() || event.RightIsDown()) {
        m_camX += (float)(event.GetX() - m_lastMouseX) / m_zoom;
        m_camY += (float)(event.GetY() - m_lastMouseY) / m_zoom;
        m_graphPanel->Refresh(false);
    }
    else if (event.LeftIsDown() && m_draggedNodeId != -1) {
        float dx = (event.GetX() - m_lastMouseX) / m_zoom;
        float dy = (event.GetY() - m_lastMouseY) / m_zoom;

        if ((dx != 0.0f || dy != 0.0f) && m_draggedNodeId >= 0 && m_draggedNodeId < (int)m_nodes.size()) {
            auto& node = m_nodes[m_draggedNodeId];
            node.bounds.m_x += dx;          node.bounds.m_y += dy;
            node.inPin.m_x += dx;           node.inPin.m_y += dy;
            node.outPin.m_x += dx;          node.outPin.m_y += dy;
            node.expandBtnBounds.m_x += dx; node.expandBtnBounds.m_y += dy;
            m_didDragMove = true;
        }
        m_graphPanel->Refresh(false);
    }

    m_lastMouseX = event.GetX();
    m_lastMouseY = event.GetY();
}

// Nudges the selected node with arrow keys (5px, or 20px with Shift) and pushes an undo command.
void DefCanvas::OnKeyDown(wxKeyEvent& event) {
    if (m_selectedNodeId < 0 || m_selectedNodeId >= (int)m_nodes.size()) {
        event.Skip();
        return;
    }

    double step = event.ShiftDown() ? 20.0 : 5.0;
    double dx = 0.0, dy = 0.0;
    switch (event.GetKeyCode()) {
    case WXK_LEFT:  dx = -step; break;
    case WXK_RIGHT: dx = step; break;
    case WXK_UP:    dy = -step; break;
    case WXK_DOWN:  dy = step; break;
    default: event.Skip(); return;
    }

    int nodeId = m_selectedNodeId;
    wxPoint2DDouble oldPos(m_nodes[nodeId].bounds.m_x, m_nodes[nodeId].bounds.m_y);
    wxPoint2DDouble newPos(oldPos.m_x + dx, oldPos.m_y + dy);

    auto applyPos = [this, nodeId](const wxPoint2DDouble& pos) {
        if (nodeId < 0 || nodeId >= (int)m_nodes.size()) return;
        auto& n = m_nodes[nodeId];
        double mdx = pos.m_x - n.bounds.m_x;
        double mdy = pos.m_y - n.bounds.m_y;
        n.bounds.m_x += mdx;          n.bounds.m_y += mdy;
        n.inPin.m_x += mdx;           n.inPin.m_y += mdy;
        n.outPin.m_x += mdx;          n.outPin.m_y += mdy;
        n.expandBtnBounds.m_x += mdx; n.expandBtnBounds.m_y += mdy;
        m_graphPanel->Refresh(false);
        };

    applyPos(newPos);
    GlobalHistory::GetInstance().AddCommand(std::make_shared<DefNodeMoveCommand>(
        "Posun uzlu DEF (šipky)",
        [applyPos, oldPos]() { applyPos(oldPos); },
        [applyPos, newPos]() { applyPos(newPos); }
    ));
}

// Replaces the active DefScene directly (used by undo/redo and dialog commits) and refreshes the entry list and graph.
void DefCanvas::SetSceneDirect(const DefScene& scene) {
    m_scene = scene;
    m_hasUnsavedChanges = true;

    m_fileList->Clear();
    for (const auto& entry : m_scene.entries) {
        m_fileList->Append(wxString::From8BitData(entry.filename.c_str()));
    }

    if (m_selectedIndex >= (int)m_scene.entries.size()) {
        m_selectedIndex = m_scene.entries.empty() ? -1 : (int)m_scene.entries.size() - 1;
    }

    if (m_selectedIndex >= 0) {
        m_fileList->SetSelection(m_selectedIndex);
    }

    RebuildGraph(false);
    if (cb_SelectionChanged) cb_SelectionChanged();
}
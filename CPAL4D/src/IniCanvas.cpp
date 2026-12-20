#include "IniCanvas.h"
#include "DG_SearchTxf.h"
#include <wx/sizer.h>
#include <wx/dcbuffer.h>
#include <wx/graphics.h>
#include <wx/msgdlg.h>
#include <cmath>
#include <cctype>
#include <map>

// Modeless Find / Find-All dialog wrapper reusing DG_SearchTxf for IniCanvas text search.
class IniSearchDialogImpl : public DG_SearchTxf {
    IniCanvas* m_canvas;
    std::vector<int> m_resultPositions;
    std::vector<int> m_resultLengths;

public:
    IniSearchDialogImpl(IniCanvas* canvas) : DG_SearchTxf(canvas), m_canvas(canvas) {
        TxtCtrl_SearchBox->Bind(wxEVT_TEXT_ENTER, &IniSearchDialogImpl::OnFindNext, this);
        Btn_FindNext->Bind(wxEVT_BUTTON, &IniSearchDialogImpl::OnFindNext, this);
        Btn_FindAll->Bind(wxEVT_BUTTON, &IniSearchDialogImpl::OnFindAll, this);
        LstBx_Results->Bind(wxEVT_LISTBOX, &IniSearchDialogImpl::OnResultSelected, this);
        this->Bind(wxEVT_CLOSE_WINDOW, &IniSearchDialogImpl::OnClose, this);

        this->Bind(wxEVT_CHAR_HOOK, [this](wxKeyEvent& event) {
            if (event.GetKeyCode() == WXK_ESCAPE) this->Close();
            else event.Skip();
            });
    }

    void SetInitialQuery(const wxString& q) {
        if (!q.IsEmpty()) {
            TxtCtrl_SearchBox->SetValue(q);
            TxtCtrl_SearchBox->SelectAll();
        }
        TxtCtrl_SearchBox->SetFocus();
    }

private:
    void OnFindNext(wxCommandEvent&) {
        wxString query = TxtCtrl_SearchBox->GetValue();
        if (query.IsEmpty()) return;
        bool down = !RdBtn_UP->GetValue();
        if (!m_canvas->PerformSearch(query, down)) {
            wxMessageBox(L"Text nenalezen.", L"Hledání", wxICON_INFORMATION | wxOK, this);
        }
    }

    void OnFindAll(wxCommandEvent&) {
        wxString query = TxtCtrl_SearchBox->GetValue();
        if (query.IsEmpty()) return;

        LstBx_Results->Clear();
        m_resultPositions.clear();
        m_resultLengths.clear();

        std::vector<wxString> displayTexts;
        m_canvas->PerformSearchAll(query, displayTexts, m_resultPositions, m_resultLengths);

        if (displayTexts.empty()) {
            wxMessageBox(L"Text nenalezen.", L"Hledání", wxICON_INFORMATION | wxOK, this);
            return;
        }
        for (const auto& text : displayTexts) LstBx_Results->Append(text);
    }

    void OnResultSelected(wxCommandEvent&) {
        int sel = LstBx_Results->GetSelection();
        if (sel != wxNOT_FOUND && sel < (int)m_resultPositions.size()) {
            m_canvas->JumpToMatch(m_resultPositions[sel], m_resultLengths[sel]);
        }
    }

    void OnClose(wxCloseEvent&) {
        m_canvas->CloseSearchDialog();
        Destroy();
    }
};

// Initializes the dark-mode wxStyledTextCtrl and binds Node Graph paint/camera/drag handlers.
IniCanvas::IniCanvas(wxWindow* parent) : wxPanel(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxFULL_REPAINT_ON_RESIZE) {
    SetBackgroundStyle(wxBG_STYLE_PAINT);
    SetDoubleBuffered(true);

    wxBoxSizer* sizer = new wxBoxSizer(wxVERTICAL);

    m_textCtrl = new wxStyledTextCtrl(this, wxID_ANY);
    wxFont font(11, wxFONTFAMILY_TELETYPE, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_NORMAL);
    m_textCtrl->StyleSetFont(wxSTC_STYLE_DEFAULT, font);
    bool isDark = wxSystemSettings::GetAppearance().IsDark();
    m_textCtrl->StyleSetBackground(wxSTC_STYLE_DEFAULT, isDark ? wxColour(30, 30, 32) : wxSystemSettings::GetColour(wxSYS_COLOUR_WINDOW));
    m_textCtrl->StyleSetForeground(wxSTC_STYLE_DEFAULT, isDark ? wxColour(220, 220, 220) : wxSystemSettings::GetColour(wxSYS_COLOUR_WINDOWTEXT));
    m_textCtrl->StyleClearAll();

    m_textCtrl->SetSelBackground(true, isDark ? wxColour(60, 60, 80) : wxColour(190, 220, 255));
    m_textCtrl->SetMarginType(0, wxSTC_MARGIN_NUMBER);
    m_textCtrl->SetMarginWidth(0, 45);
    m_textCtrl->StyleSetBackground(wxSTC_STYLE_LINENUMBER, isDark ? wxColour(40, 40, 45) : wxColour(238, 240, 244));
    m_textCtrl->StyleSetForeground(wxSTC_STYLE_LINENUMBER, isDark ? wxColour(120, 120, 120) : wxColour(125, 130, 140));

    m_textCtrl->SetBufferedDraw(true);
    m_textCtrl->SetReadOnly(true);
    m_textCtrl->SetCaretWidth(0);

    m_textCtrl->Bind(wxEVT_STC_CHANGE, &IniCanvas::OnTextChanged, this);

    sizer->Add(m_textCtrl, 1, wxEXPAND | wxALL, 0);
    SetSizer(sizer);

    Bind(wxEVT_SIZE, &IniCanvas::OnSize, this);
    Bind(wxEVT_PAINT, &IniCanvas::OnPaint, this);
    Bind(wxEVT_MOUSEWHEEL, &IniCanvas::OnMouseWheel, this);
    Bind(wxEVT_MOTION, &IniCanvas::OnMouseMotion, this);
    Bind(wxEVT_LEFT_DOWN, &IniCanvas::OnLeftDown, this);
    Bind(wxEVT_LEFT_UP, &IniCanvas::OnLeftUp, this);
}

void IniCanvas::ClearCanvas() {
    if (m_searchDialog) m_searchDialog->Close();
    m_textCtrl->SetReadOnly(false);
    m_textCtrl->ClearAll();
    m_textCtrl->SetReadOnly(true);
    m_scene = IniScene();
    m_nodes.clear();
    m_connections.clear();
    m_isDirty = false;
    Refresh();
}

void IniCanvas::LoadIniScene(const IniScene& scene) {
    ClearCanvas();
    m_scene = scene;

    m_textCtrl->Freeze();
    m_textCtrl->SetReadOnly(false);
    m_textCtrl->SetText(wxString::FromUTF8(scene.content.c_str()));
    m_textCtrl->EmptyUndoBuffer();
    m_textCtrl->SetReadOnly(true);
    m_textCtrl->Thaw();

    m_isDirty = false;
    BuildGraph();
    Refresh();
}

wxString IniCanvas::GetText() const {
    return m_textCtrl->GetText();
}

void IniCanvas::OnTextChanged(wxStyledTextEvent& event) {
    if (!m_textCtrl->GetReadOnly()) {
        m_isDirty = true;
    }
    event.Skip();
}

void IniCanvas::SetEditMode(bool editable) {
    m_textCtrl->SetReadOnly(!editable);
    m_textCtrl->SetCaretWidth(editable ? 1 : 0);
    if (editable) m_textCtrl->SetCaretForeground(wxSystemSettings::GetAppearance().IsDark() ? *wxWHITE : *wxBLACK);
}

bool IniCanvas::IsEditMode() const { return !m_textCtrl->GetReadOnly(); }
bool IniCanvas::HasUnsavedChanges() const { return m_isDirty; }
void IniCanvas::MarkSaved() { m_isDirty = false; }

// Switches between the text editor and the read-only Node Graph view.
void IniCanvas::ToggleNodeGraph() {
    m_showGraph = !m_showGraph;
    if (m_showGraph) {
        if (m_searchDialog) m_searchDialog->Close();
        m_textCtrl->Hide();
        BuildGraph();
    }
    else {
        m_textCtrl->Show();
    }
    Layout();
    Refresh();
}

// Builds a 5-column categorized Node Graph:
//   Master Start -> [Section Start] -> Grouped/Core Key Sub-Nodes -> [Section End] -> Master End
// Repeated numbered keys sharing an alphabetic prefix (e.g. box1, box2) are grouped into sub-nodes.
void IniCanvas::BuildGraph() {
    m_nodes.clear();
    m_connections.clear();

    if (m_scene.parsedSections.empty()) return;

    float startX = 50.0f;
    float layerSpacingX = 300.0f;
    float currentY = 50.0f;

    // Reserve index 0 for the Master Start node
    m_nodes.push_back(IniNodeView());

    std::vector<int> sectionStartIndices;
    std::vector<int> sectionEndIndices;

    for (size_t i = 0; i < m_scene.parsedSections.size(); i++) {
        const auto& sec = m_scene.parsedSections[i];

        // 1. Group repeated numbered/prefixed keys into separate sub-nodes
        std::map<std::string, int> prefixCounts;
        for (const auto& kv : sec.items) {
            std::string prefix = "";
            for (char c : kv.key) {
                if (std::isalpha(c)) prefix += c;
                else break;
            }
            prefixCounts[prefix]++;
        }

        std::map<std::string, std::vector<IniKeyValue>> groupedItems;
        std::vector<IniKeyValue> coreItems;

        for (const auto& kv : sec.items) {
            std::string prefix = "";
            for (char c : kv.key) {
                if (std::isalpha(c)) prefix += c;
                else break;
            }

            bool hasDigit = false;
            for (char c : kv.key) if (std::isdigit(c)) hasDigit = true;

            if (prefixCounts[prefix] >= 3 || (hasDigit && prefixCounts[prefix] >= 2)) {
                groupedItems[prefix].push_back(kv);
            }
            else {
                coreItems.push_back(kv);
            }
        }

        // 2. Create sub-nodes for core settings and each grouped key prefix
        float sectionStartY = currentY;
        std::vector<int> subNodeIndices;

        auto createSubNode = [&](const wxString& title, const std::vector<IniKeyValue>& items, wxColour color) {
            IniNodeView subNode;
            subNode.title = title;
            for (const auto& kv : items) {
                wxString line = wxString::FromUTF8(kv.key.c_str()) + " = " + wxString::FromUTF8(kv.value.c_str());
                if (line.Length() > 40) line = line.Mid(0, 37) + "...";
                subNode.lines.push_back(line);
            }
            if (subNode.lines.empty()) subNode.lines.push_back("(Žádné hodnoty)");

            subNode.x = startX + layerSpacingX * 2.0f;
            subNode.y = currentY;
            subNode.width = 280;
            subNode.height = 30.0f + (subNode.lines.size() * 18.0f) + 10.0f;
            subNode.color = color;
            subNode.hasInPin = true;
            subNode.hasOutPin = true;

            m_nodes.push_back(subNode);
            subNodeIndices.push_back(m_nodes.size() - 1);

            currentY += subNode.height + 20.0f;
            };

        if (!coreItems.empty() || groupedItems.empty()) {
            createSubNode(L"Základní nastavení", coreItems, wxColour(60, 120, 200));
        }
        for (const auto& pair : groupedItems) {
            createSubNode(wxString::Format(L"Skupina: [%s]", pair.first), pair.second, wxColour(50, 160, 140));
        }

        float sectionEndY = currentY - 20.0f;
        float sectionCenterY = sectionStartY + (sectionEndY - sectionStartY) / 2.0f - 15.0f;

        // 3. Section start & end nodes vertically centered around their sub-nodes
        IniNodeView secStart;
        secStart.title = "[" + wxString::FromUTF8(sec.name.c_str()) + "]";
        secStart.lines.push_back(wxString::Format(L"Položek celkem: %d", (int)sec.items.size()));
        secStart.x = startX + layerSpacingX;
        secStart.y = sectionCenterY;
        secStart.width = 200;
        secStart.height = 30.0f + 18.0f + 10.0f;
        secStart.color = wxColour(200, 120, 50);
        secStart.hasInPin = true;
        secStart.hasOutPin = true;
        m_nodes.push_back(secStart);
        int secStartIdx = m_nodes.size() - 1;
        sectionStartIndices.push_back(secStartIdx);

        IniNodeView secEnd;
        secEnd.title = "Konec: " + wxString::FromUTF8(sec.name.c_str());
        secEnd.x = startX + layerSpacingX * 3.0f + 40.0f;
        secEnd.y = sectionCenterY;
        secEnd.width = 180;
        secEnd.height = 30.0f + 10.0f;
        secEnd.color = wxColour(150, 80, 200);
        secEnd.hasInPin = true;
        secEnd.hasOutPin = true;
        m_nodes.push_back(secEnd);
        int secEndIdx = m_nodes.size() - 1;
        sectionEndIndices.push_back(secEndIdx);

        for (int subIdx : subNodeIndices) {
            m_connections.push_back({ secStartIdx, subIdx });
            m_connections.push_back({ subIdx, secEndIdx });
        }

        currentY += 40.0f;
    }

    // 4. Master Start & Master End anchor nodes
    float totalHeight = currentY - 50.0f - 40.0f;
    IniNodeView& masterStart = m_nodes[0];
    masterStart.title = "Master Config Start";
    masterStart.lines.push_back("Celkem sekcí: " + std::to_string(m_scene.parsedSections.size()));
    masterStart.x = startX;
    masterStart.y = 50.0f + (totalHeight / 2.0f) - 30.0f;
    masterStart.width = 220;
    masterStart.height = 30.0f + 18.0f + 10.0f;
    masterStart.color = wxColour(60, 160, 100);
    masterStart.hasInPin = false;
    masterStart.hasOutPin = true;

    for (int secStartIdx : sectionStartIndices) {
        m_connections.push_back({ 0, secStartIdx });
    }

    IniNodeView masterEnd;
    masterEnd.title = "Master Config End";
    masterEnd.x = startX + layerSpacingX * 4.0f + 40.0f;
    masterEnd.y = masterStart.y;
    masterEnd.width = 220;
    masterEnd.height = 30.0f + 10.0f;
    masterEnd.color = wxColour(200, 50, 50);
    masterEnd.hasInPin = true;
    masterEnd.hasOutPin = false;
    m_nodes.push_back(masterEnd);
    int masterEndIdx = m_nodes.size() - 1;

    for (int secEndIdx : sectionEndIndices) {
        m_connections.push_back({ secEndIdx, masterEndIdx });
    }

    // Center camera around the start of the graph
    wxSize size = GetClientSize();
    if (size.GetWidth() > 50) {
        m_camX = (size.GetWidth() / 2.0f / m_zoom) - (startX + layerSpacingX);
        m_camY = (size.GetHeight() / 2.0f / m_zoom) - masterStart.y;
    }
}

void IniCanvas::DrawConnection(wxGraphicsContext* gc, float x1, float y1, float x2, float y2, wxColour color) {
    gc->SetPen(wxPen(color, 4));
    wxGraphicsPath path = gc->CreatePath();
    path.MoveToPoint(x1, y1);
    float dist = std::abs(x2 - x1) * 0.5f;
    path.AddCurveToPoint(x1 + dist, y1, x2 - dist, y2, x2, y2);
    gc->StrokePath(path);
}

// Renders a rounded node card with drop shadow, colored header, body lines, and pins.
void IniCanvas::DrawNode(wxGraphicsContext* gc, IniNodeView& node) {
    bool isDark = wxSystemSettings::GetAppearance().IsDark();
    float headerHeight = 30.0f;
    float lineSpacing = 18.0f;
    node.height = headerHeight + (node.lines.size() * lineSpacing) + 10.0f;

    if (node.isSelected) {
        gc->SetBrush(wxBrush(wxColour(255, 200, 0, 50)));
        gc->SetPen(wxPen(wxColour(255, 200, 0), 3));
        gc->DrawRoundedRectangle(node.x - 3, node.y - 3, node.width + 6, node.height + 6, 10.0);
    }

    gc->SetBrush(wxBrush(isDark ? wxColour(0, 0, 0, 100) : wxColour(0, 0, 0, 35)));
    gc->SetPen(*wxTRANSPARENT_PEN);
    gc->DrawRoundedRectangle(node.x + 5, node.y + 5, node.width, node.height, 8.0);

    gc->SetBrush(wxBrush(isDark ? wxColour(40, 40, 40, 240) : wxColour(255, 255, 255, 245)));
    gc->SetPen(wxPen(isDark ? wxColour(100, 100, 100) : wxColour(180, 185, 195), 1));
    gc->DrawRoundedRectangle(node.x, node.y, node.width, node.height, 8.0);

    gc->SetBrush(wxBrush(node.color));
    gc->SetPen(*wxTRANSPARENT_PEN);
    gc->DrawRoundedRectangle(node.x, node.y, node.width, headerHeight, 8.0);
    gc->DrawRectangle(node.x, node.y + 15, node.width, 15);

    static wxFont titleFont(10, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD);
    static wxFont textFont(9, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_NORMAL);

    gc->SetFont(titleFont, wxColour(255, 255, 255));
    gc->DrawText(node.title, node.x + 10, node.y + 8);

    gc->SetFont(textFont, isDark ? wxColour(200, 200, 200) : wxColour(40, 40, 45));
    float currentY = node.y + headerHeight + 10;
    for (const auto& line : node.lines) {
        gc->DrawText(line, node.x + 10, currentY);
        currentY += lineSpacing;
    }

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

void IniCanvas::DrawGrid(wxGraphicsContext* gc, int width, int height) {
    bool isDark = wxSystemSettings::GetAppearance().IsDark();
    gc->SetPen(wxPen(isDark ? wxColour(45, 45, 47) : wxColour(220, 224, 232), 1));
    float step = 25.0f;
    float startX = -m_camX, startY = -m_camY;
    float endX = startX + width / m_zoom, endY = startY + height / m_zoom;

    for (float x = std::floor(startX / step) * step; x < endX; x += step) gc->StrokeLine(x, startY, x, endY);
    for (float y = std::floor(startY / step) * step; y < endY; y += step) gc->StrokeLine(startX, y, endX, y);
}

// Renders the Node Graph with viewport culling for both wires and node cards.
void IniCanvas::OnPaint(wxPaintEvent& event) {
    wxAutoBufferedPaintDC dc(this);
    if (!m_showGraph) {
        dc.SetBackground(wxBrush(wxSystemSettings::GetColour(wxSYS_COLOUR_WINDOW)));
        dc.Clear();
        return;
    }

    wxSize size = GetClientSize();
    bool isDark = wxSystemSettings::GetAppearance().IsDark();
    dc.SetBackground(wxBrush(isDark ? wxColour(35, 35, 37) : wxColour(242, 244, 248)));
    dc.Clear();

    wxGraphicsContext* gc = wxGraphicsContext::Create(dc);
    if (!gc) return;

    gc->Scale(m_zoom, m_zoom);
    gc->Translate(m_camX, m_camY);

    // Compute visible world-space bounds for culling
    float vMinX = -m_camX;
    float vMinY = -m_camY;
    float vMaxX = vMinX + (size.GetWidth() / m_zoom);
    float vMaxY = vMinY + (size.GetHeight() / m_zoom);

    DrawGrid(gc, size.GetWidth(), size.GetHeight());

    // Draw visible wires colored by their source node
    for (const auto& conn : m_connections) {
        if (conn.first >= 0 && conn.first < m_nodes.size() && conn.second >= 0 && conn.second < m_nodes.size()) {
            auto& n1 = m_nodes[conn.first];
            auto& n2 = m_nodes[conn.second];

            float x1 = n1.x + n1.width;
            float y1 = n1.y + 15;
            float x2 = n2.x;
            float y2 = n2.y + 15;

            float minX = std::min(x1, x2);
            float maxX = std::max(x1, x2);
            float minY = std::min(y1, y2);
            float maxY = std::max(y1, y2);

            if (maxX >= vMinX && minX <= vMaxX && maxY >= vMinY && minY <= vMaxY) {
                DrawConnection(gc, x1, y1, x2, y2, n1.color);
            }
        }
    }

    // Draw visible nodes
    for (auto& node : m_nodes) {
        if (node.x + node.width >= vMinX && node.x <= vMaxX &&
            node.y + node.height >= vMinY && node.y <= vMaxY) {
            DrawNode(gc, node);
        }
    }

    delete gc;
}

void IniCanvas::OnMouseWheel(wxMouseEvent& event) {
    if (!m_showGraph) return;
    float oldZoom = m_zoom;
    m_zoom *= (event.GetWheelRotation() > 0) ? 1.15f : 0.85f;
    m_camX = (event.GetX() / m_zoom) - ((event.GetX() / oldZoom) - m_camX);
    m_camY = (event.GetY() / m_zoom) - ((event.GetY() / oldZoom) - m_camY);
    Refresh(false);
}

void IniCanvas::OnLeftDown(wxMouseEvent& event) {
    if (!m_showGraph) return;
    float worldX = (event.GetX() / m_zoom) - m_camX;
    float worldY = (event.GetY() / m_zoom) - m_camY;

    for (int i = m_nodes.size() - 1; i >= 0; --i) {
        auto& node = m_nodes[i];
        if (worldX >= node.x && worldX <= node.x + node.width &&
            worldY >= node.y && worldY <= node.y + node.height) {
            for (auto& n : m_nodes) n.isSelected = false;
            node.isSelected = true;
            m_draggedNodeIdx = i;
            m_dragOffsetX = worldX - node.x;
            m_dragOffsetY = worldY - node.y;
            Refresh(false);
            return;
        }
    }
    for (auto& n : m_nodes) n.isSelected = false;
    Refresh(false);
}

void IniCanvas::OnLeftUp(wxMouseEvent& event) { m_draggedNodeIdx = -1; }

void IniCanvas::OnMouseMotion(wxMouseEvent& event) {
    if (!m_showGraph) return;
    int ex = event.GetX(), ey = event.GetY();

    if (m_draggedNodeIdx != -1 && event.LeftIsDown()) {
        m_nodes[m_draggedNodeIdx].x = (ex / m_zoom) - m_camX - m_dragOffsetX;
        m_nodes[m_draggedNodeIdx].y = (ey / m_zoom) - m_camY - m_dragOffsetY;
        Refresh(false);
    }
    else if (event.MiddleIsDown() || event.RightIsDown()) {
        m_camX += (float)(ex - m_lastMouseX) / m_zoom;
        m_camY += (float)(ey - m_lastMouseY) / m_zoom;
        Refresh(false);
    }
    m_lastMouseX = ex; m_lastMouseY = ey;
}

void IniCanvas::OnSize(wxSizeEvent& event) { Refresh(); event.Skip(); }

// Opens or raises the modeless search dialog, pre-filling it with any single-line text selection.
void IniCanvas::ShowSearchDialog() {
    if (m_showGraph) return;
    if (m_searchDialog) {
        m_searchDialog->Raise();
        return;
    }
    m_searchDialog = new IniSearchDialogImpl(this);
    wxString sel = m_textCtrl ? m_textCtrl->GetSelectedText() : wxString();
    if (sel.Find('\n') != wxNOT_FOUND) sel.Clear();
    m_searchDialog->Show(true);
    m_searchDialog->SetInitialQuery(sel);
}

void IniCanvas::CloseSearchDialog() {
    m_searchDialog = nullptr;
}

void IniCanvas::JumpToMatch(int pos, int len) {
    if (!m_textCtrl || pos < 0) return;
    m_textCtrl->GotoPos(pos);
    m_textCtrl->SetSelection(pos, pos + len);
    m_textCtrl->EnsureCaretVisible();
}

// Searches forward or backward from the current selection with wrap-around.
bool IniCanvas::PerformSearch(const wxString& query, bool searchDown) {
    if (!m_textCtrl || query.IsEmpty()) return false;

    int len = m_textCtrl->GetTextLength();
    int selStart = m_textCtrl->GetSelectionStart();
    int selEnd = m_textCtrl->GetSelectionEnd();
    int found = wxSTC_INVALID_POSITION;

    if (searchDown) {
        found = m_textCtrl->FindText(selEnd, len, query, 0);
        if (found == wxSTC_INVALID_POSITION && selEnd > 0) {
            found = m_textCtrl->FindText(0, len, query, 0);
        }
    }
    else {
        int startPos = std::max(0, selStart - 1);
        found = m_textCtrl->FindText(startPos, 0, query, 0);
        if (found == wxSTC_INVALID_POSITION && startPos < len) {
            found = m_textCtrl->FindText(len, 0, query, 0);
        }
    }

    if (found != wxSTC_INVALID_POSITION) {
        int matchLen = (int)query.utf8_str().length();
        JumpToMatch(found, matchLen);
        return true;
    }
    return false;
}

// Scans the entire document for all matches of query and returns formatted line previews and byte spans.
void IniCanvas::PerformSearchAll(const wxString& query, std::vector<wxString>& outResults, std::vector<int>& outPositions, std::vector<int>& outLengths) {
    if (!m_textCtrl || query.IsEmpty()) return;

    int totalLen = m_textCtrl->GetTextLength();
    int matchLen = (int)query.utf8_str().length();
    int pos = 0;

    while (pos < totalLen) {
        int found = m_textCtrl->FindText(pos, totalLen, query, 0);
        if (found == wxSTC_INVALID_POSITION) break;

        int lineIdx = m_textCtrl->LineFromPosition(found);
        wxString lineText = m_textCtrl->GetLine(lineIdx).Trim(true).Trim(false);
        if (lineText.Length() > 50) lineText = lineText.Mid(0, 47) + "...";

        outResults.push_back(wxString::Format(L"Řádek %d: %s", lineIdx + 1, lineText));
        outPositions.push_back(found);
        outLengths.push_back(matchLen);

        pos = found + std::max(1, matchLen);
    }
}
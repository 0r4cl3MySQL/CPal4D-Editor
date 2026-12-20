#include "GidCanvas.h"
#include <wx/menu.h>
#include <wx/choicdlg.h>
#include <wx/sizer.h>
#include <wx/clipbrd.h>
#include <wx/strconv.h>
#include <wx/graphics.h>
#include <wx/dcbuffer.h>
#include <wx/textdlg.h>
#include <wx/colordlg.h>
#include <cmath>
#include <algorithm>
#include "GlobalHistory.h"

#ifdef __WXMSW__
#include <windows.h>
#include <commctrl.h>
#endif

// Generic lambda-backed undo/redo command for GID entry edits, insertions, and node moves.
class GidTypeChangeCommand : public ICommand {
private:
    std::function<void()> m_undo;
    std::function<void()> m_execute;
    std::string m_desc;

public:
    GidTypeChangeCommand(std::string desc, std::function<void()> undo, std::function<void()> execute)
        : m_desc(std::move(desc)), m_undo(std::move(undo)), m_execute(std::move(execute)) {}

    void Execute() override { m_execute(); }
    void Undo() override { m_undo(); }
    std::string GetModuleName() const override { return "GID Editor"; }
    std::string GetDescription() const override { return m_desc; }
};

wxDEFINE_EVENT(wxEVT_GID_AUDIO_SELECTED, wxCommandEvent);

// Maps numeric GID character/speaker type IDs to their Czech character names.
wxString GetCharacterName(int type) {
    switch (type) {
    case 0: return "Fifinka (0)";
    case 1: return "Myšpulín (1)";
    case 2: return "Pinďa (2)";
    case 3: return "Bobík (3)";
    case 4: return "Tim (4)";
    case 15: return "Tapetář (15)";
    case 16: return "Tělocvikář (16)";
    case 17: return "Naštvaná Fifinka (17)";
    case 18: return "Prodavač na nádraží (18)";
    case 19: return "Lupič hub (19)";
    case 20: return "Lupička hub (20)";
    case 21: return "Slečna Lucie (21)";
    case 22: return "Výpravčí (22)";
    case 23: return "Všichni (Čtyřlístek) (23)";
    case 24: return "Kamarád (chovatel Lucky) (24)";
    case 25: return "Lucka (Ovce) (25)";
    case 26: return "Ufon (26)";
    case 27: return "Ufonka (27)";
    case 28: return "TV Hlasatel (28)";
    case 29: return "Bobík / Čtyřlístek (29)";
    case 30: return "Přednosta stanice (30)";
    case 31: return "Výpravčí (31)";
    case 32: return "Rytíř 1 (32)";
    case 33: return "Rytíř 2 (33)";
    case 34: return "Rytíř 3 (34)";
    case 35: return "Rytíř 4 (35)";
    case 36: return "Kastelán na hradě";
    case 37: return "Čtyřlístek - různě (37)";
    case 38: return "Jirka Kos (38)";
    case 39: return "Říďa (39)";
    case 40: return "Hlasatel na pouti (40)";
    case 41: return "Hlídač bludiště (41)";
    case 42: return "Prodavač balónků (42)";
    case 43: return "Prodavačka na střelnici (43)";
    case 44: return "Silák (44)";
    case 45: return "Jiskřík (45)";
    case 46: return "Pišišmalka (46)";
    case 47: return "Duchové a Myšpulín (47)";
    case 48: return "Bonifác (48)";
    default: return wxString::Format("Objekt / Neznámý (%d)", type);
    }
}

// Decodes raw TXF text (UTF-8 with Windows-1250 fallback) and escapes newlines for single-line/node display.
wxString GidDecodeText(const std::string& raw) {
    wxString result = wxString::FromUTF8(raw.c_str());
    if (result.IsEmpty() && !raw.empty()) {
        wxCSConv conv1250(wxFONTENCODING_CP1250);
        result = wxString(raw.c_str(), conv1250);
    }
    if (result.IsEmpty() && !raw.empty()) {
        result = wxString::From8BitData(raw.c_str());
    }
    result.Replace("\n", "\\n ");
    result.Replace("\r", "");
    return result;
}

// Word-wraps text into lines of at most maxChars characters for display inside graph node cards.
std::vector<wxString> SplitTextToLines(wxString text, int maxChars = 25) {
    std::vector<wxString> lines;
    while (text.Length() > maxChars) {
        int spaceIdx = text.Mid(0, maxChars).Find(' ', true);
        if (spaceIdx == wxNOT_FOUND || spaceIdx == 0) spaceIdx = maxChars;
        lines.push_back(text.Mid(0, spaceIdx));
        text = text.Mid(spaceIdx).Trim(false);
    }
    if (!text.IsEmpty()) lines.push_back(text);
    return lines;
}

// Virtual dark-mode list control for GID entries with per-part shading and custom Win32 gridlines.
class GidListCtrl : public wxListCtrl {
private:
    GidCanvas* m_canvas;
    wxListItemAttr m_attrEdited;
    wxListItemAttr m_attrEven;
    wxListItemAttr m_attrOdd;
    wxListItemAttr m_attrPart[10];
#ifdef __WXMSW__
    HPEN m_gridPen = nullptr;
#endif

public:
    GidListCtrl(wxWindow* parent, GidCanvas* canvas)
        : wxListCtrl(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize,
            wxLC_REPORT | wxLC_VIRTUAL | wxLC_SINGLE_SEL | wxBORDER_NONE),
        m_canvas(canvas)
    {
        SetDoubleBuffered(true);
#ifdef __WXMSW__
        HWND hwnd = (HWND)GetHandle();
        ListView_SetExtendedListViewStyleEx(hwnd,
            LVS_EX_LABELTIP | LVS_EX_INFOTIP | LVS_EX_GRIDLINES | LVS_EX_TRACKSELECT | LVS_EX_ONECLICKACTIVATE | LVS_EX_TWOCLICKACTIVATE,
            0);
        ListView_SetExtendedListViewStyleEx(hwnd,
            LVS_EX_DOUBLEBUFFER | LVS_EX_FULLROWSELECT,
            LVS_EX_DOUBLEBUFFER | LVS_EX_FULLROWSELECT);
        bool isDark = wxSystemSettings::GetAppearance().IsDark();
        m_gridPen = ::CreatePen(PS_SOLID, 1, isDark ? RGB(52, 52, 52) : RGB(215, 215, 215));
#else
        bool isDark = wxSystemSettings::GetAppearance().IsDark();
#endif

        wxColour bgEven = isDark ? wxColour(28, 28, 28) : wxSystemSettings::GetColour(wxSYS_COLOUR_LISTBOX);
        wxColour bgOdd = isDark ? wxColour(35, 35, 35) : wxColour(245, 245, 245);
        wxColour fgText = isDark ? wxColour(220, 220, 220) : wxSystemSettings::GetColour(wxSYS_COLOUR_LISTBOXTEXT);

        SetBackgroundColour(bgEven);
        SetTextColour(fgText);

        m_attrEdited.SetBackgroundColour(isDark ? wxColour(0, 80, 0) : wxColour(180, 255, 180));
        m_attrEdited.SetTextColour(isDark ? wxColour(220, 220, 220) : *wxBLACK);

        m_attrEven.SetBackgroundColour(bgEven);
        m_attrEven.SetTextColour(fgText);

        m_attrOdd.SetBackgroundColour(bgOdd);
        m_attrOdd.SetTextColour(fgText);

        // Progressive blue-grey shades for multi-part dialog rows (partIndex > 0)
        for (int i = 0; i < 10; i++) {
            if (isDark) {
                int r = std::max(25, 45 - (i * 3));
                int g = std::max(30, 55 - (i * 3));
                int b = std::max(40, 80 - (i * 4));
                m_attrPart[i].SetBackgroundColour(wxColour(r, g, b));
                m_attrPart[i].SetTextColour(*wxWHITE);
            }
            else {
                int r = std::max(185, 232 - (i * 4));
                int g = std::max(198, 240 - (i * 4));
                int b = std::max(220, 255 - (i * 3));
                m_attrPart[i].SetBackgroundColour(wxColour(r, g, b));
                m_attrPart[i].SetTextColour(*wxBLACK);
            }
        }
    }

    virtual ~GidListCtrl() {
#ifdef __WXMSW__
        if (m_gridPen) ::DeleteObject(m_gridPen);
#endif
    }

    virtual wxString OnGetItemText(long item, long column) const override {
        if (!m_canvas || item < 0 || item >= (long)m_canvas->GetGidEntries().size()) return wxEmptyString;
        const GidEntry& entry = m_canvas->GetEntry(item);

        switch (column) {
        case 1: return wxString::Format("%d", entry.id);
        case 2: return wxString::Format("%d", entry.partIndex);
        case 3: return GetCharacterName(entry.type);
        case 4: return wxString::Format("%d", entry.flag);
        default: return wxEmptyString;
        }
    }

    virtual wxListItemAttr* OnGetItemAttr(long item) const override {
        if (!m_canvas || item < 0 || item >= (long)m_canvas->GetGidEntries().size()) return (wxListItemAttr*)&m_attrEven;
        if (m_canvas->IsRowModified(item)) return (wxListItemAttr*)&m_attrEdited;

        const GidEntry& entry = m_canvas->GetEntry(item);
        if (entry.partIndex > 0) {
            int colorIdx = std::min((int)entry.partIndex - 1, 9);
            return (wxListItemAttr*)&m_attrPart[colorIdx];
        }

        return (item & 1) ? (wxListItemAttr*)&m_attrOdd : (wxListItemAttr*)&m_attrEven;
    }

#ifdef __WXMSW__
    // Draws subtle dark-theme cell borders during Win32 NM_CUSTOMDRAW post-paint.
    virtual bool MSWOnNotify(int idCtrl, WXLPARAM lParam, WXLPARAM* result) override {
        NMHDR* nmhdr = (NMHDR*)lParam;
        if (nmhdr && nmhdr->code == NM_CUSTOMDRAW) {
            NMLVCUSTOMDRAW* lvcd = (NMLVCUSTOMDRAW*)lParam;
            DWORD stage = lvcd->nmcd.dwDrawStage;

            if (stage == CDDS_PREPAINT) {
                bool handled = wxListCtrl::MSWOnNotify(idCtrl, lParam, result);
                *result |= CDRF_NOTIFYITEMDRAW;
                return handled;
            }
            if (stage == CDDS_ITEMPREPAINT) {
                bool handled = wxListCtrl::MSWOnNotify(idCtrl, lParam, result);
                *result |= CDRF_NOTIFYPOSTPAINT;
                return handled;
            }
            if (stage == CDDS_ITEMPOSTPAINT && m_gridPen) {
                RECT rcItem;
                if (ListView_GetItemRect((HWND)GetHandle(), (int)lvcd->nmcd.dwItemSpec, &rcItem, LVIR_BOUNDS)) {
                    HDC hdc = lvcd->nmcd.hdc;
                    HGDIOBJ oldPen = ::SelectObject(hdc, m_gridPen);

                    ::MoveToEx(hdc, rcItem.left, rcItem.bottom - 1, nullptr);
                    ::LineTo(hdc, rcItem.right, rcItem.bottom - 1);

                    int x = rcItem.left;
                    int colCount = GetColumnCount();
                    for (int c = 1; c < colCount; ++c) {
                        x += GetColumnWidth(c);
                        ::MoveToEx(hdc, x - 1, rcItem.top, nullptr);
                        ::LineTo(hdc, x - 1, rcItem.bottom);
                    }

                    ::SelectObject(hdc, oldPen);
                }
                *result = CDRF_DODEFAULT;
                return true;
            }
        }
        return wxListCtrl::MSWOnNotify(idCtrl, lParam, result);
    }
#endif
};

enum class GidInteractMode { None, DraggingNode, MarqueeSelection };

// Interactive right-hand node graph visualizing Init -> Part -> Text -> Audio -> End flow for a GID entry.
class GidNodeView : public wxPanel {
private:
    GidCanvas* m_canvas;
    GidGraphState* m_state = nullptr;
    std::string m_selectedAudio;
    std::vector<int> m_selectedNodes;
    float m_zoom = 1.0f;
    float m_camX = 0;
    float m_camY = 0;
    int m_lastMouseX = 0;
    int m_lastMouseY = 0;
    GidInteractMode m_mode = GidInteractMode::None;
    wxPoint2DDouble m_marqueeStart, m_marqueeCurrent;

    std::vector<std::pair<int, wxPoint2DDouble>> m_dragStartPositions;
    bool m_didDragMove = false;

public:
    GidNodeView(wxWindow* parent, GidCanvas* canvas)
        : wxPanel(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxWANTS_CHARS | wxFULL_REPAINT_ON_RESIZE), m_canvas(canvas)
    {
        SetBackgroundStyle(wxBG_STYLE_PAINT);
        Bind(wxEVT_PAINT, &GidNodeView::OnPaint, this);
        Bind(wxEVT_MOUSEWHEEL, &GidNodeView::OnMouseWheel, this);
        Bind(wxEVT_MOTION, &GidNodeView::OnMouseMotion, this);
        Bind(wxEVT_LEFT_DOWN, &GidNodeView::OnLeftDown, this);
        Bind(wxEVT_LEFT_UP, &GidNodeView::OnLeftUp, this);
        Bind(wxEVT_KEY_DOWN, &GidNodeView::OnKeyDown, this);
        Bind(wxEVT_SIZE, &GidNodeView::OnSize, this);
    }

    // Fits and centers the entire node graph bounding box within the panel.
    void AutoFit() {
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
        Refresh(false);
    }

    // Builds the 5-column node layout (Init -> Part -> Text -> Audio -> End) for all TXF parts of a GID ID.
    void BuildInitialLayout(GidGraphState& state, int id, const wxString& name, int flag, const std::vector<TxfEntry>& parts) {
        state.nodes.clear();
        state.wires.clear();

        int startX = 50;
        int rowSpacing = 160;
        int centerY = std::max(200, (int)(parts.size() * rowSpacing) / 2);

        GidUiNode initNode;
        initNode.id = 0;
        initNode.type = GidNodeType::Init;
        initNode.bounds = wxRect2DDouble(startX, centerY - 45, 180, 90);
        initNode.outPin = wxPoint2DDouble(initNode.bounds.m_x + initNode.bounds.m_width, initNode.bounds.m_y + 45);
        initNode.inPin = initNode.outPin;
        initNode.title = wxString::Format("ID Zdroje: %d", id);
        initNode.headerColor = wxColour(0, 100, 200);
        initNode.lines = { wxString::Format("Druh: %s", name), wxString::Format("Extra: %d", flag) };
        state.nodes.push_back(initNode);

        int partX = 350, textX = 550, audioX = 850, endX = 1150;
        int startY = centerY - (((int)parts.size() - 1) * rowSpacing) / 2;

        GidUiNode endNode;
        endNode.id = 9999;
        endNode.type = GidNodeType::End;
        endNode.bounds = wxRect2DDouble(endX, centerY - 25, 100, 50);
        endNode.inPin = wxPoint2DDouble(endNode.bounds.m_x, endNode.bounds.m_y + 25);
        endNode.outPin = endNode.inPin;
        endNode.title = "Výstup";
        endNode.headerColor = wxColour(80, 80, 80);

        int nextNodeId = 1;

        for (size_t i = 0; i < parts.size(); i++) {
            int y = startY + (int)i * rowSpacing;

            GidUiNode pNode;
            pNode.id = nextNodeId++;
            pNode.type = GidNodeType::Part;
            pNode.bounds = wxRect2DDouble(partX, y - 30, 100, 60);
            pNode.inPin = wxPoint2DDouble(pNode.bounds.m_x, pNode.bounds.m_y + 30);
            pNode.outPin = wxPoint2DDouble(pNode.bounds.m_x + pNode.bounds.m_width, pNode.bounds.m_y + 30);
            pNode.title = wxString::Format("Část %d", parts[i].partIndex);
            pNode.headerColor = wxColour(50, 120, 80);
            state.nodes.push_back(pNode);
            state.wires.push_back({ 0, pNode.id, initNode.headerColor });

            GidUiNode tNode;
            tNode.id = nextNodeId++;
            tNode.type = GidNodeType::Text;
            wxString decodedText = GidDecodeText(parts[i].rawText);
            tNode.lines = SplitTextToLines(decodedText, 25);
            int textHeight = std::max(60, 40 + (int)tNode.lines.size() * 18);
            tNode.bounds = wxRect2DDouble(textX, y - (textHeight / 2), 200, textHeight);
            tNode.inPin = wxPoint2DDouble(tNode.bounds.m_x, tNode.bounds.m_y + textHeight / 2);
            tNode.outPin = wxPoint2DDouble(tNode.bounds.m_x + tNode.bounds.m_width, tNode.bounds.m_y + textHeight / 2);
            tNode.title = "Připojený Text";
            tNode.headerColor = wxColour(180, 100, 0);
            state.nodes.push_back(tNode);
            state.wires.push_back({ pNode.id, tNode.id, pNode.headerColor });

            GidUiNode aNode;
            aNode.id = nextNodeId++;
            aNode.type = GidNodeType::Audio;
            bool hasAudio = !parts[i].audioPath.empty();
            aNode.audioPath = parts[i].audioPath;
            wxString audioTxt = hasAudio ? wxString(parts[i].audioPath) : wxString("Bez Dabingu");
            aNode.lines = SplitTextToLines(audioTxt, 20);
            int audioHeight = std::max(60, 40 + (int)aNode.lines.size() * 18);
            aNode.bounds = wxRect2DDouble(audioX, y - (audioHeight / 2), 180, audioHeight);
            aNode.inPin = wxPoint2DDouble(aNode.bounds.m_x, aNode.bounds.m_y + audioHeight / 2);
            aNode.outPin = wxPoint2DDouble(aNode.bounds.m_x + aNode.bounds.m_width, aNode.bounds.m_y + audioHeight / 2);
            aNode.title = "Dabing (Audio)";
            aNode.headerColor = hasAudio ? wxColour(150, 50, 150) : wxColour(150, 50, 50);
            state.nodes.push_back(aNode);
            state.wires.push_back({ tNode.id, aNode.id, tNode.headerColor });

            state.wires.push_back({ aNode.id, endNode.id, aNode.headerColor });
        }
        state.nodes.push_back(endNode);
        state.isInitialized = true;
    }

    void SetState(GidGraphState* state, int id, const wxString& name, int flag, const std::vector<TxfEntry>& parts) {
        m_state = state;
        m_selectedAudio = "";
        m_selectedNodes.clear();
        m_mode = GidInteractMode::None;

        if (m_state && !m_state->isInitialized) {
            BuildInitialLayout(*m_state, id, name, flag, parts);
            AutoFit();
        }
        Refresh(false);
    }

    std::string GetSelectedAudio() const { return m_selectedAudio; }

private:
    void DrawWire(wxGraphicsContext* gc, double startX, double startY, double endX, double endY, const wxColour& color) {
        wxGraphicsPath path = gc->CreatePath();
        path.MoveToPoint(startX, startY);

        double dist = std::max(60.0, std::abs(endX - startX) * 0.5);
        path.AddCurveToPoint(startX + dist, startY, endX - dist, endY, endX, endY);

        gc->SetPen(wxPen(color, 3, wxPENSTYLE_SOLID));
        gc->StrokePath(path);
    }

    // Renders the 40px infinite background grid, Bezier wires, node cards, pins, and marquee selection box.
    void OnPaint(wxPaintEvent& event) {
        wxAutoBufferedPaintDC dc(this);
        wxSize size = GetClientSize();
        bool isDark = wxSystemSettings::GetAppearance().IsDark();

        dc.SetBrush(wxBrush(isDark ? wxColour(25, 25, 25) : wxColour(242, 244, 248)));
        dc.SetPen(*wxTRANSPARENT_PEN);
        dc.DrawRectangle(0, 0, size.GetWidth(), size.GetHeight());

        if (!m_state) {
            dc.SetTextForeground(isDark ? wxColour(150, 150, 150) : wxColour(100, 105, 115));
            wxString msg = L"Vyberte GID objekt ze seznamu vlevo.";
            wxSize textSize = dc.GetTextExtent(msg);
            dc.DrawText(msg, (size.GetWidth() - textSize.GetWidth()) / 2, (size.GetHeight() - textSize.GetHeight()) / 2);
            return;
        }

        wxGraphicsContext* rawGc = nullptr;
#ifdef __WXMSW__
#if wxUSE_GRAPHICS_DIRECT2D
        if (auto* d2d = wxGraphicsRenderer::GetDirect2DRenderer()) {
            rawGc = d2d->CreateContext(dc);
        }
#endif
#endif
        if (!rawGc) rawGc = wxGraphicsContext::Create(dc);
        std::unique_ptr<wxGraphicsContext> gc(rawGc);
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
        wxGraphicsPath gridPath = gc->CreatePath();
        for (int gx = startX_grid; gx < endX_grid; gx += 40) { gridPath.MoveToPoint(gx, startY_grid); gridPath.AddLineToPoint(gx, endY_grid); }
        for (int gy = startY_grid; gy < endY_grid; gy += 40) { gridPath.MoveToPoint(startX_grid, gy); gridPath.AddLineToPoint(endX_grid, gy); }
        gc->StrokePath(gridPath);

        for (const auto& w : m_state->wires) {
            wxPoint2DDouble pt1, pt2;
            for (auto& n : m_state->nodes) {
                if (n.id == w.fromNodeId) pt1 = n.outPin;
                if (n.id == w.toNodeId) pt2 = n.inPin;
            }
            DrawWire(gc.get(), pt1.m_x, pt1.m_y, pt2.m_x, pt2.m_y, w.color);
        }

        wxRect2DDouble liveMarquee;
        bool hasLiveMarquee = (m_mode == GidInteractMode::MarqueeSelection);
        if (hasLiveMarquee) {
            liveMarquee = wxRect2DDouble(
                std::min(m_marqueeStart.m_x, m_marqueeCurrent.m_x),
                std::min(m_marqueeStart.m_y, m_marqueeCurrent.m_y),
                std::abs(m_marqueeStart.m_x - m_marqueeCurrent.m_x),
                std::abs(m_marqueeStart.m_y - m_marqueeCurrent.m_y)
            );
        }

        for (size_t i = 0; i < m_state->nodes.size(); ++i) {
            auto& n = m_state->nodes[i];

            bool isSel = (std::find(m_selectedNodes.begin(), m_selectedNodes.end(), i) != m_selectedNodes.end())
                || (hasLiveMarquee && liveMarquee.Intersects(n.bounds));

            if (n.type == GidNodeType::Audio && m_selectedAudio == n.audioPath && !n.audioPath.empty()) {
                isSel = true;
            }

            if (isSel) {
                gc->SetBrush(wxBrush(wxColour(255, 200, 0, 50)));
                gc->SetPen(wxPen(wxColour(255, 200, 0), 3));
                gc->DrawRoundedRectangle(n.bounds.m_x - 3, n.bounds.m_y - 3, n.bounds.m_width + 6, n.bounds.m_height + 6, 10);
            }

            gc->SetBrush(wxBrush(isDark ? wxColour(0, 0, 0, 100) : wxColour(0, 0, 0, 35)));
            gc->SetPen(*wxTRANSPARENT_PEN);
            gc->DrawRoundedRectangle(n.bounds.m_x + 5, n.bounds.m_y + 5, n.bounds.m_width, n.bounds.m_height, 8);

            gc->SetBrush(wxBrush(isDark ? wxColour(40, 40, 40, 240) : wxColour(255, 255, 255, 245)));
            gc->SetPen(wxPen(isDark ? wxColour(100, 100, 100) : wxColour(180, 185, 195), 1));
            gc->DrawRoundedRectangle(n.bounds.m_x, n.bounds.m_y, n.bounds.m_width, n.bounds.m_height, 8);

            gc->SetBrush(wxBrush(n.headerColor));
            gc->SetPen(*wxTRANSPARENT_PEN);
            gc->DrawRoundedRectangle(n.bounds.m_x, n.bounds.m_y, n.bounds.m_width, 30, 8);
            gc->DrawRectangle(n.bounds.m_x, n.bounds.m_y + 15, n.bounds.m_width, 15);

            gc->SetFont(wxFont(10, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), wxColour(255, 255, 255));
            gc->DrawText(n.title, n.bounds.m_x + 10, n.bounds.m_y + 8);

            gc->SetFont(wxFont(9, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_NORMAL),
                isDark ? wxColour(200, 200, 200) : wxColour(40, 40, 45));
            double tY = n.bounds.m_y + 40;
            for (const auto& line : n.lines) {
                gc->DrawText(line, n.bounds.m_x + 10, tY);
                tY += 18;
            }

            if (n.type != GidNodeType::Init) {
                gc->SetBrush(wxBrush(wxColour(255, 255, 255)));
                gc->SetPen(wxPen(wxColour(0, 0, 0), 1));
                gc->DrawEllipse(n.inPin.m_x - 6, n.inPin.m_y - 6, 12, 12);
            }
            if (n.type != GidNodeType::End) {
                gc->SetBrush(wxBrush(wxColour(100, 200, 255)));
                gc->SetPen(wxPen(wxColour(0, 0, 0), 1));
                gc->DrawEllipse(n.outPin.m_x - 6, n.outPin.m_y - 6, 12, 12);
            }
        }

        if (m_mode == GidInteractMode::MarqueeSelection) {
            double mX = std::min(m_marqueeStart.m_x, m_marqueeCurrent.m_x);
            double mY = std::min(m_marqueeStart.m_y, m_marqueeCurrent.m_y);
            double mW = std::abs(m_marqueeStart.m_x - m_marqueeCurrent.m_x);
            double mH = std::abs(m_marqueeStart.m_y - m_marqueeCurrent.m_y);

            gc->SetBrush(wxBrush(wxColour(100, 200, 255, 50)));
            gc->SetPen(wxPen(wxColour(100, 200, 255), 1, wxPENSTYLE_SOLID));
            gc->DrawRectangle(mX, mY, mW, mH);
        }
    }

    void OnMouseWheel(wxMouseEvent& event) {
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
        Refresh(false);
    }

    void OnMouseMotion(wxMouseEvent& event) {
        if (!m_state) return;
        float worldX = (event.GetX() / m_zoom) - m_camX;
        float worldY = (event.GetY() / m_zoom) - m_camY;

        double dx = (worldX - ((float)m_lastMouseX / m_zoom - m_camX));
        double dy = (worldY - ((float)m_lastMouseY / m_zoom - m_camY));

        if (event.MiddleIsDown() || event.RightIsDown()) {
            m_camX += (float)(event.GetX() - m_lastMouseX) / m_zoom;
            m_camY += (float)(event.GetY() - m_lastMouseY) / m_zoom;
            Refresh(false);
        }
        else if (m_mode == GidInteractMode::DraggingNode) {
            if (dx != 0.0 || dy != 0.0) m_didDragMove = true;
            for (int nIdx : m_selectedNodes) {
                m_state->nodes[nIdx].bounds.m_x += dx;
                m_state->nodes[nIdx].bounds.m_y += dy;
                m_state->nodes[nIdx].inPin.m_x += dx;
                m_state->nodes[nIdx].inPin.m_y += dy;
                m_state->nodes[nIdx].outPin.m_x += dx;
                m_state->nodes[nIdx].outPin.m_y += dy;
            }
            Refresh(false);
        }
        else if (m_mode == GidInteractMode::MarqueeSelection) {
            m_marqueeCurrent = wxPoint2DDouble(worldX, worldY);
            Refresh(false);
        }

        m_lastMouseX = event.GetX();
        m_lastMouseY = event.GetY();
    }

    // Hit-tests nodes for selection/dragging (posting wxEVT_GID_AUDIO_SELECTED for Audio nodes) or starts marquee selection.
    void OnLeftDown(wxMouseEvent& event) {
        if (!m_state) return;
        SetFocus();

        float worldX = (event.GetX() / m_zoom) - m_camX;
        float worldY = (event.GetY() / m_zoom) - m_camY;
        wxPoint2DDouble clickPt(worldX, worldY);

        m_lastMouseX = event.GetX();
        m_lastMouseY = event.GetY();

        for (size_t i = 0; i < m_state->nodes.size(); i++) {
            if (m_state->nodes[i].bounds.Contains(clickPt)) {
                if (m_state->nodes[i].type == GidNodeType::Audio && !m_state->nodes[i].audioPath.empty()) {
                    m_selectedAudio = m_state->nodes[i].audioPath;
                    wxCommandEvent evt(wxEVT_GID_AUDIO_SELECTED);
                    wxPostEvent(this->GetParent()->GetParent(), evt);
                }

                if (std::find(m_selectedNodes.begin(), m_selectedNodes.end(), i) == m_selectedNodes.end()) {
                    if (!event.ShiftDown() && !event.ControlDown()) m_selectedNodes.clear();
                    m_selectedNodes.push_back((int)i);
                }

                m_dragStartPositions.clear();
                for (int nIdx : m_selectedNodes) {
                    m_dragStartPositions.push_back({ nIdx, wxPoint2DDouble(m_state->nodes[nIdx].bounds.m_x, m_state->nodes[nIdx].bounds.m_y) });
                }
                m_didDragMove = false;
                m_mode = GidInteractMode::DraggingNode;
                Refresh(false);
                return;
            }
        }

        if (!m_selectedAudio.empty()) {
            m_selectedAudio = "";
            wxCommandEvent evt(wxEVT_GID_AUDIO_SELECTED);
            wxPostEvent(this->GetParent()->GetParent(), evt);
        }

        if (!event.ShiftDown() && !event.ControlDown()) m_selectedNodes.clear();
        m_mode = GidInteractMode::MarqueeSelection;
        m_marqueeStart = clickPt;
        m_marqueeCurrent = clickPt;
        Refresh(false);
    }

    // Commits a completed multi-node drag to undo history, or finalizes a marquee selection.
    void OnLeftUp(wxMouseEvent& event) {
        if (!m_state) return;
        if (m_mode == GidInteractMode::DraggingNode && m_didDragMove && !m_dragStartPositions.empty()) {
            GidGraphState* targetState = m_state;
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
                Refresh(false);
                };

            GlobalHistory::GetInstance().AddCommand(std::make_shared<GidTypeChangeCommand>(
                "Posun uzlu GID",
                [applyPositions, oldPositions]() { applyPositions(oldPositions); },
                [applyPositions, newPositions]() { applyPositions(newPositions); }
            ));
        }
        else if (m_mode == GidInteractMode::MarqueeSelection) {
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
        m_mode = GidInteractMode::None;
        m_didDragMove = false;
        Refresh(false);
    }

    void OnKeyDown(wxKeyEvent& event) {
        if (!m_state) return;
        if (event.GetKeyCode() == 'F' || event.GetKeyCode() == 'f') {
            AutoFit();
        }
        event.Skip();
    }

    void OnSize(wxSizeEvent& event) {
        Refresh(false);
        event.Skip();
    }
};

// Builds the vertical split layout (virtual GID list on the left, interactive node graph on the right).
GidCanvas::GidCanvas(wxWindow* parent)
    : wxPanel(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxCLIP_CHILDREN)
{
    wxBoxSizer* sizer = new wxBoxSizer(wxVERTICAL);

    m_splitter = new wxSplitterWindow(this, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxSP_LIVE_UPDATE | wxCLIP_CHILDREN);
    m_splitter->SetMinimumPaneSize(220);

    m_list = new GidListCtrl(m_splitter, this);

    // Column 0 is kept hidden (width 0) so column 1 ("ID") can be center-aligned cleanly on Win32
    m_list->InsertColumn(0, "");
    m_list->InsertColumn(1, "ID", wxLIST_FORMAT_CENTER);
    m_list->InsertColumn(2, "Část", wxLIST_FORMAT_CENTER);
    m_list->InsertColumn(3, "Postava / Typ", wxLIST_FORMAT_CENTER);
    m_list->InsertColumn(4, "Extra", wxLIST_FORMAT_CENTER);

    m_nodeView = new GidNodeView(m_splitter, this);

    m_splitter->SplitVertically(m_list, m_nodeView, 380);

    sizer->Add(m_splitter, 1, wxEXPAND | wxALL, 0);
    SetSizer(sizer);

    Bind(wxEVT_SIZE, &GidCanvas::OnSize, this);
    m_splitter->Bind(wxEVT_SPLITTER_SASH_POS_CHANGED, [this](wxSplitterEvent& e) {
        wxSizeEvent dummy;
        OnSize(dummy);
        e.Skip();
        });

    m_list->Bind(wxEVT_LIST_ITEM_SELECTED, &GidCanvas::OnListItemSelected, this);
    m_list->Bind(wxEVT_LIST_ITEM_ACTIVATED, &GidCanvas::OnListActivated, this);

    Bind(wxEVT_CHAR_HOOK, &GidCanvas::OnCharHook, this);
}

GidCanvas::~GidCanvas() {}

void GidCanvas::ClearCanvas() {
    m_list->SetItemCount(0);
    m_nodeView->SetState(nullptr, -1, "", 0, {});
    m_entries.clear();
    m_txfEntries.clear();
    m_modifiedRows.clear();
    m_graphCache.clear();
    m_editMode = false;
    m_hasUnsavedChanges = false;
}

// Loads decoded GID/TXF scenes, overlays DB modifications, and populates the virtual list control.
void GidCanvas::LoadGidScene(const GidScene& gidScene, const TxfScene& txfScene, const std::string& filename, const std::vector<ProjectManager::DbGidRow>& dbMods) {
    ClearCanvas();
    m_entries = gidScene.entries;
    m_txfEntries = txfScene.entries;

    m_modifiedRows.assign(m_entries.size(), false);
    for (size_t i = 0; i < m_entries.size(); i++) {
        for (const auto& mod : dbMods) {
            if (m_entries[i].id == mod.id && m_entries[i].partIndex == mod.partIndex) {
                m_entries[i].type = mod.type;
                m_entries[i].flag = mod.flag;
                m_modifiedRows[i] = true;
                break;
            }
        }
    }

    if (m_entries.empty()) return;

    m_list->Freeze();
    m_list->SetItemCount(m_entries.size());
    wxSizeEvent dummy;
    OnSize(dummy);
    m_list->Thaw();
    m_list->Refresh();

    m_nodeView->SetState(nullptr, -1, "", 0, {});
}

bool GidCanvas::ToggleEditMode() {
    m_editMode = !m_editMode;

    if (m_list) {
        wxListItem col;
        col.SetMask(wxLIST_MASK_TEXT);
        col.SetText(m_editMode ? L"Postava / Typ (Edit)" : L"Postava / Typ");
        m_list->SetColumn(3, col);
        m_list->Refresh();
    }

    return true;
}

void GidCanvas::MarkSaved() {
    m_hasUnsavedChanges = false;
    if (m_list) {
        m_list->Refresh();
    }
}

// Updates a row's character/type ID, invalidates its cached node graph, and pushes an undo command.
void GidCanvas::SetEntryType(int row, int newType) {
    if (row < 0 || row >= (int)m_entries.size()) return;
    int oldType = m_entries[row].type;
    if (oldType == newType) return;

    bool wasModified = m_modifiedRows[row];
    int targetId = m_entries[row].id;

    auto undo = [this, row, oldType, wasModified, targetId]() {
        m_entries[row].type = oldType;
        m_modifiedRows[row] = wasModified;

        m_list->RefreshItem(row);
        m_nodeView->SetState(nullptr, -1, "", 0, {});
        m_graphCache.erase(targetId);
        m_hasUnsavedChanges = true;

        wxListEvent evt(wxEVT_LIST_ITEM_SELECTED, m_list->GetId());
        evt.SetIndex(row);
        wxPostEvent(m_list, evt);
        };

    auto execute = [this, row, newType, targetId]() {
        m_entries[row].type = newType;
        m_modifiedRows[row] = true;

        m_list->RefreshItem(row);
        m_nodeView->SetState(nullptr, -1, "", 0, {});
        m_graphCache.erase(targetId);
        m_hasUnsavedChanges = true;

        wxListEvent evt(wxEVT_LIST_ITEM_SELECTED, m_list->GetId());
        evt.SetIndex(row);
        wxPostEvent(m_list, evt);
        };

    std::string desc = wxString::Format("Změna postavy (ID %d): %d -> %d", targetId, oldType, newType).ToStdString();
    GlobalHistory::GetInstance().AddCommand(std::make_shared<GidTypeChangeCommand>(desc, undo, execute));
}

// Updates a row's flag value, invalidates its cached node graph, and pushes an undo command.
void GidCanvas::SetEntryFlag(int row, int newFlag) {
    if (row < 0 || row >= (int)m_entries.size()) return;
    int oldFlag = m_entries[row].flag;
    if (oldFlag == newFlag) return;

    bool wasModified = m_modifiedRows[row];
    int targetId = m_entries[row].id;

    auto undo = [this, row, oldFlag, wasModified, targetId]() {
        m_entries[row].flag = oldFlag;
        m_modifiedRows[row] = wasModified;

        m_list->RefreshItem(row);
        m_nodeView->SetState(nullptr, -1, "", 0, {});
        m_graphCache.erase(targetId);
        m_hasUnsavedChanges = true;

        wxListEvent evt(wxEVT_LIST_ITEM_SELECTED, m_list->GetId());
        evt.SetIndex(row);
        wxPostEvent(m_list, evt);
        };

    auto execute = [this, row, newFlag, targetId]() {
        m_entries[row].flag = newFlag;
        m_modifiedRows[row] = true;

        m_list->RefreshItem(row);
        m_nodeView->SetState(nullptr, -1, "", 0, {});
        m_graphCache.erase(targetId);
        m_hasUnsavedChanges = true;

        wxListEvent evt(wxEVT_LIST_ITEM_SELECTED, m_list->GetId());
        evt.SetIndex(row);
        wxPostEvent(m_list, evt);
        };

    std::string desc = wxString::Format("Změna příznaku (ID %d): %d -> %d", targetId, oldFlag, newFlag).ToStdString();
    GlobalHistory::GetInstance().AddCommand(std::make_shared<GidTypeChangeCommand>(desc, undo, execute));
}

// Displays the cached node graph for the selected GID ID (building it from m_txfEntries on first access).
void GidCanvas::OnListItemSelected(wxListEvent& event) {
    int row = event.GetIndex();
    if (row < 0 || row >= (int)m_entries.size()) { event.Skip(); return; }

    int targetId = m_entries[row].id;
    int type = m_entries[row].type;
    int flag = m_entries[row].flag;

    auto& cachedGraph = m_graphCache[targetId];
    if (!cachedGraph.isInitialized) {
        std::vector<TxfEntry> relatedParts;
        for (const auto& txt : m_txfEntries) {
            if (txt.id == targetId) relatedParts.push_back(txt);
        }
        m_nodeView->SetState(&cachedGraph, targetId, GetCharacterName(type), flag, relatedParts);
    }
    else {
        m_nodeView->SetState(&cachedGraph, targetId, GetCharacterName(type), flag, {});
    }

    event.Skip();
}

// Double-clicking the Character/Type column in Edit Mode opens a quick character picker dialog.
void GidCanvas::OnListActivated(wxListEvent& event) {
    if (!m_editMode) return;

    int row = event.GetIndex();
    if (row < 0 || row >= (int)m_entries.size()) return;

    wxPoint mousePos = m_list->ScreenToClient(wxGetMousePosition());
    int flags = 0;
    long column = -1;
    m_list->HitTest(mousePos, flags, &column);

    if (column != 3) {
        return;
    }

    int type = m_entries[row].type;

    wxArrayString choices;
    std::vector<int> typeIds;
    int preselectedIndex = 0;

    for (int i = 0; i <= 48; i++) {
        wxString name = GetCharacterName(i);
        if (!name.Contains("Neznámý")) {
            if (i == type) preselectedIndex = (int)choices.GetCount();
            choices.Add(name);
            typeIds.push_back(i);
        }
    }

    wxSingleChoiceDialog dlg(this, "Vyberte novou postavu pro tento uzel:", "Změna postavy", choices);
    dlg.SetSelection(preselectedIndex);

    wxWindow* btnOk = dlg.FindWindow(wxID_OK);
    if (btnOk) btnOk->SetLabel("Změnit");
    wxWindow* btnCancel = dlg.FindWindow(wxID_CANCEL);
    if (btnCancel) btnCancel->SetLabel("Zrušit");

    if (dlg.ShowModal() == wxID_OK) {
        int sel = dlg.GetSelection();
        SetEntryType(row, typeIds[sel]);
    }
}

int GidCanvas::GetSelectedRow() const {
    if (!m_list) return -1;
    return m_list->GetNextItem(-1, wxLIST_NEXT_ALL, wxLIST_STATE_SELECTED);
}

// Collects all voiced TXF parts for the selected GID ID (sorted by partIndex) as a pipe-delimited string.
std::string GidCanvas::GetSelectedAudioPath() const {
    if (!m_list) return "";

    int row = GetSelectedRow();
    if (row >= 0 && row < (int)m_entries.size()) {
        int targetId = m_entries[row].id;

        std::vector<TxfEntry> relatedParts;
        for (const auto& txf : m_txfEntries) {
            if (txf.id == targetId && !txf.audioPath.empty()) {
                relatedParts.push_back(txf);
            }
        }

        std::sort(relatedParts.begin(), relatedParts.end(), [](const TxfEntry& a, const TxfEntry& b) {
            return a.partIndex < b.partIndex;
            });

        std::string combinedAudio = "";
        for (const auto& part : relatedParts) {
            combinedAudio += part.audioPath + "|";
        }

        if (!combinedAudio.empty()) {
            combinedAudio.pop_back();
        }

        return combinedAudio;
    }
    return "";
}

// Proportionally sizes the virtual list columns to fill the left splitter pane cleanly.
void GidCanvas::OnSize(wxSizeEvent& event) {
    event.Skip();
    if (!m_list || m_list->GetColumnCount() != 5) return;

    int sashW = m_splitter ? m_splitter->GetSashPosition() : GetClientSize().GetWidth();
    int vscrollW = wxSystemSettings::GetMetric(wxSYS_VSCROLL_X);
    int clientW = m_list->GetClientSize().GetWidth();
    int availW = (clientW > 100 && clientW <= sashW) ? clientW : sashW;
    availW -= (vscrollW + 6);

    if (availW > 120) {
        if (m_list->GetColumnWidth(0) != 0) m_list->SetColumnWidth(0, 0);
        int idW = 55;
        int partW = 45;
        int extraW = 55;
        int nameW = std::max(100, availW - idW - partW - extraW);

        if (m_list->GetColumnWidth(1) != idW) m_list->SetColumnWidth(1, idW);
        if (m_list->GetColumnWidth(2) != partW) m_list->SetColumnWidth(2, partW);
        if (std::abs(m_list->GetColumnWidth(3) - nameW) > 2) m_list->SetColumnWidth(3, nameW);
        if (m_list->GetColumnWidth(4) != extraW) m_list->SetColumnWidth(4, extraW);
    }
}

// Appends a new GID entry (rejecting duplicate ID+partIndex pairs) and pushes an undoable insertion command.
bool GidCanvas::InjectNewEntry(int id, int partIndex, int type, int flag) {
    for (const auto& entry : m_entries) {
        if (entry.id == id && entry.partIndex == partIndex) {
            wxMessageBox(wxString::Format("Záznam s ID %d a Částí %d již existuje!", id, partIndex), "Duplikát", wxICON_WARNING);
            return false;
        }
    }

    GidEntry newGid;
    newGid.id = id;
    newGid.partIndex = partIndex;
    newGid.type = type;
    newGid.flag = flag;

    auto execute = [this, newGid]() {
        m_entries.push_back(newGid);
        m_modifiedRows.push_back(true);
        m_hasUnsavedChanges = true;

        m_list->SetItemCount(m_entries.size());
        m_graphCache.erase(newGid.id);

        int newRow = (int)m_entries.size() - 1;
        long old = -1;
        while ((old = m_list->GetNextItem(old, wxLIST_NEXT_ALL, wxLIST_STATE_SELECTED)) != -1) {
            m_list->SetItemState(old, 0, wxLIST_STATE_SELECTED);
        }
        m_list->SetItemState(newRow, wxLIST_STATE_SELECTED | wxLIST_STATE_FOCUSED, wxLIST_STATE_SELECTED | wxLIST_STATE_FOCUSED);
        m_list->EnsureVisible(newRow);

        wxListEvent evt(wxEVT_LIST_ITEM_SELECTED, m_list->GetId());
        evt.SetIndex(newRow);
        wxPostEvent(m_list, evt);
        };

    auto undo = [this, id, partIndex]() {
        for (size_t i = 0; i < m_entries.size(); i++) {
            if (m_entries[i].id == id && m_entries[i].partIndex == partIndex) {
                m_entries.erase(m_entries.begin() + i);
                m_modifiedRows.erase(m_modifiedRows.begin() + i);
                break;
            }
        }
        m_list->SetItemCount(m_entries.size());
        m_graphCache.erase(id);
        m_nodeView->SetState(nullptr, -1, "", 0, {});
        m_hasUnsavedChanges = true;
        m_list->Refresh();
        };

    std::string desc = wxString::Format("Vytvořen GID uzel ID %d (Část %d)", id, partIndex).ToStdString();
    GlobalHistory::GetInstance().AddCommand(std::make_shared<GidTypeChangeCommand>(desc, undo, execute));

    return true;
}

void GidCanvas::ExitEditModeAndClear() {
    if (m_editMode) ToggleEditMode();
}

// Handles Ctrl+N (Add Entry), Ctrl+S (exit Edit Mode and Save), and Space (play voiceover).
void GidCanvas::OnCharHook(wxKeyEvent& event) {
    int key = event.GetKeyCode();
    bool ctrl = event.ControlDown();

    if (ctrl && (key == 'N' || key == 'n')) {
        if (cb_AddString) cb_AddString();
        return;
    }
    if (ctrl && (key == 'S' || key == 's')) {
        ExitEditModeAndClear();
        if (cb_Save) cb_Save();
        return;
    }
    if (key == WXK_SPACE) {
        if (cb_PlaySound) cb_PlaySound();
        return;
    }

    event.Skip();
}
#include "CrsCanvas.h"
#include <wx/sizer.h>
#include <wx/dcbuffer.h>
#include <wx/graphics.h>

#ifdef __WXMSW__
#include <windows.h>
#include <commctrl.h>
#endif

// Virtual dark-mode list control for displaying CRS cursor entries with custom Win32 gridlines.
class CrsVirtualList : public wxListCtrl {
private:
    wxListItemAttr m_editedAttr;
    wxListItemAttr m_aniAttr;
    wxListItemAttr m_attrEven;
    wxListItemAttr m_attrOdd;
#ifdef __WXMSW__
    HPEN m_gridPen = nullptr;
#endif
public:
    std::vector<CrsEntry>* m_data = nullptr;

    CrsVirtualList(wxWindow* parent)
        : wxListCtrl(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize,
            wxLC_REPORT | wxLC_SINGLE_SEL | wxLC_VIRTUAL | wxBORDER_NONE)
    {
        SetDoubleBuffered(true);
#ifdef __WXMSW__
        // Disable default bright gridlines and tooltips; enable double-buffering and full-row selection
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

        m_attrEven.SetBackgroundColour(bgEven);
        m_attrEven.SetTextColour(fgText);

        m_attrOdd.SetBackgroundColour(bgOdd);
        m_attrOdd.SetTextColour(fgText);

        m_editedAttr.SetTextColour(isDark ? wxColour(100, 200, 255) : wxColour(0, 75, 130));
        m_editedAttr.SetBackgroundColour(isDark ? wxColour(20, 60, 80) : wxColour(205, 232, 255));

        m_aniAttr.SetBackgroundColour(isDark ? wxColour(60, 60, 120) : wxColour(224, 228, 252));
        m_aniAttr.SetTextColour(isDark ? *wxWHITE : wxColour(35, 40, 100));
    }

    virtual ~CrsVirtualList() {
#ifdef __WXMSW__
        if (m_gridPen) ::DeleteObject(m_gridPen);
#endif
    }

    // Supplies virtual cell text for the 4 columns: ID, GFX frame, ANI path, and RES archive.
    wxString OnGetItemText(long item, long column) const override {
        if (!m_data || item < 0 || item >= (long)m_data->size()) return "";
        const auto& e = (*m_data)[item];

        switch (column) {
        case 0: return wxString::Format("%d", e.id);
        case 1: return e.frameIndex == -1 ? wxString("Animace") : wxString::Format("Frame %d", e.frameIndex);
        case 2: return e.aniPath.empty() ? wxString("Statický") : wxString(e.aniPath);
        case 3: return e.resPath.empty() ? wxString("---") : wxString(e.resPath);
        default: return "";
        }
    }

    // Highlights edited rows in cyan, animated cursors in indigo, and static rows with alternating stripes.
    wxListItemAttr* OnGetItemAttr(long item) const override {
        if (!m_data || item < 0 || item >= (long)m_data->size()) return nullptr;
        if ((*m_data)[item].isEdited) return const_cast<wxListItemAttr*>(&m_editedAttr);
        if ((*m_data)[item].frameIndex == -1) return const_cast<wxListItemAttr*>(&m_aniAttr);
        return (item & 1) ? const_cast<wxListItemAttr*>(&m_attrOdd) : const_cast<wxListItemAttr*>(&m_attrEven);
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
                    for (int c = 0; c < colCount; ++c) {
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

// Builds the vertical split layout (cursor table on the left, zoomable preview pane on the right).
CrsCanvas::CrsCanvas(wxWindow* parent) : wxPanel(parent, wxID_ANY), m_timer(this) {
    wxBoxSizer* sizer = new wxBoxSizer(wxVERTICAL);

    m_splitter = new wxSplitterWindow(this, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxSP_LIVE_UPDATE);
    m_splitter->SetMinimumPaneSize(200);

    m_list = new CrsVirtualList(m_splitter);
    m_list->InsertColumn(0, "Kurzor ID");
    m_list->InsertColumn(1, "Snímek (GFX)");
    m_list->InsertColumn(2, "Animace (.ani)");
    m_list->InsertColumn(3, "Zdroj (.res)");

    m_previewPanel = new wxPanel(m_splitter, wxID_ANY);
    m_previewPanel->SetBackgroundStyle(wxBG_STYLE_PAINT);
    m_previewPanel->SetDoubleBuffered(true);

    m_splitter->SplitVertically(m_list, m_previewPanel, 500);
    sizer->Add(m_splitter, 1, wxEXPAND | wxALL, 0);
    SetSizer(sizer);

    Bind(wxEVT_SIZE, &CrsCanvas::OnSize, this);

    m_splitter->Bind(wxEVT_SPLITTER_SASH_POS_CHANGED, [this](wxSplitterEvent& e) {
        wxSizeEvent dummy;
        OnSize(dummy);
        e.Skip();
        });

    m_list->Bind(wxEVT_LIST_ITEM_SELECTED, &CrsCanvas::OnListItemSelected, this);
    Bind(wxEVT_TIMER, &CrsCanvas::OnTimer, this);

    m_list->Bind(wxEVT_SIZE, [this](wxSizeEvent& e) { OnSize(e); e.Skip(); });

    m_previewPanel->Bind(wxEVT_PAINT, &CrsCanvas::OnPreviewPaint, this);
    m_previewPanel->Bind(wxEVT_MOUSEWHEEL, &CrsCanvas::OnPreviewMouseWheel, this);
    m_previewPanel->Bind(wxEVT_MOTION, &CrsCanvas::OnPreviewMouseDrag, this);
    m_previewPanel->Bind(wxEVT_LEFT_DOWN, &CrsCanvas::OnPreviewLeftDown, this);
}

CrsCanvas::~CrsCanvas() {}

// Stops playback, clears the virtual list data pointer (preventing ghost rows), and resets camera state.
void CrsCanvas::ClearCanvas() {
    StopAnimation();

    if (m_list) {
        ((CrsVirtualList*)m_list)->m_data = nullptr;
        m_list->SetItemCount(0);
        m_list->Refresh();
    }

    m_scene = CrsScene();
    m_gfxBitmaps.clear();
    m_selectedRow = -1;

    m_zoom = 1.0f;
    m_camX = 0.0f;
    m_camY = 0.0f;

    m_previewPanel->Refresh();
}

// Loads the decoded CRS scene, caches static GFX bitmaps, and binds the virtual list to the cursor vector.
void CrsCanvas::LoadCrsScene(const CrsScene& scene, const std::vector<wxImage>& gfxFrames) {
    ClearCanvas();
    m_scene = scene;

    for (const auto& img : gfxFrames) {
        m_gfxBitmaps.push_back(wxBitmap(img));
    }

    if (!m_scene.cursors.empty()) {
        m_list->Freeze();
        ((CrsVirtualList*)m_list)->m_data = &m_scene.cursors;
        m_list->SetItemCount(m_scene.cursors.size());
        wxSizeEvent dummy;
        OnSize(dummy);
        m_list->Thaw();
        m_list->Refresh();
    }
}

// Updates a cursor entry in-place and re-triggers selection handling if that row is currently active.
void CrsCanvas::UpdateEntry(int index, const CrsEntry& newEntry) {
    if (index >= 0 && index < m_scene.cursors.size()) {
        m_scene.cursors[index] = newEntry;
        m_list->RefreshItem(index);

        if (m_selectedRow == index) {
            wxListEvent dummyEvent;
            dummyEvent.SetIndex(index);
            OnListItemSelected(dummyEvent);
        }
    }
}

void CrsCanvas::StopAnimation() {
    m_timer.Stop();
    m_aniSeq = AniSequence();
    m_aniFrames.clear();
    m_aniStep = 0;
}

// Caches decoded animation frames and starts one-shot playback using each step's CHNK 7 duration.
void CrsCanvas::PlayPreviewAnimation(const AniSequence& seq, const std::vector<wxImage>& rawFrames) {
    StopAnimation();
    m_aniSeq = seq;
    for (const auto& img : rawFrames) m_aniFrames.push_back(wxBitmap(img));

    if (!m_aniSeq.frames.empty()) {
        int dur = m_aniSeq.frames[0].durationMs;
        m_timer.Start(dur > 0 ? dur : 100, wxTIMER_ONE_SHOT);
    }
    m_previewPanel->Refresh();
}

// Advances the animated cursor preview by one step and schedules the next tick.
void CrsCanvas::OnTimer(wxTimerEvent& event) {
    if (m_aniSeq.frames.empty()) return;
    m_aniStep = (m_aniStep + 1) % m_aniSeq.frames.size();

    int dur = m_aniSeq.frames[m_aniStep].durationMs;
    m_timer.Start(dur > 0 ? dur : 100, wxTIMER_ONE_SHOT);
    m_previewPanel->Refresh();
}

void CrsCanvas::OnListItemSelected(wxListEvent& event) {
    m_selectedRow = event.GetIndex();

    m_zoom = 1.0f;
    m_camX = 0.0f;
    m_camY = 0.0f;

    m_previewPanel->Refresh();
    event.Skip();
}

// Zooms the cursor preview in/out while keeping the camera locked to the center origin.
void CrsCanvas::OnPreviewMouseWheel(wxMouseEvent& event) {
    if (event.GetWheelRotation() > 0) m_zoom *= 1.1f;
    else m_zoom *= 0.9f;

    if (m_zoom < 0.1f) m_zoom = 0.1f;
    if (m_zoom > 15.0f) m_zoom = 15.0f;

    m_camX = 0.0f;
    m_camY = 0.0f;

    m_previewPanel->Refresh();
}

void CrsCanvas::OnPreviewMouseDrag(wxMouseEvent& event) {}

// Renders the centered crosshair axes and either the selected static GFX frame or active ANI frame.
void CrsCanvas::OnPreviewPaint(wxPaintEvent& event) {
    wxAutoBufferedPaintDC dc(m_previewPanel);
    wxSize size = m_previewPanel->GetClientSize();

    bool isDark = wxSystemSettings::GetAppearance().IsDark();
    dc.SetBackground(wxBrush(isDark ? wxColour(25, 25, 25) : wxColour(242, 244, 248)));
    dc.Clear();

    wxGraphicsContext* gc = wxGraphicsContext::Create(dc);
    if (!gc) return;

    float cx = size.GetWidth() / 2.0f;
    float cy = size.GetHeight() / 2.0f;

    gc->Translate(cx, cy);
    gc->Scale(m_zoom, m_zoom);
    gc->Translate(m_camX, m_camY);

    // Dotted origin crosshair
    gc->SetPen(wxPen(isDark ? wxColour(50, 50, 50) : wxColour(180, 185, 195), 1.0f / m_zoom, wxPENSTYLE_DOT));
    float ext = 2000.0f / m_zoom;
    gc->StrokeLine(0, -ext, 0, ext);
    gc->StrokeLine(-ext, 0, ext, 0);

    if (m_selectedRow >= 0 && m_selectedRow < m_scene.cursors.size()) {
        const auto& c = m_scene.cursors[m_selectedRow];

        if (c.frameIndex >= 0 && c.frameIndex < m_gfxBitmaps.size()) {
            wxBitmap& bmp = m_gfxBitmaps[c.frameIndex];
            gc->DrawBitmap(bmp, -bmp.GetWidth() / 2.0f, -bmp.GetHeight() / 2.0f, bmp.GetWidth(), bmp.GetHeight());
        }
        else if (c.frameIndex == -1) {
            if (!m_aniFrames.empty() && m_aniStep < m_aniSeq.frames.size()) {
                const auto& frameDef = m_aniSeq.frames[m_aniStep];
                if (frameDef.frameIndex >= 0 && frameDef.frameIndex < m_aniFrames.size()) {
                    wxBitmap& bmp = m_aniFrames[frameDef.frameIndex];
                    if (bmp.IsOk()) {
                        gc->DrawBitmap(bmp, -bmp.GetWidth() / 2.0f + frameDef.x, -bmp.GetHeight() / 2.0f + frameDef.y, bmp.GetWidth(), bmp.GetHeight());
                    }
                }
            }
            else {
                gc->SetTransform(gc->CreateMatrix());
                gc->SetFont(wxFont(10, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), wxColour(100, 150, 255));
                wxString text = "Načítání Animace: " + c.aniPath;
                double tw, th;
                gc->GetTextExtent(text, &tw, &th);
                gc->DrawText(text, cx - tw / 2.0f, cy - th / 2.0f);
            }
        }
    }
    delete gc;
}

// Proportionally resizes the 4 virtual list columns to fill the left splitter pane without horizontal scrollbars.
void CrsCanvas::OnSize(wxSizeEvent& event) {
    event.Skip();
    if (!m_list || m_list->GetColumnCount() != 4) return;

    int sashW = m_splitter ? m_splitter->GetSashPosition() : GetClientSize().GetWidth();
    int vscrollW = wxSystemSettings::GetMetric(wxSYS_VSCROLL_X);
    int availW = m_list->GetClientSize().GetWidth();
    if (availW <= 100 || availW > sashW) {
        availW = sashW - vscrollW - 4;
    }

    if (availW > 200) {
        int col0 = 80;
        int col1 = 100;
        int remaining = std::max(100, availW - col0 - col1);
        int col2 = remaining / 2;
        int col3 = remaining - col2;
        if (m_list->GetColumnWidth(0) != col0) m_list->SetColumnWidth(0, col0);
        if (m_list->GetColumnWidth(1) != col1) m_list->SetColumnWidth(1, col1);
        if (std::abs(m_list->GetColumnWidth(2) - col2) > 2 || std::abs(m_list->GetColumnWidth(3) - col3) > 2) {
            m_list->SetColumnWidth(2, col2);
            m_list->SetColumnWidth(3, col3);
        }
    }
}

// Clicking the preview pane pauses or resumes an active animated cursor.
void CrsCanvas::OnPreviewLeftDown(wxMouseEvent& event) {
    if (m_timer.IsRunning()) {
        m_timer.Stop();
    }
    else if (!m_aniSeq.frames.empty()) {
        int dur = m_aniSeq.frames[m_aniStep].durationMs;
        m_timer.Start(dur > 0 ? dur : 100, wxTIMER_ONE_SHOT);
    }
    event.Skip();
}

// Selects and scrolls to the row matching the given cursor ID, posting a selection event to refresh the preview.
void CrsCanvas::SetSelectedItemId(int id) {
    for (int i = 0; i < m_list->GetItemCount(); i++) {
        if (m_scene.cursors[i].id == id) {
            m_list->SetItemState(i, wxLIST_STATE_SELECTED | wxLIST_STATE_FOCUSED, wxLIST_STATE_SELECTED | wxLIST_STATE_FOCUSED);
            m_list->EnsureVisible(i);

            wxListEvent evt(wxEVT_LIST_ITEM_SELECTED, m_list->GetId());
            evt.SetIndex(i);
            wxPostEvent(m_list, evt);
            return;
        }
    }
}
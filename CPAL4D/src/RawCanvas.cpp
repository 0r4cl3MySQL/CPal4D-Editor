#include "RawCanvas.h"
#include <wx/dcbuffer.h>
#include <algorithm>

RawCanvas::RawCanvas(wxWindow* parent)
    : wxScrolledWindow(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize,
        wxVSCROLL | wxHSCROLL | wxALWAYS_SHOW_SB | wxFULL_REPAINT_ON_RESIZE)
{
    SetBackgroundStyle(wxBG_STYLE_PAINT);
    SetScrollRate(16, 22);
    EnableScrolling(false, false); // Disable pixel-blitting so the sticky header never smears
    Bind(wxEVT_PAINT, &RawCanvas::OnPaint, this);
    Bind(wxEVT_LEFT_DOWN, &RawCanvas::OnLeftDown, this);
    Bind(wxEVT_RIGHT_DOWN, &RawCanvas::OnRightDown, this);
    Bind(wxEVT_SIZE, &RawCanvas::OnSize, this);
}

void RawCanvas::SetDocument(RawDocument&& doc) {
    m_doc = std::move(doc);
    m_selectedField = -1;
    RebuildVisibleLists();
    UpdateVirtualSize();
    Scroll(0, 0);
    Refresh(false);
}

void RawCanvas::RebuildVisibleLists() {
    m_visibleFieldIndices.clear();
    for (int i = 0; i < static_cast<int>(m_doc.fields.size()); ++i) {
        if (m_hidePadding && m_doc.fields[i].isPadding) continue;
        m_visibleFieldIndices.push_back(i);
    }

    m_visibleByteOffsets.clear();
    m_visibleByteOffsets.reserve(m_doc.bytes.size());
    for (size_t b = 0; b < m_doc.bytes.size(); ++b) {
        int fi = (b < m_doc.byteToField.size()) ? m_doc.byteToField[b] : -1;
        if (m_hidePadding && fi >= 0 && m_doc.fields[fi].isPadding) continue;
        m_visibleByteOffsets.push_back(b);
    }
}

void RawCanvas::UpdateVirtualSize() {
    int stickyH = GetStickyHeaderHeight();
    if (!m_isHexMode) {
        int totalH = stickyH + static_cast<int>(m_visibleFieldIndices.size()) * ROW_H;

        size_t maxChars = 60;
        for (int fi : m_visibleFieldIndices) {
            const auto& f = m_doc.fields[fi];
            size_t chars = m_showTranslated
                ? f.decodedValue.size()
                : (std::min<size_t>(f.length, 256) * 3 + (f.length > 256 ? 16 : 0));
            if (chars > maxChars) maxChars = chars;
        }
        int totalW = std::min(12000, 450 + static_cast<int>(maxChars * 8));
        SetVirtualSize(totalW, totalH);
    }
    else {
        int rows = static_cast<int>((m_visibleByteOffsets.size() + 15) / 16);
        int totalH = stickyH + rows * HEX_ROW_H;
        int totalW = m_showTranslated ? 760 : 575;
        SetVirtualSize(totalW, totalH);
    }
}

void RawCanvas::SelectField(int fieldIndex, bool scrollTo) {
    m_selectedField = fieldIndex;
    if (scrollTo && fieldIndex >= 0 && fieldIndex < static_cast<int>(m_doc.fields.size())) {
        if (!m_isHexMode) {
            auto it = std::find(m_visibleFieldIndices.begin(), m_visibleFieldIndices.end(), fieldIndex);
            if (it != m_visibleFieldIndices.end()) {
                int row = static_cast<int>(it - m_visibleFieldIndices.begin());
                int y = row * ROW_H;
                Scroll(-1, std::max(0, (y - ROW_H) / 22));
            }
        }
        else {
            size_t targetOff = m_doc.fields[fieldIndex].offset;
            auto it = std::lower_bound(m_visibleByteOffsets.begin(), m_visibleByteOffsets.end(), targetOff);
            if (it != m_visibleByteOffsets.end()) {
                int row = static_cast<int>(it - m_visibleByteOffsets.begin()) / 16;
                int y = row * HEX_ROW_H;
                Scroll(-1, std::max(0, (y - HEX_ROW_H) / 22));
            }
        }
    }
    Refresh(false);
}

void RawCanvas::OnSize(wxSizeEvent& event) {
    UpdateVirtualSize();
    Refresh(false);
    event.Skip();
}

void RawCanvas::OnRightDown(wxMouseEvent& event) {
    this->SetFocus();
    if (m_selectedField != -1) {
        m_selectedField = -1;
        Refresh(false);
        if (cb_OnFieldSelected) cb_OnFieldSelected(-1);
    }
}

void RawCanvas::OnLeftDown(wxMouseEvent& event) {
    this->SetFocus();
    wxPoint screenPt = event.GetPosition();
    wxSize client = GetClientSize();
    int stickyH = GetStickyHeaderHeight();

    // 1. Click on pinned top composition bar (screen coordinates)
    if (m_showOffsetBar && screenPt.y >= 8 && screenPt.y <= 8 + BAR_H && !m_visibleByteOffsets.empty()) {
        int barX = 12, barW = std::max(200, client.GetWidth() - 24);
        if (screenPt.x >= barX && screenPt.x <= barX + barW) {
            double ratio = static_cast<double>(screenPt.x - barX) / static_cast<double>(barW);
            size_t visIdx = std::min(m_visibleByteOffsets.size() - 1,
                static_cast<size_t>(ratio * m_visibleByteOffsets.size()));
            size_t byteOff = m_visibleByteOffsets[visIdx];
            int fi = m_doc.byteToField[byteOff];
            if (fi >= 0) {
                SelectField(fi, true);
                if (cb_OnFieldSelected) cb_OnFieldSelected(fi);
            }
            return;
        }
    }

    if (screenPt.y < stickyH) return;

    // 2. Click inside scrollable data rows
    wxPoint pt = CalcUnscrolledPosition(screenPt);
    int localY = pt.y - stickyH;
    if (localY < 0) return;

    if (!m_isHexMode) {
        int row = localY / ROW_H;
        if (row >= 0 && row < static_cast<int>(m_visibleFieldIndices.size())) {
            int fi = m_visibleFieldIndices[row];
            m_selectedField = fi;
            Refresh(false);
            if (cb_OnFieldSelected) cb_OnFieldSelected(fi);
        }
    }
    else {
        int row = localY / HEX_ROW_H;
        int col = (pt.x - 95) / 28;
        if (col >= 8) col = (pt.x - 107) / 28;
        if (row >= 0 && col >= 0 && col < 16) {
            size_t visIdx = static_cast<size_t>(row) * 16 + static_cast<size_t>(col);
            if (visIdx < m_visibleByteOffsets.size()) {
                size_t byteOff = m_visibleByteOffsets[visIdx];
                int fi = m_doc.byteToField[byteOff];
                if (fi >= 0) {
                    m_selectedField = fi;
                    Refresh(false);
                    if (cb_OnFieldSelected) cb_OnFieldSelected(fi);
                }
            }
        }
    }
}

void RawCanvas::OnPaint(wxPaintEvent&) {
    wxAutoBufferedPaintDC dc(this);
    wxSize client = GetClientSize();
    int stickyH = GetStickyHeaderHeight();

    dc.SetBrush(wxBrush(wxColour(26, 26, 30)));
    dc.SetPen(*wxTRANSPARENT_PEN);
    dc.DrawRectangle(0, 0, client.GetWidth(), client.GetHeight());

    if (m_doc.bytes.empty()) {
        dc.SetTextForeground(wxColour(150, 150, 155));
        dc.DrawText(L"Žádný soubor není načten v RAW prohlížeči.", 20, 20);
        return;
    }

    int viewStartX = 0, viewStartY = 0, ppuX = 1, ppuY = 1;
    GetViewStart(&viewStartX, &viewStartY);
    GetScrollPixelsPerUnit(&ppuX, &ppuY);
    int scrollY = viewStartY * ppuY;
    int vx = 0, vy = 0;
    GetVirtualSize(&vx, &vy);
    int w = std::max(client.GetWidth(), vx);

    // 1. Scrollable content (virtualized to visible rows only)
    DoPrepareDC(dc);

    wxFont monoFont(9, wxFONTFAMILY_TELETYPE, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_NORMAL);
    dc.SetFont(monoFont);

    if (!m_isHexMode) {
        size_t totalRows = m_visibleFieldIndices.size();
        size_t firstRow = (scrollY > 0) ? static_cast<size_t>(scrollY / ROW_H) : 0;
        size_t lastRow = std::min(totalRows, static_cast<size_t>((scrollY + client.GetHeight()) / ROW_H) + 2);

        for (size_t r = firstRow; r < lastRow; ++r) {
            int fi = m_visibleFieldIndices[r];
            const auto& f = m_doc.fields[fi];
            int ry = stickyH + static_cast<int>(r) * ROW_H;

            bool isSel = (fi == m_selectedField);
            wxColour rowBg = isSel ? wxColour(55, 70, 95) : ((r % 2 == 0) ? wxColour(32, 32, 37) : wxColour(38, 38, 44));
            dc.SetBrush(wxBrush(rowBg));
            dc.SetPen(isSel ? wxPen(wxColour(255, 215, 60), 1) : *wxTRANSPARENT_PEN);
            dc.DrawRectangle(10, ry, w - 20, ROW_H - 2);

            if (m_showColors) {
                dc.SetBrush(wxBrush(f.color));
                dc.SetPen(*wxTRANSPARENT_PEN);
                dc.DrawRectangle(12, ry + 3, 6, ROW_H - 8);
            }

            dc.SetTextForeground(wxColour(150, 185, 220));
            dc.DrawText(wxString::Format("0x%04zX", f.offset), 24, ry + 5);

            dc.SetTextForeground(wxColour(160, 160, 165));
            dc.DrawText(wxString::Format("%4zuB", f.length), 88, ry + 5);

            dc.SetTextForeground(wxColour(220, 185, 110));
            dc.DrawText(f.dataType, 145, ry + 5);

            dc.SetTextForeground(wxColour(235, 235, 240));
            dc.DrawText(f.name, 225, ry + 5);

            if (m_showTranslated) {
                dc.SetTextForeground(f.isPadding ? wxColour(120, 120, 125) : wxColour(130, 230, 150));
                dc.DrawText(wxString::FromUTF8(f.decodedValue), 430, ry + 5);
            }
            else {
                wxString hexStr;
                size_t cnt = std::min<size_t>(256, f.length);
                for (size_t k = 0; k < cnt && f.offset + k < m_doc.bytes.size(); ++k) {
                    hexStr += wxString::Format("%02X ", m_doc.bytes[f.offset + k]);
                }
                if (f.length > 256) {
                    hexStr += wxString::Format("... (+%zu B)", f.length - 256);
                }
                dc.SetTextForeground(wxColour(190, 190, 200));
                dc.DrawText(hexStr, 430, ry + 5);
            }
        }
    }
    else {
        size_t totalVis = m_visibleByteOffsets.size();
        int totalRows = static_cast<int>((totalVis + 15) / 16);
        int firstRow = std::max(0, scrollY / HEX_ROW_H);
        int lastRow = std::min(totalRows, ((scrollY + client.GetHeight()) / HEX_ROW_H) + 2);

        for (int r = firstRow; r < lastRow; ++r) {
            int ry = stickyH + r * HEX_ROW_H;
            size_t baseOff = m_visibleByteOffsets[static_cast<size_t>(r) * 16];

            dc.SetTextForeground(wxColour(130, 160, 195));
            dc.DrawText(wxString::Format("0x%06zX", baseOff), 12, ry + 3);

            wxString asciiRow;
            for (int c = 0; c < 16; ++c) {
                size_t vi = static_cast<size_t>(r) * 16 + static_cast<size_t>(c);
                if (vi >= totalVis) break;

                size_t bo = m_visibleByteOffsets[vi];
                uint8_t val = m_doc.bytes[bo];
                int fi = m_doc.byteToField[bo];

                int bx = 95 + c * 28 + (c >= 8 ? 12 : 0);
                if (fi >= 0) {
                    bool isSel = (fi == m_selectedField);
                    if (isSel) {
                        dc.SetBrush(wxBrush(wxColour(255, 210, 50)));
                        dc.SetPen(*wxTRANSPARENT_PEN);
                        dc.DrawRectangle(bx - 2, ry + 1, 24, HEX_ROW_H - 3);
                        dc.SetTextForeground(*wxBLACK);
                    }
                    else if (m_showColors) {
                        const wxColour& fc = m_doc.fields[fi].color;
                        dc.SetBrush(wxBrush(wxColour(fc.Red() / 3, fc.Green() / 3, fc.Blue() / 3)));
                        dc.SetPen(*wxTRANSPARENT_PEN);
                        dc.DrawRectangle(bx - 2, ry + 1, 24, HEX_ROW_H - 3);
                        dc.SetTextForeground(m_doc.fields[fi].isPadding ? wxColour(110, 110, 115) : wxColour(235, 235, 240));
                    }
                    else {
                        dc.SetTextForeground(wxColour(210, 210, 215));
                    }
                }
                else {
                    dc.SetTextForeground(wxColour(180, 180, 185));
                }

                dc.DrawText(wxString::Format("%02X", val), bx, ry + 3);
                asciiRow += (val >= 32 && val <= 126) ? static_cast<char>(val) : '.';
            }

            if (m_showTranslated) {
                dc.SetTextForeground(wxColour(150, 220, 165));
                dc.DrawText(asciiRow, 575, ry + 3);
            }
        }
    }

    // 2. Pinned sticky header + file composition offset bar
    dc.SetDeviceOrigin(0, 0);
    dc.SetBrush(wxBrush(wxColour(26, 26, 30)));
    dc.SetPen(*wxTRANSPARENT_PEN);
    dc.DrawRectangle(0, 0, client.GetWidth(), stickyH);
    dc.SetPen(wxPen(wxColour(55, 55, 64), 1));
    dc.DrawLine(0, stickyH - 1, client.GetWidth(), stickyH - 1);

    int y = 8;
    if (m_showOffsetBar && !m_visibleByteOffsets.empty()) {
        int barX = 12, barW = std::max(200, client.GetWidth() - 24);
        dc.SetBrush(wxBrush(wxColour(40, 40, 46)));
        dc.SetPen(wxPen(wxColour(70, 70, 78), 1));
        dc.DrawRectangle(barX, y, barW, BAR_H);

        double totalVis = static_cast<double>(m_visibleByteOffsets.size());
        size_t visCursor = 0;
        int selX1 = -1, selX2 = -1;

        for (int fi : m_visibleFieldIndices) {
            const auto& f = m_doc.fields[fi];
            int x1 = barX + static_cast<int>((visCursor / totalVis) * barW);
            visCursor += f.length;
            int x2 = barX + static_cast<int>((visCursor / totalVis) * barW);
            int bw = std::max(1, x2 - x1);

            wxColour c = m_showColors ? f.color : wxColour(95, 95, 105);
            if (fi == m_selectedField) {
                c = wxColour(255, 220, 60);
                selX1 = x1;
                selX2 = x1 + bw;
            }
            dc.SetBrush(wxBrush(c));
            dc.SetPen(*wxTRANSPARENT_PEN);
            dc.DrawRectangle(x1, y + 1, bw, BAR_H - 2);
        }

        if (selX1 >= 0) {
            dc.SetBrush(*wxTRANSPARENT_BRUSH);
            dc.SetPen(wxPen(*wxWHITE, 2));
            dc.DrawRectangle(selX1, y, std::max(3, selX2 - selX1), BAR_H);

            int midX = (selX1 + selX2) / 2;
            wxPoint tri[3] = { wxPoint(midX - 5, y - 6), wxPoint(midX + 5, y - 6), wxPoint(midX, y + 1) };
            dc.SetBrush(wxBrush(wxColour(255, 220, 60)));
            dc.SetPen(*wxTRANSPARENT_PEN);
            dc.DrawPolygon(3, tri);
        }
        y += BAR_H + 12;
    }

    dc.SetFont(wxFont(9, wxFONTFAMILY_TELETYPE, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD));
    dc.SetTextForeground(wxColour(210, 210, 215));
    dc.DrawText(wxString::Format(L"%s  |  %s  |  %zu/%zu bytů  |  %zu sekcí",
        m_doc.fileName, m_doc.formatName, m_visibleByteOffsets.size(), m_doc.bytes.size(), m_visibleFieldIndices.size()), 12, y);
}
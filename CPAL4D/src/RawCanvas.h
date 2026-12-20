#pragma once

#include "RawBinaryModel.h"
#include <wx/scrolwin.h>
#include <functional>

/// Scrollable binary inspector supporting Visual Block View, Hex + ASCII View, padding filtering, and a color-coded offset bar.
class RawCanvas : public wxScrolledWindow {
private:
    RawDocument m_doc;
    int m_selectedField = -1;

    bool m_isHexMode = false;       // false = Visual Block View, true = Hex + ASCII View
    bool m_showColors = true;       // wxID_RAWCOLORVIEW
    bool m_hidePadding = false;     // wxID_RAWPADDING
    bool m_showTranslated = true;   // wxID_RAWTRANSLATEDVIEW
    bool m_showOffsetBar = true;    // wxID_RAWOFFSETVIEW

    std::vector<int> m_visibleFieldIndices;
    std::vector<size_t> m_visibleByteOffsets;

    static constexpr int BAR_H = 32;
    static constexpr int ROW_H = 26;
    static constexpr int HEX_ROW_H = 22;

    int GetStickyHeaderHeight() const { return (m_showOffsetBar ? BAR_H + 12 : 8) + 28; }
    void RebuildVisibleLists();
    void UpdateVirtualSize();
    void OnPaint(wxPaintEvent& event);
    void OnLeftDown(wxMouseEvent& event);
    void OnRightDown(wxMouseEvent& event);
    void OnSize(wxSizeEvent& event);

public:
    RawCanvas(wxWindow* parent);

    void SetDocument(RawDocument&& doc);
    const RawDocument& GetDocument() const { return m_doc; }

    void SelectField(int fieldIndex, bool scrollTo = true);
    int GetSelectedField() const { return m_selectedField; }

    void SetHexMode(bool hex) { m_isHexMode = hex; UpdateVirtualSize(); Refresh(false); }
    bool IsHexMode() const { return m_isHexMode; }

    void ToggleColors() { m_showColors = !m_showColors; Refresh(false); }
    void ToggleHidePadding() { m_hidePadding = !m_hidePadding; RebuildVisibleLists(); UpdateVirtualSize(); Refresh(false); }
    void ToggleTranslated() { m_showTranslated = !m_showTranslated; UpdateVirtualSize(); Refresh(false); }
    void ToggleOffsetBar() { m_showOffsetBar = !m_showOffsetBar; UpdateVirtualSize(); Refresh(false); }

    bool GetShowColors() const { return m_showColors; }
    bool GetHidePadding() const { return m_hidePadding; }
    bool GetShowTranslated() const { return m_showTranslated; }
    bool GetShowOffsetBar() const { return m_showOffsetBar; }

    std::function<void(int fieldIndex)> cb_OnFieldSelected;
};
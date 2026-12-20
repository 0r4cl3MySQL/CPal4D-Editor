#pragma once

#include <wx/wx.h>
#include <wx/listctrl.h>
#include <wx/splitter.h>
#include <vector>
#include "CrsDecoder.h"
#include "AniDecoder.h"

/// Split-view panel for inspecting .crs cursor definitions: cursor list on one side and a zoomable static/animated preview on the other.
class CrsCanvas : public wxPanel {
public:
    /// Initializes the split layout, cursor list, preview panel, and playback timer.
    CrsCanvas(wxWindow* parent);
    ~CrsCanvas();

    /// Populates the cursor list and caches the main cursor sprite sheet bitmaps.
    void LoadCrsScene(const CrsScene& scene, const std::vector<wxImage>& gfxFrames);
    /// Stops any active preview animation and resets cursor entries, bitmaps, and camera state.
    void ClearCanvas();
    const CrsScene& GetScene() const { return m_scene; }

    /// Returns the internal cursor list control (used by CrsEditor to bind selection events).
    wxListCtrl* GetList() const { return m_list; }
    /// Updates a single cursor entry in-place and refreshes its list row and preview.
    void UpdateEntry(int index, const CrsEntry& newEntry);
    /// Highlights the list row matching the given cursor ID.
    void SetSelectedItemId(int id);

    /// Starts looping an animated cursor (.ani) in the preview pane.
    void PlayPreviewAnimation(const AniSequence& seq, const std::vector<wxImage>& rawFrames);
    /// Stops the preview animation timer and clears animated frame state.
    void StopAnimation();

    /// Enables or disables edit mode visual indicators.
    void SetEditMode(bool edit) { m_editMode = edit; Refresh(); }
    bool IsEditMode() const { return m_editMode; }

private:
    // Split UI layout
    wxSplitterWindow* m_splitter;
    wxListCtrl* m_list;
    wxPanel* m_previewPanel;

    // Cursor data & cached static sprite bitmaps
    CrsScene m_scene;
    std::vector<wxBitmap> m_gfxBitmaps;
    int m_selectedRow = -1;

    // Animated cursor preview playback state
    wxTimer m_timer;
    AniSequence m_aniSeq;
    std::vector<wxBitmap> m_aniFrames;
    int m_aniStep = 0;

    // Preview pane camera zoom/pan
    float m_zoom = 1.0f;
    float m_camX = 0.0f;
    float m_camY = 0.0f;

    void OnSize(wxSizeEvent& event);
    void OnListItemSelected(wxListEvent& event);
    void OnPreviewPaint(wxPaintEvent& event);
    void OnTimer(wxTimerEvent& event);
    void OnPreviewMouseWheel(wxMouseEvent& event);
    void OnPreviewMouseDrag(wxMouseEvent& event);
    void OnPreviewLeftDown(wxMouseEvent& event);

    bool m_editMode = false;
};
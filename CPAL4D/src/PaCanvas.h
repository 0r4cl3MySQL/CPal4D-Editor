#pragma once

#include <wx/wx.h>
#include <filesystem>
#include <vector>
#include <functional>
#include "PaDecoder.h"

/// Interactive 2D sprite-animation viewport with a Maya-style multi-sequence timeline for .pa files.
class PaCanvas : public wxPanel {
private:
    // Scene data, decoded GFX frames, and playback timer
    PaScene m_scene;
    std::vector<wxImage> m_gfxFrames;
    bool m_isLoaded = false;
    std::string m_filename;
    wxTimer m_timer;
    bool m_hasUnsavedChanges = false;

    // Playback & timeline selection state
    int m_currentIndex = 0;
    bool m_isPlaying = false;
    int m_currentSequence = 0;
    int m_filterSequence = -1; // -1 = All sequences, 0..7 = Single sequence filter
    int m_selectedSeqIndex = -1;
    int m_selectedFrameIndex = -1;

    // Viewport camera zoom/pan state
    float m_zoom = 1.0f;
    float m_camX = 0;
    float m_camY = 0;
    int m_lastMouseX = 0;
    int m_lastMouseY = 0;

    void OnPaint(wxPaintEvent& event);
    void OnSize(wxSizeEvent& event);
    void OnMouseWheel(wxMouseEvent& event);
    void OnMouseDrag(wxMouseEvent& event);
    void OnMouseLeftDown(wxMouseEvent& event);
    void OnTimer(wxTimerEvent& event);
    void SeekTimeline(int mouseX);
    void OnCharHook(wxKeyEvent& event);

    // Returns a distinct color for each of the 8 animation sequence groups.
    wxColour GetSequenceColor(int seqIndex) const;

public:
    /// Initializes the double-buffered PA viewport, playback timer, and input/paint handlers.
    PaCanvas(wxWindow* parent);
    ~PaCanvas();

    /// Callbacks consumed by PaEditor to sync PropertyGrid selection and playback toolbar state.
    std::function<void(int seq, int frameIdx)> cb_FrameSelected;
    std::function<void()> cb_GraphChanged;
    std::function<void(bool isPlaying)> cb_PlaybackChanged;

    /// Filters the timeline to a single sequence index (0..7) or all sequences (-1).
    void SetSequenceFilter(int filterIndex);
    int GetFilterSequence() const;

    /// Loads a decoded PaScene and its GFX frames, centers the sprite, and selects frame 0.
    void LoadPaScene(const PaScene& scene, const std::vector<wxImage>& gfxFrames, const std::string& filename);
    /// Stops playback and resets all loaded frames, sequences, and selection state.
    void ClearCanvas();

    /// Toggles or pauses timeline animation playback.
    void TogglePlay();
    void PausePlay();
    bool IsPlaying() const { return m_isPlaying; }

    /// Inserts a duplicated frame after the current selection or deletes the selected frame (with undo history).
    void AddFrame();
    void RemoveSelectedFrame();

    const PaScene& GetScene() const { return m_scene; }
    PaScene& GetSceneModifiable() { return m_scene; }

    /// Replaces all animation sequences directly (used by undo/redo and dialog commits) and marks dirty.
    void ReplaceSequences(const std::vector<std::vector<PaAction>>& newSeqs);
    void MarkSaved() { m_hasUnsavedChanges = false; }
    bool HasUnsavedChanges() const { return m_hasUnsavedChanges; }
};
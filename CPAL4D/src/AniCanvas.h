#pragma once

#include < wx/wx.h >
#include "AniDecoder.h"
#include <vector>
#include <functional>

/// Pre-converted wxBitmap and frame metadata cached for fast viewport rendering.
struct AniCachedFrame {
    wxBitmap bitmap;
    int width = 0;
    int height = 0;
    int offsetX = 0;
    int offsetY = 0;
};

/// Interactive viewport and timeline scrubber for previewing and editing .ani sequences.
class AniCanvas : public wxPanel {
private:
    // Animation data & dirty state
    AniSequence m_seq;
    std::vector<AniCachedFrame> m_frames;
    bool m_isLoaded = false;
    bool m_hasUnsavedChanges = false;

    // Timeline cursor & keyframe selection
    int m_currentStep = 0;
    int m_selectedStep = -1;

    // Playback timing
    wxTimer m_timer;
    bool m_isPlaying = false;
    int m_customDuration = 40;
    bool m_useCustomDuration = false;

    // Virtual stage bounds (default game resolution)
    int m_roomWidth = 800;
    int m_roomHeight = 600;

    // Camera zoom/pan state
    float m_zoom = 1.0f;
    float m_camX = 0.0f;
    float m_camY = 0.0f;
    int m_lastMouseX = -1;
    int m_lastMouseY = -1;
    bool m_needsAutoFit = false;

    // Maps a horizontal mouse coordinate on the timeline bar to a step index.
    void SeekTimeline(int mouseX);

public:
    /// Initializes the double-buffered ANI viewport, timer, and input bindings.
    AniCanvas(wxWindow* parent);
    ~AniCanvas();

    /// UI sync callbacks consumed by AniEditor.
    std::function<void(int stepIdx)> cb_StepChanged;
    std::function<void(bool isPlaying)> cb_PlaybackChanged;
    std::function<void()> cb_FramesModified;

    /// Loads a decoded animation sequence and caches its raw GFX frames as bitmaps.
    void LoadAnimation(const AniSequence& seq, const std::vector<wxImage>& rawFrames);
    /// Stops playback and resets sequence data, cached bitmaps, selection, and camera state.
    void ClearAnimation();

    /// Starts or pauses looping animation playback.
    void TogglePlay();
    /// Begins looping playback from the current step.
    void Play();
    /// Pauses playback and selects the current step for editing.
    void Pause();
    /// Stops playback and rewinds the playhead to step 0.
    void Stop();
    bool IsPlaying() const { return m_isPlaying; }

    /// Moves the playhead to the given step index, optionally updating keyframe selection.
    void SetCurrentStep(int step, bool selectKeyframe = true);
    int GetCurrentStep() const { return m_currentStep; }
    int GetSelectedStep() const { return m_selectedStep; }

    /// Overrides per-frame CHNK 7 timing with a fixed playback interval (ms).
    void SetCustomDuration(int ms);
    int GetCustomDuration() const { return m_customDuration; }
    /// Returns the active delay (ms) for the current step, honoring any custom override.
    int GetActiveStepDuration() const;

    /// Duplicates the selected (or last) frame and pushes an undoable history command.
    void AddFrame();
    /// Removes the selected frame (keeping at least one) and pushes an undoable history command.
    void RemoveSelectedFrame();
    /// Replaces the frame list directly, marks the canvas dirty, and notifies listeners.
    void ReplaceFrames(const std::vector<AniFrameDef>& newFrames);

    const AniSequence& GetSequence() const { return m_seq; }
    AniSequence& GetSequenceModifiable() { return m_seq; }
    const std::vector<AniCachedFrame>& GetCachedFrames() const { return m_frames; }

    bool HasUnsavedChanges() const { return m_hasUnsavedChanges; }
    /// Clears the unsaved-changes flag and refreshes the viewport.
    void MarkSaved() { m_hasUnsavedChanges = false; Refresh(); }

    /// Fits and centers the virtual stage within the area above the bottom timeline bar.
    void AutoFit();

private:
    void OnPaint(wxPaintEvent& event);
    void OnTimer(wxTimerEvent& event);
    void OnSize(wxSizeEvent& event);
    void OnMouseWheel(wxMouseEvent& event);
    void OnMouseLeftDown(wxMouseEvent& event);
    void OnMouseDrag(wxMouseEvent& event);
    void OnCharHook(wxKeyEvent& event);
};
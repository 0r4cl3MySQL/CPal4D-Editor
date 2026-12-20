#pragma once

#include <wx/wx.h>
#include <wx/timer.h>
#include <wx/scrolbar.h>
#include <vector>
#include <string>
#include <memory>
#include <map>
#include <functional>

#include "miniaudio.h"
#include "GlobalHistory.h"

// Fired when active track selection or unsaved dirty state changes.
wxDECLARE_EVENT(wxEVT_TRACK_SELECTED, wxCommandEvent);
wxDECLARE_EVENT(wxEVT_AUDIO_DIRTY_CHANGED, wxCommandEvent);

class CmdCutAudio;
class CmdInsertSilence;
class CmdFadeAudio;
class CmdPasteAudio;

/// Represents a single editable PCM audio track with miniaudio playback handles and mixer state.
struct AudioTrack {
    std::string trackName = "Nová stopa";

    // Interleaved 32-bit float PCM samples
    std::vector<float> pcmData;
    int channels = 2;
    int sampleRate = 44100;

    // Runtime miniaudio playback handles
    ma_sound sound;
    ma_audio_buffer audioBuffer;
    bool isLoaded = false;

    // Mixer controls
    bool isMuted = false;
    bool isSolo = false;
    float volume = 1.0f;

    // Viewport layout
    int screenYOffset = 0;
    int trackHeight = 150;
};

/// Supported audio export container formats.
enum class AudioExportFormat {
    WAV = 0,
    FLAC,
    OGG,
    MP3
};

/// Format-specific quality/bitrate settings for AudioCanvas::ExportMix.
struct AudioExportOptions {
    AudioExportFormat format = AudioExportFormat::WAV;
    int wavBitDepth = 16;    // 16, 24, or 32 (float)
    int flacCompression = 5; // 0..8
    double oggQuality = 0.6; // 0.1..1.0
    int mp3Bitrate = 192;    // 128, 192, 256, 320 kbps
};

/// Multi-track waveform & spectrogram editor panel backed by miniaudio, libsndfile, LAME, and KissFFT.
class AudioCanvas : public wxPanel {
private:
    wxScrollBar* m_scrollBar = nullptr;
    wxBitmap m_viewCache;

    int m_selectedTrackIndex = 0;

    // Miniaudio playback engine
    ma_engine m_engine;
    bool m_engineInitialized = false;

    // Timeline & interaction state
    float m_durationSeconds = 0.0f;
    bool m_isLoaded = false;
    bool m_isDirty = false;
    wxTimer m_timer;
    bool m_isDraggingPlayhead = false;
    bool m_isSelecting = false;

    // Viewport zoom/scroll and visualization mode
    float m_zoom = 1.0f;
    float m_viewOffsetSec = 0.0f;
    bool m_showSpectrogram = false;

    std::map<std::string, std::string> m_metadata;

    void UpdateScrollbar();
    float ScreenToTime(int mouseX);
    int TimeToScreen(float timeSec);

    void OnPaint(wxPaintEvent& event);
    void OnSize(wxSizeEvent& event);
    void OnTimer(wxTimerEvent& event);
    void OnMouseClick(wxMouseEvent& event);
    void OnMouseDrag(wxMouseEvent& event);
    void OnMouseRelease(wxMouseEvent& event);
    void OnMouseWheel(wxMouseEvent& event);
    void OnScroll(wxScrollEvent& event);
    void OnKeyDown(wxKeyEvent& event);

    // Mixes all active (respecting Solo/Mute and volume) tracks into a single clamped interleaved float buffer.
    bool BuildMixdown(std::vector<float>& outInterleaved, int& outSampleRate, int& outChannels) const;

public:
    /// Initializes the waveform viewport, horizontal scrollbar, and miniaudio engine.
    AudioCanvas(wxWindow* parent);
    ~AudioCanvas();

    std::vector<std::shared_ptr<AudioTrack>> m_tracks;
    std::vector<float> m_clipboardData;

    bool m_viewDirty = true;
    float m_selStartSec = -1.0f;
    float m_selEndSec = -1.0f;
    float m_playheadPosSeconds = 0.0f;

    int m_stopButtonId = wxID_ANY;
    void SetStopButtonID(int id) { m_stopButtonId = id; }

    /// Rebuilds the miniaudio buffer/sound for targetTrackIndex (or the selected track) after PCM edits.
    void ReloadAudioEngine(int targetTrackIndex = -1);

    /// Decodes an audio file (WAV/OGG/FLAC/MP3) into track 0 and returns formatted metadata strings.
    bool LoadAudioFile(
        const std::string& filepath,
        std::string& outFormat,
        std::string& outSampleRate,
        std::string& outChannels,
        std::string& outDuration
    );

    float GetPlayheadPos() const { return m_playheadPosSeconds; }
    /// Stops playback and frees all loaded tracks and metadata.
    void ClearCanvas();
    bool IsLoaded() const { return m_isLoaded; }

    bool IsDirty() const { return m_isDirty; }
    void ResetDirty() {
        if (m_isDirty) {
            m_isDirty = false;
            wxCommandEvent evt(wxEVT_AUDIO_DIRTY_CHANGED, GetId());
            wxPostEvent(this, evt);
        }
    }
    void MarkDirty() {
        if (!m_isDirty) {
            m_isDirty = true;
            wxCommandEvent evt(wxEVT_AUDIO_DIRTY_CHANGED, GetId());
            wxPostEvent(this, evt);
        }
    }

    // Transport controls
    bool IsPlaying();
    void TogglePlay();
    void Play();
    void Pause();
    void Stop();
    void Skip(float seconds);

    // Destructive PCM editing operations (all recorded in GlobalHistory)
    void CutSelection();
    void CopySelection();
    void PasteSelection();
    void DeleteSelection();
    void ApplyFadeIn();
    void ApplyFadeOut();
    void InsertSilence(float seconds);

    // Track management
    void AddNewTrack();
    void RemoveSelectedTrack();
    void SetSelectedTrackName(const std::string& name);
    std::string GetSelectedTrackName() const {
        if (m_selectedTrackIndex >= 0 && m_selectedTrackIndex < m_tracks.size()) {
            return m_tracks[m_selectedTrackIndex]->trackName;
        }
        return "";
    }

    /// Toggles between waveform and FFT spectrogram rendering for the selected track.
    void ToggleSpectrogram();

    int GetPrimarySampleRate() const { return m_tracks.empty() ? 44100 : m_tracks[0]->sampleRate; }
    int GetPrimaryChannels() const { return m_tracks.empty() ? 2 : m_tracks[0]->channels; }
    const std::map<std::string, std::string>& GetMetadata() const { return m_metadata; }

    /// Mixes down and encodes the timeline to WAV, FLAC, OGG, or MP3 (with optional progress callback).
    bool ExportMix(const std::string& outPath, const AudioExportOptions& opts, std::function<bool(int)> progressCb = nullptr) const;
    /// Exports using game-compatible defaults inferred from outPath's file extension (.ogg, .mp3, or .wav).
    bool ExportToGameFormat(const std::string& outPath, std::function<bool(int)> progressCb = nullptr) const;
};
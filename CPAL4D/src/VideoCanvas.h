#pragma once

#include <wx/wx.h>
#include <wx/dnd.h>
#include <string>
#include <vector>
#include <map>
#include <set>
#include <filesystem>
#include <functional>
#include <cstdint>

extern "C" {
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
#include <libswscale/swscale.h>
#include <libswresample/swresample.h>
#include <libavutil/imgutils.h>
#include <libavutil/channel_layout.h>
}

#ifdef __WXMSW__
#include <windows.h>
#include <mmsystem.h>
#endif

enum class NleTrackType { Video, Audio, Effect };

enum class NleEffectType {
    None = 0,
    Grayscale = 1,
    Sepia = 2,
    Invert = 3,
    Vignette = 4,
    Scanlines = 5,
    Pixelate = 6,
    LinearBlend = 7
};

/// Container and stream metadata extracted from the primary loaded video file.
struct VideoMetadata {
    std::string formatName;
    std::string videoCodec;
    std::string audioCodec;
    int width = 0;
    int height = 0;
    double fps = 25.0;
    double durationSec = 0.0;
    int64_t bitrate = 0;
    uintmax_t fileSizeBytes = 0;
    int audioSampleRate = 0;
    int audioChannels = 0;
    bool hasAudio = false;
};

/// Single timeline track lane (Video, Audio, or Effect).
struct NleTrack {
    int id = 0;
    NleTrackType type = NleTrackType::Video;
    std::string name;
    bool muted = false;
    bool hidden = false;
};

/// Single timeline clip with source trim bounds, transform, color grading, fade/transition, and audio settings.
struct NleClip {
    int id = 0;
    int trackIndex = 0;
    int linkedClipId = -1;
    bool isEffectClip = false;
    NleEffectType effectType = NleEffectType::None;

    std::string name;
    std::filesystem::path sourcePath;
    wxBitmap thumbBmp;

    double timelineStart = 0.0;
    double srcStart = 0.0;
    double srcEnd = 0.0;

    int speedPct = 100;
    bool reverse = false;
    int blendMode = 0; // 0=Normal, 1=Multiply, 2=Screen, 3=Overlay, 4=Add, 5=Darken, 6=Lighten

    // Transform
    int posX = 50, posY = 50;
    int scaleX = 50, scaleY = 50;
    int rotation = 0;
    bool lockAspect = true;

    // Color grading
    int exposure = 0;
    int contrast = 100;
    int saturation = 100;
    int gamma = 100;
    int temp = 0;
    int tint = 0;

    // Fades & transitions
    double fadeIn = 0.0;
    double fadeOut = 0.0;
    int transitionType = 0;
    double transitionDur = 0.5;

    // Audio mixer
    int volume = 100;
    int balance = 0;

    double Duration() const {
        return std::max(0.01, srcEnd - srcStart) * (100.0 / std::max(1, speedPct));
    }
    double TimelineEnd() const { return timelineStart + Duration(); }
};

/// Serializable snapshot of all tracks and clips on the NLE timeline (used for undo/redo and SQLite persistence).
struct VideoTimelineState {
    std::vector<NleTrack> tracks;
    std::vector<NleClip> clips;
    int nextTrackId = 1;
    int nextClipId = 1;
};

/// Per-file FFmpeg video decoder state with a 90-frame RAM LRU cache for fast scrubbing.
struct ClipDecoder {
    AVFormatContext* fmtCtx = nullptr;
    AVCodecContext* vidCtx = nullptr;
    SwsContext* swsCtx = nullptr;
    AVFrame* frame = nullptr;
    AVPacket* pkt = nullptr;
    int videoStreamIdx = -1;
    double timeBase = 0.0;
    double fps = 25.0;
    double durationSec = 0.0;
    double lastPts = -1.0;
    wxImage lastImg;

    std::map<int, wxImage> frameCache; // key = frame index

    void Close();
};

/// Multi-track NLE video viewport and interactive timeline panel backed by FFmpeg and WinMM audio.
class VideoCanvas : public wxPanel {
public:
    /// Initializes the viewport, drag-and-drop target, playback timer, and mouse/keyboard handlers.
    VideoCanvas(wxWindow* parent);
    ~VideoCanvas();

    /// Opens a video file, extracts metadata/audio/thumbnails, and populates the initial V1/A1 timeline.
    bool LoadVideo(const std::filesystem::path& filePath);
    /// Stops playback, closes all FFmpeg decoders, and resets timeline/viewport state.
    void Clear();

    // Transport controls
    void Play();
    void Pause();
    void Stop();
    void TogglePlay();
    void SeekTimeline(double timelineSec);
    void StepFrames(int deltaFrames);

    // Modes & tools
    bool IsLoaded() const { return m_isLoaded; }
    bool IsPlaying() const { return m_isPlaying; }
    bool IsEditMode() const { return m_isEditMode; }
    void SetEditMode(bool enable) { m_isEditMode = enable; Refresh(false); }

    int GetToolMode() const { return m_toolMode; }
    void SetToolMode(int mode) { m_toolMode = mode; Refresh(false); }

    bool IsSnapEnabled() const { return m_snapEnabled; }
    void SetSnapEnabled(bool snap) { m_snapEnabled = snap; Refresh(false); }

    // Track & clip editing operations
    void AddTrack(NleTrackType type);
    void RemoveSelectedTrack();
    void MoveSelectedTrack(int delta);
    void AddClipToTrack(const std::filesystem::path& mediaPath, int targetTrackIdx, double atTimeSec);
    void AddClipToSelectedTrack(const std::filesystem::path& mediaPath);
    void AddEffectClipAtPlayhead(NleEffectType fxType = NleEffectType::Vignette, const std::string& label = "FX: Vignette");
    void HandleDroppedMedia(const std::filesystem::path& mediaPath, wxCoord dropX, wxCoord dropY);

    bool SplitAtTime(double timelineSec, int specificClipId = -1);
    bool MarkInAtPlayhead();
    bool MarkOutAtPlayhead();
    bool DeleteSelectedClip();
    bool LinkSelectedClips();
    bool UnlinkSelectedClip();
    bool QuickFadeIn();
    bool QuickFadeOut();
    bool ReplaceAudioTrack(const std::filesystem::path& audioPath);
    bool DetachAudioFromSelected();

    // State access
    const VideoMetadata& GetMetadata() const { return m_meta; }
    const VideoTimelineState& GetState() const { return m_state; }
    void SetState(const VideoTimelineState& state, bool reloadAudio = false);
    void RefreshViewportOnly();

    int GetSelectedTrackIndex() const { return m_selectedTrack; }
    void SetSelectedTrackIndex(int idx);
    int GetSelectedClipId() const { return m_selectedClipId; }

    const std::set<int>& GetSelectedClipIds() const { return m_selectedClipIds; }
    bool IsClipSelected(int id) const { return m_selectedClipIds.count(id) > 0; }

    NleClip* GetSelectedClip();
    const NleClip* GetSelectedClip() const;

    double GetTimelineDuration() const;
    double GetContentEnd() const;

    double GetCurrentTime() const { return m_currentTime; }
    double GetMarkIn() const { return m_markInSec; }
    double GetMarkOut() const { return m_markOutSec; }
    const std::filesystem::path& GetSourcePath() const { return m_sourcePath; }
    const std::vector<int16_t>& GetAudioPcm() const { return m_audioPcm; }
    static int GetAudioSampleRate() { return AUDIO_RATE; }
    wxImage GetDisplayImage() const { return m_displayBmp.IsOk() ? m_displayBmp.ConvertToImage() : wxNullImage; }
    /// Decodes count evenly spaced thumbnail frames from videoPath at tw x th resolution.
    static std::vector<wxBitmap> ExtractThumbnailStrip(const std::filesystem::path& videoPath, int count = 1, int tw = 96, int th = 54);

    // Callbacks consumed by VideoEditor
    std::function<void()> cb_OnPlaybackStateChanged;
    std::function<void()> cb_OnSelectionChanged;
    std::function<void(const VideoTimelineState& oldState, const VideoTimelineState& newState, const std::string& desc)> cb_OnEditCommitted;

private:
    enum class ClipDragMode { None, Move, TrimLeft, TrimRight, RollCut, FadeIn, FadeOut, ResizeTransition };

    std::map<std::string, ClipDecoder> m_decoders;
    std::vector<int16_t> m_audioPcm;
    std::map<std::string, std::vector<int16_t>> m_audioCache;
    std::vector<float> m_waveformPeaks;

    static constexpr int AUDIO_RATE = 44100;
    static constexpr int AUDIO_CH = 2;

#ifdef __WXMSW__
    HWAVEOUT m_hWaveOut = nullptr;
    WAVEHDR m_waveHdr = {};
    std::vector<int16_t> m_playbackPcmBuffer;
    void StartAudioPlayback(double fromTimelineSec);
    void StopAudioPlayback();
#endif

    std::filesystem::path m_sourcePath;
    VideoMetadata m_meta;
    VideoTimelineState m_state;

    bool m_isLoaded = false;
    bool m_isPlaying = false;
    bool m_isEditMode = false;
    int m_toolMode = 0;
    bool m_snapEnabled = true;

    double m_currentTime = 0.0;
    double m_markInSec = -1.0;
    double m_markOutSec = -1.0;
    int m_selectedTrack = 0;
    int m_selectedClipId = -1;
    std::set<int> m_selectedClipIds;
    wxLongLong m_lastScrubDecodeMs = 0;

    wxBitmap m_displayBmp;

    // Viewport zoom & pan
    float m_viewZoom = 1.0f;
    float m_viewPanX = 0.0f;
    float m_viewPanY = 0.0f;
    bool m_isPanningView = false;
    wxPoint m_lastPanPos;

    // Timeline zoom & scroll
    double m_pxPerSec = 80.0;
    double m_tlScrollSec = 0.0;
    bool m_isDraggingScroll = false;
    int m_tlScrollY = 0;
    bool m_isDraggingVScroll = false;
    int m_trackRowH = 42;
    int m_rollPartnerClipId = -1;

    static constexpr int RULER_HEIGHT = 24;
    static constexpr int TRACK_LABEL_W = 104;
    static constexpr int SCROLLBAR_H = 14;
    static constexpr int VSCROLLBAR_W = 12;

    wxTimer m_playTimer;
    wxLongLong m_playStartWallMs = 0;
    double m_playStartTimelineSec = 0.0;

    bool m_isScrubbing = false;
    ClipDragMode m_clipDragMode = ClipDragMode::None;
    int m_hoverClipId = -1;
    ClipDragMode m_hoverDragMode = ClipDragMode::None;
    double m_dragClipOffsetSec = 0.0;
    VideoTimelineState m_dragStartState;

    int GetTimelineHeight() const;
    int GetMaxTrackScrollY() const;
    void ClampTrackScrollY();

    void CloseAllDecoders();
    ClipDecoder* GetOrOpenDecoder(const std::filesystem::path& path);
    bool DecodeClipFrame(ClipDecoder& dec, double srcSec);
    bool DecodeAudioTrack(const std::filesystem::path& filePath);
    const std::vector<int16_t>* GetOrDecodeAudio(const std::filesystem::path& path);
    void BuildWaveformPeaks();
    void RenderCurrentViewportFrame();
    const NleClip* FindActiveClipAt(double t, NleTrackType type) const;

    double SnapTime(double t, int ignoreClipId = -1) const;
    double GetVisibleWindowSec() const;
    void ClampTimelineScroll();
    double XToTimelineSec(int mouseX) const;
    int TimelineSecToX(double sec, int trackX, int trackW) const;
    wxString FormatTimecode(double sec) const;
    NleClip* FindClipById(int id);
    wxBitmap ExtractQuickThumb(const std::filesystem::path& videoPath);

    void OnPaint(wxPaintEvent& event);
    void OnSize(wxSizeEvent& event);
    void OnTimer(wxTimerEvent& event);
    void OnKeyUp(wxKeyEvent& event);
    void OnMouseWheel(wxMouseEvent& event);
    void OnMouseMiddleDown(wxMouseEvent& event);
    void OnMouseMiddleUp(wxMouseEvent& event);
    void OnMouseLeftDown(wxMouseEvent& event);
    void OnMouseLeftUp(wxMouseEvent& event);
    void OnMouseMove(wxMouseEvent& event);
};
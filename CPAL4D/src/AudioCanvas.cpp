#define MINIAUDIO_IMPLEMENTATION
#include "AudioCanvas.h"
#include "kiss_fft.c"

#ifdef _WIN32
#define ENABLE_SNDFILE_WINDOWS_PROTOTYPES 1
#endif

#include <sndfile.h>
#include <lame/lame.h>

#include <wx/dcclient.h>
#include <wx/graphics.h>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <cmath>

wxDEFINE_EVENT(wxEVT_TRACK_SELECTED, wxCommandEvent);
wxDEFINE_EVENT(wxEVT_AUDIO_DIRTY_CHANGED, wxCommandEvent);

// =================================================================
// AUDIO HISTORY COMMANDS
// =================================================================

class CmdCutAudio : public ICommand {
private:
    AudioCanvas* m_canvas;
    int m_trackIdx;
    std::vector<float> m_cutData;
    size_t m_startIdx;
    size_t m_endIdx;
    std::string m_desc;

public:
    CmdCutAudio(AudioCanvas* c, int trackIdx, size_t start, size_t end, std::string desc = "Vyjmout zvuk")
        : m_canvas(c), m_trackIdx(trackIdx), m_startIdx(start), m_endIdx(end), m_desc(std::move(desc)) {}

    void Execute() override {
        auto track = m_canvas->m_tracks[m_trackIdx];
        m_cutData.assign(track->pcmData.begin() + m_startIdx, track->pcmData.begin() + m_endIdx);
        track->pcmData.erase(track->pcmData.begin() + m_startIdx, track->pcmData.begin() + m_endIdx);
        m_canvas->m_selStartSec = -1.0f;
        m_canvas->m_selEndSec = -1.0f;
        m_canvas->MarkDirty();
        m_canvas->ReloadAudioEngine(m_trackIdx);
    }

    void Undo() override {
        auto track = m_canvas->m_tracks[m_trackIdx];
        track->pcmData.insert(track->pcmData.begin() + m_startIdx, m_cutData.begin(), m_cutData.end());
        m_canvas->MarkDirty();
        m_canvas->ReloadAudioEngine(m_trackIdx);
    }

    std::string GetDescription() const override { return m_desc; }
    std::string GetModuleName() const override { return "Zvuk"; }
};

class CmdPasteAudio : public ICommand {
private:
    AudioCanvas* m_canvas;
    int m_trackIdx;
    size_t m_startIdx;
    size_t m_deleteLen;
    size_t m_paddedZeros = 0;
    std::vector<float> m_pastedData;
    std::vector<float> m_overwrittenData;

public:
    CmdPasteAudio(AudioCanvas* c, int trackIdx, size_t start, size_t delLen, const std::vector<float>& pasteData)
        : m_canvas(c), m_trackIdx(trackIdx), m_startIdx(start), m_deleteLen(delLen), m_pastedData(pasteData) {}

    void Execute() override {
        auto track = m_canvas->m_tracks[m_trackIdx];
        m_paddedZeros = 0;

        if (m_startIdx > track->pcmData.size()) {
            m_paddedZeros = m_startIdx - track->pcmData.size();
            track->pcmData.insert(track->pcmData.end(), m_paddedZeros, 0.0f);
        }
        else if (m_startIdx + m_deleteLen <= track->pcmData.size()) {
            m_overwrittenData.assign(track->pcmData.begin() + m_startIdx, track->pcmData.begin() + m_startIdx + m_deleteLen);
            track->pcmData.erase(track->pcmData.begin() + m_startIdx, track->pcmData.begin() + m_startIdx + m_deleteLen);
        }

        track->pcmData.insert(track->pcmData.begin() + m_startIdx, m_pastedData.begin(), m_pastedData.end());

        m_canvas->m_selStartSec = -1.0f;
        m_canvas->m_selEndSec = -1.0f;
        m_canvas->m_playheadPosSeconds = static_cast<float>(m_startIdx + m_pastedData.size()) / (track->sampleRate * track->channels);

        m_canvas->MarkDirty();
        m_canvas->ReloadAudioEngine(m_trackIdx);
    }

    void Undo() override {
        auto track = m_canvas->m_tracks[m_trackIdx];
        track->pcmData.erase(track->pcmData.begin() + m_startIdx, track->pcmData.begin() + m_startIdx + m_pastedData.size());

        if (m_paddedZeros > 0) {
            track->pcmData.erase(track->pcmData.end() - m_paddedZeros, track->pcmData.end());
        }
        else {
            track->pcmData.insert(track->pcmData.begin() + m_startIdx, m_overwrittenData.begin(), m_overwrittenData.end());
        }
        m_canvas->MarkDirty();
        m_canvas->ReloadAudioEngine(m_trackIdx);
    }

    std::string GetModuleName() const override { return "Zvuk"; }
    std::string GetDescription() const override { return "Vložit zvuk"; }
};

class CmdInsertSilence : public ICommand {
private:
    AudioCanvas* m_canvas;
    int m_trackIdx;
    size_t m_insertIdx;
    size_t m_zeroFrames;

public:
    CmdInsertSilence(AudioCanvas* c, int trackIdx, size_t idx, size_t frames)
        : m_canvas(c), m_trackIdx(trackIdx), m_insertIdx(idx), m_zeroFrames(frames) {}

    void Execute() override {
        auto track = m_canvas->m_tracks[m_trackIdx];
        track->pcmData.insert(track->pcmData.begin() + m_insertIdx, m_zeroFrames, 0.0f);
        m_canvas->MarkDirty();
        m_canvas->ReloadAudioEngine(m_trackIdx);
    }

    void Undo() override {
        auto track = m_canvas->m_tracks[m_trackIdx];
        track->pcmData.erase(track->pcmData.begin() + m_insertIdx, track->pcmData.begin() + m_insertIdx + m_zeroFrames);
        m_canvas->MarkDirty();
        m_canvas->ReloadAudioEngine(m_trackIdx);
    }

    std::string GetModuleName() const override { return "Zvuk"; }
    std::string GetDescription() const override { return "Vložit ticho"; }
};

class CmdFadeAudio : public ICommand {
private:
    AudioCanvas* m_canvas;
    int m_trackIdx;
    std::vector<float> m_originalData;
    size_t m_startFrame;
    size_t m_totalFrames;
    bool m_isFadeIn;

public:
    CmdFadeAudio(AudioCanvas* c, int trackIdx, size_t startF, size_t totalF, bool isFadeIn)
        : m_canvas(c), m_trackIdx(trackIdx), m_startFrame(startF), m_totalFrames(totalF), m_isFadeIn(isFadeIn) {
        auto track = m_canvas->m_tracks[m_trackIdx];
        size_t startIdx = m_startFrame * track->channels;
        size_t endIdx = (m_startFrame + m_totalFrames) * track->channels;
        m_originalData.assign(track->pcmData.begin() + startIdx, track->pcmData.begin() + endIdx);
    }

    void Execute() override {
        auto track = m_canvas->m_tracks[m_trackIdx];

        // Trim leading/trailing silence within the selection so the ramp spans audible samples
        size_t actualStartOffset = 0;
        size_t actualEndOffset = m_totalFrames;

        for (size_t i = 0; i < m_totalFrames; ++i) {
            size_t idx = (m_startFrame + i) * track->channels;
            bool hasSound = false;
            for (int c = 0; c < track->channels; c++) {
                if (std::abs(track->pcmData[idx + c]) > 0.0001f) hasSound = true;
            }
            if (hasSound) { actualStartOffset = i; break; }
        }

        for (size_t i = m_totalFrames; i > 0; --i) {
            size_t idx = (m_startFrame + i - 1) * track->channels;
            bool hasSound = false;
            for (int c = 0; c < track->channels; c++) {
                if (std::abs(track->pcmData[idx + c]) > 0.0001f) hasSound = true;
            }
            if (hasSound) { actualEndOffset = i; break; }
        }

        if (actualEndOffset > actualStartOffset) {
            size_t fadeLength = actualEndOffset - actualStartOffset;

            for (size_t i = actualStartOffset; i < actualEndOffset; ++i) {
                size_t step = i - actualStartOffset;
                float volumeMultiplier = m_isFadeIn
                    ? (float)step / (float)fadeLength
                    : 1.0f - ((float)step / (float)fadeLength);

                size_t idx = (m_startFrame + i) * track->channels;
                for (int c = 0; c < track->channels; c++) {
                    track->pcmData[idx + c] *= volumeMultiplier;
                }
            }
        }

        m_canvas->MarkDirty();
        m_canvas->m_viewDirty = true;
        m_canvas->Refresh();
    }

    void Undo() override {
        auto track = m_canvas->m_tracks[m_trackIdx];
        size_t startIdx = m_startFrame * track->channels;
        for (size_t i = 0; i < m_originalData.size(); ++i) {
            track->pcmData[startIdx + i] = m_originalData[i];
        }
        m_canvas->MarkDirty();
        m_canvas->m_viewDirty = true;
        m_canvas->Refresh();
    }

    std::string GetModuleName() const override { return "Zvuk"; }
    std::string GetDescription() const override { return m_isFadeIn ? "Fade In Efekt" : "Fade Out Efekt"; }
};

// =================================================================
// WAVEFORM CANVAS CORE
// =================================================================

AudioCanvas::AudioCanvas(wxWindow* parent)
    : wxPanel(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxFULL_REPAINT_ON_RESIZE)
{
    SetBackgroundStyle(wxBG_STYLE_PAINT);

    m_scrollBar = new wxScrollBar(this, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxSB_HORIZONTAL);
    m_scrollBar->Enable(false);

    Bind(wxEVT_PAINT, &AudioCanvas::OnPaint, this);
    Bind(wxEVT_SIZE, &AudioCanvas::OnSize, this);
    m_timer.SetOwner(this);
    Bind(wxEVT_TIMER, &AudioCanvas::OnTimer, this);
    Bind(wxEVT_LEFT_DOWN, &AudioCanvas::OnMouseClick, this);
    Bind(wxEVT_MOTION, &AudioCanvas::OnMouseDrag, this);
    Bind(wxEVT_LEFT_UP, &AudioCanvas::OnMouseRelease, this);
    Bind(wxEVT_MOUSEWHEEL, &AudioCanvas::OnMouseWheel, this);
    Bind(wxEVT_SCROLL_THUMBTRACK, &AudioCanvas::OnScroll, this);
    Bind(wxEVT_SCROLL_CHANGED, &AudioCanvas::OnScroll, this);

    if (ma_engine_init(NULL, &m_engine) == MA_SUCCESS) m_engineInitialized = true;
}

AudioCanvas::~AudioCanvas() {
    ClearCanvas();
    if (m_engineInitialized) ma_engine_uninit(&m_engine);
}

void AudioCanvas::SetSelectedTrackName(const std::string& name) {
    if (m_selectedTrackIndex >= 0 && m_selectedTrackIndex < m_tracks.size()) {
        m_tracks[m_selectedTrackIndex]->trackName = name;
        m_viewDirty = true;
        Refresh();
    }
}

// Decodes an audio file (MP3 prefers miniaudio; WAV/OGG/FLAC prefer libsndfile for metadata extraction)
// and initializes track 0 for playback.
bool AudioCanvas::LoadAudioFile(const std::string& filepath, std::string& outFormat, std::string& outSampleRate, std::string& outChannels, std::string& outDuration) {
    ClearCanvas();
    if (!m_engineInitialized) return false;

    std::filesystem::path fsPath(filepath);
    std::string extension = fsPath.extension().string();
    if (!extension.empty() && extension[0] == '.') extension.erase(0, 1);
    std::transform(extension.begin(), extension.end(), extension.begin(), ::tolower);

    ma_uint64 frameCount = 0;
    auto newTrack = std::make_shared<AudioTrack>();
    newTrack->trackName = fsPath.filename().string();

    auto tryDecodeMiniaudio = [&]() -> bool {
        ma_decoder decoder;
        ma_decoder_config config = ma_decoder_config_init(ma_format_f32, 0, 0);
#ifdef _WIN32
        if (ma_decoder_init_file_w(fsPath.wstring().c_str(), &config, &decoder) != MA_SUCCESS) return false;
#else
        if (ma_decoder_init_file(filepath.c_str(), &config, &decoder) != MA_SUCCESS) return false;
#endif
        newTrack->channels = decoder.outputChannels;
        newTrack->sampleRate = decoder.outputSampleRate;
        newTrack->pcmData.clear();

        const ma_uint64 chunkFrames = 4096;
        std::vector<float> buf(chunkFrames * newTrack->channels);
        ma_uint64 totalRead = 0;
        while (true) {
            ma_uint64 framesRead = 0;
            ma_result res = ma_decoder_read_pcm_frames(&decoder, buf.data(), chunkFrames, &framesRead);
            if (framesRead > 0) {
                newTrack->pcmData.insert(newTrack->pcmData.end(), buf.begin(), buf.begin() + framesRead * newTrack->channels);
                totalRead += framesRead;
            }
            if (res != MA_SUCCESS || framesRead == 0) break;
        }
        ma_decoder_uninit(&decoder);
        frameCount = totalRead;
        return frameCount > 0;
        };

    auto tryDecodeSndfile = [&]() -> bool {
        SF_INFO sfinfo{};
#ifdef _WIN32
        SNDFILE* sf = sf_wchar_open(fsPath.wstring().c_str(), SFM_READ, &sfinfo);
#else
        SNDFILE* sf = sf_open(filepath.c_str(), SFM_READ, &sfinfo);
#endif
        if (!sf) return false;

        static const std::pair<int, const char*> kSfTags[] = {
            { SF_STR_TITLE, "Název (Title)" },
            { SF_STR_ARTIST, "Interpret (Artist)" },
            { SF_STR_ALBUM, "Album" },
            { SF_STR_DATE, "Rok / Datum" },
            { SF_STR_GENRE, "Žánr" },
            { SF_STR_TRACKNUMBER, "Číslo stopy" },
            { SF_STR_COMMENT, "Komentář" },
            { SF_STR_COPYRIGHT, "Copyright" },
            { SF_STR_SOFTWARE, "Software" },
            { SF_STR_LICENSE, "Licence" }
        };
        for (const auto& [tagId, label] : kSfTags) {
            if (const char* val = sf_get_string(sf, tagId)) {
                if (val[0] != '\0') m_metadata[label] = val;
            }
        }

        newTrack->channels = sfinfo.channels;
        newTrack->sampleRate = sfinfo.samplerate;
        newTrack->pcmData.clear();

        const sf_count_t chunkFrames = 4096;
        std::vector<float> buf(chunkFrames * sfinfo.channels);
        sf_count_t totalRead = 0;
        while (true) {
            sf_count_t n = sf_readf_float(sf, buf.data(), chunkFrames);
            if (n <= 0) break;
            newTrack->pcmData.insert(newTrack->pcmData.end(), buf.begin(), buf.begin() + n * sfinfo.channels);
            totalRead += n;
        }
        sf_close(sf);
        frameCount = static_cast<ma_uint64>(totalRead);
        return frameCount > 0;
        };

    bool decoded = (extension == "mp3")
        ? (tryDecodeMiniaudio() || tryDecodeSndfile())
        : (tryDecodeSndfile() || tryDecodeMiniaudio());

    if (!decoded || frameCount == 0 || newTrack->sampleRate <= 0 || newTrack->channels <= 0) return false;

    m_durationSeconds = static_cast<float>(frameCount) / newTrack->sampleRate;

    ma_audio_buffer_config bufferConfig = ma_audio_buffer_config_init(ma_format_f32, newTrack->channels, frameCount, newTrack->pcmData.data(), NULL);
    bufferConfig.sampleRate = newTrack->sampleRate;

    if (ma_audio_buffer_init(&bufferConfig, &newTrack->audioBuffer) == MA_SUCCESS) {
        if (ma_sound_init_from_data_source(&m_engine, &newTrack->audioBuffer, MA_SOUND_FLAG_NO_SPATIALIZATION, NULL, &newTrack->sound) == MA_SUCCESS) {
            newTrack->isLoaded = true;
        }
    }

    m_tracks.push_back(newTrack);
    m_selectedTrackIndex = 0;
    m_isLoaded = true;

    outFormat = extension;
    outSampleRate = std::to_string(newTrack->sampleRate) + " Hz";
    outChannels = newTrack->channels == 1 ? "Mono (1)" : "Stereo (2)";

    int mins = static_cast<int>(m_durationSeconds) / 60;
    int secs = static_cast<int>(m_durationSeconds) % 60;
    std::ostringstream timeStream;
    timeStream << std::setfill('0') << std::setw(2) << mins << ":" << std::setw(2) << secs;
    outDuration = timeStream.str();

    UpdateScrollbar();
    Refresh();

    wxCommandEvent evt(wxEVT_TRACK_SELECTED, GetId());
    evt.SetString(newTrack->trackName);
    ProcessWindowEvent(evt);

    m_isDirty = false;
    return true;
}

void AudioCanvas::ClearCanvas() {
    for (auto track : m_tracks) {
        if (track->isLoaded) {
            ma_sound_stop(&track->sound);
            ma_sound_uninit(&track->sound);
            ma_audio_buffer_uninit(&track->audioBuffer);
        }
    }
    m_tracks.clear();
    m_metadata.clear();
    m_timer.Stop();
    m_playheadPosSeconds = 0.0f;
    m_durationSeconds = 0.0f;
    m_isLoaded = false;
    m_viewDirty = true;
    m_isDirty = false;
    Refresh();
}

void AudioCanvas::AddNewTrack() {
    auto newTrack = std::make_shared<AudioTrack>();
    newTrack->trackName = "Nová stopa " + std::to_string(m_tracks.size() + 1);
    newTrack->channels = 2;
    newTrack->sampleRate = 44100;
    newTrack->isLoaded = false;

    m_tracks.push_back(newTrack);
    m_selectedTrackIndex = m_tracks.size() - 1;
    m_isLoaded = true;

    m_viewDirty = true;
    MarkDirty();
    UpdateScrollbar();
    Refresh();

    wxCommandEvent evt(wxEVT_TRACK_SELECTED, GetId());
    evt.SetString(newTrack->trackName);
    ProcessWindowEvent(evt);
}

void AudioCanvas::RemoveSelectedTrack() {
    if (m_tracks.empty() || m_selectedTrackIndex < 0 || m_selectedTrackIndex >= m_tracks.size()) return;

    if (m_tracks[m_selectedTrackIndex]->isLoaded) {
        ma_sound_stop(&m_tracks[m_selectedTrackIndex]->sound);
        ma_sound_uninit(&m_tracks[m_selectedTrackIndex]->sound);
        ma_audio_buffer_uninit(&m_tracks[m_selectedTrackIndex]->audioBuffer);
    }

    m_tracks.erase(m_tracks.begin() + m_selectedTrackIndex);
    if (m_selectedTrackIndex >= m_tracks.size()) m_selectedTrackIndex = m_tracks.size() - 1;
    if (m_tracks.empty()) m_isLoaded = false;

    m_viewDirty = true;
    MarkDirty();
    UpdateScrollbar();
    Refresh();

    if (m_selectedTrackIndex >= 0 && m_selectedTrackIndex < m_tracks.size()) {
        wxCommandEvent evt(wxEVT_TRACK_SELECTED, GetId());
        evt.SetString(m_tracks[m_selectedTrackIndex]->trackName);
        ProcessWindowEvent(evt);
    }
}

// --- AUDIO CONTROLS ---
void AudioCanvas::Play() {
    if (m_isLoaded) {
        for (auto track : m_tracks) if (track->isLoaded) ma_sound_start(&track->sound);
        m_timer.Start(16);
    }
}

void AudioCanvas::Pause() {
    if (m_isLoaded) {
        for (auto track : m_tracks) if (track->isLoaded) ma_sound_stop(&track->sound);
        m_timer.Stop();
    }
}

void AudioCanvas::Stop() {
    if (m_isLoaded) {
        for (auto track : m_tracks) {
            if (track->isLoaded) {
                ma_sound_stop(&track->sound);
                ma_sound_seek_to_pcm_frame(&track->sound, 0);
            }
        }
        m_playheadPosSeconds = 0.0f;
        m_timer.Stop();
        Refresh();
    }
}

void AudioCanvas::Skip(float seconds) {
    if (!m_isLoaded) return;
    m_playheadPosSeconds += seconds;
    if (m_playheadPosSeconds < 0.0f) m_playheadPosSeconds = 0.0f;
    if (m_playheadPosSeconds > m_durationSeconds) m_playheadPosSeconds = m_durationSeconds;

    for (auto track : m_tracks) {
        if (track->isLoaded) {
            ma_uint64 targetFrame = static_cast<ma_uint64>(m_playheadPosSeconds * track->sampleRate);
            ma_sound_seek_to_pcm_frame(&track->sound, targetFrame);
        }
    }
    Refresh();
}

void AudioCanvas::ToggleSpectrogram() {
    m_showSpectrogram = !m_showSpectrogram;
    m_viewDirty = true;
    Refresh();
}

bool AudioCanvas::IsPlaying() {
    if (!m_isLoaded || m_tracks.empty()) return false;
    for (auto track : m_tracks) if (track->isLoaded && ma_sound_is_playing(&track->sound)) return true;
    return false;
}

void AudioCanvas::TogglePlay() {
    if (IsPlaying()) Pause(); else Play();
}

// Advances the playhead at ~60 Hz, auto-scrolls the timeline when needed, and stops at end-of-track.
void AudioCanvas::OnTimer(wxTimerEvent& event) {
    if (m_isLoaded && IsPlaying()) {
        for (auto track : m_tracks) {
            if (track->isLoaded && ma_sound_is_playing(&track->sound)) {
                ma_uint64 cursorFrame;
                ma_sound_get_cursor_in_pcm_frames(&track->sound, &cursorFrame);
                m_playheadPosSeconds = static_cast<float>(cursorFrame) / track->sampleRate;
                break;
            }
        }

        float viewDuration = m_durationSeconds / m_zoom;
        if (m_playheadPosSeconds > m_viewOffsetSec + viewDuration || m_playheadPosSeconds < m_viewOffsetSec) {
            m_viewOffsetSec = m_playheadPosSeconds;
            if (m_viewOffsetSec + viewDuration > m_durationSeconds) m_viewOffsetSec = m_durationSeconds - viewDuration;
            if (m_viewOffsetSec < 0.0f) m_viewOffsetSec = 0.0f;
            m_viewDirty = true;
            UpdateScrollbar();
        }

        if (m_playheadPosSeconds >= m_durationSeconds - 0.05f) {
            Stop();
            wxCommandEvent stopEvent(wxEVT_TOOL, m_stopButtonId);
            wxPostEvent(this, stopEvent);
        }
        Refresh();
    }
}

float AudioCanvas::ScreenToTime(int mouseX) {
    if (m_durationSeconds <= 0.0f) return 0.0f;
    float viewDuration = m_durationSeconds / m_zoom;
    float time = m_viewOffsetSec + (static_cast<float>(mouseX) / GetClientSize().GetWidth()) * viewDuration;
    if (time < 0.0f) return 0.0f;
    return time;
}

int AudioCanvas::TimeToScreen(float timeSec) {
    if (m_durationSeconds <= 0.0f) return 0;
    float viewDuration = m_durationSeconds / m_zoom;
    return static_cast<int>(((timeSec - m_viewOffsetSec) / viewDuration) * GetClientSize().GetWidth());
}

// --- INTERACTIVE EVENTS ---
void AudioCanvas::OnMouseClick(wxMouseEvent& event) {
    this->SetFocus();
    if (!m_isLoaded || m_tracks.empty()) return;

    int timelineHeight = 25;
    int clickY = event.GetY();

    if (clickY <= timelineHeight) {
        if (IsPlaying()) return;

        m_isDraggingPlayhead = true;
        m_playheadPosSeconds = ScreenToTime(event.GetX());
        for (auto track : m_tracks) {
            if (track->isLoaded) {
                ma_uint64 frame = static_cast<ma_uint64>(m_playheadPosSeconds * track->sampleRate);
                ma_sound_seek_to_pcm_frame(&track->sound, frame);
            }
        }
        Refresh();
        return;
    }

    int trackY = clickY - timelineHeight;
    int trackIdx = trackY / 150;
    if (trackIdx >= 0 && trackIdx < m_tracks.size() && trackIdx != m_selectedTrackIndex) {
        m_selectedTrackIndex = trackIdx;
        wxCommandEvent evt(wxEVT_TRACK_SELECTED, GetId());
        evt.SetString(m_tracks[m_selectedTrackIndex]->trackName);
        ProcessWindowEvent(evt);
    }

    m_isSelecting = true;
    m_selStartSec = ScreenToTime(event.GetX());
    m_selEndSec = m_selStartSec;
    m_playheadPosSeconds = m_selStartSec;

    for (auto track : m_tracks) {
        if (track->isLoaded) {
            ma_uint64 frame = static_cast<ma_uint64>(m_playheadPosSeconds * track->sampleRate);
            ma_sound_seek_to_pcm_frame(&track->sound, frame);
        }
    }

    m_viewDirty = true;
    Refresh();
}

void AudioCanvas::OnMouseDrag(wxMouseEvent& event) {
    if (!m_isLoaded || !event.Dragging() || !event.LeftIsDown()) return;

    if (m_isDraggingPlayhead) {
        m_playheadPosSeconds = ScreenToTime(event.GetX());
        if (!IsPlaying()) {
            for (auto track : m_tracks) {
                if (track->isLoaded) {
                    ma_uint64 frame = static_cast<ma_uint64>(m_playheadPosSeconds * track->sampleRate);
                    ma_sound_seek_to_pcm_frame(&track->sound, frame);
                }
            }
        }
        Refresh();
        return;
    }

    if (m_isSelecting) {
        m_selEndSec = ScreenToTime(event.GetX());
        Refresh();
    }
}

void AudioCanvas::OnMouseRelease(wxMouseEvent& event) {
    if (m_isDraggingPlayhead) {
        m_isDraggingPlayhead = false;
        for (auto track : m_tracks) {
            if (track->isLoaded) {
                ma_uint64 frame = static_cast<ma_uint64>(m_playheadPosSeconds * track->sampleRate);
                ma_sound_seek_to_pcm_frame(&track->sound, frame);
            }
        }
        return;
    }
    m_isSelecting = false;
    if (m_selStartSec > m_selEndSec) std::swap(m_selStartSec, m_selEndSec);
}

// Ctrl+Wheel zooms around the cursor; plain Wheel scrolls horizontally along the timeline.
void AudioCanvas::OnMouseWheel(wxMouseEvent& event) {
    if (!m_isLoaded || m_durationSeconds <= 0) return;

    if (event.ControlDown()) {
        float zoomDelta = event.GetWheelRotation() > 0 ? 1.25f : 0.8f;
        float mouseTime = ScreenToTime(event.GetX());

        m_zoom *= zoomDelta;
        if (m_zoom < 1.0f) m_zoom = 1.0f;
        if (m_zoom > 1000.0f) m_zoom = 1000.0f;

        float newViewDuration = m_durationSeconds / m_zoom;
        m_viewOffsetSec = mouseTime - (static_cast<float>(event.GetX()) / GetClientSize().GetWidth()) * newViewDuration;
    }
    else {
        float viewDuration = m_durationSeconds / m_zoom;
        float scrollAmount = viewDuration * 0.1f;
        if (event.GetWheelRotation() > 0) m_viewOffsetSec -= scrollAmount;
        else m_viewOffsetSec += scrollAmount;
    }

    float currentViewDuration = m_durationSeconds / m_zoom;
    if (m_viewOffsetSec < 0.0f) m_viewOffsetSec = 0.0f;
    if (m_viewOffsetSec + currentViewDuration > m_durationSeconds) m_viewOffsetSec = m_durationSeconds - currentViewDuration;

    m_viewDirty = true;
    UpdateScrollbar();
    Refresh();
}

// Renders the cached timeline ruler and per-track waveforms (or 4096-pt KissFFT spectrogram),
// then overlays the active selection highlight and red playhead.
void AudioCanvas::OnPaint(wxPaintEvent& event) {
    wxPaintDC dc(this);
    wxSize size = GetClientSize();
    if (size.GetWidth() <= 0 || size.GetHeight() <= 0) return;

    int timelineHeight = 25;
    int trackHeight = 150;

    if (m_viewDirty || !m_viewCache.IsOk() || m_viewCache.GetSize() != size) {
        m_viewCache.Create(size);
        wxMemoryDC memDC(m_viewCache);

        memDC.SetBrush(wxBrush(wxColour(30, 30, 30)));
        memDC.SetPen(*wxTRANSPARENT_PEN);
        memDC.DrawRectangle(0, 0, size.GetWidth(), size.GetHeight());

        if (!m_isLoaded || m_tracks.empty()) {
            memDC.SetTextForeground(*wxWHITE);
            wxString msg = L"Přidejte stopu nebo načtěte zvuk (CTRL+T / Import)";
            wxSize textSize = memDC.GetTextExtent(msg);
            memDC.DrawText(msg, (size.GetWidth() - textSize.GetWidth()) / 2, (size.GetHeight() - textSize.GetHeight()) / 2);
        }
        else {
            // Timeline ruler
            memDC.SetBrush(wxBrush(wxColour(45, 45, 45)));
            memDC.DrawRectangle(0, 0, size.GetWidth(), timelineHeight);
            memDC.SetPen(wxPen(wxColour(150, 150, 150), 1, wxPENSTYLE_SOLID));
            memDC.SetTextForeground(wxColour(200, 200, 200));
            memDC.SetFont(wxFont(8, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_NORMAL));

            float viewDuration = m_durationSeconds / m_zoom;
            if (viewDuration <= 0) viewDuration = 1.0f;
            float pixelsPerSecond = size.GetWidth() / viewDuration;

            float targetSeconds = 80.0f / pixelsPerSecond;
            float tickInterval = 1.0f;
            if (targetSeconds <= 0.1f) tickInterval = 0.1f;
            else if (targetSeconds <= 0.5f) tickInterval = 0.5f;
            else if (targetSeconds <= 1.0f) tickInterval = 1.0f;
            else if (targetSeconds <= 5.0f) tickInterval = 5.0f;
            else if (targetSeconds <= 10.0f) tickInterval = 10.0f;
            else if (targetSeconds <= 30.0f) tickInterval = 30.0f;
            else tickInterval = 60.0f;

            float startTick = std::floor(m_viewOffsetSec / tickInterval) * tickInterval;
            for (float sec = startTick; sec <= m_viewOffsetSec + viewDuration; sec += tickInterval) {
                int x = TimeToScreen(sec);
                if (x < 0 || x > size.GetWidth()) continue;
                memDC.DrawLine(x, timelineHeight - 5, x, timelineHeight);
                wxString timeStr = (tickInterval < 1.0f) ? wxString::Format("%.1fs", sec) : wxString::Format("%.0fs", sec);
                memDC.DrawText(timeStr, x + 2, 2);
            }

            // Per-track waveform or spectrogram
            int currentY = timelineHeight;

            for (size_t t = 0; t < m_tracks.size(); ++t) {
                auto track = m_tracks[t];

                if (t == m_selectedTrackIndex) memDC.SetBrush(wxBrush(wxColour(40, 40, 50)));
                else memDC.SetBrush(wxBrush(wxColour(35, 35, 35)));

                memDC.SetPen(wxPen(wxColour(20, 20, 20), 1, wxPENSTYLE_SOLID));
                memDC.DrawRectangle(0, currentY, size.GetWidth(), trackHeight);

                memDC.SetTextForeground(wxColour(200, 200, 200));
                memDC.SetFont(wxFont(10, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD));
                memDC.DrawText(wxString(track->trackName), 10, currentY + 5);

                if (track->isLoaded && !track->pcmData.empty()) {
                    if (m_showSpectrogram && t == m_selectedTrackIndex) {
                        wxImage specImg(size.GetWidth(), trackHeight);
                        unsigned char* rgb = specImg.GetData();
                        for (int i = 0; i < size.GetWidth() * trackHeight * 3; i += 3) { rgb[i] = 10; rgb[i + 1] = 10; rgb[i + 2] = 20; }

                        int fftSize = 4096;
                        kiss_fft_cfg cfg = kiss_fft_alloc(fftSize, 0, NULL, NULL);
                        kiss_fft_cpx* fft_in = new kiss_fft_cpx[fftSize];
                        kiss_fft_cpx* fft_out = new kiss_fft_cpx[fftSize];

                        size_t totalFrames = track->pcmData.size() / track->channels;
                        float fpp = (viewDuration * track->sampleRate) / size.GetWidth();
                        size_t startGlobalFrame = static_cast<size_t>(m_viewOffsetSec * track->sampleRate);

                        for (int x = 0; x < size.GetWidth(); x += 1) {
                            size_t frame = startGlobalFrame + static_cast<size_t>(x * fpp);
                            if (frame + fftSize >= totalFrames) break;

                            for (int i = 0; i < fftSize; ++i) {
                                float multiplier = 0.5f * (1.0f - cos(2.0f * 3.14159f * i / (fftSize - 1)));
                                fft_in[i].r = track->pcmData[(frame + i) * track->channels] * multiplier;
                                fft_in[i].i = 0.0f;
                            }
                            kiss_fft(cfg, fft_in, fft_out);

                            for (int y = 0; y < trackHeight; y += 1) {
                                int bin = (trackHeight - y - 1) * (fftSize / 2) / trackHeight;
                                float mag = sqrt(fft_out[bin].r * fft_out[bin].r + fft_out[bin].i * fft_out[bin].i);
                                float normalizedMag = mag / (fftSize / 2.0f);
                                float db = 20.0f * log10(normalizedMag + 1e-6f);

                                float minDb = -80.0f;
                                float maxDb = 0.0f;
                                int intensity = 0;
                                if (db > minDb) {
                                    intensity = static_cast<int>(255.0f * (db - minDb) / (maxDb - minDb));
                                    if (intensity > 255) intensity = 255;
                                }

                                int pIndex = (y * size.GetWidth() + x) * 3;
                                rgb[pIndex] = intensity;
                                rgb[pIndex + 1] = 0;
                                rgb[pIndex + 2] = std::max(0, 255 - (intensity * 2));
                            }
                        }
                        free(cfg); delete[] fft_in; delete[] fft_out;
                        wxBitmap specBmp(specImg);
                        memDC.DrawBitmap(specBmp, 0, currentY, false);
                    }
                    else {
                        int halfHeight = trackHeight / 2;
                        int leftMidY = currentY + (halfHeight / 2);
                        int rightMidY = currentY + halfHeight + (halfHeight / 2);

                        memDC.SetPen(wxPen(wxColour(60, 60, 60), 1, wxPENSTYLE_SOLID));
                        memDC.DrawLine(0, currentY + halfHeight, size.GetWidth(), currentY + halfHeight);
                        memDC.SetPen(wxPen(wxColour(100, 100, 100), 1, wxPENSTYLE_DOT));
                        memDC.DrawLine(0, leftMidY, size.GetWidth(), leftMidY);
                        memDC.DrawLine(0, rightMidY, size.GetWidth(), rightMidY);

                        if (t == m_selectedTrackIndex) memDC.SetPen(wxPen(wxColour(0, 200, 100), 1, wxPENSTYLE_SOLID));
                        else memDC.SetPen(wxPen(wxColour(0, 150, 75), 1, wxPENSTYLE_SOLID));

                        size_t totalFrames = track->pcmData.size() / track->channels;
                        float fpp = (viewDuration * track->sampleRate) / size.GetWidth();

                        int lastLeftMinY = -1, lastLeftMaxY = -1;
                        int lastRightMinY = -1, lastRightMaxY = -1;

                        for (int x = 0; x < size.GetWidth(); ++x) {
                            float exactStart = m_viewOffsetSec * track->sampleRate + x * fpp;
                            float exactEnd = exactStart + fpp;

                            size_t startFrame = static_cast<size_t>(exactStart);
                            size_t endFrame = static_cast<size_t>(exactEnd);

                            if (endFrame <= startFrame) endFrame = startFrame + 1;
                            if (startFrame >= totalFrames) break;
                            if (endFrame > totalFrames) endFrame = totalFrames;

                            float leftMin = 1.0f, leftMax = -1.0f, rightMin = 1.0f, rightMax = -1.0f;
                            size_t points = endFrame - startFrame;
                            size_t step = (points > 200) ? points / 200 : 1;

                            for (size_t i = startFrame; i < endFrame; i += step) {
                                float lVal = track->pcmData[i * track->channels];
                                float rVal = (track->channels > 1) ? track->pcmData[i * track->channels + 1] : lVal;

                                if (lVal < leftMin) leftMin = lVal; if (lVal > leftMax) leftMax = lVal;
                                if (rVal < rightMin) rightMin = rVal; if (rVal > rightMax) rightMax = rVal;
                            }

                            int lMinY = leftMidY - static_cast<int>(leftMin * (halfHeight / 2));
                            int lMaxY = leftMidY - static_cast<int>(leftMax * (halfHeight / 2));
                            int rMinY = rightMidY - static_cast<int>(rightMin * (halfHeight / 2));
                            int rMaxY = rightMidY - static_cast<int>(rightMax * (halfHeight / 2));

                            if (x > 0) {
                                memDC.DrawLine(x, lMaxY, x, lMinY);
                                memDC.DrawLine(x, rMaxY, x, rMinY);
                                memDC.DrawLine(x - 1, lastLeftMaxY, x, lMaxY);
                                memDC.DrawLine(x - 1, lastLeftMinY, x, lMinY);
                                memDC.DrawLine(x - 1, lastRightMaxY, x, rMaxY);
                                memDC.DrawLine(x - 1, lastRightMinY, x, rMinY);
                            }
                            else {
                                memDC.DrawLine(x, lMaxY, x, lMinY);
                                memDC.DrawLine(x, rMaxY, x, rMinY);
                            }
                            lastLeftMinY = lMinY; lastLeftMaxY = lMaxY;
                            lastRightMinY = rMinY; lastRightMaxY = rMaxY;
                        }
                    }
                }
                currentY += trackHeight;
            }
        }
        m_viewDirty = false;
    }

    dc.DrawBitmap(m_viewCache, 0, 0, false);

    // Selection overlay
    if (m_selStartSec != m_selEndSec && m_selStartSec >= 0 && m_tracks.size() > 0) {
        int x1 = TimeToScreen(m_selStartSec);
        int x2 = TimeToScreen(m_selEndSec);
        if (x1 > x2) std::swap(x1, x2);

        int trackY = timelineHeight + (m_selectedTrackIndex * trackHeight);

        wxGraphicsContext* gc = wxGraphicsContext::Create(dc);
        if (gc) {
            gc->SetBrush(wxBrush(wxColour(0, 100, 200, 128)));
            gc->SetPen(*wxTRANSPARENT_PEN);
            gc->DrawRectangle(x1, trackY, x2 - x1, trackHeight);
            delete gc;
        }
    }

    // Playhead indicator
    int playheadX = TimeToScreen(m_playheadPosSeconds);
    if (playheadX >= 0 && playheadX <= size.GetWidth()) {
        dc.SetPen(wxPen(wxColour(255, 50, 50), 2, wxPENSTYLE_SOLID));
        dc.DrawLine(playheadX, 0, playheadX, size.GetHeight());
        wxPoint triangle[3] = { wxPoint(playheadX - 6, 0), wxPoint(playheadX + 6, 0), wxPoint(playheadX, 12) };
        dc.SetBrush(wxBrush(wxColour(255, 50, 50)));
        dc.DrawPolygon(3, triangle);
    }
}

void AudioCanvas::OnSize(wxSizeEvent& event) {
    wxSize size = GetClientSize();
    if (size.GetWidth() > 0 && size.GetHeight() > 0) {
        int sbHeight = wxSystemSettings::GetMetric(wxSYS_HSCROLL_Y);
        m_scrollBar->SetSize(0, size.GetHeight() - sbHeight, size.GetWidth(), sbHeight);
    }
    m_viewDirty = true;
    Refresh();
    event.Skip();
}

void AudioCanvas::UpdateScrollbar() {
    if (!m_isLoaded) {
        m_scrollBar->Enable(false);
        return;
    }
    float viewDuration = m_durationSeconds / m_zoom;
    if (viewDuration >= m_durationSeconds || m_durationSeconds <= 0.0f) {
        m_scrollBar->Enable(false);
        m_scrollBar->SetScrollbar(0, 100, 100, 100);
    }
    else {
        m_scrollBar->Enable(true);
        int range = 10000;
        int thumbSize = static_cast<int>((viewDuration / m_durationSeconds) * range);
        int position = static_cast<int>((m_viewOffsetSec / m_durationSeconds) * range);
        m_scrollBar->SetScrollbar(position, thumbSize, range, thumbSize);
    }
}

void AudioCanvas::ReloadAudioEngine(int targetTrackIndex) {
    int trackIdx = (targetTrackIndex == -1) ? m_selectedTrackIndex : targetTrackIndex;
    if (trackIdx < 0 || trackIdx >= m_tracks.size()) return;

    auto track = m_tracks[trackIdx];
    bool wasPlaying = IsPlaying();
    float savedPos = m_playheadPosSeconds;

    if (track->isLoaded) {
        ma_sound_stop(&track->sound);
        ma_sound_uninit(&track->sound);
        ma_audio_buffer_uninit(&track->audioBuffer);
        track->isLoaded = false;
    }

    if (track->pcmData.empty()) {
        m_viewDirty = true;
        UpdateScrollbar();
        Refresh();
        return;
    }

    ma_uint64 frameCount = track->pcmData.size() / track->channels;
    float newTrackDur = static_cast<float>(frameCount) / track->sampleRate;
    if (newTrackDur > m_durationSeconds) m_durationSeconds = newTrackDur;

    ma_audio_buffer_config bufferConfig = ma_audio_buffer_config_init(ma_format_f32, track->channels, frameCount, track->pcmData.data(), NULL);
    bufferConfig.sampleRate = track->sampleRate;

    if (ma_audio_buffer_init(&bufferConfig, &track->audioBuffer) == MA_SUCCESS) {
        if (ma_sound_init_from_data_source(&m_engine, &track->audioBuffer, MA_SOUND_FLAG_NO_SPATIALIZATION, NULL, &track->sound) == MA_SUCCESS) {
            track->isLoaded = true;
        }
    }

    if (track->isLoaded) {
        if (savedPos > m_durationSeconds) savedPos = m_durationSeconds;
        ma_sound_seek_to_pcm_frame(&track->sound, static_cast<ma_uint64>(savedPos * track->sampleRate));
        if (wasPlaying) ma_sound_start(&track->sound);
    }

    m_viewDirty = true;
    UpdateScrollbar();
    Refresh();
}

void AudioCanvas::ApplyFadeIn() {
    if (!m_isLoaded || m_selStartSec < 0 || m_selEndSec <= m_selStartSec || m_tracks.empty()) return;
    auto track = m_tracks[m_selectedTrackIndex];
    size_t totalFrames = track->pcmData.size() / track->channels;
    size_t startFrame = static_cast<size_t>(m_selStartSec * track->sampleRate);
    size_t endFrame = static_cast<size_t>(m_selEndSec * track->sampleRate);

    if (startFrame >= totalFrames) return;
    if (endFrame > totalFrames) endFrame = totalFrames;
    if (startFrame >= endFrame) return;

    GlobalHistory::GetInstance().AddCommand(std::make_shared<CmdFadeAudio>(this, m_selectedTrackIndex, startFrame, endFrame - startFrame, true));
}

void AudioCanvas::ApplyFadeOut() {
    if (!m_isLoaded || m_selStartSec < 0 || m_selEndSec <= m_selStartSec || m_tracks.empty()) return;
    auto track = m_tracks[m_selectedTrackIndex];
    size_t totalFrames = track->pcmData.size() / track->channels;
    size_t startFrame = static_cast<size_t>(m_selStartSec * track->sampleRate);
    size_t endFrame = static_cast<size_t>(m_selEndSec * track->sampleRate);

    if (startFrame >= totalFrames) return;
    if (endFrame > totalFrames) endFrame = totalFrames;
    if (startFrame >= endFrame) return;

    GlobalHistory::GetInstance().AddCommand(std::make_shared<CmdFadeAudio>(this, m_selectedTrackIndex, startFrame, endFrame - startFrame, false));
}

void AudioCanvas::CutSelection() {
    if (!m_isLoaded || m_selStartSec < 0 || m_selEndSec <= m_selStartSec || m_tracks.empty()) return;
    auto track = m_tracks[m_selectedTrackIndex];
    size_t startIdx = static_cast<size_t>(m_selStartSec * track->sampleRate) * track->channels;
    size_t endIdx = static_cast<size_t>(m_selEndSec * track->sampleRate) * track->channels;

    if (startIdx >= track->pcmData.size()) return;
    if (endIdx > track->pcmData.size()) endIdx = track->pcmData.size();

    m_clipboardData.assign(track->pcmData.begin() + startIdx, track->pcmData.begin() + endIdx);
    GlobalHistory::GetInstance().AddCommand(std::make_shared<CmdCutAudio>(this, m_selectedTrackIndex, startIdx, endIdx));
}

void AudioCanvas::DeleteSelection() {
    if (!m_isLoaded || m_selStartSec < 0 || m_selEndSec <= m_selStartSec || m_tracks.empty()) return;
    auto track = m_tracks[m_selectedTrackIndex];
    size_t startIdx = static_cast<size_t>(m_selStartSec * track->sampleRate) * track->channels;
    size_t endIdx = static_cast<size_t>(m_selEndSec * track->sampleRate) * track->channels;

    if (startIdx >= track->pcmData.size()) return;
    if (endIdx > track->pcmData.size()) endIdx = track->pcmData.size();

    GlobalHistory::GetInstance().AddCommand(std::make_shared<CmdCutAudio>(this, m_selectedTrackIndex, startIdx, endIdx, "Smazat výběr zvuku"));
}

void AudioCanvas::CopySelection() {
    if (!m_isLoaded || m_selStartSec < 0 || m_selEndSec <= m_selStartSec || m_tracks.empty()) return;
    auto track = m_tracks[m_selectedTrackIndex];
    size_t startIdx = static_cast<size_t>(m_selStartSec * track->sampleRate) * track->channels;
    size_t endIdx = static_cast<size_t>(m_selEndSec * track->sampleRate) * track->channels;

    if (startIdx >= track->pcmData.size()) return;
    if (endIdx > track->pcmData.size()) endIdx = track->pcmData.size();

    m_clipboardData.assign(track->pcmData.begin() + startIdx, track->pcmData.begin() + endIdx);
}

void AudioCanvas::PasteSelection() {
    if (!m_isLoaded || m_clipboardData.empty() || m_tracks.empty()) return;
    auto track = m_tracks[m_selectedTrackIndex];

    size_t startIdx = 0, deleteLen = 0;
    if (m_selStartSec >= 0 && m_selEndSec > m_selStartSec) {
        startIdx = static_cast<size_t>(m_selStartSec * track->sampleRate) * track->channels;
        deleteLen = static_cast<size_t>((m_selEndSec - m_selStartSec) * track->sampleRate) * track->channels;
    }
    else {
        startIdx = static_cast<size_t>(m_playheadPosSeconds * track->sampleRate) * track->channels;
    }

    GlobalHistory::GetInstance().AddCommand(std::make_shared<CmdPasteAudio>(this, m_selectedTrackIndex, startIdx, deleteLen, m_clipboardData));
}

void AudioCanvas::InsertSilence(float seconds) {
    if (!m_isLoaded || m_tracks.empty()) return;
    auto track = m_tracks[m_selectedTrackIndex];

    float insertPosSec = (m_selStartSec >= 0) ? m_selStartSec : m_playheadPosSeconds;
    size_t insertIdx = static_cast<size_t>(insertPosSec * track->sampleRate) * track->channels;
    size_t zeroFramesToInsert = static_cast<size_t>(seconds * track->sampleRate) * track->channels;

    if (insertIdx > track->pcmData.size()) insertIdx = track->pcmData.size();

    GlobalHistory::GetInstance().AddCommand(std::make_shared<CmdInsertSilence>(this, m_selectedTrackIndex, insertIdx, zeroFramesToInsert));
}

void AudioCanvas::OnScroll(wxScrollEvent& event) {
    if (!m_isLoaded) return;
    int range = 10000;
    float scrollFraction = static_cast<float>(event.GetPosition()) / range;
    m_viewOffsetSec = scrollFraction * m_durationSeconds;
    m_viewDirty = true;
    Refresh();
}

// Mixes all audible tracks (respecting Solo/Mute and per-track volume) into a clamped float buffer.
bool AudioCanvas::BuildMixdown(std::vector<float>& outInterleaved, int& outSampleRate, int& outChannels) const {
    if (m_tracks.empty()) return false;

    bool anySolo = false;
    for (const auto& t : m_tracks) {
        if (t->isSolo) { anySolo = true; break; }
    }

    outSampleRate = m_tracks[0]->sampleRate > 0 ? m_tracks[0]->sampleRate : 44100;
    outChannels = m_tracks[0]->channels > 0 ? m_tracks[0]->channels : 2;

    size_t maxFrames = 0;
    for (const auto& t : m_tracks) {
        if (t->pcmData.empty() || t->channels <= 0) continue;
        if (anySolo ? !t->isSolo : t->isMuted) continue;
        maxFrames = std::max(maxFrames, t->pcmData.size() / static_cast<size_t>(t->channels));
    }
    if (maxFrames == 0) return false;

    outInterleaved.assign(maxFrames * static_cast<size_t>(outChannels), 0.0f);

    for (const auto& t : m_tracks) {
        if (t->pcmData.empty() || t->channels <= 0) continue;
        if (anySolo ? !t->isSolo : t->isMuted) continue;

        size_t tFrames = t->pcmData.size() / static_cast<size_t>(t->channels);
        for (size_t f = 0; f < tFrames; ++f) {
            for (int c = 0; c < outChannels; ++c) {
                float sample = 0.0f;
                if (t->channels == outChannels) {
                    sample = t->pcmData[f * t->channels + c];
                }
                else if (t->channels == 1) {
                    sample = t->pcmData[f];
                }
                else {
                    sample = 0.5f * (t->pcmData[f * t->channels] + t->pcmData[f * t->channels + 1]);
                }
                outInterleaved[f * outChannels + c] += sample * t->volume;
            }
        }
    }

    for (float& s : outInterleaved) {
        s = std::clamp(s, -1.0f, 1.0f);
    }
    return true;
}

// Encodes the mixed timeline to MP3 (LAME) or WAV/FLAC/OGG (libsndfile), preserving embedded metadata tags.
bool AudioCanvas::ExportMix(const std::string& outPath, const AudioExportOptions& opts, std::function<bool(int)> progressCb) const {
    std::vector<float> mix;
    int sampleRate = 44100;
    int channels = 2;
    if (!BuildMixdown(mix, sampleRate, channels)) return false;

    size_t totalFrames = mix.size() / static_cast<size_t>(channels);
    auto getMeta = [&](const char* key) -> const char* {
        auto it = m_metadata.find(key);
        return (it != m_metadata.end() && !it->second.empty()) ? it->second.c_str() : nullptr;
        };

    // MP3 via LAME
    if (opts.format == AudioExportFormat::MP3) {
        lame_t lame = lame_init();
        if (!lame) return false;

        lame_set_in_samplerate(lame, sampleRate);
        lame_set_num_channels(lame, channels);
        lame_set_mode(lame, channels == 1 ? MONO : JOINT_STEREO);
        lame_set_brate(lame, opts.mp3Bitrate);
        lame_set_quality(lame, 2);

        if (!m_metadata.empty()) {
            id3tag_init(lame);
            id3tag_add_v2(lame);
            if (auto* v = getMeta("Název (Title)")) id3tag_set_title(lame, v);
            if (auto* v = getMeta("Interpret (Artist)")) id3tag_set_artist(lame, v);
            if (auto* v = getMeta("Album")) id3tag_set_album(lame, v);
            if (auto* v = getMeta("Rok / Datum")) id3tag_set_year(lame, v);
            if (auto* v = getMeta("Komentář")) id3tag_set_comment(lame, v);
            if (auto* v = getMeta("Číslo stopy")) id3tag_set_track(lame, v);
            if (auto* v = getMeta("Žánr")) id3tag_set_genre(lame, v);
        }

        if (lame_init_params(lame) < 0) { lame_close(lame); return false; }

        std::ofstream out(std::filesystem::path(outPath), std::ios::binary);
        if (!out.is_open()) { lame_close(lame); return false; }

        const size_t chunkFrames = 8192;
        std::vector<unsigned char> mp3Buf(static_cast<size_t>(1.25 * chunkFrames + 7200));

        for (size_t offset = 0; offset < totalFrames; offset += chunkFrames) {
            int nFrames = static_cast<int>(std::min(chunkFrames, totalFrames - offset));
            int written = (channels == 1)
                ? lame_encode_buffer_ieee_float(lame, mix.data() + offset, nullptr, nFrames, mp3Buf.data(), static_cast<int>(mp3Buf.size()))
                : lame_encode_buffer_interleaved_ieee_float(lame, mix.data() + offset * 2, nFrames, mp3Buf.data(), static_cast<int>(mp3Buf.size()));

            if (written < 0) { lame_close(lame); return false; }
            if (written > 0) out.write(reinterpret_cast<const char*>(mp3Buf.data()), written);

            if (progressCb) {
                int pct = static_cast<int>(((offset + nFrames) * 100) / std::max<size_t>(1, totalFrames));
                if (!progressCb(std::min(99, pct))) { lame_close(lame); return false; }
            }
        }

        int flushed = lame_encode_flush(lame, mp3Buf.data(), static_cast<int>(mp3Buf.size()));
        if (flushed > 0) out.write(reinterpret_cast<const char*>(mp3Buf.data()), flushed);
        if (progressCb) progressCb(100);

        lame_close(lame);
        return out.good();
    }

    // WAV / FLAC / OGG via libsndfile
    SF_INFO sfinfo{};
    sfinfo.samplerate = sampleRate;
    sfinfo.channels = channels;

    if (opts.format == AudioExportFormat::WAV) {
        int sub = SF_FORMAT_PCM_16;
        if (opts.wavBitDepth == 24) sub = SF_FORMAT_PCM_24;
        else if (opts.wavBitDepth == 32) sub = SF_FORMAT_FLOAT;
        sfinfo.format = SF_FORMAT_WAV | sub;
    }
    else if (opts.format == AudioExportFormat::FLAC) sfinfo.format = SF_FORMAT_FLAC | SF_FORMAT_PCM_16;
    else if (opts.format == AudioExportFormat::OGG)  sfinfo.format = SF_FORMAT_OGG | SF_FORMAT_VORBIS;

#ifdef _WIN32
    SNDFILE* sf = sf_wchar_open(std::filesystem::path(outPath).wstring().c_str(), SFM_WRITE, &sfinfo);
#else
    SNDFILE* sf = sf_open(outPath.c_str(), SFM_WRITE, &sfinfo);
#endif
    if (!sf) return false;

    static const std::pair<int, const char*> kSfTags[] = {
        { SF_STR_TITLE, "Název (Title)" },{ SF_STR_ARTIST, "Interpret (Artist)" },
        { SF_STR_ALBUM, "Album" },{ SF_STR_DATE, "Rok / Datum" },
        { SF_STR_GENRE, "Žánr" },{ SF_STR_TRACKNUMBER, "Číslo stopy" },
        { SF_STR_COMMENT, "Komentář" },{ SF_STR_COPYRIGHT, "Copyright" },
        { SF_STR_SOFTWARE, "Software" },{ SF_STR_LICENSE, "Licence" }
    };
    for (const auto& [tagId, label] : kSfTags) {
        if (auto* v = getMeta(label)) sf_set_string(sf, tagId, v);
    }

    if (opts.format == AudioExportFormat::FLAC) {
        double level = std::clamp(opts.flacCompression, 0, 8) / 8.0;
        sf_command(sf, SFC_SET_COMPRESSION_LEVEL, &level, sizeof(level));
    }
    else if (opts.format == AudioExportFormat::OGG) {
        double q = std::clamp(opts.oggQuality, 0.1, 1.0);
        sf_command(sf, SFC_SET_VBR_ENCODING_QUALITY, &q, sizeof(q));
    }

    const size_t chunkFrames = 4096;
    sf_count_t totalWritten = 0;
    for (size_t offset = 0; offset < totalFrames; offset += chunkFrames) {
        sf_count_t framesToWrite = static_cast<sf_count_t>(std::min(chunkFrames, totalFrames - offset));
        sf_count_t written = sf_writef_float(sf, mix.data() + offset * static_cast<size_t>(channels), framesToWrite);
        if (written != framesToWrite) { sf_close(sf); return false; }
        totalWritten += written;

        if (progressCb) {
            int pct = static_cast<int>((static_cast<size_t>(totalWritten) * 100) / std::max<size_t>(1, totalFrames));
            if (!progressCb(std::min(99, pct))) { sf_close(sf); return false; }
        }
    }
    sf_close(sf);
    if (progressCb) progressCb(100);
    return totalWritten == static_cast<sf_count_t>(totalFrames);
}

bool AudioCanvas::ExportToGameFormat(const std::string& outPath, std::function<bool(int)> progressCb) const {
    AudioExportOptions opts;
    std::string ext = std::filesystem::path(outPath).extension().string();
    if (!ext.empty() && ext[0] == '.') ext.erase(0, 1);
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);

    if (ext == "ogg") { opts.format = AudioExportFormat::OGG; opts.oggQuality = 0.6; }
    else if (ext == "mp3") { opts.format = AudioExportFormat::MP3; opts.mp3Bitrate = 192; }
    else { opts.format = AudioExportFormat::WAV; opts.wavBitDepth = 16; }
    return ExportMix(outPath, opts, progressCb);
}
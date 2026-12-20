#include "VideoCanvas.h"
#include <wx/dcbuffer.h>
#include <wx/dcgraph.h>
#include <algorithm>
#include <cmath>
#include <climits>

#ifdef __WXMSW__
#pragma comment(lib, "winmm.lib")
#endif

// Frees all FFmpeg contexts and clears the per-clip RAM frame cache.
void ClipDecoder::Close() {
    if (swsCtx) { sws_freeContext(swsCtx); swsCtx = nullptr; }
    if (frame) { av_frame_free(&frame); frame = nullptr; }
    if (pkt) { av_packet_free(&pkt); pkt = nullptr; }
    if (vidCtx) { avcodec_free_context(&vidCtx); vidCtx = nullptr; }
    if (fmtCtx) { avformat_close_input(&fmtCtx); fmtCtx = nullptr; }
    videoStreamIdx = -1;
    lastPts = -1.0;
    lastImg = wxNullImage;
    frameCache.clear();
}

// Drag-and-drop target accepting media file paths dragged from the Media Pool onto the timeline.
class VideoTimelineDropTarget : public wxTextDropTarget {
public:
    explicit VideoTimelineDropTarget(VideoCanvas* owner) : m_owner(owner) {}
    bool OnDropText(wxCoord x, wxCoord y, const wxString& data) override {
        if (m_owner && !data.IsEmpty()) {
            m_owner->HandleDroppedMedia(std::filesystem::path(data.ToStdWstring()), x, y);
            return true;
        }
        return false;
    }
private:
    VideoCanvas* m_owner;
};

VideoCanvas::VideoCanvas(wxWindow* parent)
    : wxPanel(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxFULL_REPAINT_ON_RESIZE | wxWANTS_CHARS)
{
    SetBackgroundStyle(wxBG_STYLE_PAINT);
    m_playTimer.SetOwner(this);

    SetDropTarget(new VideoTimelineDropTarget(this));

    Bind(wxEVT_PAINT, &VideoCanvas::OnPaint, this);
    Bind(wxEVT_SIZE, &VideoCanvas::OnSize, this);
    Bind(wxEVT_TIMER, &VideoCanvas::OnTimer, this, m_playTimer.GetId());
    Bind(wxEVT_KEY_UP, &VideoCanvas::OnKeyUp, this);
    Bind(wxEVT_MOUSEWHEEL, &VideoCanvas::OnMouseWheel, this);
    Bind(wxEVT_MIDDLE_DOWN, &VideoCanvas::OnMouseMiddleDown, this);
    Bind(wxEVT_MIDDLE_UP, &VideoCanvas::OnMouseMiddleUp, this);
    Bind(wxEVT_LEFT_DOWN, &VideoCanvas::OnMouseLeftDown, this);
    Bind(wxEVT_LEFT_UP, &VideoCanvas::OnMouseLeftUp, this);
    Bind(wxEVT_MOTION, &VideoCanvas::OnMouseMove, this);
}

VideoCanvas::~VideoCanvas() { Clear(); }

int VideoCanvas::GetTimelineHeight() const {
    if (!m_isEditMode) return 0;
    int rows = std::clamp(static_cast<int>(m_state.tracks.size()), 2, 4);
    return std::min(360, RULER_HEIGHT + rows * m_trackRowH + SCROLLBAR_H + 10);
}

int VideoCanvas::GetMaxTrackScrollY() const {
    int visibleH = std::max(1, GetTimelineHeight() - RULER_HEIGHT - SCROLLBAR_H - 8);
    int contentH = static_cast<int>(m_state.tracks.size()) * m_trackRowH;
    return std::max(0, contentH - visibleH);
}

void VideoCanvas::ClampTrackScrollY() {
    m_tlScrollY = std::clamp(m_tlScrollY, 0, GetMaxTrackScrollY());
}

void VideoCanvas::CloseAllDecoders() {
    for (auto& kv : m_decoders) kv.second.Close();
    m_decoders.clear();
}

// Opens and caches an FFmpeg video decoder for path, or returns the existing cached decoder.
ClipDecoder* VideoCanvas::GetOrOpenDecoder(const std::filesystem::path& path) {
    if (path.empty() || !std::filesystem::exists(path)) return nullptr;
    std::string key = path.string();
    auto it = m_decoders.find(key);
    if (it != m_decoders.end()) return &it->second;

    ClipDecoder dec;
    if (avformat_open_input(&dec.fmtCtx, key.c_str(), nullptr, nullptr) < 0) return nullptr;
    if (avformat_find_stream_info(dec.fmtCtx, nullptr) < 0) { dec.Close(); return nullptr; }

    for (unsigned int i = 0; i < dec.fmtCtx->nb_streams; ++i) {
        if (dec.fmtCtx->streams[i]->codecpar->codec_type == AVMEDIA_TYPE_VIDEO) {
            dec.videoStreamIdx = static_cast<int>(i);
            break;
        }
    }
    if (dec.videoStreamIdx < 0) { dec.Close(); return nullptr; }

    AVStream* st = dec.fmtCtx->streams[dec.videoStreamIdx];
    const AVCodec* codec = avcodec_find_decoder(st->codecpar->codec_id);
    if (!codec) { dec.Close(); return nullptr; }

    dec.vidCtx = avcodec_alloc_context3(codec);
    avcodec_parameters_to_context(dec.vidCtx, st->codecpar);
    dec.vidCtx->thread_count = 0;
    if (avcodec_open2(dec.vidCtx, codec, nullptr) < 0) { dec.Close(); return nullptr; }

    dec.frame = av_frame_alloc();
    dec.pkt = av_packet_alloc();
    dec.timeBase = av_q2d(st->time_base);
    AVRational fr = av_guess_frame_rate(dec.fmtCtx, st, nullptr);
    dec.fps = (fr.num > 0 && fr.den > 0) ? av_q2d(fr) : 25.0;
    if (dec.fmtCtx->duration != AV_NOPTS_VALUE) dec.durationSec = static_cast<double>(dec.fmtCtx->duration) / AV_TIME_BASE;
    else if (st->duration != AV_NOPTS_VALUE) dec.durationSec = static_cast<double>(st->duration) * dec.timeBase;
    else dec.durationSec = 1.0;

    auto res = m_decoders.emplace(key, std::move(dec));
    return &res.first->second;
}

// Decodes the video frame at srcSec into dec.lastImg, using a 90-frame RAM cache for instant scrubbing.
bool VideoCanvas::DecodeClipFrame(ClipDecoder& dec, double srcSec) {
    if (!dec.fmtCtx || !dec.vidCtx || dec.videoStreamIdx < 0) return false;

    double frameStep = 1.0 / std::max(1.0, dec.fps);
    int targetIdx = std::max(0, static_cast<int>(std::round(srcSec * dec.fps)));

    auto it = dec.frameCache.find(targetIdx);
    if (it != dec.frameCache.end()) {
        dec.lastImg = it->second;
        return true;
    }

    bool needSeek = (dec.lastPts < 0.0) || (srcSec < dec.lastPts - frameStep * 0.5) || (srcSec - dec.lastPts > 1.5);
    if (needSeek) {
        int64_t ts = static_cast<int64_t>(std::max(0.0, srcSec) / dec.timeBase);
        av_seek_frame(dec.fmtCtx, dec.videoStreamIdx, ts, AVSEEK_FLAG_BACKWARD);
        avcodec_flush_buffers(dec.vidCtx);
        dec.lastPts = -1.0;
    }

    bool gotFrame = false;
    while (av_read_frame(dec.fmtCtx, dec.pkt) >= 0) {
        if (dec.pkt->stream_index == dec.videoStreamIdx && avcodec_send_packet(dec.vidCtx, dec.pkt) >= 0) {
            while (avcodec_receive_frame(dec.vidCtx, dec.frame) >= 0) {
                int64_t pts = (dec.frame->best_effort_timestamp != AV_NOPTS_VALUE) ? dec.frame->best_effort_timestamp : dec.frame->pts;
                double frameSec = (pts != AV_NOPTS_VALUE) ? (pts * dec.timeBase) : (dec.lastPts < 0.0 ? srcSec : dec.lastPts + frameStep);
                dec.lastPts = frameSec;

                if (dec.frame->width <= 0 || dec.frame->height <= 0 || dec.frame->format == AV_PIX_FMT_NONE) continue;
                int fIdx = std::max(0, static_cast<int>(std::round(frameSec * dec.fps)));

                if (std::abs(fIdx - targetIdx) <= 40 || frameSec + frameStep * 0.5 >= srcSec) {
                    if (!dec.swsCtx) {
                        dec.swsCtx = sws_getContext(dec.frame->width, dec.frame->height, static_cast<AVPixelFormat>(dec.frame->format),
                            dec.frame->width, dec.frame->height, AV_PIX_FMT_RGB24, SWS_FAST_BILINEAR, nullptr, nullptr, nullptr);
                        if (!dec.swsCtx) break;
                    }
                    wxImage img(dec.frame->width, dec.frame->height, false);
                    uint8_t* dst[4] = { img.GetData(), nullptr, nullptr, nullptr };
                    int dstStride[4] = { dec.frame->width * 3, 0, 0, 0 };
                    sws_scale(dec.swsCtx, dec.frame->data, dec.frame->linesize, 0, dec.frame->height, dst, dstStride);

                    if (dec.frameCache.size() >= 90) {
                        auto farthest = dec.frameCache.begin();
                        for (auto cit = dec.frameCache.begin(); cit != dec.frameCache.end(); ++cit) {
                            if (std::abs(cit->first - targetIdx) > std::abs(farthest->first - targetIdx)) farthest = cit;
                        }
                        dec.frameCache.erase(farthest);
                    }
                    dec.frameCache[fIdx] = img;

                    if (frameSec + frameStep * 0.5 >= srcSec) {
                        dec.lastImg = img;
                        gotFrame = true;
                        break;
                    }
                }
            }
        }
        av_packet_unref(dec.pkt);
        if (gotFrame) break;
    }
    return gotFrame || dec.lastImg.IsOk();
}

void VideoCanvas::Clear() {
    Stop();
    CloseAllDecoders();
    m_sourcePath.clear();
    m_meta = VideoMetadata();
    m_state = VideoTimelineState();
    m_audioPcm.clear();
    m_waveformPeaks.clear();
    m_displayBmp = wxNullBitmap;
    m_isLoaded = false;
    m_isEditMode = false;
    m_currentTime = 0.0;
    m_markInSec = -1.0;
    m_markOutSec = -1.0;
    m_selectedTrack = 0;
    m_selectedClipId = -1;
    m_selectedClipIds.clear();
    m_audioCache.clear();
    m_viewZoom = 1.0f;
    m_viewPanX = 0.0f;
    m_viewPanY = 0.0f;
    m_pxPerSec = 80.0;
    m_tlScrollSec = 0.0;
    m_tlScrollY = 0;
    m_isDraggingVScroll = false;
    m_clipDragMode = ClipDragMode::None;
    m_hoverClipId = -1;
    m_hoverDragMode = ClipDragMode::None;
    if (!IsBeingDeleted()) Refresh(false);
}

wxBitmap VideoCanvas::ExtractQuickThumb(const std::filesystem::path& videoPath) {
    auto strip = ExtractThumbnailStrip(videoPath, 1, 56, 34);
    return (!strip.empty() && strip[0].IsOk()) ? strip[0] : wxNullBitmap;
}

std::vector<wxBitmap> VideoCanvas::ExtractThumbnailStrip(const std::filesystem::path& videoPath, int count, int tw, int th) {
    std::vector<wxBitmap> strip;
    if (count <= 0 || !std::filesystem::exists(videoPath)) return strip;

    AVFormatContext* fmt = nullptr;
    if (avformat_open_input(&fmt, videoPath.string().c_str(), nullptr, nullptr) < 0) return strip;
    if (avformat_find_stream_info(fmt, nullptr) < 0) { avformat_close_input(&fmt); return strip; }

    int vIdx = -1;
    for (unsigned int i = 0; i < fmt->nb_streams; ++i) {
        if (fmt->streams[i]->codecpar->codec_type == AVMEDIA_TYPE_VIDEO) { vIdx = static_cast<int>(i); break; }
    }
    if (vIdx < 0) { avformat_close_input(&fmt); return strip; }

    AVStream* st = fmt->streams[vIdx];
    const AVCodec* codec = avcodec_find_decoder(st->codecpar->codec_id);
    if (!codec) { avformat_close_input(&fmt); return strip; }

    AVCodecContext* ctx = avcodec_alloc_context3(codec);
    avcodec_parameters_to_context(ctx, st->codecpar);
    ctx->thread_count = 0;
    if (avcodec_open2(ctx, codec, nullptr) < 0) {
        avcodec_free_context(&ctx);
        avformat_close_input(&fmt);
        return strip;
    }

    double dur = (fmt->duration != AV_NOPTS_VALUE) ? (static_cast<double>(fmt->duration) / AV_TIME_BASE) : 1.0;
    AVRational fr = av_guess_frame_rate(fmt, st, nullptr);
    double fps = (fr.num > 0 && fr.den > 0) ? av_q2d(fr) : 25.0;
    int estFrames = std::max(1, static_cast<int>(std::round(dur * fps)));

    SwsContext* sws = nullptr;
    AVPacket* pkt = av_packet_alloc();
    AVFrame* frm = av_frame_alloc();

    auto frameToBmp = [&]() -> wxBitmap {
        if (frm->width <= 0 || frm->height <= 0 || frm->format == AV_PIX_FMT_NONE) return wxNullBitmap;
        if (!sws) {
            sws = sws_getContext(frm->width, frm->height, static_cast<AVPixelFormat>(frm->format),
                tw, th, AV_PIX_FMT_RGB24, SWS_FAST_BILINEAR, nullptr, nullptr, nullptr);
            if (!sws) return wxNullBitmap;
        }
        wxImage img(tw, th, false);
        uint8_t* dst[4] = { img.GetData(), nullptr, nullptr, nullptr };
        int stride[4] = { tw * 3, 0, 0, 0 };
        sws_scale(sws, frm->data, frm->linesize, 0, frm->height, dst, stride);
        return wxBitmap(img);
        };

    int frameNum = 0;
    if (count == 1) {
        int targetFrame = std::min(10, estFrames / 6);
        wxBitmap lastBmp;
        while (av_read_frame(fmt, pkt) >= 0) {
            if (pkt->stream_index == vIdx && avcodec_send_packet(ctx, pkt) >= 0) {
                while (avcodec_receive_frame(ctx, frm) >= 0) {
                    if (frameNum == targetFrame || frameNum == 0) {
                        wxBitmap b = frameToBmp();
                        if (b.IsOk()) lastBmp = b;
                    }
                    if (frameNum >= targetFrame) { av_packet_unref(pkt); goto done; }
                    frameNum++;
                }
            }
            av_packet_unref(pkt);
        }
    done:
        if (lastBmp.IsOk()) strip.push_back(lastBmp);
    }
    else {
        int step = std::max(1, estFrames / count);
        wxBitmap lastDecodedBmp;
        while (av_read_frame(fmt, pkt) >= 0) {
            if (pkt->stream_index == vIdx && avcodec_send_packet(ctx, pkt) >= 0) {
                while (avcodec_receive_frame(ctx, frm) >= 0) {
                    if (frameNum % step == 0 && static_cast<int>(strip.size()) < count) {
                        wxBitmap b = frameToBmp();
                        if (b.IsOk()) strip.push_back(b);
                    }
                    else if (frameNum >= estFrames - step) {
                        wxBitmap b = frameToBmp();
                        if (b.IsOk()) lastDecodedBmp = b;
                    }
                    frameNum++;
                }
            }
            av_packet_unref(pkt);
        }
        if (lastDecodedBmp.IsOk()) {
            if (static_cast<int>(strip.size()) >= count) strip.back() = lastDecodedBmp;
            else strip.push_back(lastDecodedBmp);
        }
    }

    av_frame_free(&frm);
    av_packet_free(&pkt);
    if (sws) sws_freeContext(sws);
    avcodec_free_context(&ctx);
    avformat_close_input(&fmt);
    return strip;
}

bool VideoCanvas::LoadVideo(const std::filesystem::path& filePath) {
    Clear();
    if (!std::filesystem::exists(filePath)) return false;

    ClipDecoder* dec = GetOrOpenDecoder(filePath);
    if (!dec) return false;

    m_sourcePath = filePath;
    m_meta.formatName = dec->fmtCtx->iformat ? dec->fmtCtx->iformat->name : "unknown";
    m_meta.videoCodec = (dec->vidCtx->codec && dec->vidCtx->codec->name) ? dec->vidCtx->codec->name : "unknown";
    m_meta.width = dec->vidCtx->width;
    m_meta.height = dec->vidCtx->height;
    m_meta.bitrate = dec->fmtCtx->bit_rate;
    m_meta.fps = dec->fps;
    m_meta.durationSec = dec->durationSec;
    try { m_meta.fileSizeBytes = std::filesystem::file_size(filePath); }
    catch (...) {}

    int audioStreamIdx = -1;
    for (unsigned int i = 0; i < dec->fmtCtx->nb_streams; ++i) {
        if (dec->fmtCtx->streams[i]->codecpar->codec_type == AVMEDIA_TYPE_AUDIO) { audioStreamIdx = static_cast<int>(i); break; }
    }

    m_state = VideoTimelineState();
    m_state.tracks.push_back({ m_state.nextTrackId++, NleTrackType::Video, "V1", false, false });
    m_state.tracks.push_back({ m_state.nextTrackId++, NleTrackType::Audio, "A1", false, false });

    std::string clipName = filePath.filename().string();
    NleClip vClip;
    vClip.id = m_state.nextClipId++;
    vClip.trackIndex = 0;
    vClip.name = clipName;
    vClip.sourcePath = filePath;
    vClip.thumbBmp = ExtractQuickThumb(filePath);
    vClip.timelineStart = 0.0;
    vClip.srcStart = 0.0;
    vClip.srcEnd = m_meta.durationSec;

    if (audioStreamIdx >= 0) {
        AVCodecParameters* apar = dec->fmtCtx->streams[audioStreamIdx]->codecpar;
        const AVCodec* acodec = avcodec_find_decoder(apar->codec_id);
        m_meta.hasAudio = true;
        m_meta.audioCodec = (acodec && acodec->name) ? acodec->name : "unknown";
        m_meta.audioSampleRate = apar->sample_rate;
        m_meta.audioChannels = apar->ch_layout.nb_channels;
        DecodeAudioTrack(filePath);

        NleClip aClip = vClip;
        aClip.id = m_state.nextClipId++;
        aClip.trackIndex = 1;
        aClip.thumbBmp = wxNullBitmap;
        aClip.linkedClipId = vClip.id;
        vClip.linkedClipId = aClip.id;
        m_state.clips.push_back(vClip);
        m_state.clips.push_back(aClip);
    }
    else {
        m_state.clips.push_back(vClip);
    }

    m_isLoaded = true;
    m_currentTime = 0.0;
    m_selectedTrack = 0;
    m_selectedClipId = vClip.id;
    m_selectedClipIds = { vClip.id };

    int initTrackW = std::max(300, GetClientSize().GetWidth() - TRACK_LABEL_W - VSCROLLBAR_W - 6);
    m_pxPerSec = std::clamp((initTrackW * 0.70) / std::max(0.5, m_meta.durationSec), 10.0, 400.0);
    m_tlScrollSec = 0.0;

    RenderCurrentViewportFrame();
    Refresh(false);
    return true;
}

bool VideoCanvas::DecodeAudioTrack(const std::filesystem::path& filePath) {
    m_audioPcm.clear();
    m_waveformPeaks.clear();

    AVFormatContext* fmt = nullptr;
    if (avformat_open_input(&fmt, filePath.string().c_str(), nullptr, nullptr) < 0) return false;
    if (avformat_find_stream_info(fmt, nullptr) < 0) { avformat_close_input(&fmt); return false; }

    int aIdx = -1;
    for (unsigned int i = 0; i < fmt->nb_streams; ++i) {
        if (fmt->streams[i]->codecpar->codec_type == AVMEDIA_TYPE_AUDIO) { aIdx = static_cast<int>(i); break; }
    }
    if (aIdx < 0) { avformat_close_input(&fmt); return false; }

    const AVCodec* codec = avcodec_find_decoder(fmt->streams[aIdx]->codecpar->codec_id);
    if (!codec) { avformat_close_input(&fmt); return false; }

    AVCodecContext* actx = avcodec_alloc_context3(codec);
    avcodec_parameters_to_context(actx, fmt->streams[aIdx]->codecpar);
    if (avcodec_open2(actx, codec, nullptr) < 0) { avcodec_free_context(&actx); avformat_close_input(&fmt); return false; }

    AVChannelLayout outLayout = AV_CHANNEL_LAYOUT_STEREO;
    SwrContext* swr = nullptr;
    swr_alloc_set_opts2(&swr, &outLayout, AV_SAMPLE_FMT_S16, AUDIO_RATE,
        &actx->ch_layout, actx->sample_fmt, actx->sample_rate, 0, nullptr);
    swr_init(swr);

    AVPacket* pkt = av_packet_alloc();
    AVFrame* frm = av_frame_alloc();
    while (av_read_frame(fmt, pkt) >= 0) {
        if (pkt->stream_index == aIdx && avcodec_send_packet(actx, pkt) >= 0) {
            while (avcodec_receive_frame(actx, frm) >= 0) {
                int outSamples = av_rescale_rnd(swr_get_delay(swr, actx->sample_rate) + frm->nb_samples, AUDIO_RATE, actx->sample_rate, AV_ROUND_UP);
                size_t oldSz = m_audioPcm.size();
                m_audioPcm.resize(oldSz + static_cast<size_t>(outSamples) * AUDIO_CH);
                uint8_t* outPtr = reinterpret_cast<uint8_t*>(m_audioPcm.data() + oldSz);
                int conv = swr_convert(swr, &outPtr, outSamples, const_cast<const uint8_t**>(frm->data), frm->nb_samples);
                m_audioPcm.resize(oldSz + static_cast<size_t>(std::max(0, conv)) * AUDIO_CH);
            }
        }
        av_packet_unref(pkt);
    }

    av_frame_free(&frm);
    av_packet_free(&pkt);
    swr_free(&swr);
    av_channel_layout_uninit(&outLayout);
    avcodec_free_context(&actx);
    avformat_close_input(&fmt);

    BuildWaveformPeaks();
    return !m_audioPcm.empty();
}

void VideoCanvas::BuildWaveformPeaks() {
    m_waveformPeaks.clear();
    if (m_audioPcm.empty()) return;
    constexpr int BUCKETS = 600;
    size_t totalFrames = m_audioPcm.size() / AUDIO_CH;
    size_t step = std::max<size_t>(1, totalFrames / BUCKETS);
    m_waveformPeaks.reserve(BUCKETS);
    for (size_t i = 0; i < totalFrames; i += step) {
        float peak = 0.0f;
        size_t end = std::min(totalFrames, i + step);
        for (size_t j = i; j < end; ++j) {
            peak = std::max(peak, std::max(std::abs(m_audioPcm[j * 2]) / 32768.0f, std::abs(m_audioPcm[j * 2 + 1]) / 32768.0f));
        }
        m_waveformPeaks.push_back(peak);
    }
}

double VideoCanvas::GetTimelineDuration() const {
    double maxEnd = m_meta.durationSec;
    for (const auto& c : m_state.clips) maxEnd = std::max(maxEnd, c.TimelineEnd());
    return std::max(0.1, maxEnd);
}

double VideoCanvas::GetContentEnd() const {
    double maxEnd = 0.0;
    for (const auto& c : m_state.clips) maxEnd = std::max(maxEnd, c.TimelineEnd());
    return std::max(0.1, maxEnd);
}

NleClip* VideoCanvas::FindClipById(int id) {
    for (auto& c : m_state.clips) if (c.id == id) return &c;
    return nullptr;
}

NleClip* VideoCanvas::GetSelectedClip() { return FindClipById(m_selectedClipId); }
const NleClip* VideoCanvas::GetSelectedClip() const {
    for (const auto& c : m_state.clips) if (c.id == m_selectedClipId) return &c;
    return nullptr;
}

void VideoCanvas::SetSelectedTrackIndex(int idx) {
    if (idx >= 0 && idx < static_cast<int>(m_state.tracks.size())) {
        m_selectedTrack = idx;
        if (cb_OnSelectionChanged) cb_OnSelectionChanged();
        Refresh(false);
    }
}

const NleClip* VideoCanvas::FindActiveClipAt(double t, NleTrackType type) const {
    const NleClip* best = nullptr;
    int bestTrack = INT_MAX;
    for (const auto& c : m_state.clips) {
        if (c.trackIndex < 0 || c.trackIndex >= static_cast<int>(m_state.tracks.size())) continue;
        const auto& tr = m_state.tracks[c.trackIndex];
        if (tr.type != type) continue;
        if ((type == NleTrackType::Video || type == NleTrackType::Effect) && tr.hidden) continue;
        if (type == NleTrackType::Audio && tr.muted) continue;
        if (t >= c.timelineStart && t <= c.TimelineEnd()) {
            if (c.trackIndex < bestTrack) { bestTrack = c.trackIndex; best = &c; }
        }
    }
    return best;
}

void VideoCanvas::RefreshViewportOnly() {
    RenderCurrentViewportFrame();
    Refresh(false);
}

static inline uint8_t BlendChannel(uint8_t base, uint8_t top, int mode) {
    switch (mode) {
    case 1: return static_cast<uint8_t>((base * top) / 255);
    case 2: return static_cast<uint8_t>(255 - ((255 - base) * (255 - top)) / 255);
    case 3: return (base < 128) ? static_cast<uint8_t>((2 * base * top) / 255)
        : static_cast<uint8_t>(255 - (2 * (255 - base) * (255 - top)) / 255);
    case 4: return static_cast<uint8_t>(std::min(255, static_cast<int>(base) + top));
    case 5: return std::min(base, top);
    case 6: return std::max(base, top);
    default: return top;
    }
}

static void ApplyClipColorGrade(wxImage& img, int exp, int cont, int sat, int gam, int temp, int tint) {
    if (exp == 0 && cont == 100 && sat == 100 && gam == 100 && temp == 0 && tint == 0) return;

    uint8_t lutR[256], lutG[256], lutB[256];
    float fExp = exp * 2.55f;
    float fCont = cont / 100.0f;
    float fGam = 1.0f / std::max(0.1f, gam / 100.0f);
    float fTemp = temp * 0.8f;
    float fTint = tint * 0.8f;
    float fSat = sat / 100.0f;

    for (int v = 0; v < 256; ++v) {
        float base = std::pow(v / 255.0f, fGam) * 255.0f;
        lutR[v] = static_cast<uint8_t>(std::clamp((base - 128.0f) * fCont + 128.0f + fExp + fTemp, 0.0f, 255.0f));
        lutG[v] = static_cast<uint8_t>(std::clamp((base - 128.0f) * fCont + 128.0f + fExp + fTint, 0.0f, 255.0f));
        lutB[v] = static_cast<uint8_t>(std::clamp((base - 128.0f) * fCont + 128.0f + fExp - fTemp, 0.0f, 255.0f));
    }

    unsigned char* d = img.GetData();
    size_t n = static_cast<size_t>(img.GetWidth()) * img.GetHeight();
    bool doSat = (sat != 100);

    for (size_t i = 0; i < n; ++i) {
        float r = lutR[d[i * 3 + 0]];
        float g = lutG[d[i * 3 + 1]];
        float b = lutB[d[i * 3 + 2]];
        if (doSat) {
            float l = 0.299f * r + 0.587f * g + 0.114f * b;
            r = l + (r - l) * fSat;
            g = l + (g - l) * fSat;
            b = l + (b - l) * fSat;
        }
        d[i * 3 + 0] = static_cast<uint8_t>(std::clamp(r, 0.0f, 255.0f));
        d[i * 3 + 1] = static_cast<uint8_t>(std::clamp(g, 0.0f, 255.0f));
        d[i * 3 + 2] = static_cast<uint8_t>(std::clamp(b, 0.0f, 255.0f));
    }
}

// Composites all active video tracks at m_currentTime (with occlusion culling, transforms, blend modes, fades,
// per-clip color grading, and active FX/Adjustment layers) into m_displayBmp.
void VideoCanvas::RenderCurrentViewportFrame() {
    std::vector<const NleClip*> activeVideos;
    for (const auto& c : m_state.clips) {
        if (c.trackIndex < 0 || c.trackIndex >= static_cast<int>(m_state.tracks.size())) continue;
        const auto& tr = m_state.tracks[c.trackIndex];
        if (tr.type != NleTrackType::Video || tr.hidden) continue;
        if (m_currentTime >= c.timelineStart && m_currentTime <= c.TimelineEnd()) {
            activeVideos.push_back(&c);
        }
    }
    if (activeVideos.empty()) {
        m_displayBmp = wxNullBitmap;
        return;
    }

    std::sort(activeVideos.begin(), activeVideos.end(), [](const NleClip* a, const NleClip* b) {
        return a->trackIndex > b->trackIndex;
        });

    size_t startIdx = 0;
    for (size_t i = activeVideos.size(); i-- > 0; ) {
        const NleClip* vc = activeVideos[i];
        double localT = m_currentTime - vc->timelineStart;
        double remT = vc->TimelineEnd() - m_currentTime;
        bool opaque = (vc->blendMode == 0)
            && !(vc->fadeIn > 0.01 && localT < vc->fadeIn)
            && !(vc->fadeOut > 0.01 && remT < vc->fadeOut)
            && !((vc->transitionType == 1 || vc->transitionType == 2) && localT < vc->transitionDur)
            && (vc->posX == 50 && vc->posY == 50 && vc->scaleX == 50 && vc->scaleY == 50 && vc->rotation == 0);
        if (opaque) { startIdx = i; break; }
    }

    int outW = std::max(2, m_meta.width);
    int outH = std::max(2, m_meta.height);
    wxImage comp(outW, outH, true);
    unsigned char* dst = comp.GetData();

    for (size_t vi = startIdx; vi < activeVideos.size(); ++vi) {
        const NleClip* vc = activeVideos[vi];
        ClipDecoder* dec = GetOrOpenDecoder(vc->sourcePath.empty() ? m_sourcePath : vc->sourcePath);
        if (!dec) continue;

        double localT = m_currentTime - vc->timelineStart;
        double speed = std::max(1, vc->speedPct) / 100.0;
        double srcSec = vc->reverse ? (vc->srcEnd - localT * speed) : (vc->srcStart + localT * speed);
        srcSec = std::clamp(srcSec, vc->srcStart, vc->srcEnd);

        if (!DecodeClipFrame(*dec, srcSec) || !dec->lastImg.IsOk()) continue;

        bool hasClipGrade = (vc->exposure != 0 || vc->contrast != 100 || vc->saturation != 100 ||
            vc->gamma != 100 || vc->temp != 0 || vc->tint != 0);
        wxImage gradedImg;
        const wxImage* srcImg = &dec->lastImg;
        if (hasClipGrade) {
            gradedImg = dec->lastImg.Copy();
            ApplyClipColorGrade(gradedImg, vc->exposure, vc->contrast, vc->saturation, vc->gamma, vc->temp, vc->tint);
            srcImg = &gradedImg;
        }

        float alpha = 1.0f;
        if (vc->fadeIn > 0.01 && localT < vc->fadeIn) alpha = static_cast<float>(std::clamp(localT / vc->fadeIn, 0.0, 1.0));
        double remT = vc->TimelineEnd() - m_currentTime;
        if (vc->fadeOut > 0.01 && remT < vc->fadeOut) alpha = std::min(alpha, static_cast<float>(std::clamp(remT / vc->fadeOut, 0.0, 1.0)));
        if ((vc->transitionType == 1 || vc->transitionType == 2) && localT < vc->transitionDur) {
            alpha = std::min(alpha, static_cast<float>(std::clamp(localT / std::max(0.01, vc->transitionDur), 0.0, 1.0)));
        }

        const int sw = srcImg->GetWidth();
        const int sh = srcImg->GetHeight();
        const unsigned char* src = srcImg->GetData();

        bool hasTransform = (vc->posX != 50 || vc->posY != 50 || vc->scaleX != 50 || vc->scaleY != 50 || vc->rotation != 0 || sw != outW || sh != outH);
        if (!hasTransform && vc->blendMode == 0 && alpha > 0.999f) {
            std::memcpy(dst, src, static_cast<size_t>(outW) * outH * 3);
        }
        else {
            float sxScale = std::max(0.05f, vc->scaleX / 50.0f);
            float syScale = std::max(0.05f, vc->scaleY / 50.0f);
            float offX = (vc->posX - 50) * (outW / 100.0f);
            float offY = (vc->posY - 50) * (outH / 100.0f);
            float rad = -vc->rotation * 3.14159265f / 180.0f;
            float cosR = std::cos(rad), sinR = std::sin(rad);
            float cxOut = outW * 0.5f + offX, cyOut = outH * 0.5f + offY;
            float cxSrc = sw * 0.5f, cySrc = sh * 0.5f;
            float invSx = (static_cast<float>(sw) / outW) / sxScale;
            float invSy = (static_cast<float>(sh) / outH) / syScale;

            for (int y = 0; y < outH; ++y) {
                float dy = y - cyOut;
                for (int x = 0; x < outW; ++x) {
                    float dx = x - cxOut;
                    float rx = (dx * cosR - dy * sinR) * invSx + cxSrc;
                    float ry = (dx * sinR + dy * cosR) * invSy + cySrc;
                    int ix = static_cast<int>(rx);
                    int iy = static_cast<int>(ry);
                    if (ix < 0 || ix >= sw || iy < 0 || iy >= sh) continue;

                    size_t sIdx = (static_cast<size_t>(iy) * sw + ix) * 3;
                    size_t dIdx = (static_cast<size_t>(y) * outW + x) * 3;
                    uint8_t br = BlendChannel(dst[dIdx + 0], src[sIdx + 0], vc->blendMode);
                    uint8_t bg = BlendChannel(dst[dIdx + 1], src[sIdx + 1], vc->blendMode);
                    uint8_t bb = BlendChannel(dst[dIdx + 2], src[sIdx + 2], vc->blendMode);

                    if (alpha > 0.999f) {
                        dst[dIdx + 0] = br; dst[dIdx + 1] = bg; dst[dIdx + 2] = bb;
                    }
                    else {
                        float ia = 1.0f - alpha;
                        dst[dIdx + 0] = static_cast<uint8_t>(dst[dIdx + 0] * ia + br * alpha);
                        dst[dIdx + 1] = static_cast<uint8_t>(dst[dIdx + 1] * ia + bg * alpha);
                        dst[dIdx + 2] = static_cast<uint8_t>(dst[dIdx + 2] * ia + bb * alpha);
                    }
                }
            }
        }
    }

    // Apply active FX / Adjustment Layer using 256-entry RGB LUTs
    const NleClip* fx = FindActiveClipAt(m_currentTime, NleTrackType::Effect);
    if (fx) {
        double fxLocalT = m_currentTime - fx->timelineStart;
        double fxRemT = fx->TimelineEnd() - m_currentTime;
        float fxWeight = 1.0f;
        if (fx->fadeIn > 0.01 && fxLocalT < fx->fadeIn) fxWeight = static_cast<float>(std::clamp(fxLocalT / fx->fadeIn, 0.0, 1.0));
        if (fx->fadeOut > 0.01 && fxRemT < fx->fadeOut) fxWeight = std::min(fxWeight, static_cast<float>(std::clamp(fxRemT / fx->fadeOut, 0.0, 1.0)));

        if (fxWeight > 0.001f) {
            uint8_t lutR[256], lutG[256], lutB[256];
            float fExp = fx->exposure * 2.55f * fxWeight;
            float fCont = 1.0f + ((fx->contrast / 100.0f) - 1.0f) * fxWeight;
            float fGam = 1.0f / std::max(0.1f, 1.0f + ((fx->gamma / 100.0f) - 1.0f) * fxWeight);
            float fTemp = fx->temp * 0.8f * fxWeight;
            float fTint = fx->tint * 0.8f * fxWeight;
            float fSat = 1.0f + ((fx->saturation / 100.0f) - 1.0f) * fxWeight;
            float linFade = 1.0f;
            if (fx->effectType == NleEffectType::LinearBlend) {
                double fxRatio = std::clamp(fxLocalT / std::max(0.01, fx->Duration()), 0.0, 1.0);
                linFade = static_cast<float>(1.0 - std::abs(fxRatio * 2.0 - 1.0));
            }

            for (int v = 0; v < 256; ++v) {
                float base = std::pow(v / 255.0f, fGam) * 255.0f;
                float r = ((base - 128.0f) * fCont + 128.0f + fExp + fTemp) * linFade;
                float g = ((base - 128.0f) * fCont + 128.0f + fExp + fTint) * linFade;
                float b = ((base - 128.0f) * fCont + 128.0f + fExp - fTemp) * linFade;
                lutR[v] = static_cast<uint8_t>(std::clamp(r, 0.0f, 255.0f));
                lutG[v] = static_cast<uint8_t>(std::clamp(g, 0.0f, 255.0f));
                lutB[v] = static_cast<uint8_t>(std::clamp(b, 0.0f, 255.0f));
            }

            bool doSat = (fx->saturation != 100);
            NleEffectType fxType = fx->effectType;
            float cx = outW * 0.5f, cy = outH * 0.5f, invMaxD2 = 1.0f / std::max(1.0f, cx * cx + cy * cy);

            for (int y = 0; y < outH; ++y) {
                for (int x = 0; x < outW; ++x) {
                    int sx = (fxType == NleEffectType::Pixelate) ? (x & ~7) : x;
                    int sy = (fxType == NleEffectType::Pixelate) ? (y & ~7) : y;
                    size_t sIdx = (static_cast<size_t>(sy) * outW + sx) * 3;
                    size_t dIdx = (static_cast<size_t>(y) * outW + x) * 3;

                    float r = lutR[dst[sIdx + 0]];
                    float g = lutG[dst[sIdx + 1]];
                    float b = lutB[dst[sIdx + 2]];

                    if (doSat) {
                        float l = 0.299f * r + 0.587f * g + 0.114f * b;
                        r = l + (r - l) * fSat;
                        g = l + (g - l) * fSat;
                        b = l + (b - l) * fSat;
                    }

                    if (fxType != NleEffectType::None && fxType != NleEffectType::LinearBlend) {
                        float fr = r, fg = g, fb = b;
                        if (fxType == NleEffectType::Grayscale) { fr = fg = fb = 0.299f * r + 0.587f * g + 0.114f * b; }
                        else if (fxType == NleEffectType::Sepia) {
                            fr = 0.393f * r + 0.769f * g + 0.189f * b;
                            fg = 0.349f * r + 0.686f * g + 0.168f * b;
                            fb = 0.272f * r + 0.534f * g + 0.131f * b;
                        }
                        else if (fxType == NleEffectType::Invert) { fr = 255.0f - r; fg = 255.0f - g; fb = 255.0f - b; }
                        else if (fxType == NleEffectType::Vignette) {
                            float dx = x - cx, dy = y - cy;
                            float vig = std::clamp(1.0f - 0.75f * ((dx * dx + dy * dy) * invMaxD2), 0.15f, 1.0f);
                            fr *= vig; fg *= vig; fb *= vig;
                        }
                        else if (fxType == NleEffectType::Scanlines && (y % 2 == 1)) {
                            fr *= 0.55f; fg *= 0.55f; fb *= 0.55f;
                        }
                        r = r * (1.0f - fxWeight) + fr * fxWeight;
                        g = g * (1.0f - fxWeight) + fg * fxWeight;
                        b = b * (1.0f - fxWeight) + fb * fxWeight;
                    }

                    dst[dIdx + 0] = static_cast<uint8_t>(std::clamp(r, 0.0f, 255.0f));
                    dst[dIdx + 1] = static_cast<uint8_t>(std::clamp(g, 0.0f, 255.0f));
                    dst[dIdx + 2] = static_cast<uint8_t>(std::clamp(b, 0.0f, 255.0f));
                }
            }
        }
    }

    m_displayBmp = wxBitmap(comp);
}

const std::vector<int16_t>* VideoCanvas::GetOrDecodeAudio(const std::filesystem::path& path) {
    if (path.empty() || !std::filesystem::exists(path)) return m_audioPcm.empty() ? nullptr : &m_audioPcm;
    std::string key = path.string();
    auto it = m_audioCache.find(key);
    if (it != m_audioCache.end()) return &it->second;

    std::vector<int16_t> pcm;
    AVFormatContext* fmt = nullptr;
    if (avformat_open_input(&fmt, key.c_str(), nullptr, nullptr) < 0) return nullptr;
    if (avformat_find_stream_info(fmt, nullptr) < 0) { avformat_close_input(&fmt); return nullptr; }

    int aIdx = -1;
    for (unsigned int i = 0; i < fmt->nb_streams; ++i) {
        if (fmt->streams[i]->codecpar->codec_type == AVMEDIA_TYPE_AUDIO) { aIdx = static_cast<int>(i); break; }
    }
    if (aIdx >= 0) {
        const AVCodec* codec = avcodec_find_decoder(fmt->streams[aIdx]->codecpar->codec_id);
        if (codec) {
            AVCodecContext* actx = avcodec_alloc_context3(codec);
            avcodec_parameters_to_context(actx, fmt->streams[aIdx]->codecpar);
            if (avcodec_open2(actx, codec, nullptr) >= 0) {
                AVChannelLayout outLayout = AV_CHANNEL_LAYOUT_STEREO;
                SwrContext* swr = nullptr;
                swr_alloc_set_opts2(&swr, &outLayout, AV_SAMPLE_FMT_S16, AUDIO_RATE,
                    &actx->ch_layout, actx->sample_fmt, actx->sample_rate, 0, nullptr);
                swr_init(swr);
                AVPacket* pkt = av_packet_alloc();
                AVFrame* frm = av_frame_alloc();
                while (av_read_frame(fmt, pkt) >= 0) {
                    if (pkt->stream_index == aIdx && avcodec_send_packet(actx, pkt) >= 0) {
                        while (avcodec_receive_frame(actx, frm) >= 0) {
                            int outSamples = av_rescale_rnd(swr_get_delay(swr, actx->sample_rate) + frm->nb_samples, AUDIO_RATE, actx->sample_rate, AV_ROUND_UP);
                            size_t oldSz = pcm.size();
                            pcm.resize(oldSz + static_cast<size_t>(outSamples) * AUDIO_CH);
                            uint8_t* outPtr = reinterpret_cast<uint8_t*>(pcm.data() + oldSz);
                            int conv = swr_convert(swr, &outPtr, outSamples, const_cast<const uint8_t**>(frm->data), frm->nb_samples);
                            pcm.resize(oldSz + static_cast<size_t>(std::max(0, conv)) * AUDIO_CH);
                        }
                    }
                    av_packet_unref(pkt);
                }
                av_frame_free(&frm);
                av_packet_free(&pkt);
                swr_free(&swr);
                av_channel_layout_uninit(&outLayout);
            }
            avcodec_free_context(&actx);
        }
    }
    avformat_close_input(&fmt);
    auto res = m_audioCache.emplace(key, std::move(pcm));
    return res.first->second.empty() ? nullptr : &res.first->second;
}

#ifdef __WXMSW__
void VideoCanvas::StartAudioPlayback(double fromTimelineSec) {
    StopAudioPlayback();

    double totalDur = GetContentEnd();
    if (fromTimelineSec >= totalDur) return;

    size_t outFrames = static_cast<size_t>((totalDur - fromTimelineSec) * AUDIO_RATE);
    m_playbackPcmBuffer.assign(outFrames * AUDIO_CH, 0);

    std::vector<const NleClip*> audioClips;
    for (const auto& c : m_state.clips) {
        if (c.trackIndex < 0 || c.trackIndex >= static_cast<int>(m_state.tracks.size())) continue;
        if (m_state.tracks[c.trackIndex].type != NleTrackType::Audio || m_state.tracks[c.trackIndex].muted) continue;
        if (c.TimelineEnd() <= fromTimelineSec) continue;
        audioClips.push_back(&c);
    }
    std::sort(audioClips.begin(), audioClips.end(), [](const NleClip* a, const NleClip* b) {
        return a->trackIndex < b->trackIndex;
        });

    for (const NleClip* c : audioClips) {
        const std::vector<int16_t>* srcPcm = GetOrDecodeAudio(c->sourcePath.empty() ? m_sourcePath : c->sourcePath);
        if (!srcPcm || srcPcm->empty()) continue;
        size_t srcTotalFrames = srcPcm->size() / AUDIO_CH;

        double segStart = std::max(fromTimelineSec, c->timelineStart);
        double segEnd = std::min(totalDur, c->TimelineEnd());
        float vol = c->volume / 100.0f;
        float panL = c->balance > 0 ? (1.0f - c->balance / 100.0f) : 1.0f;
        float panR = c->balance < 0 ? (1.0f + c->balance / 100.0f) : 1.0f;

        size_t dstStartF = static_cast<size_t>((segStart - fromTimelineSec) * AUDIO_RATE);
        size_t dstEndF = std::min(outFrames, static_cast<size_t>((segEnd - fromTimelineSec) * AUDIO_RATE));
        double speed = std::max(1, c->speedPct) / 100.0;

        for (size_t f = dstStartF; f < dstEndF; ++f) {
            double tlT = fromTimelineSec + static_cast<double>(f) / AUDIO_RATE;
            double localT = tlT - c->timelineStart;
            double srcT = c->reverse ? (c->srcEnd - localT * speed) : (c->srcStart + localT * speed);
            size_t sf = static_cast<size_t>(std::clamp(srcT, 0.0, static_cast<double>(srcTotalFrames - 1) / AUDIO_RATE) * AUDIO_RATE);
            if (sf >= srcTotalFrames) continue;

            float fade = 1.0f;
            if (c->fadeIn > 0.01 && localT < c->fadeIn) fade = static_cast<float>(localT / c->fadeIn);
            double rem = c->TimelineEnd() - tlT;
            if (c->fadeOut > 0.01 && rem < c->fadeOut) fade = std::min(fade, static_cast<float>(rem / c->fadeOut));

            int32_t l = static_cast<int32_t>((*srcPcm)[sf * 2] * vol * panL * fade);
            int32_t r = static_cast<int32_t>((*srcPcm)[sf * 2 + 1] * vol * panR * fade);
            m_playbackPcmBuffer[f * 2] = static_cast<int16_t>(std::clamp(l, -32768, 32767));
            m_playbackPcmBuffer[f * 2 + 1] = static_cast<int16_t>(std::clamp(r, -32768, 32767));
        }
    }

    WAVEFORMATEX wfx = {};
    wfx.wFormatTag = WAVE_FORMAT_PCM;
    wfx.nChannels = AUDIO_CH;
    wfx.nSamplesPerSec = AUDIO_RATE;
    wfx.wBitsPerSample = 16;
    wfx.nBlockAlign = AUDIO_CH * 2;
    wfx.nAvgBytesPerSec = AUDIO_RATE * wfx.nBlockAlign;

    if (waveOutOpen(&m_hWaveOut, WAVE_MAPPER, &wfx, 0, 0, CALLBACK_NULL) == MMSYSERR_NOERROR) {
        m_waveHdr = {};
        m_waveHdr.lpData = reinterpret_cast<LPSTR>(m_playbackPcmBuffer.data());
        m_waveHdr.dwBufferLength = static_cast<DWORD>(m_playbackPcmBuffer.size() * sizeof(int16_t));
        waveOutPrepareHeader(m_hWaveOut, &m_waveHdr, sizeof(WAVEHDR));
        waveOutWrite(m_hWaveOut, &m_waveHdr, sizeof(WAVEHDR));
    }
}

void VideoCanvas::StopAudioPlayback() {
    if (m_hWaveOut) {
        waveOutReset(m_hWaveOut);
        waveOutUnprepareHeader(m_hWaveOut, &m_waveHdr, sizeof(WAVEHDR));
        waveOutClose(m_hWaveOut);
        m_hWaveOut = nullptr;
    }
    m_playbackPcmBuffer.clear();
}
#endif

void VideoCanvas::Play() {
    if (!m_isLoaded || m_isPlaying) return;
    if (m_markInSec >= 0.0 && m_markOutSec > m_markInSec) {
        if (m_currentTime < m_markInSec || m_currentTime >= m_markOutSec - 0.02) m_currentTime = m_markInSec;
    }
    else if (m_currentTime >= GetContentEnd() - 0.02) {
        m_currentTime = 0.0;
    }
    m_isPlaying = true;
    m_playStartWallMs = wxGetLocalTimeMillis();
    m_playStartTimelineSec = m_currentTime;
#ifdef __WXMSW__
    StartAudioPlayback(m_currentTime);
#endif
    m_playTimer.Start(std::max(16, static_cast<int>(1000.0 / std::max(1.0, m_meta.fps))));
    if (cb_OnPlaybackStateChanged) cb_OnPlaybackStateChanged();
}

void VideoCanvas::Pause() {
    if (!m_isPlaying) return;
    m_isPlaying = false;
    m_playTimer.Stop();
#ifdef __WXMSW__
    StopAudioPlayback();
#endif
    if (cb_OnPlaybackStateChanged) cb_OnPlaybackStateChanged();
}

void VideoCanvas::Stop() {
    Pause();
    if (m_isLoaded) SeekTimeline(m_markInSec >= 0.0 ? m_markInSec : 0.0);
}

void VideoCanvas::TogglePlay() {
    if (m_isPlaying) Pause();
    else Play();
}

void VideoCanvas::SeekTimeline(double timelineSec) {
    if (!m_isLoaded) return;
    m_currentTime = std::clamp(timelineSec, 0.0, GetTimelineDuration());
    RenderCurrentViewportFrame();
    Refresh(false);
}

void VideoCanvas::StepFrames(int deltaFrames) {
    if (!m_isLoaded) return;
    if (m_isPlaying) Pause();
    SeekTimeline(m_currentTime + static_cast<double>(deltaFrames) / std::max(1.0, m_meta.fps));
}

void VideoCanvas::OnTimer(wxTimerEvent&) {
    if (!m_isPlaying || !m_isLoaded) return;
    double target = m_playStartTimelineSec + (wxGetLocalTimeMillis() - m_playStartWallMs).ToDouble() / 1000.0;

    if (m_markInSec >= 0.0 && m_markOutSec > m_markInSec && target >= m_markOutSec) {
        m_currentTime = m_markInSec;
        m_playStartWallMs = wxGetLocalTimeMillis();
        m_playStartTimelineSec = m_markInSec;
#ifdef __WXMSW__
        StartAudioPlayback(m_markInSec);
#endif
        RenderCurrentViewportFrame();
        Refresh(false);
        return;
    }

    if (target >= GetContentEnd()) {
        m_currentTime = GetContentEnd();
        Pause();
        Refresh(false);
        return;
    }
    m_currentTime = target;
    RenderCurrentViewportFrame();
    Refresh(false);
}

// ============================================================================
// TRACK & CLIP OPERATIONS
// ============================================================================

void VideoCanvas::AddTrack(NleTrackType type) {
    VideoTimelineState oldSt = m_state;
    int count = 1;
    for (const auto& t : m_state.tracks) if (t.type == type) count++;
    std::string prefix = (type == NleTrackType::Video) ? "V" : (type == NleTrackType::Audio ? "A" : "FX");

    int insertIdx = static_cast<int>(m_state.tracks.size());
    if (type == NleTrackType::Effect) {
        insertIdx = 0;
    }
    else if (type == NleTrackType::Video) {
        insertIdx = 0;
        while (insertIdx < static_cast<int>(m_state.tracks.size()) &&
            m_state.tracks[insertIdx].type == NleTrackType::Effect) {
            insertIdx++;
        }
    }

    for (auto& c : m_state.clips) {
        if (c.trackIndex >= insertIdx) c.trackIndex++;
    }

    m_state.tracks.insert(m_state.tracks.begin() + insertIdx,
        { m_state.nextTrackId++, type, prefix + std::to_string(count), false, false });
    m_selectedTrack = insertIdx;
    ClampTrackScrollY();
    if (cb_OnEditCommitted) cb_OnEditCommitted(oldSt, m_state, "Přidat stopu " + prefix + std::to_string(count));
    Refresh(false);
}

void VideoCanvas::RemoveSelectedTrack() {
    if (m_state.tracks.size() <= 1 || m_selectedTrack < 0 || m_selectedTrack >= static_cast<int>(m_state.tracks.size())) return;
    VideoTimelineState oldSt = m_state;
    m_state.clips.erase(std::remove_if(m_state.clips.begin(), m_state.clips.end(),
        [this](const NleClip& c) { return c.trackIndex == m_selectedTrack; }), m_state.clips.end());
    for (auto& c : m_state.clips) if (c.trackIndex > m_selectedTrack) c.trackIndex--;
    m_state.tracks.erase(m_state.tracks.begin() + m_selectedTrack);
    m_selectedTrack = std::clamp(m_selectedTrack, 0, static_cast<int>(m_state.tracks.size()) - 1);
    ClampTrackScrollY();
    if (cb_OnEditCommitted) cb_OnEditCommitted(oldSt, m_state, "Smazat stopu");
    RenderCurrentViewportFrame();
    Refresh(false);
}

void VideoCanvas::MoveSelectedTrack(int delta) {
    int target = m_selectedTrack + delta;
    if (target < 0 || target >= static_cast<int>(m_state.tracks.size())) return;
    VideoTimelineState oldSt = m_state;
    std::swap(m_state.tracks[m_selectedTrack], m_state.tracks[target]);
    for (auto& c : m_state.clips) {
        if (c.trackIndex == m_selectedTrack) c.trackIndex = target;
        else if (c.trackIndex == target) c.trackIndex = m_selectedTrack;
    }
    m_selectedTrack = target;
    if (cb_OnEditCommitted) cb_OnEditCommitted(oldSt, m_state, "Posunout stopu");
    RenderCurrentViewportFrame();
    Refresh(false);
}

void VideoCanvas::AddClipToSelectedTrack(const std::filesystem::path& mediaPath) {
    AddClipToTrack(mediaPath, m_selectedTrack, m_currentTime);
}

void VideoCanvas::HandleDroppedMedia(const std::filesystem::path& mediaPath, wxCoord dropX, wxCoord dropY) {
    if (!m_isLoaded || !std::filesystem::exists(mediaPath)) return;
    wxSize sz = GetClientSize();
    int tlY = std::max(80, sz.GetHeight() - GetTimelineHeight());
    int trackIdx = (m_isEditMode && dropY >= tlY + RULER_HEIGHT)
        ? (dropY - (tlY + RULER_HEIGHT + 4) + m_tlScrollY) / m_trackRowH
        : m_selectedTrack;
    trackIdx = std::clamp(trackIdx, 0, std::max(0, static_cast<int>(m_state.tracks.size()) - 1));
    double dropT = (m_isEditMode && dropX >= TRACK_LABEL_W) ? XToTimelineSec(dropX) : m_currentTime;
    AddClipToTrack(mediaPath, trackIdx, dropT);
}

void VideoCanvas::AddClipToTrack(const std::filesystem::path& mediaPath, int targetTrackIdx, double atTimeSec) {
    if (targetTrackIdx < 0 || targetTrackIdx >= static_cast<int>(m_state.tracks.size())) return;
    VideoTimelineState oldSt = m_state;

    double clipDur = m_meta.durationSec;
    if (ClipDecoder* d = GetOrOpenDecoder(mediaPath)) clipDur = std::max(0.5, d->durationSec);

    NleClip c;
    c.id = m_state.nextClipId++;
    c.trackIndex = targetTrackIdx;
    c.name = mediaPath.filename().string();
    c.sourcePath = mediaPath;
    c.timelineStart = std::max(0.0, atTimeSec);
    c.srcStart = 0.0;
    c.srcEnd = clipDur;
    if (m_state.tracks[targetTrackIdx].type == NleTrackType::Video) {
        c.thumbBmp = ExtractQuickThumb(mediaPath);
    }

    if (m_state.tracks[targetTrackIdx].type == NleTrackType::Video) {
        int videoRank = 0;
        for (int i = static_cast<int>(m_state.tracks.size()) - 1; i >= 0; --i) {
            if (m_state.tracks[i].type == NleTrackType::Video) {
                if (i == targetTrackIdx) break;
                videoRank++;
            }
        }
        int audioTrackIdx = -1, aSeen = 0;
        for (int i = 0; i < static_cast<int>(m_state.tracks.size()); ++i) {
            if (m_state.tracks[i].type == NleTrackType::Audio) {
                if (aSeen == videoRank) { audioTrackIdx = i; break; }
                aSeen++;
            }
        }
        if (audioTrackIdx < 0) {
            m_state.tracks.push_back({ m_state.nextTrackId++, NleTrackType::Audio, "A" + std::to_string(aSeen + 1), false, false });
            audioTrackIdx = static_cast<int>(m_state.tracks.size()) - 1;
        }
        NleClip aClip = c;
        aClip.id = m_state.nextClipId++;
        aClip.trackIndex = audioTrackIdx;
        aClip.thumbBmp = wxNullBitmap;
        aClip.linkedClipId = c.id;
        c.linkedClipId = aClip.id;
        m_state.clips.push_back(aClip);
    }

    m_state.clips.push_back(c);
    m_selectedTrack = targetTrackIdx;
    m_selectedClipId = c.id;
    m_selectedClipIds = { c.id };
    if (cb_OnEditCommitted) cb_OnEditCommitted(oldSt, m_state, "Přidat klip: " + c.name);
    RenderCurrentViewportFrame();
    Refresh(false);
}

void VideoCanvas::AddEffectClipAtPlayhead(NleEffectType fxType, const std::string& label) {
    VideoTimelineState oldSt = m_state;
    int fxTrackIdx = -1;
    if (m_selectedTrack >= 0 && m_selectedTrack < static_cast<int>(m_state.tracks.size()) &&
        m_state.tracks[m_selectedTrack].type == NleTrackType::Effect) {
        fxTrackIdx = m_selectedTrack;
    }
    else {
        for (size_t i = 0; i < m_state.tracks.size(); ++i) {
            if (m_state.tracks[i].type == NleTrackType::Effect) { fxTrackIdx = static_cast<int>(i); break; }
        }
    }
    if (fxTrackIdx < 0) {
        for (auto& c : m_state.clips) c.trackIndex++;
        m_state.tracks.insert(m_state.tracks.begin(), { m_state.nextTrackId++, NleTrackType::Effect, "FX1", false, false });
        fxTrackIdx = 0;
    }

    NleClip fx;
    fx.id = m_state.nextClipId++;
    fx.trackIndex = fxTrackIdx;
    fx.isEffectClip = true;
    fx.effectType = fxType;
    fx.name = label;
    fx.timelineStart = m_currentTime;
    fx.srcStart = 0.0;
    fx.srcEnd = std::min(2.0, std::max(0.5, GetTimelineDuration() - m_currentTime));
    m_state.clips.push_back(fx);
    m_selectedTrack = fxTrackIdx;
    m_selectedClipId = fx.id;
    m_selectedClipIds = { fx.id };
    if (cb_OnEditCommitted) cb_OnEditCommitted(oldSt, m_state, "Přidat efekt: " + label);
    RenderCurrentViewportFrame();
    Refresh(false);
}

bool VideoCanvas::SplitAtTime(double timelineSec, int specificClipId) {
    if (!m_isLoaded || !m_isEditMode) return false;
    VideoTimelineState oldSt = m_state;
    bool didSplit = false;

    std::vector<int> targets;
    if (specificClipId >= 0) {
        targets.push_back(specificClipId);
        if (NleClip* c = FindClipById(specificClipId)) {
            if (c->linkedClipId >= 0) targets.push_back(c->linkedClipId);
        }
    }
    else {
        for (const auto& c : m_state.clips) {
            if (timelineSec > c.timelineStart + 0.05 && timelineSec < c.TimelineEnd() - 0.05) targets.push_back(c.id);
        }
    }

    std::vector<NleClip> added;
    for (int id : targets) {
        NleClip* c = FindClipById(id);
        if (!c || timelineSec <= c->timelineStart + 0.05 || timelineSec >= c->TimelineEnd() - 0.05) continue;
        double splitRatio = (timelineSec - c->timelineStart) / c->Duration();
        double splitSrc = c->srcStart + (c->srcEnd - c->srcStart) * splitRatio;

        NleClip right = *c;
        right.id = m_state.nextClipId++;
        right.timelineStart = timelineSec;
        right.srcStart = splitSrc;
        right.linkedClipId = -1;

        c->srcEnd = splitSrc;
        added.push_back(right);
        didSplit = true;
    }

    if (added.size() == 2) {
        added[0].linkedClipId = added[1].id;
        added[1].linkedClipId = added[0].id;
    }
    for (const auto& r : added) m_state.clips.push_back(r);

    if (didSplit) {
        if (cb_OnEditCommitted) cb_OnEditCommitted(oldSt, m_state, "Rozdělit klip (Žiletka)");
        Refresh(false);
    }
    return didSplit;
}

bool VideoCanvas::MarkInAtPlayhead() {
    if (!m_isLoaded) return false;
    m_markInSec = m_currentTime;
    if (m_markOutSec >= 0.0 && m_markOutSec < m_markInSec) m_markOutSec = -1.0;
    if (cb_OnSelectionChanged) cb_OnSelectionChanged();
    Refresh(false);
    return true;
}

bool VideoCanvas::MarkOutAtPlayhead() {
    if (!m_isLoaded) return false;
    m_markOutSec = m_currentTime;
    if (m_markInSec >= 0.0 && m_markInSec > m_markOutSec) m_markInSec = -1.0;
    if (cb_OnSelectionChanged) cb_OnSelectionChanged();
    Refresh(false);
    return true;
}

bool VideoCanvas::DeleteSelectedClip() {
    NleClip* c = GetSelectedClip();
    if (!c || !m_isEditMode) return false;
    VideoTimelineState oldSt = m_state;
    int delId1 = c->id;
    int delId2 = c->linkedClipId;
    m_state.clips.erase(std::remove_if(m_state.clips.begin(), m_state.clips.end(),
        [delId1, delId2](const NleClip& x) { return x.id == delId1 || (delId2 >= 0 && x.id == delId2); }), m_state.clips.end());
    m_selectedClipId = m_state.clips.empty() ? -1 : m_state.clips.front().id;
    m_selectedClipIds.clear();
    if (m_selectedClipId >= 0) m_selectedClipIds.insert(m_selectedClipId);
    if (cb_OnEditCommitted) cb_OnEditCommitted(oldSt, m_state, "Smazat klip");
    RenderCurrentViewportFrame();
    Refresh(false);
    return true;
}

bool VideoCanvas::LinkSelectedClips() {
    NleClip* c = GetSelectedClip();
    if (!c || !m_isEditMode || c->linkedClipId >= 0) return false;
    NleTrackType myType = m_state.tracks[c->trackIndex].type;
    NleTrackType wantType = (myType == NleTrackType::Video) ? NleTrackType::Audio : NleTrackType::Video;
    for (auto& other : m_state.clips) {
        if (other.id == c->id || other.linkedClipId >= 0) continue;
        if (m_state.tracks[other.trackIndex].type == wantType && std::abs(other.timelineStart - c->timelineStart) < 0.25) {
            VideoTimelineState oldSt = m_state;
            c->linkedClipId = other.id;
            other.linkedClipId = c->id;
            if (cb_OnEditCommitted) cb_OnEditCommitted(oldSt, m_state, "Propojit video a zvuk");
            Refresh(false);
            return true;
        }
    }
    return false;
}

bool VideoCanvas::UnlinkSelectedClip() {
    NleClip* c = GetSelectedClip();
    if (!c || !m_isEditMode || c->linkedClipId < 0) return false;
    VideoTimelineState oldSt = m_state;
    if (NleClip* other = FindClipById(c->linkedClipId)) other->linkedClipId = -1;
    c->linkedClipId = -1;
    if (cb_OnEditCommitted) cb_OnEditCommitted(oldSt, m_state, "Rozpojit video a zvuk");
    Refresh(false);
    return true;
}

bool VideoCanvas::QuickFadeIn() {
    NleClip* c = GetSelectedClip();
    if (!c || !m_isEditMode) return false;
    VideoTimelineState oldSt = m_state;
    c->fadeIn = (c->fadeIn > 0.01) ? 0.0 : 0.5;
    if (NleClip* lnk = FindClipById(c->linkedClipId)) lnk->fadeIn = c->fadeIn;
    if (cb_OnEditCommitted) cb_OnEditCommitted(oldSt, m_state, "Fade In");
    RenderCurrentViewportFrame();
    Refresh(false);
    return true;
}

bool VideoCanvas::QuickFadeOut() {
    NleClip* c = GetSelectedClip();
    if (!c || !m_isEditMode) return false;
    VideoTimelineState oldSt = m_state;
    c->fadeOut = (c->fadeOut > 0.01) ? 0.0 : 0.5;
    if (NleClip* lnk = FindClipById(c->linkedClipId)) lnk->fadeOut = c->fadeOut;
    if (cb_OnEditCommitted) cb_OnEditCommitted(oldSt, m_state, "Fade Out");
    RenderCurrentViewportFrame();
    Refresh(false);
    return true;
}

bool VideoCanvas::ReplaceAudioTrack(const std::filesystem::path& audioPath) {
    if (!m_isLoaded || !DecodeAudioTrack(audioPath)) return false;
    VideoTimelineState oldSt = m_state;
    for (auto& c : m_state.clips) {
        if (m_state.tracks[c.trackIndex].type == NleTrackType::Audio) {
            c.sourcePath = audioPath;
            c.name = audioPath.filename().string();
        }
    }
    if (cb_OnEditCommitted) cb_OnEditCommitted(oldSt, m_state, "Nahradit zvuk");
    Refresh(false);
    return true;
}

bool VideoCanvas::DetachAudioFromSelected() { return UnlinkSelectedClip(); }

void VideoCanvas::SetState(const VideoTimelineState& state, bool reloadAudio) {
    if (m_isPlaying) Pause();
    m_state = state;
    ClampTrackScrollY();
    if (reloadAudio && !m_sourcePath.empty()) DecodeAudioTrack(m_sourcePath);
    RenderCurrentViewportFrame();
    Refresh(false);
}

// ============================================================================
// TIMELINE ZOOM / SCROLL & PAINTING
// ============================================================================

wxString VideoCanvas::FormatTimecode(double sec) const {
    int mins = static_cast<int>(sec) / 60;
    return wxString::Format("%02d:%05.2f", mins, sec - mins * 60);
}

double VideoCanvas::SnapTime(double t, int ignoreClipId) const {
    if (!m_snapEnabled) return t;
    double tol = 10.0 / std::max(5.0, m_pxPerSec);
    if (std::abs(t - m_currentTime) < tol) return m_currentTime;
    if (m_markInSec >= 0.0 && std::abs(t - m_markInSec) < tol) return m_markInSec;
    if (m_markOutSec >= 0.0 && std::abs(t - m_markOutSec) < tol) return m_markOutSec;

    int ignoreLinked = -1;
    if (ignoreClipId >= 0) {
        for (const auto& c : m_state.clips) {
            if (c.id == ignoreClipId) { ignoreLinked = c.linkedClipId; break; }
        }
    }

    for (const auto& c : m_state.clips) {
        if (c.id == ignoreClipId || (ignoreLinked >= 0 && c.id == ignoreLinked)) continue;
        if (std::abs(t - c.timelineStart) < tol) return c.timelineStart;
        if (std::abs(t - c.TimelineEnd()) < tol) return c.TimelineEnd();
    }
    return t;
}

double VideoCanvas::GetVisibleWindowSec() const {
    wxSize sz = GetClientSize();
    int trackW = std::max(100, sz.GetWidth() - TRACK_LABEL_W - VSCROLLBAR_W - 6);
    return std::max(0.25, static_cast<double>(trackW) / std::max(5.0, m_pxPerSec));
}

void VideoCanvas::ClampTimelineScroll() {
    m_tlScrollSec = std::max(0.0, m_tlScrollSec);
}

double VideoCanvas::XToTimelineSec(int mouseX) const {
    return std::max(0.0, m_tlScrollSec + static_cast<double>(mouseX - TRACK_LABEL_W) / std::max(5.0, m_pxPerSec));
}

int VideoCanvas::TimelineSecToX(double sec, int trackX, int /*trackW*/) const {
    return trackX + static_cast<int>(std::round((sec - m_tlScrollSec) * m_pxPerSec));
}

// Renders the scaled/panned video viewport, HUD status bar, and (in Edit Mode) the multi-track NLE timeline.
void VideoCanvas::OnPaint(wxPaintEvent&) {
    wxAutoBufferedPaintDC dc(this);
    wxSize sz = GetClientSize();
    dc.SetBrush(wxBrush(wxColour(24, 24, 26)));
    dc.SetPen(*wxTRANSPARENT_PEN);
    dc.DrawRectangle(0, 0, sz.GetWidth(), sz.GetHeight());

    if (!m_isLoaded) {
        dc.SetTextForeground(wxColour(140, 140, 145));
        wxString msg = L"Vyberte .avi nebo .mp4 soubor ve stromu projektu";
        wxSize ts = dc.GetTextExtent(msg);
        dc.DrawText(msg, (sz.GetWidth() - ts.GetWidth()) / 2, (sz.GetHeight() - ts.GetHeight()) / 2);
        return;
    }

    int tlH = GetTimelineHeight();
    int viewH = std::max(80, sz.GetHeight() - tlH);

    // 1. Video Viewport
    dc.SetClippingRegion(0, 0, sz.GetWidth(), viewH);
    if (m_displayBmp.IsOk()) {
        double fitScale = std::min(
            static_cast<double>(sz.GetWidth() - 20) / std::max(1, m_displayBmp.GetWidth()),
            static_cast<double>(viewH - 30) / std::max(1, m_displayBmp.GetHeight()));
        double scale = fitScale * m_viewZoom;
        int drawW = std::max(1, static_cast<int>(m_displayBmp.GetWidth() * scale));
        int drawH = std::max(1, static_cast<int>(m_displayBmp.GetHeight() * scale));
        int drawX = (sz.GetWidth() - drawW) / 2 + static_cast<int>(m_viewPanX);
        int drawY = (viewH - 22 - drawH) / 2 + 4 + static_cast<int>(m_viewPanY);

        if (drawW == m_displayBmp.GetWidth() && drawH == m_displayBmp.GetHeight()) {
            dc.DrawBitmap(m_displayBmp, drawX, drawY, false);
        }
        else {
            wxImage scaled = m_displayBmp.ConvertToImage().Scale(drawW, drawH, wxIMAGE_QUALITY_NEAREST);
            dc.DrawBitmap(wxBitmap(scaled), drawX, drawY, false);
        }
    }
    dc.DestroyClippingRegion();

    // HUD
    dc.SetFont(wxFont(9, wxFONTFAMILY_TELETYPE, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD));
    dc.SetTextForeground(wxColour(220, 220, 225));
    dc.DrawText(wxString::Format("%s / %s  |  %dx%d @ %.1f fps  |  Zoom %.0f%%  |  %s%s",
        FormatTimecode(m_currentTime), FormatTimecode(GetTimelineDuration()),
        m_meta.width, m_meta.height, m_meta.fps, m_viewZoom * 100.0f,
        m_isEditMode ? L"[EDIT]" : L"[PREVIEW]",
        m_isEditMode ? (m_toolMode == 1 ? L"  [RAZOR]" : L"  [SELECT]") : L""), 10, viewH - 20);

    if (!m_isEditMode) return;

    // 2. Multi-Track Timeline
    int tlY = viewH;
    dc.SetBrush(wxBrush(wxColour(30, 30, 34)));
    dc.SetPen(wxPen(wxColour(55, 55, 62), 1));
    dc.DrawRectangle(0, tlY, sz.GetWidth(), tlH);

    int trackX = TRACK_LABEL_W;
    int trackW = std::max(10, sz.GetWidth() - TRACK_LABEL_W - VSCROLLBAR_W - 6);
    int tracksTop = tlY + RULER_HEIGHT + 4;
    int sbY = sz.GetHeight() - SCROLLBAR_H - 2;
    double totalDur = GetTimelineDuration();
    double winSec = GetVisibleWindowSec();
    ClampTrackScrollY();

    // Ruler
    dc.SetBrush(wxBrush(wxColour(40, 40, 46)));
    dc.DrawRectangle(trackX, tlY, trackW, RULER_HEIGHT);
    dc.SetFont(wxFont(8, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_NORMAL));
    dc.SetTextForeground(wxColour(170, 170, 178));
    for (int i = 0; i <= 8; ++i) {
        double t = m_tlScrollSec + (winSec * i) / 8.0;
        int x = TimelineSecToX(t, trackX, trackW);
        dc.SetPen(wxPen(wxColour(95, 95, 105), 1));
        dc.DrawLine(x, tlY + RULER_HEIGHT - 7, x, tlY + RULER_HEIGHT);
        if (i < 8) dc.DrawText(wxString::Format("%.1fs", t), x + 3, tlY + 3);
    }

    // In/Out range bar along bottom of ruler
    if (m_markInSec >= 0.0 || m_markOutSec >= 0.0) {
        double rIn = (m_markInSec >= 0.0) ? m_markInSec : 0.0;
        double rOut = (m_markOutSec >= 0.0) ? m_markOutSec : totalDur;
        int ix1 = std::clamp(TimelineSecToX(rIn, trackX, trackW), trackX, trackX + trackW);
        int ix2 = std::clamp(TimelineSecToX(rOut, trackX, trackW), trackX, trackX + trackW);
        if (ix2 > ix1) {
            dc.SetBrush(wxBrush(wxColour(90, 180, 255)));
            dc.SetPen(*wxTRANSPARENT_PEN);
            dc.DrawRectangle(ix1, tlY + RULER_HEIGHT - 5, ix2 - ix1, 5);
            dc.SetPen(wxPen(wxColour(160, 220, 255), 2));
            dc.DrawLine(ix1, tlY + RULER_HEIGHT - 10, ix1, tlY + RULER_HEIGHT);
            dc.DrawLine(ix2, tlY + RULER_HEIGHT - 10, ix2, tlY + RULER_HEIGHT);
        }
    }

    // Tracks and clips
    for (size_t ti = 0; ti < m_state.tracks.size(); ++ti) {
        const auto& tr = m_state.tracks[ti];
        int rowY = tracksTop + static_cast<int>(ti) * m_trackRowH - m_tlScrollY;
        int clipTop = std::max(tracksTop, rowY);
        int clipBot = std::min(sbY - 2, rowY + m_trackRowH - 4);
        if (clipBot <= clipTop) continue;

        bool isSelTrack = (static_cast<int>(ti) == m_selectedTrack);

        dc.SetClippingRegion(0, clipTop, trackX, clipBot - clipTop);
        dc.SetBrush(wxBrush(isSelTrack ? wxColour(52, 54, 62) : wxColour(36, 36, 42)));
        dc.SetPen(wxPen(wxColour(60, 60, 68), 1));
        dc.DrawRectangle(2, rowY, TRACK_LABEL_W - 6, m_trackRowH - 4);

        dc.SetTextForeground(tr.type == NleTrackType::Video ? wxColour(130, 190, 255)
            : (tr.type == NleTrackType::Audio ? wxColour(110, 225, 150) : wxColour(220, 140, 255)));
        dc.DrawText(tr.name, 8, rowY + 11);

        int btnX = TRACK_LABEL_W - 32;
        bool activeFlag = (tr.type == NleTrackType::Audio) ? tr.muted : tr.hidden;
        dc.SetBrush(wxBrush(activeFlag ? wxColour(200, 60, 60) : wxColour(55, 55, 62)));
        dc.SetPen(wxPen(wxColour(95, 95, 105), 1));
        dc.DrawRoundedRectangle(btnX, rowY + 8, 22, 22, 3);
        dc.SetTextForeground(*wxWHITE);
        dc.DrawText((tr.type == NleTrackType::Audio) ? "M" : "H", btnX + 6, rowY + 12);
        dc.DestroyClippingRegion();

        dc.SetClippingRegion(trackX, clipTop, trackW, clipBot - clipTop);
        dc.SetBrush(wxBrush(wxColour(26, 26, 30)));
        dc.SetPen(wxPen(wxColour(45, 45, 52), 1));
        dc.DrawRectangle(trackX, rowY, trackW, m_trackRowH - 4);

        for (const auto& c : m_state.clips) {
            if (c.trackIndex != static_cast<int>(ti)) continue;
            int x1 = TimelineSecToX(c.timelineStart, trackX, trackW);
            int x2 = TimelineSecToX(c.TimelineEnd(), trackX, trackW);
            int cw = std::max(6, x2 - x1 - 1);
            bool isSel = IsClipSelected(c.id);

            wxColour fill = (tr.type == NleTrackType::Video) ? wxColour(42, 85, 142)
                : (tr.type == NleTrackType::Audio ? wxColour(32, 92, 62) : wxColour(110, 52, 138));
            if (isSel) fill = fill.ChangeLightness(125);

            dc.SetBrush(wxBrush(fill));
            dc.SetPen(wxPen(isSel ? wxColour(255, 220, 80) : wxColour(110, 150, 200), isSel ? 2 : 1));
            dc.DrawRoundedRectangle(x1, rowY + 1, cw, m_trackRowH - 6, 3);

            int textOffX = 5;
            if (tr.type == NleTrackType::Video && c.thumbBmp.IsOk() && cw > 64) {
                dc.DrawBitmap(c.thumbBmp, x1 + 2, rowY + 2, false);
                textOffX = c.thumbBmp.GetWidth() + 6;
            }

            if (tr.type == NleTrackType::Audio && !m_waveformPeaks.empty() && !tr.muted) {
                dc.SetPen(wxPen(wxColour(115, 240, 165), 1));
                int midY = rowY + (m_trackRowH - 4) / 2;
                int maxAmp = (m_trackRowH - 12) / 2;
                for (int px = 2; px < cw - 2; ++px) {
                    size_t idx = static_cast<size_t>((static_cast<double>(px) / std::max(1, cw)) * m_waveformPeaks.size());
                    if (idx >= m_waveformPeaks.size()) idx = m_waveformPeaks.size() - 1;
                    int h = static_cast<int>(m_waveformPeaks[idx] * maxAmp);
                    dc.DrawLine(x1 + px, midY - h, x1 + px, midY + h);
                }
            }

            if (c.fadeIn > 0.01 || c.fadeOut > 0.01 || c.transitionType > 0) {
                wxGCDC gdc(dc);
                if (c.fadeIn > 0.01) {
                    int fw = std::min(cw / 2, std::max(10, static_cast<int>(c.fadeIn * m_pxPerSec)));
                    wxPoint tri[3] = { { x1, rowY + 1 },{ x1 + fw, rowY + 1 },{ x1, rowY + m_trackRowH - 5 } };
                    gdc.SetBrush(wxBrush(wxColour(255, 230, 100, 65)));
                    gdc.SetPen(wxPen(wxColour(255, 230, 100, 180), 1));
                    gdc.DrawPolygon(3, tri);
                }
                if (c.fadeOut > 0.01) {
                    int fw = std::min(cw / 2, std::max(10, static_cast<int>(c.fadeOut * m_pxPerSec)));
                    wxPoint tri[3] = { { x1 + cw, rowY + 1 },{ x1 + cw - fw, rowY + 1 },{ x1 + cw, rowY + m_trackRowH - 5 } };
                    gdc.SetBrush(wxBrush(wxColour(255, 230, 100, 65)));
                    gdc.SetPen(wxPen(wxColour(255, 230, 100, 180), 1));
                    gdc.DrawPolygon(3, tri);
                }
                if (c.transitionType > 0) {
                    int tw = std::max(14, std::min(cw, static_cast<int>(c.transitionDur * m_pxPerSec)));
                    int tx = x1 - tw / 2;
                    gdc.SetBrush(wxBrush(wxColour(235, 175, 50, 80)));
                    gdc.SetPen(wxPen(wxColour(255, 230, 140, 200), 1));
                    gdc.DrawRectangle(tx, rowY + 2, tw, m_trackRowH - 8);
                    gdc.DrawLine(tx, rowY + 2, tx + tw, rowY + m_trackRowH - 6);
                    gdc.DrawLine(tx, rowY + m_trackRowH - 6, tx + tw, rowY + 2);
                }
            }

            if (cw > 24) {
                int fInX = x1 + std::min(cw / 2, static_cast<int>(c.fadeIn * m_pxPerSec));
                int fOutX = x1 + cw - std::min(cw / 2, static_cast<int>(c.fadeOut * m_pxPerSec));
                dc.SetBrush(wxBrush(wxColour(245, 245, 250)));
                dc.SetPen(wxPen(wxColour(30, 30, 35), 1));
                dc.DrawCircle(fInX + 4, rowY + 6, 4);
                dc.DrawCircle(fOutX - 4, rowY + 6, 4);
            }

            if (c.id == m_hoverClipId || (c.id == m_selectedClipId && m_clipDragMode != ClipDragMode::None)) {
                ClipDragMode dm = (m_clipDragMode != ClipDragMode::None) ? m_clipDragMode : m_hoverDragMode;
                dc.SetPen(wxPen(wxColour(110, 255, 130), 2));
                if (dm == ClipDragMode::TrimLeft) {
                    dc.DrawLine(x1 + 2, rowY + 3, x1 + 2, rowY + m_trackRowH - 7);
                    dc.DrawLine(x1 + 2, rowY + 3, x1 + 8, rowY + 3);
                    dc.DrawLine(x1 + 2, rowY + m_trackRowH - 7, x1 + 8, rowY + m_trackRowH - 7);
                }
                else if (dm == ClipDragMode::TrimRight) {
                    int rx = x1 + cw - 2;
                    dc.DrawLine(rx, rowY + 3, rx, rowY + m_trackRowH - 7);
                    dc.DrawLine(rx, rowY + 3, rx - 6, rowY + 3);
                    dc.DrawLine(rx, rowY + m_trackRowH - 7, rx - 6, rowY + m_trackRowH - 7);
                }
            }

            dc.SetTextForeground(*wxWHITE);
            wxString lbl = wxString::Format("%s%s", c.linkedClipId >= 0 ? "[L] " : "", c.name);
            dc.DrawText(lbl, x1 + textOffX, rowY + 10);
        }

        if (m_isEditMode) {
            ClipDragMode dm = (m_clipDragMode != ClipDragMode::None) ? m_clipDragMode : m_hoverDragMode;
            int activeId = (m_clipDragMode != ClipDragMode::None) ? m_selectedClipId : m_hoverClipId;
            if (dm == ClipDragMode::RollCut && activeId >= 0) {
                for (const auto& c : m_state.clips) {
                    if (c.id == activeId && c.trackIndex == static_cast<int>(ti)) {
                        int seamX = TimelineSecToX(c.TimelineEnd(), trackX, trackW);
                        dc.SetPen(wxPen(wxColour(110, 255, 130), 2));
                        dc.DrawLine(seamX - 2, rowY + 3, seamX - 2, rowY + m_trackRowH - 7);
                        dc.DrawLine(seamX - 2, rowY + 3, seamX - 7, rowY + 3);
                        dc.DrawLine(seamX - 2, rowY + m_trackRowH - 7, seamX - 7, rowY + m_trackRowH - 7);
                        dc.DrawLine(seamX + 2, rowY + 3, seamX + 2, rowY + m_trackRowH - 7);
                        dc.DrawLine(seamX + 2, rowY + 3, seamX + 7, rowY + 3);
                        dc.DrawLine(seamX + 2, rowY + m_trackRowH - 7, seamX + 7, rowY + m_trackRowH - 7);
                        break;
                    }
                }
            }
        }
        dc.DestroyClippingRegion();
    }

    // Bottom Horizontal Timeline Scrollbar
    dc.SetBrush(wxBrush(wxColour(22, 22, 26)));
    dc.SetPen(wxPen(wxColour(55, 55, 62), 1));
    dc.DrawRectangle(trackX, sbY, trackW, SCROLLBAR_H);
    double totalSpan = std::max(totalDur + 10.0, m_tlScrollSec + winSec);
    double thumbRatio = std::clamp(winSec / totalSpan, 0.05, 1.0);
    int thumbW = std::max(24, static_cast<int>(trackW * thumbRatio));
    int thumbX = trackX + static_cast<int>((m_tlScrollSec / totalSpan) * trackW);
    dc.SetBrush(wxBrush(wxColour(85, 130, 190)));
    dc.DrawRoundedRectangle(thumbX, sbY + 2, thumbW, SCROLLBAR_H - 4, 3);

    // Right-Edge Vertical Track Scrollbar
    int maxScrollY = GetMaxTrackScrollY();
    if (maxScrollY > 0) {
        int vsbX = trackX + trackW + 2;
        int vsbH = std::max(10, sbY - tracksTop - 2);
        dc.SetBrush(wxBrush(wxColour(22, 22, 26)));
        dc.SetPen(wxPen(wxColour(55, 55, 62), 1));
        dc.DrawRectangle(vsbX, tracksTop, VSCROLLBAR_W - 2, vsbH);

        int totalH = static_cast<int>(m_state.tracks.size()) * m_trackRowH;
        int vThumbH = std::max(20, (vsbH * vsbH) / std::max(1, totalH));
        int vThumbY = tracksTop + static_cast<int>((static_cast<double>(m_tlScrollY) / maxScrollY) * (vsbH - vThumbH));
        dc.SetBrush(wxBrush(wxColour(85, 130, 190)));
        dc.DrawRoundedRectangle(vsbX + 1, vThumbY, VSCROLLBAR_W - 4, vThumbH, 3);
    }

    // Playhead
    int phX = TimelineSecToX(m_currentTime, trackX, trackW);
    if (phX >= trackX && phX <= trackX + trackW) {
        dc.SetPen(wxPen(wxColour(255, 70, 70), 2));
        dc.DrawLine(phX, tlY, phX, sbY);
        dc.SetBrush(wxBrush(wxColour(255, 70, 70)));
        wxPoint tri[3] = { { phX - 6, tlY },{ phX + 6, tlY },{ phX, tlY + 10 } };
        dc.DrawPolygon(3, tri);
    }
}

void VideoCanvas::OnSize(wxSizeEvent& event) { ClampTrackScrollY(); Refresh(false); event.Skip(); }

void VideoCanvas::OnKeyUp(wxKeyEvent& event) {
    if (event.GetKeyCode() == WXK_ALT) return;
    event.Skip();
}

void VideoCanvas::OnMouseWheel(wxMouseEvent& event) {
    if (!m_isLoaded) return;
    SetFocus();
    wxSize sz = GetClientSize();
    int tlY = std::max(80, sz.GetHeight() - GetTimelineHeight());
    bool wheelUp = (event.GetWheelRotation() > 0);

    if (!m_isEditMode || event.GetY() < tlY) {
        m_viewZoom = std::clamp(m_viewZoom * (wheelUp ? 1.15f : 0.87f), 0.25f, 6.0f);
    }
    else if (event.AltDown()) {
        double anchorT = XToTimelineSec(event.GetX());
        m_pxPerSec = std::clamp(m_pxPerSec * (wheelUp ? 1.25 : 0.8), 5.0, 600.0);
        m_tlScrollSec = anchorT - static_cast<double>(event.GetX() - TRACK_LABEL_W) / m_pxPerSec;
        ClampTimelineScroll();
    }
    else if (event.ShiftDown()) {
        m_trackRowH = std::clamp(m_trackRowH + (wheelUp ? 6 : -6), 28, 110);
        ClampTrackScrollY();
    }
    else if (event.ControlDown() || GetMaxTrackScrollY() == 0) {
        m_tlScrollSec += (wheelUp ? -0.15 : 0.15) * GetVisibleWindowSec();
        ClampTimelineScroll();
    }
    else {
        m_tlScrollY += (wheelUp ? -m_trackRowH : m_trackRowH) / 2;
        ClampTrackScrollY();
    }
    Refresh(false);
}

void VideoCanvas::OnMouseMiddleDown(wxMouseEvent& event) {
    SetFocus();
    m_isPanningView = true;
    m_lastPanPos = event.GetPosition();
    CaptureMouse();
}

void VideoCanvas::OnMouseMiddleUp(wxMouseEvent&) {
    if (m_isPanningView) {
        m_isPanningView = false;
        if (HasCapture()) ReleaseMouse();
    }
}

void VideoCanvas::OnMouseLeftDown(wxMouseEvent& event) {
    SetFocus();
    if (!m_isLoaded || !m_isEditMode) return;
    wxSize sz = GetClientSize();
    int tlY = std::max(80, sz.GetHeight() - GetTimelineHeight());
    if (event.GetY() < tlY) return;

    if (m_isPlaying) Pause();

    int sbY = sz.GetHeight() - SCROLLBAR_H - 2;
    int tracksTop = tlY + RULER_HEIGHT + 4;
    int trackW = std::max(1, sz.GetWidth() - TRACK_LABEL_W - VSCROLLBAR_W - 6);

    if (GetMaxTrackScrollY() > 0 && event.GetX() >= sz.GetWidth() - VSCROLLBAR_W - 4 &&
        event.GetY() >= tracksTop && event.GetY() < sbY) {
        m_isDraggingVScroll = true;
        CaptureMouse();
        double ratio = std::clamp(static_cast<double>(event.GetY() - tracksTop) / std::max(1, sbY - tracksTop - 2), 0.0, 1.0);
        m_tlScrollY = static_cast<int>(ratio * GetMaxTrackScrollY());
        ClampTrackScrollY();
        Refresh(false);
        return;
    }

    if (event.GetY() >= sbY - 2 && event.GetX() >= TRACK_LABEL_W) {
        m_isDraggingScroll = true;
        CaptureMouse();
        double totalSpan = std::max(GetTimelineDuration() + 10.0, m_tlScrollSec + GetVisibleWindowSec());
        double ratio = std::clamp(static_cast<double>(event.GetX() - TRACK_LABEL_W) / trackW, 0.0, 1.0);
        m_tlScrollSec = ratio * totalSpan - GetVisibleWindowSec() * 0.5;
        ClampTimelineScroll();
        Refresh(false);
        return;
    }

    if (event.GetY() < tlY + RULER_HEIGHT) {
        m_isScrubbing = true;
        CaptureMouse();
        SeekTimeline(SnapTime(XToTimelineSec(event.GetX())));
        return;
    }

    int trackIdx = (event.GetY() - tracksTop + m_tlScrollY) / m_trackRowH;
    if (trackIdx < 0 || trackIdx >= static_cast<int>(m_state.tracks.size())) return;

    if (event.GetX() < TRACK_LABEL_W) {
        m_selectedTrack = trackIdx;
        if (event.GetX() >= TRACK_LABEL_W - 34) {
            VideoTimelineState oldSt = m_state;
            auto& tr = m_state.tracks[trackIdx];
            if (tr.type == NleTrackType::Audio) tr.muted = !tr.muted;
            else tr.hidden = !tr.hidden;
            if (cb_OnEditCommitted) cb_OnEditCommitted(oldSt, m_state, "Přepnout stav stopy");
            RenderCurrentViewportFrame();
        }
        if (cb_OnSelectionChanged) cb_OnSelectionChanged();
        Refresh(false);
        return;
    }

    double clickT = XToTimelineSec(event.GetX());
    m_selectedTrack = trackIdx;

    int hitClipId = -1;
    for (const auto& c : m_state.clips) {
        if (c.trackIndex == trackIdx && clickT >= c.timelineStart && clickT <= c.TimelineEnd()) {
            hitClipId = c.id;
            break;
        }
    }

    if (hitClipId >= 0) {
        if (event.ControlDown()) {
            if (m_selectedClipIds.count(hitClipId)) m_selectedClipIds.erase(hitClipId);
            else m_selectedClipIds.insert(hitClipId);
            m_selectedClipId = hitClipId;
        }
        else {
            if (!m_selectedClipIds.count(hitClipId)) {
                m_selectedClipIds.clear();
                m_selectedClipIds.insert(hitClipId);
            }
            m_selectedClipId = hitClipId;
        }

        if (m_toolMode == 1) {
            SplitAtTime(clickT, hitClipId);
        }
        else if (m_toolMode == 0 && !event.ControlDown()) {
            NleClip* c = FindClipById(hitClipId);
            int x1 = TimelineSecToX(c->timelineStart, TRACK_LABEL_W, trackW);
            int x2 = TimelineSecToX(c->TimelineEnd(), TRACK_LABEL_W, trackW);
            int rowY = tracksTop + trackIdx * m_trackRowH - m_tlScrollY;
            int fInX = x1 + std::min((x2 - x1) / 2, static_cast<int>(c->fadeIn * m_pxPerSec));
            int fOutX = x2 - std::min((x2 - x1) / 2, static_cast<int>(c->fadeOut * m_pxPerSec));
            int tw = std::max(14, std::min(x2 - x1, static_cast<int>(c->transitionDur * m_pxPerSec)));
            int transX = x1 + tw / 2;

            m_dragStartState = m_state;
            m_dragClipOffsetSec = clickT - c->timelineStart;
            m_rollPartnerClipId = -1;

            int leftNeighborId = -1, rightNeighborId = -1;
            for (const auto& other : m_state.clips) {
                if (other.id == c->id || other.trackIndex != trackIdx) continue;
                if (std::abs(other.TimelineEnd() - c->timelineStart) < 0.06) leftNeighborId = other.id;
                if (std::abs(other.timelineStart - c->TimelineEnd()) < 0.06) rightNeighborId = other.id;
            }

            if (event.GetY() <= rowY + 13 && std::abs(event.GetX() - (fInX + 4)) <= 7) {
                m_clipDragMode = ClipDragMode::FadeIn;
            }
            else if (event.GetY() <= rowY + 13 && std::abs(event.GetX() - (fOutX - 4)) <= 7) {
                m_clipDragMode = ClipDragMode::FadeOut;
            }
            else if (c->transitionType > 0 && std::abs(event.GetX() - transX) <= 6) {
                m_clipDragMode = ClipDragMode::ResizeTransition;
            }
            else if (leftNeighborId >= 0 && std::abs(event.GetX() - x1) <= 5) {
                m_selectedClipId = leftNeighborId;
                m_rollPartnerClipId = c->id;
                m_clipDragMode = ClipDragMode::RollCut;
            }
            else if (rightNeighborId >= 0 && std::abs(event.GetX() - x2) <= 5) {
                m_rollPartnerClipId = rightNeighborId;
                m_clipDragMode = ClipDragMode::RollCut;
            }
            else if (std::abs(event.GetX() - x1) <= 12) {
                m_clipDragMode = ClipDragMode::TrimLeft;
            }
            else if (std::abs(event.GetX() - x2) <= 12) {
                m_clipDragMode = ClipDragMode::TrimRight;
            }
            else if (event.AltDown()) {
                NleClip copy = *c;
                copy.id = m_state.nextClipId++;
                copy.linkedClipId = -1;
                if (NleClip* lnk = FindClipById(c->linkedClipId)) {
                    NleClip lnkCopy = *lnk;
                    lnkCopy.id = m_state.nextClipId++;
                    lnkCopy.linkedClipId = copy.id;
                    copy.linkedClipId = lnkCopy.id;
                    m_state.clips.push_back(lnkCopy);
                }
                m_state.clips.push_back(copy);
                m_selectedClipId = copy.id;
                m_selectedClipIds = { copy.id };
                m_clipDragMode = ClipDragMode::Move;
            }
            else {
                m_clipDragMode = ClipDragMode::Move;
            }
            CaptureMouse();
        }
        if (cb_OnSelectionChanged) cb_OnSelectionChanged();
        Refresh(false);
    }
    else {
        m_isScrubbing = true;
        CaptureMouse();
        SeekTimeline(SnapTime(clickT));
    }
}

void VideoCanvas::OnMouseMove(wxMouseEvent& event) {
    if (m_isPanningView && event.MiddleIsDown()) {
        wxPoint cur = event.GetPosition();
        int dx = cur.x - m_lastPanPos.x;
        int dy = cur.y - m_lastPanPos.y;
        m_lastPanPos = cur;

        wxSize sz = GetClientSize();
        int tlY = std::max(80, sz.GetHeight() - GetTimelineHeight());
        if (!m_isEditMode || cur.y < tlY) {
            m_viewPanX += dx;
            m_viewPanY += dy;
        }
        else {
            m_tlScrollSec -= static_cast<double>(dx) / std::max(5.0, m_pxPerSec);
            m_tlScrollY -= dy;
            ClampTimelineScroll();
            ClampTrackScrollY();
        }
        Refresh(false);
        return;
    }

    if (m_isDraggingVScroll && event.LeftIsDown()) {
        wxSize sz = GetClientSize();
        int tlY = std::max(80, sz.GetHeight() - GetTimelineHeight());
        int tracksTop = tlY + RULER_HEIGHT + 4;
        int sbY = sz.GetHeight() - SCROLLBAR_H - 2;
        double ratio = std::clamp(static_cast<double>(event.GetY() - tracksTop) / std::max(1, sbY - tracksTop - 2), 0.0, 1.0);
        m_tlScrollY = static_cast<int>(ratio * GetMaxTrackScrollY());
        ClampTrackScrollY();
        Refresh(false);
        return;
    }

    if (m_isDraggingScroll && event.LeftIsDown()) {
        wxSize sz = GetClientSize();
        int trackW = std::max(1, sz.GetWidth() - TRACK_LABEL_W - VSCROLLBAR_W - 6);
        double totalSpan = std::max(GetTimelineDuration() + 10.0, m_tlScrollSec + GetVisibleWindowSec());
        double ratio = std::clamp(static_cast<double>(event.GetX() - TRACK_LABEL_W) / trackW, 0.0, 1.0);
        m_tlScrollSec = ratio * totalSpan - GetVisibleWindowSec() * 0.5;
        ClampTimelineScroll();
        Refresh(false);
        return;
    }

    if (m_isScrubbing && event.LeftIsDown()) {
        m_currentTime = std::clamp(SnapTime(XToTimelineSec(event.GetX())), 0.0, GetTimelineDuration());
        wxLongLong now = wxGetLocalTimeMillis();
        if ((now - m_lastScrubDecodeMs) >= 33) {
            m_lastScrubDecodeMs = now;
            RenderCurrentViewportFrame();
        }
        Refresh(false);
    }
    else if (m_clipDragMode != ClipDragMode::None && event.LeftIsDown()) {
        if (NleClip* c = GetSelectedClip()) {
            double mouseT = XToTimelineSec(event.GetX());
            double speed = std::max(1, c->speedPct) / 100.0;
            NleClip* lnk = FindClipById(c->linkedClipId);

            if (m_clipDragMode == ClipDragMode::Move) {
                double rawStart = std::max(0.0, mouseT - m_dragClipOffsetSec);
                double newStart = SnapTime(rawStart, c->id);
                if (newStart == rawStart) {
                    double rawEnd = rawStart + c->Duration();
                    double snappedEnd = SnapTime(rawEnd, c->id);
                    if (snappedEnd != rawEnd) newStart = std::max(0.0, snappedEnd - c->Duration());
                }
                double delta = newStart - c->timelineStart;
                c->timelineStart = newStart;
                if (lnk) lnk->timelineStart = std::max(0.0, lnk->timelineStart + delta);
            }
            else if (m_clipDragMode == ClipDragMode::TrimLeft) {
                double clampedT = std::clamp(SnapTime(mouseT, c->id), 0.0, c->TimelineEnd() - 0.1);
                double delta = clampedT - c->timelineStart;
                double newSrcStart = std::max(0.0, c->srcStart + delta * speed);
                double actualDelta = (newSrcStart - c->srcStart) / speed;
                c->srcStart = newSrcStart;
                c->timelineStart += actualDelta;
                if (lnk) { lnk->srcStart = c->srcStart; lnk->timelineStart = c->timelineStart; }
            }
            else if (m_clipDragMode == ClipDragMode::TrimRight) {
                double newDur = std::max(0.1, SnapTime(mouseT, c->id) - c->timelineStart);
                double maxSrc = c->isEffectClip ? 600.0 : m_meta.durationSec;
                c->srcEnd = std::min(maxSrc, c->srcStart + newDur * speed);
                if (lnk) lnk->srcEnd = c->srcEnd;
            }
            else if (m_clipDragMode == ClipDragMode::RollCut) {
                if (NleClip* rightC = FindClipById(m_rollPartnerClipId)) {
                    double minT = c->timelineStart + 0.1;
                    double maxT = rightC->TimelineEnd() - 0.1;
                    double targetT = std::clamp(SnapTime(mouseT, c->id), minT, maxT);
                    double delta = targetT - c->TimelineEnd();

                    double maxSrcL = c->isEffectClip ? 600.0 : m_meta.durationSec;
                    double newLeftSrcEnd = std::clamp(c->srcEnd + delta * speed, c->srcStart + 0.05, maxSrcL);
                    double actualDelta = (newLeftSrcEnd - c->srcEnd) / speed;

                    double rSpeed = std::max(1, rightC->speedPct) / 100.0;
                    double newRightSrcStart = std::clamp(rightC->srcStart + actualDelta * rSpeed, 0.0, rightC->srcEnd - 0.05);
                    actualDelta = (newRightSrcStart - rightC->srcStart) / rSpeed;

                    c->srcEnd += actualDelta * speed;
                    rightC->srcStart += actualDelta * rSpeed;
                    rightC->timelineStart += actualDelta;

                    if (lnk) lnk->srcEnd = c->srcEnd;
                    if (NleClip* rLnk = FindClipById(rightC->linkedClipId)) {
                        rLnk->srcStart = rightC->srcStart;
                        rLnk->timelineStart = rightC->timelineStart;
                    }
                }
            }
            else if (m_clipDragMode == ClipDragMode::FadeIn) {
                c->fadeIn = std::clamp(mouseT - c->timelineStart, 0.0, c->Duration() * 0.5);
                if (lnk) lnk->fadeIn = c->fadeIn;
                RenderCurrentViewportFrame();
            }
            else if (m_clipDragMode == ClipDragMode::FadeOut) {
                c->fadeOut = std::clamp(c->TimelineEnd() - mouseT, 0.0, c->Duration() * 0.5);
                if (lnk) lnk->fadeOut = c->fadeOut;
                RenderCurrentViewportFrame();
            }
            else if (m_clipDragMode == ClipDragMode::ResizeTransition) {
                c->transitionDur = std::clamp((mouseT - c->timelineStart) * 2.0, 0.1, c->Duration());
                if (lnk) lnk->transitionDur = c->transitionDur;
                RenderCurrentViewportFrame();
            }
            Refresh(false);
        }
    }

    // Hover cursor & bracket feedback
    if (!event.LeftIsDown() && !event.MiddleIsDown() && m_isLoaded && m_isEditMode && m_toolMode == 0) {
        wxSize sz = GetClientSize();
        int tlY = std::max(80, sz.GetHeight() - GetTimelineHeight());
        int tracksTop = tlY + RULER_HEIGHT + 4;
        int sbY = sz.GetHeight() - SCROLLBAR_H - 2;
        int newHoverClip = -1;
        ClipDragMode newHoverMode = ClipDragMode::None;

        if (event.GetY() >= tracksTop && event.GetY() < sbY && event.GetX() >= TRACK_LABEL_W) {
            int trackIdx = (event.GetY() - tracksTop + m_tlScrollY) / m_trackRowH;
            int rowY = tracksTop + trackIdx * m_trackRowH - m_tlScrollY;
            int trackW = std::max(1, sz.GetWidth() - TRACK_LABEL_W - VSCROLLBAR_W - 6);
            double mouseT = XToTimelineSec(event.GetX());

            for (const auto& c : m_state.clips) {
                if (c.trackIndex != trackIdx || mouseT < c.timelineStart || mouseT > c.TimelineEnd()) continue;
                int x1 = TimelineSecToX(c.timelineStart, TRACK_LABEL_W, trackW);
                int x2 = TimelineSecToX(c.TimelineEnd(), TRACK_LABEL_W, trackW);
                int fInX = x1 + std::min((x2 - x1) / 2, static_cast<int>(c.fadeIn * m_pxPerSec));
                int fOutX = x2 - std::min((x2 - x1) / 2, static_cast<int>(c.fadeOut * m_pxPerSec));
                int tw = std::max(14, std::min(x2 - x1, static_cast<int>(c.transitionDur * m_pxPerSec)));
                int transX = x1 + tw / 2;

                int leftNeighborId = -1, rightNeighborId = -1;
                for (const auto& other : m_state.clips) {
                    if (other.id == c.id || other.trackIndex != trackIdx) continue;
                    if (std::abs(other.TimelineEnd() - c.timelineStart) < 0.06) leftNeighborId = other.id;
                    if (std::abs(other.timelineStart - c.TimelineEnd()) < 0.06) rightNeighborId = other.id;
                }

                if (event.GetY() <= rowY + 13 && (std::abs(event.GetX() - (fInX + 4)) <= 7 || std::abs(event.GetX() - (fOutX - 4)) <= 7)) {
                    newHoverClip = c.id; newHoverMode = ClipDragMode::FadeIn; break;
                }
                else if (c.transitionType > 0 && std::abs(event.GetX() - transX) <= 6) {
                    newHoverClip = c.id; newHoverMode = ClipDragMode::ResizeTransition; break;
                }
                else if (leftNeighborId >= 0 && std::abs(event.GetX() - x1) <= 5) {
                    newHoverClip = leftNeighborId; newHoverMode = ClipDragMode::RollCut; break;
                }
                else if (rightNeighborId >= 0 && std::abs(event.GetX() - x2) <= 5) {
                    newHoverClip = c.id; newHoverMode = ClipDragMode::RollCut; break;
                }
                else if (std::abs(event.GetX() - x1) <= 12) {
                    newHoverClip = c.id; newHoverMode = ClipDragMode::TrimLeft; break;
                }
                else if (std::abs(event.GetX() - x2) <= 12) {
                    newHoverClip = c.id; newHoverMode = ClipDragMode::TrimRight; break;
                }
            }
        }

        if (newHoverClip != m_hoverClipId || newHoverMode != m_hoverDragMode) {
            m_hoverClipId = newHoverClip;
            m_hoverDragMode = newHoverMode;
            if (newHoverMode == ClipDragMode::TrimLeft || newHoverMode == ClipDragMode::TrimRight ||
                newHoverMode == ClipDragMode::RollCut || newHoverMode == ClipDragMode::ResizeTransition)
                SetCursor(wxCursor(wxCURSOR_SIZEWE));
            else if (newHoverMode == ClipDragMode::FadeIn)
                SetCursor(wxCursor(wxCURSOR_HAND));
            else
                SetCursor(wxNullCursor);
            Refresh(false);
        }
    }
}

void VideoCanvas::OnMouseLeftUp(wxMouseEvent&) {
    if (m_isDraggingVScroll) { m_isDraggingVScroll = false; if (HasCapture()) ReleaseMouse(); }
    if (m_isDraggingScroll) { m_isDraggingScroll = false; if (HasCapture()) ReleaseMouse(); }
    if (m_isScrubbing) {
        m_isScrubbing = false;
        if (HasCapture()) ReleaseMouse();
        RenderCurrentViewportFrame();
        Refresh(false);
    }
    if (m_clipDragMode != ClipDragMode::None) {
        m_clipDragMode = ClipDragMode::None;
        if (HasCapture()) ReleaseMouse();
        if (cb_OnEditCommitted) cb_OnEditCommitted(m_dragStartState, m_state, "Úprava klipu na timeline");
        if (cb_OnSelectionChanged) cb_OnSelectionChanged();
    }
}
#include "VideoEditor.h"
#include "GlobalHistory.h"
#include <wx/progdlg.h>
#include <wx/filedlg.h>
#include <wx/msgdlg.h>
#include <wx/bookctrl.h>
#include <wx/dnd.h>
#include <wx/choicdlg.h>
#include <wx/imaglist.h>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <sstream>

namespace fs = std::filesystem;

// Serializes the NLE track/clip timeline into a pipe-delimited V2 string for SQLite persistence.
static std::string SerializeTimeline(const VideoTimelineState& st) {
    std::ostringstream oss;
    oss << "V2|" << st.nextTrackId << "|" << st.nextClipId << "\n";
    for (const auto& t : st.tracks) {
        oss << "T|" << t.id << "|" << static_cast<int>(t.type) << "|" << t.name << "|"
            << (t.muted ? 1 : 0) << "|" << (t.hidden ? 1 : 0) << "\n";
    }
    for (const auto& c : st.clips) {
        oss << "C|" << c.id << "|" << c.trackIndex << "|" << c.linkedClipId << "|"
            << (c.isEffectClip ? 1 : 0) << "|" << static_cast<int>(c.effectType) << "|"
            << c.name << "|" << c.sourcePath.string() << "|"
            << c.timelineStart << "|" << c.srcStart << "|" << c.srcEnd << "|"
            << c.speedPct << "|" << (c.reverse ? 1 : 0) << "|" << c.blendMode << "|"
            << c.posX << "|" << c.posY << "|" << c.scaleX << "|" << c.scaleY << "|"
            << c.rotation << "|" << (c.lockAspect ? 1 : 0) << "|"
            << c.exposure << "|" << c.contrast << "|" << c.saturation << "|"
            << c.gamma << "|" << c.temp << "|" << c.tint << "|"
            << c.fadeIn << "|" << c.fadeOut << "|" << c.transitionType << "|" << c.transitionDur << "|"
            << c.volume << "|" << c.balance << "\n";
    }
    return oss.str();
}

// Restores a VideoTimelineState from a serialized V2 string; returns false if invalid or empty.
static bool DeserializeTimeline(const std::string& data, VideoTimelineState& out) {
    if (data.rfind("V2|", 0) != 0) return false;
    std::istringstream iss(data);
    std::string line;
    VideoTimelineState st;
    while (std::getline(iss, line)) {
        if (line.empty()) continue;
        std::vector<std::string> p;
        std::stringstream ss(line);
        std::string tok;
        while (std::getline(ss, tok, '|')) p.push_back(tok);
        if (p.empty()) continue;

        if (p[0] == "V2" && p.size() >= 3) {
            st.nextTrackId = std::stoi(p[1]);
            st.nextClipId = std::stoi(p[2]);
        }
        else if (p[0] == "T" && p.size() >= 6) {
            st.tracks.push_back({ std::stoi(p[1]), static_cast<NleTrackType>(std::stoi(p[2])), p[3], p[4] == "1", p[5] == "1" });
        }
        else if (p[0] == "C" && p.size() >= 32) {
            NleClip c;
            c.id = std::stoi(p[1]); c.trackIndex = std::stoi(p[2]); c.linkedClipId = std::stoi(p[3]);
            c.isEffectClip = (p[4] == "1"); c.effectType = static_cast<NleEffectType>(std::stoi(p[5]));
            c.name = p[6]; c.sourcePath = fs::path(p[7]);
            c.timelineStart = std::stod(p[8]); c.srcStart = std::stod(p[9]); c.srcEnd = std::stod(p[10]);
            c.speedPct = std::stoi(p[11]); c.reverse = (p[12] == "1"); c.blendMode = std::stoi(p[13]);
            c.posX = std::stoi(p[14]); c.posY = std::stoi(p[15]); c.scaleX = std::stoi(p[16]); c.scaleY = std::stoi(p[17]);
            c.rotation = std::stoi(p[18]); c.lockAspect = (p[19] == "1");
            c.exposure = std::stoi(p[20]); c.contrast = std::stoi(p[21]); c.saturation = std::stoi(p[22]);
            c.gamma = std::stoi(p[23]); c.temp = std::stoi(p[24]); c.tint = std::stoi(p[25]);
            c.fadeIn = std::stod(p[26]); c.fadeOut = std::stod(p[27]); c.transitionType = std::stoi(p[28]); c.transitionDur = std::stod(p[29]);
            c.volume = std::stoi(p[30]); c.balance = std::stoi(p[31]);
            st.clips.push_back(std::move(c));
        }
    }
    if (st.tracks.empty()) return false;
    out = std::move(st);
    return true;
}

// Generic lambda-backed undo/redo command for NLE timeline edits.
class VideoEditCommand : public ICommand {
private:
    std::function<void()> m_undo;
    std::function<void()> m_execute;
    std::string m_desc;
public:
    VideoEditCommand(std::string desc, std::function<void()> undo, std::function<void()> execute)
        : m_desc(std::move(desc)), m_undo(std::move(undo)), m_execute(std::move(execute)) {}
    void Execute() override { m_execute(); }
    void Undo() override { m_undo(); }
    std::string GetModuleName() const override { return "Video Editor"; }
    std::string GetDescription() const override { return m_desc; }
};

VideoEditor::VideoEditor(VideoCanvas* canvas, ProjectManager* pm, wxStatusBar* statusBar,
    wxStaticText* title, wxScrolledWindow* toolsContainer, wxListCtrl* contentBrowser)
    : m_canvas(canvas), m_projectManager(pm), m_statusBar(statusBar),
    m_editorTitle(title), m_toolsContainer(toolsContainer), m_contentBrowser(contentBrowser)
{
    if (m_toolsContainer) {
        m_toolsPanel = new P_VideoToolsPanel(m_toolsContainer);
        m_toolsPanel->Hide();

        if (m_toolsPanel->LstCtrl_Clips) {
            m_toolsPanel->LstCtrl_Clips->InsertColumn(0, L"Stopa", wxLIST_FORMAT_LEFT, 70);
            m_toolsPanel->LstCtrl_Clips->InsertColumn(1, L"Typ", wxLIST_FORMAT_LEFT, 80);
            m_toolsPanel->LstCtrl_Clips->InsertColumn(2, L"Stav", wxLIST_FORMAT_LEFT, 100);
            m_toolsPanel->LstCtrl_Clips->Bind(wxEVT_SIZE, [this](wxSizeEvent& e) {
                int w = m_toolsPanel->LstCtrl_Clips->GetClientSize().GetWidth();
                if (w > 120) {
                    m_toolsPanel->LstCtrl_Clips->SetColumnWidth(0, 65);
                    m_toolsPanel->LstCtrl_Clips->SetColumnWidth(1, 75);
                    m_toolsPanel->LstCtrl_Clips->SetColumnWidth(2, std::max(60, w - 144));
                }
                e.Skip();
                });
        }
        BindToolsPanelEvents();

        // Global Spacebar play/pause hook when VideoEditor is active
        if (wxWindow* top = wxGetTopLevelParent(m_canvas)) {
            top->Bind(wxEVT_CHAR_HOOK, [this](wxKeyEvent& e) {
                if (m_isActive && m_canvas && m_canvas->IsLoaded() && e.GetKeyCode() == WXK_SPACE) {
                    wxWindow* focused = wxWindow::FindFocus();
                    if (!dynamic_cast<wxTextCtrl*>(focused)) {
                        m_canvas->TogglePlay();
                        return;
                    }
                }
                e.Skip();
                });
        }
    }

    // Media Pool drag-to-timeline and DaVinci-style hover thumbnail scrubbing
    if (m_contentBrowser) {
        m_contentBrowser->Bind(wxEVT_LIST_BEGIN_DRAG, [this](wxListEvent& e) {
            if (!m_isActive || !m_canvas || !m_canvas->IsLoaded()) { e.Skip(); return; }
            long idx = e.GetIndex();
            if (idx >= 0 && idx < static_cast<long>(m_mediaPoolPaths.size())) {
                wxTextDataObject data(m_mediaPoolPaths[idx].wstring());
                wxDropSource dragSource(m_contentBrowser);
                dragSource.SetData(data);
                dragSource.DoDragDrop(wxDrag_CopyOnly);
            }
            });

        auto restoreHoveredTile = [this]() {
            if (m_hoveredPoolIdx >= 0 && m_scrubCache.count(m_hoveredPoolIdx)) {
                if (wxImageList* il = m_contentBrowser->GetImageList(wxIMAGE_LIST_NORMAL)) {
                    const auto& strip = m_scrubCache[m_hoveredPoolIdx];
                    if (!strip.empty() && m_hoveredPoolIdx < il->GetImageCount()) {
                        il->Replace(static_cast<int>(m_hoveredPoolIdx), strip[0]);
                        wxRect r;
                        if (m_contentBrowser->GetItemRect(m_hoveredPoolIdx, r, wxLIST_RECT_ICON)) {
                            m_contentBrowser->RefreshRect(r, false);
                        }
                    }
                }
            }
            m_hoveredPoolIdx = -1;
            m_hoveredPoolFrame = -1;
            };

        m_contentBrowser->Bind(wxEVT_MOTION, [this, restoreHoveredTile](wxMouseEvent& e) {
            if (!m_isActive || !m_canvas || !m_canvas->IsLoaded()) { e.Skip(); return; }
            int flags = 0;
            long idx = m_contentBrowser->HitTest(e.GetPosition(), flags);
            if (idx < 0 || idx >= static_cast<long>(m_mediaPoolPaths.size())) {
                restoreHoveredTile();
                e.Skip();
                return;
            }

            std::string ext = m_mediaPoolPaths[idx].extension().string();
            std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
            if (ext != ".avi" && ext != ".mp4") { e.Skip(); return; }

            if (m_hoveredPoolIdx != idx) {
                restoreHoveredTile();
                m_hoveredPoolIdx = idx;
                m_hoveredPoolFrame = -1;
                if (!m_scrubCache.count(idx)) {
                    m_scrubCache[idx] = VideoCanvas::ExtractThumbnailStrip(m_mediaPoolPaths[idx], 24, 160, 90);
                }
            }

            const auto& strip = m_scrubCache[idx];
            if (strip.size() > 1) {
                wxRect rect;
                if (m_contentBrowser->GetItemRect(idx, rect, wxLIST_RECT_ICON) && rect.width > 1) {
                    int bmpW = strip[0].GetWidth();
                    int bmpX = rect.x + (rect.width - bmpW) / 2;
                    double ratio = std::clamp(static_cast<double>(e.GetX() - bmpX) / static_cast<double>(std::max(1, bmpW - 1)), 0.0, 1.0);
                    int fIdx = std::min<int>(static_cast<int>(strip.size()) - 1, static_cast<int>(ratio * strip.size()));
                    int barX = static_cast<int>(std::round(ratio * (bmpW - 1)));

                    if (barX != m_hoveredPoolFrame) {
                        m_hoveredPoolFrame = barX;
                        wxBitmap bmp = strip[fIdx].GetSubBitmap(wxRect(0, 0, bmpW, strip[fIdx].GetHeight()));
                        wxMemoryDC mdc(bmp);
                        mdc.SetPen(wxPen(wxColour(255, 65, 65), 2));
                        mdc.DrawLine(barX, 0, barX, bmp.GetHeight());
                        mdc.SetBrush(wxBrush(wxColour(255, 65, 65)));
                        mdc.DrawRectangle(0, bmp.GetHeight() - 3, barX + 1, 3);
                        mdc.SelectObject(wxNullBitmap);

                        if (wxImageList* il = m_contentBrowser->GetImageList(wxIMAGE_LIST_NORMAL)) {
                            if (idx < il->GetImageCount()) {
                                il->Replace(static_cast<int>(idx), bmp);
                                wxRect bmpRect(bmpX, rect.y + (rect.height - bmp.GetHeight()) / 2, bmpW, bmp.GetHeight());
                                m_contentBrowser->RefreshRect(bmpRect, false);
                            }
                        }
                    }
                }
            }
            e.Skip();
            });

        m_contentBrowser->Bind(wxEVT_LEAVE_WINDOW, [this, restoreHoveredTile](wxMouseEvent& e) {
            if (m_isActive) restoreHoveredTile();
            e.Skip();
            });
    }

    if (m_canvas) {
        m_canvas->cb_OnEditCommitted = [this](const VideoTimelineState& oldSt, const VideoTimelineState& newSt, const std::string& desc) {
            PushHistoryCommand(oldSt, newSt, desc);
            };
        m_canvas->cb_OnSelectionChanged = [this]() {
            if (m_pg) BuildPropertyGrid(m_pg);
            UpdateToolsUI();
            };
    }
}

VideoEditor::~VideoEditor() {}

// Binds all sidebar controls (tracks, clip timing, transforms, color grading, transitions, audio, export).
void VideoEditor::BindToolsPanelEvents() {
    if (!m_toolsPanel) return;

    auto commitClipEdit = [this](const std::string& desc, std::function<void(NleClip&)> mutator) {
        if (m_isUpdatingUI || !m_canvas) return;
        if (!m_canvas->GetSelectedClip()) return;
        VideoTimelineState oldSt = m_canvas->GetState();
        VideoTimelineState newSt = oldSt;
        for (auto& c : newSt.clips) {
            if (c.id == m_canvas->GetSelectedClipId()) { mutator(c); break; }
        }
        m_canvas->SetState(newSt);
        PushHistoryCommand(oldSt, newSt, desc);
        };

    // Live-preview slider helper: updates viewport immediately, commits undo history on release, double-click resets
    auto bindFastSlider = [this](wxSlider* sld, int defVal, const std::string& desc, std::function<void(NleClip&, int)> mutator) {
        if (!sld) return;
        auto dragState = std::make_shared<std::pair<bool, VideoTimelineState>>(false, VideoTimelineState());
        auto lastClickMs = std::make_shared<wxLongLong>(0);

        sld->Bind(wxEVT_SLIDER, [this, sld, dragState, mutator](wxCommandEvent&) {
            if (m_isUpdatingUI || !m_canvas) return;
            NleClip* c = m_canvas->GetSelectedClip();
            if (!c) return;
            if (!dragState->first) {
                dragState->first = true;
                dragState->second = m_canvas->GetState();
            }
            mutator(*c, sld->GetValue());
            m_canvas->RefreshViewportOnly();
            });

        sld->Bind(wxEVT_SCROLL_THUMBRELEASE, [this, dragState, desc](wxScrollEvent& e) {
            if (dragState->first && m_canvas) {
                dragState->first = false;
                PushHistoryCommand(dragState->second, m_canvas->GetState(), desc);
            }
            e.Skip();
            });

        sld->Bind(wxEVT_LEFT_DOWN, [this, sld, defVal, desc, lastClickMs, dragState, mutator](wxMouseEvent& e) {
            wxLongLong now = wxGetLocalTimeMillis();
            if ((now - *lastClickMs) < 350) {
                *lastClickMs = 0;
                if (m_canvas && m_canvas->GetSelectedClip()) {
                    VideoTimelineState oldSt = m_canvas->GetState();
                    sld->SetValue(defVal);
                    mutator(*m_canvas->GetSelectedClip(), defVal);
                    m_canvas->RefreshViewportOnly();
                    dragState->first = false;
                    PushHistoryCommand(oldSt, m_canvas->GetState(), "Reset: " + desc);
                }
                return;
            }
            *lastClickMs = now;
            e.Skip();
            });
        };

    // 1. Tracks & Clips
    m_toolsPanel->LstCtrl_Clips->Bind(wxEVT_LIST_ITEM_SELECTED, [this](wxListEvent& e) {
        if (!m_isUpdatingUI && m_canvas) m_canvas->SetSelectedTrackIndex(static_cast<int>(e.GetIndex()));
        });
    m_toolsPanel->Btn_AddVideoTrack->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { if (m_canvas) m_canvas->AddTrack(NleTrackType::Video); });
    m_toolsPanel->Btn_AddAudioTrack->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { if (m_canvas) m_canvas->AddTrack(NleTrackType::Audio); });
    if (m_toolsPanel->Btn_AddEffectTrack) {
        m_toolsPanel->Btn_AddEffectTrack->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
            if (m_canvas) m_canvas->AddTrack(NleTrackType::Effect);
            });
    }
    m_toolsPanel->Btn_RemoveClip->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { if (m_canvas) m_canvas->RemoveSelectedTrack(); });
    m_toolsPanel->Btn_MoveClipUp->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { if (m_canvas) m_canvas->MoveSelectedTrack(-1); });
    m_toolsPanel->Btn_MoveClipDown->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { if (m_canvas) m_canvas->MoveSelectedTrack(1); });
    m_toolsPanel->Btn_AddTrack->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        wxFileDialog dlg(m_toolsPanel, L"Přidat klip do stopy", "", "",
            L"Média (*.avi;*.mp4;*.wav;*.mp3;*.ogg)|*.avi;*.mp4;*.wav;*.mp3;*.ogg|Vše (*.*)|*.*", wxFD_OPEN | wxFD_FILE_MUST_EXIST);
        if (dlg.ShowModal() == wxID_OK && m_canvas) m_canvas->AddClipToSelectedTrack(fs::path(dlg.GetPath().ToStdWstring()));
        });

    // 2. Clip Properties
    m_toolsPanel->SpnCtrlD_ClipPos->Bind(wxEVT_SPINCTRLDOUBLE, [this, commitClipEdit](wxSpinDoubleEvent&) {
        double v = m_toolsPanel->SpnCtrlD_ClipPos->GetValue();
        commitClipEdit("Změna pozice klipu", [v](NleClip& c) { c.timelineStart = v; });
        });
    m_toolsPanel->SpnCtrlD_ClipTime->Bind(wxEVT_SPINCTRLDOUBLE, [this, commitClipEdit](wxSpinDoubleEvent&) {
        double v = std::max(0.05, m_toolsPanel->SpnCtrlD_ClipTime->GetValue());
        commitClipEdit("Změna délky klipu", [v](NleClip& c) { c.srcEnd = c.srcStart + v * (c.speedPct / 100.0); });
        });
    m_toolsPanel->SpnCtrl_ClipSpeed->Bind(wxEVT_SPINCTRL, [this, commitClipEdit](wxSpinEvent&) {
        int v = m_toolsPanel->SpnCtrl_ClipSpeed->GetValue();
        commitClipEdit("Změna rychlosti", [v](NleClip& c) { c.speedPct = v; });
        });
    m_toolsPanel->ChcB_PlayReverse->Bind(wxEVT_CHECKBOX, [this, commitClipEdit](wxCommandEvent&) {
        bool v = m_toolsPanel->ChcB_PlayReverse->GetValue();
        commitClipEdit("Přehrát pozpátku", [v](NleClip& c) { c.reverse = v; });
        });
    m_toolsPanel->ChC_BlendMode->Bind(wxEVT_CHOICE, [this, commitClipEdit](wxCommandEvent&) {
        int v = m_toolsPanel->ChC_BlendMode->GetSelection();
        commitClipEdit("Změna režimu prolnutí", [v](NleClip& c) { c.blendMode = v; });
        });

    // 3. Transforms
    bindFastSlider(m_toolsPanel->Sld_XPos, 50, "Pozice X", [](NleClip& c, int v) { c.posX = v; });
    bindFastSlider(m_toolsPanel->Sld_YPos, 50, "Pozice Y", [](NleClip& c, int v) { c.posY = v; });
    bindFastSlider(m_toolsPanel->Sld_XSize, 50, "Velikost X", [this](NleClip& c, int v) {
        c.scaleX = v;
        if (m_toolsPanel->ChcB_Rotation->GetValue()) { c.scaleY = v; m_toolsPanel->Sld_YSize->SetValue(v); }
        });
    bindFastSlider(m_toolsPanel->Sld_YSize, 50, "Velikost Y", [this](NleClip& c, int v) {
        c.scaleY = v;
        if (m_toolsPanel->ChcB_Rotation->GetValue()) { c.scaleX = v; m_toolsPanel->Sld_XSize->SetValue(v); }
        });
    m_toolsPanel->SpnCtrl_Rotation->Bind(wxEVT_SPINCTRL, [this, commitClipEdit](wxSpinEvent&) {
        int v = m_toolsPanel->SpnCtrl_Rotation->GetValue();
        commitClipEdit("Rotace", [v](NleClip& c) { c.rotation = v; });
        });
    m_toolsPanel->ChcB_Rotation->Bind(wxEVT_CHECKBOX, [this, commitClipEdit](wxCommandEvent&) {
        bool v = m_toolsPanel->ChcB_Rotation->GetValue();
        commitClipEdit("Poměr stran", [v](NleClip& c) { c.lockAspect = v; });
        });
    m_toolsPanel->Btn_ResetTransforms->Bind(wxEVT_BUTTON, [commitClipEdit](wxCommandEvent&) {
        commitClipEdit("Reset transformace", [](NleClip& c) { c.posX = 50; c.posY = 50; c.scaleX = 50; c.scaleY = 50; c.rotation = 0; });
        });

    // 4. Color Grading
    bindFastSlider(m_toolsPanel->Sld_Exposure, 0, "Expozice", [](NleClip& c, int v) { c.exposure = v; });
    bindFastSlider(m_toolsPanel->Sld_Contrast, 100, "Kontrast", [](NleClip& c, int v) { c.contrast = v; });
    bindFastSlider(m_toolsPanel->Sld_Saturation, 100, "Saturace", [](NleClip& c, int v) { c.saturation = v; });
    bindFastSlider(m_toolsPanel->Sld_Gamma, 100, "Gamma", [](NleClip& c, int v) { c.gamma = v; });
    bindFastSlider(m_toolsPanel->Sld_Temp, 0, "Teplota", [](NleClip& c, int v) { c.temp = v; });
    bindFastSlider(m_toolsPanel->Sld_Tint, 0, "Odstín", [](NleClip& c, int v) { c.tint = v; });
    m_toolsPanel->Btn_ResetColors->Bind(wxEVT_BUTTON, [commitClipEdit](wxCommandEvent&) {
        commitClipEdit("Reset barev", [](NleClip& c) { c.exposure = 0; c.contrast = 100; c.saturation = 100; c.gamma = 100; c.temp = 0; c.tint = 0; });
        });

    // 5. Effects & Transitions
    m_toolsPanel->SpnCtrlD_FadeIn->Bind(wxEVT_SPINCTRLDOUBLE, [this, commitClipEdit](wxSpinDoubleEvent&) {
        double v = m_toolsPanel->SpnCtrlD_FadeIn->GetValue();
        commitClipEdit("Fade In", [v](NleClip& c) { c.fadeIn = v; });
        });
    m_toolsPanel->SpnCtrlD_FadeOut->Bind(wxEVT_SPINCTRLDOUBLE, [this, commitClipEdit](wxSpinDoubleEvent&) {
        double v = m_toolsPanel->SpnCtrlD_FadeOut->GetValue();
        commitClipEdit("Fade Out", [v](NleClip& c) { c.fadeOut = v; });
        });
    m_toolsPanel->ChC_Transitions->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) {
        if (m_isUpdatingUI || !m_canvas || m_canvas->GetSelectedClipIds().empty()) return;
        int t = m_toolsPanel->ChC_Transitions->GetSelection();
        VideoTimelineState oldSt = m_canvas->GetState();
        VideoTimelineState newSt = oldSt;
        const auto& selIds = m_canvas->GetSelectedClipIds();

        std::set<int> targetIds;
        if (selIds.size() >= 2) {
            for (const auto& right : newSt.clips) {
                if (!selIds.count(right.id)) continue;
                for (const auto& left : newSt.clips) {
                    if (left.id == right.id || !selIds.count(left.id) || left.trackIndex != right.trackIndex) continue;
                    if (std::abs(left.TimelineEnd() - right.timelineStart) < 0.05) {
                        targetIds.insert(right.id);
                        if (right.linkedClipId >= 0) targetIds.insert(right.linkedClipId);
                    }
                }
            }
        }
        if (targetIds.empty()) {
            targetIds = selIds;
            for (const auto& c : newSt.clips) {
                if (selIds.count(c.id) && c.linkedClipId >= 0) targetIds.insert(c.linkedClipId);
            }
        }

        for (auto& c : newSt.clips) {
            if (targetIds.count(c.id)) c.transitionType = t;
        }
        m_canvas->SetState(newSt);
        PushHistoryCommand(oldSt, newSt, "Přechod na střihu");
        });
    m_toolsPanel->Btn_AddEffect->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { PromptAddEffect(); });

    // 6. Audio
    bindFastSlider(m_toolsPanel->Sld_Volume, 100, "Hlasitost", [](NleClip& c, int v) { c.volume = v; });
    bindFastSlider(m_toolsPanel->Sld_Balance, 0, "Vyvážení", [](NleClip& c, int v) { c.balance = v; });
    m_toolsPanel->ChcB_MuteTrack->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        int idx = m_canvas->GetSelectedTrackIndex();
        VideoTimelineState oldSt = m_canvas->GetState();
        VideoTimelineState newSt = oldSt;
        if (idx >= 0 && idx < static_cast<int>(newSt.tracks.size())) {
            newSt.tracks[idx].muted = m_toolsPanel->ChcB_MuteTrack->GetValue();
            m_canvas->SetState(newSt);
            PushHistoryCommand(oldSt, newSt, "Ztlumit stopu");
        }
        });
    m_toolsPanel->Btn_ReplaceSound->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        wxFileDialog dlg(m_toolsPanel, L"Nahradit zvuk", "", "",
            L"Zvuk (*.wav;*.mp3;*.ogg;*.flac)|*.wav;*.mp3;*.ogg;*.flac", wxFD_OPEN | wxFD_FILE_MUST_EXIST);
        if (dlg.ShowModal() == wxID_OK && m_canvas) m_canvas->ReplaceAudioTrack(fs::path(dlg.GetPath().ToStdWstring()));
        });
    m_toolsPanel->Btn_SplitSoundFromVid->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (m_canvas) m_canvas->DetachAudioFromSelected();
        });

    // 7. Export
    m_toolsPanel->Btn_Export->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { ExportVideoOutside(); });
}

void VideoEditor::PromptAddEffect() {
    if (!m_canvas || !m_canvas->IsLoaded()) return;
    wxArrayString fxChoices;
    fxChoices.Add(L"+ Přidat novou FX stopu (prázdná)");
    fxChoices.Add(L"Adjustment (Pouze barvy)");
    fxChoices.Add(L"Černobílý (Grayscale)");
    fxChoices.Add(L"Sépie (Sepia)");
    fxChoices.Add(L"Inverze barev (Invert)");
    fxChoices.Add(L"Vinětace (Vignette)");
    fxChoices.Add(L"CRT Řádkování (Scanlines)");
    fxChoices.Add(L"Pixelizace (Pixelate)");
    fxChoices.Add(L"Lineární prolnutí (Linear Blend)");
    wxSingleChoiceDialog dlg(m_toolsPanel, L"Vyberte efekt nebo přidejte novou FX stopu:", L"Efekty / FX stopy", fxChoices);
    if (dlg.ShowModal() == wxID_OK) {
        int sel = dlg.GetSelection();
        if (sel == 0) {
            m_canvas->AddTrack(NleTrackType::Effect);
        }
        else {
            m_canvas->AddEffectClipAtPlayhead(static_cast<NleEffectType>(sel - 1), dlg.GetStringSelection().ToStdString());
        }
    }
}

void VideoEditor::PopulateMediaPool() {
    if (!m_contentBrowser) return;
    m_contentBrowser->DeleteAllItems();
    m_mediaPoolPaths.clear();
    m_scrubCache.clear();
    m_hoveredPoolIdx = -1;
    m_hoveredPoolFrame = -1;

    fs::path videosDir = m_editRoot / "Videos";
    if (!fs::exists(videosDir)) return;

    auto* imgList = new wxImageList(160, 90, true);
    int idx = 0;
    for (const auto& entry : fs::recursive_directory_iterator(videosDir)) {
        if (!entry.is_regular_file()) continue;
        std::string ext = entry.path().extension().string();
        std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
        if (ext != ".avi" && ext != ".mp4" && ext != ".wav" && ext != ".mp3") continue;

        wxBitmap thumb;
        if (ext == ".avi" || ext == ".mp4") {
            auto strip = VideoCanvas::ExtractThumbnailStrip(entry.path(), 1, 160, 90);
            if (!strip.empty() && strip[0].IsOk()) thumb = strip[0];
        }
        if (!thumb.IsOk()) {
            wxImage tile(160, 90);
            bool isAudio = (ext == ".wav" || ext == ".mp3");
            tile.SetRGB(wxRect(0, 0, 160, 90), isAudio ? 35 : 42, isAudio ? 92 : 75, isAudio ? 62 : 128);
            thumb = wxBitmap(tile);
        }

        imgList->Add(thumb);
        m_mediaPoolPaths.push_back(entry.path());
        m_contentBrowser->InsertItem(idx, entry.path().filename().string(), idx);
        idx++;
    }
    m_contentBrowser->AssignImageList(imgList, wxIMAGE_LIST_NORMAL);
}

void VideoEditor::RefreshTrackList() {
    if (!m_toolsPanel || !m_toolsPanel->LstCtrl_Clips || !m_canvas) return;
    auto* lst = m_toolsPanel->LstCtrl_Clips;
    lst->DeleteAllItems();
    const auto& tracks = m_canvas->GetState().tracks;
    for (size_t i = 0; i < tracks.size(); ++i) {
        long row = lst->InsertItem(static_cast<long>(i), tracks[i].name);
        wxString typ = (tracks[i].type == NleTrackType::Video) ? L"Video" : (tracks[i].type == NleTrackType::Audio ? L"Audio" : L"Efekt");
        wxString st = (tracks[i].type == NleTrackType::Audio) ? (tracks[i].muted ? L"Ztlumeno" : L"Aktivní") : (tracks[i].hidden ? L"Skryto" : L"Viditelné");
        lst->SetItem(row, 1, typ);
        lst->SetItem(row, 2, st);
    }
    int sel = m_canvas->GetSelectedTrackIndex();
    if (sel >= 0 && sel < lst->GetItemCount()) lst->SetItemState(sel, wxLIST_STATE_SELECTED, wxLIST_STATE_SELECTED);
}

void VideoEditor::UpdateToolsUI() {
    if (!m_toolsPanel || !m_canvas) return;
    m_isUpdatingUI = true;

    bool isEdit = m_canvas->IsEditMode() && m_canvas->IsLoaded();
    m_toolsPanel->Enable(isEdit);
    RefreshTrackList();

    const NleClip* c = m_canvas->GetSelectedClip();
    const auto& tracks = m_canvas->GetState().tracks;
    int trIdx = m_canvas->GetSelectedTrackIndex();
    if (c && c->trackIndex >= 0 && c->trackIndex < static_cast<int>(tracks.size())) {
        trIdx = c->trackIndex;
    }

    bool isVideoTrack = (trIdx >= 0 && trIdx < static_cast<int>(tracks.size()) && tracks[trIdx].type == NleTrackType::Video);
    bool isAudioTrack = (trIdx >= 0 && trIdx < static_cast<int>(tracks.size()) && tracks[trIdx].type == NleTrackType::Audio);
    bool isEffectClip = (c && c->isEffectClip);

    for (wxWindow* w : std::vector<wxWindow*>{
            m_toolsPanel->Sld_Exposure, m_toolsPanel->Sld_Contrast, m_toolsPanel->Sld_Saturation,
            m_toolsPanel->Sld_Gamma, m_toolsPanel->Sld_Temp, m_toolsPanel->Sld_Tint, m_toolsPanel->Btn_ResetColors }) {
        if (w) w->Enable(isEdit && c && (isVideoTrack || isEffectClip));
    }

    for (wxWindow* w : std::vector<wxWindow*>{
            m_toolsPanel->Sld_Volume, m_toolsPanel->Sld_Balance, m_toolsPanel->ChcB_MuteTrack }) {
        if (w) w->Enable(isEdit && isAudioTrack);
    }

    if (c) {
        const NleClip* linked = nullptr;
        if (c->linkedClipId >= 0) {
            for (const auto& other : m_canvas->GetState().clips) {
                if (other.id == c->linkedClipId) { linked = &other; break; }
            }
        }
        if (!linked && isAudioTrack) {
            for (const auto& other : m_canvas->GetState().clips) {
                if (other.trackIndex >= 0 && other.trackIndex < static_cast<int>(tracks.size()) &&
                    tracks[other.trackIndex].type == NleTrackType::Video &&
                    std::abs(other.timelineStart - c->timelineStart) < 0.05) {
                    linked = &other;
                    break;
                }
            }
        }

        const NleClip* visClip = (isAudioTrack && linked) ? linked : c;
        const NleClip* audClip = (!isAudioTrack && linked) ? linked : c;

        m_toolsPanel->TxtCtrl_ClipName->SetValue(c->name);
        m_toolsPanel->SpnCtrlD_ClipPos->SetValue(c->timelineStart);
        m_toolsPanel->SpnCtrlD_ClipTime->SetValue(c->Duration());
        m_toolsPanel->SpnCtrl_ClipSpeed->SetValue(c->speedPct);
        m_toolsPanel->ChcB_PlayReverse->SetValue(c->reverse);
        m_toolsPanel->ChC_BlendMode->SetSelection(visClip->blendMode);

        m_toolsPanel->Sld_XPos->SetValue(visClip->posX);
        m_toolsPanel->Sld_YPos->SetValue(visClip->posY);
        m_toolsPanel->Sld_XSize->SetValue(visClip->scaleX);
        m_toolsPanel->Sld_YSize->SetValue(visClip->scaleY);
        m_toolsPanel->SpnCtrl_Rotation->SetValue(visClip->rotation);
        m_toolsPanel->ChcB_Rotation->SetValue(visClip->lockAspect);

        m_toolsPanel->Sld_Exposure->SetValue(visClip->exposure);
        m_toolsPanel->Sld_Contrast->SetValue(visClip->contrast);
        m_toolsPanel->Sld_Saturation->SetValue(visClip->saturation);
        m_toolsPanel->Sld_Gamma->SetValue(visClip->gamma);
        m_toolsPanel->Sld_Temp->SetValue(visClip->temp);
        m_toolsPanel->Sld_Tint->SetValue(visClip->tint);

        m_toolsPanel->SpnCtrlD_FadeIn->SetValue(c->fadeIn);
        m_toolsPanel->SpnCtrlD_FadeOut->SetValue(c->fadeOut);
        m_toolsPanel->ChC_Transitions->SetSelection(c->transitionType);

        m_toolsPanel->Sld_Volume->SetValue(audClip->volume);
        m_toolsPanel->Sld_Balance->SetValue(audClip->balance);
    }

    if (trIdx >= 0 && trIdx < static_cast<int>(tracks.size())) {
        m_toolsPanel->ChcB_MuteTrack->SetValue(tracks[trIdx].muted);
    }

    m_isUpdatingUI = false;
}

void VideoEditor::ShowTools() {
    if (!m_toolsPanel || !m_toolsContainer) return;
    for (auto node = m_toolsContainer->GetChildren().GetFirst(); node; node = node->GetNext()) {
        if (node->GetData() != m_toolsPanel) node->GetData()->Hide();
    }
    wxSizer* sizer = m_toolsContainer->GetSizer();
    if (!sizer) { sizer = new wxBoxSizer(wxVERTICAL); m_toolsContainer->SetSizer(sizer); }
    sizer->Clear(false);
    sizer->Add(m_toolsPanel, 1, wxEXPAND | wxALL, 0);
    m_toolsPanel->Show();
    UpdateToolsUI();
    m_toolsContainer->Layout();
    m_toolsContainer->FitInside();
}

void VideoEditor::HideTools() {
    if (m_toolsPanel) {
        m_toolsPanel->Hide();
        if (m_toolsContainer && m_toolsContainer->GetSizer()) {
            m_toolsContainer->GetSizer()->Detach(m_toolsPanel);
        }
    }
}

void VideoEditor::SyncTabs() {
    if (!m_toolsContainer || !m_canvas) return;
    if (wxWindow* pagePanel = m_toolsContainer->GetParent()) {
        if (auto* nb = dynamic_cast<wxBookCtrlBase*>(pagePanel->GetParent())) {
            for (size_t i = 0; i < nb->GetPageCount(); ++i) {
                if (nb->GetPage(i) == pagePanel) { nb->SetSelection(m_canvas->IsEditMode() ? i : 0); break; }
            }
        }
    }
}

void VideoEditor::UpdateTitleDirtyState() {
    if (!m_editorTitle) return;
    wxString label = m_editorTitle->GetLabel();
    if (m_isDirty) { if (!label.EndsWith(" *")) m_editorTitle->SetLabel(label + " *"); }
    else { if (label.EndsWith(" *")) m_editorTitle->SetLabel(label.Left(label.Length() - 2)); }
}

void VideoEditor::PushHistoryCommand(const VideoTimelineState& oldState, const VideoTimelineState& newState, const std::string& desc) {
    m_isDirty = true;
    UpdateTitleDirtyState();
    UpdateToolsUI();
    if (m_pg) BuildPropertyGrid(m_pg);

    auto undo = [this, oldState]() { if (m_canvas) m_canvas->SetState(oldState); m_isDirty = true; UpdateTitleDirtyState(); UpdateToolsUI(); if (m_pg) BuildPropertyGrid(m_pg); };
    auto redo = [this, newState]() { if (m_canvas) m_canvas->SetState(newState); m_isDirty = true; UpdateTitleDirtyState(); UpdateToolsUI(); if (m_pg) BuildPropertyGrid(m_pg); };
    GlobalHistory::GetInstance().AddCommand(std::make_shared<VideoEditCommand>(desc, undo, redo));
}

void VideoEditor::Clear() {
    HideTools();
    m_isActive = false;
    if (m_canvas) m_canvas->Clear();
    m_relativePath.clear();
    m_mediaPoolPaths.clear();
    m_scrubCache.clear();
    m_hoveredPoolIdx = -1;
    m_hoveredPoolFrame = -1;
    m_isDirty = false;
    UpdateTitleDirtyState();
}

void VideoEditor::LoadFile(const std::string& relativePath, const fs::path& editRoot) {
    Clear();
    m_isActive = true;
    m_relativePath = relativePath;
    m_editRoot = editRoot;

    fs::path origPath = editRoot / relativePath;
    fs::path editedPath = m_projectManager ? m_projectManager->GetEditedFilePath(relativePath) : fs::path();
    fs::path loadPath = fs::exists(origPath) ? origPath : editedPath;

    if (m_canvas && m_canvas->LoadVideo(loadPath)) {
        if (m_projectManager) {
            auto savedRow = m_projectManager->GetVideoModification(relativePath);
            VideoTimelineState restored;
            if (savedRow.exists && DeserializeTimeline(savedRow.serializedData, restored)) {
                m_canvas->SetState(restored);
            }
        }
        if (m_statusBar) {
            const auto& m = m_canvas->GetMetadata();
            m_statusBar->SetStatusText(wxString::Format(L"Video načteno: %dx%d @ %.1f fps (%.2fs)", m.width, m.height, m.fps, m.durationSec));
        }
    }
    PopulateMediaPool();
    UpdateToolsUI();
}

void VideoEditor::BuildPropertyGrid(wxPropertyGrid* pg) {
    if (!pg || !m_canvas) return;
    m_pg = pg;
    pg->Clear();
    if (!m_canvas->IsLoaded()) return;

    const auto& m = m_canvas->GetMetadata();
    auto addRO = [&](wxPGProperty* cat, const wxString& lbl, const wxString& name, const wxString& val) {
        pg->SetPropertyReadOnly(pg->AppendIn(cat, new wxStringProperty(lbl, name, val)), true);
        };

    auto* catFile = pg->Append(new wxPropertyCategory(L"Soubor a formát", "vid_cat_file"));
    addRO(catFile, L"Soubor", "vid_fname", m_canvas->GetSourcePath().filename().wstring());
    addRO(catFile, L"Kontejner", "vid_fmt", m.formatName);
    addRO(catFile, L"Velikost na disku", "vid_size", wxString::Format("%.2f MB", m.fileSizeBytes / (1024.0 * 1024.0)));
    addRO(catFile, L"Celkový bitrate", "vid_br", m.bitrate > 0 ? wxString::Format("%lld kbps", m.bitrate / 1000) : wxString("N/A"));

    auto* catStreams = pg->Append(new wxPropertyCategory(L"Video a Audio stopy", "vid_cat_streams"));
    addRO(catStreams, L"Video kodek", "vid_vcodec", m.videoCodec);
    addRO(catStreams, L"Rozlišení", "vid_res", wxString::Format("%d x %d (%.2f:1)", m.width, m.height, m.height > 0 ? static_cast<double>(m.width) / m.height : 0.0));
    addRO(catStreams, L"Snímková frekvence", "vid_fps", wxString::Format("%.2f fps", m.fps));
    addRO(catStreams, L"Audio kodek", "vid_acodec", m.hasAudio ? wxString(m.audioCodec) : wxString(L"Bez zvuku"));
    if (m.hasAudio) {
        addRO(catStreams, L"Vzorkování", "vid_arate", wxString::Format("%d Hz (%d ch)", m.audioSampleRate, m.audioChannels));
    }

    auto* catTl = pg->Append(new wxPropertyCategory(L"Timeline", "vid_cat_tl"));
    addRO(catTl, L"Délka timeline", "vid_tl_dur", wxString::Format("%.2f s", m_canvas->GetTimelineDuration()));
    addRO(catTl, L"Počet stop / klipů", "vid_tl_cnt", wxString::Format("%zu stop / %zu klipů", m_canvas->GetState().tracks.size(), m_canvas->GetState().clips.size()));
    wxString ioStr = (m_canvas->GetMarkIn() >= 0.0 || m_canvas->GetMarkOut() >= 0.0)
        ? wxString::Format("%.2fs - %.2fs", std::max(0.0, m_canvas->GetMarkIn()), m_canvas->GetMarkOut() >= 0.0 ? m_canvas->GetMarkOut() : m_canvas->GetTimelineDuration())
        : wxString(L"Nenastaveno");
    addRO(catTl, L"Rozsah In / Out", "vid_tl_io", ioStr);

    if (const NleClip* c = m_canvas->GetSelectedClip()) {
        auto* catClip = pg->Append(new wxPropertyCategory(L"Vybraný klip", "vid_cat_clip"));
        addRO(catClip, L"Název", "vid_c_name", c->name);
        addRO(catClip, L"Typ", "vid_c_type", c->isEffectClip ? L"Efektová vrstva (FX)" : (m_canvas->GetState().tracks[c->trackIndex].type == NleTrackType::Audio ? L"Audio klip" : L"Video klip"));
        addRO(catClip, L"Pozice / Délka", "vid_c_pos", wxString::Format("%.2fs (délka %.2fs)", c->timelineStart, c->Duration()));
        addRO(catClip, L"Rychlost", "vid_c_spd", wxString::Format("%d%%%s", c->speedPct, c->reverse ? " (Pozpátku)" : ""));
        addRO(catClip, L"Fade In / Out", "vid_c_fade", wxString::Format("%.2fs / %.2fs", c->fadeIn, c->fadeOut));
        addRO(catClip, L"Propojení", "vid_c_lnk", c->linkedClipId >= 0 ? L"Propojeno (Video + Audio)" : L"Samostatný");
    }
}

void VideoEditor::OnAction(EditorAction action) {
    if (!m_canvas) return;
    switch (action) {
    case EditorAction::Play:           m_canvas->Play(); break;
    case EditorAction::Pause:          m_canvas->Pause(); break;
    case EditorAction::Stop:           m_canvas->Stop(); break;
    case EditorAction::SkipForward:    m_canvas->StepFrames(std::max(1, static_cast<int>(std::round(m_canvas->GetMetadata().fps)))); break;
    case EditorAction::SkipBackward:   m_canvas->StepFrames(-std::max(1, static_cast<int>(std::round(m_canvas->GetMetadata().fps)))); break;
    case EditorAction::ToggleEditMode:
        m_canvas->SetEditMode(!m_canvas->IsEditMode());
        UpdateToolsUI();
        SyncTabs();
        break;
    case EditorAction::DeleteSelected: m_canvas->DeleteSelectedClip(); break;
    case EditorAction::SaveMemory:     Save(); break;
    default: break;
    }
}

// Renders the active timeline range (In/Out or full duration) via FFmpeg to AVI (MJPEG/MPEG4 + PCM) or MP4 (H264 + AAC).
bool VideoEditor::RenderTimelineToFile(const fs::path& outPath, int codecChoice, int resChoice, int fpsChoice, int qualityPct, bool showProgress) {
    if (!m_canvas || !m_canvas->IsLoaded()) return false;
    m_canvas->Pause();

    const auto& meta = m_canvas->GetMetadata();
    int outW = meta.width, outH = meta.height;
    if (resChoice == 1) { outW = 800; outH = 600; }
    else if (resChoice == 2) { outW = 640; outH = 480; }
    else if (resChoice == 3) { outW = 1280; outH = 720; }
    else if (resChoice == 4) { outW = 1920; outH = 1080; }
    else if (resChoice == 5) { outW = 3840; outH = 2160; }
    outW = (outW + 1) & ~1;
    outH = (outH + 1) & ~1;

    int fpsInt = std::max(1, static_cast<int>(std::round(meta.fps)));
    if (fpsChoice == 0) fpsInt = 15;
    else if (fpsChoice == 1) fpsInt = 24;
    else if (fpsChoice == 2) fpsInt = 30;
    else if (fpsChoice == 3) fpsInt = 60;

    bool isMp4 = (codecChoice == 2);
    fs::create_directories(outPath.parent_path());

    AVFormatContext* outFmt = nullptr;
    avformat_alloc_output_context2(&outFmt, nullptr, isMp4 ? "mp4" : "avi", outPath.string().c_str());
    if (!outFmt) return false;

    const AVCodec* vidEnc = nullptr;
    if (codecChoice == 2) vidEnc = avcodec_find_encoder_by_name("libopenh264");
    if (!vidEnc && codecChoice == 1) vidEnc = avcodec_find_encoder(AV_CODEC_ID_MPEG4);
    if (!vidEnc) vidEnc = avcodec_find_encoder(AV_CODEC_ID_MJPEG);

    AVStream* outVidSt = avformat_new_stream(outFmt, nullptr);
    AVCodecContext* outVidCtx = avcodec_alloc_context3(vidEnc);
    outVidCtx->width = outW;
    outVidCtx->height = outH;
    outVidCtx->time_base = { 1, fpsInt };
    outVidCtx->framerate = { fpsInt, 1 };
    outVidCtx->pix_fmt = (vidEnc->id == AV_CODEC_ID_MJPEG) ? AV_PIX_FMT_YUVJ420P : AV_PIX_FMT_YUV420P;
    outVidCtx->bit_rate = static_cast<int64_t>(std::max(10, qualityPct)) * 60000;
    if (outFmt->oformat->flags & AVFMT_GLOBALHEADER) outVidCtx->flags |= AV_CODEC_FLAG_GLOBAL_HEADER;
    if (avcodec_open2(outVidCtx, vidEnc, nullptr) < 0) {
        avcodec_free_context(&outVidCtx);
        avformat_free_context(outFmt);
        return false;
    }
    avcodec_parameters_from_context(outVidSt->codecpar, outVidCtx);
    outVidSt->time_base = outVidCtx->time_base;

    const auto& srcPcm = m_canvas->GetAudioPcm();
    bool writeAudio = !srcPcm.empty();
    AVStream* outAudSt = nullptr;
    AVCodecContext* outAudCtx = nullptr;
    SwrContext* audSwr = nullptr;

    if (writeAudio) {
        const AVCodec* audEnc = avcodec_find_encoder(isMp4 ? AV_CODEC_ID_AAC : AV_CODEC_ID_PCM_S16LE);
        if (audEnc) {
            outAudSt = avformat_new_stream(outFmt, nullptr);
            outAudCtx = avcodec_alloc_context3(audEnc);
            av_channel_layout_default(&outAudCtx->ch_layout, 2);
            outAudCtx->sample_rate = VideoCanvas::GetAudioSampleRate();
            outAudCtx->sample_fmt = isMp4 ? AV_SAMPLE_FMT_FLTP : AV_SAMPLE_FMT_S16;
            outAudCtx->bit_rate = 192000;
            outAudCtx->time_base = { 1, outAudCtx->sample_rate };
            if (outFmt->oformat->flags & AVFMT_GLOBALHEADER) outAudCtx->flags |= AV_CODEC_FLAG_GLOBAL_HEADER;
            if (avcodec_open2(outAudCtx, audEnc, nullptr) >= 0) {
                avcodec_parameters_from_context(outAudSt->codecpar, outAudCtx);
                outAudSt->time_base = outAudCtx->time_base;
                if (outAudCtx->sample_fmt != AV_SAMPLE_FMT_S16) {
                    AVChannelLayout inLayout = AV_CHANNEL_LAYOUT_STEREO;
                    swr_alloc_set_opts2(&audSwr, &outAudCtx->ch_layout, outAudCtx->sample_fmt, outAudCtx->sample_rate,
                        &inLayout, AV_SAMPLE_FMT_S16, VideoCanvas::GetAudioSampleRate(), 0, nullptr);
                    swr_init(audSwr);
                    av_channel_layout_uninit(&inLayout);
                }
            }
            else { avcodec_free_context(&outAudCtx); writeAudio = false; }
        }
        else writeAudio = false;
    }

    if (!(outFmt->oformat->flags & AVFMT_NOFILE)) {
        if (avio_open(&outFmt->pb, outPath.string().c_str(), AVIO_FLAG_WRITE) < 0) {
            if (audSwr) swr_free(&audSwr);
            if (outAudCtx) avcodec_free_context(&outAudCtx);
            avcodec_free_context(&outVidCtx);
            avformat_free_context(outFmt);
            return false;
        }
    }
    avformat_write_header(outFmt, nullptr);

    double startT = (m_canvas->GetMarkIn() >= 0.0) ? m_canvas->GetMarkIn() : 0.0;
    double endT = (m_canvas->GetMarkOut() > startT) ? m_canvas->GetMarkOut() : m_canvas->GetTimelineDuration();
    double renderDur = std::max(0.1, endT - startT);
    int totalFrames = std::max(1, static_cast<int>(std::round(renderDur * fpsInt)));

    std::unique_ptr<wxProgressDialog> prog;
    if (showProgress) prog = std::make_unique<wxProgressDialog>(L"Renderování videa", L"Kódování videa a zvuku...", 100, nullptr, wxPD_APP_MODAL | wxPD_AUTO_HIDE | wxPD_SMOOTH);

    AVFrame* outFrame = av_frame_alloc();
    outFrame->format = outVidCtx->pix_fmt;
    outFrame->width = outW;
    outFrame->height = outH;
    av_frame_get_buffer(outFrame, 32);
    AVPacket* outPkt = av_packet_alloc();
    SwsContext* toYuv = nullptr;
    int lastSwsW = 0, lastSwsH = 0;

    for (int f = 0; f < totalFrames; ++f) {
        double t = startT + static_cast<double>(f) / fpsInt;
        m_canvas->SeekTimeline(t);
        wxImage img = m_canvas->GetDisplayImage();
        if (!img.IsOk()) img.Create(outW, outH, true);

        if (!toYuv || lastSwsW != img.GetWidth() || lastSwsH != img.GetHeight()) {
            if (toYuv) sws_freeContext(toYuv);
            lastSwsW = img.GetWidth();
            lastSwsH = img.GetHeight();
            toYuv = sws_getContext(lastSwsW, lastSwsH, AV_PIX_FMT_RGB24,
                outW, outH, outVidCtx->pix_fmt, SWS_BILINEAR, nullptr, nullptr, nullptr);
        }

        av_frame_make_writable(outFrame);
        const uint8_t* srcData[4] = { img.GetData(), nullptr, nullptr, nullptr };
        int srcStride[4] = { lastSwsW * 3, 0, 0, 0 };
        sws_scale(toYuv, srcData, srcStride, 0, lastSwsH, outFrame->data, outFrame->linesize);
        outFrame->pts = f;

        if (avcodec_send_frame(outVidCtx, outFrame) >= 0) {
            while (avcodec_receive_packet(outVidCtx, outPkt) >= 0) {
                av_packet_rescale_ts(outPkt, outVidCtx->time_base, outVidSt->time_base);
                outPkt->stream_index = outVidSt->index;
                av_interleaved_write_frame(outFmt, outPkt);
                av_packet_unref(outPkt);
            }
        }
        if (prog) prog->Update(std::min(90, (f * 90) / totalFrames));
    }

    avcodec_send_frame(outVidCtx, nullptr);
    while (avcodec_receive_packet(outVidCtx, outPkt) >= 0) {
        av_packet_rescale_ts(outPkt, outVidCtx->time_base, outVidSt->time_base);
        outPkt->stream_index = outVidSt->index;
        av_interleaved_write_frame(outFmt, outPkt);
        av_packet_unref(outPkt);
    }

    if (writeAudio && outAudCtx && outAudSt) {
        int rate = VideoCanvas::GetAudioSampleRate();
        size_t outAudioFrames = static_cast<size_t>(renderDur * rate);
        std::vector<int16_t> flatPcm(outAudioFrames * 2, 0);
        size_t srcTotalFrames = srcPcm.size() / 2;
        const auto& st = m_canvas->GetState();

        for (const auto& c : st.clips) {
            if (c.trackIndex < 0 || c.trackIndex >= static_cast<int>(st.tracks.size())) continue;
            if (st.tracks[c.trackIndex].type != NleTrackType::Audio || st.tracks[c.trackIndex].muted) continue;
            if (c.TimelineEnd() <= startT || c.timelineStart >= endT) continue;

            float vol = c.volume / 100.0f;
            float panL = c.balance > 0 ? (1.0f - c.balance / 100.0f) : 1.0f;
            float panR = c.balance < 0 ? (1.0f + c.balance / 100.0f) : 1.0f;
            double speed = std::max(1, c.speedPct) / 100.0;
            size_t dstStart = static_cast<size_t>(std::max(0.0, c.timelineStart - startT) * rate);
            size_t dstEnd = std::min(outAudioFrames, static_cast<size_t>(std::max(0.0, c.TimelineEnd() - startT) * rate));

            for (size_t f = dstStart; f < dstEnd; ++f) {
                double tlT = startT + static_cast<double>(f) / rate;
                double localT = tlT - c.timelineStart;
                double srcT = c.reverse ? (c.srcEnd - localT * speed) : (c.srcStart + localT * speed);
                size_t sf = static_cast<size_t>(std::clamp(srcT, 0.0, static_cast<double>(srcTotalFrames - 1) / rate) * rate);
                if (sf >= srcTotalFrames) continue;

                float fade = 1.0f;
                if (c.fadeIn > 0.01 && localT < c.fadeIn) fade = static_cast<float>(localT / c.fadeIn);
                double rem = c.TimelineEnd() - tlT;
                if (c.fadeOut > 0.01 && rem < c.fadeOut) fade = std::min(fade, static_cast<float>(rem / c.fadeOut));

                int32_t l = flatPcm[f * 2] + static_cast<int32_t>(srcPcm[sf * 2] * vol * panL * fade);
                int32_t r = flatPcm[f * 2 + 1] + static_cast<int32_t>(srcPcm[sf * 2 + 1] * vol * panR * fade);
                flatPcm[f * 2] = static_cast<int16_t>(std::clamp(l, -32768, 32767));
                flatPcm[f * 2 + 1] = static_cast<int16_t>(std::clamp(r, -32768, 32767));
            }
        }

        int chunk = (outAudCtx->frame_size > 0) ? outAudCtx->frame_size : 1024;
        AVFrame* aFrame = av_frame_alloc();
        aFrame->format = outAudCtx->sample_fmt;
        av_channel_layout_copy(&aFrame->ch_layout, &outAudCtx->ch_layout);
        aFrame->sample_rate = outAudCtx->sample_rate;
        aFrame->nb_samples = chunk;
        av_frame_get_buffer(aFrame, 0);

        int64_t aPts = 0;
        for (size_t pos = 0; pos < outAudioFrames; pos += chunk) {
            int n = static_cast<int>(std::min<size_t>(chunk, outAudioFrames - pos));
            av_frame_make_writable(aFrame);
            aFrame->nb_samples = n;
            const uint8_t* inPtr = reinterpret_cast<const uint8_t*>(flatPcm.data() + pos * 2);
            if (audSwr) swr_convert(audSwr, aFrame->data, n, &inPtr, n);
            else std::memcpy(aFrame->data[0], inPtr, static_cast<size_t>(n) * 2 * sizeof(int16_t));
            aFrame->pts = aPts;
            aPts += n;

            if (avcodec_send_frame(outAudCtx, aFrame) >= 0) {
                while (avcodec_receive_packet(outAudCtx, outPkt) >= 0) {
                    av_packet_rescale_ts(outPkt, outAudCtx->time_base, outAudSt->time_base);
                    outPkt->stream_index = outAudSt->index;
                    av_interleaved_write_frame(outFmt, outPkt);
                    av_packet_unref(outPkt);
                }
            }
        }
        avcodec_send_frame(outAudCtx, nullptr);
        while (avcodec_receive_packet(outAudCtx, outPkt) >= 0) {
            av_packet_rescale_ts(outPkt, outAudCtx->time_base, outAudSt->time_base);
            outPkt->stream_index = outAudSt->index;
            av_interleaved_write_frame(outFmt, outPkt);
            av_packet_unref(outPkt);
        }
        av_frame_free(&aFrame);
    }

    av_write_trailer(outFmt);
    if (prog) prog->Update(100);

    if (toYuv) sws_freeContext(toYuv);
    if (audSwr) swr_free(&audSwr);
    if (outAudCtx) avcodec_free_context(&outAudCtx);
    av_packet_free(&outPkt);
    av_frame_free(&outFrame);
    avcodec_free_context(&outVidCtx);
    if (!(outFmt->oformat->flags & AVFMT_NOFILE)) avio_closep(&outFmt->pb);
    avformat_free_context(outFmt);
    return true;
}

bool VideoEditor::SilentSave() {
    if (!m_isDirty || !m_projectManager || m_relativePath.empty()) return true;
    fs::path savePath = m_projectManager->GetEditedFilePath(m_relativePath);
    int res = m_toolsPanel ? m_toolsPanel->ChC_Resolution->GetSelection() : 0;
    int fps = m_toolsPanel ? m_toolsPanel->ChC_Fps->GetSelection() : 2;
    int cod = m_toolsPanel ? m_toolsPanel->ChC_Codec->GetSelection() : 0;
    int qlt = m_toolsPanel ? m_toolsPanel->Sld_Quality->GetValue() : 85;
    if (RenderTimelineToFile(savePath, cod, res, fps, qlt, true)) {
        m_projectManager->SaveVideoModification(m_relativePath, SerializeTimeline(m_canvas->GetState()));
        m_isDirty = false;
        UpdateTitleDirtyState();
        return true;
    }
    return false;
}

bool VideoEditor::Save() {
    if (!m_isDirty) { wxMessageBox(L"Nejsou k dispozici žádné neuložené změny.", L"Info", wxOK | wxICON_INFORMATION); return true; }
    if (SilentSave()) { wxMessageBox(L"Video bylo úspěšně uloženo!", L"Uloženo", wxOK | wxICON_INFORMATION); return true; }
    wxMessageBox(L"Chyba při ukládání videa!", L"Chyba", wxOK | wxICON_ERROR);
    return false;
}

void VideoEditor::RevertChanges() {
    if (m_relativePath.empty() || !m_projectManager) return;
    if (wxMessageBox(L"Obnovit původní video a zahodit všechny úpravy?", L"Obnova", wxYES_NO | wxICON_WARNING) != wxYES) return;
    m_projectManager->ClearVideoModifications(m_relativePath);
    fs::path edited = m_projectManager->GetEditedFilePath(m_relativePath);
    if (fs::exists(edited)) { m_canvas->Clear(); fs::remove(edited); }
    GlobalHistory::GetInstance().ClearHistory();
    LoadFile(m_relativePath, m_editRoot);
    if (m_pg) BuildPropertyGrid(m_pg);
}

void VideoEditor::ExportVideoOutside() {
    if (!m_canvas || !m_canvas->IsLoaded()) return;
    int cod = m_toolsPanel ? m_toolsPanel->ChC_Codec->GetSelection() : 0;
    wxString defExt = (cod == 2) ? ".mp4" : ".avi";
    wxFileDialog dlg(nullptr, L"Exportovat video", "", fs::path(m_relativePath).stem().string() + defExt,
        L"AVI Video (*.avi)|*.avi|MP4 Video (*.mp4)|*.mp4", wxFD_SAVE | wxFD_OVERWRITE_PROMPT);
    if (dlg.ShowModal() != wxID_OK) return;
    int res = m_toolsPanel ? m_toolsPanel->ChC_Resolution->GetSelection() : 0;
    int fps = m_toolsPanel ? m_toolsPanel->ChC_Fps->GetSelection() : 2;
    int qlt = m_toolsPanel ? m_toolsPanel->Sld_Quality->GetValue() : 85;
    if (RenderTimelineToFile(fs::path(dlg.GetPath().ToStdWstring()), cod, res, fps, qlt, true))
        wxMessageBox(L"Video bylo úspěšně exportováno!", L"Úspěch", wxOK | wxICON_INFORMATION);
}

void VideoEditor::ImportReplacementVideo() {
    wxFileDialog dlg(nullptr, L"Importovat video do stopy", "", "",
        L"Video (*.avi;*.mp4;*.mkv;*.mov)|*.avi;*.mp4;*.mkv;*.mov|Vše (*.*)|*.*", wxFD_OPEN | wxFD_FILE_MUST_EXIST);
    if (dlg.ShowModal() == wxID_OK && m_canvas) {
        m_canvas->AddClipToSelectedTrack(fs::path(dlg.GetPath().ToStdWstring()));
    }
}
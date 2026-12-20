#include "PaCanvas.h"
#include <wx/dcclient.h>
#include <wx/graphics.h>
#include <algorithm>
#include "GlobalHistory.h"
#include <cmath>

// Generic lambda-backed undo/redo command for PA timeline frame additions and removals.
class PaChangeCommand : public ICommand {
private:
    std::function<void()> m_undo;
    std::function<void()> m_execute;
    std::string m_desc;
public:
    PaChangeCommand(std::string desc, std::function<void()> undo, std::function<void()> execute)
        : m_desc(std::move(desc)), m_undo(std::move(undo)), m_execute(std::move(execute)) {}

    void Execute() override { m_execute(); }
    void Undo() override { m_undo(); }
    std::string GetModuleName() const override { return "PA Editor"; }
    std::string GetDescription() const override { return m_desc; }
};

// Initializes the double-buffered PA viewport, playback timer, and input/paint handlers.
PaCanvas::PaCanvas(wxWindow* parent)
    : wxPanel(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxFULL_REPAINT_ON_RESIZE), m_timer(this)
{
    SetDoubleBuffered(true);
    SetBackgroundStyle(wxBG_STYLE_PAINT);

    Bind(wxEVT_PAINT, &PaCanvas::OnPaint, this);
    Bind(wxEVT_SIZE, &PaCanvas::OnSize, this);
    Bind(wxEVT_MOUSEWHEEL, &PaCanvas::OnMouseWheel, this);
    Bind(wxEVT_MOTION, &PaCanvas::OnMouseDrag, this);
    Bind(wxEVT_LEFT_DOWN, &PaCanvas::OnMouseLeftDown, this);
    Bind(wxEVT_TIMER, &PaCanvas::OnTimer, this);
    Bind(wxEVT_CHAR_HOOK, &PaCanvas::OnCharHook, this);
}

PaCanvas::~PaCanvas() {
    if (m_timer.IsRunning()) m_timer.Stop();
}

void PaCanvas::ClearCanvas() {
    if (m_timer.IsRunning()) m_timer.Stop();
    m_scene = PaScene();
    m_gfxFrames.clear();
    m_isLoaded = false;
    m_filename = "";
    m_currentIndex = 0;
    m_currentSequence = 0;
    m_filterSequence = -1;
    m_selectedSeqIndex = -1;
    m_selectedFrameIndex = -1;
    m_isPlaying = false;
    m_hasUnsavedChanges = false;
    Refresh();
}

// Loads a decoded PaScene and its GFX frames, centers the first frame above the timeline, and selects frame 0.
void PaCanvas::LoadPaScene(const PaScene& scene, const std::vector<wxImage>& gfxFrames, const std::string& filename) {
    ClearCanvas();
    m_scene = scene;
    m_gfxFrames = gfxFrames;
    m_filename = filename;
    m_isLoaded = true;

    m_currentSequence = 0;
    for (size_t i = 0; i < m_scene.sequences.size(); i++) {
        if (!m_scene.sequences[i].empty()) {
            m_currentSequence = i;
            break;
        }
    }

    if (!m_gfxFrames.empty() && m_gfxFrames[0].IsOk()) {
        wxSize size = GetClientSize();
        m_camX = (size.GetWidth() - m_gfxFrames[0].GetWidth()) / 2.0f;
        m_camY = (size.GetHeight() - m_gfxFrames[0].GetHeight() - 100) / 2.0f;
    }

    if (!m_scene.sequences.empty() && m_currentSequence < m_scene.sequences.size() && !m_scene.sequences[m_currentSequence].empty()) {
        m_selectedSeqIndex = m_currentSequence;
        m_selectedFrameIndex = 0;
        m_currentIndex = 0;
        if (cb_FrameSelected) cb_FrameSelected(m_selectedSeqIndex, m_selectedFrameIndex);
    }

    Refresh();
}

void PaCanvas::SetSequenceFilter(int filterIndex) {
    m_filterSequence = filterIndex;
    if (filterIndex >= 0) m_currentSequence = filterIndex;
    m_currentIndex = 0;
    m_selectedSeqIndex = -1;
    m_selectedFrameIndex = -1;
    Refresh();
}

int PaCanvas::GetFilterSequence() const {
    return m_filterSequence;
}

wxColour PaCanvas::GetSequenceColor(int seqIndex) const {
    switch (seqIndex % 8) {
    case 0: return wxColour(200, 50, 50);
    case 1: return wxColour(200, 120, 50);
    case 2: return wxColour(200, 200, 50);
    case 3: return wxColour(100, 200, 50);
    case 4: return wxColour(50, 200, 100);
    case 5: return wxColour(50, 200, 200);
    case 6: return wxColour(50, 100, 200);
    case 7: return wxColour(150, 50, 200);
    default: return wxColour(100, 100, 100);
    }
}

// Starts or stops one-shot timer playback using each frame's delay (delay * 5 ms, min 10 ms).
void PaCanvas::TogglePlay() {
    if (!m_isLoaded || m_scene.sequences.empty()) return;
    m_isPlaying = !m_isPlaying;

    if (cb_PlaybackChanged) cb_PlaybackChanged(m_isPlaying);

    if (m_isPlaying) {
        m_selectedSeqIndex = -1;
        m_selectedFrameIndex = -1;
        if (cb_FrameSelected) cb_FrameSelected(-1, -1);

        int delay = 80;
        if (m_currentSequence < m_scene.sequences.size() && m_currentIndex < m_scene.sequences[m_currentSequence].size()) {
            delay = std::max(10, (int)(m_scene.sequences[m_currentSequence][m_currentIndex].delay * 5.0));
        }

        m_timer.Start(delay, true);
    }
    else {
        m_timer.Stop();
        m_selectedSeqIndex = m_currentSequence;
        m_selectedFrameIndex = m_currentIndex;
        if (cb_FrameSelected) cb_FrameSelected(m_selectedSeqIndex, m_selectedFrameIndex);
    }
    Refresh();
}

void PaCanvas::PausePlay() {
    if (!m_isPlaying) return;
    m_isPlaying = false;
    m_timer.Stop();

    if (cb_PlaybackChanged) cb_PlaybackChanged(false);

    m_selectedSeqIndex = m_currentSequence;
    m_selectedFrameIndex = m_currentIndex;
    if (cb_FrameSelected) cb_FrameSelected(m_selectedSeqIndex, m_selectedFrameIndex);

    Refresh();
}

// Advances to the next frame (wrapping to the next non-empty sequence when unfiltered) and reschedules the timer.
void PaCanvas::OnTimer(wxTimerEvent& event) {
    if (!m_isPlaying || !m_isLoaded || m_scene.sequences.empty()) return;

    if (m_currentSequence >= m_scene.sequences.size() || m_scene.sequences[m_currentSequence].empty()) return;

    const auto& activeSeq = m_scene.sequences[m_currentSequence];
    m_currentIndex++;

    if (m_currentIndex >= activeSeq.size()) {
        m_currentIndex = 0;
        if (m_filterSequence == -1) {
            m_currentSequence++;
            if (m_currentSequence >= m_scene.sequences.size() || m_scene.sequences[m_currentSequence].empty()) {
                m_currentSequence = 0;
            }
        }
    }

    int delay = std::max(10, (int)(m_scene.sequences[m_currentSequence][m_currentIndex].delay * 5.0));
    m_timer.Start(delay, true);
    Refresh();
}

void PaCanvas::OnCharHook(wxKeyEvent& event) {
    if (event.GetKeyCode() == WXK_DELETE || event.GetKeyCode() == WXK_BACK) {
        RemoveSelectedFrame();
        return;
    }
    event.Skip();
}

// Maps a horizontal click/drag X coordinate on the bottom timeline bar to the nearest frame dot.
void PaCanvas::SeekTimeline(int mouseX) {
    if (!m_isLoaded || m_scene.sequences.empty()) return;

    wxSize size = GetClientSize();

    if (m_filterSequence != -1) {
        if (m_currentSequence >= m_scene.sequences.size() || m_scene.sequences[m_currentSequence].empty()) return;

        double stepX = ((double)size.GetWidth() - 40.0) / std::max(1, (int)m_scene.sequences[m_currentSequence].size() - 1);
        int clickedIndex = (mouseX - 20.0 + (stepX / 2.0)) / stepX;

        if (clickedIndex >= 0 && clickedIndex < m_scene.sequences[m_currentSequence].size()) {
            m_currentIndex = clickedIndex;
            m_selectedSeqIndex = m_currentSequence;
            m_selectedFrameIndex = clickedIndex;
            if (cb_FrameSelected) cb_FrameSelected(m_selectedSeqIndex, m_selectedFrameIndex);
            Refresh();
        }
    }
    else {
        int totalFrames = 0;
        for (const auto& seq : m_scene.sequences) {
            if (!seq.empty()) totalFrames += seq.size();
        }
        if (totalFrames == 0) return;

        double stepX = ((double)size.GetWidth() - 40.0) / std::max(1, totalFrames - 1);
        int clickedTotalIdx = (mouseX - 20.0 + (stepX / 2.0)) / stepX;

        if (clickedTotalIdx >= 0 && clickedTotalIdx < totalFrames) {
            int accum = 0;
            for (size_t s = 0; s < m_scene.sequences.size(); ++s) {
                if (m_scene.sequences[s].empty()) continue;
                if (clickedTotalIdx >= accum && clickedTotalIdx < accum + m_scene.sequences[s].size()) {
                    m_currentSequence = s;
                    m_currentIndex = clickedTotalIdx - accum;
                    m_selectedSeqIndex = s;
                    m_selectedFrameIndex = m_currentIndex;
                    if (cb_FrameSelected) cb_FrameSelected(m_selectedSeqIndex, m_selectedFrameIndex);
                    Refresh();
                    return;
                }
                accum += m_scene.sequences[s].size();
            }
        }
    }
}

void PaCanvas::OnMouseLeftDown(wxMouseEvent& event) {
    SetFocus();
    wxSize size = GetClientSize();
    if (event.GetY() > size.GetHeight() - 100) {
        SeekTimeline(event.GetX());
    }
}

void PaCanvas::OnMouseDrag(wxMouseEvent& event) {
    if (event.LeftIsDown() && event.GetY() > GetClientSize().GetHeight() - 100) {
        SeekTimeline(event.GetX());
    }
    else if (event.MiddleIsDown() || event.RightIsDown()) {
        m_camX += (float)(event.GetX() - m_lastMouseX) / m_zoom;
        m_camY += (float)(event.GetY() - m_lastMouseY) / m_zoom;
        Refresh();
    }
    m_lastMouseX = event.GetX();
    m_lastMouseY = event.GetY();
}

void PaCanvas::OnMouseWheel(wxMouseEvent& event) {
    float oldZoom = m_zoom;
    if (event.GetWheelRotation() > 0) m_zoom *= 1.1f;
    else m_zoom *= 0.9f;
    if (m_zoom < 0.1f) m_zoom = 0.1f;
    if (m_zoom > 5.0f) m_zoom = 5.0f;

    float mouseX = (float)event.GetX();
    float mouseY = (float)event.GetY();
    m_camX = (mouseX / m_zoom) - ((mouseX / oldZoom) - m_camX);
    m_camY = (mouseY / m_zoom) - ((mouseY / oldZoom) - m_camY);
    Refresh();
}

void PaCanvas::OnSize(wxSizeEvent& event) { Refresh(); event.Skip(); }

void PaCanvas::ReplaceSequences(const std::vector<std::vector<PaAction>>& newSeqs) {
    m_scene.sequences = newSeqs;
    m_hasUnsavedChanges = true;

    if (m_selectedSeqIndex != -1 && m_selectedSeqIndex < m_scene.sequences.size()) {
        if (m_selectedFrameIndex >= m_scene.sequences[m_selectedSeqIndex].size()) {
            m_selectedFrameIndex = m_scene.sequences[m_selectedSeqIndex].size() - 1;
        }
    }

    Refresh();
    if (cb_GraphChanged) cb_GraphChanged();
}

// Renders the active GFX sprite frame and the bottom 100px timeline bar with sequence color bands,
// event diamonds, edited-frame dots, selection box, playhead, and status readout.
void PaCanvas::OnPaint(wxPaintEvent& event) {
    wxPaintDC dc(this);
    wxSize size = GetClientSize();

    bool isDark = wxSystemSettings::GetAppearance().IsDark();

    dc.SetBrush(wxBrush(isDark ? wxColour(25, 25, 25) : wxColour(242, 244, 248)));
    dc.SetPen(*wxTRANSPARENT_PEN);
    dc.DrawRectangle(0, 0, size.GetWidth(), size.GetHeight());

    if (!m_isLoaded) {
        dc.SetTextForeground(isDark ? wxColour(150, 150, 150) : wxColour(100, 105, 115));
        dc.DrawText(L"Vyberte .pa soubor pro zobrazení animace", (size.GetWidth() - 200) / 2, size.GetHeight() / 2);
        return;
    }

    wxGraphicsContext* gc = wxGraphicsContext::Create(dc);
    if (!gc) return;

    // 1. Active sprite frame
    gc->PushState();
    gc->Scale(m_zoom, m_zoom);
    gc->Translate(m_camX, m_camY);

    if (m_currentSequence < m_scene.sequences.size() && m_currentIndex < m_scene.sequences[m_currentSequence].size()) {
        const PaAction& action = m_scene.sequences[m_currentSequence][m_currentIndex];
        if (action.gfxFrameIndex >= 0 && action.gfxFrameIndex < m_gfxFrames.size()) {
            wxBitmap frameBmp(m_gfxFrames[action.gfxFrameIndex]);
            if (frameBmp.IsOk()) {
                gc->DrawBitmap(frameBmp, 0, 0, frameBmp.GetWidth(), frameBmp.GetHeight());
            }
        }
    }
    gc->PopState();

    // 2. Bottom timeline panel
    double timelineY = (double)size.GetHeight() - 50.0;
    wxColour hudCol = isDark ? wxColour(255, 255, 255) : wxColour(30, 35, 45);
    wxColour trackCol = isDark ? wxColour(70, 70, 70) : wxColour(175, 180, 190);

    gc->SetBrush(wxBrush(isDark ? wxColour(35, 35, 40, 240) : wxColour(232, 235, 240, 245)));
    gc->SetPen(*wxTRANSPARENT_PEN);
    gc->DrawRectangle(0, size.GetHeight() - 100, size.GetWidth(), 100);

    gc->SetPen(wxPen(isDark ? wxColour(60, 60, 65) : wxColour(200, 205, 212), 1));
    gc->StrokeLine(0, size.GetHeight() - 100, size.GetWidth(), size.GetHeight() - 100);

    if (m_filterSequence != -1) {
        if (m_currentSequence < m_scene.sequences.size() && !m_scene.sequences[m_currentSequence].empty()) {
            const auto& activeSeq = m_scene.sequences[m_currentSequence];
            double stepX = ((double)size.GetWidth() - 40.0) / std::max(1, (int)activeSeq.size() - 1);
            wxColour seqColor = GetSequenceColor(m_currentSequence);

            gc->SetPen(wxPen(trackCol, 2));
            gc->StrokeLine(20.0, timelineY, (double)size.GetWidth() - 20.0, timelineY);

            for (size_t i = 0; i < activeSeq.size(); i++) {
                double x = 20.0 + (i * stepX);
                const PaAction& action = activeSeq[i];

                if (m_selectedSeqIndex == m_currentSequence && m_selectedFrameIndex == (int)i) {
                    gc->SetBrush(wxBrush(wxColour(0, 200, 255, 40)));
                    gc->SetPen(wxPen(wxColour(0, 200, 255), 2));
                    gc->DrawRoundedRectangle(x - 8.0, timelineY - 20.0, 16.0, 40.0, 4.0);
                }

                if (action.eventId > 0) {
                    gc->SetBrush(wxBrush(wxColour(255, 50, 50)));
                    gc->SetPen(wxPen(wxColour(255, 100, 100), 1));
                    wxPoint2DDouble poly[4] = { { x, timelineY - 6.0 },{ x + 6.0, timelineY },{ x, timelineY + 6.0 },{ x - 6.0, timelineY } };
                    gc->DrawLines(4, poly);
                }
                else {
                    gc->SetBrush(wxBrush(seqColor));
                    gc->SetPen(wxPen(wxColour(30, 30, 30), 1));
                    gc->DrawEllipse(x - 3.0, timelineY - 3.0, 6.0, 6.0);
                }

                if (action.isEdited) {
                    gc->SetBrush(wxBrush(wxColour(255, 200, 0)));
                    gc->SetPen(*wxTRANSPARENT_PEN);
                    gc->DrawEllipse(x - 2.0, timelineY + 6.0, 4.0, 4.0);
                }
            }

            double playheadX = 20.0 + (m_currentIndex * stepX);
            gc->SetPen(wxPen(hudCol, 2));
            gc->StrokeLine(playheadX, timelineY - 25.0, playheadX, timelineY + 25.0);

            wxPoint2DDouble playheadTop[3] = { { playheadX - 6.0, timelineY - 25.0 },{ playheadX + 6.0, timelineY - 25.0 },{ playheadX, timelineY - 18.0 } };
            gc->SetBrush(wxBrush(hudCol));
            gc->SetPen(*wxTRANSPARENT_PEN);
            gc->DrawLines(3, playheadTop);
        }
    }
    else {
        int totalFrames = 0;
        for (const auto& seq : m_scene.sequences) {
            if (!seq.empty()) totalFrames += seq.size();
        }
        if (totalFrames > 0) {
            double stepX = ((double)size.GetWidth() - 40.0) / std::max(1, totalFrames - 1);
            double currentX = 20.0;
            double accumPlayhead = 20.0;

            gc->SetPen(wxPen(trackCol, 2));
            gc->StrokeLine(20.0, timelineY, (double)size.GetWidth() - 20.0, timelineY);

            for (size_t s = 0; s < m_scene.sequences.size(); ++s) {
                if (m_scene.sequences[s].empty()) continue;

                wxColour seqColor = GetSequenceColor(s);
                double lineEnd = currentX + (m_scene.sequences[s].size() - 1) * stepX;

                gc->SetPen(wxPen(wxColour(seqColor.Red(), seqColor.Green(), seqColor.Blue(), 100), 4));
                gc->StrokeLine(currentX, timelineY + 12.0, lineEnd, timelineY + 12.0);

                for (size_t i = 0; i < m_scene.sequences[s].size(); i++) {
                    double x = currentX + (i * stepX);
                    const PaAction& action = m_scene.sequences[s][i];

                    if (m_selectedSeqIndex == (int)s && m_selectedFrameIndex == (int)i) {
                        gc->SetBrush(wxBrush(wxColour(0, 200, 255, 40)));
                        gc->SetPen(wxPen(wxColour(0, 200, 255), 2));
                        gc->DrawRoundedRectangle(x - 8.0, timelineY - 20.0, 16.0, 40.0, 4.0);
                    }

                    if (action.eventId > 0) {
                        gc->SetBrush(wxBrush(wxColour(255, 50, 50)));
                        gc->SetPen(wxPen(wxColour(255, 100, 100), 1));
                        wxPoint2DDouble poly[4] = { { x, timelineY - 5.0 },{ x + 5.0, timelineY },{ x, timelineY + 5.0 },{ x - 5.0, timelineY } };
                        gc->DrawLines(4, poly);
                    }
                    else {
                        gc->SetBrush(wxBrush(seqColor));
                        gc->SetPen(wxPen(wxColour(30, 30, 30), 1));
                        gc->DrawEllipse(x - 2.5, timelineY - 2.5, 5.0, 5.0);
                    }

                    if (action.isEdited) {
                        gc->SetBrush(wxBrush(wxColour(255, 200, 0)));
                        gc->SetPen(*wxTRANSPARENT_PEN);
                        gc->DrawEllipse(x - 2.0, timelineY + 6.0, 4.0, 4.0);
                    }

                    if (s == m_currentSequence && i == m_currentIndex) accumPlayhead = x;
                }
                currentX += m_scene.sequences[s].size() * stepX;
            }

            gc->SetPen(wxPen(hudCol, 2));
            gc->StrokeLine(accumPlayhead, timelineY - 25.0, accumPlayhead, timelineY + 25.0);

            wxPoint2DDouble playheadTop[3] = { { accumPlayhead - 6.0, timelineY - 25.0 },{ accumPlayhead + 6.0, timelineY - 25.0 },{ accumPlayhead, timelineY - 18.0 } };
            gc->SetBrush(wxBrush(hudCol));
            gc->SetPen(*wxTRANSPARENT_PEN);
            gc->DrawLines(3, playheadTop);
        }
    }

    // 3. Active frame status text
    gc->SetFont(wxFont(10, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), hudCol);
    if (m_currentSequence < m_scene.sequences.size() && !m_scene.sequences[m_currentSequence].empty()) {
        const PaAction& cur = m_scene.sequences[m_currentSequence][m_currentIndex];
        wxString status = wxString::Format("Snímek: %d | Action ID: %d | Z-Offset: %d | Event: %d", cur.gfxFrameIndex, cur.seqCounter, cur.moveY, cur.eventId);
        if (!m_isPlaying) status += " (PAUZA - Mezerník pro přehrání)";
        gc->DrawText(status, 20, size.GetHeight() - 90);
    }

    delete gc;
}

// Duplicates the selected (or last) frame in the active sequence and pushes an undoable command.
void PaCanvas::AddFrame() {
    if (!m_isLoaded || m_scene.sequences.empty()) return;
    int targetSeq = m_selectedSeqIndex != -1 ? m_selectedSeqIndex : m_currentSequence;

    PaAction newAction = { 0, 10, 0, 0, 0, 0, true };
    if (!m_scene.sequences[targetSeq].empty()) {
        int refIdx = m_selectedFrameIndex != -1 ? m_selectedFrameIndex : m_scene.sequences[targetSeq].size() - 1;
        newAction = m_scene.sequences[targetSeq][refIdx];
        newAction.isEdited = true;
    }

    auto oldSeqs = m_scene.sequences;
    auto newSeqs = m_scene.sequences;

    int newFrameIdx = m_selectedFrameIndex != -1 ? m_selectedFrameIndex + 1 : newSeqs[targetSeq].size();

    if (m_selectedFrameIndex != -1) {
        newSeqs[targetSeq].insert(newSeqs[targetSeq].begin() + m_selectedFrameIndex + 1, newAction);
    }
    else {
        newSeqs[targetSeq].push_back(newAction);
    }

    auto execute = [this, newSeqs, targetSeq, newFrameIdx]() {
        m_scene.sequences = newSeqs;
        m_selectedSeqIndex = targetSeq;
        m_selectedFrameIndex = newFrameIdx;
        m_hasUnsavedChanges = true;
        if (cb_FrameSelected) cb_FrameSelected(targetSeq, m_selectedFrameIndex);
        Refresh();
        };

    auto undo = [this, oldSeqs]() {
        m_scene.sequences = oldSeqs;
        m_hasUnsavedChanges = true;
        Refresh();
        };

    GlobalHistory::GetInstance().AddCommand(std::make_shared<PaChangeCommand>("Přidán PA snímek", undo, execute));
}

// Removes the selected frame (preventing deletion of the last frame in a sequence) and pushes an undoable command.
void PaCanvas::RemoveSelectedFrame() {
    if (!m_isLoaded || m_selectedSeqIndex == -1 || m_selectedFrameIndex == -1) return;
    if (m_scene.sequences[m_selectedSeqIndex].size() <= 1) {
        wxMessageBox(L"Nelze smazat poslední snímek v sekvenci!", L"Upozornění", wxICON_WARNING);
        return;
    }

    auto oldSeqs = m_scene.sequences;
    auto newSeqs = m_scene.sequences;
    newSeqs[m_selectedSeqIndex].erase(newSeqs[m_selectedSeqIndex].begin() + m_selectedFrameIndex);

    int oldSeqIdx = m_selectedSeqIndex;
    int oldFrameIdx = m_selectedFrameIndex;

    int nextFrameIdx = m_selectedFrameIndex;
    if (nextFrameIdx >= newSeqs[oldSeqIdx].size()) {
        nextFrameIdx = newSeqs[oldSeqIdx].size() - 1;
    }

    auto execute = [this, newSeqs, oldSeqIdx, nextFrameIdx]() {
        m_scene.sequences = newSeqs;
        m_selectedSeqIndex = oldSeqIdx;
        m_selectedFrameIndex = nextFrameIdx;
        m_hasUnsavedChanges = true;
        if (cb_FrameSelected) cb_FrameSelected(m_selectedSeqIndex, m_selectedFrameIndex);
        Refresh();
        };

    auto undo = [this, oldSeqs, oldSeqIdx, oldFrameIdx]() {
        m_scene.sequences = oldSeqs;
        m_selectedSeqIndex = oldSeqIdx;
        m_selectedFrameIndex = oldFrameIdx;
        m_hasUnsavedChanges = true;
        if (cb_FrameSelected) cb_FrameSelected(m_selectedSeqIndex, m_selectedFrameIndex);
        Refresh();
        };

    GlobalHistory::GetInstance().AddCommand(std::make_shared<PaChangeCommand>("Smazán PA snímek", undo, execute));
}
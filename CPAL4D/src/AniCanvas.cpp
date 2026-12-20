#include "AniCanvas.h"
#include "GlobalHistory.h"
#include <wx/dcclient.h>
#include <wx/graphics.h>
#include <wx/msgdlg.h>
#include <algorithm>
#include <cmath>

// Generic lambda-backed undo/redo command for timeline edits made directly on the canvas.
class AniCanvasCommand : public ICommand {
private:
    std::function<void()> m_undo;
    std::function<void()> m_execute;
    std::string m_desc;
public:
    AniCanvasCommand(std::string desc, std::function<void()> undo, std::function<void()> execute)
        : m_desc(std::move(desc)), m_undo(std::move(undo)), m_execute(std::move(execute)) {}

    void Execute() override { m_execute(); }
    void Undo() override { m_undo(); }
    std::string GetModuleName() const override { return "ANI Editor"; }
    std::string GetDescription() const override { return m_desc; }
};

// Initializes the double-buffered viewport, playback timer, and mouse/keyboard event bindings.
AniCanvas::AniCanvas(wxWindow* parent)
    : wxPanel(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxFULL_REPAINT_ON_RESIZE | wxWANTS_CHARS)
    , m_timer(this)
{
    SetDoubleBuffered(true);
    SetBackgroundStyle(wxBG_STYLE_PAINT);

    Bind(wxEVT_PAINT, &AniCanvas::OnPaint, this);
    Bind(wxEVT_TIMER, &AniCanvas::OnTimer, this);
    Bind(wxEVT_SIZE, &AniCanvas::OnSize, this);
    Bind(wxEVT_MOUSEWHEEL, &AniCanvas::OnMouseWheel, this);
    Bind(wxEVT_LEFT_DOWN, &AniCanvas::OnMouseLeftDown, this);
    Bind(wxEVT_MOTION, &AniCanvas::OnMouseDrag, this);
    Bind(wxEVT_CHAR_HOOK, &AniCanvas::OnCharHook, this);
    // Grab keyboard focus on hover so arrow/Delete shortcuts work without an extra click
    Bind(wxEVT_ENTER_WINDOW, [this](wxMouseEvent& e) { SetFocus(); e.Skip(); });
}

AniCanvas::~AniCanvas() {
    if (m_timer.IsRunning()) m_timer.Stop();
}

// Stops playback and resets all sequence data, cached bitmaps, selection, and camera state.
void AniCanvas::ClearAnimation() {
    if (m_timer.IsRunning()) m_timer.Stop();
    m_seq = AniSequence();
    m_frames.clear();
    m_isLoaded = false;
    m_hasUnsavedChanges = false;
    m_currentStep = 0;
    m_selectedStep = -1;
    m_isPlaying = false;
    m_useCustomDuration = false;
    m_roomWidth = 800;
    m_roomHeight = 600;
    m_zoom = 1.0f;
    m_camX = 0.0f;
    m_camY = 0.0f;
    m_needsAutoFit = false;
    Refresh();
}

// Returns the active delay (ms) for the current step, honoring any global duration override.
int AniCanvas::GetActiveStepDuration() const {
    if (m_useCustomDuration) return std::max(1, m_customDuration);
    if (m_currentStep >= 0 && m_currentStep < static_cast<int>(m_seq.frames.size())) {
        int d = m_seq.frames[m_currentStep].durationMs;
        if (d > 0) return d;
    }
    return std::max(1, m_customDuration);
}

// Overrides per-frame CHNK 7 timing with a fixed playback interval and restarts the timer if playing.
void AniCanvas::SetCustomDuration(int ms) {
    if (ms < 1) ms = 1;
    m_customDuration = ms;
    m_useCustomDuration = true;

    if (m_isPlaying) {
        m_timer.Start(GetActiveStepDuration(), wxTIMER_ONE_SHOT);
    }
    if (cb_StepChanged) cb_StepChanged(m_currentStep);
    Refresh();
}

// Moves the playhead to the given step index, optionally updating the selected keyframe.
void AniCanvas::SetCurrentStep(int step, bool selectKeyframe) {
    if (m_seq.frames.empty()) return;
    step = std::clamp(step, 0, static_cast<int>(m_seq.frames.size()) - 1);
    m_currentStep = step;
    if (selectKeyframe) {
        m_selectedStep = step;
    }
    if (cb_StepChanged) cb_StepChanged(m_currentStep);
    Refresh();
}

// Fits and centers the virtual stage in the viewport area above the 100px bottom timeline bar.
void AniCanvas::AutoFit() {
    wxSize size = GetClientSize();
    int availH = size.GetHeight() - 100;
    if (size.GetWidth() < 100 || availH < 100) return;

    m_needsAutoFit = false;

    float targetW = static_cast<float>(m_roomWidth);
    float targetH = static_cast<float>(m_roomHeight);

    float zoomX = static_cast<float>(size.GetWidth()) / targetW;
    float zoomY = static_cast<float>(availH) / targetH;

    // Leave an 8% margin around the stage border
    m_zoom = std::clamp(std::min(zoomX, zoomY) * 0.92f, 0.1f, 5.0f);

    m_camX = (static_cast<float>(size.GetWidth()) / m_zoom - targetW) / 2.0f;
    m_camY = (static_cast<float>(availH) / m_zoom - targetH) / 2.0f;

    Refresh();
}

// Loads a decoded animation sequence and converts its raw GFX frames into cached bitmaps.
void AniCanvas::LoadAnimation(const AniSequence& seq, const std::vector<wxImage>& rawFrames) {
    ClearAnimation();

    m_seq = seq;
    m_isLoaded = true;
    m_customDuration = (seq.defaultDurationMs > 0) ? seq.defaultDurationMs : 40;
    m_useCustomDuration = false;
    m_roomWidth = 800;
    m_roomHeight = 600;

    // Convert each GFX image to wxBitmap and preserve its sprite pivot offsets
    for (const auto& img : rawFrames) {
        AniCachedFrame cf;
        if (img.IsOk()) {
            cf.bitmap = wxBitmap(img);
            cf.width = img.GetWidth();
            cf.height = img.GetHeight();
            cf.offsetX = img.HasOption("OffsetX") ? img.GetOptionInt("OffsetX") : 0;
            cf.offsetY = img.HasOption("OffsetY") ? img.GetOptionInt("OffsetY") : 0;

            if (cf.width >= 640 && cf.height >= 480) {
                m_roomWidth = std::max(m_roomWidth, cf.width);
                m_roomHeight = std::max(m_roomHeight, cf.height);
            }
        }
        m_frames.push_back(cf);
    }

    // Expand virtual stage bounds if any positioned keyframe extends past the default room size
    for (const auto& f : m_seq.frames) {
        if (f.frameIndex >= 0 && f.frameIndex < static_cast<int>(m_frames.size())) {
            const auto& cf = m_frames[f.frameIndex];
            int right = f.x + cf.offsetX + cf.width;
            int bottom = f.y + cf.offsetY + cf.height;
            if (right > m_roomWidth) m_roomWidth = right;
            if (bottom > m_roomHeight) m_roomHeight = bottom;
        }
    }

    if (!m_seq.frames.empty()) {
        m_currentStep = 0;
        m_selectedStep = 0;
        if (cb_StepChanged) cb_StepChanged(0);
    }

    // Defer auto-fit if the panel hasn't been laid out to its final size yet
    m_needsAutoFit = true;
    AutoFit();
    Refresh();
}

void AniCanvas::TogglePlay() {
    if (m_isPlaying) Pause();
    else Play();
}

// Starts looping playback from the current step and clears keyframe selection while running.
void AniCanvas::Play() {
    if (!m_isLoaded || m_seq.frames.empty() || m_isPlaying) return;
    m_isPlaying = true;
    m_selectedStep = -1;
    if (cb_PlaybackChanged) cb_PlaybackChanged(true);
    if (cb_StepChanged) cb_StepChanged(m_currentStep);
    // One-shot timer lets each step schedule its own per-frame CHNK 7 duration
    m_timer.Start(GetActiveStepDuration(), wxTIMER_ONE_SHOT);
    Refresh();
}

// Pauses playback and selects the current step so it can be edited immediately.
void AniCanvas::Pause() {
    if (!m_isPlaying) return;
    m_isPlaying = false;
    m_timer.Stop();
    m_selectedStep = m_currentStep;
    if (cb_PlaybackChanged) cb_PlaybackChanged(false);
    if (cb_StepChanged) cb_StepChanged(m_currentStep);
    Refresh();
}

// Stops playback and rewinds the playhead back to step 0.
void AniCanvas::Stop() {
    m_isPlaying = false;
    m_timer.Stop();
    m_currentStep = 0;
    m_selectedStep = m_seq.frames.empty() ? -1 : 0;
    if (cb_PlaybackChanged) cb_PlaybackChanged(false);
    if (cb_StepChanged) cb_StepChanged(m_currentStep);
    Refresh();
}

// Advances to the next step (wrapping around) and schedules the next one-shot tick.
void AniCanvas::OnTimer(wxTimerEvent& event) {
    if (m_seq.frames.empty() || !m_isPlaying) return;

    m_currentStep = (m_currentStep + 1) % static_cast<int>(m_seq.frames.size());
    if (cb_StepChanged) cb_StepChanged(m_currentStep);
    m_timer.Start(GetActiveStepDuration(), wxTIMER_ONE_SHOT);
    Refresh();
}

// Converts an X coordinate on the 20px-padded timeline track into the nearest step index.
void AniCanvas::SeekTimeline(int mouseX) {
    if (!m_isLoaded || m_seq.frames.empty()) return;
    if (m_isPlaying) Pause();

    wxSize size = GetClientSize();
    int totalFrames = static_cast<int>(m_seq.frames.size());
    double stepX = (static_cast<double>(size.GetWidth()) - 40.0) / std::max(1, totalFrames - 1);
    int clickedIdx = static_cast<int>((mouseX - 20.0 + (stepX / 2.0)) / stepX);
    clickedIdx = std::clamp(clickedIdx, 0, totalFrames - 1);

    m_currentStep = clickedIdx;
    m_selectedStep = clickedIdx;
    if (cb_StepChanged) cb_StepChanged(m_currentStep);
    Refresh();
}

// Handles clicks in the bottom 100px timeline region and records anchor coordinates for panning.
void AniCanvas::OnMouseLeftDown(wxMouseEvent& event) {
    SetFocus();
    wxSize size = GetClientSize();
    if (event.GetY() > size.GetHeight() - 100) {
        SeekTimeline(event.GetX());
    }
    m_lastMouseX = event.GetX();
    m_lastMouseY = event.GetY();
}

// Supports left-drag scrubbing on the timeline and middle/right-drag camera panning.
void AniCanvas::OnMouseDrag(wxMouseEvent& event) {
    if (event.LeftIsDown() && event.GetY() > GetClientSize().GetHeight() - 100) {
        SeekTimeline(event.GetX());
    }
    else if (event.MiddleIsDown() || event.RightIsDown()) {
        if (m_lastMouseX != -1 && m_lastMouseY != -1) {
            m_camX += static_cast<float>(event.GetX() - m_lastMouseX) / m_zoom;
            m_camY += static_cast<float>(event.GetY() - m_lastMouseY) / m_zoom;
            Refresh();
        }
    }
    m_lastMouseX = event.GetX();
    m_lastMouseY = event.GetY();
}

// Handles Left/Right frame stepping and Delete/Backspace frame removal while paused.
void AniCanvas::OnCharHook(wxKeyEvent& event) {
    int key = event.GetKeyCode();
    if (key == WXK_DELETE || key == WXK_BACK) {
        if (!m_isPlaying) RemoveSelectedFrame();
        return;
    }
    else if (key == WXK_LEFT && !m_isPlaying && !m_seq.frames.empty()) {
        SetCurrentStep(m_currentStep - 1, true);
        return;
    }
    else if (key == WXK_RIGHT && !m_isPlaying && !m_seq.frames.empty()) {
        SetCurrentStep(m_currentStep + 1, true);
        return;
    }
    event.Skip();
}

void AniCanvas::OnSize(wxSizeEvent& event) {
    if (m_needsAutoFit) AutoFit();
    Refresh();
    event.Skip();
}

// Zooms toward/away from the mouse cursor by adjusting camera offset to keep the point under the cursor fixed.
void AniCanvas::OnMouseWheel(wxMouseEvent& event) {
    float oldZoom = m_zoom;
    if (event.GetWheelRotation() > 0) m_zoom *= 1.1f;
    else m_zoom *= 0.9f;

    m_zoom = std::clamp(m_zoom, 0.1f, 5.0f);

    float mouseX = static_cast<float>(event.GetX());
    float mouseY = static_cast<float>(event.GetY());

    m_camX = (mouseX / m_zoom) - ((mouseX / oldZoom) - m_camX);
    m_camY = (mouseY / m_zoom) - ((mouseY / oldZoom) - m_camY);

    Refresh();
}

// Duplicates the selected (or last) frame immediately after it and pushes an undoable snapshot.
void AniCanvas::AddFrame() {
    if (!m_isLoaded || m_isPlaying) return;

    AniFrameDef newFrame;
    newFrame.durationMs = m_seq.defaultDurationMs > 0 ? m_seq.defaultDurationMs : 40;
    newFrame.zOrder = 10;
    newFrame.isEdited = true;

    int insertPos = static_cast<int>(m_seq.frames.size());
    if (!m_seq.frames.empty()) {
        int refIdx = (m_selectedStep >= 0 && m_selectedStep < static_cast<int>(m_seq.frames.size()))
            ? m_selectedStep
            : static_cast<int>(m_seq.frames.size()) - 1;
        newFrame = m_seq.frames[refIdx];
        newFrame.isEdited = true;
        insertPos = refIdx + 1;
    }

    auto oldFrames = m_seq.frames;
    auto newFrames = m_seq.frames;
    newFrames.insert(newFrames.begin() + insertPos, newFrame);

    int prevSel = m_selectedStep;
    auto execute = [this, newFrames, insertPos]() {
        m_seq.frames = newFrames;
        m_currentStep = insertPos;
        m_selectedStep = insertPos;
        m_hasUnsavedChanges = true;
        if (cb_FramesModified) cb_FramesModified();
        if (cb_StepChanged) cb_StepChanged(m_currentStep);
        Refresh();
        };

    auto undo = [this, oldFrames, prevSel]() {
        m_seq.frames = oldFrames;
        m_selectedStep = std::clamp(prevSel, 0, std::max(0, static_cast<int>(oldFrames.size()) - 1));
        m_currentStep = m_selectedStep;
        m_hasUnsavedChanges = true;
        if (cb_FramesModified) cb_FramesModified();
        if (cb_StepChanged) cb_StepChanged(m_currentStep);
        Refresh();
        };

    execute();
    GlobalHistory::GetInstance().AddCommand(std::make_shared<AniCanvasCommand>("Přidán ANI snímek", undo, execute));
}

// Removes the currently selected frame (keeping at least one frame) and registers an undo command.
void AniCanvas::RemoveSelectedFrame() {
    if (!m_isLoaded || m_isPlaying || m_selectedStep < 0 || m_selectedStep >= static_cast<int>(m_seq.frames.size())) return;
    if (m_seq.frames.size() <= 1) {
        wxMessageBox(L"Nelze smazat poslední snímek v animaci!", L"Upozornění", wxICON_WARNING);
        return;
    }

    auto oldFrames = m_seq.frames;
    auto newFrames = m_seq.frames;
    int removedIdx = m_selectedStep;
    newFrames.erase(newFrames.begin() + removedIdx);

    int nextIdx = std::min(removedIdx, static_cast<int>(newFrames.size()) - 1);

    auto execute = [this, newFrames, nextIdx]() {
        m_seq.frames = newFrames;
        m_currentStep = nextIdx;
        m_selectedStep = nextIdx;
        m_hasUnsavedChanges = true;
        if (cb_FramesModified) cb_FramesModified();
        if (cb_StepChanged) cb_StepChanged(m_currentStep);
        Refresh();
        };

    auto undo = [this, oldFrames, removedIdx]() {
        m_seq.frames = oldFrames;
        m_currentStep = removedIdx;
        m_selectedStep = removedIdx;
        m_hasUnsavedChanges = true;
        if (cb_FramesModified) cb_FramesModified();
        if (cb_StepChanged) cb_StepChanged(m_currentStep);
        Refresh();
        };

    execute();
    GlobalHistory::GetInstance().AddCommand(std::make_shared<AniCanvasCommand>("Smazán ANI snímek", undo, execute));
}

// Replaces the entire frame list (used by PropertyGrid/dialog edits and undo/redo) and clamps cursors.
void AniCanvas::ReplaceFrames(const std::vector<AniFrameDef>& newFrames) {
    m_seq.frames = newFrames;
    m_useCustomDuration = false;
    m_hasUnsavedChanges = true;

    if (m_currentStep >= static_cast<int>(m_seq.frames.size())) {
        m_currentStep = std::max(0, static_cast<int>(m_seq.frames.size()) - 1);
    }
    if (m_selectedStep >= static_cast<int>(m_seq.frames.size())) {
        m_selectedStep = m_currentStep;
    }

    if (cb_FramesModified) cb_FramesModified();
    if (cb_StepChanged) cb_StepChanged(m_currentStep);
    Refresh();
}

// Renders the virtual stage, active sprite frame with pivot marker, and bottom keyframe timeline bar.
void AniCanvas::OnPaint(wxPaintEvent& event) {
    wxPaintDC dc(this);
    wxSize size = GetClientSize();

    bool isDark = wxSystemSettings::GetAppearance().IsDark();

    // Clear viewport background
    dc.SetBrush(wxBrush(isDark ? wxColour(25, 25, 25) : wxColour(242, 244, 248)));
    dc.SetPen(*wxTRANSPARENT_PEN);
    dc.DrawRectangle(0, 0, size.GetWidth(), size.GetHeight());

    if (!m_isLoaded || m_seq.frames.empty() || m_frames.empty()) {
        dc.SetTextForeground(isDark ? wxColour(150, 150, 150) : wxColour(100, 105, 115));
        wxString msg = L"Vyberte .ani soubor k přehrání animace";
        wxSize textSize = dc.GetTextExtent(msg);
        dc.DrawText(msg, (size.GetWidth() - textSize.GetWidth()) / 2, (size.GetHeight() - textSize.GetHeight()) / 2);
        return;
    }

    const auto& frameDef = m_seq.frames[m_currentStep];
    int drawX = frameDef.x;
    int drawY = frameDef.y;
    int offX = 0;
    int offY = 0;

    wxGraphicsContext* gc = wxGraphicsContext::Create(dc);
    if (!gc) return;

    gc->PushState();
    gc->Scale(m_zoom, m_zoom);
    gc->Translate(m_camX, m_camY);

    // 1. Virtual stage boundary (dashed red border)
    gc->SetPen(wxPen(wxColour(255, 50, 50, 150), 2, wxPENSTYLE_SHORT_DASH));
    gc->SetBrush(*wxTRANSPARENT_BRUSH);
    gc->DrawRectangle(0, 0, m_roomWidth, m_roomHeight);

    // 2. Active animation frame positioned by keyframe pivot + GFX sprite offset
    if (frameDef.frameIndex >= 0 && frameDef.frameIndex < static_cast<int>(m_frames.size())) {
        const auto& cf = m_frames[frameDef.frameIndex];
        if (cf.bitmap.IsOk()) {
            offX = cf.offsetX;
            offY = cf.offsetY;
            drawX = frameDef.x + offX;
            drawY = frameDef.y + offY;

            // Full-screen cutscene/background frames anchored at (0,0) ignore sprite offsets
            if (cf.width >= 640 && cf.height >= 480 && frameDef.x == 0 && frameDef.y == 0) {
                drawX = 0;
                drawY = 0;
            }

            gc->DrawBitmap(cf.bitmap, drawX, drawY, cf.width, cf.height);

            // Red pivot dot at the raw CHNK 2 (x, y) anchor
            gc->SetPen(wxPen(wxColour(255, 50, 50, 220), 1));
            gc->SetBrush(wxBrush(wxColour(255, 50, 50, 220)));
            gc->DrawEllipse(frameDef.x - 3, frameDef.y - 3, 6, 6);
        }
    }
    gc->PopState();

    // 3. Bottom keyframe timeline bar (100px tall)
    double timelineY = static_cast<double>(size.GetHeight()) - 50.0;
    gc->SetBrush(wxBrush(isDark ? wxColour(35, 35, 40, 240) : wxColour(232, 235, 240, 245)));
    gc->SetPen(*wxTRANSPARENT_PEN);
    gc->DrawRectangle(0, size.GetHeight() - 100, size.GetWidth(), 100);

    gc->SetPen(wxPen(isDark ? wxColour(60, 60, 65) : wxColour(200, 205, 212), 1));
    gc->StrokeLine(0, size.GetHeight() - 100, size.GetWidth(), size.GetHeight() - 100);

    int totalFrames = static_cast<int>(m_seq.frames.size());
    double stepX = (static_cast<double>(size.GetWidth()) - 40.0) / std::max(1, totalFrames - 1);

    gc->SetPen(wxPen(isDark ? wxColour(70, 70, 70) : wxColour(175, 180, 190), 2));
    gc->StrokeLine(20.0, timelineY, static_cast<double>(size.GetWidth()) - 20.0, timelineY);

    // Draw keyframe markers, selection box, and yellow modified-frame indicators
    wxColour seqColor(50, 200, 100);
    for (int i = 0; i < totalFrames; ++i) {
        double x = 20.0 + (i * stepX);
        const auto& f = m_seq.frames[i];

        if (m_selectedStep == i) {
            gc->SetBrush(wxBrush(wxColour(0, 200, 255, 40)));
            gc->SetPen(wxPen(wxColour(0, 200, 255), 2));
            gc->DrawRoundedRectangle(x - 8.0, timelineY - 20.0, 16.0, 40.0, 4.0);
        }

        gc->SetBrush(wxBrush(seqColor));
        gc->SetPen(wxPen(wxColour(30, 30, 30), 1));
        gc->DrawEllipse(x - 3.0, timelineY - 3.0, 6.0, 6.0);

        if (f.isEdited) {
            gc->SetBrush(wxBrush(wxColour(255, 200, 0)));
            gc->SetPen(*wxTRANSPARENT_PEN);
            gc->DrawEllipse(x - 2.0, timelineY + 6.0, 4.0, 4.0);
        }
    }

    // Current playhead line and top pointer triangle
    wxColour hudCol = isDark ? wxColour(255, 255, 255) : wxColour(30, 35, 45);
    double playheadX = 20.0 + (m_currentStep * stepX);
    gc->SetPen(wxPen(hudCol, 2));
    gc->StrokeLine(playheadX, timelineY - 25.0, playheadX, timelineY + 25.0);

    wxPoint2DDouble playheadTop[3] = {
        { playheadX - 6.0, timelineY - 25.0 },
        { playheadX + 6.0, timelineY - 25.0 },
        { playheadX, timelineY - 18.0 }
    };
    gc->SetBrush(wxBrush(hudCol));
    gc->SetPen(*wxTRANSPARENT_PEN);
    gc->DrawLines(3, playheadTop);

    // Status HUD overlay with active step, GFX index, coordinates, Z-order, and timing
    gc->SetFont(wxFont(10, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), hudCol);
    wxString status = wxString::Format(
        L"Krok: %d/%d | GFX Snímek: %d | Pivot [%d, %d] + Offset [%+d, %+d] -> [%d, %d] | Z: %d | %d ms",
        m_currentStep + 1,
        totalFrames,
        frameDef.frameIndex,
        frameDef.x, frameDef.y,
        offX, offY,
        drawX, drawY,
        frameDef.zOrder,
        GetActiveStepDuration()
    );
    if (!m_isPlaying) status += L" (PAUZA - Mezerník pro přehrání)";
    gc->DrawText(status, 20, size.GetHeight() - 90);

    delete gc;
}
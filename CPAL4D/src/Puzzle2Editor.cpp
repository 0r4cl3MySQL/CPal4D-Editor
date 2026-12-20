#include "Puzzle2Editor.h"
#include "Puzzle2Encoder.h"
#include "SprEncoder.h"
#include "RomCanvas.h"
#include "ProjectManager.h"
#include "GlobalHistory.h"
#include <wx/msgdlg.h>
#include <wx/imaglist.h>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cmath>

// Undo/redo command wrapping full Puzzle2Editor snapshots (INI config + SPR piece frames).
class Puzzle2EditCommand : public ICommand {
private:
    std::string m_desc;
    std::function<void()> m_undo;
    std::function<void()> m_redo;
public:
    Puzzle2EditCommand(std::string desc, std::function<void()> undo, std::function<void()> redo)
        : m_desc(std::move(desc)), m_undo(std::move(undo)), m_redo(std::move(redo)) {}
    void Execute() override { if (m_redo) m_redo(); }
    void Undo() override { if (m_undo) m_undo(); }
    std::string GetModuleName() const override { return "ROM Editor"; }
    std::string GetDescription() const override { return m_desc; }
};

// ============================================================================
// Construction, Snapping & Piece ID Management
// ============================================================================

Puzzle2Editor::Puzzle2Editor(
    RomCanvas* canvas,
    ProjectManager* pm,
    wxListCtrl* contentBrowser,
    wxStatusBar* statusBar,
    wxStaticText* editorTitle,
    wxScrolledWindow* toolsContainer)
    : m_canvas(canvas),
    m_projectManager(pm),
    m_contentBrowser(contentBrowser),
    m_statusBar(statusBar),
    m_editorTitle(editorTitle),
    m_toolsContainer(toolsContainer)
{
    if (m_toolsContainer) {
        m_panel = new P_MiniGamePuzzle2Panel(m_toolsContainer);
        m_panel->Hide();
        m_panel->SpnCtrl_OffsetX->SetRange(-9999, 9999);
        m_panel->SpnCtrl_OffsetY->SetRange(-9999, 9999);
        BindPanelEvents();
    }
}

Puzzle2Editor::~Puzzle2Editor() {}

Puzzle2ScreenDef* Puzzle2Editor::GetActiveScreen() {
    if (!m_canvas) return nullptr;
    auto& cfg = m_canvas->GetPuzzle2ConfigMutable();
    std::string key = m_canvas->GetPuzzle2SelectedScreen();
    auto it = cfg.screens.find(key);
    return (it != cfg.screens.end()) ? &it->second : nullptr;
}

const Puzzle2ScreenDef* Puzzle2Editor::GetActiveScreen() const {
    if (!m_canvas) return nullptr;
    const auto& cfg = m_canvas->GetPuzzle2Config();
    std::string key = m_canvas->GetPuzzle2SelectedScreen();
    auto it = cfg.screens.find(key);
    return (it != cfg.screens.end()) ? &it->second : nullptr;
}

int Puzzle2Editor::SnapCoord(float val) const {
    if (m_canvas && m_canvas->IsPuzzle2SnapEnabled()) {
        return static_cast<int>(std::round(val / 25.0f) * 25.0f);
    }
    return static_cast<int>(std::round(val));
}

// Magnetic edge-snapping: aligns a dragged/placed piece's visual edges to the puzzle origin
// or to any other piece's edges within SNAP_DIST pixels.
void Puzzle2Editor::SnapPiecePosition(int& x, int& y, int w, int h, int offX, int offY, int ignoreIdx) const {
    if (!m_canvas) return;
    constexpr int SNAP_DIST = 10;

    int origX = 0, origY = 0;
    m_canvas->GetPuzzle2Origin(origX, origY);

    int visL = x + offX, visT = y + offY;
    int visR = visL + w, visB = visT + h;

    int bestDX = 0, bestDistX = SNAP_DIST + 1;
    int bestDY = 0, bestDistY = SNAP_DIST + 1;

    auto trySnapX = [&](int targetEdge) {
        int dL = std::abs(visL - targetEdge);
        if (dL < bestDistX) { bestDistX = dL; bestDX = targetEdge - visL; }
        int dR = std::abs(visR - targetEdge);
        if (dR < bestDistX) { bestDistX = dR; bestDX = targetEdge - visR; }
        };
    auto trySnapY = [&](int targetEdge) {
        int dT = std::abs(visT - targetEdge);
        if (dT < bestDistY) { bestDistY = dT; bestDY = targetEdge - visT; }
        int dB = std::abs(visB - targetEdge);
        if (dB < bestDistY) { bestDistY = dB; bestDY = targetEdge - visB; }
        };

    trySnapX(origX);
    trySnapY(origY);

    const auto& frames = m_canvas->GetPuzzle2SprFrames();
    const Puzzle2ScreenDef* scr = GetActiveScreen();
    int minId = scr ? scr->gfxFirst : 2;

    for (int i = 0; i < static_cast<int>(frames.size()); ++i) {
        if (i == ignoreIdx) continue;
        const auto& f = frames[i];
        if (f.sprId < minId || !f.bmp.IsOk()) continue;
        int fL = f.x + f.offsetX, fT = f.y + f.offsetY;
        trySnapX(fL);
        trySnapX(fL + f.bmp.GetWidth());
        trySnapY(fT);
        trySnapY(fT + f.bmp.GetHeight());
    }

    if (bestDistX <= SNAP_DIST) x += bestDX;
    if (bestDistY <= SNAP_DIST) y += bestDY;
}

// Reassigns sequential SPR IDs starting at gfx_first (keeping background locked at sprId=1)
// and updates gfx_num to match the active piece count.
void Puzzle2Editor::ReindexPieceIds() {
    if (!m_canvas) return;
    Puzzle2ScreenDef* scr = GetActiveScreen();
    int firstId = (scr && scr->gfxFirst >= 2) ? scr->gfxFirst : 2;
    if (scr && scr->gfxFirst < 2) scr->gfxFirst = 2;

    auto& frames = m_canvas->GetPuzzle2SprFramesMutable();
    int nextId = firstId;
    int pieceCount = 0;
    for (auto& f : frames) {
        std::string low = f.gfxPath;
        std::transform(low.begin(), low.end(), low.begin(), ::tolower);
        if (low.find("puzzle2.gfx") != std::string::npos || f.sprId < firstId) {
            if (low.find("puzzle2.gfx") != std::string::npos) f.sprId = 1;
            continue;
        }
        f.sprId = nextId++;
        pieceCount++;
    }
    if (scr && pieceCount > 0) scr->gfxNum = pieceCount;
}

// ============================================================================
// Snapshot & History Management
// ============================================================================

Puzzle2Editor::Puzzle2Snapshot Puzzle2Editor::CaptureSnapshot() const {
    Puzzle2Snapshot snap;
    if (m_canvas) {
        snap.cfg = m_canvas->GetPuzzle2Config();
        snap.selectedScreen = m_canvas->GetPuzzle2SelectedScreen();
        snap.sprFrames = m_canvas->GetPuzzle2SprFrames();
    }
    snap.selectedPiece = m_selectedPiece;
    return snap;
}

void Puzzle2Editor::ApplySnapshot(const Puzzle2Snapshot& snap) {
    if (!m_canvas) return;
    m_canvas->GetPuzzle2ConfigMutable() = snap.cfg;
    if (m_canvas->GetPuzzle2SelectedScreen() != snap.selectedScreen) {
        m_canvas->SetPuzzle2SelectedScreen(snap.selectedScreen);
    }
    m_canvas->GetPuzzle2SprFramesMutable() = snap.sprFrames;
    m_canvas->SyncPuzzle2ActiveSlice();
    m_selectedPiece = snap.selectedPiece;
    m_canvas->SetPuzzle2SelectedPiece(m_selectedPiece);
    MarkDirty(true);
    RefreshAllUI();
    if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
    m_canvas->Refresh(false);
}

void Puzzle2Editor::PushHistory(const std::string& desc, const Puzzle2Snapshot& before, const Puzzle2Snapshot& after, bool marksSprDirty) {
    MarkDirty(marksSprDirty);
    GlobalHistory::GetInstance().AddCommand(std::make_shared<Puzzle2EditCommand>(
        desc,
        [this, before]() { ApplySnapshot(before); },
        [this, after]() { ApplySnapshot(after); }
    ));
}

void Puzzle2Editor::MarkDirty(bool sprChanged) {
    m_isDirty = true;
    if (sprChanged) m_isSprDirty = true;
    UpdateTitleDirtyState();
}

void Puzzle2Editor::UpdateTitleDirtyState() {
    if (!m_editorTitle) return;
    wxString label = m_editorTitle->GetLabel();
    if (IsDirty()) {
        if (!label.EndsWith(" *")) m_editorTitle->SetLabel(label + " *");
    }
    else {
        if (label.EndsWith(" *")) m_editorTitle->SetLabel(label.Left(label.Length() - 2));
    }
}

// ============================================================================
// Edit Mode, Tool Toggles & Content Browser
// ============================================================================

void Puzzle2Editor::EnterEditMode() {
    if (!m_canvas || !m_panel || !m_toolsContainer) return;
    if (!m_canvas->GetPuzzle2Config().isPuzzle2) return;

    m_isActive = true;
    m_selectedPiece = -1;
    m_selectedCbFrame = 0;

    m_canvas->SetPuzzle2EditMode(true);
    m_canvas->SetPuzzle2ToolMode(0);
    m_canvas->SetPuzzle2SelectedPiece(-1);
    m_canvas->cb_OnPuzzle2CanvasAction = [this](float wx, float wy, bool isRight, bool isDrag) {
        OnCanvasAction(wx, wy, isRight, isDrag);
        };
    m_canvas->cb_OnPuzzle2CanvasMouseUp = [this](float wx, float wy) {
        OnCanvasMouseUp(wx, wy);
        };
    m_canvas->cb_OnPuzzle2CanvasHover = [this](float wx, float wy) {
        OnCanvasHover(wx, wy);
        };

    for (auto node = m_toolsContainer->GetChildren().GetFirst(); node; node = node->GetNext()) {
        node->GetData()->Hide();
    }
    wxSizer* sizer = m_toolsContainer->GetSizer();
    if (!sizer) {
        sizer = new wxBoxSizer(wxVERTICAL);
        m_toolsContainer->SetSizer(sizer);
    }
    sizer->Clear(false);
    sizer->Add(m_panel, 1, wxEXPAND | wxALL, 0);
    m_panel->Show();

    m_panel->Layout();
    m_toolsContainer->Layout();
    m_toolsContainer->FitInside();
    RefreshAllUI();
    PopulateContentBrowser();
    UpdateAddPreview();

    if (m_statusBar) {
        m_statusBar->SetStatusText(L"Režim úprav minihry Puzzle 2 AKTIVOVÁN (V: Výběr | A: Přidat dílek | O: Posun | D: Debug).");
    }
}

void Puzzle2Editor::ExitEditMode() {
    if (!m_isActive) return;
    m_isActive = false;
    if (m_canvas) {
        m_canvas->cb_OnPuzzle2CanvasAction = nullptr;
        m_canvas->cb_OnPuzzle2CanvasMouseUp = nullptr;
        m_canvas->cb_OnPuzzle2CanvasHover = nullptr;
        m_canvas->SetPuzzle2AddPreview(false);
        m_canvas->SetPuzzle2SelectedPiece(-1);
        m_canvas->SetPuzzle2EditMode(false);
        m_canvas->Refresh(false);
    }
    if (m_panel) m_panel->Hide();
    if (cb_OnExitMinigameEdit) cb_OnExitMinigameEdit();
}

void Puzzle2Editor::SetToolMode(int mode) {
    if (!m_canvas) return;
    m_canvas->SetPuzzle2ToolMode(mode);
    UpdateAddPreview();
}

void Puzzle2Editor::ToggleDebug() { if (m_canvas) m_canvas->SetPuzzle2ShowDebug(!m_canvas->GetPuzzle2ShowDebug()); }
void Puzzle2Editor::ToggleGrid() { if (m_canvas) m_canvas->SetPuzzle2ShowGrid(!m_canvas->GetPuzzle2ShowGrid()); }
void Puzzle2Editor::ToggleSnap() { if (m_canvas) m_canvas->SetPuzzle2SnapToGrid(!m_canvas->IsPuzzle2SnapEnabled()); }
void Puzzle2Editor::ToggleRulers() { if (m_canvas) m_canvas->SetPuzzle2ShowRulers(!m_canvas->GetPuzzle2ShowRulers()); }

void Puzzle2Editor::DeleteSelectedPiece() {
    if (!m_canvas) return;
    auto& frames = m_canvas->GetPuzzle2SprFramesMutable();
    if (m_selectedPiece < 0 || m_selectedPiece >= static_cast<int>(frames.size())) return;

    Puzzle2Snapshot before = CaptureSnapshot();
    frames.erase(frames.begin() + m_selectedPiece);
    ReindexPieceIds();
    m_canvas->SyncPuzzle2ActiveSlice();

    if (m_selectedPiece >= static_cast<int>(frames.size())) m_selectedPiece = static_cast<int>(frames.size()) - 1;
    m_canvas->SetPuzzle2SelectedPiece(m_selectedPiece);

    PushHistory("Smazání dílku Puzzle 2", before, CaptureSnapshot(), true);
    RefreshPiecesList();
    RefreshSelectedPieceFields();
    if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
    m_canvas->Refresh(false);
}

void Puzzle2Editor::PopulateContentBrowser() {
    if (!m_contentBrowser || !m_canvas) return;
    m_contentBrowser->DeleteAllItems();

    const auto& imgs = m_canvas->GetPuzzle2GfxImages();
    if (imgs.empty()) return;

    wxImageList* imgList = new wxImageList(128, 128, true);
    for (const auto& img : imgs) {
        if (!img.IsOk()) { imgList->Add(wxBitmap(wxImage(128, 128, true))); continue; }
        int origW = img.GetWidth(), origH = img.GetHeight();
        float scale = std::min(128.0f / static_cast<float>(origW), 128.0f / static_cast<float>(origH));
        if (scale > 1.0f) scale = 1.0f;
        int nw = std::max(1, static_cast<int>(origW * scale));
        int nh = std::max(1, static_cast<int>(origH * scale));
        wxImage scaled = (scale < 1.0f) ? img.Scale(nw, nh, wxIMAGE_QUALITY_HIGH) : img;

        wxImage padded(128, 128, true);
        padded.InitAlpha();
        for (int y = 0; y < 128; ++y)
            for (int x = 0; x < 128; ++x) padded.SetAlpha(x, y, 0);
        padded.Paste(scaled, (128 - nw) / 2, (128 - nh) / 2);
        imgList->Add(wxBitmap(padded));
    }

    m_contentBrowser->AssignImageList(imgList, wxIMAGE_LIST_NORMAL);
    for (size_t i = 0; i < imgs.size(); ++i) {
        wxListItem item;
        item.SetId(static_cast<long>(i));
        item.SetImage(static_cast<int>(i));
        item.SetData(static_cast<long>(i));
        item.SetText(wxString::Format(L"Snímek #%zu (%dx%d)", i, imgs[i].GetWidth(), imgs[i].GetHeight()));
        m_contentBrowser->InsertItem(item);
    }
}

void Puzzle2Editor::OnContentBrowserItemSelected(long itemIndex) {
    if (!m_canvas) return;
    const auto& imgs = m_canvas->GetPuzzle2GfxImages();
    if (itemIndex >= 0 && itemIndex < static_cast<long>(imgs.size())) {
        m_selectedCbFrame = static_cast<int>(itemIndex);
        UpdateAddPreview();
        m_canvas->SetFocus();
    }
}

void Puzzle2Editor::UpdateAddPreview() {
    if (!m_canvas) return;
    if (m_canvas->GetPuzzle2ToolMode() != 1) { m_canvas->SetPuzzle2AddPreview(false); return; }
    const auto& imgs = m_canvas->GetPuzzle2GfxImages();
    const auto& bmps = m_canvas->GetPuzzle2GfxBitmaps();
    if (m_selectedCbFrame >= 0 && m_selectedCbFrame < static_cast<int>(bmps.size()) && bmps[m_selectedCbFrame].IsOk()) {
        int ox = imgs[m_selectedCbFrame].HasOption("OffsetX") ? imgs[m_selectedCbFrame].GetOptionInt("OffsetX") : 0;
        int oy = imgs[m_selectedCbFrame].HasOption("OffsetY") ? imgs[m_selectedCbFrame].GetOptionInt("OffsetY") : 0;
        m_canvas->SetPuzzle2AddPreview(true, bmps[m_selectedCbFrame], ox, oy);
    }
    else {
        m_canvas->SetPuzzle2AddPreview(false);
    }
}

// ============================================================================
// Canvas Mouse Interaction
// ============================================================================

void Puzzle2Editor::OnCanvasHover(float worldX, float worldY) {
    if (!m_canvas || m_canvas->GetPuzzle2ToolMode() != 1) return;
    m_canvas->UpdatePuzzle2AddPreviewPos(static_cast<float>(SnapCoord(worldX)), static_cast<float>(SnapCoord(worldY)));
}

void Puzzle2Editor::OnCanvasAction(float worldX, float worldY, bool isRightClick, bool isDrag) {
    if (!m_canvas) return;
    int tool = m_canvas->GetPuzzle2ToolMode();

    if (isRightClick) {
        m_isDraggingPiece = false;
        if (tool == 1) { SetToolMode(0); return; }
        m_selectedPiece = -1;
        m_canvas->SetPuzzle2SelectedPiece(-1);
        RefreshPiecesList();
        RefreshSelectedPieceFields();
        return;
    }

    // Mode 0: Select piece only (no dragging)
    if (tool == 0) {
        if (!isDrag) {
            m_isDraggingPiece = false;
            int hit = m_canvas->HitTestPuzzle2Piece(worldX, worldY);
            m_selectedPiece = hit;
            m_canvas->SetPuzzle2SelectedPiece(hit);
            RefreshPiecesList();
            RefreshSelectedPieceFields();
        }
        return;
    }

    // Mode 2: Offset / Move piece (click & drag with edge snapping)
    if (tool == 2) {
        auto& frames = m_canvas->GetPuzzle2SprFramesMutable();
        if (!isDrag) {
            int hit = m_canvas->HitTestPuzzle2Piece(worldX, worldY);
            m_selectedPiece = hit;
            m_canvas->SetPuzzle2SelectedPiece(hit);
            RefreshPiecesList();
            RefreshSelectedPieceFields();

            if (hit >= 0 && hit < static_cast<int>(frames.size())) {
                m_isDraggingPiece = true;
                m_dragStartMouseX = static_cast<int>(std::round(worldX));
                m_dragStartMouseY = static_cast<int>(std::round(worldY));
                m_dragOrigX = frames[hit].x;
                m_dragOrigY = frames[hit].y;
                m_dragBeforeSnap = CaptureSnapshot();
            }
            else m_isDraggingPiece = false;
        }
        else if (m_isDraggingPiece && m_selectedPiece >= 0 && m_selectedPiece < static_cast<int>(frames.size())) {
            int dx = static_cast<int>(std::round(worldX)) - m_dragStartMouseX;
            int dy = static_cast<int>(std::round(worldY)) - m_dragStartMouseY;
            auto& f = frames[m_selectedPiece];
            int nx = SnapCoord(static_cast<float>(m_dragOrigX + dx));
            int ny = SnapCoord(static_cast<float>(m_dragOrigY + dy));
            if (f.bmp.IsOk()) SnapPiecePosition(nx, ny, f.bmp.GetWidth(), f.bmp.GetHeight(), f.offsetX, f.offsetY, m_selectedPiece);
            f.x = nx; f.y = ny;
            RefreshSelectedPieceFields();
            m_canvas->Refresh(false);
        }
        return;
    }

    // Mode 1: Add new piece from Content Browser at clicked position
    if (tool == 1 && !isDrag) {
        const auto& imgs = m_canvas->GetPuzzle2GfxImages();
        const auto& bmps = m_canvas->GetPuzzle2GfxBitmaps();
        if (m_selectedCbFrame < 0 || m_selectedCbFrame >= static_cast<int>(bmps.size()) || !bmps[m_selectedCbFrame].IsOk()) return;

        auto& frames = m_canvas->GetPuzzle2SprFramesMutable();
        Puzzle2Snapshot before = CaptureSnapshot();

        LoadedSprFrame lf;
        lf.id = static_cast<int>(frames.size());
        lf.sprId = 2;
        for (const auto& existing : frames) {
            if (existing.sprId >= lf.sprId) lf.sprId = existing.sprId + 1;
        }
        lf.vis = 1; lf.isVisible = true; lf.z = 1;
        int origX = 0, origY = 0;
        m_canvas->GetPuzzle2Origin(origX, origY);
        lf.frameIndex = m_selectedCbFrame;
        lf.gfxPath = m_canvas->GetPuzzle2CurrentGfxRelPath();
        lf.bmp = bmps[m_selectedCbFrame];
        lf.offsetX = imgs[m_selectedCbFrame].HasOption("OffsetX") ? imgs[m_selectedCbFrame].GetOptionInt("OffsetX") : 0;
        lf.offsetY = imgs[m_selectedCbFrame].HasOption("OffsetY") ? imgs[m_selectedCbFrame].GetOptionInt("OffsetY") : 0;

        int nx = SnapCoord(worldX) + origX;
        int ny = SnapCoord(worldY) + origY;
        SnapPiecePosition(nx, ny, lf.bmp.GetWidth(), lf.bmp.GetHeight(), lf.offsetX, lf.offsetY, -1);
        lf.x = nx; lf.y = ny;

        frames.push_back(lf);
        ReindexPieceIds();
        m_canvas->SyncPuzzle2ActiveSlice();
        m_selectedPiece = static_cast<int>(frames.size()) - 1;
        m_canvas->SetPuzzle2SelectedPiece(m_selectedPiece);

        PushHistory("Přidání dílku Puzzle 2", before, CaptureSnapshot(), true);
        RefreshPiecesList();
        RefreshSelectedPieceFields();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh(false);
    }
}

void Puzzle2Editor::OnCanvasMouseUp(float /*worldX*/, float /*worldY*/) {
    if (!m_canvas || !m_isDraggingPiece) return;
    m_isDraggingPiece = false;

    const auto& frames = m_canvas->GetPuzzle2SprFrames();
    if (m_selectedPiece >= 0 && m_selectedPiece < static_cast<int>(frames.size())) {
        if (frames[m_selectedPiece].x != m_dragOrigX || frames[m_selectedPiece].y != m_dragOrigY) {
            PushHistory("Posun dílku Puzzle 2", m_dragBeforeSnap, CaptureSnapshot(), true);
            RefreshPiecesList();
            RefreshSelectedPieceFields();
        }
    }
}

// ============================================================================
// Panel Event Bindings & UI Refresh
// ============================================================================

void Puzzle2Editor::BindPanelEvents() {
    if (!m_panel) return;

    m_panel->Btn_BackToRom->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { ExitEditMode(); });

    // --- Screen (level) selection & CRUD (max 3 levels) ---
    m_panel->ChC_LevelSelect->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        wxString selName = m_panel->ChC_LevelSelect->GetStringSelection();
        if (!selName.IsEmpty()) {
            m_canvas->SetPuzzle2SelectedScreen(selName.ToStdString());
            m_selectedPiece = -1;
            m_canvas->SetPuzzle2SelectedPiece(-1);
            RefreshAllUI();
            PopulateContentBrowser();
            UpdateAddPreview();
            if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        }
        });

    m_panel->Btn_AddLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        auto& cfg = m_canvas->GetPuzzle2ConfigMutable();
        if (cfg.screenOrder.size() >= 3) {
            wxMessageBox(L"Minihra Puzzle 2 podporuje maximálně 3 úrovně!", L"Limit úrovní", wxOK | wxICON_WARNING);
            return;
        }
        Puzzle2Snapshot before = CaptureSnapshot();
        int num = static_cast<int>(cfg.screenOrder.size()) + 1;
        std::string newId = "puzzle_custom" + std::to_string(num);
        while (cfg.screens.count(newId)) newId = "puzzle_custom" + std::to_string(++num);

        Puzzle2ScreenDef scr;
        if (const Puzzle2ScreenDef* cur = GetActiveScreen()) scr = *cur;
        scr.id = newId;
        cfg.screens[newId] = scr;
        cfg.screenOrder.push_back(newId);
        m_canvas->SetPuzzle2SelectedScreen(newId);
        m_selectedPiece = -1;

        PushHistory("Přidání úrovně Puzzle 2: " + newId, before, CaptureSnapshot(), false);
        RefreshAllUI();
        PopulateContentBrowser();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        });

    m_panel->Btn_DuplicateLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        auto& cfg = m_canvas->GetPuzzle2ConfigMutable();
        if (cfg.screenOrder.size() >= 3) {
            wxMessageBox(L"Minihra Puzzle 2 podporuje maximálně 3 úrovně!", L"Limit úrovní", wxOK | wxICON_WARNING);
            return;
        }
        const Puzzle2ScreenDef* cur = GetActiveScreen();
        if (!cur) return;

        Puzzle2Snapshot before = CaptureSnapshot();
        int num = 1;
        std::string newId = cur->id + "_copy";
        while (cfg.screens.count(newId)) newId = cur->id + "_copy" + std::to_string(++num);

        Puzzle2ScreenDef copy = *cur;
        copy.id = newId;
        cfg.screens[newId] = copy;
        cfg.screenOrder.push_back(newId);
        m_canvas->SetPuzzle2SelectedScreen(newId);
        m_selectedPiece = -1;

        PushHistory("Duplikování úrovně Puzzle 2: " + newId, before, CaptureSnapshot(), false);
        RefreshAllUI();
        PopulateContentBrowser();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        });

    m_panel->Btn_RemoveLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        auto& cfg = m_canvas->GetPuzzle2ConfigMutable();
        if (cfg.screenOrder.size() <= 1) {
            wxMessageBox(L"Nelze smazat poslední úroveň Puzzle 2!", L"Upozornění", wxOK | wxICON_WARNING);
            return;
        }
        std::string curKey = m_canvas->GetPuzzle2SelectedScreen();
        if (!cfg.screens.count(curKey)) return;

        Puzzle2Snapshot before = CaptureSnapshot();
        cfg.screens.erase(curKey);
        cfg.screenOrder.erase(std::remove(cfg.screenOrder.begin(), cfg.screenOrder.end(), curKey), cfg.screenOrder.end());
        m_canvas->SetPuzzle2SelectedScreen(cfg.screenOrder[0]);
        m_selectedPiece = -1;

        PushHistory("Smazání úrovně Puzzle 2: " + curKey, before, CaptureSnapshot(), false);
        RefreshAllUI();
        PopulateContentBrowser();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        });

    // --- Pieces list & screen/piece properties ---
    m_panel->LstB_Pieces->Bind(wxEVT_LISTBOX, [this](wxCommandEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        int sel = m_panel->LstB_Pieces->GetSelection();
        if (sel != wxNOT_FOUND) {
            m_selectedPiece = sel;
            m_canvas->SetPuzzle2SelectedPiece(sel);
            RefreshSelectedPieceFields();
        }
        });

    auto commitScreenPath = [this]() {
        if (m_isUpdatingUI || !m_canvas) return;
        Puzzle2ScreenDef* scr = GetActiveScreen();
        if (!scr) return;
        std::string newPath = m_panel->TxtCtrl_GfxFile->GetValue().ToStdString();
        if (scr->screenPath == newPath) return;

        Puzzle2Snapshot before = CaptureSnapshot();
        scr->screenPath = newPath;
        m_canvas->SetPuzzle2SelectedScreen(scr->id);
        ReindexPieceIds();
        PushHistory("Změna cesty k obrázku Puzzle 2", before, CaptureSnapshot(), false);
        RefreshAllUI();
        PopulateContentBrowser();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        };
    m_panel->TxtCtrl_GfxFile->Bind(wxEVT_TEXT_ENTER, [commitScreenPath](wxCommandEvent&) { commitScreenPath(); });
    m_panel->TxtCtrl_GfxFile->Bind(wxEVT_KILL_FOCUS, [commitScreenPath](wxFocusEvent& e) { commitScreenPath(); e.Skip(); });

    m_panel->SpnCtrl_GfxId->Bind(wxEVT_SPINCTRL, [this](wxSpinEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        Puzzle2ScreenDef* scr = GetActiveScreen();
        if (!scr) return;
        int val = m_panel->SpnCtrl_GfxId->GetValue();
        if (scr->gfxFirst == val) return;
        Puzzle2Snapshot before = CaptureSnapshot();
        scr->gfxFirst = val;
        PushHistory("Změna gfx_first Puzzle 2", before, CaptureSnapshot(), false);
        RefreshPropertiesGrid();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        });

    m_panel->SpnCtrl_FirstPieceGFX->Bind(wxEVT_SPINCTRL, [this](wxSpinEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        Puzzle2ScreenDef* scr = GetActiveScreen();
        if (!scr) return;
        int val = m_panel->SpnCtrl_FirstPieceGFX->GetValue();
        if (scr->gfxNum == val) return;
        Puzzle2Snapshot before = CaptureSnapshot();
        scr->gfxNum = val;
        PushHistory("Změna gfx_num Puzzle 2", before, CaptureSnapshot(), false);
        RefreshPropertiesGrid();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        });

    auto commitVideo = [this]() {
        if (m_isUpdatingUI || !m_canvas) return;
        Puzzle2ScreenDef* scr = GetActiveScreen();
        if (!scr) return;
        std::string newVid = m_panel->TxtCtrl_VideoFile->GetValue().ToStdString();
        if (scr->video == newVid) return;
        Puzzle2Snapshot before = CaptureSnapshot();
        scr->video = newVid;
        PushHistory("Změna videa Puzzle 2", before, CaptureSnapshot(), false);
        RefreshPropertiesGrid();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        };
    m_panel->TxtCtrl_VideoFile->Bind(wxEVT_TEXT_ENTER, [commitVideo](wxCommandEvent&) { commitVideo(); });
    m_panel->TxtCtrl_VideoFile->Bind(wxEVT_KILL_FOCUS, [commitVideo](wxFocusEvent& e) { commitVideo(); e.Skip(); });

    auto onOffsetSpin = [this](wxSpinEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        auto& frames = m_canvas->GetPuzzle2SprFramesMutable();
        if (m_selectedPiece < 0 || m_selectedPiece >= static_cast<int>(frames.size())) return;

        Puzzle2Snapshot before = CaptureSnapshot();
        frames[m_selectedPiece].x = m_panel->SpnCtrl_OffsetX->GetValue();
        frames[m_selectedPiece].y = m_panel->SpnCtrl_OffsetY->GetValue();
        PushHistory("Úprava posunu dílku Puzzle 2", before, CaptureSnapshot(), true);
        RefreshPiecesList();
        m_canvas->Refresh(false);
        };
    m_panel->SpnCtrl_OffsetX->Bind(wxEVT_SPINCTRL, onOffsetSpin);
    m_panel->SpnCtrl_OffsetY->Bind(wxEVT_SPINCTRL, onOffsetSpin);

    m_panel->PG_FilesAndProperties->Bind(wxEVT_PG_CHANGED, [this](wxPropertyGridEvent& e) {
        if (m_isUpdatingUI || !m_canvas) return;
        Puzzle2ScreenDef* scr = GetActiveScreen();
        wxPGProperty* prop = e.GetProperty();
        if (!scr || !prop) return;

        std::string key = prop->GetName().ToStdString();
        Puzzle2Snapshot before = CaptureSnapshot();
        bool reload = false;
        if (key == "screen") { scr->screenPath = prop->GetValueAsString().ToStdString(); reload = true; }
        else if (key == "gfx_first") { scr->gfxFirst = prop->GetValue().GetInteger(); }
        else if (key == "gfx_num") { scr->gfxNum = prop->GetValue().GetInteger(); }
        else if (key == "video") { scr->video = prop->GetValueAsString().ToStdString(); }

        if (reload) { m_canvas->SetPuzzle2SelectedScreen(scr->id); PopulateContentBrowser(); }
        PushHistory("Změna vlastnosti Puzzle 2: " + key, before, CaptureSnapshot(), false);
        RefreshAllUI();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        });
}

void Puzzle2Editor::RefreshAllUI() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;

    const auto& cfg = m_canvas->GetPuzzle2Config();
    std::string fname = cfg.masterIniPath.empty() ? "cdromek.ini" : cfg.masterIniPath.filename().string();
    m_panel->Txt_ActiveFileTitle->SetLabel(wxString::Format(L"Aktivní soubor: %s", fname));

    if (const Puzzle2ScreenDef* scr = GetActiveScreen()) {
        m_panel->TxtCtrl_GfxFile->SetValue(scr->screenPath);
        m_panel->SpnCtrl_GfxId->SetValue(scr->gfxFirst);
        m_panel->SpnCtrl_FirstPieceGFX->SetValue(scr->gfxNum);
        m_panel->TxtCtrl_VideoFile->SetValue(scr->video);
    }

    m_isUpdatingUI = false;
    RefreshLevelDropdown();
    RefreshPiecesList();
    RefreshSelectedPieceFields();
    RefreshPropertiesGrid();
}

void Puzzle2Editor::RefreshLevelDropdown() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;
    m_panel->ChC_LevelSelect->Clear();

    const auto& cfg = m_canvas->GetPuzzle2Config();
    std::string active = m_canvas->GetPuzzle2SelectedScreen();
    int selIdx = 0;
    for (size_t i = 0; i < cfg.screenOrder.size(); ++i) {
        m_panel->ChC_LevelSelect->Append(cfg.screenOrder[i]);
        if (cfg.screenOrder[i] == active) selIdx = static_cast<int>(i);
    }
    if (m_panel->ChC_LevelSelect->GetCount() > 0) m_panel->ChC_LevelSelect->SetSelection(selIdx);
    m_isUpdatingUI = false;
}

void Puzzle2Editor::RefreshPiecesList() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;

    int topItem = m_panel->LstB_Pieces->GetTopItem();
    m_panel->LstB_Pieces->Freeze();
    m_panel->LstB_Pieces->Clear();

    const auto& frames = m_canvas->GetPuzzle2SprFrames();
    wxArrayString items;
    items.Alloc(frames.size());
    for (size_t i = 0; i < frames.size(); ++i) {
        items.Add(wxString::Format(L"Dílek #%zu [ID:%d | Fr:%d | X:%d, Y:%d]",
            i + 1, frames[i].sprId, frames[i].frameIndex, frames[i].x, frames[i].y));
    }
    if (!items.IsEmpty()) m_panel->LstB_Pieces->Append(items);
    if (m_selectedPiece >= 0 && m_selectedPiece < static_cast<int>(frames.size())) m_panel->LstB_Pieces->SetSelection(m_selectedPiece);
    if (topItem >= 0 && topItem < static_cast<int>(frames.size())) m_panel->LstB_Pieces->SetFirstItem(topItem);

    m_panel->LstB_Pieces->Thaw();
    m_isUpdatingUI = false;
}

void Puzzle2Editor::RefreshSelectedPieceFields() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;

    const auto& frames = m_canvas->GetPuzzle2SprFrames();
    bool hasSel = (m_selectedPiece >= 0 && m_selectedPiece < static_cast<int>(frames.size()));
    m_panel->SpnCtrl_OffsetX->Enable(hasSel);
    m_panel->SpnCtrl_OffsetY->Enable(hasSel);

    if (hasSel) {
        m_panel->SpnCtrl_OffsetX->SetValue(frames[m_selectedPiece].x);
        m_panel->SpnCtrl_OffsetY->SetValue(frames[m_selectedPiece].y);
    }

    m_isUpdatingUI = false;
}

void Puzzle2Editor::RefreshPropertiesGrid() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;
    wxPropertyGrid* pg = m_panel->PG_FilesAndProperties;
    pg->Clear();

    if (const Puzzle2ScreenDef* scr = GetActiveScreen()) {
        wxPGProperty* cat = pg->Append(new wxPropertyCategory(L"Parametry obrazovky", "puz2_cat_scr"));
        pg->AppendIn(cat, new wxStringProperty("screen", "screen", scr->screenPath));
        pg->AppendIn(cat, new wxIntProperty("gfx_first", "gfx_first", scr->gfxFirst));
        pg->AppendIn(cat, new wxIntProperty("gfx_num", "gfx_num", scr->gfxNum));
        pg->AppendIn(cat, new wxStringProperty("video", "video", scr->video));
    }
    m_isUpdatingUI = false;
}

// ============================================================================
// Dual Save & Revert (Master INI + Active Screen SPR)
// ============================================================================

bool Puzzle2Editor::SilentSave() {
    if (!m_projectManager || !m_canvas) return false;
    ReindexPieceIds();
    bool ok = true;

    // 1. Save master cdromek.ini
    const auto& cfg = m_canvas->GetPuzzle2Config();
    std::string relIni = "Exported-cdromek.res/" + (cfg.masterIniPath.empty() ? std::string("cdromek.ini") : cfg.masterIniPath.filename().string());
    std::filesystem::path origIni = m_projectManager->GetOriginalFilePath(relIni);
    std::filesystem::path editedIni = m_projectManager->GetEditedFilePath(relIni);

    if (Puzzle2Encoder::SaveMasterIni(cfg, origIni, editedIni)) {
        std::ifstream in(editedIni, std::ios::binary);
        std::ostringstream ss; ss << in.rdbuf();
        m_projectManager->SaveIniModification(relIni, ss.str());
    }
    else ok = false;

    // 2. Save active screen's .spr file if piece positions/list changed
    if (m_isSprDirty) {
        std::string sprRel = m_canvas->GetPuzzle2CurrentSprRelPath();
        if (!sprRel.empty()) {
            std::filesystem::path sprSavePath = m_projectManager->GetEditedFilePath(sprRel);
            std::filesystem::create_directories(sprSavePath.parent_path());
            if (SprEncoder::Encode(sprSavePath.string(), m_canvas->GetPuzzle2SprFrames())) {
                m_projectManager->SaveSprModification(sprRel, "1");
            }
            else ok = false;
        }
    }

    if (ok) {
        m_isDirty = false;
        m_isSprDirty = false;
        UpdateTitleDirtyState();
    }
    return ok;
}

bool Puzzle2Editor::Save() {
    if (!IsDirty()) {
        wxMessageBox(L"Nejsou k dispozici žádné neuložené změny.", L"Info", wxOK | wxICON_INFORMATION);
        return true;
    }
    if (SilentSave()) {
        if (m_statusBar) m_statusBar->SetStatusText(L"Minihra Puzzle 2 (INI + SPR) byla úspěšně uložena.");
        wxMessageBox(L"Změny v minihře Puzzle 2 byly úspěšně uloženy!", L"Uloženo", wxOK | wxICON_INFORMATION);
        return true;
    }
    return false;
}

void Puzzle2Editor::RevertChanges() {
    if (!m_projectManager || !m_canvas) return;
    if (wxMessageBox(L"Opravdu chcete obnovit původní nastavení minihry Puzzle 2 (INI i SPR) a zahodit úpravy?",
        L"Obnovit původní soubory", wxYES_NO | wxICON_WARNING) != wxYES) return;

    const auto& cfg = m_canvas->GetPuzzle2Config();
    std::string relIni = "Exported-cdromek.res/" + (cfg.masterIniPath.empty() ? std::string("cdromek.ini") : cfg.masterIniPath.filename().string());
    m_projectManager->ClearIniModifications(relIni);
    std::filesystem::path editedIni = m_projectManager->GetEditedFilePath(relIni);
    if (std::filesystem::exists(editedIni)) { std::error_code ec; std::filesystem::remove(editedIni, ec); }

    std::string sprRel = m_canvas->GetPuzzle2CurrentSprRelPath();
    if (!sprRel.empty()) {
        m_projectManager->ClearSprModifications(sprRel);
        std::filesystem::path editedSpr = m_projectManager->GetEditedFilePath(sprRel);
        if (std::filesystem::exists(editedSpr)) { std::error_code ec; std::filesystem::remove(editedSpr, ec); }
    }

    GlobalHistory::GetInstance().ClearHistory();
    m_canvas->SetSelectedMazeIndex(m_canvas->GetSelectedMazeIndex());
    m_selectedPiece = -1;
    m_canvas->SetPuzzle2SelectedPiece(-1);

    m_isDirty = false;
    m_isSprDirty = false;
    UpdateTitleDirtyState();
    RefreshAllUI();
    PopulateContentBrowser();
    if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
    m_canvas->Refresh(false);
}
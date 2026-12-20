#include "PuzzleEditor.h"
#include "PuzzleEncoder.h"
#include "RomCanvas.h"
#include "ProjectManager.h"
#include "GlobalHistory.h"
#include <wx/msgdlg.h>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cmath>

// Undo/redo command wrapping full PuzzleEditor state snapshots (INI config, active level, selected box).
class PuzzleEditCommand : public ICommand {
private:
    std::string m_desc;
    std::function<void()> m_undo;
    std::function<void()> m_redo;
public:
    PuzzleEditCommand(std::string desc, std::function<void()> undo, std::function<void()> redo)
        : m_desc(std::move(desc)), m_undo(std::move(undo)), m_redo(std::move(redo)) {}
    void Execute() override { if (m_redo) m_redo(); }
    void Undo() override { if (m_undo) m_undo(); }
    std::string GetModuleName() const override { return "ROM Editor"; }
    std::string GetDescription() const override { return m_desc; }
};

// ============================================================================
// Construction, Bounds & Snapping Helpers
// ============================================================================

PuzzleEditor::PuzzleEditor(
    RomCanvas* canvas,
    ProjectManager* pm,
    wxStatusBar* statusBar,
    wxStaticText* editorTitle,
    wxScrolledWindow* toolsContainer)
    : m_canvas(canvas),
    m_projectManager(pm),
    m_statusBar(statusBar),
    m_editorTitle(editorTitle),
    m_toolsContainer(toolsContainer),
    m_rng(std::random_device{}())
{
    if (m_toolsContainer) {
        m_panel = new P_MiniGamePuzzlePanel(m_toolsContainer);
        m_panel->Hide();
        m_panel->SpnCtrl_GenerateX->SetRange(1, MAX_PUZZLE_PIECES);
        m_panel->SpnCtrl_GenerateY->SetRange(1, MAX_PUZZLE_PIECES);
        m_panel->SpnCtrl_GenerateX->SetValue(4);
        m_panel->SpnCtrl_GenerateY->SetValue(3);
        BindPanelEvents();
    }
}

PuzzleEditor::~PuzzleEditor() {}

PuzzleLevel* PuzzleEditor::GetActiveLevel() {
    if (!m_canvas) return nullptr;
    auto& cfg = m_canvas->GetPuzzleConfigMutable();
    int idx = m_canvas->GetPuzzleSelectedLevel();
    if (idx < 0 || idx >= static_cast<int>(cfg.levels.size())) return nullptr;
    return &cfg.levels[idx];
}

const PuzzleLevel* PuzzleEditor::GetActiveLevel() const {
    if (!m_canvas) return nullptr;
    const auto& cfg = m_canvas->GetPuzzleConfig();
    int idx = m_canvas->GetPuzzleSelectedLevel();
    if (idx < 0 || idx >= static_cast<int>(cfg.levels.size())) return nullptr;
    return &cfg.levels[idx];
}

void PuzzleEditor::GetImageBounds(int& outW, int& outH) const {
    outW = 600;
    outH = 450;
    if (m_canvas) m_canvas->GetPuzzleImageSize(outW, outH);
}

int PuzzleEditor::SnapCoord(float val) const {
    if (m_canvas && m_canvas->IsPuzzleSnapEnabled()) {
        return static_cast<int>(std::round(val / 25.0f) * 25.0f);
    }
    return static_cast<int>(std::round(val));
}

// Snaps an X or Y coordinate to the image boundary or any existing box edge within 10px.
int PuzzleEditor::SnapXToBoxes(int x, int ignoreIdx) const {
    constexpr int SNAP_DIST = 10;
    int imgW, imgH;
    GetImageBounds(imgW, imgH);

    int best = x, bestDist = SNAP_DIST + 1;
    auto check = [&](int edge) {
        int d = std::abs(x - edge);
        if (d < bestDist) { bestDist = d; best = edge; }
        };

    check(0); check(imgW);
    if (const PuzzleLevel* lvl = GetActiveLevel()) {
        for (int i = 0; i < static_cast<int>(lvl->boxes.size()); ++i) {
            if (i == ignoreIdx) continue;
            check(lvl->boxes[i].x1); check(lvl->boxes[i].x2);
        }
    }
    return best;
}

int PuzzleEditor::SnapYToBoxes(int y, int ignoreIdx) const {
    constexpr int SNAP_DIST = 10;
    int imgW, imgH;
    GetImageBounds(imgW, imgH);

    int best = y, bestDist = SNAP_DIST + 1;
    auto check = [&](int edge) {
        int d = std::abs(y - edge);
        if (d < bestDist) { bestDist = d; best = edge; }
        };

    check(0); check(imgH);
    if (const PuzzleLevel* lvl = GetActiveLevel()) {
        for (int i = 0; i < static_cast<int>(lvl->boxes.size()); ++i) {
            if (i == ignoreIdx) continue;
            check(lvl->boxes[i].y1); check(lvl->boxes[i].y2);
        }
    }
    return best;
}

bool PuzzleEditor::OverlapsAnyBox(const PuzzleBox& c, int ignoreIdx) const {
    const PuzzleLevel* lvl = GetActiveLevel();
    if (!lvl) return false;
    for (int i = 0; i < static_cast<int>(lvl->boxes.size()); ++i) {
        if (i == ignoreIdx) continue;
        const auto& b = lvl->boxes[i];
        if (c.x1 < b.x2 && c.x2 > b.x1 && c.y1 < b.y2 && c.y2 > b.y1) return true;
    }
    return false;
}

// Dynamically clamps X and Y generator spinboxes so X * Y never exceeds MAX_PUZZLE_PIECES (26).
void PuzzleEditor::UpdateGeneratorSpinRanges() {
    if (!m_panel) return;
    int imgW, imgH;
    GetImageBounds(imgW, imgH);

    int maxByImgX = std::max(1, std::min(MAX_PUZZLE_PIECES, imgW / MIN_PIECE_PX));
    int maxByImgY = std::max(1, std::min(MAX_PUZZLE_PIECES, imgH / MIN_PIECE_PX));

    int curX = std::max(1, m_panel->SpnCtrl_GenerateX->GetValue());
    int curY = std::max(1, m_panel->SpnCtrl_GenerateY->GetValue());

    int maxX = std::min(maxByImgX, std::max(1, MAX_PUZZLE_PIECES / curY));
    int maxY = std::min(maxByImgY, std::max(1, MAX_PUZZLE_PIECES / curX));

    m_isUpdatingUI = true;
    m_panel->SpnCtrl_GenerateX->SetRange(1, maxX);
    m_panel->SpnCtrl_GenerateY->SetRange(1, maxY);
    if (curX > maxX) m_panel->SpnCtrl_GenerateX->SetValue(maxX);
    if (curY > maxY) m_panel->SpnCtrl_GenerateY->SetValue(maxY);
    m_isUpdatingUI = false;
}

// ============================================================================
// Snapshot, History & Edit Mode
// ============================================================================

PuzzleEditor::PuzzleSnapshot PuzzleEditor::CaptureSnapshot() const {
    PuzzleSnapshot snap;
    if (m_canvas) {
        snap.cfg = m_canvas->GetPuzzleConfig();
        snap.selectedLevel = m_canvas->GetPuzzleSelectedLevel();
    }
    snap.selectedBox = m_selectedBox;
    return snap;
}

void PuzzleEditor::ApplySnapshot(const PuzzleSnapshot& snap) {
    if (!m_canvas) return;
    m_canvas->GetPuzzleConfigMutable() = snap.cfg;
    m_canvas->SetPuzzleSelectedLevel(snap.selectedLevel);
    m_selectedBox = snap.selectedBox;
    m_canvas->SetPuzzleSelectedBox(m_selectedBox);
    MarkDirty();
    RefreshAllUI();
    if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
    m_canvas->Refresh(false);
}

void PuzzleEditor::PushHistory(const std::string& desc, const PuzzleSnapshot& before, const PuzzleSnapshot& after) {
    MarkDirty();
    GlobalHistory::GetInstance().AddCommand(std::make_shared<PuzzleEditCommand>(
        desc,
        [this, before]() { ApplySnapshot(before); },
        [this, after]() { ApplySnapshot(after); }
    ));
}

void PuzzleEditor::MarkDirty() {
    m_isDirty = true;
    UpdateTitleDirtyState();
}

void PuzzleEditor::UpdateTitleDirtyState() {
    if (!m_editorTitle) return;
    wxString label = m_editorTitle->GetLabel();
    if (m_isDirty) {
        if (!label.EndsWith(" *")) m_editorTitle->SetLabel(label + " *");
    }
    else {
        if (label.EndsWith(" *")) m_editorTitle->SetLabel(label.Left(label.Length() - 2));
    }
}

void PuzzleEditor::EnterEditMode() {
    if (!m_canvas || !m_panel || !m_toolsContainer) return;
    if (!m_canvas->GetPuzzleConfig().isPuzzle) return;

    m_isActive = true;
    m_selectedBox = -1;
    m_canvas->SetPuzzleEditMode(true);
    m_canvas->SetPuzzleToolMode(0);
    m_canvas->SetPuzzleSelectedBox(-1);
    m_canvas->cb_OnPuzzleCanvasAction = [this](float wx, float wy, bool isRight, bool isDrag) {
        OnCanvasAction(wx, wy, isRight, isDrag);
        };
    m_canvas->cb_OnPuzzleCanvasMouseUp = [this](float wx, float wy) {
        OnCanvasMouseUp(wx, wy);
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

    if (m_statusBar) {
        m_statusBar->SetStatusText(L"Režim úprav minihry Puzzle AKTIVOVÁN (V: Výběr | C: Řez | M: Obdélník | Max 26 dílků).");
    }
}

void PuzzleEditor::ExitEditMode() {
    if (!m_isActive) return;
    m_isActive = false;
    if (m_canvas) {
        m_canvas->cb_OnPuzzleCanvasAction = nullptr;
        m_canvas->cb_OnPuzzleCanvasMouseUp = nullptr;
        m_canvas->SetPuzzlePreview(0);
        m_canvas->SetPuzzleSelectedBox(-1);
        m_canvas->SetPuzzleEditMode(false);
        m_canvas->Refresh(false);
    }
    if (m_panel) m_panel->Hide();
    if (cb_OnExitMinigameEdit) cb_OnExitMinigameEdit();
}

void PuzzleEditor::SetToolMode(int mode) { if (m_canvas) m_canvas->SetPuzzleToolMode(mode); }
void PuzzleEditor::ToggleGrid() { if (m_canvas) m_canvas->SetPuzzleShowGrid(!m_canvas->GetPuzzleShowGrid()); }
void PuzzleEditor::ToggleSnap() { if (m_canvas) m_canvas->SetPuzzleSnapToGrid(!m_canvas->IsPuzzleSnapEnabled()); }
void PuzzleEditor::ToggleRulers() { if (m_canvas) m_canvas->SetPuzzleShowRulers(!m_canvas->GetPuzzleShowRulers()); }

// ============================================================================
// Piece Deletion (Seamless Merge) & Canvas Cut Tools
// ============================================================================

// Removes the selected box and expands flush neighbor(s) on one side to close the gap without leaving holes.
void PuzzleEditor::DeleteSelectedBox() {
    PuzzleLevel* lvl = GetActiveLevel();
    if (!lvl || m_selectedBox < 0 || m_selectedBox >= static_cast<int>(lvl->boxes.size())) return;

    if (lvl->boxes.size() <= 1) {
        if (m_statusBar) m_statusBar->SetStatusText(L"Nelze smazat poslední dílek (minimum je 1).");
        return;
    }

    const PuzzleBox del = lvl->boxes[m_selectedBox];
    int delW = del.x2 - del.x1, delH = del.y2 - del.y1;

    // Checks if boxes flush along one side (0=Left, 1=Right, 2=Top, 3=Bottom) exactly span the deleted edge
    auto findFlushSide = [&](int side, std::vector<int>& outIndices) -> bool {
        outIndices.clear();
        int covered = 0;
        for (int i = 0; i < static_cast<int>(lvl->boxes.size()); ++i) {
            if (i == m_selectedBox) continue;
            const auto& b = lvl->boxes[i];
            if (side == 0 && b.x2 == del.x1 && b.y1 >= del.y1 && b.y2 <= del.y2) { outIndices.push_back(i); covered += (b.y2 - b.y1); }
            else if (side == 1 && b.x1 == del.x2 && b.y1 >= del.y1 && b.y2 <= del.y2) { outIndices.push_back(i); covered += (b.y2 - b.y1); }
            else if (side == 2 && b.y2 == del.y1 && b.x1 >= del.x1 && b.x2 <= del.x2) { outIndices.push_back(i); covered += (b.x2 - b.x1); }
            else if (side == 3 && b.y1 == del.y2 && b.x1 >= del.x1 && b.x2 <= del.x2) { outIndices.push_back(i); covered += (b.x2 - b.x1); }
        }
        int target = (side == 0 || side == 1) ? delH : delW;
        return !outIndices.empty() && covered == target;
        };

    // Prefer a clean 1-to-1 single-box merge; otherwise expand all flush boxes on the simplest side
    int bestSide = -1;
    std::vector<int> bestIndices;
    for (int side = 0; side < 4; ++side) {
        std::vector<int> cand;
        if (findFlushSide(side, cand)) {
            if (bestSide == -1 || cand.size() < bestIndices.size()) {
                bestSide = side;
                bestIndices = std::move(cand);
                if (bestIndices.size() == 1) break;
            }
        }
    }

    if (bestSide == -1) {
        wxMessageBox(
            L"Tento dílek nelze smazat bez vzniku mezery nebo schodu.\n"
            L"Nejprve smažte nebo zarovnejte sousední dílek.",
            L"Nelze uzavřít řez", wxOK | wxICON_INFORMATION);
        return;
    }

    PuzzleSnapshot before = CaptureSnapshot();
    for (int idx : bestIndices) {
        auto& b = lvl->boxes[idx];
        if (bestSide == 0) b.x2 = del.x2;
        else if (bestSide == 1) b.x1 = del.x1;
        else if (bestSide == 2) b.y2 = del.y2;
        else if (bestSide == 3) b.y1 = del.y1;
    }

    lvl->boxes.erase(lvl->boxes.begin() + m_selectedBox);
    if (m_selectedBox >= static_cast<int>(lvl->boxes.size())) m_selectedBox = static_cast<int>(lvl->boxes.size()) - 1;
    m_canvas->SetPuzzleSelectedBox(m_selectedBox);

    PushHistory("Smazání a sloučení dílku Puzzle", before, CaptureSnapshot());
    RefreshBoxesList();
    RefreshSelectedBoxFields();
    if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
    m_canvas->Refresh(false);
}

void PuzzleEditor::OnCanvasAction(float worldX, float worldY, bool isRightClick, bool isDrag) {
    if (!m_canvas) return;
    int tool = m_canvas->GetPuzzleToolMode();

    if (isRightClick) {
        m_isDragging = false;
        m_isDraggingEdge = false;
        m_canvas->SetPuzzlePreview(0);
        m_selectedBox = -1;
        m_canvas->SetPuzzleSelectedBox(-1);
        RefreshBoxesList();
        RefreshSelectedBoxFields();
        return;
    }

    float offX = 0.0f, offY = 0.0f;
    m_canvas->GetPuzzleOffsets(offX, offY);
    int imgW, imgH;
    GetImageBounds(imgW, imgH);

    float lx = std::clamp(worldX - offX, 0.0f, static_cast<float>(imgW));
    float ly = std::clamp(worldY - offY, 0.0f, static_cast<float>(imgH));

    // Mode 0: Select piece OR grab and slide an interior cut line between adjacent boxes
    if (tool == 0) {
        PuzzleLevel* lvl = GetActiveLevel();
        if (!isDrag) {
            m_isDraggingEdge = false;
            m_dragLeftBoxes.clear();
            m_dragRightBoxes.clear();

            if (lvl) {
                constexpr float EDGE_GRAB = 8.0f;
                float bestDist = EDGE_GRAB + 1.0f;
                bool foundVert = false;
                int foundPos = -1;

                for (const auto& b : lvl->boxes) {
                    if (ly >= b.y1 - EDGE_GRAB && ly <= b.y2 + EDGE_GRAB) {
                        if (b.x1 > 0 && std::abs(lx - b.x1) < bestDist) { bestDist = std::abs(lx - b.x1); foundVert = true; foundPos = b.x1; }
                        if (b.x2 < imgW && std::abs(lx - b.x2) < bestDist) { bestDist = std::abs(lx - b.x2); foundVert = true; foundPos = b.x2; }
                    }
                    if (lx >= b.x1 - EDGE_GRAB && lx <= b.x2 + EDGE_GRAB) {
                        if (b.y1 > 0 && std::abs(ly - b.y1) < bestDist) { bestDist = std::abs(ly - b.y1); foundVert = false; foundPos = b.y1; }
                        if (b.y2 < imgH && std::abs(ly - b.y2) < bestDist) { bestDist = std::abs(ly - b.y2); foundVert = false; foundPos = b.y2; }
                    }
                }

                if (foundPos >= 0) {
                    m_isDraggingEdge = true;
                    m_dragEdgeIsVertical = foundVert;
                    m_dragEdgeOrigPos = foundPos;
                    m_dragEdgeMinPos = MIN_PIECE_PX;
                    m_dragEdgeMaxPos = (foundVert ? imgW : imgH) - MIN_PIECE_PX;
                    m_moveBeforeSnap = CaptureSnapshot();

                    // Collect all boxes bordering this cut line and clamp slide range to MIN_PIECE_PX
                    for (int i = 0; i < static_cast<int>(lvl->boxes.size()); ++i) {
                        const auto& b = lvl->boxes[i];
                        if (foundVert) {
                            if (b.x2 == foundPos) { m_dragLeftBoxes.push_back(i); m_dragEdgeMinPos = std::max(m_dragEdgeMinPos, b.x1 + MIN_PIECE_PX); }
                            if (b.x1 == foundPos) { m_dragRightBoxes.push_back(i); m_dragEdgeMaxPos = std::min(m_dragEdgeMaxPos, b.x2 - MIN_PIECE_PX); }
                        }
                        else {
                            if (b.y2 == foundPos) { m_dragLeftBoxes.push_back(i); m_dragEdgeMinPos = std::max(m_dragEdgeMinPos, b.y1 + MIN_PIECE_PX); }
                            if (b.y1 == foundPos) { m_dragRightBoxes.push_back(i); m_dragEdgeMaxPos = std::min(m_dragEdgeMaxPos, b.y2 - MIN_PIECE_PX); }
                        }
                    }
                    return;
                }
            }

            int hit = m_canvas->HitTestPuzzleBox(worldX, worldY);
            m_selectedBox = hit;
            m_canvas->SetPuzzleSelectedBox(hit);
            RefreshBoxesList();
            RefreshSelectedBoxFields();
        }
        else if (m_isDraggingEdge && lvl) {
            int newPos = std::clamp(m_dragEdgeIsVertical ? SnapCoord(lx) : SnapCoord(ly),
                m_dragEdgeMinPos, std::max(m_dragEdgeMinPos, m_dragEdgeMaxPos));

            for (int idx : m_dragLeftBoxes) {
                if (idx >= 0 && idx < static_cast<int>(lvl->boxes.size())) {
                    if (m_dragEdgeIsVertical) lvl->boxes[idx].x2 = newPos; else lvl->boxes[idx].y2 = newPos;
                }
            }
            for (int idx : m_dragRightBoxes) {
                if (idx >= 0 && idx < static_cast<int>(lvl->boxes.size())) {
                    if (m_dragEdgeIsVertical) lvl->boxes[idx].x1 = newPos; else lvl->boxes[idx].y1 = newPos;
                }
            }
            RefreshSelectedBoxFields();
            m_canvas->Refresh(false);
        }
        return;
    }

    // Mode 1: Straight line cut (axis-locked horizontal or vertical preview)
    if (tool == 1) {
        if (!isDrag) {
            m_isDragging = true;
            m_dragStartX = static_cast<float>(SnapCoord(lx));
            m_dragStartY = static_cast<float>(SnapCoord(ly));
        }
        if (m_isDragging) {
            float curX = static_cast<float>(SnapCoord(lx)), curY = static_cast<float>(SnapCoord(ly));
            if (std::abs(curX - m_dragStartX) >= std::abs(curY - m_dragStartY))
                m_canvas->SetPuzzlePreview(1, offX + m_dragStartX, offY + m_dragStartY, offX + curX, offY + m_dragStartY);
            else
                m_canvas->SetPuzzlePreview(1, offX + m_dragStartX, offY + m_dragStartY, offX + m_dragStartX, offY + curY);
        }
        return;
    }

    // Mode 2: Rectangle carve cut (snaps to existing box edges)
    if (tool == 2) {
        if (!isDrag) {
            m_isDragging = true;
            m_dragStartX = static_cast<float>(SnapXToBoxes(SnapCoord(lx)));
            m_dragStartY = static_cast<float>(SnapYToBoxes(SnapCoord(ly)));
        }
        if (m_isDragging) {
            float curX = static_cast<float>(SnapXToBoxes(SnapCoord(lx)));
            float curY = static_cast<float>(SnapYToBoxes(SnapCoord(ly)));
            m_canvas->SetPuzzlePreview(2, offX + m_dragStartX, offY + m_dragStartY, offX + curX, offY + curY);
        }
    }
}

void PuzzleEditor::OnCanvasMouseUp(float worldX, float worldY) {
    if (!m_canvas) return;

    // Commit interior edge slide to undo history
    if (m_isDraggingEdge) {
        m_isDraggingEdge = false;
        PuzzleLevel* lvl = GetActiveLevel();
        int curPos = m_dragEdgeOrigPos;
        if (lvl && !m_dragLeftBoxes.empty()) {
            int idx = m_dragLeftBoxes[0];
            if (idx >= 0 && idx < static_cast<int>(lvl->boxes.size()))
                curPos = m_dragEdgeIsVertical ? lvl->boxes[idx].x2 : lvl->boxes[idx].y2;
        }
        if (curPos != m_dragEdgeOrigPos) {
            PushHistory("Posun řezu Puzzle", m_moveBeforeSnap, CaptureSnapshot());
            RefreshBoxesList();
            RefreshSelectedBoxFields();
            if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        }
        return;
    }

    if (!m_isDragging) return;
    m_isDragging = false;
    m_canvas->SetPuzzlePreview(0);

    PuzzleLevel* lvl = GetActiveLevel();
    if (!lvl) return;

    int tool = m_canvas->GetPuzzleToolMode();
    float offX = 0.0f, offY = 0.0f;
    m_canvas->GetPuzzleOffsets(offX, offY);
    int imgW, imgH;
    GetImageBounds(imgW, imgH);

    int endX = std::clamp(SnapCoord(worldX - offX), 0, imgW);
    int endY = std::clamp(SnapCoord(worldY - offY), 0, imgH);
    int startX = std::clamp(static_cast<int>(std::round(m_dragStartX)), 0, imgW);
    int startY = std::clamp(static_cast<int>(std::round(m_dragStartY)), 0, imgH);

    // Mode 1: Split every box crossed by the horizontal or vertical cut line
    if (tool == 1) {
        int dx = std::abs(endX - startX), dy = std::abs(endY - startY);
        if (dx < 5 && dy < 5) return;

        bool isHorizontal = (dx >= dy);
        int minSpan = isHorizontal ? std::min(startX, endX) : std::min(startY, endY);
        int maxSpan = isHorizontal ? std::max(startX, endX) : std::max(startY, endY);
        int cutPos = isHorizontal ? startY : startX;

        std::vector<PuzzleBox> newBoxes;
        bool didCut = false;

        for (const auto& b : lvl->boxes) {
            if (isHorizontal) {
                if (maxSpan > b.x1 && minSpan < b.x2 && (cutPos - b.y1 >= MIN_PIECE_PX) && (b.y2 - cutPos >= MIN_PIECE_PX)) {
                    newBoxes.push_back({ b.x1, b.y1, b.x2, cutPos });
                    newBoxes.push_back({ b.x1, cutPos, b.x2, b.y2 });
                    didCut = true;
                    continue;
                }
            }
            else {
                if (maxSpan > b.y1 && minSpan < b.y2 && (cutPos - b.x1 >= MIN_PIECE_PX) && (b.x2 - cutPos >= MIN_PIECE_PX)) {
                    newBoxes.push_back({ b.x1, b.y1, cutPos, b.y2 });
                    newBoxes.push_back({ cutPos, b.y1, b.x2, b.y2 });
                    didCut = true;
                    continue;
                }
            }
            newBoxes.push_back(b);
        }

        if (didCut) {
            if (static_cast<int>(newBoxes.size()) > MAX_PUZZLE_PIECES) {
                wxMessageBox(
                    wxString::Format(L"Řez byl zrušen!\n\nEngine podporuje maximálně %d dílků (tento řez by vytvořil %zu dílků).",
                        MAX_PUZZLE_PIECES, newBoxes.size()),
                    L"Limit dílků Puzzle", wxOK | wxICON_WARNING);
                return;
            }

            PuzzleSnapshot before = CaptureSnapshot();
            lvl->boxes = std::move(newBoxes);
            m_selectedBox = -1;
            m_canvas->SetPuzzleSelectedBox(-1);
            PushHistory(isHorizontal ? "Vodorovný řez Puzzle" : "Svislý řez Puzzle", before, CaptureSnapshot());
            RefreshBoxesList();
            RefreshSelectedBoxFields();
            if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
            m_canvas->Refresh(false);
        }
        return;
    }

    // Mode 2: Carve a new rectangle out of any overlapped boxes (subdividing remnants)
    if (tool == 2) {
        int sx = std::clamp(SnapXToBoxes(startX), 0, imgW), sy = std::clamp(SnapYToBoxes(startY), 0, imgH);
        int ex = std::clamp(SnapXToBoxes(endX), 0, imgW), ey = std::clamp(SnapYToBoxes(endY), 0, imgH);

        int x1 = std::min(sx, ex), y1 = std::min(sy, ey);
        int x2 = std::max(sx, ex), y2 = std::max(sy, ey);
        if (x2 - x1 < MIN_PIECE_PX || y2 - y1 < MIN_PIECE_PX) return;

        std::vector<PuzzleBox> newBoxes;
        for (const auto& b : lvl->boxes) {
            if (!(x1 < b.x2 && x2 > b.x1 && y1 < b.y2 && y2 > b.y1)) { newBoxes.push_back(b); continue; }
            int ix1 = std::max(b.x1, x1), iy1 = std::max(b.y1, y1);
            int ix2 = std::min(b.x2, x2), iy2 = std::min(b.y2, y2);

            if (iy1 - b.y1 >= MIN_PIECE_PX) newBoxes.push_back({ b.x1, b.y1, b.x2, iy1 });
            if (b.y2 - iy2 >= MIN_PIECE_PX) newBoxes.push_back({ b.x1, iy2, b.x2, b.y2 });
            if (ix1 - b.x1 >= MIN_PIECE_PX && iy2 - iy1 >= MIN_PIECE_PX) newBoxes.push_back({ b.x1, iy1, ix1, iy2 });
            if (b.x2 - ix2 >= MIN_PIECE_PX && iy2 - iy1 >= MIN_PIECE_PX) newBoxes.push_back({ ix2, iy1, b.x2, iy2 });
        }
        newBoxes.push_back({ x1, y1, x2, y2 });

        if (static_cast<int>(newBoxes.size()) > MAX_PUZZLE_PIECES) {
            wxMessageBox(
                wxString::Format(L"Obdélníkový řez byl zrušen!\n\nEngine podporuje maximálně %d dílků (tento řez by vytvořil %zu dílků).",
                    MAX_PUZZLE_PIECES, newBoxes.size()),
                L"Limit dílků Puzzle", wxOK | wxICON_WARNING);
            return;
        }

        PuzzleSnapshot before = CaptureSnapshot();
        lvl->boxes = std::move(newBoxes);
        m_selectedBox = static_cast<int>(lvl->boxes.size()) - 1;
        m_canvas->SetPuzzleSelectedBox(m_selectedBox);

        PushHistory("Obdélníkový řez Puzzle", before, CaptureSnapshot());
        RefreshBoxesList();
        RefreshSelectedBoxFields();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh(false);
    }
}

// ============================================================================
// Automatic Random Cut Generator
// ============================================================================

// Partitions the image into cols x rows irregular rectangles while respecting MIN_PIECE_PX and MAX_PUZZLE_PIECES.
void PuzzleEditor::GenerateRandomCuts(int cols, int rows) {
    PuzzleLevel* lvl = GetActiveLevel();
    if (!lvl) return;

    if (cols * rows > MAX_PUZZLE_PIECES) {
        wxMessageBox(
            wxString::Format(L"Nelze vygenerovat %d×%d = %d dílků!\n\nEngine podporuje maximálně %d dílků.",
                cols, rows, cols * rows, MAX_PUZZLE_PIECES),
            L"Limit dílků Puzzle", wxOK | wxICON_WARNING);
        return;
    }

    int imgW, imgH;
    GetImageBounds(imgW, imgH);

    int maxCols = std::max(1, std::min(MAX_PUZZLE_PIECES, imgW / MIN_PIECE_PX));
    int maxRows = std::max(1, std::min(MAX_PUZZLE_PIECES, imgH / MIN_PIECE_PX));
    cols = std::clamp(cols, 1, maxCols);
    rows = std::clamp(rows, 1, maxRows);

    auto splitAxis = [&](int totalLen, int count) -> std::vector<int> {
        std::vector<int> pts = { 0 };
        if (count <= 1) { pts.push_back(totalLen); return pts; }

        int slack = totalLen - count * MIN_PIECE_PX;
        std::vector<double> weights(count);
        std::uniform_real_distribution<double> dist(0.35, 1.65);
        double sumW = 0.0;
        for (int i = 0; i < count; ++i) { weights[i] = dist(m_rng); sumW += weights[i]; }

        int cursor = 0;
        for (int i = 0; i < count - 1; ++i) {
            int extra = static_cast<int>(std::round((weights[i] / sumW) * slack));
            int maxAllowed = totalLen - cursor - (count - 1 - i) * MIN_PIECE_PX;
            int seg = std::clamp(MIN_PIECE_PX + extra, MIN_PIECE_PX, maxAllowed);
            cursor += seg;
            pts.push_back(cursor);
        }
        pts.push_back(totalLen);
        return pts;
        };

    auto sameBoxes = [](const std::vector<PuzzleBox>& a, const std::vector<PuzzleBox>& b) {
        if (a.size() != b.size()) return false;
        for (size_t i = 0; i < a.size(); ++i) {
            if (a[i].x1 != b[i].x1 || a[i].y1 != b[i].y1 || a[i].x2 != b[i].x2 || a[i].y2 != b[i].y2) return false;
        }
        return true;
        };

    std::vector<PuzzleBox> generated;
    std::uniform_int_distribution<int> coin(0, 1);

    // Retry up to 8 times so clicking Generate always produces a fresh layout
    for (int attempt = 0; attempt < 8; ++attempt) {
        generated.clear();
        if (coin(m_rng) == 0) {
            auto xs = splitAxis(imgW, cols);
            for (int c = 0; c < cols; ++c) {
                auto ys = splitAxis(imgH, rows);
                for (int r = 0; r < rows; ++r) generated.push_back({ xs[c], ys[r], xs[c + 1], ys[r + 1] });
            }
        }
        else {
            auto ys = splitAxis(imgH, rows);
            for (int r = 0; r < rows; ++r) {
                auto xs = splitAxis(imgW, cols);
                for (int c = 0; c < cols; ++c) generated.push_back({ xs[c], ys[r], xs[c + 1], ys[r + 1] });
            }
        }
        if (!sameBoxes(generated, lvl->boxes)) break;
    }

    PuzzleSnapshot before = CaptureSnapshot();
    lvl->boxes = std::move(generated);
    m_selectedBox = -1;
    m_canvas->SetPuzzleSelectedBox(-1);

    PushHistory("Automatické generování řezů Puzzle", before, CaptureSnapshot());
    RefreshBoxesList();
    RefreshSelectedBoxFields();
    if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
    m_canvas->Refresh(false);
}

// ============================================================================
// Panel Event Bindings & UI Refresh
// ============================================================================

void PuzzleEditor::BindPanelEvents() {
    if (!m_panel) return;

    m_panel->Btn_BackToRom->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { ExitEditMode(); });

    // --- Level selection & CRUD (max 3 levels) ---
    m_panel->ChC_LevelSelect->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        int sel = m_panel->ChC_LevelSelect->GetSelection();
        if (sel != wxNOT_FOUND) {
            m_canvas->SetPuzzleSelectedLevel(sel);
            m_selectedBox = -1;
            m_canvas->SetPuzzleSelectedBox(-1);
            RefreshAllUI();
            if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        }
        });

    m_panel->Btn_AddLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        auto& cfg = m_canvas->GetPuzzleConfigMutable();
        if (cfg.levels.size() >= 3) {
            wxMessageBox(L"Minihra Puzzle podporuje maximálně 3 úrovně!", L"Limit úrovní", wxOK | wxICON_WARNING);
            return;
        }
        PuzzleSnapshot before = CaptureSnapshot();

        int num = static_cast<int>(cfg.levels.size()) + 1;
        std::string newName = "puzzle_custom" + std::to_string(num);
        auto exists = [&](const std::string& n) {
            for (const auto& l : cfg.levels) if (l.name == n) return true;
            return false;
            };
        while (exists(newName)) newName = "puzzle_custom" + std::to_string(++num);

        int imgW, imgH;
        GetImageBounds(imgW, imgH);
        PuzzleLevel nl;
        nl.name = newName;
        if (const PuzzleLevel* cur = GetActiveLevel()) { nl.picgfx = cur->picgfx; nl.picframe = cur->picframe; nl.video = cur->video; }
        nl.boxes.push_back({ 0, 0, imgW, imgH });

        cfg.levels.push_back(nl);
        m_canvas->SetPuzzleSelectedLevel(static_cast<int>(cfg.levels.size()) - 1);
        m_selectedBox = 0;
        m_canvas->SetPuzzleSelectedBox(0);

        PushHistory("Přidání úrovně Puzzle: " + newName, before, CaptureSnapshot());
        RefreshAllUI();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        });

    m_panel->Btn_DuplicateLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        auto& cfg = m_canvas->GetPuzzleConfigMutable();
        if (cfg.levels.size() >= 3) {
            wxMessageBox(L"Minihra Puzzle podporuje maximálně 3 úrovně!", L"Limit úrovní", wxOK | wxICON_WARNING);
            return;
        }
        const PuzzleLevel* cur = GetActiveLevel();
        if (!cur) return;

        PuzzleSnapshot before = CaptureSnapshot();
        int num = 1;
        std::string newName = cur->name + "_copy";
        auto exists = [&](const std::string& n) {
            for (const auto& l : cfg.levels) if (l.name == n) return true;
            return false;
            };
        while (exists(newName)) newName = cur->name + "_copy" + std::to_string(++num);

        PuzzleLevel copy = *cur;
        copy.name = newName;
        cfg.levels.push_back(copy);
        m_canvas->SetPuzzleSelectedLevel(static_cast<int>(cfg.levels.size()) - 1);
        m_selectedBox = -1;
        m_canvas->SetPuzzleSelectedBox(-1);

        PushHistory("Duplikování úrovně Puzzle: " + newName, before, CaptureSnapshot());
        RefreshAllUI();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        });

    m_panel->Btn_RemoveLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        auto& cfg = m_canvas->GetPuzzleConfigMutable();
        if (cfg.levels.size() <= 1) {
            wxMessageBox(L"Nelze smazat poslední úroveň Puzzle!", L"Upozornění", wxOK | wxICON_WARNING);
            return;
        }
        int curIdx = m_canvas->GetPuzzleSelectedLevel();
        if (curIdx < 0 || curIdx >= static_cast<int>(cfg.levels.size())) return;

        PuzzleSnapshot before = CaptureSnapshot();
        std::string remName = cfg.levels[curIdx].name;
        cfg.levels.erase(cfg.levels.begin() + curIdx);
        m_canvas->SetPuzzleSelectedLevel(std::min(curIdx, static_cast<int>(cfg.levels.size()) - 1));
        m_selectedBox = -1;
        m_canvas->SetPuzzleSelectedBox(-1);

        PushHistory("Smazání úrovně Puzzle: " + remName, before, CaptureSnapshot());
        RefreshAllUI();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        });

    m_panel->Btn_DeleteLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        PuzzleLevel* lvl = GetActiveLevel();
        if (!lvl) return;
        int imgW, imgH;
        GetImageBounds(imgW, imgH);

        PuzzleSnapshot before = CaptureSnapshot();
        lvl->boxes.clear();
        lvl->boxes.push_back({ 0, 0, imgW, imgH });
        m_selectedBox = 0;
        m_canvas->SetPuzzleSelectedBox(0);

        PushHistory("Reset řezů Puzzle (1 dílek)", before, CaptureSnapshot());
        RefreshBoxesList();
        RefreshSelectedBoxFields();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh(false);
        });

    // --- Box list & manual coordinate editors ---
    m_panel->LstB_Boxes->Bind(wxEVT_LISTBOX, [this](wxCommandEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        int sel = m_panel->LstB_Boxes->GetSelection();
        if (sel != wxNOT_FOUND) {
            m_selectedBox = sel;
            m_canvas->SetPuzzleSelectedBox(sel);
            RefreshSelectedBoxFields();
        }
        });

    auto onBoxSpin = [this](wxSpinEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        PuzzleLevel* lvl = GetActiveLevel();
        if (!lvl || m_selectedBox < 0 || m_selectedBox >= static_cast<int>(lvl->boxes.size())) return;

        PuzzleSnapshot before = CaptureSnapshot();
        auto& b = lvl->boxes[m_selectedBox];
        b.x1 = m_panel->SpnCtrl_PosX1->GetValue();
        b.y1 = m_panel->SpnCtrl_PosY1->GetValue();
        b.x2 = m_panel->SpnCtrl_PosX2->GetValue();
        b.y2 = m_panel->SpnCtrl_PosY2->GetValue();

        PushHistory("Úprava souřadnic dílku Puzzle", before, CaptureSnapshot());
        RefreshBoxesList();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh(false);
        };
    m_panel->SpnCtrl_PosX1->Bind(wxEVT_SPINCTRL, onBoxSpin);
    m_panel->SpnCtrl_PosY1->Bind(wxEVT_SPINCTRL, onBoxSpin);
    m_panel->SpnCtrl_PosX2->Bind(wxEVT_SPINCTRL, onBoxSpin);
    m_panel->SpnCtrl_PosY2->Bind(wxEVT_SPINCTRL, onBoxSpin);

    // --- GFX & video file fields ---
    auto commitGfx = [this]() {
        if (m_isUpdatingUI || !m_canvas) return;
        PuzzleLevel* lvl = GetActiveLevel();
        if (!lvl) return;
        std::string newPath = m_panel->TxtCtrl_GfxFile->GetValue().ToStdString();
        if (lvl->picgfx == newPath) return;

        PuzzleSnapshot before = CaptureSnapshot();
        lvl->picgfx = newPath;
        m_canvas->SetPuzzleSelectedLevel(m_canvas->GetPuzzleSelectedLevel());
        PushHistory("Změna picgfx Puzzle", before, CaptureSnapshot());
        RefreshPropertiesGrid();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        };
    m_panel->TxtCtrl_GfxFile->Bind(wxEVT_TEXT_ENTER, [commitGfx](wxCommandEvent&) { commitGfx(); });
    m_panel->TxtCtrl_GfxFile->Bind(wxEVT_KILL_FOCUS, [commitGfx](wxFocusEvent& e) { commitGfx(); e.Skip(); });

    m_panel->SpnCtrl_GfxId->Bind(wxEVT_SPINCTRL, [this](wxSpinEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        PuzzleLevel* lvl = GetActiveLevel();
        if (!lvl) return;
        int val = m_panel->SpnCtrl_GfxId->GetValue();
        if (lvl->picframe == val) return;

        PuzzleSnapshot before = CaptureSnapshot();
        lvl->picframe = val;
        m_canvas->SetPuzzleSelectedLevel(m_canvas->GetPuzzleSelectedLevel());
        PushHistory("Změna picframe Puzzle", before, CaptureSnapshot());
        RefreshPropertiesGrid();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        });

    auto commitVideo = [this]() {
        if (m_isUpdatingUI || !m_canvas) return;
        PuzzleLevel* lvl = GetActiveLevel();
        if (!lvl) return;
        std::string newVid = m_panel->TxtCtrl_VideoFile->GetValue().ToStdString();
        if (lvl->video == newVid) return;

        PuzzleSnapshot before = CaptureSnapshot();
        lvl->video = newVid;
        PushHistory("Změna videa Puzzle", before, CaptureSnapshot());
        RefreshPropertiesGrid();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        };
    m_panel->TxtCtrl_VideoFile->Bind(wxEVT_TEXT_ENTER, [commitVideo](wxCommandEvent&) { commitVideo(); });
    m_panel->TxtCtrl_VideoFile->Bind(wxEVT_KILL_FOCUS, [commitVideo](wxFocusEvent& e) { commitVideo(); e.Skip(); });

    m_panel->Btn_RemovePiece->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { DeleteSelectedBox(); });

    // --- Random cut generator controls ---
    m_panel->SpnCtrl_GenerateX->Bind(wxEVT_SPINCTRL, [this](wxSpinEvent&) { if (!m_isUpdatingUI) UpdateGeneratorSpinRanges(); });
    m_panel->SpnCtrl_GenerateY->Bind(wxEVT_SPINCTRL, [this](wxSpinEvent&) { if (!m_isUpdatingUI) UpdateGeneratorSpinRanges(); });

    m_panel->Btn_RandGenerate->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        int imgW, imgH;
        GetImageBounds(imgW, imgH);
        int maxCols = std::max(1, std::min(MAX_PUZZLE_PIECES, imgW / MIN_PIECE_PX));
        int maxRows = std::max(1, std::min(MAX_PUZZLE_PIECES, imgH / MIN_PIECE_PX));

        std::vector<std::pair<int, int>> validPairs;
        for (int x = 2; x <= maxCols; ++x)
            for (int y = 2; y <= maxRows; ++y)
                if (x * y <= MAX_PUZZLE_PIECES) validPairs.emplace_back(x, y);
        if (validPairs.empty()) validPairs.emplace_back(2, 2);

        std::uniform_int_distribution<size_t> dist(0, validPairs.size() - 1);
        auto pick = validPairs[dist(m_rng)];
        if (validPairs.size() > 1 && pick.first == m_panel->SpnCtrl_GenerateX->GetValue() && pick.second == m_panel->SpnCtrl_GenerateY->GetValue()) {
            pick = validPairs[dist(m_rng)];
        }

        m_isUpdatingUI = true;
        m_panel->SpnCtrl_GenerateX->SetRange(1, maxCols);
        m_panel->SpnCtrl_GenerateY->SetRange(1, maxRows);
        m_panel->SpnCtrl_GenerateX->SetValue(pick.first);
        m_panel->SpnCtrl_GenerateY->SetValue(pick.second);
        m_isUpdatingUI = false;
        UpdateGeneratorSpinRanges();
        });

    m_panel->Btn_Generate->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        GenerateRandomCuts(m_panel->SpnCtrl_GenerateX->GetValue(), m_panel->SpnCtrl_GenerateY->GetValue());
        });

    m_panel->PG_FilesAndProperties->Bind(wxEVT_PG_CHANGED, [this](wxPropertyGridEvent& e) {
        if (m_isUpdatingUI || !m_canvas) return;
        PuzzleLevel* lvl = GetActiveLevel();
        wxPGProperty* prop = e.GetProperty();
        if (!lvl || !prop) return;

        std::string key = prop->GetName().ToStdString();
        PuzzleSnapshot before = CaptureSnapshot();
        bool reloadGfx = false;
        if (key == "picgfx") { lvl->picgfx = prop->GetValueAsString().ToStdString(); reloadGfx = true; }
        else if (key == "picframe") { lvl->picframe = prop->GetValue().GetInteger(); reloadGfx = true; }
        else if (key == "video") { lvl->video = prop->GetValueAsString().ToStdString(); }

        if (reloadGfx) m_canvas->SetPuzzleSelectedLevel(m_canvas->GetPuzzleSelectedLevel());
        PushHistory("Změna vlastnosti Puzzle: " + key, before, CaptureSnapshot());
        RefreshAllUI();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        });
}

void PuzzleEditor::RefreshAllUI() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;

    const auto& cfg = m_canvas->GetPuzzleConfig();
    std::string fname = cfg.masterIniPath.empty() ? "cdromek.ini" : cfg.masterIniPath.filename().string();
    m_panel->Txt_ActiveFileTitle->SetLabel(wxString::Format(L"Aktivní soubor: %s", fname));

    if (const PuzzleLevel* lvl = GetActiveLevel()) {
        m_panel->TxtCtrl_GfxFile->SetValue(lvl->picgfx);
        m_panel->SpnCtrl_GfxId->SetValue(lvl->picframe);
        m_panel->TxtCtrl_VideoFile->SetValue(lvl->video);
    }

    m_isUpdatingUI = false;
    UpdateGeneratorSpinRanges();
    RefreshLevelDropdown();
    RefreshBoxesList();
    RefreshSelectedBoxFields();
    RefreshPropertiesGrid();
}

void PuzzleEditor::RefreshLevelDropdown() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;
    m_panel->ChC_LevelSelect->Clear();

    const auto& cfg = m_canvas->GetPuzzleConfig();
    for (const auto& lvl : cfg.levels) m_panel->ChC_LevelSelect->Append(lvl.name);
    int sel = m_canvas->GetPuzzleSelectedLevel();
    if (sel >= 0 && sel < static_cast<int>(m_panel->ChC_LevelSelect->GetCount())) m_panel->ChC_LevelSelect->SetSelection(sel);
    m_isUpdatingUI = false;
}

void PuzzleEditor::RefreshBoxesList() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;

    int topItem = m_panel->LstB_Boxes->GetTopItem();
    m_panel->LstB_Boxes->Freeze();
    m_panel->LstB_Boxes->Clear();

    if (const PuzzleLevel* lvl = GetActiveLevel()) {
        wxArrayString items;
        items.Alloc(lvl->boxes.size());
        for (size_t i = 0; i < lvl->boxes.size(); ++i) {
            const auto& b = lvl->boxes[i];
            items.Add(wxString::Format(L"Dílek #%zu [%d,%d -> %d,%d] (%dx%d)",
                i + 1, b.x1, b.y1, b.x2, b.y2, b.x2 - b.x1, b.y2 - b.y1));
        }
        if (!items.IsEmpty()) m_panel->LstB_Boxes->Append(items);
        if (m_selectedBox >= 0 && m_selectedBox < static_cast<int>(lvl->boxes.size())) m_panel->LstB_Boxes->SetSelection(m_selectedBox);
        if (topItem >= 0 && topItem < static_cast<int>(lvl->boxes.size())) m_panel->LstB_Boxes->SetFirstItem(topItem);
    }

    m_panel->LstB_Boxes->Thaw();
    m_isUpdatingUI = false;
}

void PuzzleEditor::RefreshSelectedBoxFields() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;

    const PuzzleLevel* lvl = GetActiveLevel();
    bool hasSel = (lvl && m_selectedBox >= 0 && m_selectedBox < static_cast<int>(lvl->boxes.size()));
    m_panel->SpnCtrl_PosX1->Enable(hasSel);
    m_panel->SpnCtrl_PosY1->Enable(hasSel);
    m_panel->SpnCtrl_PosX2->Enable(hasSel);
    m_panel->SpnCtrl_PosY2->Enable(hasSel);
    m_panel->Btn_RemovePiece->Enable(hasSel);

    if (hasSel) {
        const auto& b = lvl->boxes[m_selectedBox];
        m_panel->SpnCtrl_PosX1->SetValue(b.x1);
        m_panel->SpnCtrl_PosY1->SetValue(b.y1);
        m_panel->SpnCtrl_PosX2->SetValue(b.x2);
        m_panel->SpnCtrl_PosY2->SetValue(b.y2);
    }

    m_isUpdatingUI = false;
}

void PuzzleEditor::RefreshPropertiesGrid() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;
    wxPropertyGrid* pg = m_panel->PG_FilesAndProperties;
    pg->Clear();

    if (const PuzzleLevel* lvl = GetActiveLevel()) {
        wxPGProperty* cat = pg->Append(new wxPropertyCategory(L"Soubory úrovně", "puz_cat_lvl"));
        pg->AppendIn(cat, new wxStringProperty("picgfx", "picgfx", lvl->picgfx));
        pg->AppendIn(cat, new wxIntProperty("picframe", "picframe", lvl->picframe));
        pg->AppendIn(cat, new wxStringProperty("video", "video", lvl->video));
    }
    m_isUpdatingUI = false;
}

// ============================================================================
// Save & Revert
// ============================================================================

bool PuzzleEditor::SilentSave() {
    if (!m_projectManager || !m_canvas) return false;
    const auto& cfg = m_canvas->GetPuzzleConfig();

    std::string fname = cfg.masterIniPath.empty() ? std::string("cdromek.ini") : cfg.masterIniPath.filename().string();
    std::string relPath = "Exported-" + m_projectManager->GetCurrentProject().primaryGameRes + "/" + fname;
    std::filesystem::path origPath = m_projectManager->ResolveGameFile(fname);
    std::filesystem::path editedPath = m_projectManager->GetEditedFilePath(relPath);

    if (PuzzleEncoder::SaveMasterIni(cfg, origPath, editedPath)) {
        std::ifstream in(editedPath, std::ios::binary);
        std::ostringstream ss; ss << in.rdbuf();
        m_projectManager->SaveIniModification(relPath, ss.str());

        m_isDirty = false;
        UpdateTitleDirtyState();
        return true;
    }
    return false;
}

bool PuzzleEditor::Save() {
    if (!m_isDirty) {
        wxMessageBox(L"Nejsou k dispozici žádné neuložené změny.", L"Info", wxOK | wxICON_INFORMATION);
        return true;
    }
    if (SilentSave()) {
        if (m_statusBar) m_statusBar->SetStatusText(L"Minihra Puzzle byla úspěšně uložena.");
        wxMessageBox(L"Změny v minihře Puzzle byly úspěšně uloženy!", L"Uloženo", wxOK | wxICON_INFORMATION);
        return true;
    }
    return false;
}

void PuzzleEditor::RevertChanges() {
    if (!m_projectManager || !m_canvas) return;
    if (wxMessageBox(L"Opravdu chcete obnovit původní nastavení minihry Puzzle a zahodit úpravy?",
        L"Obnovit původní soubor", wxYES_NO | wxICON_WARNING) != wxYES) return;

    const auto& cfg = m_canvas->GetPuzzleConfig();
    std::string relPath = "Exported-cdromek.res/" + (cfg.masterIniPath.empty() ? std::string("cdromek.ini") : cfg.masterIniPath.filename().string());
    m_projectManager->ClearIniModifications(relPath);
    std::filesystem::path editedPath = m_projectManager->GetEditedFilePath(relPath);
    if (std::filesystem::exists(editedPath)) { std::error_code ec; std::filesystem::remove(editedPath, ec); }

    GlobalHistory::GetInstance().ClearHistory();
    m_canvas->SetSelectedMazeIndex(m_canvas->GetSelectedMazeIndex());
    m_selectedBox = -1;
    m_canvas->SetPuzzleSelectedBox(-1);

    m_isDirty = false;
    UpdateTitleDirtyState();
    RefreshAllUI();
    if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
    m_canvas->Refresh(false);
}
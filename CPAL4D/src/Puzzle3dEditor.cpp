#include "Puzzle3dEditor.h"
#include "Puzzle3dEncoder.h"
#include "RomCanvas.h"
#include "ProjectManager.h"
#include "GlobalHistory.h"
#include <wx/msgdlg.h>
#include <wx/imaglist.h>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <map>

// Undo/redo command wrapping full Puzzle3dEditor state snapshots (INI config, active screen, selected slot).
class Puzzle3dEditCommand : public ICommand {
private:
    std::string m_desc;
    std::function<void()> m_undo;
    std::function<void()> m_redo;
public:
    Puzzle3dEditCommand(std::string desc, std::function<void()> undo, std::function<void()> redo)
        : m_desc(std::move(desc)), m_undo(std::move(undo)), m_redo(std::move(redo)) {}
    void Execute() override { if (m_redo) m_redo(); }
    void Undo() override { if (m_undo) m_undo(); }
    std::string GetModuleName() const override { return "ROM Editor"; }
    std::string GetDescription() const override { return m_desc; }
};

// ============================================================================
// Construction & Sequence Validation Rules
// ============================================================================

Puzzle3dEditor::Puzzle3dEditor(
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
        m_panel = new P_MiniGamePuzzle3dPanel(m_toolsContainer);
        m_panel->PBTN_BitmapRotateLeft->SetBitmap(wxBitmapBundle::FromSVGFile("resource/icons/rotate_left.svg", wxSize(20, 20)));
        m_panel->PBTN_BitmapRotateRight->SetBitmap(wxBitmapBundle::FromSVGFile("resource/icons/rotate_right.svg", wxSize(20, 20)));
        m_panel->Hide();
        BindPanelEvents();
    }
}

Puzzle3dEditor::~Puzzle3dEditor() {}

// The 3x3x3 cube's central vertical axis (floor 1: #4, floor 2: #13, floor 3: #22) is hardcoded as a static core.
bool Puzzle3dEditor::IsCenterPillar(int slot) {
    return slot == 4 || slot == 13 || slot == 22;
}

// Returns the slot index if frameId is already placed elsewhere in the 27-slot sequence, or -1 if unique.
int Puzzle3dEditor::FindDuplicateFrameSlot(const Puzzle3dScreenDef& scr, int frameId, int ignoreSlot) {
    if (frameId < 0) return -1;
    for (int i = 0; i < static_cast<int>(scr.sequence.size()); ++i) {
        if (i != ignoreSlot && scr.sequence[i] == frameId) return i;
    }
    return -1;
}

void Puzzle3dEditor::ShowCenterPillarLockedPopup() const {
    wxMessageBox(
        L"Středový pilíř (sloty #4, #13 a #22) je v enginu pevně uzamčen!\n\n"
        L"Tyto 3 sloty tvoří statické jádro modelu a nelze je měnit, prohazovat ani mazat (jinak hra spadne).",
        L"Uzamčený středový pilíř",
        wxOK | wxICON_WARNING
    );
}

void Puzzle3dEditor::ShowDuplicateFramePopup(int frameId, int existingSlot) const {
    wxMessageBox(
        wxString::Format(
            L"Dílek s Frame ID %d už je umístěn ve slotu #%d!\n\n"
            L"Engine vyžaduje, aby každý dílek v sekvenci byl unikátní (pouze -1 může být vícekrát), "
            L"jinak je úroveň ve hře neřešitelná.\n\n"
            L"Pro prohození dvou existujících dílků použijte nástroj Výměna (S).",
            frameId, existingSlot
        ),
        L"Duplicitní dílek",
        wxOK | wxICON_WARNING
    );
}

// Validates all screens before saving: exact 27-slot length, non-empty center pillar, and no duplicate frame IDs.
bool Puzzle3dEditor::ValidateBeforeSave() const {
    if (!m_canvas) return false;
    const auto& cfg = m_canvas->GetPuzzle3dConfig();

    for (const auto& scrId : cfg.screenOrder) {
        auto it = cfg.screens.find(scrId);
        if (it == cfg.screens.end()) continue;
        const auto& scr = it->second;

        if (scr.sequence.size() != 27) {
            wxMessageBox(
                wxString::Format(L"Úroveň '%s' nemá přesně 27 slotů (má %zu).", scrId, scr.sequence.size()),
                L"Chyba validace", wxOK | wxICON_ERROR
            );
            return false;
        }

        if (scr.sequence[4] < 0 || scr.sequence[13] < 0 || scr.sequence[22] < 0) {
            wxMessageBox(
                wxString::Format(L"Úroveň '%s' má prázdný středový pilíř (slot #4, #13 nebo #22 je -1)!", scrId),
                L"Chyba validace", wxOK | wxICON_ERROR
            );
            return false;
        }

        std::map<int, int> seen;
        for (int i = 0; i < 27; ++i) {
            int val = scr.sequence[i];
            if (val < 0) continue;
            if (seen.count(val)) {
                wxMessageBox(
                    wxString::Format(
                        L"Úroveň '%s' obsahuje duplicitní Frame ID %d (sloty #%d a #%d)!\n\n"
                        L"Opravte prosím duplicity před uložením, jinak bude úroveň neřešitelná.",
                        scrId, val, seen[val], i
                    ),
                    L"Chyba validace", wxOK | wxICON_ERROR
                );
                return false;
            }
            seen[val] = i;
        }
    }
    return true;
}

// ============================================================================
// Active Screen Accessors, Snapshots & History
// ============================================================================

Puzzle3dScreenDef* Puzzle3dEditor::GetActiveScreen() {
    if (!m_canvas) return nullptr;
    auto& cfg = m_canvas->GetPuzzle3dConfigMutable();
    std::string key = m_canvas->GetPuzzle3dSelectedScreen();
    auto it = cfg.screens.find(key);
    return (it != cfg.screens.end()) ? &it->second : nullptr;
}

const Puzzle3dScreenDef* Puzzle3dEditor::GetActiveScreen() const {
    if (!m_canvas) return nullptr;
    const auto& cfg = m_canvas->GetPuzzle3dConfig();
    std::string key = m_canvas->GetPuzzle3dSelectedScreen();
    auto it = cfg.screens.find(key);
    return (it != cfg.screens.end()) ? &it->second : nullptr;
}

Puzzle3dEditor::Puzzle3dSnapshot Puzzle3dEditor::CaptureSnapshot() const {
    Puzzle3dSnapshot snap;
    if (m_canvas) {
        snap.cfg = m_canvas->GetPuzzle3dConfig();
        snap.selectedScreen = m_canvas->GetPuzzle3dSelectedScreen();
    }
    snap.selectedSlot = m_selectedSlot;
    return snap;
}

void Puzzle3dEditor::ApplySnapshot(const Puzzle3dSnapshot& snap) {
    if (!m_canvas) return;
    m_canvas->GetPuzzle3dConfigMutable() = snap.cfg;
    m_canvas->SetPuzzle3dSelectedScreen(snap.selectedScreen);
    m_selectedSlot = snap.selectedSlot;
    m_swapFirstSlot = -1;
    m_canvas->SetPuzzle3dSwapFirstSlot(-1);
    m_canvas->SetPuzzle3dSelectedSlot(m_selectedSlot);
    MarkDirty();
    RefreshAllUI();
    PopulateContentBrowser();
    if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
    m_canvas->Refresh(false);
}

void Puzzle3dEditor::PushHistory(const std::string& desc, const Puzzle3dSnapshot& before, const Puzzle3dSnapshot& after) {
    MarkDirty();
    GlobalHistory::GetInstance().AddCommand(std::make_shared<Puzzle3dEditCommand>(
        desc,
        [this, before]() { ApplySnapshot(before); },
        [this, after]() { ApplySnapshot(after); }
    ));
}

void Puzzle3dEditor::MarkDirty() {
    m_isDirty = true;
    UpdateTitleDirtyState();
}

void Puzzle3dEditor::UpdateTitleDirtyState() {
    if (!m_editorTitle) return;
    wxString label = m_editorTitle->GetLabel();
    if (m_isDirty) {
        if (!label.EndsWith(" *")) m_editorTitle->SetLabel(label + " *");
    }
    else {
        if (label.EndsWith(" *")) m_editorTitle->SetLabel(label.Left(label.Length() - 2));
    }
}

// ============================================================================
// Edit Mode, Camera/Tool Controls & Bulk Slot Actions
// ============================================================================

void Puzzle3dEditor::EnterEditMode() {
    if (!m_canvas || !m_panel || !m_toolsContainer) return;
    if (!m_canvas->GetPuzzle3dConfig().isPuzzle3d) return;

    m_isActive = true;
    m_selectedSlot = -1;
    m_swapFirstSlot = -1;
    m_selectedCbPieceId = 0;

    m_canvas->SetPuzzle3dEditMode(true);
    m_canvas->SetPuzzle3dToolMode(0);
    m_canvas->SetPuzzle3dSelectedSlot(-1);
    m_canvas->SetPuzzle3dHoveredSlot(-1);
    m_canvas->SetPuzzle3dSwapFirstSlot(-1);
    m_canvas->SetPuzzle3dFloorFilter(0);
    m_canvas->cb_OnPuzzle3dCanvasAction = [this](float wx, float wy, bool isRight) {
        OnCanvasAction(wx, wy, isRight);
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

    if (m_statusBar) {
        m_statusBar->SetStatusText(L"Puzzle 3D Editor (V: Výběr | B: Štětec | S: Výměna | E: Guma | Q/R: Otočit | D: Debug | Ctrl+G: Mřížka).");
    }
}

void Puzzle3dEditor::ExitEditMode() {
    if (!m_isActive) return;
    m_isActive = false;
    if (m_canvas) {
        m_canvas->cb_OnPuzzle3dCanvasAction = nullptr;
        m_canvas->SetPuzzle3dSelectedSlot(-1);
        m_canvas->SetPuzzle3dHoveredSlot(-1);
        m_canvas->SetPuzzle3dSwapFirstSlot(-1);
        m_canvas->SetPuzzle3dFloorFilter(0);
        m_canvas->SetPuzzle3dEditMode(false);
        m_canvas->Refresh(false);
    }
    if (m_panel) m_panel->Hide();
    if (cb_OnExitMinigameEdit) cb_OnExitMinigameEdit();
}

void Puzzle3dEditor::SetToolMode(int mode) {
    if (!m_canvas) return;
    m_swapFirstSlot = -1;
    m_canvas->SetPuzzle3dSwapFirstSlot(-1);
    m_canvas->SetPuzzle3dToolMode(mode);

    // Automatically reveal the ghost grid when switching to Brush mode so empty slots are clickable
    if (mode == 1 && !m_canvas->GetPuzzle3dShowGhostGrid()) {
        m_canvas->SetPuzzle3dShowGhostGrid(true);
    }
}

void Puzzle3dEditor::RotateCamera(int delta) {
    if (!m_canvas) return;
    int rot = (m_canvas->GetPuzzle3dViewRotation() + delta + 4) % 4;
    m_canvas->SetPuzzle3dViewRotation(rot);
    SyncRotationDropdown();
    if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
}

void Puzzle3dEditor::ToggleDebug() { if (m_canvas) m_canvas->SetPuzzle3dShowLabels(!m_canvas->GetPuzzle3dShowLabels()); }
void Puzzle3dEditor::ToggleGrid() { if (m_canvas) m_canvas->SetPuzzle3dShowGhostGrid(!m_canvas->GetPuzzle3dShowGhostGrid()); }
void Puzzle3dEditor::ToggleRulers() { if (m_canvas) m_canvas->SetPuzzle3dShowRulers(!m_canvas->GetPuzzle3dShowRulers()); }

void Puzzle3dEditor::ClearSelectedSlot() {
    Puzzle3dScreenDef* scr = GetActiveScreen();
    if (!scr || m_selectedSlot < 0 || m_selectedSlot >= static_cast<int>(scr->sequence.size())) return;
    if (IsCenterPillar(m_selectedSlot)) { ShowCenterPillarLockedPopup(); return; }
    if (scr->sequence[m_selectedSlot] == -1) return;

    Puzzle3dSnapshot before = CaptureSnapshot();
    scr->sequence[m_selectedSlot] = -1;

    PushHistory("Vyprázdnění slotu Puzzle 3D", before, CaptureSnapshot());
    RefreshSlotsList();
    RefreshSelectedSlotFields();
    if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
    m_canvas->Refresh(false);
}

// Fills all 27 slots with sequential 4-angle piece base frames (0, 4, 8, ..., 104).
void Puzzle3dEditor::FillDefaultSequence() {
    Puzzle3dScreenDef* scr = GetActiveScreen();
    if (!scr) return;
    Puzzle3dSnapshot before = CaptureSnapshot();
    scr->sequence.resize(27);
    for (int i = 0; i < 27; ++i) scr->sequence[i] = i * 4;

    PushHistory("Výchozí sekvence Puzzle 3D (0..104)", before, CaptureSnapshot());
    RefreshSlotsList();
    RefreshSelectedSlotFields();
    if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
    m_canvas->Refresh(false);
}

// Clears all 24 outer slots to -1 while preserving the 3 locked center pillar slots (#4=16, #13=52, #22=88).
void Puzzle3dEditor::ClearAllSlots() {
    Puzzle3dScreenDef* scr = GetActiveScreen();
    if (!scr) return;
    Puzzle3dSnapshot before = CaptureSnapshot();
    scr->sequence.assign(27, -1);
    scr->sequence[4] = 16;
    scr->sequence[13] = 52;
    scr->sequence[22] = 88;

    PushHistory("Vyprázdnění vnějších slotů Puzzle 3D", before, CaptureSnapshot());
    RefreshSlotsList();
    RefreshSelectedSlotFields();
    if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
    m_canvas->Refresh(false);
}

// ============================================================================
// Content Browser & Canvas Interaction
// ============================================================================

// Populates the Content Browser with every 4th GFX frame (each 3D piece has 4 rotational views).
void Puzzle3dEditor::PopulateContentBrowser() {
    if (!m_contentBrowser || !m_canvas) return;
    m_contentBrowser->DeleteAllItems();

    const auto& imgs = m_canvas->GetPuzzle3dGfxImages();
    if (imgs.empty()) return;

    wxImageList* il = new wxImageList(96, 96, true);
    int itemIdx = 0;
    for (size_t f = 0; f < imgs.size(); f += 4) {
        const wxImage& src = imgs[f];
        if (!src.IsOk()) continue;

        float scale = std::min(96.0f / static_cast<float>(src.GetWidth()), 96.0f / static_cast<float>(src.GetHeight()));
        if (scale > 1.0f) scale = 1.0f;
        int nw = std::max(1, static_cast<int>(src.GetWidth() * scale));
        int nh = std::max(1, static_cast<int>(src.GetHeight() * scale));
        wxImage scaled = (scale < 1.0f) ? src.Scale(nw, nh, wxIMAGE_QUALITY_HIGH) : src;

        wxImage pad(96, 96, true);
        pad.InitAlpha();
        std::memset(pad.GetAlpha(), 0, 96 * 96);
        pad.Paste(scaled, (96 - nw) / 2, (96 - nh) / 2);
        il->Add(wxBitmap(pad));

        wxListItem li;
        li.SetId(itemIdx);
        li.SetImage(itemIdx);
        li.SetData(static_cast<long>(f));
        li.SetText(wxString::Format("Dílek #%02d (Fr %zu)", itemIdx, f));
        m_contentBrowser->InsertItem(li);
        itemIdx++;
    }
    m_contentBrowser->AssignImageList(il, wxIMAGE_LIST_NORMAL);
}

void Puzzle3dEditor::OnContentBrowserItemSelected(long itemIndex) {
    if (!m_contentBrowser || itemIndex < 0) return;
    m_selectedCbPieceId = static_cast<int>(m_contentBrowser->GetItemData(itemIndex));
    if (m_statusBar) m_statusBar->SetStatusText(wxString::Format(L"Vybrán dílek pro štětec: Frame %d", m_selectedCbPieceId));
    if (m_canvas) m_canvas->SetFocus();
}

void Puzzle3dEditor::OnCanvasAction(float worldX, float worldY, bool isRightClick) {
    if (!m_canvas) return;
    int tool = m_canvas->GetPuzzle3dToolMode();

    if (isRightClick) {
        m_swapFirstSlot = -1;
        m_canvas->SetPuzzle3dSwapFirstSlot(-1);
        m_selectedSlot = -1;
        m_canvas->SetPuzzle3dSelectedSlot(-1);
        if (tool != 0) m_canvas->SetPuzzle3dToolMode(0);
        RefreshSlotsList();
        RefreshSelectedSlotFields();
        return;
    }

    int slot = m_canvas->HitTestPuzzle3dSlot(worldX, worldY);
    Puzzle3dScreenDef* scr = GetActiveScreen();

    // Mode 0: Select slot
    if (tool == 0) {
        m_selectedSlot = slot;
        m_canvas->SetPuzzle3dSelectedSlot(slot);
        RefreshSlotsList();
        RefreshSelectedSlotFields();
        return;
    }

    if (!scr || slot < 0 || slot >= static_cast<int>(scr->sequence.size())) return;

    // Mode 1: Brush (assign selected Content Browser piece to clicked slot)
    if (tool == 1) {
        if (IsCenterPillar(slot)) { ShowCenterPillarLockedPopup(); return; }
        int dupSlot = FindDuplicateFrameSlot(*scr, m_selectedCbPieceId, slot);
        if (dupSlot >= 0) { ShowDuplicateFramePopup(m_selectedCbPieceId, dupSlot); return; }
        if (scr->sequence[slot] == m_selectedCbPieceId) return;

        Puzzle3dSnapshot before = CaptureSnapshot();
        scr->sequence[slot] = m_selectedCbPieceId;
        m_selectedSlot = slot;
        m_canvas->SetPuzzle3dSelectedSlot(slot);

        PushHistory(wxString::Format("Umístění dílku Fr %d do slotu #%d", m_selectedCbPieceId, slot).ToStdString(), before, CaptureSnapshot());
        RefreshSlotsList();
        RefreshSelectedSlotFields();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh(false);
        return;
    }

    // Mode 2: Swap (two-click swap between slot A and slot B)
    if (tool == 2) {
        if (IsCenterPillar(slot)) { ShowCenterPillarLockedPopup(); return; }
        if (m_swapFirstSlot < 0) {
            m_swapFirstSlot = slot;
            m_canvas->SetPuzzle3dSwapFirstSlot(slot);
            if (m_statusBar) m_statusBar->SetStatusText(wxString::Format(L"Výměna: vybrán první slot #%d — klikněte na druhý slot.", slot));
        }
        else if (m_swapFirstSlot == slot) {
            m_swapFirstSlot = -1;
            m_canvas->SetPuzzle3dSwapFirstSlot(-1);
        }
        else {
            Puzzle3dSnapshot before = CaptureSnapshot();
            std::swap(scr->sequence[m_swapFirstSlot], scr->sequence[slot]);
            int first = m_swapFirstSlot;
            m_swapFirstSlot = -1;
            m_canvas->SetPuzzle3dSwapFirstSlot(-1);
            m_selectedSlot = slot;
            m_canvas->SetPuzzle3dSelectedSlot(slot);

            PushHistory(wxString::Format("Výměna slotů #%d <-> #%d", first, slot).ToStdString(), before, CaptureSnapshot());
            RefreshSlotsList();
            RefreshSelectedSlotFields();
            if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
            m_canvas->Refresh(false);
        }
        return;
    }

    // Mode 3: Erase (clear slot to -1)
    if (tool == 3) {
        if (IsCenterPillar(slot)) { ShowCenterPillarLockedPopup(); return; }
        if (scr->sequence[slot] == -1) return;

        Puzzle3dSnapshot before = CaptureSnapshot();
        scr->sequence[slot] = -1;
        m_selectedSlot = slot;
        m_canvas->SetPuzzle3dSelectedSlot(slot);

        PushHistory(wxString::Format("Smazání slotu #%d", slot).ToStdString(), before, CaptureSnapshot());
        RefreshSlotsList();
        RefreshSelectedSlotFields();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh(false);
    }
}

// ============================================================================
// Panel Event Bindings & UI Refresh
// ============================================================================

void Puzzle3dEditor::BindPanelEvents() {
    if (!m_panel) return;

    m_panel->Btn_BackToRom->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { ExitEditMode(); });

    // --- Screen (level) selection & CRUD (max 3 levels) ---
    m_panel->ChC_LevelSelect->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        wxString selName = m_panel->ChC_LevelSelect->GetStringSelection();
        if (!selName.IsEmpty()) {
            m_canvas->SetPuzzle3dSelectedScreen(selName.ToStdString());
            m_selectedSlot = -1;
            m_swapFirstSlot = -1;
            m_canvas->SetPuzzle3dSelectedSlot(-1);
            m_canvas->SetPuzzle3dSwapFirstSlot(-1);
            RefreshAllUI();
            PopulateContentBrowser();
            if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        }
        });

    m_panel->Btn_AddLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        auto& cfg = m_canvas->GetPuzzle3dConfigMutable();
        if (cfg.screenOrder.size() >= 3) {
            wxMessageBox(L"Minihra Puzzle 3D podporuje maximálně 3 úrovně!", L"Limit úrovní", wxOK | wxICON_WARNING);
            return;
        }
        Puzzle3dSnapshot before = CaptureSnapshot();
        int num = static_cast<int>(cfg.screenOrder.size()) + 1;
        std::string newId = "p3d_" + std::to_string(num);
        while (cfg.screens.count(newId)) newId = "p3d_" + std::to_string(++num);

        Puzzle3dScreenDef scr;
        if (const Puzzle3dScreenDef* cur = GetActiveScreen()) { scr.gfxFile = cur->gfxFile; scr.video = cur->video; }
        scr.id = newId;
        scr.sequence.resize(27);
        for (int i = 0; i < 27; ++i) scr.sequence[i] = i * 4;

        cfg.screens[newId] = scr;
        cfg.screenOrder.push_back(newId);
        m_canvas->SetPuzzle3dSelectedScreen(newId);
        m_selectedSlot = -1;

        PushHistory("Přidání úrovně Puzzle 3D: " + newId, before, CaptureSnapshot());
        RefreshAllUI();
        PopulateContentBrowser();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        });

    m_panel->Btn_DuplicateLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        auto& cfg = m_canvas->GetPuzzle3dConfigMutable();
        if (cfg.screenOrder.size() >= 3) {
            wxMessageBox(L"Minihra Puzzle 3D podporuje maximálně 3 úrovně!", L"Limit úrovní", wxOK | wxICON_WARNING);
            return;
        }
        const Puzzle3dScreenDef* cur = GetActiveScreen();
        if (!cur) return;

        Puzzle3dSnapshot before = CaptureSnapshot();
        int num = 1;
        std::string newId = cur->id + "_copy";
        while (cfg.screens.count(newId)) newId = cur->id + "_copy" + std::to_string(++num);

        Puzzle3dScreenDef copy = *cur;
        copy.id = newId;
        cfg.screens[newId] = copy;
        cfg.screenOrder.push_back(newId);
        m_canvas->SetPuzzle3dSelectedScreen(newId);
        m_selectedSlot = -1;

        PushHistory("Duplikování úrovně Puzzle 3D: " + newId, before, CaptureSnapshot());
        RefreshAllUI();
        PopulateContentBrowser();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        });

    m_panel->Btn_RemoveLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        auto& cfg = m_canvas->GetPuzzle3dConfigMutable();
        if (cfg.screenOrder.size() <= 1) {
            wxMessageBox(L"Nelze smazat poslední úroveň Puzzle 3D!", L"Upozornění", wxOK | wxICON_WARNING);
            return;
        }
        std::string curKey = m_canvas->GetPuzzle3dSelectedScreen();
        if (!cfg.screens.count(curKey)) return;

        Puzzle3dSnapshot before = CaptureSnapshot();
        cfg.screens.erase(curKey);
        cfg.screenOrder.erase(std::remove(cfg.screenOrder.begin(), cfg.screenOrder.end(), curKey), cfg.screenOrder.end());
        m_canvas->SetPuzzle3dSelectedScreen(cfg.screenOrder[0]);
        m_selectedSlot = -1;

        PushHistory("Smazání úrovně Puzzle 3D: " + curKey, before, CaptureSnapshot());
        RefreshAllUI();
        PopulateContentBrowser();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        });

    // --- Camera rotation, floor filter & bulk actions ---
    m_panel->PBTN_BitmapRotateLeft->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { RotateCamera(-1); });
    m_panel->PBTN_BitmapRotateRight->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { RotateCamera(1); });

    m_panel->ChC_Rotation->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        int sel = m_panel->ChC_Rotation->GetSelection();
        if (sel >= 0 && sel < 4) {
            m_canvas->SetPuzzle3dViewRotation(sel);
            if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        }
        });

    m_panel->ChC_Filter->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        int sel = m_panel->ChC_Filter->GetSelection();
        if (sel >= 0 && sel <= 3) m_canvas->SetPuzzle3dFloorFilter(sel);
        });

    m_panel->Btn_ClearSlot->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { ClearSelectedSlot(); });
    m_panel->Btn_FillDefault->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { FillDefaultSequence(); });
    m_panel->Btn_ClearAll->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { ClearAllSlots(); });

    // --- Slot list & numeric frame override ---
    m_panel->LstB_Pieces->Bind(wxEVT_LISTBOX, [this](wxCommandEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        int sel = m_panel->LstB_Pieces->GetSelection();
        if (sel != wxNOT_FOUND) {
            m_selectedSlot = sel;
            m_canvas->SetPuzzle3dSelectedSlot(sel);
            RefreshSelectedSlotFields();
        }
        });

    m_panel->SpnCtrl_GfxSlot->Bind(wxEVT_SPINCTRL, [this](wxSpinEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        Puzzle3dScreenDef* scr = GetActiveScreen();
        if (!scr || m_selectedSlot < 0 || m_selectedSlot >= static_cast<int>(scr->sequence.size())) return;

        int val = m_panel->SpnCtrl_GfxSlot->GetValue();
        if (scr->sequence[m_selectedSlot] == val) return;

        if (IsCenterPillar(m_selectedSlot)) {
            m_isUpdatingUI = true; m_panel->SpnCtrl_GfxSlot->SetValue(scr->sequence[m_selectedSlot]); m_isUpdatingUI = false;
            ShowCenterPillarLockedPopup();
            return;
        }

        int dupSlot = FindDuplicateFrameSlot(*scr, val, m_selectedSlot);
        if (dupSlot >= 0) {
            m_isUpdatingUI = true; m_panel->SpnCtrl_GfxSlot->SetValue(scr->sequence[m_selectedSlot]); m_isUpdatingUI = false;
            ShowDuplicateFramePopup(val, dupSlot);
            return;
        }

        Puzzle3dSnapshot before = CaptureSnapshot();
        scr->sequence[m_selectedSlot] = val;
        PushHistory("Změna slotu Puzzle 3D", before, CaptureSnapshot());
        RefreshSlotsList();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh(false);
        });

    // --- GFX & video file fields ---
    auto commitGfx = [this]() {
        if (m_isUpdatingUI || !m_canvas) return;
        Puzzle3dScreenDef* scr = GetActiveScreen();
        if (!scr) return;
        std::string newPath = m_panel->TxtCtrl_GFXFile->GetValue().ToStdString();
        if (scr->gfxFile == newPath) return;

        Puzzle3dSnapshot before = CaptureSnapshot();
        scr->gfxFile = newPath;
        m_canvas->SetPuzzle3dSelectedScreen(scr->id);
        PushHistory("Změna gfxfile Puzzle 3D", before, CaptureSnapshot());
        RefreshPropertiesGrid();
        PopulateContentBrowser();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        };
    m_panel->TxtCtrl_GFXFile->Bind(wxEVT_TEXT_ENTER, [commitGfx](wxCommandEvent&) { commitGfx(); });
    m_panel->TxtCtrl_GFXFile->Bind(wxEVT_KILL_FOCUS, [commitGfx](wxFocusEvent& e) { commitGfx(); e.Skip(); });

    auto commitVideo = [this]() {
        if (m_isUpdatingUI || !m_canvas) return;
        Puzzle3dScreenDef* scr = GetActiveScreen();
        if (!scr) return;
        std::string newVid = m_panel->TxtCtrl_VideoFile->GetValue().ToStdString();
        if (scr->video == newVid) return;

        Puzzle3dSnapshot before = CaptureSnapshot();
        scr->video = newVid;
        PushHistory("Změna videa Puzzle 3D", before, CaptureSnapshot());
        RefreshPropertiesGrid();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        };
    m_panel->TxtCtrl_VideoFile->Bind(wxEVT_TEXT_ENTER, [commitVideo](wxCommandEvent&) { commitVideo(); });
    m_panel->TxtCtrl_VideoFile->Bind(wxEVT_KILL_FOCUS, [commitVideo](wxFocusEvent& e) { commitVideo(); e.Skip(); });

    m_panel->PG_FilesAndProperties->Bind(wxEVT_PG_CHANGED, [this](wxPropertyGridEvent& e) {
        if (m_isUpdatingUI || !m_canvas) return;
        Puzzle3dScreenDef* scr = GetActiveScreen();
        wxPGProperty* prop = e.GetProperty();
        if (!scr || !prop) return;

        std::string key = prop->GetName().ToStdString();
        Puzzle3dSnapshot before = CaptureSnapshot();
        bool reload = false;
        if (key == "gfxfile") { scr->gfxFile = prop->GetValueAsString().ToStdString(); reload = true; }
        else if (key == "video") { scr->video = prop->GetValueAsString().ToStdString(); }

        if (reload) m_canvas->SetPuzzle3dSelectedScreen(scr->id);
        PushHistory("Změna vlastnosti Puzzle 3D: " + key, before, CaptureSnapshot());
        RefreshAllUI();
        if (reload) PopulateContentBrowser();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        });
}

void Puzzle3dEditor::SyncRotationDropdown() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;
    int rot = m_canvas->GetPuzzle3dViewRotation();
    if (rot >= 0 && rot < static_cast<int>(m_panel->ChC_Rotation->GetCount())) m_panel->ChC_Rotation->SetSelection(rot);
    m_isUpdatingUI = false;
}

void Puzzle3dEditor::RefreshAllUI() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;

    const auto& cfg = m_canvas->GetPuzzle3dConfig();
    std::string fname = cfg.masterIniPath.empty() ? "cdromek.ini" : cfg.masterIniPath.filename().string();
    m_panel->Txt_ActiveFileTitle->SetLabel(wxString::Format(L"Aktivní soubor: %s", fname));

    if (const Puzzle3dScreenDef* scr = GetActiveScreen()) {
        m_panel->TxtCtrl_GFXFile->SetValue(scr->gfxFile);
        m_panel->TxtCtrl_VideoFile->SetValue(scr->video);
    }
    m_panel->ChC_Filter->SetSelection(m_canvas->GetPuzzle3dFloorFilter());

    m_isUpdatingUI = false;
    SyncRotationDropdown();
    RefreshLevelDropdown();
    RefreshSlotsList();
    RefreshSelectedSlotFields();
    RefreshPropertiesGrid();
}

void Puzzle3dEditor::RefreshLevelDropdown() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;
    m_panel->ChC_LevelSelect->Clear();

    const auto& cfg = m_canvas->GetPuzzle3dConfig();
    std::string active = m_canvas->GetPuzzle3dSelectedScreen();
    int selIdx = 0;
    for (size_t i = 0; i < cfg.screenOrder.size(); ++i) {
        m_panel->ChC_LevelSelect->Append(cfg.screenOrder[i]);
        if (cfg.screenOrder[i] == active) selIdx = static_cast<int>(i);
    }
    if (m_panel->ChC_LevelSelect->GetCount() > 0) m_panel->ChC_LevelSelect->SetSelection(selIdx);
    m_isUpdatingUI = false;
}

void Puzzle3dEditor::RefreshSlotsList() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;

    int topItem = m_panel->LstB_Pieces->GetTopItem();
    m_panel->LstB_Pieces->Freeze();
    m_panel->LstB_Pieces->Clear();

    if (const Puzzle3dScreenDef* scr = GetActiveScreen()) {
        wxArrayString items;
        items.Alloc(scr->sequence.size());
        for (size_t i = 0; i < scr->sequence.size(); ++i) {
            int floor = static_cast<int>(i) / 9 + 1;
            int val = scr->sequence[i];
            wxString lockTag = IsCenterPillar(static_cast<int>(i)) ? L" [Pilíř]" : L"";
            if (val < 0) items.Add(wxString::Format(L"Slot #%02zu [Patro %d]%s — Prázdno (-1)", i, floor, lockTag));
            else items.Add(wxString::Format(L"Slot #%02zu [Patro %d]%s — Frame %d", i, floor, lockTag, val));
        }
        if (!items.IsEmpty()) m_panel->LstB_Pieces->Append(items);
        if (m_selectedSlot >= 0 && m_selectedSlot < static_cast<int>(scr->sequence.size())) m_panel->LstB_Pieces->SetSelection(m_selectedSlot);
        if (topItem >= 0 && topItem < static_cast<int>(scr->sequence.size())) m_panel->LstB_Pieces->SetFirstItem(topItem);
    }

    m_panel->LstB_Pieces->Thaw();
    m_isUpdatingUI = false;
}

void Puzzle3dEditor::RefreshSelectedSlotFields() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;

    const Puzzle3dScreenDef* scr = GetActiveScreen();
    bool hasSel = (scr && m_selectedSlot >= 0 && m_selectedSlot < static_cast<int>(scr->sequence.size()));
    bool locked = hasSel && IsCenterPillar(m_selectedSlot);
    m_panel->SpnCtrl_GfxSlot->Enable(hasSel && !locked);
    m_panel->Btn_ClearSlot->Enable(hasSel && !locked);

    if (hasSel) m_panel->SpnCtrl_GfxSlot->SetValue(scr->sequence[m_selectedSlot]);
    m_isUpdatingUI = false;
}

void Puzzle3dEditor::RefreshPropertiesGrid() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;
    wxPropertyGrid* pg = m_panel->PG_FilesAndProperties;
    pg->Clear();

    if (const Puzzle3dScreenDef* scr = GetActiveScreen()) {
        wxPGProperty* cat = pg->Append(new wxPropertyCategory(L"Soubory úrovně", "p3d_cat_lvl"));
        pg->AppendIn(cat, new wxStringProperty("gfxfile", "gfxfile", scr->gfxFile));
        pg->AppendIn(cat, new wxStringProperty("video", "video", scr->video));
    }
    m_isUpdatingUI = false;
}

// ============================================================================
// Save & Revert
// ============================================================================

bool Puzzle3dEditor::SilentSave() {
    if (!m_projectManager || !m_canvas) return false;
    const auto& cfg = m_canvas->GetPuzzle3dConfig();

    std::string relPath = "Exported-cdromek.res/" + (cfg.masterIniPath.empty() ? std::string("cdromek.ini") : cfg.masterIniPath.filename().string());
    std::filesystem::path origPath = m_projectManager->GetOriginalFilePath(relPath);
    std::filesystem::path editedPath = m_projectManager->GetEditedFilePath(relPath);

    if (Puzzle3dEncoder::SaveMasterIni(cfg, origPath, editedPath)) {
        std::ifstream in(editedPath, std::ios::binary);
        std::ostringstream ss; ss << in.rdbuf();
        m_projectManager->SaveIniModification(relPath, ss.str());

        m_isDirty = false;
        UpdateTitleDirtyState();
        return true;
    }
    return false;
}

bool Puzzle3dEditor::Save() {
    if (!m_isDirty) {
        wxMessageBox(L"Nejsou k dispozici žádné neuložené změny.", L"Info", wxOK | wxICON_INFORMATION);
        return true;
    }
    if (!ValidateBeforeSave()) return false;

    if (SilentSave()) {
        if (m_statusBar) m_statusBar->SetStatusText(L"Minihra Puzzle 3D byla úspěšně uložena.");
        wxMessageBox(L"Změny v minihře Puzzle 3D byly úspěšně uloženy!", L"Uloženo", wxOK | wxICON_INFORMATION);
        return true;
    }
    return false;
}

void Puzzle3dEditor::RevertChanges() {
    if (!m_projectManager || !m_canvas) return;
    if (wxMessageBox(L"Opravdu chcete obnovit původní nastavení minihry Puzzle 3D a zahodit úpravy?",
        L"Obnovit původní soubor", wxYES_NO | wxICON_WARNING) != wxYES) return;

    const auto& cfg = m_canvas->GetPuzzle3dConfig();
    std::string relPath = "Exported-cdromek.res/" + (cfg.masterIniPath.empty() ? std::string("cdromek.ini") : cfg.masterIniPath.filename().string());
    m_projectManager->ClearIniModifications(relPath);
    std::filesystem::path editedPath = m_projectManager->GetEditedFilePath(relPath);
    if (std::filesystem::exists(editedPath)) { std::error_code ec; std::filesystem::remove(editedPath, ec); }

    GlobalHistory::GetInstance().ClearHistory();
    m_canvas->SetSelectedMazeIndex(m_canvas->GetSelectedMazeIndex());
    m_selectedSlot = -1;
    m_swapFirstSlot = -1;
    m_canvas->SetPuzzle3dSelectedSlot(-1);
    m_canvas->SetPuzzle3dSwapFirstSlot(-1);

    m_isDirty = false;
    UpdateTitleDirtyState();
    RefreshAllUI();
    PopulateContentBrowser();
    if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
    m_canvas->Refresh(false);
}
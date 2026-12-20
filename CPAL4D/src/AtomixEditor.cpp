#include "AtomixEditor.h"
#include "AtomixEncoder.h"
#include "RomCanvas.h"
#include "ProjectManager.h"
#include "GlobalHistory.h"
#include "MinigameUtils.h"
#include <wx/msgdlg.h>
#include <wx/imaglist.h>
#include <wx/dcmemory.h>
#include <wx/graphics.h>
#include <fstream>
#include <sstream>
#include <queue>
#include <cmath>
#include <algorithm>
#include <set>

// Undo/redo command wrapping full AtomixEditor state snapshots.
class AtomixEditCommand : public ICommand {
private:
    std::string m_desc;
    std::function<void()> m_undo;
    std::function<void()> m_redo;
public:
    AtomixEditCommand(std::string desc, std::function<void()> undo, std::function<void()> redo)
        : m_desc(std::move(desc)), m_undo(std::move(undo)), m_redo(std::move(redo)) {}
    void Execute() override { if (m_redo) m_redo(); }
    void Undo() override { if (m_undo) m_undo(); }
    std::string GetModuleName() const override { return "ROM Editor"; }
    std::string GetDescription() const override { return m_desc; }
};

static void ToLowerAsciiAtx(std::string& s) {
    std::transform(s.begin(), s.end(), s.begin(),
        [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
}

// Per-sprite pixel offsets matching MiniAtomix rendering calibration.
static wxRealPoint GetAtomGfxOffset(int gfxId) {
    if (gfxId == 27 || gfxId == 28 || gfxId == 29) return wxRealPoint(0.0, 2.0);
    if (gfxId == 9 || gfxId == 10 || gfxId == 23 || gfxId == 24) return wxRealPoint(0.0, 1.0);
    if (gfxId == 12) return wxRealPoint(0.0, 1.5);
    if (gfxId == 17 || gfxId == 18) return wxRealPoint(0.0, 2.5);
    if (gfxId == 21) return wxRealPoint(-1.0, 0.0);
    if (gfxId == 19 || gfxId == 20) return wxRealPoint(-2.0, 0.0);
    if (gfxId == 25) return wxRealPoint(-4.0, 4.0);
    if (gfxId == 16) return wxRealPoint(0.0, 0.5);
    return wxRealPoint(0.0, 0.0);
}

// Returns true if the atom sprite (gfxId = typ + 9) has a bond connector facing (dx, dy).
static bool AtomHasFoot(int gfxId, int dx, int dy) {
    std::vector<wxPoint> feet;
    auto add = [&](int x, int y) { feet.push_back(wxPoint(x, y)); };
    switch (gfxId) {
    case 9:  add(-1, -1); add(-1, 1); add(1, 0); break;
    case 10: add(1, -1); add(1, 1); add(-1, 0); break;
    case 11: add(1, -1); add(1, 1); add(-1, 0); break;
    case 12: add(0, 1); add(-1, 0); add(1, 0); break;
    case 13: add(0, -1); add(-1, 0); add(1, 0); break;
    case 14: add(-1, 0); add(1, 0); add(0, -1); break;
    case 15: add(1, 0); add(-1, 0); add(0, -1); break;
    case 16: add(-1, 0); add(1, 0); add(0, -1); add(0, 1); break;
    case 17: add(-1, 0); break;
    case 18: add(1, 0); break;
    case 19: add(0, 1); break;
    case 20: add(0, -1); break;
    case 21: add(-1, -1); break;
    case 22: add(1, -1); break;
    case 23: add(1, 1); break;
    case 24: add(-1, 1); break;
    case 25: add(-1, 1); break;
    case 26: add(0, -1); add(-1, 1); add(1, 1); add(0, 1); break;
    case 27: add(1, 0); break;
    case 28: add(-1, 0); break;
    case 29: add(-1, 0); add(1, 0); break;
    case 30: add(1, 0); add(-1, -1); break;
    case 31: add(1, 0); add(0, -1); break;
    }
    for (const auto& f : feet) {
        if (f.x == dx && f.y == dy) return true;
    }
    return false;
}

static wxString GetAtomTypeDescription(int typ, wxString& outDefaultSym) {
    int gfxId = typ + 9;
    switch (gfxId) {
    case 9:  outDefaultSym = "C"; return L"Typ 0 [GFX 9] Červený: SZ, JZ + V";
    case 10: outDefaultSym = "C"; return L"Typ 1 [GFX 10] Červený: SV, JV + Z";
    case 11: outDefaultSym = "C"; return L"Typ 2 [GFX 11] Červený: SV, JV + Z (2)";
    case 12: outDefaultSym = "C"; return L"Typ 3 [GFX 12] Červený: Z, V + J";
    case 13: outDefaultSym = "C"; return L"Typ 4 [GFX 13] Červený: Z, V + S";
    case 14: outDefaultSym = "C"; return L"Typ 5 [GFX 14] Červený: Z=, V + S";
    case 15: outDefaultSym = "C"; return L"Typ 6 [GFX 15] Červený: Z, =V + S";
    case 16: outDefaultSym = "C"; return L"Typ 7 [GFX 16] Červený: 4 vazby (S, J, Z, V)";
    case 17: outDefaultSym = "H"; return L"Typ 8 [GFX 17] Bílý: 1 vazba Doleva (Z)";
    case 18: outDefaultSym = "H"; return L"Typ 9 [GFX 18] Bílý: 1 vazba Doprava (V)";
    case 19: outDefaultSym = "H"; return L"Typ 10 [GFX 19] Bílý: 1 vazba Dolů (J)";
    case 20: outDefaultSym = "H"; return L"Typ 11 [GFX 20] Bílý: 1 vazba Nahoru (S)";
    case 21: outDefaultSym = "H"; return L"Typ 12 [GFX 21] Bílý: 1 vazba SZ";
    case 22: outDefaultSym = "H"; return L"Typ 13 [GFX 22] Bílý: 1 vazba SV";
    case 23: outDefaultSym = "H"; return L"Typ 14 [GFX 23] Bílý: 1 vazba JV";
    case 24: outDefaultSym = "H"; return L"Typ 15 [GFX 24] Bílý: 1 vazba JZ";
    case 25: outDefaultSym = "O"; return L"Typ 16 [GFX 25] Modrý: Dvojná vazba JZ";
    case 26: outDefaultSym = "N"; return L"Typ 17 [GFX 26] Zelený: S, J, JZ, JV";
    case 27: outDefaultSym = "O"; return L"Typ 18 [GFX 27] Modrý: Dvojná vazba Doprava (=V)";
    case 28: outDefaultSym = "O"; return L"Typ 19 [GFX 28] Modrý: Dvojná vazba Doleva (=Z)";
    case 29: outDefaultSym = "O"; return L"Typ 20 [GFX 29] Modrý: 2 vazby (Z, V)";
    case 30: outDefaultSym = "O"; return L"Typ 21 [GFX 30] Modrý: 2 vazby (SZ, V)";
    case 31: outDefaultSym = "O"; return L"Typ 22 [GFX 31] Modrý: 2 vazby (S, V)";
    default: outDefaultSym = "H"; return wxString::Format(L"Typ %d [GFX %d]", typ, gfxId);
    }
}

AtomixEditor::AtomixEditor(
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
        m_panel = new P_MiniGameAtomixPanel(m_toolsContainer);

        if (m_panel->LstCtrl_SolutionList) {
            wxWindow* listParent = m_panel->LstCtrl_SolutionList->GetParent();
            wxSizer* listSizer = m_panel->LstCtrl_SolutionList->GetContainingSizer();

            // 1. Top bar for assigning/unlinking the selected atom in the 4x9 solution matrix
            wxBoxSizer* barSizer = new wxBoxSizer(wxHORIZONTAL);

            m_slotRowChoice = new wxChoice(listParent, wxID_ANY);
            m_slotRowChoice->Append(L"m00 (Řádek 0)");
            m_slotRowChoice->Append(L"m01 (Řádek 1)");
            m_slotRowChoice->Append(L"m02 (Řádek 2)");
            m_slotRowChoice->Append(L"m03 (Řádek 3)");
            m_slotRowChoice->SetSelection(0);

            m_slotColChoice = new wxChoice(listParent, wxID_ANY);
            for (int c = 0; c < 9; ++c) {
                m_slotColChoice->Append(wxString::Format(L"Sloupec %d", c));
            }
            m_slotColChoice->SetSelection(0);

            wxButton* btnAssign = new wxButton(listParent, wxID_ANY, L"Zapsat", wxDefaultPosition, wxSize(60, -1));
            wxButton* btnUnlink = new wxButton(listParent, wxID_ANY, L"Odpojit", wxDefaultPosition, wxSize(60, -1));

            barSizer->Add(m_slotRowChoice, 1, wxALIGN_CENTER_VERTICAL | wxRIGHT, 4);
            barSizer->Add(m_slotColChoice, 1, wxALIGN_CENTER_VERTICAL | wxRIGHT, 4);
            barSizer->Add(btnAssign, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 4);
            barSizer->Add(btnUnlink, 0, wxALIGN_CENTER_VERTICAL);

            if (listSizer) {
                size_t insertIdx = 0;
                const wxSizerItemList& items = listSizer->GetChildren();
                for (size_t i = 0; i < items.GetCount(); ++i) {
                    if (items.Item(i)->GetData()->GetWindow() == m_panel->LstCtrl_SolutionList) {
                        insertIdx = i;
                        break;
                    }
                }
                listSizer->Insert(insertIdx, barSizer, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, 5);
            }

            // 2. Configure double-buffered solution list control
            m_panel->LstCtrl_SolutionList->SetWindowStyleFlag(wxLC_REPORT | wxLC_SINGLE_SEL | wxBORDER_NONE);
            m_panel->LstCtrl_SolutionList->SetDoubleBuffered(true);
            m_panel->LstCtrl_SolutionList->SetBackgroundColour(wxColour(30, 30, 30));
            m_panel->LstCtrl_SolutionList->SetTextColour(wxColour(230, 230, 230));
            m_panel->LstCtrl_SolutionList->SetMinSize(wxSize(-1, 150));

            m_panel->LstCtrl_SolutionList->InsertColumn(0, L"Atom", wxLIST_FORMAT_LEFT, 60);
            m_panel->LstCtrl_SolutionList->InsertColumn(1, L"Prvek", wxLIST_FORMAT_CENTER, 50);
            m_panel->LstCtrl_SolutionList->InsertColumn(2, L"Typ (GFX)", wxLIST_FORMAT_LEFT, 85);
            m_panel->LstCtrl_SolutionList->InsertColumn(3, L"Slot v molekule", wxLIST_FORMAT_LEFT, 125);

            btnAssign->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
                if (!m_canvas) return;
                int curId = GetActiveLevelId();
                auto& lvl = m_canvas->GetAtomixConfigMutable().levels[curId];
                if (m_selectedAtomIndex < 0 || m_selectedAtomIndex >= (int)lvl.molecules.size()) return;

                int r = m_slotRowChoice->GetSelection();
                int c = m_slotColChoice->GetSelection();
                if (r < 0 || r >= 4 || c < 0 || c >= 9) return;

                AtomixSnapshot before = CaptureSnapshot();
                SetSolutionMatrixCell(lvl, r, c, m_selectedAtomIndex);
                AtomixSnapshot after = CaptureSnapshot();
                PushHistory("Přiřazení atomu do molekuly", before, after);
                RefreshSolutionMatrixUI();
                m_canvas->Refresh(false);
                });

            btnUnlink->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
                if (!m_canvas) return;
                int curId = GetActiveLevelId();
                auto& lvl = m_canvas->GetAtomixConfigMutable().levels[curId];
                if (m_selectedAtomIndex < 0 || m_selectedAtomIndex >= (int)lvl.molecules.size()) return;

                AtomixSnapshot before = CaptureSnapshot();
                for (int r = 0; r < 4; ++r)
                    for (int c = 0; c < 9; ++c)
                        if (lvl.solutionGrid[r][c] == m_selectedAtomIndex) lvl.solutionGrid[r][c] = -1;

                for (int r = 0; r < 4 && r < (int)lvl.molecules.size(); ++r) {
                    lvl.molecules[r].connections.assign(lvl.solutionGrid[r], lvl.solutionGrid[r] + 9);
                }
                AtomixSnapshot after = CaptureSnapshot();
                PushHistory("Odpojení atomu z molekuly", before, after);
                RefreshSolutionMatrixUI();
                m_canvas->Refresh(false);
                });
        }

        m_panel->Hide();
        BindPanelEvents();
    }
    if (m_canvas) {
        m_canvas->Bind(wxEVT_KEY_DOWN, [this](wxKeyEvent& e) {
            if (m_isActive && e.GetKeyCode() == WXK_ESCAPE) {
                ExitEditMode();
                return;
            }
            e.Skip();
            });
    }
}

AtomixEditor::~AtomixEditor() {}

int AtomixEditor::GetActiveLevelId() const {
    if (!m_canvas) return 1;
    return m_canvas->GetAtomixSelectedLevel();
}

void AtomixEditor::SetActiveLevelId(int lvl) {
    if (!m_canvas) return;
    m_canvas->SetAtomixSelectedLevel(lvl);
    m_canvas->Refresh(false);
}

AtomixEditor::AtomixSnapshot AtomixEditor::CaptureSnapshot() const {
    AtomixSnapshot snap;
    if (m_canvas) {
        snap.cfg = m_canvas->GetAtomixConfig();
        snap.selectedLevel = GetActiveLevelId();
    }
    snap.bronzeMedal = m_bronzeMedal;
    snap.silverMedal = m_silverMedal;
    snap.goldMedal = m_goldMedal;
    return snap;
}

void AtomixEditor::ApplySnapshot(const AtomixSnapshot& snap) {
    if (!m_canvas) return;
    m_canvas->GetAtomixConfigMutable() = snap.cfg;
    m_canvas->SetAtomixSelectedLevel(snap.selectedLevel);
    m_bronzeMedal = snap.bronzeMedal;
    m_silverMedal = snap.silverMedal;
    m_goldMedal = snap.goldMedal;

    MarkDirty();
    RefreshAllUI();
    if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
    m_canvas->Refresh(false);
}

void AtomixEditor::PushHistory(const std::string& desc, const AtomixSnapshot& before, const AtomixSnapshot& after) {
    MarkDirty();
    GlobalHistory::GetInstance().AddCommand(std::make_shared<AtomixEditCommand>(
        desc,
        [this, before]() { ApplySnapshot(before); },
        [this, after]() { ApplySnapshot(after); }
    ));
}

void AtomixEditor::MarkDirty() {
    m_isDirty = true;
    UpdateTitleDirtyState();
}

void AtomixEditor::UpdateTitleDirtyState() {
    if (!m_editorTitle) return;
    wxString label = m_editorTitle->GetLabel();
    if (m_isDirty) {
        if (!label.EndsWith(" *")) m_editorTitle->SetLabel(label + " *");
    }
    else {
        if (label.EndsWith(" *")) m_editorTitle->SetLabel(label.Left(label.Length() - 2));
    }
}

wxString AtomixEditor::LookupTxfText(int textId) const {
    if (!m_canvas || textId < 0) return L"--- Nepoužitá úroveň (-1) ---";
    const auto& txf = m_canvas->GetTxfScene();
    for (const auto& entry : txf.entries) {
        if (entry.id == textId) {
            wxString s;
            if (txf.isV42) {
                s = wxString::FromUTF8(entry.rawText.c_str());
            }
            else {
                wxCSConv conv1250(wxFONTENCODING_CP1250);
                s = wxString(entry.rawText.c_str(), conv1250);
                if (s.IsEmpty()) s = wxString::From8BitData(entry.rawText.c_str());
            }
            s.Replace("\n", " ");
            s.Replace("\r", "");
            return s;
        }
    }
    return wxString::Format(L"[Text ID %d nenalezen v texts.txf]", textId);
}

int AtomixEditor::GetSolutionMatrixCell(const AtomixLevel& lvl, int row, int col) const {
    if (row < 0 || row >= 4 || col < 0 || col >= 9) return -1;
    return lvl.solutionGrid[row][col];
}

// Assigns atomIdx to (row, col) in the 4x9 solution matrix, clearing any previous placement of the same atom.
void AtomixEditor::SetSolutionMatrixCell(AtomixLevel& lvl, int row, int col, int atomIdx) {
    if (row < 0 || row >= 4 || col < 0 || col >= 9) return;

    if (atomIdx >= 0) {
        for (int r = 0; r < 4; ++r)
            for (int c = 0; c < 9; ++c)
                if (lvl.solutionGrid[r][c] == atomIdx) lvl.solutionGrid[r][c] = -1;
    }

    lvl.solutionGrid[row][col] = atomIdx;

    for (int r = 0; r < 4 && r < (int)lvl.molecules.size(); ++r) {
        lvl.molecules[r].connections.assign(lvl.solutionGrid[r], lvl.solutionGrid[r] + 9);
    }
}

void AtomixEditor::EnterEditMode() {
    if (!m_canvas || !m_panel || !m_toolsContainer) return;
    if (!m_canvas->GetAtomixConfig().isAtomix) return;

    int idx = m_canvas->GetSelectedMazeIndex();
    const auto& vars = m_canvas->GetMazeVariants();
    m_minigameName = (idx > 0 && idx < (int)vars.size()) ? vars[idx].name : "atomix";

    m_isActive = true;
    m_linkSourceAtomIndex = -1;
    m_canvas->SetAtomixEditMode(true);
    m_canvas->SetAtomixSelectedCell(wxPoint(-1, -1));
    m_canvas->cb_OnAtomixCanvasAction = [this](int gX, int gY, float wX, float wY, bool isRight, bool isDrag) {
        HandleCanvasAction(gX, gY, wX, wY, isRight, isDrag);
        };
    m_canvas->cb_OnAtomixCanvasMouseUp = [this](int gX, int gY, float wX, float wY) {
        HandleCanvasMouseUp(gX, gY, wX, wY);
        };

    m_panel->SpnCtrl_TxfLink->SetRange(-1, 99999);
    m_panel->SpnCtrl_XPos->SetRange(0, 31);
    m_panel->SpnCtrl_YPos->SetRange(0, 23);
    m_panel->SpnCtrl_XSizeBrush->SetRange(1, 15);
    m_panel->SpnCtrl_YSizeBrush->SetRange(1, 15);
    if (m_panel->SpnCtrl_XSizeBrush->GetValue() < 1) m_panel->SpnCtrl_XSizeBrush->SetValue(1);
    if (m_panel->SpnCtrl_YSizeBrush->GetValue() < 1) m_panel->SpnCtrl_YSizeBrush->SetValue(1);

    m_panel->ChcB_AutoEdge->Enable(true);
    m_panel->ChcB_AutoEdge->SetValue(m_canvas->GetAtomixShowAutoShadows());
    m_panel->ChcB_AutoEdge->SetToolTip(L"Zapnout / Vypnout automatické vykreslování stínů podlahy (ID 2..8) podél zdí.");

    m_panel->ChC_LayerType->SetSelection(0);
    m_activeLayer = 0;

    LoadMedalsFromCdromekIni();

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

    wxWindow* pagePanel = m_toolsContainer->GetParent();
    if (pagePanel) {
        if (auto* nb = dynamic_cast<wxBookCtrlBase*>(pagePanel->GetParent())) {
            for (size_t i = 0; i < nb->GetPageCount(); ++i) {
                if (nb->GetPage(i) == pagePanel) { nb->SetSelection(i); break; }
            }
        }
    }

    SetToolMode(0);
    m_panel->Layout();
    m_toolsContainer->Layout();
    m_toolsContainer->FitInside();
    RefreshAllUI();
    PopulateContentBrowserForLayer();

    if (m_statusBar) {
        m_statusBar->SetStatusText(wxString::Format(L"Režim úprav minihry Atomix (%s) AKTIVOVÁN.", m_minigameName));
    }
}

void AtomixEditor::ExitEditMode() {
    if (!m_isActive) return;
    m_isActive = false;
    m_linkSourceAtomIndex = -1;

    if (m_canvas) {
        m_canvas->SetAtomixEditMode(false);
        m_canvas->SetAtomixSelectedCell(wxPoint(-1, -1));
        m_canvas->SetAtomixSelectedInspectorItem("none");
        m_canvas->Refresh(false);
    }
    if (m_panel) m_panel->Hide();
    if (cb_OnExitMinigameEdit) cb_OnExitMinigameEdit();
}

void AtomixEditor::BindPanelEvents() {
    if (!m_panel) return;

    m_panel->Bind(wxEVT_CHAR_HOOK, [this](wxKeyEvent& e) {
        if (m_isActive && e.GetKeyCode() == WXK_ESCAPE) { ExitEditMode(); return; }
        e.Skip();
        });

    m_panel->Btn_BackToRom->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { ExitEditMode(); });

    m_panel->ChC_LevelSelect->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        int sel = m_panel->ChC_LevelSelect->GetSelection();
        if (sel != wxNOT_FOUND) {
            int idx = 0, lvlId = 1;
            for (const auto& [id, lvl] : m_canvas->GetAtomixConfig().levels) {
                if (idx == sel) { lvlId = id; break; }
                idx++;
            }
            SetActiveLevelId(lvlId);
            m_canvas->SetAtomixSelectedCell(wxPoint(-1, -1));
            m_canvas->SetAtomixSelectedInspectorItem("none");
            m_selectedAtomIndex = 0;
            m_linkSourceAtomIndex = -1;
            RefreshAllUI();
            if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        }
        });

    m_panel->Btn_AddLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        AtomixSnapshot before = CaptureSnapshot();
        auto& cfg = m_canvas->GetAtomixConfigMutable();

        int targetId = -1;
        for (auto& [id, lvl] : cfg.levels) {
            if (id >= 1 && (lvl.mname == "-1" || lvl.molecules.empty())) { targetId = id; break; }
        }
        if (targetId == -1) targetId = cfg.levels.empty() ? 1 : (cfg.levels.rbegin()->first + 1);

        AtomixLevel newLvl;
        newLvl.mname = "565";
        for (int r = 0; r < 24; ++r) newLvl.lines[r] = std::vector<int>(32, 0);
        for (int r = 8; r <= 15; ++r) {
            for (int c = 10; c <= 21; ++c) {
                newLvl.lines[r][c] = (r == 8 || r == 15 || c == 10 || c == 21) ? 2 : 1;
            }
        }
        newLvl.solutionGrid[0][0] = 0;
        newLvl.solutionGrid[0][1] = 1;
        AtomixMolecule m0{ "H", 9, 12, 11, std::vector<int>(newLvl.solutionGrid[0], newLvl.solutionGrid[0] + 9) };
        AtomixMolecule m1{ "H", 8, 18, 11, std::vector<int>(newLvl.solutionGrid[1], newLvl.solutionGrid[1] + 9) };
        newLvl.molecules.push_back(m0);
        newLvl.molecules.push_back(m1);

        cfg.levels[targetId] = newLvl;
        int activeCount = 0;
        for (const auto& [id, l] : cfg.levels) {
            if (id >= 1 && l.mname != "-1" && !l.molecules.empty()) activeCount = std::max(activeCount, id);
        }
        cfg.numLevels = std::max(cfg.numLevels, activeCount);

        m_canvas->SetAtomixSelectedLevel(targetId);
        AtomixSnapshot after = CaptureSnapshot();
        PushHistory("Přidání nové úrovně Atomix", before, after);
        RefreshAllUI();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh(false);
        });

    m_panel->Btn_DuplicateLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        int curId = GetActiveLevelId();
        auto& cfg = m_canvas->GetAtomixConfigMutable();
        if (!cfg.levels.count(curId)) return;

        AtomixSnapshot before = CaptureSnapshot();
        int newId = -1;
        for (auto& [id, lvl] : cfg.levels) {
            if (id > curId && (lvl.mname == "-1" || lvl.molecules.empty())) { newId = id; break; }
        }
        if (newId == -1) newId = cfg.levels.rbegin()->first + 1;

        cfg.levels[newId] = cfg.levels[curId];
        cfg.numLevels = std::max(cfg.numLevels, newId);
        m_canvas->SetAtomixSelectedLevel(newId);

        AtomixSnapshot after = CaptureSnapshot();
        PushHistory("Duplikování úrovně Atomix", before, after);
        RefreshAllUI();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh(false);
        });

    m_panel->Btn_RemoveLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        int curId = GetActiveLevelId();
        auto& cfg = m_canvas->GetAtomixConfigMutable();
        if (cfg.levels.size() <= 1) {
            wxMessageBox(L"Nelze smazat poslední úroveň v minihře!", L"Upozornění", wxOK | wxICON_WARNING);
            return;
        }
        if (wxMessageBox(wxString::Format(L"Opravdu chcete smazat úroveň %d?", curId), L"Smazat úroveň", wxYES_NO | wxICON_WARNING) != wxYES) return;

        AtomixSnapshot before = CaptureSnapshot();
        cfg.levels.erase(curId);
        std::map<int, AtomixLevel> reindexed;
        int idx = 1;
        for (auto& [oldId, lvl] : cfg.levels) reindexed[idx++] = lvl;
        cfg.levels = reindexed;
        int activeCount = 0;
        for (const auto& [id, l] : cfg.levels) {
            if (l.mname != "-1" && !l.molecules.empty()) activeCount = id;
        }
        cfg.numLevels = std::max(1, activeCount);
        m_canvas->SetAtomixSelectedLevel(std::min(curId, (int)cfg.levels.size()));

        AtomixSnapshot after = CaptureSnapshot();
        PushHistory("Smazání úrovně Atomix", before, after);
        RefreshAllUI();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh(false);
        });

    m_panel->Btn_DeleteLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        int curId = GetActiveLevelId();
        if (wxMessageBox(wxString::Format(L"Opravdu chcete vymazat celou mapu a atomy úrovně %d?", curId), L"Smazat mapu", wxYES_NO | wxICON_WARNING) != wxYES) return;

        AtomixSnapshot before = CaptureSnapshot();
        auto& lvl = m_canvas->GetAtomixConfigMutable().levels[curId];
        for (int r = 0; r < 24; ++r) lvl.lines[r] = std::vector<int>(32, 0);
        lvl.molecules.clear();
        for (int r = 0; r < 4; ++r)
            for (int c = 0; c < 9; ++c)
                lvl.solutionGrid[r][c] = -1;
        AtomixSnapshot after = CaptureSnapshot();
        PushHistory("Vymazání mapy úrovně Atomix", before, after);
        RefreshAllUI();
        m_canvas->Refresh(false);
        });

    m_panel->SpnCtrl_TxfLink->Bind(wxEVT_SPINCTRL, [this](wxSpinEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        int curId = GetActiveLevelId();
        int newMname = m_panel->SpnCtrl_TxfLink->GetValue();
        AtomixSnapshot before = CaptureSnapshot();
        m_canvas->GetAtomixConfigMutable().levels[curId].mname = std::to_string(newMname);
        AtomixSnapshot after = CaptureSnapshot();
        PushHistory("Změna názvu molekuly (mname)", before, after);
        m_panel->TxtCtrl_TargetMolecule->SetValue(LookupTxfText(newMname));
        RefreshLevelDropdown();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        });

    auto onMedalSpin = [this](wxSpinEvent&) {
        if (m_isUpdatingUI) return;
        AtomixSnapshot before = CaptureSnapshot();
        m_bronzeMedal = m_panel->SpnCtrl_BronzeMedal->GetValue();
        m_silverMedal = m_panel->SpnCtrl_SilverMedal->GetValue();
        m_goldMedal = m_panel->SpnCtrl_GoldMedal->GetValue();
        m_medalsDirty = true;
        AtomixSnapshot after = CaptureSnapshot();
        PushHistory("Změna medailí (medalsafter)", before, after);
        };
    m_panel->SpnCtrl_BronzeMedal->Bind(wxEVT_SPINCTRL, onMedalSpin);
    m_panel->SpnCtrl_SilverMedal->Bind(wxEVT_SPINCTRL, onMedalSpin);
    m_panel->SpnCtrl_GoldMedal->Bind(wxEVT_SPINCTRL, onMedalSpin);

    m_panel->ChC_LayerType->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) {
        if (m_isUpdatingUI) return;
        m_activeLayer = m_panel->ChC_LayerType->GetSelection();
        m_linkSourceAtomIndex = -1;
        if (m_activeLayer == 1 && m_toolMode != 0 && m_toolMode != 2 && m_toolMode != 6) SetToolMode(6);
        else if (m_activeLayer == 2 && m_toolMode != 0 && m_toolMode != 2 && m_toolMode != 7) SetToolMode(7);
        else if (m_activeLayer == 0 && (m_toolMode == 6 || m_toolMode == 7)) SetToolMode(1);
        RefreshLayerNotebookPage();
        PopulateContentBrowserForLayer();
        });

    m_panel->ChcB_AutoEdge->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent& e) {
        if (!m_canvas) return;
        m_canvas->SetAtomixShowAutoShadows(e.IsChecked());
        m_canvas->Refresh(false);
        });

    m_panel->SpnCtrl_XSizeBrush->Bind(wxEVT_SPINCTRL, [this](wxSpinEvent&) {
        if (m_canvas) m_canvas->SetAtomixBrushSize(m_panel->SpnCtrl_XSizeBrush->GetValue(), m_panel->SpnCtrl_YSizeBrush->GetValue());
        });
    m_panel->SpnCtrl_YSizeBrush->Bind(wxEVT_SPINCTRL, [this](wxSpinEvent&) {
        if (m_canvas) m_canvas->SetAtomixBrushSize(m_panel->SpnCtrl_XSizeBrush->GetValue(), m_panel->SpnCtrl_YSizeBrush->GetValue());
        });

    m_panel->ChB_MainLayer->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent& e) {
        if (!m_canvas) return;
        m_canvas->SetAtomixShowGround(e.IsChecked());
        m_canvas->Refresh(false);
        });

    m_panel->ChB_OnTopLayer->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent& e) {
        if (!m_canvas) return;
        m_canvas->SetAtomixShowMolecules(e.IsChecked());
        m_canvas->Refresh(false);
        });

    m_panel->ChcB_ShowLinks->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent& e) {
        if (!m_canvas) return;
        m_canvas->SetAtomixShowBonds(e.IsChecked());
        m_canvas->Refresh(false);
        });

    // Layer 2: Atom inspector
    m_panel->ChC_EntitType->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        int sel = m_panel->ChC_EntitType->GetSelection();
        if (sel < 0) return;
        int curId = GetActiveLevelId();
        const auto& mols = m_canvas->GetAtomixConfig().levels.at(curId).molecules;
        if (sel < (int)mols.size()) {
            m_selectedAtomIndex = sel;
            m_selectedAtomType = mols[sel].type;
            m_selectedAtomSymbol = mols[sel].name;
            m_canvas->SetAtomixSelectedInspectorItem("mol_" + std::to_string(sel));
            RefreshAtomInspectorUI();
            RefreshSolutionMatrixUI();
            m_canvas->Refresh(false);
        }
        });

    auto onAtomTextChange = [this](wxCommandEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        std::string newSym = m_panel->TxtCtrl_AtomText->GetValue().ToStdString();
        if (newSym.empty()) return;
        m_selectedAtomSymbol = newSym;

        int curId = GetActiveLevelId();
        auto& mols = m_canvas->GetAtomixConfigMutable().levels[curId].molecules;
        if (m_selectedAtomIndex >= 0 && m_selectedAtomIndex < (int)mols.size()) {
            if (mols[m_selectedAtomIndex].name != newSym) {
                AtomixSnapshot before = CaptureSnapshot();
                mols[m_selectedAtomIndex].name = newSym;
                AtomixSnapshot after = CaptureSnapshot();
                PushHistory("Změna chemické značky atomu", before, after);
                RefreshAtomInspectorUI();
                RefreshSolutionMatrixUI();
                m_canvas->Refresh(false);
            }
        }
        };
    m_panel->TxtCtrl_AtomText->Bind(wxEVT_TEXT_ENTER, onAtomTextChange);
    m_panel->TxtCtrl_AtomText->Bind(wxEVT_KILL_FOCUS, [this, onAtomTextChange](wxFocusEvent& e) {
        wxCommandEvent dummy;
        onAtomTextChange(dummy);
        e.Skip();
        });

    auto onAtomPosSpin = [this](wxSpinEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        int curId = GetActiveLevelId();
        auto& lvl = m_canvas->GetAtomixConfigMutable().levels[curId];
        if (m_selectedAtomIndex < 0 || m_selectedAtomIndex >= (int)lvl.molecules.size()) return;

        int nx = m_panel->SpnCtrl_XPos->GetValue();
        int ny = m_panel->SpnCtrl_YPos->GetValue();

        if (GetLevelCell(curId, nx, ny) != 1) {
            wxMessageBox(L"Atom lze umístit pouze na podlahu ('1'), nikoliv do zdi ('2') nebo prázdna ('0')!",
                L"Nepovolená pozice atomu", wxOK | wxICON_WARNING);
            RefreshAtomInspectorUI();
            return;
        }
        for (size_t i = 0; i < lvl.molecules.size(); ++i) {
            if ((int)i != m_selectedAtomIndex && lvl.molecules[i].x == nx && lvl.molecules[i].y == ny) {
                wxMessageBox(L"Na této buňce již leží jiný atom!", L"Kolize atomů", wxOK | wxICON_WARNING);
                RefreshAtomInspectorUI();
                return;
            }
        }

        AtomixSnapshot before = CaptureSnapshot();
        lvl.molecules[m_selectedAtomIndex].x = nx;
        lvl.molecules[m_selectedAtomIndex].y = ny;
        AtomixSnapshot after = CaptureSnapshot();
        PushHistory("Změna pozice atomu", before, after);
        RefreshAtomInspectorUI();
        m_canvas->Refresh(false);
        };
    m_panel->SpnCtrl_XPos->Bind(wxEVT_SPINCTRL, onAtomPosSpin);
    m_panel->SpnCtrl_YPos->Bind(wxEVT_SPINCTRL, onAtomPosSpin);

    m_panel->Btn_DeleteAtom->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        int prevLayer = m_activeLayer;
        m_activeLayer = 1;
        DeleteSelected();
        m_activeLayer = prevLayer;
        });

    // Layer 3: Solution matrix list
    m_panel->ChC_LinkMode->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        int sel = m_panel->ChC_LinkMode->GetSelection();
        if (sel > 0) {
            m_selectedAtomIndex = sel - 1;
            m_canvas->SetAtomixSelectedInspectorItem("mol_" + std::to_string(m_selectedAtomIndex));
            RefreshSolutionMatrixUI();
            m_canvas->Refresh(false);
        }
        });

    if (m_panel->LstCtrl_SolutionList) {
        m_panel->LstCtrl_SolutionList->Bind(wxEVT_SIZE, [this](wxSizeEvent& e) {
            e.Skip();
            wxListCtrl* lc = m_panel->LstCtrl_SolutionList;
            if (!lc || lc->GetColumnCount() < 4) return;
            int totalW = lc->GetClientSize().GetWidth();
            int usedW = lc->GetColumnWidth(0) + lc->GetColumnWidth(1) + lc->GetColumnWidth(2);
            if (totalW > usedW + 40) lc->SetColumnWidth(3, totalW - usedW - 4);
            });

        m_panel->LstCtrl_SolutionList->Bind(wxEVT_LIST_ITEM_SELECTED, [this](wxListEvent& e) {
            if (m_isUpdatingUI || !m_canvas) return;
            int idx = (int)e.GetIndex();
            int curId = GetActiveLevelId();
            if (!m_canvas->GetAtomixConfig().levels.count(curId)) return;
            const auto& lvl = m_canvas->GetAtomixConfig().levels.at(curId);

            if (idx >= 0 && idx < (int)lvl.molecules.size()) {
                m_selectedAtomIndex = idx;
                m_canvas->SetAtomixSelectedInspectorItem("mol_" + std::to_string(idx));

                m_isUpdatingUI = true;
                if (m_panel->ChC_LinkMode && idx + 1 < (int)m_panel->ChC_LinkMode->GetCount()) {
                    m_panel->ChC_LinkMode->SetSelection(idx + 1);
                }

                for (int r = 0; r < 4; ++r) {
                    for (int c = 0; c < 9; ++c) {
                        if (lvl.solutionGrid[r][c] == idx) {
                            if (m_slotRowChoice) m_slotRowChoice->SetSelection(r);
                            if (m_slotColChoice) m_slotColChoice->SetSelection(c);
                            break;
                        }
                    }
                }
                m_isUpdatingUI = false;
                m_canvas->Refresh(false);
            }
            });
    }

    m_panel->Btn_RemoveSolution->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        int curId = GetActiveLevelId();
        auto& lvl = m_canvas->GetAtomixConfigMutable().levels[curId];
        AtomixSnapshot before = CaptureSnapshot();
        for (int r = 0; r < 4; ++r)
            for (int c = 0; c < 9; ++c)
                lvl.solutionGrid[r][c] = -1;
        for (auto& mol : lvl.molecules) mol.connections.assign(9, -1);
        m_linkSourceAtomIndex = -1;
        AtomixSnapshot after = CaptureSnapshot();
        PushHistory("Smazání celého řešení molekuly", before, after);
        RefreshSolutionMatrixUI();
        m_canvas->Refresh(false);
        });

    m_panel->PG_FilesAndProperties->Bind(wxEVT_PG_CHANGED, [this](wxPropertyGridEvent& e) {
        if (m_isUpdatingUI || !m_canvas) return;
        wxPGProperty* prop = e.GetProperty();
        if (!prop) return;
        std::string key = prop->GetName().ToStdString();
        std::string val = prop->GetValueAsString().ToStdString();

        AtomixSnapshot before = CaptureSnapshot();
        auto& cfg = m_canvas->GetAtomixConfigMutable();
        if (key == "startlevel") {
            try { cfg.startLevel = std::stoi(val); }
            catch (...) {}
        }
        else if (key.find("txtoff_x_") == 0) {
            int id = std::stoi(key.substr(9));
            cfg.textOffsets[id].x = prop->GetValue().GetDouble();
            PopulateContentBrowserForLayer();
        }
        else if (key.find("txtoff_y_") == 0) {
            int id = std::stoi(key.substr(9));
            cfg.textOffsets[id].y = prop->GetValue().GetDouble();
            PopulateContentBrowserForLayer();
        }
        else {
            cfg.extraParams[key] = val;
        }
        AtomixSnapshot after = CaptureSnapshot();
        PushHistory("Změna vlastnosti Atomix: " + key, before, after);
        m_canvas->Refresh(false);
        });
}

void AtomixEditor::LoadMedalsFromCdromekIni() {
    m_bronzeMedal = 5; m_silverMedal = 10; m_goldMedal = 15;
    if (!m_projectManager) return;

    std::filesystem::path editRoot = m_projectManager->GetCurrentProject().projectRoot / "Edit";
    std::filesystem::path cdrPath = editRoot / "Edited" / "cdromek.ini";
    if (!std::filesystem::exists(cdrPath)) cdrPath = editRoot / "Exported-cdromek.res" / "cdromek.ini";
    if (!std::filesystem::exists(cdrPath)) return;

    std::ifstream in(cdrPath);
    std::string line, curSec;
    while (std::getline(in, line)) {
        size_t f = line.find_first_not_of(" \t\r\n");
        if (f == std::string::npos) continue;
        std::string trimmed = line.substr(f, line.find_last_not_of(" \t\r\n") - f + 1);
        if (trimmed.empty() || trimmed[0] == ';') continue;
        if (trimmed.front() == '[' && trimmed.back() == ']') {
            curSec = trimmed.substr(1, trimmed.size() - 2);
            ToLowerAsciiAtx(curSec);
        }
        else if (curSec.find("atomix") == 0) {
            size_t eq = trimmed.find('=');
            if (eq != std::string::npos) {
                std::string k = trimmed.substr(0, eq);
                std::string v = trimmed.substr(eq + 1);
                ToLowerAsciiAtx(k);
                if (k == "medalsafter") {
                    std::stringstream ss(v);
                    std::string b, s, g;
                    if (std::getline(ss, b, ',') && std::getline(ss, s, ',') && std::getline(ss, g, ',')) {
                        try { m_bronzeMedal = std::stoi(b); m_silverMedal = std::stoi(s); m_goldMedal = std::stoi(g); }
                        catch (...) {}
                    }
                    break;
                }
            }
        }
    }
}

void AtomixEditor::SaveMedalsToCdromekIni() {
    if (!m_projectManager) return;
    std::filesystem::path editRoot = m_projectManager->GetCurrentProject().projectRoot / "Edit";

    // Read strictly from root Edited/cdromek.ini or Exported-cdromek.res/cdromek.ini
    std::filesystem::path origCdr = editRoot / "Edited" / "cdromek.ini";
    if (!std::filesystem::exists(origCdr)) origCdr = editRoot / "Exported-cdromek.res" / "cdromek.ini";
    if (!std::filesystem::exists(origCdr)) return;

    std::ifstream in(origCdr);
    std::vector<std::string> lines;
    std::string line, curSec;
    std::string medalsVal = std::to_string(m_bronzeMedal) + "," + std::to_string(m_silverMedal) + "," + std::to_string(m_goldMedal);

    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        std::string trimmed = line;
        size_t f = trimmed.find_first_not_of(" \t");
        if (f != std::string::npos) trimmed = trimmed.substr(f);

        if (!trimmed.empty() && trimmed.front() == '[' && trimmed.back() == ']') {
            curSec = trimmed.substr(1, trimmed.size() - 2);
            ToLowerAsciiAtx(curSec);
            lines.push_back(line);
            continue;
        }

        if (curSec.find("atomix") == 0) {
            size_t eq = trimmed.find('=');
            if (eq != std::string::npos && trimmed[0] != ';') {
                std::string k = trimmed.substr(0, eq);
                ToLowerAsciiAtx(k);
                if (k == "medalsafter") { lines.push_back("medalsafter=" + medalsVal); continue; }
            }
        }
        lines.push_back(line);
    }
    in.close();

    std::filesystem::path targetCdr = m_projectManager->GetEditedFilePath("Exported-cdromek.res/cdromek.ini");
    std::ofstream out(targetCdr, std::ios::binary | std::ios::trunc);
    if (out.is_open()) {
        std::ostringstream fullContent;
        for (const auto& l : lines) { out << l << "\r\n"; fullContent << l << "\r\n"; }
        out.close();
        m_projectManager->SaveIniModification("Exported-cdromek.res/cdromek.ini", fullContent.str());
    }
}

void AtomixEditor::RefreshAllUI() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;

    std::string relPath = AtomixEncoder::ResolveValidatedRelativePath(
        m_minigameName,
        m_projectManager->GetCurrentProject().projectRoot / "Edit",
        m_projectManager->GetCurrentProject().cdrIssue);

    m_panel->Txt_ActiveFileTitle->SetLabel(wxString::Format(L"Aktivní soubor: %s", std::filesystem::path(relPath).filename().string()));

    m_panel->SpnCtrl_BronzeMedal->SetValue(m_bronzeMedal);
    m_panel->SpnCtrl_SilverMedal->SetValue(m_silverMedal);
    m_panel->SpnCtrl_GoldMedal->SetValue(m_goldMedal);

    int curId = GetActiveLevelId();
    int mnameVal = -1;
    if (m_canvas->GetAtomixConfig().levels.count(curId)) {
        try { mnameVal = std::stoi(m_canvas->GetAtomixConfig().levels.at(curId).mname); }
        catch (...) { mnameVal = -1; }
    }
    m_panel->SpnCtrl_TxfLink->SetValue(mnameVal);
    m_panel->TxtCtrl_TargetMolecule->SetValue(LookupTxfText(mnameVal));

    m_panel->ChcB_AutoEdge->SetValue(m_canvas->GetAtomixShowAutoShadows());
    m_panel->ChB_MainLayer->SetValue(m_canvas->GetAtomixShowGround());
    m_panel->ChB_OnTopLayer->SetValue(m_canvas->GetAtomixShowMolecules());
    m_panel->ChcB_ShowLinks->SetValue(m_canvas->GetAtomixShowBonds());

    m_isUpdatingUI = false;

    RefreshLevelDropdown();
    RefreshLayerNotebookPage();
    RefreshAtomInspectorUI();
    RefreshSolutionMatrixUI();
    RefreshFilesAndPropertiesGrid();
}

void AtomixEditor::RefreshLevelDropdown() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;
    m_panel->ChC_LevelSelect->Clear();

    int activeId = GetActiveLevelId(), selIdx = 0, idx = 0;
    for (const auto& [id, lvl] : m_canvas->GetAtomixConfig().levels) {
        int mnameId = -1;
        try { mnameId = std::stoi(lvl.mname); }
        catch (...) {}
        wxString molTitle = (mnameId >= 0) ? LookupTxfText(mnameId) : wxString(L"Prázdná (-1)");
        m_panel->ChC_LevelSelect->Append(wxString::Format(L"Úroveň %d: %s (%zu atomů)", id, molTitle, lvl.molecules.size()));
        if (id == activeId) selIdx = idx;
        idx++;
    }
    if (m_panel->ChC_LevelSelect->GetCount() > 0) m_panel->ChC_LevelSelect->SetSelection(selIdx);
    m_isUpdatingUI = false;
}

void AtomixEditor::RefreshLayerNotebookPage() {
    if (!m_panel) return;
    m_isUpdatingUI = true;
    m_panel->ChC_LayerType->SetSelection(m_activeLayer);

    if (m_activeLayer == 0) {
        m_panel->SB_ToolsNotebook->SetSelection(0);
        wxString tileDesc = (m_selectedTileVal == 1)
            ? L"1 - Podlaha (Stíny ID 2..8)"
            : (m_selectedTileVal == 2)
            ? L"2 - Zeď [GFX ID 1]"
            : L"0 - Prázdno (Void)";
        m_panel->TxtCtrl_Ini->SetValue(tileDesc);
        m_panel->Txt_OnTopTitle->SetLabel(wxString::Format(L"Aktivní dlaždice: %s", tileDesc));
    }
    else if (m_activeLayer == 1) {
        m_panel->SB_ToolsNotebook->SetSelection(1);
        wxString defSym;
        wxString typeDesc = GetAtomTypeDescription(m_selectedAtomType, defSym);
        m_panel->TxtCtrl_Ini->SetValue(wxString::Format(L"mol_typ=%d (%s)", m_selectedAtomType, typeDesc));
    }
    else if (m_activeLayer == 2) {
        m_panel->SB_ToolsNotebook->SetSelection(2);
        m_panel->TxtCtrl_Ini->SetValue(L"Klikněte na 2 atomy v mapě NEBO přiřaďte slot v seznamu");
    }

    m_panel->Layout();
    if (m_toolsContainer) { m_toolsContainer->Layout(); m_toolsContainer->FitInside(); }
    m_isUpdatingUI = false;
}

void AtomixEditor::RefreshAtomInspectorUI() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;

    m_panel->ChC_EntitType->Clear();
    int curId = GetActiveLevelId();

    if (m_canvas->GetAtomixConfig().levels.count(curId)) {
        const auto& mols = m_canvas->GetAtomixConfig().levels.at(curId).molecules;
        if (mols.empty()) {
            m_panel->ChC_EntitType->Append(L"Žádný atom v úrovni");
            m_panel->ChC_EntitType->SetSelection(0);
            m_panel->ChC_EntitType->Enable(false);
            m_panel->TxtCtrl_AtomText->SetValue(wxString::FromUTF8(m_selectedAtomSymbol));
            m_panel->SpnCtrl_XPos->SetValue(0);
            m_panel->SpnCtrl_YPos->SetValue(0);
            m_panel->SpnCtrl_XPos->Enable(false);
            m_panel->SpnCtrl_YPos->Enable(false);
            m_panel->Btn_DeleteAtom->Enable(false);
        }
        else {
            m_panel->ChC_EntitType->Enable(true);
            m_panel->SpnCtrl_XPos->Enable(true);
            m_panel->SpnCtrl_YPos->Enable(true);
            m_panel->Btn_DeleteAtom->Enable(true);

            for (size_t i = 0; i < mols.size(); ++i) {
                const auto& m = mols[i];
                m_panel->ChC_EntitType->Append(wxString::Format(
                    L"mol%02zu: '%s' (Typ %d / GFX %d) [%d, %d]",
                    i, m.name, m.type, m.type + 9, m.x, m.y));
            }
            m_selectedAtomIndex = std::clamp(m_selectedAtomIndex, 0, (int)mols.size() - 1);
            m_panel->ChC_EntitType->SetSelection(m_selectedAtomIndex);

            const auto& selMol = mols[m_selectedAtomIndex];
            m_panel->TxtCtrl_AtomText->SetValue(wxString::FromUTF8(selMol.name));
            m_panel->SpnCtrl_XPos->SetValue(selMol.x);
            m_panel->SpnCtrl_YPos->SetValue(selMol.y);
        }
    }

    m_isUpdatingUI = false;
}

void AtomixEditor::RefreshSolutionMatrixUI() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;

    m_panel->ChC_LinkMode->Clear();
    m_panel->ChC_LinkMode->Append(L"-1: Prázdno (Vymazat buňku)");

    int curId = GetActiveLevelId();
    if (m_canvas->GetAtomixConfig().levels.count(curId)) {
        const auto& lvl = m_canvas->GetAtomixConfig().levels.at(curId);
        std::set<int> placedAtoms;
        for (int r = 0; r < 4; ++r) {
            for (int c = 0; c < 9; ++c) {
                int aIdx = GetSolutionMatrixCell(lvl, r, c);
                if (aIdx >= 0) placedAtoms.insert(aIdx);
            }
        }

        for (size_t i = 0; i < lvl.molecules.size(); ++i) {
            const auto& m = lvl.molecules[i];
            wxString status = placedAtoms.count((int)i) ? L" [Zapojen]" : L" [Volný]";
            m_panel->ChC_LinkMode->Append(wxString::Format(
                L"%02zu: '%s' (Typ %d) [%d,%d]%s",
                i, m.name, m.type, m.x, m.y, status));
        }

        int pickerIdx = (m_selectedAtomIndex >= 0 && m_selectedAtomIndex < (int)lvl.molecules.size())
            ? (m_selectedAtomIndex + 1) : 0;
        m_panel->ChC_LinkMode->SetSelection(pickerIdx);

        wxListCtrl* lc = m_panel->LstCtrl_SolutionList;
        if (lc) {
            lc->Freeze();

            int molCount = (int)lvl.molecules.size();
            int curItemCount = lc->GetItemCount();

            // Adjust item count in-place to avoid flicker
            while (curItemCount > molCount) lc->DeleteItem(--curItemCount);
            while (curItemCount < molCount) { lc->InsertItem(curItemCount, ""); curItemCount++; }

            for (int i = 0; i < molCount; ++i) {
                const auto& m = lvl.molecules[i];

                int foundR = -1, foundC = -1;
                for (int r = 0; r < 4; ++r) {
                    for (int c = 0; c < 9; ++c) {
                        if (lvl.solutionGrid[r][c] == i) { foundR = r; foundC = c; break; }
                    }
                    if (foundR != -1) break;
                }

                lc->SetItem(i, 0, wxString::Format("mol%02d", i));
                lc->SetItem(i, 1, wxString::FromUTF8(m.name));
                lc->SetItem(i, 2, wxString::Format("Typ %d (%d)", m.type, m.type + 9));

                if (foundR != -1) {
                    lc->SetItem(i, 3, wxString::Format(L"m%02d : Sloupec %d", foundR, foundC));
                    lc->SetItemTextColour(i, wxColour(110, 235, 145));
                }
                else {
                    lc->SetItem(i, 3, L"[Nezapojen / Volný]");
                    lc->SetItemTextColour(i, wxColour(255, 165, 80));
                }

                lc->SetItemBackgroundColour(i, (i % 2 == 0) ? wxColour(30, 30, 30) : wxColour(38, 38, 38));

                if (i == m_selectedAtomIndex) {
                    lc->SetItemState(i, wxLIST_STATE_SELECTED, wxLIST_STATE_SELECTED);
                    if (foundR != -1) {
                        if (m_slotRowChoice) m_slotRowChoice->SetSelection(foundR);
                        if (m_slotColChoice) m_slotColChoice->SetSelection(foundC);
                    }
                }
                else {
                    lc->SetItemState(i, 0, wxLIST_STATE_SELECTED);
                }
            }

            if (lc->GetColumnCount() >= 4) {
                int totalW = lc->GetClientSize().GetWidth();
                int usedW = lc->GetColumnWidth(0) + lc->GetColumnWidth(1) + lc->GetColumnWidth(2);
                if (totalW > usedW + 40) lc->SetColumnWidth(3, totalW - usedW - 4);
            }

            lc->Thaw();
        }
    }

    m_isUpdatingUI = false;
}

void AtomixEditor::RefreshFilesAndPropertiesGrid() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;
    wxPropertyGrid* pg = m_panel->PG_FilesAndProperties;
    pg->Clear();

    const auto& cfg = m_canvas->GetAtomixConfig();
    wxPGProperty* catGen = pg->Append(new wxPropertyCategory(L"Sekce [general] (INI parametry)", "atx_cat_gen"));

    wxPGProperty* pNum = pg->AppendIn(catGen, new wxIntProperty("numlevels", "numlevels", cfg.numLevels));
    pg->SetPropertyReadOnly(pNum, true);
    pg->AppendIn(catGen, new wxIntProperty("startlevel", "startlevel", cfg.startLevel));

    for (const auto& [k, v] : cfg.extraParams) {
        pg->AppendIn(catGen, new wxStringProperty(k, k, v));
    }

    wxPGProperty* catOff = pg->Append(new wxPropertyCategory(L"Kalibrace textů atomů (ID 9..31)", "atx_cat_txtoff"));
    for (const auto& [gfxId, pt] : cfg.textOffsets) {
        wxPGProperty* pSub = pg->AppendIn(catOff, new wxStringProperty(
            wxString::Format("Atom GFX %d (Typ %d)", gfxId, gfxId - 9),
            wxString::Format("txtoff_grp_%d", gfxId),
            wxString::Format("%.2f, %.2f", pt.x, pt.y)));
        pg->SetPropertyReadOnly(pSub, true);
        pg->AppendIn(pSub, new wxFloatProperty("Offset X", wxString::Format("txtoff_x_%d", gfxId), pt.x));
        pg->AppendIn(pSub, new wxFloatProperty("Offset Y", wxString::Format("txtoff_y_%d", gfxId), pt.y));
        pg->Collapse(pSub);
    }
    pg->Collapse(catOff);

    m_isUpdatingUI = false;
}

void AtomixEditor::PopulateContentBrowserForLayer() {
    if (!m_contentBrowser || !m_canvas) return;
    m_contentBrowser->DeleteAllItems();
    m_browserMeta.clear();

    wxImageList* imgList = new wxImageList(64, 64, true);
    const auto& bmps = m_canvas->GetAtomixBmps();
    const auto& cfg = m_canvas->GetAtomixConfig();

    // Render 1:1 sprite centered in a 24-bit 64x64 thumbnail to avoid alpha artifacts on white atoms
    auto makeAccurateThumb = [&](int gfxId, const wxString& symbol, bool isAtom) -> wxBitmap {
        const int thumbW = 64, thumbH = 64;
        wxBitmap finalBmp(thumbW, thumbH, 24);
        {
            wxMemoryDC dc(finalBmp);
            dc.SetBackground(wxBrush(wxColour(38, 38, 38)));
            dc.Clear();

            if (gfxId >= 0 && gfxId < (int)bmps.size() && bmps[gfxId].IsOk()) {
                wxRealPoint gfxOff = isAtom ? GetAtomGfxOffset(gfxId) : wxRealPoint(0.0, 0.0);
                int bmpW = bmps[gfxId].GetWidth();
                int bmpH = bmps[gfxId].GetHeight();

                int drawX = static_cast<int>(std::round((thumbW - bmpW) / 2.0 + gfxOff.x));
                int drawY = static_cast<int>(std::round((thumbH - bmpH) / 2.0 + gfxOff.y));

                dc.DrawBitmap(bmps[gfxId], drawX, drawY, true);

                if (isAtom && !symbol.IsEmpty()) {
                    wxRealPoint txtOff(0.0, 0.0);
                    if (cfg.textOffsets.count(gfxId)) txtOff = cfg.textOffsets.at(gfxId);

                    dc.SetFont(wxFont(10, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD));
                    dc.SetTextForeground(*wxBLACK);
                    dc.SetBackgroundMode(wxTRANSPARENT);

                    wxSize ts = dc.GetTextExtent(symbol);
                    int txtX = static_cast<int>(std::round((thumbW - ts.GetWidth()) / 2.0 + gfxOff.x + txtOff.x));
                    int txtY = static_cast<int>(std::round((thumbH - ts.GetHeight()) / 2.0 + gfxOff.y + txtOff.y));
                    dc.DrawText(symbol, txtX, txtY);
                }
            }
            dc.SelectObject(wxNullBitmap);
        }
        return finalBmp;
        };

    if (m_activeLayer == 0) {
        m_browserMeta.push_back({ 0, 1, 2, "", L"Podlaha '1' (Stíny 2..8) [ID 2]" });
        m_browserMeta.push_back({ 0, 2, 1, "", L"Zeď '2' [ID 1]" });

        for (const auto& item : m_browserMeta) imgList->Add(makeAccurateThumb(item.frameIndex, "", false));
    }
    else {
        for (int typ = 0; typ <= 22; ++typ) {
            int gfxId = typ + 9;
            wxString defSym;
            wxString desc = GetAtomTypeDescription(typ, defSym);
            m_browserMeta.push_back({ 1, typ, gfxId, defSym, desc });
            imgList->Add(makeAccurateThumb(gfxId, defSym, true));
        }
    }

    m_contentBrowser->AssignImageList(imgList, wxIMAGE_LIST_NORMAL);
    for (size_t i = 0; i < m_browserMeta.size(); ++i) {
        wxListItem li;
        li.SetId((long)i);
        li.SetImage((int)i);
        li.SetText(m_browserMeta[i].label);
        m_contentBrowser->InsertItem(li);
    }
}

void AtomixEditor::OnContentBrowserItemSelected(long itemIndex) {
    if (itemIndex < 0 || itemIndex >= (long)m_browserMeta.size() || m_isUpdatingUI) return;
    const auto& meta = m_browserMeta[itemIndex];

    if (meta.category == 0) {
        m_selectedTileVal = meta.tileOrAtomType;
        if (m_toolMode == 0) SetToolMode(1);
        RefreshLayerNotebookPage();
    }
    else if (meta.category == 1) {
        m_selectedAtomType = meta.tileOrAtomType;
        wxString currentTxt = m_panel->TxtCtrl_AtomText->GetValue();
        if (currentTxt.IsEmpty() || currentTxt == "H" || currentTxt == "O" || currentTxt == "C" || currentTxt == "N") {
            m_selectedAtomSymbol = meta.defaultSymbol.ToStdString();
            m_panel->TxtCtrl_AtomText->SetValue(meta.defaultSymbol);
        }
        SetToolMode(6);
        RefreshLayerNotebookPage();
    }
}

int AtomixEditor::GetLevelCell(int levelId, int gX, int gY) const {
    if (!m_canvas || gX < 0 || gX >= 32 || gY < 0 || gY >= 24) return 0;
    const auto& lvls = m_canvas->GetAtomixConfig().levels;
    if (!lvls.count(levelId)) return 0;
    const auto& lines = lvls.at(levelId).lines;
    if (lines.count(gY) && gX < (int)lines.at(gY).size()) return lines.at(gY)[gX];
    return 0;
}

void AtomixEditor::SetLevelCell(int levelId, int gX, int gY, int val) {
    if (!m_canvas || gX < 0 || gX >= 32 || gY < 0 || gY >= 24) return;
    auto& lvl = m_canvas->GetAtomixConfigMutable().levels[levelId];
    if (!lvl.lines.count(gY) || lvl.lines[gY].size() < 32) lvl.lines[gY].resize(32, 0);
    lvl.lines[gY][gX] = val;
}

void AtomixEditor::FloodFillLayer(int levelId, int startX, int startY, int replacement) {
    if (startX < 0 || startX >= 32 || startY < 0 || startY >= 24) return;
    int target = GetLevelCell(levelId, startX, startY);
    if (target == replacement) return;

    auto hasAtomAt = [&](int cx, int cy) -> bool {
        if (!m_canvas->GetAtomixConfig().levels.count(levelId)) return false;
        for (const auto& m : m_canvas->GetAtomixConfig().levels.at(levelId).molecules) {
            if (m.x == cx && m.y == cy) return true;
        }
        return false;
        };

    if (replacement != 1 && hasAtomAt(startX, startY)) {
        wxMessageBox(L"Nelze smazat nebo zazdít podlahu, na které leží atom!", L"Kolize s atomem", wxOK | wxICON_WARNING);
        return;
    }

    std::queue<wxPoint> q;
    q.push(wxPoint(startX, startY));
    SetLevelCell(levelId, startX, startY, replacement);

    const int dx[4] = { 1, -1, 0, 0 }, dy[4] = { 0, 0, 1, -1 };
    while (!q.empty()) {
        wxPoint p = q.front(); q.pop();
        for (int d = 0; d < 4; ++d) {
            int nx = p.x + dx[d], ny = p.y + dy[d];
            if (nx >= 0 && nx < 32 && ny >= 0 && ny < 24 && GetLevelCell(levelId, nx, ny) == target) {
                if (replacement != 1 && hasAtomAt(nx, ny)) continue;
                SetLevelCell(levelId, nx, ny, replacement);
                q.push(wxPoint(nx, ny));
            }
        }
    }
}

void AtomixEditor::HandleCanvasAction(int gX, int gY, float worldX, float worldY, bool isRightClick, bool isDrag) {
    (void)worldX; (void)worldY;
    if (!m_canvas) return;
    int curId = GetActiveLevelId();

    if (isRightClick) {
        m_linkSourceAtomIndex = -1;
        m_canvas->SetAtomixSelectedCell(wxPoint(-1, -1));
        m_canvas->SetAtomixSelectedInspectorItem("none");
        if (m_statusBar) m_statusBar->SetStatusText(L"Výběr zrušen.");
        m_canvas->Refresh(false);
        return;
    }

    if (gX < 0 || gX >= 32 || gY < 0 || gY >= 24) return;

    if (!isDrag && !m_hasDragSnapshot) {
        m_dragStartSnapshot = CaptureSnapshot();
        m_hasDragSnapshot = true;
    }

    auto findAtomAtCell = [&](int cx, int cy) -> int {
        if (!m_canvas->GetAtomixConfig().levels.count(curId)) return -1;
        const auto& mols = m_canvas->GetAtomixConfig().levels.at(curId).molecules;
        for (size_t i = 0; i < mols.size(); ++i) {
            if (mols[i].x == cx && mols[i].y == cy) return (int)i;
        }
        return -1;
        };

    // 1. Atom-linking tool (Tool 7 / L mode — Layer 3)
    if (m_toolMode == 7) {
        if (isDrag) return;
        int hitAtom = findAtomAtCell(gX, gY);
        if (hitAtom < 0) { m_hasDragSnapshot = false; return; }

        auto& lvl = m_canvas->GetAtomixConfigMutable().levels[curId];
        m_selectedAtomIndex = hitAtom;
        m_canvas->SetAtomixSelectedInspectorItem("mol_" + std::to_string(hitAtom));

        if (m_linkSourceAtomIndex < 0 || m_linkSourceAtomIndex == hitAtom || m_linkSourceAtomIndex >= (int)lvl.molecules.size()) {
            m_linkSourceAtomIndex = hitAtom;
            m_hasDragSnapshot = false;
            RefreshAtomInspectorUI();
            RefreshSolutionMatrixUI();
            if (m_statusBar) {
                m_statusBar->SetStatusText(wxString::Format(
                    L"Propojení (1/2): Vybrán atom mol%02d ('%s'). Nyní klikněte na DRUHÝ atom v mapě pro jejich automatické spojení!",
                    hitAtom, lvl.molecules[hitAtom].name));
            }
            m_canvas->Refresh(false);
            return;
        }

        int idxA = m_linkSourceAtomIndex, idxB = hitAtom;
        int gfxA = lvl.molecules[idxA].type + 9, gfxB = lvl.molecules[idxB].type + 9;

        const int dirs[8][2] = {
            { 1, 0 },{ -1, 0 },{ 0, 1 },{ 0, -1 },
            { 1, 1 },{ -1, -1 },{ 1, -1 },{ -1, 1 }
        };

        std::vector<wxPoint> matchingDirs;
        for (int d = 0; d < 8; ++d) {
            int dx = dirs[d][0], dy = dirs[d][1];
            if (AtomHasFoot(gfxA, dx, dy) && AtomHasFoot(gfxB, -dx, -dy)) {
                matchingDirs.push_back(wxPoint(dx, dy));
            }
        }

        if (matchingDirs.empty()) {
            m_hasDragSnapshot = false;
            m_linkSourceAtomIndex = -1;
            wxMessageBox(wxString::Format(
                L"Atom mol%02d ('%s', Typ %d) a atom mol%02d ('%s', Typ %d) nemají proti sobě kompatibilní vazební nožičky!\n"
                L"Zkontrolujte orientaci vazeb obou atomů.",
                idxA, lvl.molecules[idxA].name, lvl.molecules[idxA].type,
                idxB, lvl.molecules[idxB].name, lvl.molecules[idxB].type),
                L"Nekompatibilní vazba atomů", wxOK | wxICON_WARNING);
            return;
        }

        wxPoint bestDir = matchingDirs[0];
        if (matchingDirs.size() > 1) {
            double mapDx = lvl.molecules[idxB].x - lvl.molecules[idxA].x;
            double mapDy = lvl.molecules[idxB].y - lvl.molecules[idxA].y;
            double bestDot = -1e9;
            for (const auto& md : matchingDirs) {
                double dot = md.x * mapDx + md.y * mapDy;
                if (dot > bestDot) { bestDot = dot; bestDir = md; }
            }
        }

        int posAr = -1, posAc = -1, posBr = -1, posBc = -1;
        for (int r = 0; r < 4; ++r) {
            for (int c = 0; c < 9; ++c) {
                if (lvl.solutionGrid[r][c] == idxA) { posAr = r; posAc = c; }
                if (lvl.solutionGrid[r][c] == idxB) { posBr = r; posBc = c; }
            }
        }

        if (posAr == -1 && posBr == -1) {
            posAr = std::clamp(1, std::max(0, -bestDir.y), std::min(3, 3 - bestDir.y));
            posAc = std::clamp(1, std::max(0, -bestDir.x), std::min(8, 8 - bestDir.x));
            SetSolutionMatrixCell(lvl, posAr, posAc, idxA);
            SetSolutionMatrixCell(lvl, posAr + bestDir.y, posAc + bestDir.x, idxB);
        }
        else if (posAr != -1) {
            int targetR = posAr + bestDir.y, targetC = posAc + bestDir.x;
            int shiftR = (targetR < 0) ? -targetR : (targetR >= 4) ? (3 - targetR) : 0;
            int shiftC = (targetC < 0) ? -targetC : (targetC >= 9) ? (8 - targetC) : 0;
            if (shiftR != 0 || shiftC != 0) {
                int tempGrid[4][9];
                for (int r = 0; r < 4; ++r) for (int c = 0; c < 9; ++c) tempGrid[r][c] = -1;
                for (int r = 0; r < 4; ++r) {
                    for (int c = 0; c < 9; ++c) {
                        if (lvl.solutionGrid[r][c] >= 0) {
                            int nr = r + shiftR, nc = c + shiftC;
                            if (nr >= 0 && nr < 4 && nc >= 0 && nc < 9) tempGrid[nr][nc] = lvl.solutionGrid[r][c];
                        }
                    }
                }
                for (int r = 0; r < 4; ++r) for (int c = 0; c < 9; ++c) lvl.solutionGrid[r][c] = tempGrid[r][c];
                posAr += shiftR; posAc += shiftC;
                targetR = posAr + bestDir.y; targetC = posAc + bestDir.x;
            }
            if (targetR >= 0 && targetR < 4 && targetC >= 0 && targetC < 9) {
                SetSolutionMatrixCell(lvl, targetR, targetC, idxB);
            }
        }
        else if (posBr != -1) {
            int targetR = posBr - bestDir.y, targetC = posBc - bestDir.x;
            int shiftR = (targetR < 0) ? -targetR : (targetR >= 4) ? (3 - targetR) : 0;
            int shiftC = (targetC < 0) ? -targetC : (targetC >= 9) ? (8 - targetC) : 0;
            if (shiftR != 0 || shiftC != 0) {
                int tempGrid[4][9];
                for (int r = 0; r < 4; ++r) for (int c = 0; c < 9; ++c) tempGrid[r][c] = -1;
                for (int r = 0; r < 4; ++r) {
                    for (int c = 0; c < 9; ++c) {
                        if (lvl.solutionGrid[r][c] >= 0) {
                            int nr = r + shiftR, nc = c + shiftC;
                            if (nr >= 0 && nr < 4 && nc >= 0 && nc < 9) tempGrid[nr][nc] = lvl.solutionGrid[r][c];
                        }
                    }
                }
                for (int r = 0; r < 4; ++r) for (int c = 0; c < 9; ++c) lvl.solutionGrid[r][c] = tempGrid[r][c];
                posBr += shiftR; posBc += shiftC;
                targetR = posBr - bestDir.y; targetC = posBc - bestDir.x;
            }
            if (targetR >= 0 && targetR < 4 && targetC >= 0 && targetC < 9) {
                SetSolutionMatrixCell(lvl, targetR, targetC, idxA);
            }
        }

        m_linkSourceAtomIndex = idxB;
        RefreshAtomInspectorUI();
        RefreshSolutionMatrixUI();
        if (m_statusBar) {
            m_statusBar->SetStatusText(wxString::Format(
                L"Propojeno: mol%02d ('%s') <-> mol%02d ('%s')! Klikněte na další atom pro pokračování vazby (Pravé tlačítko = ukončit řetězec).",
                idxA, lvl.molecules[idxA].name, idxB, lvl.molecules[idxB].name));
        }
        m_canvas->Refresh(false);
        return;
    }

    // 2. Atom placement / move tool (Tool 6 / A mode — Layer 2)
    if (m_toolMode == 6) {
        if (m_activeLayer != 1) {
            if (m_statusBar) m_statusBar->SetStatusText(L"Pro umísťování a posun atomů musíte být na Vrstvě 2 (Atomy)!");
            return;
        }

        if (GetLevelCell(curId, gX, gY) != 1) {
            if (!isDrag) {
                m_hasDragSnapshot = false;
                wxMessageBox(L"Atomy lze umístit pouze na podlahu ('1'), nikoliv do zdi ('2') nebo prázdna ('0')!",
                    L"Nepovolené umístění atomu", wxOK | wxICON_WARNING);
            }
            return;
        }

        auto& lvl = m_canvas->GetAtomixConfigMutable().levels[curId];
        int existingAtom = findAtomAtCell(gX, gY);

        if (isDrag) {
            if (existingAtom == -1 && m_selectedAtomIndex >= 0 && m_selectedAtomIndex < (int)lvl.molecules.size()) {
                lvl.molecules[m_selectedAtomIndex].x = gX;
                lvl.molecules[m_selectedAtomIndex].y = gY;
                RefreshAtomInspectorUI();
                RefreshSolutionMatrixUI();
            }
            return;
        }

        if (existingAtom >= 0) {
            m_hasDragSnapshot = false;
            m_selectedAtomIndex = existingAtom;
            m_canvas->SetAtomixSelectedInspectorItem("mol_" + std::to_string(existingAtom));
            RefreshAtomInspectorUI();
            RefreshSolutionMatrixUI();
            return;
        }

        std::string sym = m_panel->TxtCtrl_AtomText->GetValue().ToStdString();
        if (sym.empty()) sym = m_selectedAtomSymbol.empty() ? "H" : m_selectedAtomSymbol;

        AtomixMolecule newMol;
        newMol.name = sym;
        newMol.type = m_selectedAtomType;
        newMol.x = gX;
        newMol.y = gY;
        int newIdx = (int)lvl.molecules.size();
        if (newIdx < 4) newMol.connections.assign(lvl.solutionGrid[newIdx], lvl.solutionGrid[newIdx] + 9);
        else newMol.connections.assign(9, -1);

        lvl.molecules.push_back(newMol);
        m_selectedAtomIndex = newIdx;
        m_canvas->SetAtomixSelectedInspectorItem("mol_" + std::to_string(m_selectedAtomIndex));

        RefreshAtomInspectorUI();
        RefreshSolutionMatrixUI();
        RefreshLevelDropdown();
        m_canvas->Refresh(false);
        return;
    }

    // 3. Select tool (Tool 0)
    if (m_toolMode == 0) {
        if (!isDrag) {
            if (m_activeLayer == 1 || m_activeLayer == 2) {
                m_canvas->SetAtomixSelectedCell(wxPoint(-1, -1));
                int hitAtom = findAtomAtCell(gX, gY);
                if (hitAtom >= 0) {
                    m_selectedAtomIndex = hitAtom;
                    const auto& m = m_canvas->GetAtomixConfig().levels.at(curId).molecules[hitAtom];
                    m_selectedAtomType = m.type;
                    m_selectedAtomSymbol = m.name;
                    m_canvas->SetAtomixSelectedInspectorItem("mol_" + std::to_string(hitAtom));
                    RefreshAtomInspectorUI();
                    RefreshSolutionMatrixUI();

                    if (m_contentBrowser) {
                        m_isUpdatingUI = true;
                        for (size_t i = 0; i < m_browserMeta.size(); ++i) {
                            if (m_browserMeta[i].category == 1 && m_browserMeta[i].tileOrAtomType == m.type) {
                                m_contentBrowser->SetItemState((long)i, wxLIST_STATE_SELECTED | wxLIST_STATE_FOCUSED, wxLIST_STATE_SELECTED | wxLIST_STATE_FOCUSED);
                                m_contentBrowser->EnsureVisible((long)i);
                            }
                            else {
                                m_contentBrowser->SetItemState((long)i, 0, wxLIST_STATE_SELECTED);
                            }
                        }
                        m_isUpdatingUI = false;
                    }
                }
                else {
                    m_canvas->SetAtomixSelectedInspectorItem("none");
                }
                return;
            }

            m_canvas->SetAtomixSelectedInspectorItem("none");
            m_canvas->SetAtomixSelectedCell(wxPoint(gX, gY));
            int cellVal = GetLevelCell(curId, gX, gY);
            if (cellVal == 1 || cellVal == 2) {
                m_selectedTileVal = cellVal;
                RefreshLayerNotebookPage();
                if (m_contentBrowser) {
                    m_isUpdatingUI = true;
                    for (size_t i = 0; i < m_browserMeta.size(); ++i) {
                        if (m_browserMeta[i].category == 0 && m_browserMeta[i].tileOrAtomType == cellVal) {
                            m_contentBrowser->SetItemState((long)i, wxLIST_STATE_SELECTED | wxLIST_STATE_FOCUSED, wxLIST_STATE_SELECTED | wxLIST_STATE_FOCUSED);
                            m_contentBrowser->EnsureVisible((long)i);
                        }
                        else {
                            m_contentBrowser->SetItemState((long)i, 0, wxLIST_STATE_SELECTED);
                        }
                    }
                    m_isUpdatingUI = false;
                }
            }
        }
        return;
    }

    int paintVal = (m_toolMode == 2) ? 0 : m_selectedTileVal;

    // 4. Brush (Tool 1) & Eraser (Tool 2)
    if (m_toolMode == 1 || m_toolMode == 2) {
        if (m_activeLayer == 1) {
            if (m_toolMode == 2 && !isDrag) {
                int hitAtom = findAtomAtCell(gX, gY);
                if (hitAtom >= 0) { m_selectedAtomIndex = hitAtom; DeleteSelected(); }
            }
            return;
        }

        if (m_activeLayer == 2) {
            if (m_toolMode == 2 && !isDrag) {
                int hitAtom = findAtomAtCell(gX, gY);
                if (hitAtom >= 0 && m_canvas->GetAtomixConfig().levels.count(curId)) {
                    auto& lvl = m_canvas->GetAtomixConfigMutable().levels[curId];
                    SetSolutionMatrixCell(lvl, 0, 0, lvl.solutionGrid[0][0]);
                    for (int r = 0; r < 4; ++r)
                        for (int c = 0; c < 9; ++c)
                            if (lvl.solutionGrid[r][c] == hitAtom) lvl.solutionGrid[r][c] = -1;
                    for (int r = 0; r < 4 && r < (int)lvl.molecules.size(); ++r) {
                        lvl.molecules[r].connections.assign(lvl.solutionGrid[r], lvl.solutionGrid[r] + 9);
                    }
                    RefreshSolutionMatrixUI();
                }
            }
            return;
        }

        if (m_activeLayer != 0) return;

        int bw = m_panel->SpnCtrl_XSizeBrush->GetValue();
        int bh = m_panel->SpnCtrl_YSizeBrush->GetValue();
        bool blockedByAtom = false;

        for (int dy = 0; dy < bh; ++dy) {
            for (int dx = 0; dx < bw; ++dx) {
                int tx = gX + dx, ty = gY + dy;
                if (tx < 0 || tx >= 32 || ty < 0 || ty >= 24) continue;
                if (paintVal != 1 && findAtomAtCell(tx, ty) >= 0) { blockedByAtom = true; continue; }
                SetLevelCell(curId, tx, ty, paintVal);
            }
        }
        if (blockedByAtom && !isDrag) {
            wxMessageBox(L"Nelze smazat nebo zazdít podlahu ('1'), na které leží atom!",
                L"Kolize s atomem", wxOK | wxICON_WARNING);
        }
    }
    else if (m_toolMode == 3 && !isDrag && m_activeLayer == 0) {
        FloodFillLayer(curId, gX, gY, paintVal);
    }
    else if (m_toolMode == 5 && !isDrag) {
        if (m_activeLayer == 1) {
            int hitAtom = findAtomAtCell(gX, gY);
            if (hitAtom >= 0) {
                const auto& m = m_canvas->GetAtomixConfig().levels.at(curId).molecules[hitAtom];
                m_selectedAtomIndex = hitAtom;
                m_selectedAtomType = m.type;
                m_selectedAtomSymbol = m.name;
                m_panel->TxtCtrl_AtomText->SetValue(wxString::FromUTF8(m.name));
                SetToolMode(6);
                RefreshAtomInspectorUI();
            }
        }
        else if (m_activeLayer == 0) {
            int sampled = GetLevelCell(curId, gX, gY);
            if (sampled == 1 || sampled == 2) {
                m_selectedTileVal = sampled;
                RefreshLayerNotebookPage();
                SetToolMode(1);
            }
        }
    }
}

void AtomixEditor::HandleCanvasMouseUp(int gX, int gY, float worldX, float worldY) {
    (void)worldX; (void)worldY;
    if (!m_canvas) return;
    int curId = GetActiveLevelId();

    if (m_toolMode == 4 && m_activeLayer == 0) {
        wxPoint start = m_canvas->GetAtomixRectStart();
        if (start.x >= 0 && start.y >= 0) {
            int x1 = std::max(0, std::min(start.x, gX)), y1 = std::max(0, std::min(start.y, gY));
            int x2 = std::min(31, std::max(start.x, gX)), y2 = std::min(23, std::max(start.y, gY));
            bool blockedByAtom = false;

            for (int y = y1; y <= y2; ++y) {
                for (int x = x1; x <= x2; ++x) {
                    if (m_selectedTileVal != 1 && m_canvas->GetAtomixConfig().levels.count(curId)) {
                        bool hasAtom = false;
                        for (const auto& m : m_canvas->GetAtomixConfig().levels.at(curId).molecules) {
                            if (m.x == x && m.y == y) { hasAtom = true; break; }
                        }
                        if (hasAtom) { blockedByAtom = true; continue; }
                    }
                    SetLevelCell(curId, x, y, m_selectedTileVal);
                }
            }
            if (blockedByAtom) {
                wxMessageBox(L"Některé buňky nebyly přepsány, protože na nich leží atom!",
                    L"Kolize s atomem", wxOK | wxICON_WARNING);
            }
        }
    }

    if (m_hasDragSnapshot) {
        m_hasDragSnapshot = false;
        AtomixSnapshot after = CaptureSnapshot();
        PushHistory("Úprava v plátně Atomix", m_dragStartSnapshot, after);
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
    }
}

void AtomixEditor::SetToolMode(int mode) {
    m_toolMode = mode;
    m_linkSourceAtomIndex = -1;
    if (m_canvas) m_canvas->SetAtomixToolMode(mode);

    if (mode == 6 && m_activeLayer != 1) {
        m_activeLayer = 1;
        RefreshLayerNotebookPage();
        RefreshAtomInspectorUI();
        PopulateContentBrowserForLayer();
    }
    else if (mode == 7 && m_activeLayer != 2) {
        m_activeLayer = 2;
        RefreshLayerNotebookPage();
        RefreshSolutionMatrixUI();
        PopulateContentBrowserForLayer();
    }
}

void AtomixEditor::ToggleLinkAtomsTool() {
    if (m_toolMode == 7) SetToolMode(0);
    else SetToolMode(7);
}

void AtomixEditor::ToggleGrid() {
    if (m_canvas) m_canvas->SetAtomixShowGrid(!m_canvas->IsAtomixGridShown());
}

void AtomixEditor::ToggleSnap() {
    if (m_canvas) m_canvas->SetAtomixSnapToGrid(!m_canvas->IsAtomixSnapEnabled());
}

void AtomixEditor::DeleteSelected() {
    if (!m_canvas) return;
    int curId = GetActiveLevelId();
    if (!m_canvas->GetAtomixConfig().levels.count(curId)) return;

    // Layer 1: Delete selected tile
    if (m_activeLayer == 0) {
        wxPoint sel = m_canvas->GetAtomixSelectedCell();
        if (sel.x >= 0 && sel.x < 32 && sel.y >= 0 && sel.y < 24) {
            for (const auto& m : m_canvas->GetAtomixConfig().levels.at(curId).molecules) {
                if (m.x == sel.x && m.y == sel.y) {
                    wxMessageBox(L"Nelze smazat podlahu, na které leží atom!", L"Kolize s atomem", wxOK | wxICON_WARNING);
                    return;
                }
            }
            AtomixSnapshot before = CaptureSnapshot();
            SetLevelCell(curId, sel.x, sel.y, 0);
            AtomixSnapshot after = CaptureSnapshot();
            PushHistory("Smazání dlaždice Atomix", before, after);
            m_canvas->Refresh(false);
        }
        return;
    }

    // Layer 3: Unlink selected atom from solution matrix
    if (m_activeLayer == 2) {
        auto& lvl = m_canvas->GetAtomixConfigMutable().levels[curId];
        AtomixSnapshot before = CaptureSnapshot();
        for (int r = 0; r < 4; ++r)
            for (int c = 0; c < 9; ++c)
                if (lvl.solutionGrid[r][c] == m_selectedAtomIndex) lvl.solutionGrid[r][c] = -1;
        for (int r = 0; r < 4 && r < (int)lvl.molecules.size(); ++r) {
            lvl.molecules[r].connections.assign(lvl.solutionGrid[r], lvl.solutionGrid[r] + 9);
        }
        AtomixSnapshot after = CaptureSnapshot();
        PushHistory("Odebrání atomu z matice řešení", before, after);
        RefreshSolutionMatrixUI();
        m_canvas->Refresh(false);
        return;
    }

    // Layer 2: Delete selected atom and reindex solution matrix references
    auto& lvl = m_canvas->GetAtomixConfigMutable().levels[curId];
    if (m_selectedAtomIndex < 0 || m_selectedAtomIndex >= (int)lvl.molecules.size()) return;

    AtomixSnapshot before = CaptureSnapshot();
    int delIdx = m_selectedAtomIndex;

    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 9; ++c) {
            int v = lvl.solutionGrid[r][c];
            if (v == delIdx) lvl.solutionGrid[r][c] = -1;
            else if (v > delIdx) lvl.solutionGrid[r][c] = v - 1;
        }
    }

    lvl.molecules.erase(lvl.molecules.begin() + delIdx);

    for (size_t r = 0; r < lvl.molecules.size(); ++r) {
        if (r < 4) lvl.molecules[r].connections.assign(lvl.solutionGrid[r], lvl.solutionGrid[r] + 9);
        else lvl.molecules[r].connections.assign(9, -1);
    }

    m_selectedAtomIndex = std::max(0, delIdx - 1);
    m_linkSourceAtomIndex = -1;
    m_canvas->SetAtomixSelectedInspectorItem("none");

    AtomixSnapshot after = CaptureSnapshot();
    PushHistory("Smazání atomu", before, after);
    RefreshAtomInspectorUI();
    RefreshSolutionMatrixUI();
    RefreshLevelDropdown();
    if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
    m_canvas->Refresh(false);
}

// Validates that every active level has a non-empty solution matrix, then encodes to Edited/ and DB.
bool AtomixEditor::SilentSave() {
    if (!m_projectManager || !m_canvas) return false;

    for (const auto& [lvlId, lvl] : m_canvas->GetAtomixConfig().levels) {
        if (lvl.mname == "-1" || lvl.molecules.empty()) continue;

        std::set<int> placedInMatrix;
        for (int r = 0; r < 4; ++r) {
            for (int c = 0; c < 9; ++c) {
                int aIdx = GetSolutionMatrixCell(lvl, r, c);
                if (aIdx >= 0 && aIdx < (int)lvl.molecules.size()) placedInMatrix.insert(aIdx);
            }
        }

        if (placedInMatrix.empty()) {
            wxMessageBox(wxString::Format(
                L"Nelze uložit ani spustit test hry!\n\n"
                L"V úrovni %d je prázdná matice řešení molekuly (Vrstva 3: mol00..mol03)!\n"
                L"Zapojte prosím alespoň cílovou molekulu.",
                lvlId),
                L"Prázdná matice řešení", wxOK | wxICON_ERROR);
            return false;
        }
    }

    std::filesystem::path editRoot = m_projectManager->GetCurrentProject().projectRoot / "Edit";
    std::string cdrIssue = m_projectManager->GetCurrentProject().cdrIssue;
    std::string relPath = AtomixEncoder::ResolveValidatedRelativePath(m_minigameName, editRoot, cdrIssue);

    std::filesystem::path origPath = m_projectManager->GetOriginalFilePath(relPath);
    std::filesystem::path targetEditedPath = m_projectManager->GetEditedFilePath(relPath);

    if (AtomixEncoder::Encode(m_canvas->GetAtomixConfig(), origPath, targetEditedPath)) {
        std::ifstream in(targetEditedPath, std::ios::binary);
        std::ostringstream ss;
        ss << in.rdbuf();
        m_projectManager->SaveIniModification(relPath, ss.str());

        if (m_medalsDirty) { SaveMedalsToCdromekIni(); m_medalsDirty = false; }
        m_isDirty = false;
        UpdateTitleDirtyState();
        return true;
    }
    return false;
}

bool AtomixEditor::Save() {
    if (!m_isDirty) {
        wxMessageBox(L"Nejsou k dispozici žádné neuložené změny.", L"Info", wxOK | wxICON_INFORMATION);
        return true;
    }
    if (SilentSave()) {
        if (m_statusBar) m_statusBar->SetStatusText(L"Minihra Atomix byla úspěšně uložena do složky Edited a DB.");
        wxMessageBox(L"Změny v minihře Atomix byly úspěšně uloženy!", L"Uloženo", wxOK | wxICON_INFORMATION);
        return true;
    }
    return false;
}

void AtomixEditor::RevertChanges() {
    if (!m_projectManager || !m_canvas) return;
    if (wxMessageBox(L"Opravdu chcete obnovit původní INI soubor minihry Atomix a zahodit všechny úpravy?",
        L"Obnovit původní soubor", wxYES_NO | wxICON_WARNING) != wxYES) return;

    std::filesystem::path editRoot = m_projectManager->GetCurrentProject().projectRoot / "Edit";
    std::string cdrIssue = m_projectManager->GetCurrentProject().cdrIssue;
    std::string relPath = AtomixEncoder::ResolveValidatedRelativePath(m_minigameName, editRoot, cdrIssue);

    m_projectManager->ClearIniModifications(relPath);
    std::filesystem::path editedPath = m_projectManager->GetEditedFilePath(relPath);
    if (std::filesystem::exists(editedPath)) {
        std::error_code ec;
        std::filesystem::remove(editedPath, ec);
    }

    GlobalHistory::GetInstance().ClearHistory();
    m_canvas->SetSelectedMazeIndex(m_canvas->GetSelectedMazeIndex());

    m_isDirty = false;
    UpdateTitleDirtyState();
    RefreshAllUI();
    if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
    m_canvas->Refresh(false);
}
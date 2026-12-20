#include "QuixyEditor.h"
#include "QuixyEncoder.h"
#include "RomCanvas.h"
#include "ProjectManager.h"
#include "GlobalHistory.h"
#include <wx/msgdlg.h>
#include <wx/imaglist.h>
#include <wx/dcmemory.h>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cmath>

// Undo/redo command wrapping full QuixyEditor state snapshots (config, level, block selection, master INI params).
class QuixyEditCommand : public ICommand {
private:
    std::string m_desc;
    std::function<void()> m_undo;
    std::function<void()> m_redo;
public:
    QuixyEditCommand(std::string desc, std::function<void()> undo, std::function<void()> redo)
        : m_desc(std::move(desc)), m_undo(std::move(undo)), m_redo(std::move(redo)) {}
    void Execute() override { if (m_redo) m_redo(); }
    void Undo() override { if (m_undo) m_undo(); }
    std::string GetModuleName() const override { return "ROM Editor"; }
    std::string GetDescription() const override { return m_desc; }
};

static void ToLowerQxy(std::string& s) {
    std::transform(s.begin(), s.end(), s.begin(),
        [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
}

// ============================================================================
// Construction, Snapshots & Master INI Persistence
// ============================================================================

QuixyEditor::QuixyEditor(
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
        m_panel = new P_MiniGameQuixyPanel(m_toolsContainer);
        if (m_panel->SpnCtrl_BonusDelay) m_panel->SpnCtrl_BonusDelay->SetRange(0, 99999);
        // Brush size controls are unused because Quixy draws arbitrary-sized obstacle rectangles
        if (m_panel->SpnCtrl_XSizeBrush) m_panel->SpnCtrl_XSizeBrush->Enable(false);
        if (m_panel->SpnCtrl_YSizeBrush) m_panel->SpnCtrl_YSizeBrush->Enable(false);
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

QuixyEditor::~QuixyEditor() {}

int QuixyEditor::GetActiveLevelId() const {
    return m_canvas ? m_canvas->GetQuixySelectedLevel() : 1;
}

void QuixyEditor::SetActiveLevelId(int lvl) {
    if (!m_canvas) return;
    m_selectedBlock = -1;
    m_canvas->SetQuixySelectedBlock(-1);
    m_canvas->SetQuixySelectedLevel(lvl);
    m_canvas->Refresh(false);
}

QuixyEditor::QuixySnapshot QuixyEditor::CaptureSnapshot() const {
    QuixySnapshot snap;
    if (m_canvas) {
        snap.cfg = m_canvas->GetQuixyConfig();
        snap.selectedLevel = GetActiveLevelId();
    }
    snap.selectedBlock = m_selectedBlock;
    snap.bronzeMedal = m_bronzeMedal;
    snap.silverMedal = m_silverMedal;
    snap.goldMedal = m_goldMedal;
    snap.hiScore = m_hiScore;
    return snap;
}

void QuixyEditor::ApplySnapshot(const QuixySnapshot& snap) {
    if (!m_canvas) return;
    m_canvas->GetQuixyConfigMutable() = snap.cfg;
    m_canvas->SetQuixySelectedLevel(snap.selectedLevel);
    m_selectedBlock = snap.selectedBlock;
    m_canvas->SetQuixySelectedBlock(m_selectedBlock);
    m_bronzeMedal = snap.bronzeMedal;
    m_silverMedal = snap.silverMedal;
    m_goldMedal = snap.goldMedal;
    m_hiScore = snap.hiScore;
    MarkDirty();
    RefreshAllUI();
    m_canvas->Refresh(false);
}

void QuixyEditor::PushHistory(const std::string& desc, const QuixySnapshot& before, const QuixySnapshot& after) {
    MarkDirty();
    GlobalHistory::GetInstance().AddCommand(std::make_shared<QuixyEditCommand>(
        desc,
        [this, before]() { ApplySnapshot(before); },
        [this, after]() { ApplySnapshot(after); }
    ));
}

void QuixyEditor::MarkDirty() {
    m_isDirty = true;
    UpdateTitleDirtyState();
}

void QuixyEditor::UpdateTitleDirtyState() {
    if (!m_editorTitle) return;
    wxString label = m_editorTitle->GetLabel();
    if (m_isDirty) {
        if (!label.EndsWith(" *")) m_editorTitle->SetLabel(label + " *");
    }
    else {
        if (label.EndsWith(" *")) m_editorTitle->SetLabel(label.Left(label.Length() - 2));
    }
}

std::string QuixyEditor::ResolveMasterIniRelPath() const {
    if (!m_projectManager) return "Exported-cdromek.res/cdromek.ini";
    std::filesystem::path editRoot = m_projectManager->GetCurrentProject().projectRoot / "Edit";
    std::string cdrIssue = m_projectManager->GetCurrentProject().cdrIssue;

    if (!cdrIssue.empty()) {
        std::string issueName = "cdromek_" + cdrIssue + ".ini";
        if (std::filesystem::exists(editRoot / "Edited" / issueName) ||
            std::filesystem::exists(editRoot / "Exported-cdromek.res" / issueName) ||
            std::filesystem::exists(editRoot / issueName)) {
            return "Exported-cdromek.res/" + issueName;
        }
    }
    return "Exported-cdromek.res/cdromek.ini";
}

void QuixyEditor::LoadMasterParamsFromCdromekIni() {
    m_bronzeMedal = 0; m_silverMedal = 0; m_goldMedal = 0; m_hiScore = 0;
    if (!m_projectManager) return;

    std::filesystem::path editRoot = m_projectManager->GetCurrentProject().projectRoot / "Edit";
    std::string relMaster = ResolveMasterIniRelPath();
    std::string fileName = std::filesystem::path(relMaster).filename().string();

    std::filesystem::path cdrPath = editRoot / "Edited" / fileName;
    if (!std::filesystem::exists(cdrPath)) cdrPath = editRoot / relMaster;
    if (!std::filesystem::exists(cdrPath)) cdrPath = editRoot / fileName;
    if (!std::filesystem::exists(cdrPath)) return;

    std::ifstream in(cdrPath);
    std::string line, curSec;
    while (std::getline(in, line)) {
        size_t f = line.find_first_not_of(" \t\r\n");
        if (f == std::string::npos) continue;
        std::string trimmed = line.substr(f, line.find_last_not_of(" \t\r\n") - f + 1);
        if (trimmed.empty() || trimmed[0] == ';' || trimmed.find("//") == 0) continue;
        if (trimmed.front() == '[' && trimmed.back() == ']') {
            curSec = trimmed.substr(1, trimmed.size() - 2);
            ToLowerQxy(curSec);
        }
        else if (curSec.find("quixy") == 0) {
            size_t eq = trimmed.find('=');
            if (eq != std::string::npos) {
                std::string k = trimmed.substr(0, eq);
                std::string v = trimmed.substr(eq + 1);
                ToLowerQxy(k);
                if (k == "medalsafter") {
                    std::stringstream ss(v);
                    std::string b, s, g;
                    if (std::getline(ss, b, ',') && std::getline(ss, s, ',') && std::getline(ss, g, ',')) {
                        try { m_bronzeMedal = std::stoi(b); m_silverMedal = std::stoi(s); m_goldMedal = std::stoi(g); }
                        catch (...) {}
                    }
                }
                else if (k == "hiscore") {
                    try { m_hiScore = std::stoi(v); }
                    catch (...) {}
                }
            }
        }
    }
}

void QuixyEditor::SaveMasterParamsToCdromekIni() {
    if (!m_projectManager) return;

    std::filesystem::path editRoot = m_projectManager->GetCurrentProject().projectRoot / "Edit";
    std::string relMaster = ResolveMasterIniRelPath();
    std::string fileName = std::filesystem::path(relMaster).filename().string();

    std::filesystem::path origCdr = editRoot / "Edited" / fileName;
    if (!std::filesystem::exists(origCdr)) origCdr = editRoot / relMaster;
    if (!std::filesystem::exists(origCdr)) origCdr = editRoot / fileName;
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
            ToLowerQxy(curSec);
            lines.push_back(line);
            continue;
        }
        if (curSec.find("quixy") == 0) {
            size_t eq = trimmed.find('=');
            if (eq != std::string::npos && trimmed[0] != ';') {
                std::string k = trimmed.substr(0, eq);
                ToLowerQxy(k);
                if (k == "medalsafter") { lines.push_back("medalsafter=" + medalsVal); continue; }
                if (k == "hiscore") { lines.push_back("hiscore=" + std::to_string(m_hiScore)); continue; }
            }
        }
        lines.push_back(line);
    }
    in.close();

    std::filesystem::path targetCdr = m_projectManager->GetEditedFilePath(relMaster);
    std::ofstream out(targetCdr, std::ios::binary | std::ios::trunc);
    if (out.is_open()) {
        std::ostringstream fullContent;
        for (const auto& l : lines) { out << l << "\r\n"; fullContent << l << "\r\n"; }
        out.close();
        m_projectManager->SaveIniModification(relMaster, fullContent.str());
    }
}

// ============================================================================
// Geometry Helpers & TXF Text Resolution
// ============================================================================

int QuixyEditor::SnapCoord(float val) const {
    if (m_canvas && m_canvas->IsQuixySnapEnabled()) {
        return (int)(std::round(val / 25.0f) * 25.0f);
    }
    return (int)std::round(val);
}

// Returns the topmost obstacle block index containing (wx, wy), or -1 if none.
int QuixyEditor::HitTestBlock(int levelId, float wx, float wy) const {
    if (!m_canvas) return -1;
    const auto& lvls = m_canvas->GetQuixyConfig().levels;
    if (!lvls.count(levelId)) return -1;
    const auto& blocks = lvls.at(levelId).blocks;
    for (int i = (int)blocks.size() - 1; i >= 0; --i) {
        const auto& b = blocks[i];
        if (wx >= b.x && wx <= b.x + b.w && wy >= b.y && wy <= b.y + b.h) return i;
    }
    return -1;
}

wxString QuixyEditor::ResolveTxfText(int textId) const {
    if (!m_canvas || textId < 0) return L"(Žádný text)";
    const auto& txf = m_canvas->GetTxfScene();
    for (const auto& entry : txf.entries) {
        if (entry.id == textId) {
            wxString txt = wxString::FromUTF8(entry.rawText.c_str());
            if (txt.IsEmpty()) {
                wxCSConv conv1250(wxFONTENCODING_CP1250);
                txt = wxString(entry.rawText.c_str(), conv1250);
            }
            txt.Replace("\r", "");
            txt.Replace("\n", " ");
            return wxString::Format(L"[%d] %s", textId, txt);
        }
    }
    return wxString::Format(L"[%d] (Nenalezeno v .txf)", textId);
}

void QuixyEditor::PopulateTxfDropdown() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;
    m_panel->ChC_ChangeText->Freeze();
    m_panel->ChC_ChangeText->Clear();
    m_txfChoiceIds.clear();

    const auto& txf = m_canvas->GetTxfScene();
    wxArrayString items;
    items.Alloc(txf.entries.size() + 1);
    m_txfChoiceIds.reserve(txf.entries.size() + 1);

    items.Add(L"(-1) Žádný text");
    m_txfChoiceIds.push_back(-1);

    for (const auto& entry : txf.entries) {
        if (entry.partIndex != 0) continue;
        wxString txt;
        if (txf.isV42) txt = wxString::FromUTF8(entry.rawText.c_str());
        else {
            wxCSConv conv1250(wxFONTENCODING_CP1250);
            txt = wxString(entry.rawText.c_str(), conv1250);
            if (txt.IsEmpty() && !entry.rawText.empty()) txt = wxString::From8BitData(entry.rawText.c_str());
        }
        txt.Replace("\r", "");
        txt.Replace("\n", " ");
        txt.Trim(true).Trim(false);
        if (txt.IsEmpty()) continue;
        if (txt.Length() > 35) txt = txt.Left(35) + "...";

        items.Add(wxString::Format("[%d] %s", entry.id, txt));
        m_txfChoiceIds.push_back(entry.id);
    }

    m_panel->ChC_ChangeText->Append(items);
    m_panel->ChC_ChangeText->Thaw();
    m_isUpdatingUI = false;
}

void QuixyEditor::SyncTxfDropdownSelection() {
    if (!m_panel || !m_canvas || m_txfChoiceIds.empty()) return;
    m_isUpdatingUI = true;

    int targetId = -1;
    const auto& lvls = m_canvas->GetQuixyConfig().levels;
    int curId = GetActiveLevelId();
    if (lvls.count(curId)) targetId = lvls.at(curId).textId;

    auto it = std::find(m_txfChoiceIds.begin(), m_txfChoiceIds.end(), targetId);
    if (it != m_txfChoiceIds.end()) m_panel->ChC_ChangeText->SetSelection(static_cast<int>(it - m_txfChoiceIds.begin()));
    else m_panel->ChC_ChangeText->SetSelection(0);
    m_isUpdatingUI = false;
}

// ============================================================================
// Edit Mode & Panel Event Bindings
// ============================================================================

void QuixyEditor::EnterEditMode() {
    if (!m_canvas || !m_panel || !m_toolsContainer) return;
    if (!m_canvas->GetQuixyConfig().isQuixy) return;

    int idx = m_canvas->GetSelectedMazeIndex();
    const auto& vars = m_canvas->GetMazeVariants();
    m_minigameName = (idx > 0 && idx < (int)vars.size()) ? vars[idx].name : "quixy";

    m_isActive = true;
    m_activeLayer = 0;
    m_selectedBlock = -1;

    m_canvas->SetQuixyEditMode(true);
    m_canvas->SetQuixySelectedBlock(-1);
    m_canvas->cb_OnQuixyCanvasAction = [this](float wX, float wY, bool isRight, bool isDrag) {
        HandleCanvasAction(wX, wY, isRight, isDrag);
        };
    m_canvas->cb_OnQuixyCanvasMouseUp = [this](float wX, float wY) {
        HandleCanvasMouseUp(wX, wY);
        };

    LoadMasterParamsFromCdromekIni();

    for (auto node = m_toolsContainer->GetChildren().GetFirst(); node; node = node->GetNext()) {
        node->GetData()->Hide();
    }
    wxSizer* sizer = m_toolsContainer->GetSizer();
    if (!sizer) { sizer = new wxBoxSizer(wxVERTICAL); m_toolsContainer->SetSizer(sizer); }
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
    PopulateTxfDropdown();
    RefreshAllUI();
    PopulateContentBrowser();

    if (m_statusBar) {
        m_statusBar->SetStatusText(wxString::Format(L"Režim úprav Quixy (%s) AKTIVOVÁN.", m_minigameName));
    }
}

void QuixyEditor::ExitEditMode() {
    if (!m_isActive) return;
    m_isActive = false;
    m_hasDragSnapshot = false;
    m_isMovingBlock = false;

    if (m_canvas) {
        m_canvas->cb_OnQuixyCanvasAction = nullptr;
        m_canvas->cb_OnQuixyCanvasMouseUp = nullptr;
        m_canvas->SetQuixyBlockPreview(false);
        m_canvas->SetQuixySelectedBlock(-1);
        m_canvas->SetQuixyEditMode(false);
        m_canvas->Refresh(false);
    }
    if (m_panel) m_panel->Hide();
    if (cb_OnExitMinigameEdit) cb_OnExitMinigameEdit();
}

void QuixyEditor::BindPanelEvents() {
    if (!m_panel) return;

    m_panel->Bind(wxEVT_CHAR_HOOK, [this](wxKeyEvent& e) {
        if (m_isActive && e.GetKeyCode() == WXK_ESCAPE) { ExitEditMode(); return; }
        e.Skip();
        });

    m_panel->Btn_BackToRom->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { ExitEditMode(); });

    // --- Level selection & CRUD ---
    m_panel->ChC_LevelSelect->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        int sel = m_panel->ChC_LevelSelect->GetSelection();
        if (sel != wxNOT_FOUND) {
            int idx = 0, lvlId = 1;
            for (const auto& [id, lvl] : m_canvas->GetQuixyConfig().levels) {
                if (idx == sel) { lvlId = id; break; }
                idx++;
            }
            SetActiveLevelId(lvlId);
            RefreshAllUI();
            if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        }
        });

    m_panel->Btn_AddLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        QuixySnapshot before = CaptureSnapshot();
        auto& cfg = m_canvas->GetQuixyConfigMutable();
        int newId = cfg.levels.empty() ? 1 : (cfg.levels.rbegin()->first + 1);

        QuixyLevel newLvl;
        newLvl.toFill = 50000; newLvl.bonus = 10000; newLvl.back = 0;
        newLvl.creat1Start = 1; newLvl.creat1Max = 2; newLvl.creat1NewDelay = 15000;
        newLvl.creat1Speed = 256; newLvl.creat1SpeedAdd = 3; newLvl.creat1MaxSpeed = 650;
        newLvl.creat1SpdFreq = 50; newLvl.creat1ResizeDelay = 6000;
        newLvl.creat2Start = 0; newLvl.creat2Max = 1; newLvl.creat2NewDelay = 16000; newLvl.creat2Speed = 30;
        newLvl.bonusStart = 3; newLvl.bonusMax = 4; newLvl.bonusNewDelay = 2500;
        newLvl.textId = -1;

        cfg.levels[newId] = newLvl;
        cfg.numLevels = (int)cfg.levels.size();
        SetActiveLevelId(newId);

        PushHistory("Přidání nové úrovně Quixy", before, CaptureSnapshot());
        RefreshAllUI();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        });

    m_panel->Btn_DuplicateLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        int curId = GetActiveLevelId();
        auto& cfg = m_canvas->GetQuixyConfigMutable();
        if (!cfg.levels.count(curId)) return;

        QuixySnapshot before = CaptureSnapshot();
        int newId = cfg.levels.rbegin()->first + 1;
        cfg.levels[newId] = cfg.levels[curId];
        cfg.numLevels = (int)cfg.levels.size();
        SetActiveLevelId(newId);

        PushHistory("Duplikování úrovně Quixy", before, CaptureSnapshot());
        RefreshAllUI();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        });

    m_panel->Btn_RemoveLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        int curId = GetActiveLevelId();
        auto& cfg = m_canvas->GetQuixyConfigMutable();
        if (cfg.levels.size() <= 1) {
            wxMessageBox(L"Nelze smazat poslední úroveň!", L"Upozornění", wxOK | wxICON_WARNING);
            return;
        }
        if (wxMessageBox(wxString::Format(L"Opravdu smazat úroveň %d?", curId), L"Smazat úroveň", wxYES_NO | wxICON_WARNING) != wxYES) return;

        QuixySnapshot before = CaptureSnapshot();
        cfg.levels.erase(curId);
        std::map<int, QuixyLevel> reindexed;
        int idx = 1;
        for (auto& [oldId, lvl] : cfg.levels) reindexed[idx++] = lvl;
        cfg.levels = reindexed;
        cfg.numLevels = (int)cfg.levels.size();
        SetActiveLevelId(std::min(curId, cfg.numLevels));

        PushHistory("Smazání úrovně Quixy", before, CaptureSnapshot());
        RefreshAllUI();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        });

    m_panel->Btn_DeleteLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        int curId = GetActiveLevelId();
        if (wxMessageBox(wxString::Format(L"Smazat všechny bloky v úrovni %d?", curId), L"Smazat mapu", wxYES_NO | wxICON_WARNING) != wxYES) return;

        QuixySnapshot before = CaptureSnapshot();
        m_canvas->GetQuixyConfigMutable().levels[curId].blocks.clear();
        m_selectedBlock = -1;
        m_canvas->SetQuixySelectedBlock(-1);

        PushHistory("Smazání bloků Quixy", before, CaptureSnapshot());
        RefreshBlockInspectorUI();
        m_canvas->Refresh(false);
        });

    // --- Master INI medals & high-score ---
    auto onMasterSpin = [this](wxSpinEvent&) {
        if (m_isUpdatingUI) return;
        QuixySnapshot before = CaptureSnapshot();
        m_hiScore = m_panel->SpnCtrl_HighScore->GetValue();
        m_bronzeMedal = m_panel->SpnCtrl_BronzeMedal->GetValue();
        m_silverMedal = m_panel->SpnCtrl_SilverMedal->GetValue();
        m_goldMedal = m_panel->SpnCtrl_GoldMedal->GetValue();
        m_masterDirty = true;
        PushHistory("Změna skóre/medailí Quixy", before, CaptureSnapshot());
        };
    m_panel->SpnCtrl_HighScore->Bind(wxEVT_SPINCTRL, onMasterSpin);
    m_panel->SpnCtrl_BronzeMedal->Bind(wxEVT_SPINCTRL, onMasterSpin);
    m_panel->SpnCtrl_SilverMedal->Bind(wxEVT_SPINCTRL, onMasterSpin);
    m_panel->SpnCtrl_GoldMedal->Bind(wxEVT_SPINCTRL, onMasterSpin);

    m_panel->Btn_ChangeText->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        int sel = m_panel->ChC_ChangeText->GetSelection();
        if (sel == wxNOT_FOUND || sel >= static_cast<int>(m_txfChoiceIds.size())) return;

        int curId = GetActiveLevelId();
        auto& lvls = m_canvas->GetQuixyConfigMutable().levels;
        if (!lvls.count(curId)) return;

        int newTextId = m_txfChoiceIds[sel];
        if (lvls[curId].textId == newTextId) return;

        QuixySnapshot before = CaptureSnapshot();
        lvls[curId].textId = newTextId;
        PushHistory("Změna TXF textu úrovně Quixy", before, CaptureSnapshot());

        m_panel->TxtCtrl_LevelText->SetValue(ResolveTxfText(newTextId));
        RefreshGeneralGrid();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh(false);
        });

    m_panel->ChC_LayerType->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) {
        if (m_isUpdatingUI) return;
        m_activeLayer = m_panel->ChC_LayerType->GetSelection();
        RefreshLayerNotebookPage();
        });

    m_panel->ChB_MainLayer->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent& e) {
        if (m_canvas) m_canvas->SetQuixyShowBackground(e.IsChecked());
        });
    m_panel->ChB_ShowBlocks->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent& e) {
        if (m_canvas) m_canvas->SetQuixyShowBlocks(e.IsChecked());
        });

    // --- Page 1: Obstacle blocks ---
    m_panel->ChC_BlockSelect->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        const auto& lvls = m_canvas->GetQuixyConfig().levels;
        int curId = GetActiveLevelId();
        if (!lvls.count(curId) || lvls.at(curId).blocks.empty()) return;
        m_selectedBlock = m_panel->ChC_BlockSelect->GetSelection();
        m_canvas->SetQuixySelectedBlock(m_selectedBlock);
        RefreshBlockInspectorUI();
        });

    auto onBlockSpin = [this](wxSpinEvent&) {
        if (m_isUpdatingUI || !m_canvas || m_selectedBlock < 0) return;
        auto& blocks = m_canvas->GetQuixyConfigMutable().levels[GetActiveLevelId()].blocks;
        if (m_selectedBlock >= (int)blocks.size()) return;
        QuixySnapshot before = CaptureSnapshot();
        auto& b = blocks[m_selectedBlock];
        b.x = m_panel->SpnCtrl_BlockXPos->GetValue();
        b.y = m_panel->SpnCtrl_BlockYPos->GetValue();
        b.w = std::max(5, m_panel->SpnCtrl_BlockWidth->GetValue());
        b.h = std::max(5, m_panel->SpnCtrl_BlockHeight->GetValue());
        b.bound = m_panel->SpnCtrl_BlockBound->GetValue();
        PushHistory("Úprava bloku Quixy", before, CaptureSnapshot());
        m_canvas->Refresh(false);
        };
    m_panel->SpnCtrl_BlockXPos->Bind(wxEVT_SPINCTRL, onBlockSpin);
    m_panel->SpnCtrl_BlockYPos->Bind(wxEVT_SPINCTRL, onBlockSpin);
    m_panel->SpnCtrl_BlockWidth->Bind(wxEVT_SPINCTRL, onBlockSpin);
    m_panel->SpnCtrl_BlockHeight->Bind(wxEVT_SPINCTRL, onBlockSpin);
    m_panel->SpnCtrl_BlockBound->Bind(wxEVT_SPINCTRL, onBlockSpin);

    m_panel->Btn_AddBlock->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        QuixySnapshot before = CaptureSnapshot();
        auto& blocks = m_canvas->GetQuixyConfigMutable().levels[GetActiveLevelId()].blocks;
        blocks.push_back({ 350, 275, 50, 50, 0 });
        m_selectedBlock = (int)blocks.size() - 1;
        m_canvas->SetQuixySelectedBlock(m_selectedBlock);
        PushHistory("Přidání bloku Quixy", before, CaptureSnapshot());
        RefreshBlockInspectorUI();
        m_canvas->Refresh(false);
        });

    m_panel->Btn_RemoveBlock->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { DeleteSelected(); });

    // --- Page 2: Fill target & background frame ---
    auto onTargetSpin = [this](wxSpinEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        QuixySnapshot before = CaptureSnapshot();
        auto& lvl = m_canvas->GetQuixyConfigMutable().levels[GetActiveLevelId()];
        lvl.toFill = m_panel->SpnCtrl_ToFill->GetValue();
        lvl.back = m_panel->SpnCtrl_BackFrame->GetValue();
        PushHistory("Úprava cíle/pozadí Quixy", before, CaptureSnapshot());
        SelectBackInContentBrowser(lvl.back);
        m_canvas->Refresh(false);
        };
    m_panel->SpnCtrl_ToFill->Bind(wxEVT_SPINCTRL, onTargetSpin);
    m_panel->SpnCtrl_BackFrame->Bind(wxEVT_SPINCTRL, onTargetSpin);

    // --- Page 3: Enemy spawn & speed parameters ---
    auto onCreatSpin = [this](wxSpinEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        QuixySnapshot before = CaptureSnapshot();
        auto& lvl = m_canvas->GetQuixyConfigMutable().levels[GetActiveLevelId()];
        lvl.creat1Start = m_panel->SpnCtrl_Creat1Start->GetValue();
        lvl.creat1Max = m_panel->SpnCtrl_Creat1Max->GetValue();
        lvl.creat1NewDelay = m_panel->SpnCtrl_Creat1Delay->GetValue();
        lvl.creat1Speed = m_panel->SpnCtrl_Creat1Speed->GetValue();
        lvl.creat1SpeedAdd = m_panel->SpnCtrl_Creat1SpeedAdd->GetValue();
        lvl.creat1MaxSpeed = m_panel->SpnCtrl_Creat1MaxSpeed->GetValue();
        lvl.creat1SpdFreq = m_panel->SpnCtrl_Creat1SpeedFreq->GetValue();
        lvl.creat1ResizeDelay = m_panel->SpnCtrl_Creat1SizeDelay->GetValue();
        lvl.creat2Start = m_panel->SpnCtrl_Creat2Start->GetValue();
        lvl.creat2Max = m_panel->SpnCtrl_Creat2Max->GetValue();
        lvl.creat2NewDelay = m_panel->SpnCtrl_Creat2Delay->GetValue();
        lvl.creat2Speed = m_panel->SpnCtrl_Creat2Speed->GetValue();
        PushHistory("Úprava nepřátel Quixy", before, CaptureSnapshot());
        };
    m_panel->SpnCtrl_Creat1Start->Bind(wxEVT_SPINCTRL, onCreatSpin);
    m_panel->SpnCtrl_Creat1Max->Bind(wxEVT_SPINCTRL, onCreatSpin);
    m_panel->SpnCtrl_Creat1Delay->Bind(wxEVT_SPINCTRL, onCreatSpin);
    m_panel->SpnCtrl_Creat1Speed->Bind(wxEVT_SPINCTRL, onCreatSpin);
    m_panel->SpnCtrl_Creat1SpeedAdd->Bind(wxEVT_SPINCTRL, onCreatSpin);
    m_panel->SpnCtrl_Creat1MaxSpeed->Bind(wxEVT_SPINCTRL, onCreatSpin);
    m_panel->SpnCtrl_Creat1SpeedFreq->Bind(wxEVT_SPINCTRL, onCreatSpin);
    m_panel->SpnCtrl_Creat1SizeDelay->Bind(wxEVT_SPINCTRL, onCreatSpin);
    m_panel->SpnCtrl_Creat2Start->Bind(wxEVT_SPINCTRL, onCreatSpin);
    m_panel->SpnCtrl_Creat2Max->Bind(wxEVT_SPINCTRL, onCreatSpin);
    m_panel->SpnCtrl_Creat2Delay->Bind(wxEVT_SPINCTRL, onCreatSpin);
    m_panel->SpnCtrl_Creat2Speed->Bind(wxEVT_SPINCTRL, onCreatSpin);

    // --- Page 4: Bonus spawn parameters ---
    auto onBonusSpin = [this](wxSpinEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        QuixySnapshot before = CaptureSnapshot();
        auto& lvl = m_canvas->GetQuixyConfigMutable().levels[GetActiveLevelId()];
        lvl.bonusStart = m_panel->SpnCtrl_BonusStart->GetValue();
        lvl.bonusMax = m_panel->SpnCtrl_BonusMax->GetValue();
        lvl.bonusNewDelay = m_panel->SpnCtrl_BonusDelay->GetValue();
        PushHistory("Úprava bonusů Quixy", before, CaptureSnapshot());
        };
    m_panel->SpnCtrl_BonusStart->Bind(wxEVT_SPINCTRL, onBonusSpin);
    m_panel->SpnCtrl_BonusMax->Bind(wxEVT_SPINCTRL, onBonusSpin);
    m_panel->SpnCtrl_BonusDelay->Bind(wxEVT_SPINCTRL, onBonusSpin);

    // --- Embedded PropertyGrid ---
    m_panel->PG_FilesAndProperties->Bind(wxEVT_PG_CHANGED, [this](wxPropertyGridEvent& e) {
        if (m_isUpdatingUI || !m_canvas) return;
        wxPGProperty* prop = e.GetProperty();
        if (!prop) return;
        wxString key = prop->GetName();
        QuixySnapshot before = CaptureSnapshot();
        auto& cfg = m_canvas->GetQuixyConfigMutable();
        auto& lvl = cfg.levels[GetActiveLevelId()];

        if (key == "startlevel") cfg.startLevel = prop->GetValue().GetInteger();
        else if (key == "textid") { lvl.textId = prop->GetValue().GetInteger(); m_panel->TxtCtrl_LevelText->SetValue(ResolveTxfText(lvl.textId)); }
        else if (key == "bonus") lvl.bonus = prop->GetValue().GetInteger();
        else if (key == "amountfilled") lvl.amountFilled = prop->GetValue().GetInteger();

        PushHistory("Změna vlastnosti Quixy", before, CaptureSnapshot());
        m_canvas->Refresh(false);
        });
}

// ============================================================================
// UI Refresh, Content Browser & Canvas Interaction
// ============================================================================

void QuixyEditor::RefreshAllUI() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;

    std::string relPath = QuixyEncoder::ResolveValidatedRelativePath(
        m_minigameName, m_projectManager->GetCurrentProject().projectRoot / "Edit");
    m_panel->Txt_ActiveFileTitle->SetLabel(wxString::Format(L"Aktivní soubor: %s", std::filesystem::path(relPath).filename().string()));

    m_panel->SpnCtrl_HighScore->SetValue(m_hiScore);
    m_panel->SpnCtrl_BronzeMedal->SetValue(m_bronzeMedal);
    m_panel->SpnCtrl_SilverMedal->SetValue(m_silverMedal);
    m_panel->SpnCtrl_GoldMedal->SetValue(m_goldMedal);

    m_panel->ChB_MainLayer->SetValue(m_canvas->GetQuixyShowBackground());
    m_panel->ChB_ShowBlocks->SetValue(m_canvas->GetQuixyShowBlocks());

    const auto& cfg = m_canvas->GetQuixyConfig();
    int curId = GetActiveLevelId();
    if (cfg.levels.count(curId)) m_panel->TxtCtrl_LevelText->SetValue(ResolveTxfText(cfg.levels.at(curId).textId));

    m_isUpdatingUI = false;
    SyncTxfDropdownSelection();
    RefreshLevelDropdown();
    RefreshLayerNotebookPage();
    RefreshBlockInspectorUI();
    RefreshTargetBackUI();
    RefreshCreaturesUI();
    RefreshBonusUI();
    RefreshGeneralGrid();
}

void QuixyEditor::RefreshLevelDropdown() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;
    m_panel->ChC_LevelSelect->Clear();
    int activeId = GetActiveLevelId(), selIdx = 0, idx = 0;
    for (const auto& [id, lvl] : m_canvas->GetQuixyConfig().levels) {
        m_panel->ChC_LevelSelect->Append(wxString::Format(L"Úroveň %d", id));
        if (id == activeId) selIdx = idx;
        idx++;
    }
    if (m_panel->ChC_LevelSelect->GetCount() > 0) m_panel->ChC_LevelSelect->SetSelection(selIdx);
    m_isUpdatingUI = false;
}

void QuixyEditor::RefreshLayerNotebookPage() {
    if (!m_panel) return;
    m_isUpdatingUI = true;
    m_panel->ChC_LayerType->SetSelection(std::clamp(m_activeLayer, 0, 3));
    m_panel->SB_ToolsNotebook->SetSelection(std::clamp(m_activeLayer, 0, 3));
    m_panel->Layout();
    if (m_toolsContainer) { m_toolsContainer->Layout(); m_toolsContainer->FitInside(); }
    m_isUpdatingUI = false;
}

void QuixyEditor::RefreshBlockInspectorUI() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;
    m_panel->ChC_BlockSelect->Clear();

    const auto& lvls = m_canvas->GetQuixyConfig().levels;
    int curId = GetActiveLevelId();
    bool hasSel = false;

    if (lvls.count(curId) && !lvls.at(curId).blocks.empty()) {
        const auto& blocks = lvls.at(curId).blocks;
        m_panel->ChC_BlockSelect->Enable(true);

        for (size_t i = 0; i < blocks.size(); ++i) {
            m_panel->ChC_BlockSelect->Append(wxString::Format(L"Blok %zu (%dx%d)", i, blocks[i].w, blocks[i].h));
        }

        if (m_selectedBlock < 0 || m_selectedBlock >= (int)blocks.size()) {
            m_selectedBlock = 0;
            m_canvas->SetQuixySelectedBlock(0);
        }

        m_panel->ChC_BlockSelect->SetSelection(m_selectedBlock);
        const auto& b = blocks[m_selectedBlock];
        m_panel->SpnCtrl_BlockXPos->SetValue(b.x);
        m_panel->SpnCtrl_BlockYPos->SetValue(b.y);
        m_panel->SpnCtrl_BlockWidth->SetValue(b.w);
        m_panel->SpnCtrl_BlockHeight->SetValue(b.h);
        m_panel->SpnCtrl_BlockBound->SetValue(b.bound);
        hasSel = true;
    }
    else {
        m_selectedBlock = -1;
        m_canvas->SetQuixySelectedBlock(-1);
        m_panel->ChC_BlockSelect->Append(L"--- Žádné bloky ---");
        m_panel->ChC_BlockSelect->SetSelection(0);
        m_panel->ChC_BlockSelect->Enable(false);

        m_panel->SpnCtrl_BlockXPos->SetValue(0); m_panel->SpnCtrl_BlockYPos->SetValue(0);
        m_panel->SpnCtrl_BlockWidth->SetValue(0); m_panel->SpnCtrl_BlockHeight->SetValue(0);
        m_panel->SpnCtrl_BlockBound->SetValue(0);
    }

    m_panel->SpnCtrl_BlockXPos->Enable(hasSel);
    m_panel->SpnCtrl_BlockYPos->Enable(hasSel);
    m_panel->SpnCtrl_BlockWidth->Enable(hasSel);
    m_panel->SpnCtrl_BlockHeight->Enable(hasSel);
    m_panel->SpnCtrl_BlockBound->Enable(hasSel);
    m_panel->Btn_RemoveBlock->Enable(hasSel);
    m_isUpdatingUI = false;
}

void QuixyEditor::RefreshTargetBackUI() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;
    const auto& lvls = m_canvas->GetQuixyConfig().levels;
    int curId = GetActiveLevelId();
    if (lvls.count(curId)) {
        const auto& lvl = lvls.at(curId);
        m_panel->SpnCtrl_ToFill->SetValue(lvl.toFill);
        m_panel->SpnCtrl_BackFrame->SetValue(lvl.back);
    }
    m_isUpdatingUI = false;
}

void QuixyEditor::RefreshCreaturesUI() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;
    const auto& lvls = m_canvas->GetQuixyConfig().levels;
    int curId = GetActiveLevelId();
    if (lvls.count(curId)) {
        const auto& lvl = lvls.at(curId);
        m_panel->SpnCtrl_Creat1Start->SetValue(lvl.creat1Start);
        m_panel->SpnCtrl_Creat1Max->SetValue(lvl.creat1Max);
        m_panel->SpnCtrl_Creat1Delay->SetValue(lvl.creat1NewDelay);
        m_panel->SpnCtrl_Creat1Speed->SetValue(lvl.creat1Speed);
        m_panel->SpnCtrl_Creat1SpeedAdd->SetValue(lvl.creat1SpeedAdd);
        m_panel->SpnCtrl_Creat1MaxSpeed->SetValue(lvl.creat1MaxSpeed);
        m_panel->SpnCtrl_Creat1SpeedFreq->SetValue(lvl.creat1SpdFreq);
        m_panel->SpnCtrl_Creat1SizeDelay->SetValue(lvl.creat1ResizeDelay);
        m_panel->SpnCtrl_Creat2Start->SetValue(lvl.creat2Start);
        m_panel->SpnCtrl_Creat2Max->SetValue(lvl.creat2Max);
        m_panel->SpnCtrl_Creat2Delay->SetValue(lvl.creat2NewDelay);
        m_panel->SpnCtrl_Creat2Speed->SetValue(lvl.creat2Speed);
    }
    m_isUpdatingUI = false;
}

void QuixyEditor::RefreshBonusUI() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;
    const auto& lvls = m_canvas->GetQuixyConfig().levels;
    int curId = GetActiveLevelId();
    if (lvls.count(curId)) {
        const auto& lvl = lvls.at(curId);
        m_panel->SpnCtrl_BonusStart->SetValue(lvl.bonusStart);
        m_panel->SpnCtrl_BonusMax->SetValue(lvl.bonusMax);
        m_panel->SpnCtrl_BonusDelay->SetValue(lvl.bonusNewDelay);
    }
    m_isUpdatingUI = false;
}

void QuixyEditor::RefreshGeneralGrid() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;
    wxPropertyGrid* pg = m_panel->PG_FilesAndProperties;
    pg->Clear();

    const auto& cfg = m_canvas->GetQuixyConfig();
    int curId = GetActiveLevelId();

    if (cfg.levels.count(curId)) {
        const auto& lvl = cfg.levels.at(curId);
        wxPGProperty* catLvl = pg->Append(new wxPropertyCategory(L"Parametry úrovně", "qxy_cat_lvl"));
        pg->AppendIn(catLvl, new wxIntProperty("textid (.txf)", "textid", lvl.textId));
        pg->AppendIn(catLvl, new wxIntProperty("bonus (skóre)", "bonus", lvl.bonus));
        pg->AppendIn(catLvl, new wxIntProperty("amountfilled", "amountfilled", lvl.amountFilled));
    }

    wxPGProperty* catGen = pg->Append(new wxPropertyCategory(L"Sekce [general]", "qxy_cat_gen"));
    pg->AppendIn(catGen, new wxIntProperty("NUMLEVELS", "numlevels", (int)cfg.levels.size()))->Enable(false);
    pg->AppendIn(catGen, new wxIntProperty("STARTLEVEL", "startlevel", cfg.startLevel));
    m_isUpdatingUI = false;
}

void QuixyEditor::PopulateContentBrowser() {
    if (!m_contentBrowser || !m_canvas) return;
    m_contentBrowser->DeleteAllItems();

    const auto& backs = m_canvas->GetQuixyBacksGfx();
    wxImageList* imgList = new wxImageList(96, 72, true);
    wxColour cbBg = m_contentBrowser->GetBackgroundColour();

    for (size_t i = 0; i < backs.size(); ++i) {
        wxBitmap bmp(96, 72, 24);
        wxMemoryDC dc(bmp);
        dc.SetBackground(wxBrush(cbBg));
        dc.Clear();
        if (backs[i].IsOk()) {
            wxImage img = backs[i].ConvertToImage().Scale(96, 72, wxIMAGE_QUALITY_HIGH);
            dc.DrawBitmap(wxBitmap(img), 0, 0, true);
        }
        dc.SelectObject(wxNullBitmap);
        imgList->Add(bmp);
    }

    m_contentBrowser->AssignImageList(imgList, wxIMAGE_LIST_NORMAL);
    for (size_t i = 0; i < backs.size(); ++i) {
        wxListItem li;
        li.SetId((long)i);
        li.SetImage((int)i);
        li.SetText(wxString::Format(L"Pozadí #%zu", i));
        m_contentBrowser->InsertItem(li);
    }

    int curId = GetActiveLevelId();
    if (m_canvas->GetQuixyConfig().levels.count(curId)) {
        SelectBackInContentBrowser(m_canvas->GetQuixyConfig().levels.at(curId).back);
    }
}

void QuixyEditor::SelectBackInContentBrowser(int backIdx) {
    if (!m_contentBrowser || backIdx < 0 || backIdx >= m_contentBrowser->GetItemCount()) return;
    m_isUpdatingUI = true;
    long sel = m_contentBrowser->GetNextItem(-1, wxLIST_NEXT_ALL, wxLIST_STATE_SELECTED);
    while (sel != -1) {
        m_contentBrowser->SetItemState(sel, 0, wxLIST_STATE_SELECTED | wxLIST_STATE_FOCUSED);
        sel = m_contentBrowser->GetNextItem(sel, wxLIST_NEXT_ALL, wxLIST_STATE_SELECTED);
    }
    m_contentBrowser->SetItemState(backIdx, wxLIST_STATE_SELECTED | wxLIST_STATE_FOCUSED, wxLIST_STATE_SELECTED | wxLIST_STATE_FOCUSED);
    m_contentBrowser->EnsureVisible(backIdx);
    m_isUpdatingUI = false;
}

void QuixyEditor::OnContentBrowserItemSelected(long itemIndex) {
    if (m_isUpdatingUI || !m_canvas || itemIndex < 0) return;
    int curId = GetActiveLevelId();
    QuixySnapshot before = CaptureSnapshot();
    m_canvas->GetQuixyConfigMutable().levels[curId].back = (int)itemIndex;
    PushHistory("Změna pozadí Quixy", before, CaptureSnapshot());
    RefreshTargetBackUI();
    m_canvas->Refresh(false);
}

void QuixyEditor::HandleCanvasAction(float worldX, float worldY, bool isRightClick, bool isDrag) {
    if (!m_canvas || !m_isActive) return;
    int curId = GetActiveLevelId();

    if (isRightClick) {
        m_selectedBlock = -1;
        m_canvas->SetQuixySelectedBlock(-1);
        RefreshBlockInspectorUI();
        return;
    }

    // Mode 2: Eraser (click a block to delete it)
    if (m_toolMode == 2 && !isDrag) {
        int hit = HitTestBlock(curId, worldX, worldY);
        if (hit >= 0) {
            QuixySnapshot before = CaptureSnapshot();
            auto& blocks = m_canvas->GetQuixyConfigMutable().levels[curId].blocks;
            blocks.erase(blocks.begin() + hit);
            m_selectedBlock = -1;
            m_canvas->SetQuixySelectedBlock(-1);
            PushHistory("Smazání bloku Quixy", before, CaptureSnapshot());
            RefreshBlockInspectorUI();
            m_canvas->Refresh(false);
        }
        return;
    }

    int minX = 0, minY = 0, maxX = 800, maxY = 600;
    m_canvas->GetQuixyPlayArea(minX, minY, maxX, maxY);

    // Mode 1: Draw new obstacle block clamped to the playfield bounds
    if (m_toolMode == 1) {
        float sx = (float)std::clamp(SnapCoord(worldX), minX, maxX);
        float sy = (float)std::clamp(SnapCoord(worldY), minY, maxY);
        if (!isDrag) {
            if (worldX < minX || worldX > maxX || worldY < minY || worldY > maxY) return;
            m_dragStartSnapshot = CaptureSnapshot();
            m_hasDragSnapshot = true;
            m_drawStartX = sx; m_drawStartY = sy;
            m_canvas->SetQuixyBlockPreview(true, sx, sy, sx, sy);
        }
        else if (m_hasDragSnapshot) {
            m_canvas->SetQuixyBlockPreview(true, m_drawStartX, m_drawStartY, sx, sy);
        }
        return;
    }

    // Mode 0: Select & drag existing obstacle block
    if (m_toolMode == 0) {
        if (!isDrag) {
            int hit = HitTestBlock(curId, worldX, worldY);
            m_selectedBlock = hit;
            m_canvas->SetQuixySelectedBlock(hit);
            RefreshBlockInspectorUI();
            if (hit >= 0) {
                const auto& b = m_canvas->GetQuixyConfig().levels.at(curId).blocks[hit];
                m_dragOffX = worldX - b.x;
                m_dragOffY = worldY - b.y;
                m_dragStartSnapshot = CaptureSnapshot();
                m_hasDragSnapshot = true;
                m_isMovingBlock = true;
            }
        }
        else if (m_isMovingBlock && m_selectedBlock >= 0) {
            auto& blocks = m_canvas->GetQuixyConfigMutable().levels[curId].blocks;
            if (m_selectedBlock < (int)blocks.size()) {
                auto& b = blocks[m_selectedBlock];
                b.x = std::clamp(SnapCoord(worldX - m_dragOffX), minX, std::max(minX, maxX - b.w));
                b.y = std::clamp(SnapCoord(worldY - m_dragOffY), minY, std::max(minY, maxY - b.h));
                RefreshBlockInspectorUI();
                m_canvas->Refresh(false);
            }
        }
    }
}

void QuixyEditor::HandleCanvasMouseUp(float worldX, float worldY) {
    if (!m_canvas || !m_isActive) return;
    int curId = GetActiveLevelId();

    if (m_toolMode == 1 && m_hasDragSnapshot) {
        m_canvas->SetQuixyBlockPreview(false);
        int minX = 0, minY = 0, maxX = 800, maxY = 600;
        m_canvas->GetQuixyPlayArea(minX, minY, maxX, maxY);

        int endX = std::clamp(SnapCoord(worldX), minX, maxX);
        int endY = std::clamp(SnapCoord(worldY), minY, maxY);
        int x1 = std::min((int)m_drawStartX, endX), y1 = std::min((int)m_drawStartY, endY);
        int x2 = std::max((int)m_drawStartX, endX), y2 = std::max((int)m_drawStartY, endY);
        int w = x2 - x1, h = y2 - y1;
        m_hasDragSnapshot = false;

        if (w >= 5 && h >= 5) {
            auto& blocks = m_canvas->GetQuixyConfigMutable().levels[curId].blocks;
            blocks.push_back({ x1, y1, w, h, 0 });
            m_selectedBlock = (int)blocks.size() - 1;
            m_canvas->SetQuixySelectedBlock(m_selectedBlock);
            PushHistory("Vytvoření bloku Quixy", m_dragStartSnapshot, CaptureSnapshot());
            RefreshBlockInspectorUI();
            m_canvas->Refresh(false);
        }
        return;
    }

    if (m_isMovingBlock && m_hasDragSnapshot) {
        m_isMovingBlock = false;
        m_hasDragSnapshot = false;
        PushHistory("Posun bloku Quixy", m_dragStartSnapshot, CaptureSnapshot());
        m_canvas->Refresh(false);
    }
}

void QuixyEditor::SetToolMode(int mode) { m_toolMode = mode; if (m_canvas) m_canvas->SetQuixyToolMode(mode); }
void QuixyEditor::ToggleGrid() { if (m_canvas) m_canvas->SetQuixyShowGrid(!m_canvas->GetQuixyShowGrid()); }
void QuixyEditor::ToggleSnap() { if (m_canvas) m_canvas->SetQuixySnapToGrid(!m_canvas->IsQuixySnapEnabled()); }

void QuixyEditor::DeleteSelected() {
    if (!m_canvas || m_selectedBlock < 0) return;
    int curId = GetActiveLevelId();
    auto& blocks = m_canvas->GetQuixyConfigMutable().levels[curId].blocks;
    if (m_selectedBlock >= (int)blocks.size()) return;

    QuixySnapshot before = CaptureSnapshot();
    blocks.erase(blocks.begin() + m_selectedBlock);
    m_selectedBlock = -1;
    m_canvas->SetQuixySelectedBlock(-1);
    PushHistory("Smazání bloku Quixy", before, CaptureSnapshot());
    RefreshBlockInspectorUI();
    m_canvas->Refresh(false);
}

// ============================================================================
// Save & Revert
// ============================================================================

bool QuixyEditor::SilentSave() {
    if (!m_projectManager || !m_canvas) return false;
    std::filesystem::path editRoot = m_projectManager->GetCurrentProject().projectRoot / "Edit";
    std::string relPath = QuixyEncoder::ResolveValidatedRelativePath(m_minigameName, editRoot);
    std::filesystem::path targetEditedPath = m_projectManager->GetEditedFilePath(relPath);

    if (QuixyEncoder::Encode(m_canvas->GetQuixyConfig(), targetEditedPath)) {
        std::ifstream in(targetEditedPath, std::ios::binary);
        std::ostringstream ss; ss << in.rdbuf();
        m_projectManager->SaveIniModification(relPath, ss.str());

        if (m_masterDirty) { SaveMasterParamsToCdromekIni(); m_masterDirty = false; }
        m_isDirty = false;
        UpdateTitleDirtyState();
        return true;
    }
    return false;
}

bool QuixyEditor::Save() {
    if (!m_isDirty) { wxMessageBox(L"Nejsou k dispozici žádné neuložené změny.", L"Info", wxOK | wxICON_INFORMATION); return true; }
    if (SilentSave()) {
        if (m_statusBar) m_statusBar->SetStatusText(L"Minihra Quixy uložena do Edited a DB.");
        wxMessageBox(L"Změny v minihře Quixy byly úspěšně uloženy!", L"Uloženo", wxOK | wxICON_INFORMATION);
        return true;
    }
    return false;
}

void QuixyEditor::RevertChanges() {
    if (!m_projectManager || !m_canvas) return;
    if (wxMessageBox(L"Obnovit původní INI soubor minihry Quixy a zahodit úpravy?", L"Obnovit", wxYES_NO | wxICON_WARNING) != wxYES) return;

    std::filesystem::path editRoot = m_projectManager->GetCurrentProject().projectRoot / "Edit";
    std::string relPath = QuixyEncoder::ResolveValidatedRelativePath(m_minigameName, editRoot);
    m_projectManager->ClearIniModifications(relPath);
    std::filesystem::path editedPath = m_projectManager->GetEditedFilePath(relPath);
    if (std::filesystem::exists(editedPath)) { std::error_code ec; std::filesystem::remove(editedPath, ec); }

    GlobalHistory::GetInstance().ClearHistory();
    m_canvas->SetSelectedMazeIndex(m_canvas->GetSelectedMazeIndex());
    m_isDirty = false;
    m_masterDirty = false;
    m_selectedBlock = -1;
    UpdateTitleDirtyState();
    LoadMasterParamsFromCdromekIni();
    RefreshAllUI();
    PopulateContentBrowser();
    if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
    m_canvas->Refresh(false);
}
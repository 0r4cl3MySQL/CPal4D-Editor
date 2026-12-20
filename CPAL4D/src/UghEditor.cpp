#include "UghEditor.h"
#include "UghEncoder.h"
#include "RomCanvas.h"
#include "ProjectManager.h"
#include "GlobalHistory.h"
#include "MinigameUtils.h"
#include <wx/msgdlg.h>
#include <wx/imaglist.h>
#include <wx/dcmemory.h>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <queue>
#include <cmath>
#include <algorithm>

// Undo/redo command wrapping full UghEditor state snapshots (config, active level, medals).
class UghEditCommand : public ICommand {
private:
    std::string m_desc;
    std::function<void()> m_undo;
    std::function<void()> m_redo;
public:
    UghEditCommand(std::string desc, std::function<void()> undo, std::function<void()> redo)
        : m_desc(std::move(desc)), m_undo(std::move(undo)), m_redo(std::move(redo)) {}
    void Execute() override { if (m_redo) m_redo(); }
    void Undo() override { if (m_undo) m_undo(); }
    std::string GetModuleName() const override { return "ROM Editor"; }
    std::string GetDescription() const override { return m_desc; }
};

static void ToLowerUgh(std::string& s) {
    std::transform(s.begin(), s.end(), s.begin(),
        [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
}

// Safe INI property parsers for UghLevel::properties key-value pairs.
static int ParseIntProp(const UghLevel& lvl, const std::string& key, int defVal) {
    if (!lvl.properties.count(key)) return defVal;
    try { return std::stoi(lvl.properties.at(key)); }
    catch (...) { return defVal; }
}

static double ParseDoubleProp(const UghLevel& lvl, const std::string& key, double defVal) {
    if (!lvl.properties.count(key)) return defVal;
    try { return std::stod(lvl.properties.at(key)); }
    catch (...) { return defVal; }
}

static std::pair<int, int> ParsePairProp(const UghLevel& lvl, const std::string& key, int defX, int defY) {
    if (!lvl.properties.count(key)) return { defX, defY };
    std::stringstream ss(lvl.properties.at(key));
    std::string xs, ys;
    if (std::getline(ss, xs, ',') && std::getline(ss, ys)) {
        try { return { std::stoi(xs), std::stoi(ys) }; }
        catch (...) {}
    }
    return { defX, defY };
}

// ============================================================================
// Construction & Lifecycle
// ============================================================================

UghEditor::UghEditor(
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
        m_panel = new P_MiniGameUghPanel(m_toolsContainer);
        if (m_panel->SpnCtrl_XSizeBrush) { m_panel->SpnCtrl_XSizeBrush->SetRange(1, 10); m_panel->SpnCtrl_XSizeBrush->SetValue(1); }
        if (m_panel->SpnCtrl_YSizeBrush) { m_panel->SpnCtrl_YSizeBrush->SetRange(1, 10); m_panel->SpnCtrl_YSizeBrush->SetValue(1); }
        // UGH grid is fixed at 20x15 tiles
        if (m_panel->SpnCtrl_XPos) m_panel->SpnCtrl_XPos->SetRange(0, 19);
        if (m_panel->SpnCtrl_YPos) m_panel->SpnCtrl_YPos->SetRange(0, 14);
        // Submarine/person speed is hardcoded in the engine
        if (m_panel->SpnCtrl_EntitSpeed) m_panel->SpnCtrl_EntitSpeed->Enable(false);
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

UghEditor::~UghEditor() {}

int UghEditor::GetActiveLevelId() const {
    return m_canvas ? m_canvas->GetUghSelectedLevel() : 0;
}

void UghEditor::SetActiveLevelId(int lvl) {
    if (!m_canvas) return;
    m_canvas->SetUghSelectedLevel(lvl);
    m_canvas->Refresh(false);
}

// Counts contiguous passenger entries (per0_typ, per1_typ, ...) defined in a level.
int UghEditor::GetPersonCount(const UghLevel& lvl) const {
    int count = 0;
    while (lvl.properties.count("per" + std::to_string(count) + "_typ")) count++;
    return count;
}

// ============================================================================
// Snapshot & History Management
// ============================================================================

UghEditor::UghSnapshot UghEditor::CaptureSnapshot() const {
    UghSnapshot snap;
    if (m_canvas) {
        snap.cfg = m_canvas->GetUghConfig();
        snap.selectedLevel = GetActiveLevelId();
    }
    snap.bronzeMedal = m_bronzeMedal;
    snap.silverMedal = m_silverMedal;
    snap.goldMedal = m_goldMedal;
    return snap;
}

void UghEditor::ApplySnapshot(const UghSnapshot& snap) {
    if (!m_canvas || !m_projectManager) return;
    std::string oldTiles = m_canvas->GetUghConfig().gfxTiles;
    std::string oldBack = m_canvas->GetUghConfig().gfxBack;

    m_canvas->GetUghConfigMutable() = snap.cfg;
    m_canvas->SetUghSelectedLevel(snap.selectedLevel);
    m_bronzeMedal = snap.bronzeMedal;
    m_silverMedal = snap.silverMedal;
    m_goldMedal = snap.goldMedal;

    // Reload theme GFX only if the undo/redo changed the active blue/green theme
    if (oldTiles != snap.cfg.gfxTiles || oldBack != snap.cfg.gfxBack) {
        m_canvas->ReloadUghThemeGfx(m_projectManager->GetCurrentProject().projectRoot / "Edit");
        PopulateContentBrowser();
    }

    MarkDirty();
    RefreshAllUI();
    if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
    m_canvas->Refresh(false);
}

void UghEditor::PushHistory(const std::string& desc, const UghSnapshot& before, const UghSnapshot& after) {
    MarkDirty();
    GlobalHistory::GetInstance().AddCommand(std::make_shared<UghEditCommand>(
        desc,
        [this, before]() { ApplySnapshot(before); },
        [this, after]() { ApplySnapshot(after); }
    ));
}

void UghEditor::MarkDirty() {
    m_isDirty = true;
    UpdateTitleDirtyState();
}

void UghEditor::UpdateTitleDirtyState() {
    if (!m_editorTitle) return;
    wxString label = m_editorTitle->GetLabel();
    if (m_isDirty) {
        if (!label.EndsWith(" *")) m_editorTitle->SetLabel(label + " *");
    }
    else {
        if (label.EndsWith(" *")) m_editorTitle->SetLabel(label.Left(label.Length() - 2));
    }
}

// Checks whether the alternate green theme assets (back_g.gfx / tiles_g.gfx) exist in the current issue.
void UghEditor::CheckAvailableThemes() {
    m_hasGreenBack = false;
    m_hasGreenTiles = false;
    if (!m_projectManager) return;
    std::filesystem::path editRoot = m_projectManager->GetCurrentProject().projectRoot / "Edit";
    m_hasGreenBack = std::filesystem::exists(ResolveRomAssetPath("ugh/back_g.gfx", editRoot));
    m_hasGreenTiles = std::filesystem::exists(ResolveRomAssetPath("ugh/tiles_g.gfx", editRoot));
}

// Resolves the issue-specific master INI (cdromek_XX.ini) or falls back to cdromek.ini.
std::string UghEditor::ResolveMasterIniRelPath() const {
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

// ============================================================================
// Edit Mode Activation / Deactivation
// ============================================================================

void UghEditor::EnterEditMode() {
    if (!m_canvas || !m_panel || !m_toolsContainer) return;
    if (!m_canvas->GetUghConfig().isUgh) return;

    int idx = m_canvas->GetSelectedMazeIndex();
    const auto& vars = m_canvas->GetMazeVariants();
    m_minigameName = (idx > 0 && idx < (int)vars.size()) ? vars[idx].name : "ugh";

    m_isActive = true;
    m_activeLayer = 0;
    m_selectedEntityType = 0;
    m_selectedPersonIdx = 0;
    m_selectedBubbleIdx = -1;
    m_isDrawingNewBubble = false;

    m_canvas->SetUghEditMode(true);
    m_canvas->SetUghSelectedCell(wxPoint(-1, -1));
    m_canvas->SetUghSelectedBubble(-1);
    m_canvas->SetUghBubblePreview(false);
    m_canvas->cb_OnUghCanvasAction = [this](int gX, int gY, float wX, float wY, bool isRight, bool isDrag) {
        HandleCanvasAction(gX, gY, wX, wY, isRight, isDrag);
        };
    m_canvas->cb_OnUghCanvasMouseUp = [this](int gX, int gY, float wX, float wY) {
        HandleCanvasMouseUp(gX, gY, wX, wY);
        };

    CheckAvailableThemes();
    LoadMedalsFromCdromekIni();

    // Populate theme dropdowns based on which GFX files are present in this CD-ROMek issue
    m_isUpdatingUI = true;
    m_panel->ChC_BackgroundColor->Clear();
    m_panel->ChC_BackgroundColor->Append(L"Modrá (ugh\\back.gfx)");
    if (m_hasGreenBack) m_panel->ChC_BackgroundColor->Append(L"Zelená (ugh\\back_g.gfx)");
    m_panel->ChC_BackgroundColor->Enable(m_hasGreenBack);

    m_panel->ChC_RockColor->Clear();
    m_panel->ChC_RockColor->Append(L"Modrá (ugh\\tiles.gfx)");
    if (m_hasGreenTiles) m_panel->ChC_RockColor->Append(L"Zelená (ugh\\tiles_g.gfx)");
    m_panel->ChC_RockColor->Enable(m_hasGreenTiles);

    m_panel->ChC_LayerType->SetSelection(0);
    m_panel->SpnCtrl_XSizeBrush->SetValue(1);
    m_panel->SpnCtrl_YSizeBrush->SetValue(1);
    m_canvas->SetUghBrushSize(1, 1);
    m_isUpdatingUI = false;

    // Swap active panel inside the shared tools container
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

    // Focus the tools notebook tab automatically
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
    PopulateContentBrowser();

    if (m_statusBar) {
        m_statusBar->SetStatusText(wxString::Format(L"Režim úprav UGH / Ponorka (%s) AKTIVOVÁN.", m_minigameName));
    }
}

void UghEditor::ExitEditMode() {
    if (!m_isActive) return;
    m_isActive = false;
    m_hasDragSnapshot = false;
    m_isDrawingNewBubble = false;
    m_selectedBubbleIdx = -1;

    if (m_canvas) {
        m_canvas->cb_OnUghCanvasAction = nullptr;
        m_canvas->cb_OnUghCanvasMouseUp = nullptr;
        m_canvas->SetUghEditMode(false);
        m_canvas->SetUghSelectedCell(wxPoint(-1, -1));
        m_canvas->SetUghSelectedBubble(-1);
        m_canvas->SetUghBubblePreview(false);
        m_canvas->Refresh(false);
    }
    if (m_panel) m_panel->Hide();
    if (cb_OnExitMinigameEdit) cb_OnExitMinigameEdit();
}

// ============================================================================
// Panel Event Bindings
// ============================================================================

void UghEditor::BindPanelEvents() {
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
            int idx = 0, lvlId = 0;
            for (const auto& [id, lvl] : m_canvas->GetUghConfig().levels) {
                if (idx == sel) { lvlId = id; break; }
                idx++;
            }
            SetActiveLevelId(lvlId);
            m_selectedPersonIdx = 0;
            m_selectedBubbleIdx = -1;
            m_canvas->SetUghSelectedBubble(-1);
            RefreshAllUI();
            if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        }
        });

    m_panel->Btn_AddLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        UghSnapshot before = CaptureSnapshot();
        auto& cfg = m_canvas->GetUghConfigMutable();
        int newId = cfg.levels.empty() ? 1 : (cfg.levels.rbegin()->first + 1);

        UghLevel newLvl;
        newLvl.id = newId;
        newLvl.lines.assign(15, std::string(20, '0'));
        newLvl.properties["time"] = "60000";
        newLvl.properties["transports"] = "3";
        newLvl.properties["plr_pos"] = "10,7";
        cfg.levels[newId] = newLvl;
        cfg.numLevels = (int)cfg.levels.size();
        m_canvas->SetUghSelectedLevel(newId);

        PushHistory("Přidání nové úrovně UGH", before, CaptureSnapshot());
        RefreshAllUI();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh(false);
        });

    m_panel->Btn_DuplicateLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        int curId = GetActiveLevelId();
        auto& cfg = m_canvas->GetUghConfigMutable();
        if (!cfg.levels.count(curId)) return;

        UghSnapshot before = CaptureSnapshot();
        int newId = cfg.levels.rbegin()->first + 1;
        UghLevel copyLvl = cfg.levels[curId];
        copyLvl.id = newId;
        cfg.levels[newId] = copyLvl;
        cfg.numLevels = (int)cfg.levels.size();
        m_canvas->SetUghSelectedLevel(newId);

        PushHistory("Duplikování úrovně UGH", before, CaptureSnapshot());
        RefreshAllUI();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh(false);
        });

    m_panel->Btn_RemoveLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        int curId = GetActiveLevelId();
        auto& cfg = m_canvas->GetUghConfigMutable();
        if (cfg.levels.size() <= 1) {
            wxMessageBox(L"Nelze smazat poslední úroveň!", L"Upozornění", wxOK | wxICON_WARNING);
            return;
        }
        if (wxMessageBox(wxString::Format(L"Opravdu smazat úroveň %d?", curId), L"Smazat úroveň", wxYES_NO | wxICON_WARNING) != wxYES) return;

        UghSnapshot before = CaptureSnapshot();
        cfg.levels.erase(curId);
        // Reindex remaining levels sequentially starting at 1
        std::map<int, UghLevel> reindexed;
        int idx = 1;
        for (auto& [oldId, lvl] : cfg.levels) { lvl.id = idx; reindexed[idx++] = lvl; }
        cfg.levels = reindexed;
        cfg.numLevels = (int)cfg.levels.size();
        m_canvas->SetUghSelectedLevel(std::min(curId, cfg.numLevels));

        PushHistory("Smazání úrovně UGH", before, CaptureSnapshot());
        RefreshAllUI();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh(false);
        });

    m_panel->Btn_DeleteLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        int curId = GetActiveLevelId();
        if (wxMessageBox(wxString::Format(L"Vymazat celou mapu úrovně %d?", curId), L"Smazat mapu", wxYES_NO | wxICON_WARNING) != wxYES) return;

        UghSnapshot before = CaptureSnapshot();
        m_canvas->GetUghConfigMutable().levels[curId].lines.assign(15, std::string(20, '0'));

        PushHistory("Vymazání mapy UGH", before, CaptureSnapshot());
        RefreshAllUI();
        m_canvas->Refresh(false);
        });

    // --- Theme (Blue / Green GFX) ---
    m_panel->ChC_BackgroundColor->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) {
        if (m_isUpdatingUI || !m_canvas || !m_projectManager) return;
        int sel = m_panel->ChC_BackgroundColor->GetSelection();
        UghSnapshot before = CaptureSnapshot();
        auto& cfg = m_canvas->GetUghConfigMutable();
        cfg.gfxBack = (sel == 1 && m_hasGreenBack) ? "ugh\\back_g.gfx" : "ugh\\back.gfx";
        cfg.isGuessedBack = false;
        m_canvas->ReloadUghThemeGfx(m_projectManager->GetCurrentProject().projectRoot / "Edit");
        PushHistory("Změna barvy pozadí UGH (gfx_back)", before, CaptureSnapshot());
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh(false);
        });

    m_panel->ChC_RockColor->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) {
        if (m_isUpdatingUI || !m_canvas || !m_projectManager) return;
        int sel = m_panel->ChC_RockColor->GetSelection();
        UghSnapshot before = CaptureSnapshot();
        auto& cfg = m_canvas->GetUghConfigMutable();
        cfg.gfxTiles = (sel == 1 && m_hasGreenTiles) ? "ugh\\tiles_g.gfx" : "ugh\\tiles.gfx";
        cfg.isGuessedTiles = false;
        m_canvas->ReloadUghThemeGfx(m_projectManager->GetCurrentProject().projectRoot / "Edit");
        PopulateContentBrowser();
        PushHistory("Změna barvy skal UGH (gfx_tiles)", before, CaptureSnapshot());
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh(false);
        });

    // --- Level limits & medals ---
    m_panel->SpnCtrl_TimeLimit->Bind(wxEVT_SPINCTRL, [this](wxSpinEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        UghSnapshot before = CaptureSnapshot();
        m_canvas->GetUghConfigMutable().levels[GetActiveLevelId()].properties["time"] = std::to_string(m_panel->SpnCtrl_TimeLimit->GetValue());
        PushHistory("Změna časového limitu UGH (time)", before, CaptureSnapshot());
        });

    m_panel->SpnCtrl_TransportLimit->Bind(wxEVT_SPINCTRL, [this](wxSpinEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        UghSnapshot before = CaptureSnapshot();
        m_canvas->GetUghConfigMutable().levels[GetActiveLevelId()].properties["transports"] = std::to_string(m_panel->SpnCtrl_TransportLimit->GetValue());
        PushHistory("Změna počtu přesunů UGH (transports)", before, CaptureSnapshot());
        });

    auto onMedalSpin = [this](wxSpinEvent&) {
        if (m_isUpdatingUI) return;
        UghSnapshot before = CaptureSnapshot();
        m_bronzeMedal = m_panel->SpnCtrl_BronzeMedal->GetValue();
        m_silverMedal = m_panel->SpnCtrl_SilverMedal->GetValue();
        m_goldMedal = m_panel->SpnCtrl_GoldMedal->GetValue();
        m_medalsDirty = true;
        PushHistory("Změna medailí UGH (medalsafter)", before, CaptureSnapshot());
        };
    m_panel->SpnCtrl_BronzeMedal->Bind(wxEVT_SPINCTRL, onMedalSpin);
    m_panel->SpnCtrl_SilverMedal->Bind(wxEVT_SPINCTRL, onMedalSpin);
    m_panel->SpnCtrl_GoldMedal->Bind(wxEVT_SPINCTRL, onMedalSpin);

    // --- Layer switcher, brush size, visibility toggles ---
    m_panel->ChC_LayerType->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) {
        if (m_isUpdatingUI) return;
        m_activeLayer = m_panel->ChC_LayerType->GetSelection();
        RefreshLayerNotebookPage();
        });

    m_panel->SpnCtrl_XSizeBrush->Bind(wxEVT_SPINCTRL, [this](wxSpinEvent&) {
        if (m_canvas) m_canvas->SetUghBrushSize(std::max(1, m_panel->SpnCtrl_XSizeBrush->GetValue()), std::max(1, m_panel->SpnCtrl_YSizeBrush->GetValue()));
        });
    m_panel->SpnCtrl_YSizeBrush->Bind(wxEVT_SPINCTRL, [this](wxSpinEvent&) {
        if (m_canvas) m_canvas->SetUghBrushSize(std::max(1, m_panel->SpnCtrl_XSizeBrush->GetValue()), std::max(1, m_panel->SpnCtrl_YSizeBrush->GetValue()));
        });

    m_panel->ChB_MainLayer->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent& e) {
        if (m_canvas) m_canvas->ToggleLayer(0, e.IsChecked());
        });
    m_panel->ChB_RockLayer->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent& e) {
        if (m_canvas) m_canvas->SetUghShowRocks(e.IsChecked());
        });
    m_panel->ChB_Grid->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent& e) {
        if (m_canvas) m_canvas->SetUghShowGrid(e.IsChecked());
        });

    // --- Page 2: Entity Inspector (Submarine Player & Cave Passengers perX) ---
    m_panel->ChC_EntitType->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) {
        if (m_isUpdatingUI) return;
        m_selectedEntityType = m_panel->ChC_EntitType->GetSelection();
        RefreshEntityInspectorUI();
        });

    m_panel->ChC_Entit->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) {
        if (m_isUpdatingUI) return;
        if (m_selectedEntityType == 1) {
            m_selectedPersonIdx = std::max(0, m_panel->ChC_Entit->GetSelection());
            RefreshEntityInspectorUI();
        }
        });

    auto onPlayerPosSpin = [this](wxSpinEvent&) {
        if (m_isUpdatingUI || !m_canvas || m_selectedEntityType != 0) return;
        UghSnapshot before = CaptureSnapshot();
        m_canvas->GetUghConfigMutable().levels[GetActiveLevelId()].properties["plr_pos"] =
            std::to_string(m_panel->SpnCtrl_XPos->GetValue()) + "," + std::to_string(m_panel->SpnCtrl_YPos->GetValue());
        PushHistory("Změna pozice hráče UGH (plr_pos)", before, CaptureSnapshot());
        m_canvas->Refresh(false);
        };
    m_panel->SpnCtrl_XPos->Bind(wxEVT_SPINCTRL, onPlayerPosSpin);
    m_panel->SpnCtrl_YPos->Bind(wxEVT_SPINCTRL, onPlayerPosSpin);

    m_panel->ChC_PersonType->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) {
        if (m_isUpdatingUI || !m_canvas || m_selectedEntityType != 1) return;
        auto& lvl = m_canvas->GetUghConfigMutable().levels[GetActiveLevelId()];
        if (m_selectedPersonIdx >= GetPersonCount(lvl)) return;
        UghSnapshot before = CaptureSnapshot();
        lvl.properties["per" + std::to_string(m_selectedPersonIdx) + "_typ"] = std::to_string(m_panel->ChC_PersonType->GetSelection());
        PushHistory("Změna typu osoby UGH (perX_typ)", before, CaptureSnapshot());
        RefreshEntityInspectorUI();
        m_canvas->Refresh(false);
        });

    m_panel->TxtCtrl_PersonCaves->Bind(wxEVT_TEXT, [this](wxCommandEvent&) {
        if (m_isUpdatingUI || !m_canvas || m_selectedEntityType != 1) return;
        auto& lvl = m_canvas->GetUghConfigMutable().levels[GetActiveLevelId()];
        if (m_selectedPersonIdx >= GetPersonCount(lvl)) return;
        lvl.properties["per" + std::to_string(m_selectedPersonIdx) + "_cave"] = m_panel->TxtCtrl_PersonCaves->GetValue().ToStdString();
        MarkDirty();
        m_canvas->Refresh(false);
        });

    m_panel->TxtCtrl_PersonsWaitTime->Bind(wxEVT_TEXT, [this](wxCommandEvent&) {
        if (m_isUpdatingUI || !m_canvas || m_selectedEntityType != 1) return;
        auto& lvl = m_canvas->GetUghConfigMutable().levels[GetActiveLevelId()];
        if (m_selectedPersonIdx >= GetPersonCount(lvl)) return;
        lvl.properties["per" + std::to_string(m_selectedPersonIdx) + "_wait"] = m_panel->TxtCtrl_PersonsWaitTime->GetValue().ToStdString();
        MarkDirty();
        });

    m_panel->Btn_DeleteEntit->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas || m_selectedEntityType != 1) return;
        auto& lvl = m_canvas->GetUghConfigMutable().levels[GetActiveLevelId()];
        int count = GetPersonCount(lvl);
        if (m_selectedPersonIdx < 0 || m_selectedPersonIdx >= count) return;

        // Shift subsequent perX_* keys down to keep indices contiguous
        UghSnapshot before = CaptureSnapshot();
        for (int i = m_selectedPersonIdx; i + 1 < count; ++i) {
            std::string cur = "per" + std::to_string(i), nxt = "per" + std::to_string(i + 1);
            lvl.properties[cur + "_typ"] = lvl.properties[nxt + "_typ"];
            lvl.properties[cur + "_cave"] = lvl.properties[nxt + "_cave"];
            lvl.properties[cur + "_wait"] = lvl.properties[nxt + "_wait"];
        }
        std::string last = "per" + std::to_string(count - 1);
        lvl.properties.erase(last + "_typ");
        lvl.properties.erase(last + "_cave");
        lvl.properties.erase(last + "_wait");
        m_selectedPersonIdx = std::max(0, m_selectedPersonIdx - 1);

        PushHistory("Smazání osoby UGH (perX)", before, CaptureSnapshot());
        RefreshEntityInspectorUI();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh(false);
        });

    // --- Page 3: Bubble Emitters (bs_num, bs_xsz, bs_ysz, bs_delta, bsX_pos) ---
    m_panel->SpnCtrl_BublesNumber->Bind(wxEVT_SPINCTRL, [this](wxSpinEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;

        // CDR-19 engine build predates the bubble emitter system
        if (m_projectManager && m_projectManager->GetCurrentProject().cdrIssue == "19" && m_panel->SpnCtrl_BublesNumber->GetValue() > 0) {
            wxMessageBox(
                L"V čísle CDR-19 (kde minihra Ponorka debutovala) ještě nebyl systém bublin v enginu naprogramován.\nPřidání bublin tedy ve hře nic neudělá.",
                L"Nepodporováno v CDR-19",
                wxOK | wxICON_INFORMATION
            );
            m_isUpdatingUI = true;
            m_panel->SpnCtrl_BublesNumber->SetValue(0);
            m_isUpdatingUI = false;
            return;
        }

        UghSnapshot before = CaptureSnapshot();
        auto& lvl = m_canvas->GetUghConfigMutable().levels[GetActiveLevelId()];
        int newNum = m_panel->SpnCtrl_BublesNumber->GetValue();
        lvl.properties["bs_num"] = std::to_string(newNum);
        for (int i = 0; i < newNum; ++i) {
            std::string k = "bs" + std::to_string(i) + "_pos";
            if (!lvl.properties.count(k)) lvl.properties[k] = "400,300";
        }
        PushHistory("Změna počtu emitorů bublin (bs_num)", before, CaptureSnapshot());
        RefreshBubblesUI();
        m_canvas->Refresh(false);
        });

    m_panel->SpnCtrl_SizeX->Bind(wxEVT_SPINCTRL, [this](wxSpinEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        UghSnapshot before = CaptureSnapshot();
        m_canvas->GetUghConfigMutable().levels[GetActiveLevelId()].properties["bs_xsz"] = std::to_string(m_panel->SpnCtrl_SizeX->GetValue());
        PushHistory("Změna šířky bublin (bs_xsz)", before, CaptureSnapshot());
        m_canvas->Refresh(false);
        });

    m_panel->SpnCtrl_SizeY->Bind(wxEVT_SPINCTRL, [this](wxSpinEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        UghSnapshot before = CaptureSnapshot();
        m_canvas->GetUghConfigMutable().levels[GetActiveLevelId()].properties["bs_ysz"] = std::to_string(m_panel->SpnCtrl_SizeY->GetValue());
        PushHistory("Změna výšky bublin (bs_ysz)", before, CaptureSnapshot());
        m_canvas->Refresh(false);
        });

    m_panel->SpnCtrlD_BubleForce->Bind(wxEVT_SPINCTRLDOUBLE, [this](wxSpinDoubleEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        UghSnapshot before = CaptureSnapshot();
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(6) << m_panel->SpnCtrlD_BubleForce->GetValue();
        m_canvas->GetUghConfigMutable().levels[GetActiveLevelId()].properties["bs_delta"] = oss.str();
        PushHistory("Změna síly vztlaku bublin (bs_delta)", before, CaptureSnapshot());
        });

    m_panel->ChC_BubleEmitor->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) {
        if (m_isUpdatingUI) return;
        m_selectedBubbleIdx = m_panel->ChC_BubleEmitor->GetSelection();
        if (m_canvas) m_canvas->SetUghSelectedBubble(m_selectedBubbleIdx);
        RefreshBubblesUI();
        });

    auto onEmitorPosSpin = [this](wxSpinEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        auto& lvl = m_canvas->GetUghConfigMutable().levels[GetActiveLevelId()];
        int bsNum = ParseIntProp(lvl, "bs_num", 0);
        if (m_selectedBubbleIdx < 0 || m_selectedBubbleIdx >= bsNum) return;

        UghSnapshot before = CaptureSnapshot();
        lvl.properties["bs" + std::to_string(m_selectedBubbleIdx) + "_pos"] =
            std::to_string(m_panel->SpnCtrl_EmitorXPos->GetValue()) + "," + std::to_string(m_panel->SpnCtrl_EmitorYPos->GetValue());
        PushHistory("Změna pozice emitoru bublin (bsX_pos)", before, CaptureSnapshot());
        m_canvas->Refresh(false);
        };
    m_panel->SpnCtrl_EmitorXPos->Bind(wxEVT_SPINCTRL, onEmitorPosSpin);
    m_panel->SpnCtrl_EmitorYPos->Bind(wxEVT_SPINCTRL, onEmitorPosSpin);

    // --- Embedded PropertyGrid ([general]) ---
    m_panel->PG_FilesAndProperties->Bind(wxEVT_PG_CHANGED, [this](wxPropertyGridEvent& e) {
        if (m_isUpdatingUI || !m_canvas) return;
        wxPGProperty* prop = e.GetProperty();
        if (!prop) return;
        std::string key = prop->GetName().ToStdString();
        UghSnapshot before = CaptureSnapshot();
        auto& cfg = m_canvas->GetUghConfigMutable();
        if (key == "startlevel") cfg.startLevel = prop->GetValue().GetInteger();
        PushHistory("Změna vlastnosti UGH: " + key, before, CaptureSnapshot());
        });
}

// ============================================================================
// Master INI Medal Persistence
// ============================================================================

void UghEditor::LoadMedalsFromCdromekIni() {
    m_bronzeMedal = 0; m_silverMedal = 0; m_goldMedal = 0;
    if (!m_projectManager) return;

    std::filesystem::path editRoot = m_projectManager->GetCurrentProject().projectRoot / "Edit";
    std::string relMaster = ResolveMasterIniRelPath();
    std::string fileName = std::filesystem::path(relMaster).filename().string();

    std::filesystem::path cdrPath = editRoot / "Edited" / fileName;
    if (!std::filesystem::exists(cdrPath)) cdrPath = editRoot / relMaster;
    if (!std::filesystem::exists(cdrPath)) cdrPath = editRoot / fileName;
    if (!std::filesystem::exists(cdrPath)) return;

    std::string targetSec = m_minigameName;
    ToLowerUgh(targetSec);

    std::ifstream in(cdrPath);
    std::string line, curSec;
    while (std::getline(in, line)) {
        size_t f = line.find_first_not_of(" \t\r\n");
        if (f == std::string::npos) continue;
        std::string trimmed = line.substr(f, line.find_last_not_of(" \t\r\n") - f + 1);
        if (trimmed.empty() || trimmed[0] == ';' || trimmed.find("//") == 0) continue;
        if (trimmed.front() == '[' && trimmed.back() == ']') {
            curSec = trimmed.substr(1, trimmed.size() - 2);
            ToLowerUgh(curSec);
        }
        else if (curSec == targetSec) {
            size_t eq = trimmed.find('=');
            if (eq != std::string::npos) {
                std::string k = trimmed.substr(0, eq);
                std::string v = trimmed.substr(eq + 1);
                ToLowerUgh(k);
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

void UghEditor::SaveMedalsToCdromekIni() {
    if (!m_projectManager) return;

    std::filesystem::path editRoot = m_projectManager->GetCurrentProject().projectRoot / "Edit";
    std::string relMaster = ResolveMasterIniRelPath();
    std::string fileName = std::filesystem::path(relMaster).filename().string();

    std::filesystem::path origCdr = editRoot / "Edited" / fileName;
    if (!std::filesystem::exists(origCdr)) origCdr = editRoot / relMaster;
    if (!std::filesystem::exists(origCdr)) origCdr = editRoot / fileName;
    if (!std::filesystem::exists(origCdr)) return;

    std::string targetSec = m_minigameName;
    ToLowerUgh(targetSec);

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
            ToLowerUgh(curSec);
            lines.push_back(line);
            continue;
        }
        if (curSec == targetSec || curSec.find(targetSec + "_") == 0) {
            size_t eq = trimmed.find('=');
            if (eq != std::string::npos && trimmed[0] != ';') {
                std::string k = trimmed.substr(0, eq);
                ToLowerUgh(k);
                if (k == "medalsafter") { lines.push_back("medalsafter=" + medalsVal); continue; }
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
// UI Synchronization & Content Browser
// ============================================================================

void UghEditor::RefreshAllUI() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;

    std::string relPath = UghEncoder::ResolveValidatedRelativePath(
        m_minigameName, m_projectManager->GetCurrentProject().projectRoot / "Edit",
        m_projectManager->GetCurrentProject().cdrIssue);
    m_panel->Txt_ActiveFileTitle->SetLabel(wxString::Format(L"Aktivní soubor: %s", std::filesystem::path(relPath).filename().string()));

    const auto& cfg = m_canvas->GetUghConfig();
    std::string backLower = cfg.gfxBack; ToLowerUgh(backLower);
    std::string tilesLower = cfg.gfxTiles; ToLowerUgh(tilesLower);
    if (m_panel->ChC_BackgroundColor->GetCount() > 1) m_panel->ChC_BackgroundColor->SetSelection(backLower.find("_g.gfx") != std::string::npos ? 1 : 0);
    else if (m_panel->ChC_BackgroundColor->GetCount() == 1) m_panel->ChC_BackgroundColor->SetSelection(0);

    if (m_panel->ChC_RockColor->GetCount() > 1) m_panel->ChC_RockColor->SetSelection(tilesLower.find("_g.gfx") != std::string::npos ? 1 : 0);
    else if (m_panel->ChC_RockColor->GetCount() == 1) m_panel->ChC_RockColor->SetSelection(0);

    int curId = GetActiveLevelId();
    if (cfg.levels.count(curId)) {
        const auto& lvl = cfg.levels.at(curId);
        m_panel->SpnCtrl_TimeLimit->SetValue(ParseIntProp(lvl, "time", 60000));
        m_panel->SpnCtrl_TransportLimit->SetValue(ParseIntProp(lvl, "transports", 0));
    }

    m_panel->SpnCtrl_BronzeMedal->SetValue(m_bronzeMedal);
    m_panel->SpnCtrl_SilverMedal->SetValue(m_silverMedal);
    m_panel->SpnCtrl_GoldMedal->SetValue(m_goldMedal);
    m_panel->ChB_MainLayer->SetValue(m_canvas->GetLayerVisibility(0));
    m_panel->ChB_RockLayer->SetValue(m_canvas->GetUghShowRocks());
    m_panel->ChB_Grid->SetValue(m_canvas->GetUghShowGrid());

    // '~' represents ';' in INI map rows so the parser doesn't treat it as a comment
    int tileId = (m_selectedTileChar == '~' ? ';' : m_selectedTileChar) - '1';
    m_panel->TxtCtrl_Ini->SetValue(wxString::Format(L"Znak '%c' (Tile ID: %d)", m_selectedTileChar, tileId));
    m_isUpdatingUI = false;

    RefreshLevelDropdown();
    RefreshLayerNotebookPage();
    RefreshEntityInspectorUI();
    RefreshBubblesUI();
    RefreshFilesAndPropertiesGrid();
}

void UghEditor::RefreshLevelDropdown() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;
    m_panel->ChC_LevelSelect->Clear();
    int activeId = GetActiveLevelId(), selIdx = 0, idx = 0;
    for (const auto& [id, lvl] : m_canvas->GetUghConfig().levels) {
        m_panel->ChC_LevelSelect->Append(wxString::Format(L"Úroveň %d", id));
        if (id == activeId) selIdx = idx;
        idx++;
    }
    if (m_panel->ChC_LevelSelect->GetCount() > 0) m_panel->ChC_LevelSelect->SetSelection(selIdx);
    m_isUpdatingUI = false;
}

void UghEditor::RefreshLayerNotebookPage() {
    if (!m_panel) return;
    m_isUpdatingUI = true;
    m_panel->ChC_LayerType->SetSelection(std::clamp(m_activeLayer, 0, 2));
    m_panel->SB_ToolsBook->SetSelection(std::clamp(m_activeLayer, 0, 2));
    m_panel->Layout();
    if (m_toolsContainer) { m_toolsContainer->Layout(); m_toolsContainer->FitInside(); }
    m_isUpdatingUI = false;
}

void UghEditor::RefreshEntityInspectorUI() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;
    m_panel->ChC_Entit->Clear();
    m_panel->ChC_EntitType->SetSelection(m_selectedEntityType);

    int curId = GetActiveLevelId();
    const auto& lvls = m_canvas->GetUghConfig().levels;
    if (lvls.count(curId)) {
        const auto& lvl = lvls.at(curId);
        if (m_selectedEntityType == 0) {
            m_panel->SB_PlayerPersons->SetSelection(0);
            auto pos = ParsePairProp(lvl, "plr_pos", 10, 7);
            m_panel->ChC_Entit->Append(wxString::Format(L"Hráč (Ponorka) [%d, %d]", pos.first, pos.second));
            m_panel->ChC_Entit->SetSelection(0);
            m_panel->SpnCtrl_XPos->SetValue(pos.first);
            m_panel->SpnCtrl_YPos->SetValue(pos.second);
            m_panel->Btn_DeleteEntit->Enable(false);
        }
        else {
            m_panel->SB_PlayerPersons->SetSelection(1);
            int count = GetPersonCount(lvl);
            if (count == 0) {
                m_panel->ChC_Entit->Append(L"--- Žádné osoby v úrovni ---");
                m_panel->ChC_Entit->SetSelection(0);
                m_panel->TxtCtrl_PersonCaves->SetValue("");
                m_panel->TxtCtrl_PersonsWaitTime->SetValue("");
                m_panel->Btn_DeleteEntit->Enable(false);
            }
            else {
                if (m_selectedPersonIdx >= count) m_selectedPersonIdx = count - 1;
                for (int i = 0; i < count; ++i) {
                    int typ = ParseIntProp(lvl, "per" + std::to_string(i) + "_typ", 0);
                    m_panel->ChC_Entit->Append(wxString::Format(L"Osoba #%d (Typ %d)", i, typ));
                }
                m_panel->ChC_Entit->SetSelection(m_selectedPersonIdx);
                std::string pfx = "per" + std::to_string(m_selectedPersonIdx);
                m_panel->ChC_PersonType->SetSelection(std::clamp(ParseIntProp(lvl, pfx + "_typ", 0), 0, 2));
                m_panel->TxtCtrl_PersonCaves->SetValue(lvl.properties.count(pfx + "_cave") ? lvl.properties.at(pfx + "_cave") : "");
                m_panel->TxtCtrl_PersonsWaitTime->SetValue(lvl.properties.count(pfx + "_wait") ? lvl.properties.at(pfx + "_wait") : "");
                m_panel->Btn_DeleteEntit->Enable(true);
            }
        }
    }
    m_isUpdatingUI = false;
}

void UghEditor::RefreshBubblesUI() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;
    m_panel->ChC_BubleEmitor->Clear();

    int curId = GetActiveLevelId();
    const auto& lvls = m_canvas->GetUghConfig().levels;
    if (lvls.count(curId)) {
        const auto& lvl = lvls.at(curId);
        int bsNum = ParseIntProp(lvl, "bs_num", 0);
        m_panel->SpnCtrl_BublesNumber->SetValue(bsNum);
        m_panel->SpnCtrl_SizeX->SetValue(ParseIntProp(lvl, "bs_xsz", 50));
        m_panel->SpnCtrl_SizeY->SetValue(ParseIntProp(lvl, "bs_ysz", 100));
        m_panel->SpnCtrlD_BubleForce->SetValue(ParseDoubleProp(lvl, "bs_delta", 0.01));

        if (bsNum <= 0) {
            m_selectedBubbleIdx = -1;
            m_panel->ChC_BubleEmitor->Append(L"--- Žádné emitory ---");
            m_panel->ChC_BubleEmitor->SetSelection(0);
            m_panel->SpnCtrl_EmitorXPos->Enable(false);
            m_panel->SpnCtrl_EmitorYPos->Enable(false);
        }
        else {
            for (int i = 0; i < bsNum; ++i) {
                auto pos = ParsePairProp(lvl, "bs" + std::to_string(i) + "_pos", 0, 0);
                m_panel->ChC_BubleEmitor->Append(wxString::Format(L"Emitor #%d [%d, %d]", i, pos.first, pos.second));
            }
            if (m_selectedBubbleIdx >= 0 && m_selectedBubbleIdx < bsNum) {
                m_panel->ChC_BubleEmitor->SetSelection(m_selectedBubbleIdx);
                auto curPos = ParsePairProp(lvl, "bs" + std::to_string(m_selectedBubbleIdx) + "_pos", 0, 0);
                m_panel->SpnCtrl_EmitorXPos->Enable(true);
                m_panel->SpnCtrl_EmitorYPos->Enable(true);
                m_panel->SpnCtrl_EmitorXPos->SetValue(curPos.first);
                m_panel->SpnCtrl_EmitorYPos->SetValue(curPos.second);
            }
            else {
                m_panel->ChC_BubleEmitor->SetSelection(wxNOT_FOUND);
                m_panel->SpnCtrl_EmitorXPos->Enable(false);
                m_panel->SpnCtrl_EmitorYPos->Enable(false);
            }
        }
    }
    m_isUpdatingUI = false;
}

void UghEditor::RefreshFilesAndPropertiesGrid() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;
    wxPropertyGrid* pg = m_panel->PG_FilesAndProperties;
    pg->Clear();

    const auto& cfg = m_canvas->GetUghConfig();
    wxPGProperty* catGen = pg->Append(new wxPropertyCategory(L"Sekce [general] (INI parametry)", "ugh_cat_gen"));
    pg->AppendIn(catGen, new wxIntProperty("numlevels", "numlevels", (int)cfg.levels.size()))->Enable(false);
    pg->AppendIn(catGen, new wxIntProperty("startlevel", "startlevel", cfg.startLevel));
    pg->AppendIn(catGen, new wxStringProperty("gfx_tiles", "gfx_tiles", cfg.gfxTiles))->Enable(false);
    pg->AppendIn(catGen, new wxStringProperty("gfx_back", "gfx_back", cfg.gfxBack))->Enable(false);
    m_isUpdatingUI = false;
}

void UghEditor::PopulateContentBrowser() {
    if (!m_contentBrowser || !m_canvas) return;
    m_contentBrowser->DeleteAllItems();
    m_browserMeta.clear();

    const auto& tileBmps = m_canvas->GetUghTileBmps();
    wxImageList* imgList = new wxImageList(64, 64, true);
    wxColour cbBg = m_contentBrowser->GetBackgroundColour();

    for (size_t i = 0; i < tileBmps.size(); ++i) {
        char c = static_cast<char>('1' + i);
        if (c == ';') c = '~'; // Escape ';' as '~' for INI compatibility

        wxBitmap bmp(64, 64, 24);
        wxMemoryDC dc(bmp);
        dc.SetBackground(wxBrush(cbBg));
        dc.Clear();
        if (tileBmps[i].IsOk()) {
            wxImage img = tileBmps[i].ConvertToImage();
            int w = img.GetWidth(), h = img.GetHeight();
            float scale = std::min(56.0f / std::max(1, w), 56.0f / std::max(1, h));
            if (scale < 1.0f) {
                w = std::max(1, (int)(w * scale));
                h = std::max(1, (int)(h * scale));
                img = img.Scale(w, h, wxIMAGE_QUALITY_HIGH);
            }
            dc.DrawBitmap(wxBitmap(img), (64 - w) / 2, (64 - h) / 2, true);
        }
        dc.SelectObject(wxNullBitmap);
        imgList->Add(bmp);

        // Tile ID 36 is the cave entrance tile
        wxString lbl = (i == 36)
            ? wxString::Format(L"'%c' - Jeskyně / Vchod [ID 36]", c)
            : wxString::Format(L"'%c' - Dlaždice [ID %zu]", c, i);
        m_browserMeta.push_back({ c, (int)i, lbl });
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

void UghEditor::OnContentBrowserItemSelected(long itemIndex) {
    if (itemIndex < 0 || itemIndex >= (long)m_browserMeta.size() || m_isUpdatingUI) return;
    m_selectedTileChar = m_browserMeta[itemIndex].iniChar;
    if (m_toolMode == 0) SetToolMode(1);
    RefreshAllUI();
}

// ============================================================================
// Grid Access & Canvas Interaction
// ============================================================================

char UghEditor::GetCell(int levelId, int gX, int gY) const {
    if (!m_canvas || gX < 0 || gY < 0 || gX >= 20 || gY >= 15) return '0';
    const auto& lvls = m_canvas->GetUghConfig().levels;
    if (!lvls.count(levelId)) return '0';
    const auto& lines = lvls.at(levelId).lines;
    if (gY < (int)lines.size() && gX < (int)lines[gY].size()) return lines[gY][gX];
    return '0';
}

void UghEditor::SetCell(int levelId, int gX, int gY, char val) {
    if (!m_canvas || gX < 0 || gY < 0 || gX >= 20 || gY >= 15) return;
    auto& lines = m_canvas->GetUghConfigMutable().levels[levelId].lines;
    if ((int)lines.size() < 15) lines.resize(15, std::string(20, '0'));
    if ((int)lines[gY].size() < 20) lines[gY].resize(20, '0');
    lines[gY][gX] = val;
}

void UghEditor::FloodFill(int levelId, int startX, int startY, char replacement) {
    char target = GetCell(levelId, startX, startY);
    if (target == replacement) return;
    std::queue<wxPoint> q;
    q.push(wxPoint(startX, startY));
    SetCell(levelId, startX, startY, replacement);

    const int dx[4] = { 1, -1, 0, 0 }, dy[4] = { 0, 0, 1, -1 };
    while (!q.empty()) {
        wxPoint p = q.front(); q.pop();
        for (int d = 0; d < 4; ++d) {
            int nx = p.x + dx[d], ny = p.y + dy[d];
            if (nx >= 0 && nx < 20 && ny >= 0 && ny < 15 && GetCell(levelId, nx, ny) == target) {
                SetCell(levelId, nx, ny, replacement);
                q.push(wxPoint(nx, ny));
            }
        }
    }
}

void UghEditor::HandleCanvasAction(int gX, int gY, float worldX, float worldY, bool isRightClick, bool isDrag) {
    if (!m_canvas || !m_isActive) return;
    int curId = GetActiveLevelId();

    if (isRightClick) {
        m_selectedBubbleIdx = -1;
        m_isDrawingNewBubble = false;
        m_canvas->SetUghSelectedBubble(-1);
        m_canvas->SetUghBubblePreview(false);
        m_canvas->SetUghSelectedCell(wxPoint(-1, -1));
        RefreshBubblesUI();
        m_canvas->Refresh(false);
        return;
    }

    // Layer 3 (index 2) or Bubble Draw tool (mode 6):
    // Clicking an existing emitter selects & drags it; dragging empty space draws a new emitter zone.
    if (m_activeLayer == 2 || m_toolMode == 6) {
        auto& lvl = m_canvas->GetUghConfigMutable().levels[curId];
        int bsNum = ParseIntProp(lvl, "bs_num", 0);
        int bsW = ParseIntProp(lvl, "bs_xsz", 50);
        int bsH = ParseIntProp(lvl, "bs_ysz", 100);
        int px = std::clamp((int)std::round(worldX), 0, 800);
        int py = std::clamp((int)std::round(worldY), 0, 800);

        if (!isDrag) {
            int hitIdx = -1;
            for (int i = bsNum - 1; i >= 0; --i) {
                auto [bx, by] = ParsePairProp(lvl, "bs" + std::to_string(i) + "_pos", 0, 0);
                float rx = bx - bsW / 2.0f;
                float ry = by - (float)bsH;
                if (worldX >= rx && worldX <= rx + bsW && worldY >= ry && worldY <= ry + bsH) {
                    hitIdx = i;
                    break;
                }
            }

            if (!m_hasDragSnapshot) {
                m_dragStartSnapshot = CaptureSnapshot();
                m_hasDragSnapshot = true;
            }

            if (hitIdx >= 0) {
                m_isDrawingNewBubble = false;
                m_selectedBubbleIdx = hitIdx;
                m_canvas->SetUghSelectedBubble(hitIdx);
                RefreshBubblesUI();
                m_canvas->Refresh(false);
                return;
            }

            if (m_projectManager && m_projectManager->GetCurrentProject().cdrIssue == "19") {
                m_hasDragSnapshot = false;
                wxMessageBox(
                    L"V čísle CDR-19 (kde minihra Ponorka debutovala) ještě nebyl systém bublin v enginu naprogramován.\nPřidání bublin tedy ve hře nic neudělá.",
                    L"Nepodporováno v CDR-19",
                    wxOK | wxICON_INFORMATION
                );
                return;
            }

            m_selectedBubbleIdx = -1;
            m_canvas->SetUghSelectedBubble(-1);
            m_isDrawingNewBubble = true;
            m_bubbleDrawStartX = worldX;
            m_bubbleDrawStartY = worldY;
            m_canvas->SetUghBubblePreview(true, worldX, worldY, worldX, worldY);
            RefreshBubblesUI();
            return;
        }
        else {
            if (m_isDrawingNewBubble) {
                m_canvas->SetUghBubblePreview(true, m_bubbleDrawStartX, m_bubbleDrawStartY, worldX, worldY);
            }
            else if (m_selectedBubbleIdx >= 0 && m_selectedBubbleIdx < bsNum) {
                lvl.properties["bs" + std::to_string(m_selectedBubbleIdx) + "_pos"] = std::to_string(px) + "," + std::to_string(py);
                // Fast numeric update without rebuilding wxChoice to keep dragging smooth
                m_isUpdatingUI = true;
                if (m_panel->SpnCtrl_EmitorXPos) m_panel->SpnCtrl_EmitorXPos->SetValue(px);
                if (m_panel->SpnCtrl_EmitorYPos) m_panel->SpnCtrl_EmitorYPos->SetValue(py);
                m_isUpdatingUI = false;
            }
            return;
        }
    }

    if (gX < 0 || gY < 0 || gX >= 20 || gY >= 15) return;

    // Layer 2 (index 1): Entity layer — click/drag moves submarine spawn (plr_pos)
    if (m_activeLayer == 1) {
        if (m_selectedEntityType == 0) {
            if (!isDrag && !m_hasDragSnapshot) {
                m_dragStartSnapshot = CaptureSnapshot();
                m_hasDragSnapshot = true;
            }
            m_canvas->GetUghConfigMutable().levels[curId].properties["plr_pos"] =
                std::to_string(gX) + "," + std::to_string(gY);
            RefreshEntityInspectorUI();
            m_canvas->Refresh(false);
        }
        return;
    }

    auto selectInCB = [&](char iniChar) {
        if (!m_contentBrowser) return;
        m_isUpdatingUI = true;
        long sel = m_contentBrowser->GetNextItem(-1, wxLIST_NEXT_ALL, wxLIST_STATE_SELECTED);
        while (sel != -1) {
            m_contentBrowser->SetItemState(sel, 0, wxLIST_STATE_SELECTED | wxLIST_STATE_FOCUSED);
            sel = m_contentBrowser->GetNextItem(sel, wxLIST_NEXT_ALL, wxLIST_STATE_SELECTED);
        }
        for (size_t i = 0; i < m_browserMeta.size(); ++i) {
            if (m_browserMeta[i].iniChar == iniChar) {
                m_contentBrowser->SetItemState((long)i, wxLIST_STATE_SELECTED | wxLIST_STATE_FOCUSED, wxLIST_STATE_SELECTED | wxLIST_STATE_FOCUSED);
                m_contentBrowser->EnsureVisible((long)i);
                break;
            }
        }
        m_isUpdatingUI = false;
        };

    // Select tool (mode 0)
    if (m_toolMode == 0 && !isDrag) {
        m_canvas->SetUghSelectedCell(wxPoint(gX, gY));
        char c = GetCell(curId, gX, gY);
        if (c != '0' && c != ' ') {
            m_selectedTileChar = c;
            selectInCB(c);
            RefreshAllUI();
        }
        m_canvas->Refresh(false);
        return;
    }

    // Eyedropper tool (mode 5)
    if (m_toolMode == 5 && !isDrag) {
        char sampled = GetCell(curId, gX, gY);
        if (sampled != '0' && sampled != ' ') {
            m_selectedTileChar = sampled;
            selectInCB(sampled);
            RefreshAllUI();
            SetToolMode(1);
        }
        return;
    }

    // Guard against placing Cave Entrance (ID 36) on row 14 or exceeding the engine's 4-cave limit
    if (!isDrag && (m_toolMode == 1 || m_toolMode == 3)) {
        char checkChar = (m_selectedTileChar == '~') ? ';' : m_selectedTileChar;
        if ((checkChar - '1') == 36) {
            if (gY == 14) {
                wxMessageBox(L"Jeskyni (ID 36) nelze umístit na spodní řádek (řádek 14)!\nEngine hlásí: 'Invalid cave pos (at the bottom).'", L"Neplatná pozice jeskyně", wxOK | wxICON_WARNING);
                return;
            }
            int caveCount = 0;
            const auto& lines = m_canvas->GetUghConfig().levels.at(curId).lines;
            for (const auto& l : lines)
                for (char ch : l)
                    if (ch != '0' && ch != ' ' && ((ch == '~' ? ';' : ch) - '1') == 36) caveCount++;

            if (caveCount >= 4 && GetCell(curId, gX, gY) != m_selectedTileChar) {
                wxMessageBox(L"V jedné úrovni mohou být maximálně 4 jeskyně (ID 36)!\nEngine hlásí: 'Too many caves.'", L"Limit jeskyní", wxOK | wxICON_WARNING);
                return;
            }
        }
    }

    if (!isDrag && !m_hasDragSnapshot) {
        m_dragStartSnapshot = CaptureSnapshot();
        m_hasDragSnapshot = true;
    }

    char paintVal = (m_toolMode == 2) ? '0' : m_selectedTileChar;
    if (m_toolMode == 1 || m_toolMode == 2) {
        int bw = std::max(1, m_panel->SpnCtrl_XSizeBrush->GetValue());
        int bh = std::max(1, m_panel->SpnCtrl_YSizeBrush->GetValue());
        for (int dy = 0; dy < bh; ++dy)
            for (int dx = 0; dx < bw; ++dx)
                SetCell(curId, gX + dx, gY + dy, paintVal);
    }
    else if (m_toolMode == 3 && !isDrag) {
        FloodFill(curId, gX, gY, paintVal);
    }
}

void UghEditor::HandleCanvasMouseUp(int gX, int gY, float worldX, float worldY) {
    if (!m_canvas || !m_isActive) return;
    int curId = GetActiveLevelId();

    // Finalize newly drawn bubble emitter zone
    if (m_isDrawingNewBubble) {
        m_isDrawingNewBubble = false;
        m_canvas->SetUghBubblePreview(false);

        float x1 = std::min(m_bubbleDrawStartX, worldX);
        float x2 = std::max(m_bubbleDrawStartX, worldX);
        float y1 = std::min(m_bubbleDrawStartY, worldY);
        float y2 = std::max(m_bubbleDrawStartY, worldY);

        if ((x2 - x1) < 5.0f && (y2 - y1) < 5.0f) {
            m_hasDragSnapshot = false;
            m_canvas->Refresh(false);
            return;
        }

        int w = std::max(10, (int)std::round(x2 - x1));
        int h = std::max(10, (int)std::round(y2 - y1));
        int bx = std::clamp((int)std::round((x1 + x2) / 2.0f), 0, 800);
        int by = std::clamp((int)std::round(y2), 0, 800);

        auto& lvl = m_canvas->GetUghConfigMutable().levels[curId];
        int bsNum = ParseIntProp(lvl, "bs_num", 0);
        int newIdx = bsNum;
        lvl.properties["bs_num"] = std::to_string(bsNum + 1);
        lvl.properties["bs_xsz"] = std::to_string(w);
        lvl.properties["bs_ysz"] = std::to_string(h);
        if (!lvl.properties.count("bs_delta")) lvl.properties["bs_delta"] = "0.010000";
        lvl.properties["bs" + std::to_string(newIdx) + "_pos"] = std::to_string(bx) + "," + std::to_string(by);

        m_selectedBubbleIdx = newIdx;
        m_canvas->SetUghSelectedBubble(newIdx);
        RefreshBubblesUI();
    }

    // Finalize rectangle fill on Layer 0
    if (m_toolMode == 4 && m_activeLayer == 0) {
        wxPoint start = m_canvas->GetUghRectStart();
        if (start.x >= 0 && start.y >= 0) {
            int x1 = std::max(0, std::min(start.x, gX)), y1 = std::max(0, std::min(start.y, gY));
            int x2 = std::min(19, std::max(start.x, gX)), y2 = std::min(14, std::max(start.y, gY));
            for (int y = y1; y <= y2; ++y)
                for (int x = x1; x <= x2; ++x)
                    SetCell(curId, x, y, m_selectedTileChar);
        }
    }

    if (m_hasDragSnapshot) {
        m_hasDragSnapshot = false;
        PushHistory("Úprava mapy UGH", m_dragStartSnapshot, CaptureSnapshot());
        if (m_activeLayer == 2 || m_toolMode == 6) RefreshBubblesUI();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh(false);
    }
}

void UghEditor::SetToolMode(int mode) {
    m_toolMode = mode;
    if (m_canvas) m_canvas->SetUghToolMode(mode);
    // Automatically switch to the layer matching the chosen tool
    if (mode == 6 && m_activeLayer != 2) { m_activeLayer = 2; RefreshLayerNotebookPage(); }
    else if (mode == 7 && m_activeLayer != 1) { m_activeLayer = 1; RefreshLayerNotebookPage(); }
    else if (mode >= 1 && mode <= 5 && m_activeLayer != 0) { m_activeLayer = 0; RefreshLayerNotebookPage(); }
}

void UghEditor::ToggleGrid() {
    if (!m_canvas) return;
    bool next = !m_canvas->GetUghShowGrid();
    m_canvas->SetUghShowGrid(next);
    if (m_panel && m_panel->ChB_Grid) {
        m_isUpdatingUI = true;
        m_panel->ChB_Grid->SetValue(next);
        m_isUpdatingUI = false;
    }
}

void UghEditor::ToggleSnap() {
    if (m_canvas) m_canvas->SetUghSnapToGrid(!m_canvas->IsUghSnapEnabled());
}

void UghEditor::DeleteSelected() {
    if (!m_canvas) return;
    int curId = GetActiveLevelId();

    // Delete selected bubble emitter and shift subsequent bsX_pos keys down
    if ((m_activeLayer == 2 || m_toolMode == 6) && m_selectedBubbleIdx >= 0) {
        auto& lvl = m_canvas->GetUghConfigMutable().levels[curId];
        int bsNum = ParseIntProp(lvl, "bs_num", 0);
        if (m_selectedBubbleIdx < bsNum) {
            UghSnapshot before = CaptureSnapshot();
            for (int i = m_selectedBubbleIdx; i + 1 < bsNum; ++i) {
                lvl.properties["bs" + std::to_string(i) + "_pos"] =
                    lvl.properties["bs" + std::to_string(i + 1) + "_pos"];
            }
            lvl.properties.erase("bs" + std::to_string(bsNum - 1) + "_pos");
            lvl.properties["bs_num"] = std::to_string(bsNum - 1);

            m_selectedBubbleIdx = -1;
            m_canvas->SetUghSelectedBubble(-1);

            PushHistory("Smazání emitoru bublin UGH", before, CaptureSnapshot());
            RefreshBubblesUI();
            if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
            m_canvas->Refresh(false);
        }
        return;
    }

    wxPoint sel = m_canvas->GetUghSelectedCell();
    if (sel.x >= 0 && sel.y >= 0) {
        UghSnapshot before = CaptureSnapshot();
        SetCell(curId, sel.x, sel.y, '0');
        PushHistory("Smazání dlaždice UGH", before, CaptureSnapshot());
        m_canvas->Refresh(false);
    }
}

// ============================================================================
// Save, Revert & Engine Validation (INITPLAYGROUND rules)
// ============================================================================

bool UghEditor::SilentSave() {
    if (!m_projectManager || !m_canvas) return false;
    std::filesystem::path editRoot = m_projectManager->GetCurrentProject().projectRoot / "Edit";
    std::string cdrIssue = m_projectManager->GetCurrentProject().cdrIssue;
    std::string relPath = UghEncoder::ResolveValidatedRelativePath(m_minigameName, editRoot, cdrIssue);
    std::filesystem::path targetEditedPath = m_projectManager->GetEditedFilePath(relPath);

    if (UghEncoder::Encode(m_canvas->GetUghConfig(), targetEditedPath)) {
        std::ifstream in(targetEditedPath, std::ios::binary);
        std::ostringstream ss; ss << in.rdbuf();
        m_projectManager->SaveIniModification(relPath, ss.str());

        if (m_medalsDirty) { SaveMedalsToCdromekIni(); m_medalsDirty = false; }
        m_isDirty = false;
        UpdateTitleDirtyState();
        return true;
    }
    return false;
}

bool UghEditor::Save() {
    if (!m_isDirty) { wxMessageBox(L"Nejsou k dispozici žádné neuložené změny.", L"Info", wxOK | wxICON_INFORMATION); return true; }

    wxString report;
    if (!ValidateAllLevels(report)) {
        int res = wxMessageBox(
            L"UPOZORNĚNÍ (Kontrola enginu INITPLAYGROUND):\n\n" + report + L"\nChcete soubor přesto uložit?",
            L"Chyby v úrovních UGH",
            wxYES_NO | wxNO_DEFAULT | wxICON_WARNING
        );
        if (res != wxYES) return false;
    }

    if (SilentSave()) {
        if (m_statusBar) m_statusBar->SetStatusText(L"Minihra UGH (Ponorka) uložena do Edited a DB.");
        wxMessageBox(L"Změny v minihře UGH (Ponorka) byly úspěšně uloženy!", L"Uloženo", wxOK | wxICON_INFORMATION);
        return true;
    }
    return false;
}

void UghEditor::RevertChanges() {
    if (!m_projectManager || !m_canvas) return;
    if (wxMessageBox(L"Obnovit původní INI soubor minihry UGH a zahodit úpravy?", L"Obnovit", wxYES_NO | wxICON_WARNING) != wxYES) return;

    std::filesystem::path editRoot = m_projectManager->GetCurrentProject().projectRoot / "Edit";
    std::string relPath = UghEncoder::ResolveValidatedRelativePath(m_minigameName, editRoot, m_projectManager->GetCurrentProject().cdrIssue);
    m_projectManager->ClearIniModifications(relPath);
    std::filesystem::path editedPath = m_projectManager->GetEditedFilePath(relPath);
    if (std::filesystem::exists(editedPath)) { std::error_code ec; std::filesystem::remove(editedPath, ec); }

    GlobalHistory::GetInstance().ClearHistory();
    m_canvas->SetSelectedMazeIndex(m_canvas->GetSelectedMazeIndex());
    m_isDirty = false;
    UpdateTitleDirtyState();
    RefreshAllUI();
    PopulateContentBrowser();
    if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
    m_canvas->Refresh(false);
}

// Mirrors the original engine's INITPLAYGROUND checks:
// - At most 4 caves (ID 36) per level, never on bottom row (y == 14)
// - Solid walkplane (tile ID 0..9) underneath each cave with a nearby sign (ID 37..40)
// - Passenger routes (perX_cave / perX_wait) have <= 20 stops and no back-to-back duplicate caves
bool UghEditor::ValidateAllLevels(wxString& outReport) const {
    if (!m_canvas) return true;
    outReport.Clear();

    auto getTileId = [](const UghLevel& lvl, int x, int y) -> int {
        if (y < 0 || y >= (int)lvl.lines.size()) return -1;
        if (x < 0 || x >= (int)lvl.lines[y].size()) return -1;
        char c = lvl.lines[y][x];
        if (c == '0' || c == ' ') return -1;
        if (c == '~') c = ';';
        return c - '1';
        };

    auto countCsvItems = [](const std::string& s) {
        int cnt = 0;
        std::stringstream ss(s);
        std::string tok;
        while (std::getline(ss, tok, ',')) {
            if (tok.find_first_not_of(" \t\r\n") != std::string::npos) cnt++;
        }
        return cnt;
        };

    for (const auto& [lvlId, lvl] : m_canvas->GetUghConfig().levels) {
        int caveCount = 0;
        for (int y = 0; y < (int)lvl.lines.size(); ++y) {
            for (int x = 0; x < (int)lvl.lines[y].size(); ++x) {
                if (getTileId(lvl, x, y) != 36) continue;

                caveCount++;
                if (caveCount > 4) {
                    outReport += wxString::Format(L"• Úroveň %d: Více než 4 jeskyně (Too many caves).\n", lvlId);
                    continue;
                }
                if (y == 14) {
                    outReport += wxString::Format(L"• Úroveň %d [%d, %d]: Jeskyně na spodním řádku (Invalid cave pos).\n", lvlId, x, y);
                    continue;
                }

                // Measure contiguous walkplane (tile IDs 0..9) on the row directly below the cave
                int leftX = x, rightX = x;
                while (leftX >= 0) {
                    int t = getTileId(lvl, leftX, y + 1);
                    if (t < 0 || t >= 10) break;
                    leftX--;
                }
                while (rightX < 20) {
                    int t = getTileId(lvl, rightX, y + 1);
                    if (t < 0 || t >= 10) break;
                    rightX++;
                }

                if (leftX == rightX) {
                    outReport += wxString::Format(L"• Úroveň %d [%d, %d]: Chybí podlaha pod jeskyní (No walkplane in front of cave).\n", lvlId, x, y);
                    continue;
                }

                int signIdx = -1;
                for (int sx = leftX; sx < rightX; ++sx) {
                    int t = getTileId(lvl, sx, y);
                    if (t >= 37 && t <= 40) { signIdx = t - 37; break; }
                }

                if (signIdx == -1) {
                    outReport += wxString::Format(L"• Úroveň %d [%d, %d]: Chybí cedule (ID 37–40) u jeskyně (No sign near cave).\n", lvlId, x, y);
                    continue;
                }

                int signDir = 1;
                std::string signKey = "sign" + std::to_string(signIdx);
                if (lvl.properties.count(signKey)) {
                    try { signDir = (std::stoi(lvl.properties.at(signKey)) != 0) ? 1 : 0; }
                    catch (...) {}
                }

                if ((signDir == 0 && rightX == x) || (signDir != 0 && leftX == x)) {
                    outReport += wxString::Format(L"• Úroveň %d [%d, %d]: Chybí podlaha ve směru cedule sign%d=%d (No walkplane in walk direction).\n", lvlId, x, y, signIdx, signDir);
                }
            }
        }

        // Validate passenger cave schedules (perX_cave / perX_wait)
        int pCount = GetPersonCount(lvl);
        for (int p = 0; p < pCount; ++p) {
            std::string cKey = "per" + std::to_string(p) + "_cave";
            std::string wKey = "per" + std::to_string(p) + "_wait";

            std::vector<int> caves;
            if (lvl.properties.count(cKey)) {
                std::stringstream ss(lvl.properties.at(cKey));
                std::string tok;
                while (std::getline(ss, tok, ',')) {
                    if (tok.find_first_not_of(" \t\r\n") != std::string::npos) {
                        try { caves.push_back(std::stoi(tok)); }
                        catch (...) {}
                    }
                }
            }

            int cNum = (int)caves.size();
            int wNum = lvl.properties.count(wKey) ? countCsvItems(lvl.properties.at(wKey)) : 0;

            if (cNum > 20) {
                outReport += wxString::Format(L"• Úroveň %d (per%d): Příliš mnoho bodů trasy (%d, max 20).\n", lvlId, p, cNum);
            }
            if (wNum < cNum) {
                outReport += wxString::Format(L"• Úroveň %d (per%d): Chybí časy čekání (%d časů pro %d jeskyní – chybějící budou 0 ms).\n", lvlId, p, wNum, cNum);
            }

            // Detect consecutive identical caves (including wrap-around from last to first)
            bool hasSameConsecutive = false;
            for (size_t i = 1; i < caves.size(); ++i) {
                if (caves[i] == caves[i - 1]) {
                    outReport += wxString::Format(L"• Úroveň %d (per%d): Stejná jeskyně (%d) hned za sebou – osoba vleze a hned vyleze!\n", lvlId, p, caves[i]);
                    hasSameConsecutive = true;
                    break;
                }
            }
            if (!hasSameConsecutive && caves.size() > 1 && caves.front() == caves.back()) {
                outReport += wxString::Format(L"• Úroveň %d (per%d): Trasa začíná i končí u stejné jeskyně (%d) – při smyčce vleze a hned vyleze!\n", lvlId, p, caves.front());
            }
        }
    }

    return outReport.IsEmpty();
}
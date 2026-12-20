#include "AstroEditor.h"
#include "AstroEncoder.h"
#include "RomCanvas.h"
#include "ProjectManager.h"
#include "GlobalHistory.h"
#include <wx/msgdlg.h>
#include <fstream>
#include <sstream>
#include <algorithm>

// Undo/redo command wrapping full AstroEditor state snapshots.
class AstroEditCommand : public ICommand {
private:
    std::string m_desc;
    std::function<void()> m_undo;
    std::function<void()> m_redo;
public:
    AstroEditCommand(std::string desc, std::function<void()> undo, std::function<void()> redo)
        : m_desc(std::move(desc)), m_undo(std::move(undo)), m_redo(std::move(redo)) {}
    void Execute() override { if (m_redo) m_redo(); }
    void Undo() override { if (m_undo) m_undo(); }
    std::string GetModuleName() const override { return "ROM Editor"; }
    std::string GetDescription() const override { return m_desc; }
};

static void ToLowerAst(std::string& s) {
    std::transform(s.begin(), s.end(), s.begin(),
        [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
}

AstroEditor::AstroEditor(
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
        m_panel = new P_MiniGameAstroPanel(m_toolsContainer);
        // Expand SpinCtrl ranges for high-level values (e.g. bonus=10000, probmin=100)
        if (m_panel->SpnCtrl_MeteorDamage) m_panel->SpnCtrl_MeteorDamage->SetRange(0, 100);
        if (m_panel->SpnCtrl_ShootDamage) m_panel->SpnCtrl_ShootDamage->SetRange(0, 100);
        if (m_panel->SpnCtrl_UfoDamage) m_panel->SpnCtrl_UfoDamage->SetRange(0, 100);
        if (m_panel->SpnCtrl_PointsForMeteor) m_panel->SpnCtrl_PointsForMeteor->SetRange(0, 99999);
        if (m_panel->SpnCtrl_PointsForUfo) m_panel->SpnCtrl_PointsForUfo->SetRange(0, 99999);
        if (m_panel->SpnCtrl_ExtraLifeScore) m_panel->SpnCtrl_ExtraLifeScore->SetRange(0, 999999);
        if (m_panel->SpnCtrl_FinalMultiplier) m_panel->SpnCtrl_FinalMultiplier->SetRange(0, 99);
        if (m_panel->SpnCtrl_LevelBonus) m_panel->SpnCtrl_LevelBonus->SetRange(0, 999999);
        if (m_panel->SpnCtrl_MeteorSteps) m_panel->SpnCtrl_MeteorSteps->SetRange(0, 10);
        if (m_panel->SpnCtrl_UfoShowMin) m_panel->SpnCtrl_UfoShowMin->SetRange(0, 9999);
        if (m_panel->SpnCtrl_UfoShowKoef) m_panel->SpnCtrl_UfoShowKoef->SetRange(0, 9999);
        if (m_panel->SpnCtrl_UfoAttackMin) m_panel->SpnCtrl_UfoAttackMin->SetRange(0, 9999);
        if (m_panel->SpnCtrl_UfoAttackKoef) m_panel->SpnCtrl_UfoAttackKoef->SetRange(0, 9999);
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

AstroEditor::~AstroEditor() {}

int AstroEditor::GetActiveLevelId() const {
    return m_canvas ? m_canvas->GetAstroSelectedLevel() : 1;
}

void AstroEditor::SetActiveLevelId(int lvl) {
    if (!m_canvas) return;
    m_canvas->SetAstroSelectedLevel(lvl);
    m_canvas->Refresh(false);
}

AstroEditor::AstroSnapshot AstroEditor::CaptureSnapshot() const {
    AstroSnapshot snap;
    if (m_canvas) {
        snap.cfg = m_canvas->GetAstroConfig();
        snap.selectedLevel = GetActiveLevelId();
    }
    snap.bronzeMedal = m_bronzeMedal;
    snap.silverMedal = m_silverMedal;
    snap.goldMedal = m_goldMedal;
    return snap;
}

void AstroEditor::ApplySnapshot(const AstroSnapshot& snap) {
    if (!m_canvas) return;
    m_canvas->GetAstroConfigMutable() = snap.cfg;
    m_canvas->SetAstroSelectedLevel(snap.selectedLevel);
    m_bronzeMedal = snap.bronzeMedal;
    m_silverMedal = snap.silverMedal;
    m_goldMedal = snap.goldMedal;
    MarkDirty();
    RefreshAllUI();
    if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
}

void AstroEditor::PushHistory(const std::string& desc, const AstroSnapshot& before, const AstroSnapshot& after) {
    MarkDirty();
    GlobalHistory::GetInstance().AddCommand(std::make_shared<AstroEditCommand>(
        desc,
        [this, before]() { ApplySnapshot(before); },
        [this, after]() { ApplySnapshot(after); }
    ));
}

void AstroEditor::MarkDirty() {
    m_isDirty = true;
    UpdateTitleDirtyState();
}

void AstroEditor::UpdateTitleDirtyState() {
    if (!m_editorTitle) return;
    wxString label = m_editorTitle->GetLabel();
    if (m_isDirty) {
        if (!label.EndsWith(" *")) m_editorTitle->SetLabel(label + " *");
    }
    else {
        if (label.EndsWith(" *")) m_editorTitle->SetLabel(label.Left(label.Length() - 2));
    }
}

std::string AstroEditor::ResolveMasterIniRelPath() const {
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

void AstroEditor::LoadMedalsFromCdromekIni() {
    m_bronzeMedal = 0; m_silverMedal = 0; m_goldMedal = 0;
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
            ToLowerAst(curSec);
        }
        else if (curSec.find("astro") == 0) {
            size_t eq = trimmed.find('=');
            if (eq != std::string::npos) {
                std::string k = trimmed.substr(0, eq);
                std::string v = trimmed.substr(eq + 1);
                ToLowerAst(k);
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

void AstroEditor::SaveMedalsToCdromekIni() {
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
            ToLowerAst(curSec);
            lines.push_back(line);
            continue;
        }
        if (curSec.find("astro") == 0) {
            size_t eq = trimmed.find('=');
            if (eq != std::string::npos && trimmed[0] != ';') {
                std::string k = trimmed.substr(0, eq);
                ToLowerAst(k);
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

void AstroEditor::EnterEditMode() {
    if (!m_canvas || !m_panel || !m_toolsContainer) return;
    if (!m_canvas->GetAstroConfig().isAstro) return;

    int idx = m_canvas->GetSelectedMazeIndex();
    const auto& vars = m_canvas->GetMazeVariants();
    m_minigameName = (idx > 0 && idx < (int)vars.size()) ? vars[idx].name : "astro";

    m_isActive = true;
    m_activeLayer = 0;
    m_canvas->SetAstroEditMode(true);
    LoadMedalsFromCdromekIni();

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

    m_panel->Layout();
    m_toolsContainer->Layout();
    m_toolsContainer->FitInside();
    RefreshAllUI();

    if (m_statusBar) {
        m_statusBar->SetStatusText(wxString::Format(L"Režim úprav Astro (%s) AKTIVOVÁN.", m_minigameName));
    }
}

void AstroEditor::ExitEditMode() {
    if (!m_isActive) return;
    m_isActive = false;

    if (m_canvas) {
        m_canvas->SetAstroEditMode(false);
        m_canvas->Refresh(false);
    }
    if (m_panel) m_panel->Hide();
    if (cb_OnExitMinigameEdit) cb_OnExitMinigameEdit();
}

void AstroEditor::BindPanelEvents() {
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
            for (const auto& [id, lvl] : m_canvas->GetAstroConfig().levels) {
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
        AstroSnapshot before = CaptureSnapshot();
        auto& cfg = m_canvas->GetAstroConfigMutable();
        int newId = cfg.levels.empty() ? 1 : (cfg.levels.rbegin()->first + 1);

        AstroLevel newLvl;
        newLvl.bonus = 1000;
        newLvl.metStartNum = 2; newLvl.metStartSize = 1; newLvl.metEndSize = 3; newLvl.metMaxCrash = 1;
        newLvl.ufoMaxNum = 1; newLvl.ufoProbMin = 50; newLvl.ufoProb = 200; newLvl.ufoMinAgress = 25; newLvl.ufoAgression = 75;

        cfg.levels[newId] = newLvl;
        cfg.numLevels = (int)cfg.levels.size();
        SetActiveLevelId(newId);

        AstroSnapshot after = CaptureSnapshot();
        PushHistory("Přidání nové úrovně Astro", before, after);
        RefreshAllUI();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        });

    m_panel->Btn_DuplicateLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        int curId = GetActiveLevelId();
        auto& cfg = m_canvas->GetAstroConfigMutable();
        if (!cfg.levels.count(curId)) return;

        AstroSnapshot before = CaptureSnapshot();
        int newId = cfg.levels.rbegin()->first + 1;
        cfg.levels[newId] = cfg.levels[curId];
        cfg.numLevels = (int)cfg.levels.size();
        SetActiveLevelId(newId);

        AstroSnapshot after = CaptureSnapshot();
        PushHistory("Duplikování úrovně Astro", before, after);
        RefreshAllUI();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        });

    m_panel->Btn_RemoveLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        int curId = GetActiveLevelId();
        auto& cfg = m_canvas->GetAstroConfigMutable();
        if (cfg.levels.size() <= 1) {
            wxMessageBox(L"Nelze smazat poslední úroveň!", L"Upozornění", wxOK | wxICON_WARNING);
            return;
        }
        if (wxMessageBox(wxString::Format(L"Opravdu smazat úroveň %d?", curId), L"Smazat úroveň", wxYES_NO | wxICON_WARNING) != wxYES) return;

        AstroSnapshot before = CaptureSnapshot();
        cfg.levels.erase(curId);
        std::map<int, AstroLevel> reindexed;
        int idx = 1;
        for (auto& [oldId, lvl] : cfg.levels) reindexed[idx++] = lvl;
        cfg.levels = reindexed;
        cfg.numLevels = (int)cfg.levels.size();
        SetActiveLevelId(std::min(curId, cfg.numLevels));

        AstroSnapshot after = CaptureSnapshot();
        PushHistory("Smazání úrovně Astro", before, after);
        RefreshAllUI();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        });

    m_panel->Btn_DeleteLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        int curId = GetActiveLevelId();
        if (wxMessageBox(wxString::Format(L"Vynulovat parametry úrovně %d?", curId), L"Reset úrovně", wxYES_NO | wxICON_WARNING) != wxYES) return;

        AstroSnapshot before = CaptureSnapshot();
        m_canvas->GetAstroConfigMutable().levels[curId] = AstroLevel();
        AstroSnapshot after = CaptureSnapshot();
        PushHistory("Vynulování úrovně Astro", before, after);
        RefreshAllUI();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        });

    auto onMedalSpin = [this](wxSpinEvent&) {
        if (m_isUpdatingUI) return;
        AstroSnapshot before = CaptureSnapshot();
        m_bronzeMedal = m_panel->SpnCtrl_BronzeMedal->GetValue();
        m_silverMedal = m_panel->SpnCtrl_SilverMedal->GetValue();
        m_goldMedal = m_panel->SpnCtrl_GoldMedal->GetValue();
        m_medalsDirty = true;
        AstroSnapshot after = CaptureSnapshot();
        PushHistory("Změna medailí Astro (medalsafter)", before, after);
        };
    m_panel->SpnCtrl_BronzeMedal->Bind(wxEVT_SPINCTRL, onMedalSpin);
    m_panel->SpnCtrl_SilverMedal->Bind(wxEVT_SPINCTRL, onMedalSpin);
    m_panel->SpnCtrl_GoldMedal->Bind(wxEVT_SPINCTRL, onMedalSpin);

    m_panel->ChC_LayerType->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) {
        if (m_isUpdatingUI) return;
        m_activeLayer = m_panel->ChC_LayerType->GetSelection();
        RefreshLayerNotebookPage();
        });

    // Page 1: Global rules (lives, damage, scoring)
    auto onGlobalSpin = [this](wxSpinEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        AstroSnapshot before = CaptureSnapshot();
        auto& cfg = m_canvas->GetAstroConfigMutable();
        cfg.numLives = m_panel->SpnCtrl_Lifes->GetValue();
        cfg.enMeteor = m_panel->SpnCtrl_MeteorDamage->GetValue();
        cfg.enUfoFire = m_panel->SpnCtrl_ShootDamage->GetValue();
        cfg.enUfo = m_panel->SpnCtrl_UfoDamage->GetValue();
        cfg.scMeteor = m_panel->SpnCtrl_PointsForMeteor->GetValue();
        cfg.scUfo = m_panel->SpnCtrl_PointsForUfo->GetValue();
        cfg.scAddLive = m_panel->SpnCtrl_ExtraLifeScore->GetValue();
        cfg.scBonus = m_panel->SpnCtrl_FinalMultiplier->GetValue();
        AstroSnapshot after = CaptureSnapshot();
        PushHistory("Úprava globálních pravidel Astro", before, after);
        };
    m_panel->SpnCtrl_Lifes->Bind(wxEVT_SPINCTRL, onGlobalSpin);
    m_panel->SpnCtrl_MeteorDamage->Bind(wxEVT_SPINCTRL, onGlobalSpin);
    m_panel->SpnCtrl_ShootDamage->Bind(wxEVT_SPINCTRL, onGlobalSpin);
    m_panel->SpnCtrl_UfoDamage->Bind(wxEVT_SPINCTRL, onGlobalSpin);
    m_panel->SpnCtrl_PointsForMeteor->Bind(wxEVT_SPINCTRL, onGlobalSpin);
    m_panel->SpnCtrl_PointsForUfo->Bind(wxEVT_SPINCTRL, onGlobalSpin);
    m_panel->SpnCtrl_ExtraLifeScore->Bind(wxEVT_SPINCTRL, onGlobalSpin);
    m_panel->SpnCtrl_FinalMultiplier->Bind(wxEVT_SPINCTRL, onGlobalSpin);

    // Page 2: Meteors and level bonus
    auto onMeteorSpin = [this](wxSpinEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        AstroSnapshot before = CaptureSnapshot();
        auto& lvl = m_canvas->GetAstroConfigMutable().levels[GetActiveLevelId()];
        lvl.bonus = m_panel->SpnCtrl_LevelBonus->GetValue();
        lvl.metStartNum = m_panel->SpnCtrl_MeteorStartCount->GetValue();
        lvl.metStartSize = m_panel->SpnCtrl_MeteorStartSize->GetValue();
        lvl.metEndSize = m_panel->SpnCtrl_FinaLMeteorSize->GetValue();
        lvl.metMaxCrash = m_panel->SpnCtrl_MeteorSteps->GetValue();
        AstroSnapshot after = CaptureSnapshot();
        PushHistory("Úprava meteoritů/bonusu Astro", before, after);
        };
    m_panel->SpnCtrl_LevelBonus->Bind(wxEVT_SPINCTRL, onMeteorSpin);
    m_panel->SpnCtrl_MeteorStartCount->Bind(wxEVT_SPINCTRL, onMeteorSpin);
    m_panel->SpnCtrl_MeteorStartSize->Bind(wxEVT_SPINCTRL, onMeteorSpin);
    m_panel->SpnCtrl_FinaLMeteorSize->Bind(wxEVT_SPINCTRL, onMeteorSpin);
    m_panel->SpnCtrl_MeteorSteps->Bind(wxEVT_SPINCTRL, onMeteorSpin);

    // Page 3: UFO spawn and aggression parameters
    auto onUfoSpin = [this](wxSpinEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        AstroSnapshot before = CaptureSnapshot();
        auto& lvl = m_canvas->GetAstroConfigMutable().levels[GetActiveLevelId()];
        lvl.ufoMaxNum = m_panel->SpnCtrl_MaxUfo->GetValue();
        lvl.ufoProbMin = m_panel->SpnCtrl_UfoShowMin->GetValue();
        lvl.ufoProb = m_panel->SpnCtrl_UfoShowKoef->GetValue();
        lvl.ufoMinAgress = m_panel->SpnCtrl_UfoAttackMin->GetValue();
        lvl.ufoAgression = m_panel->SpnCtrl_UfoAttackKoef->GetValue();
        AstroSnapshot after = CaptureSnapshot();
        PushHistory("Úprava UFO Astro", before, after);
        };
    m_panel->SpnCtrl_MaxUfo->Bind(wxEVT_SPINCTRL, onUfoSpin);
    m_panel->SpnCtrl_UfoShowMin->Bind(wxEVT_SPINCTRL, onUfoSpin);
    m_panel->SpnCtrl_UfoShowKoef->Bind(wxEVT_SPINCTRL, onUfoSpin);
    m_panel->SpnCtrl_UfoAttackMin->Bind(wxEVT_SPINCTRL, onUfoSpin);
    m_panel->SpnCtrl_UfoAttackKoef->Bind(wxEVT_SPINCTRL, onUfoSpin);

    m_panel->PG_FilesAndProperties->Bind(wxEVT_PG_CHANGED, [this](wxPropertyGridEvent& e) {
        if (m_isUpdatingUI || !m_canvas) return;
        wxPGProperty* prop = e.GetProperty();
        if (!prop) return;
        if (prop->GetName() == "startlevel") {
            AstroSnapshot before = CaptureSnapshot();
            m_canvas->GetAstroConfigMutable().startLevel = prop->GetValue().GetInteger();
            AstroSnapshot after = CaptureSnapshot();
            PushHistory("Změna startlevel Astro", before, after);
        }
        });
}

void AstroEditor::RefreshAllUI() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;

    std::string relPath = AstroEncoder::ResolveValidatedRelativePath(
        m_minigameName, m_projectManager->GetCurrentProject().projectRoot / "Edit");
    m_panel->Txt_ActiveFileTitle->SetLabel(wxString::Format(L"Aktivní soubor: %s", std::filesystem::path(relPath).filename().string()));

    m_panel->SpnCtrl_BronzeMedal->SetValue(m_bronzeMedal);
    m_panel->SpnCtrl_SilverMedal->SetValue(m_silverMedal);
    m_panel->SpnCtrl_GoldMedal->SetValue(m_goldMedal);

    m_isUpdatingUI = false;
    RefreshLevelDropdown();
    RefreshLayerNotebookPage();
    RefreshGlobalUI();
    RefreshMeteorUI();
    RefreshUfoUI();
    RefreshGeneralGrid();
}

void AstroEditor::RefreshLevelDropdown() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;
    m_panel->ChC_LevelSelect->Clear();
    int activeId = GetActiveLevelId(), selIdx = 0, idx = 0;
    for (const auto& [id, lvl] : m_canvas->GetAstroConfig().levels) {
        m_panel->ChC_LevelSelect->Append(wxString::Format(L"Úroveň %d", id));
        if (id == activeId) selIdx = idx;
        idx++;
    }
    if (m_panel->ChC_LevelSelect->GetCount() > 0) m_panel->ChC_LevelSelect->SetSelection(selIdx);
    m_isUpdatingUI = false;
}

void AstroEditor::RefreshLayerNotebookPage() {
    if (!m_panel) return;
    m_isUpdatingUI = true;
    m_panel->ChC_LayerType->SetSelection(std::clamp(m_activeLayer, 0, 2));
    m_panel->SB_ToolsNotebook->SetSelection(std::clamp(m_activeLayer, 0, 2));
    m_panel->Layout();
    if (m_toolsContainer) { m_toolsContainer->Layout(); m_toolsContainer->FitInside(); }
    m_isUpdatingUI = false;
}

void AstroEditor::RefreshGlobalUI() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;
    const auto& cfg = m_canvas->GetAstroConfig();
    m_panel->SpnCtrl_Lifes->SetValue(cfg.numLives);
    m_panel->SpnCtrl_MeteorDamage->SetValue(cfg.enMeteor);
    m_panel->SpnCtrl_ShootDamage->SetValue(cfg.enUfoFire);
    m_panel->SpnCtrl_UfoDamage->SetValue(cfg.enUfo);
    m_panel->SpnCtrl_PointsForMeteor->SetValue(cfg.scMeteor);
    m_panel->SpnCtrl_PointsForUfo->SetValue(cfg.scUfo);
    m_panel->SpnCtrl_ExtraLifeScore->SetValue(cfg.scAddLive);
    m_panel->SpnCtrl_FinalMultiplier->SetValue(cfg.scBonus);
    m_isUpdatingUI = false;
}

void AstroEditor::RefreshMeteorUI() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;
    const auto& lvls = m_canvas->GetAstroConfig().levels;
    int curId = GetActiveLevelId();
    if (lvls.count(curId)) {
        const auto& lvl = lvls.at(curId);
        m_panel->SpnCtrl_LevelBonus->SetValue(lvl.bonus);
        m_panel->SpnCtrl_MeteorStartCount->SetValue(lvl.metStartNum);
        m_panel->SpnCtrl_MeteorStartSize->SetValue(lvl.metStartSize);
        m_panel->SpnCtrl_FinaLMeteorSize->SetValue(lvl.metEndSize);
        m_panel->SpnCtrl_MeteorSteps->SetValue(lvl.metMaxCrash);
    }
    m_isUpdatingUI = false;
}

void AstroEditor::RefreshUfoUI() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;
    const auto& lvls = m_canvas->GetAstroConfig().levels;
    int curId = GetActiveLevelId();
    if (lvls.count(curId)) {
        const auto& lvl = lvls.at(curId);
        m_panel->SpnCtrl_MaxUfo->SetValue(lvl.ufoMaxNum);
        m_panel->SpnCtrl_UfoShowMin->SetValue(lvl.ufoProbMin);
        m_panel->SpnCtrl_UfoShowKoef->SetValue(lvl.ufoProb);
        m_panel->SpnCtrl_UfoAttackMin->SetValue(lvl.ufoMinAgress);
        m_panel->SpnCtrl_UfoAttackKoef->SetValue(lvl.ufoAgression);
    }
    m_isUpdatingUI = false;
}

void AstroEditor::RefreshGeneralGrid() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;
    wxPropertyGrid* pg = m_panel->PG_FilesAndProperties;
    pg->Clear();

    const auto& cfg = m_canvas->GetAstroConfig();
    wxPGProperty* catGen = pg->Append(new wxPropertyCategory(L"Sekce [general]", "ast_cat_gen"));
    pg->AppendIn(catGen, new wxIntProperty("numlevels", "numlevels", (int)cfg.levels.size()))->Enable(false);
    pg->AppendIn(catGen, new wxIntProperty("startlevel", "startlevel", cfg.startLevel));
    m_isUpdatingUI = false;
}

bool AstroEditor::SilentSave() {
    if (!m_projectManager || !m_canvas) return false;
    std::filesystem::path editRoot = m_projectManager->GetCurrentProject().projectRoot / "Edit";
    std::string relPath = AstroEncoder::ResolveValidatedRelativePath(m_minigameName, editRoot);
    std::filesystem::path targetEditedPath = m_projectManager->GetEditedFilePath(relPath);

    if (AstroEncoder::Encode(m_canvas->GetAstroConfig(), targetEditedPath)) {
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

bool AstroEditor::Save() {
    if (!m_isDirty) { wxMessageBox(L"Nejsou k dispozici žádné neuložené změny.", L"Info", wxOK | wxICON_INFORMATION); return true; }
    if (SilentSave()) {
        if (m_statusBar) m_statusBar->SetStatusText(L"Minihra Astro uložena do Edited a DB.");
        wxMessageBox(L"Změny v minihře Astro byly úspěšně uloženy!", L"Uloženo", wxOK | wxICON_INFORMATION);
        return true;
    }
    return false;
}

void AstroEditor::RevertChanges() {
    if (!m_projectManager || !m_canvas) return;
    if (wxMessageBox(L"Obnovit původní INI soubor minihry Astro a zahodit úpravy?", L"Obnovit", wxYES_NO | wxICON_WARNING) != wxYES) return;

    std::filesystem::path editRoot = m_projectManager->GetCurrentProject().projectRoot / "Edit";
    std::string relPath = AstroEncoder::ResolveValidatedRelativePath(m_minigameName, editRoot);
    m_projectManager->ClearIniModifications(relPath);
    std::filesystem::path editedPath = m_projectManager->GetEditedFilePath(relPath);
    if (std::filesystem::exists(editedPath)) { std::error_code ec; std::filesystem::remove(editedPath, ec); }

    GlobalHistory::GetInstance().ClearHistory();
    m_canvas->SetSelectedMazeIndex(m_canvas->GetSelectedMazeIndex());
    m_isDirty = false;
    m_medalsDirty = false;
    UpdateTitleDirtyState();
    LoadMedalsFromCdromekIni();
    RefreshAllUI();
    if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
}
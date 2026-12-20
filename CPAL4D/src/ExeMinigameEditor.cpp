#include "ExeMinigameEditor.h"
#include "RomCanvas.h"
#include "ProjectManager.h"
#include "GlobalHistory.h"
#include <wx/msgdlg.h>
#include "GfxDecoder.h"
#include "MinigameUtils.h"
#include <wx/imaglist.h>
#include <fstream>
#include <sstream>
#include <algorithm>

// Undo/redo command wrapping full ExeMinigameEditor state snapshots.
class ExeMinigameEditCommand : public ICommand {
private:
    std::string m_desc;
    std::function<void()> m_undo;
    std::function<void()> m_redo;
public:
    ExeMinigameEditCommand(std::string desc, std::function<void()> undo, std::function<void()> redo)
        : m_desc(std::move(desc)), m_undo(std::move(undo)), m_redo(std::move(redo)) {}
    void Execute() override { if (m_redo) m_redo(); }
    void Undo() override { if (m_undo) m_undo(); }
    std::string GetModuleName() const override { return "ROM Editor"; }
    std::string GetDescription() const override { return m_desc; }
};

static std::string TrimExe(const std::string& s) {
    size_t f = s.find_first_not_of(" \t\r\n");
    if (f == std::string::npos) return "";
    return s.substr(f, s.find_last_not_of(" \t\r\n") - f + 1);
}

static void ToLowerExe(std::string& s) {
    std::transform(s.begin(), s.end(), s.begin(),
        [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
}

ExeMinigameEditor::ExeMinigameEditor(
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
        m_panel = new P_ExeMiniGamePanel(m_toolsContainer);
        m_panel->SpnCtrl_HighScore->SetRange(0, 9999999);
        m_panel->SpnCtrl_KeyKillAnims->SetRange(-1, 999);

        // Empty 5th page for EXE minigames without game-specific settings (Xixit, Kapky, Pisk, Atomica)
        m_emptyPage = new wxPanel(m_panel->SB_ToolsNotebook, wxID_ANY);
        m_panel->SB_ToolsNotebook->AddPage(m_emptyPage, wxEmptyString, false);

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

ExeMinigameEditor::~ExeMinigameEditor() {}

// Resolves the master cdromek*.ini path, preferring the file that contains [m_sectionName].
std::string ExeMinigameEditor::ResolveMasterIniRelPath() const {
    if (!m_projectManager) return "Exported-cdromek.res/cdromek.ini";
    std::filesystem::path editRoot = m_projectManager->GetCurrentProject().projectRoot / "Edit";
    std::string cdrIssue = m_projectManager->GetCurrentProject().cdrIssue;

    std::vector<std::string> candidateFiles;
    auto addUnique = [&](const std::string& fn) {
        if (std::find(candidateFiles.begin(), candidateFiles.end(), fn) == candidateFiles.end())
            candidateFiles.push_back(fn);
        };

    if (!cdrIssue.empty()) addUnique("cdromek_" + cdrIssue + ".ini");
    addUnique("cdromek.ini");

    for (const auto& dir : { editRoot / "Edited" / "Exported-cdromek.res", editRoot / "Edited", editRoot / "Exported-cdromek.res", editRoot }) {
        if (!std::filesystem::exists(dir)) continue;
        for (const auto& entry : std::filesystem::directory_iterator(dir)) {
            if (!entry.is_regular_file()) continue;
            std::string fn = entry.path().filename().string();
            std::string fnLow = fn;
            ToLowerExe(fnLow);
            if (fnLow.find("cdromek") == 0 && entry.path().extension() == ".ini") {
                addUnique(fn);
            }
        }
    }

    auto resolveDiskPath = [&](const std::string& fn) -> std::filesystem::path {
        std::string rel = "Exported-cdromek.res/" + fn;
        std::filesystem::path p = m_projectManager->GetEditedFilePath(rel);
        if (std::filesystem::exists(p)) return p;
        if (std::filesystem::exists(editRoot / "Edited" / fn)) return editRoot / "Edited" / fn;
        if (std::filesystem::exists(editRoot / rel)) return editRoot / rel;
        if (std::filesystem::exists(editRoot / fn)) return editRoot / fn;
        return {};
        };

    std::string firstExisting;
    for (const auto& fn : candidateFiles) {
        std::filesystem::path diskPath = resolveDiskPath(fn);
        if (diskPath.empty()) continue;
        if (firstExisting.empty()) firstExisting = "Exported-cdromek.res/" + fn;

        if (!m_sectionName.empty()) {
            std::ifstream in(diskPath);
            std::string line;
            while (std::getline(in, line)) {
                size_t cpos = line.find("//");
                if (cpos != std::string::npos) line = line.substr(0, cpos);
                line = TrimExe(line);
                if (line.size() >= 2 && line.front() == '[' && line.back() == ']') {
                    std::string sec = line.substr(1, line.size() - 2);
                    ToLowerExe(sec);
                    if (sec == m_sectionName) return "Exported-cdromek.res/" + fn;
                }
            }
        }
    }

    return firstExisting.empty() ? "Exported-cdromek.res/cdromek.ini" : firstExisting;
}

void ExeMinigameEditor::DetectActiveGame() {
    m_gameKind = ExeGameKind::None;
    m_sectionName.clear();
    if (!m_canvas) return;

    int idx = m_canvas->GetSelectedMazeIndex();
    const auto& vars = m_canvas->GetMazeVariants();
    std::string varName = (idx > 0 && idx < (int)vars.size()) ? vars[idx].name : "";
    ToLowerExe(varName);

    if (m_canvas->GetGalaoConfig().isGalao) {
        m_gameKind = ExeGameKind::Galao;
        m_sectionName = varName.empty() ? "galao" : varName;
    }
    else if (m_canvas->GetKeyKillConfig().isKeyKill && !m_canvas->GetKeyKillConfig().isLeftover) {
        m_gameKind = ExeGameKind::KeyKill;
        m_sectionName = m_canvas->GetKeyKillConfig().name;
    }
    else if (m_canvas->GetMemorizeConfig().isMemorize) {
        m_gameKind = ExeGameKind::Memorize;
        m_sectionName = varName.empty() ? "mem01" : varName;
    }
    else if (m_canvas->GetCheckersConfig().isCheckers) {
        m_gameKind = ExeGameKind::Checkers;
        const auto& ccfg = m_canvas->GetCheckersConfig();
        m_sectionName = !varName.empty() ? varName : (ccfg.name.empty() ? "dama" : ccfg.name);
    }
    else if (m_canvas->GetXixitConfig().isXixit) {
        m_gameKind = ExeGameKind::Xixit;
        m_sectionName = m_canvas->GetXixitConfig().name;
    }
    else if (m_canvas->GetKapkyConfig().isKapky) {
        m_gameKind = ExeGameKind::Kapky;
        m_sectionName = m_canvas->GetKapkyConfig().name;
    }
    else if (m_canvas->GetPiskConfig().isPisk) {
        m_gameKind = ExeGameKind::Pisk;
        m_sectionName = m_canvas->GetPiskConfig().name;
    }
    else if (m_canvas->GetAtomicaConfig().isAtomica) {
        m_gameKind = ExeGameKind::Atomica;
        m_sectionName = m_canvas->GetAtomicaConfig().name;
    }
    ToLowerExe(m_sectionName);
}

void ExeMinigameEditor::LoadFromMasterIni() {
    m_state = ExeSnapshot();
    m_medalKey = "medalsafter";

    if (m_gameKind == ExeGameKind::Checkers) {
        m_state.checkersSmallGame = (m_sectionName == "dama2");
        m_state.checkersGetMedals = false;
    }

    if (m_projectManager && !m_sectionName.empty()) {
        std::filesystem::path editRoot = m_projectManager->GetCurrentProject().projectRoot / "Edit";
        std::string relMaster = ResolveMasterIniRelPath();
        std::string fileName = std::filesystem::path(relMaster).filename().string();

        std::filesystem::path p = m_projectManager->GetEditedFilePath(relMaster);
        if (!std::filesystem::exists(p)) p = editRoot / "Edited" / fileName;
        if (!std::filesystem::exists(p)) p = editRoot / relMaster;
        if (!std::filesystem::exists(p)) p = editRoot / fileName;

        if (std::filesystem::exists(p)) {
            std::ifstream in(p);
            std::string line, curSec;
            while (std::getline(in, line)) {
                size_t cpos = line.find("//");
                if (cpos != std::string::npos) line = line.substr(0, cpos);
                line = TrimExe(line);
                if (line.empty() || line[0] == ';') continue;

                if (line.front() == '[' && line.back() == ']') {
                    curSec = line.substr(1, line.size() - 2);
                    ToLowerExe(curSec);
                    continue;
                }
                if (curSec == m_sectionName) {
                    size_t eq = line.find('=');
                    if (eq == std::string::npos) continue;
                    std::string k = TrimExe(line.substr(0, eq));
                    std::string v = TrimExe(line.substr(eq + 1));
                    ToLowerExe(k);
                    m_state.rawKeys[k] = v;

                    if (k == "medalsafter" || k == "med") {
                        m_medalKey = k;
                        std::stringstream ss(v);
                        std::string tok;
                        std::vector<int> vals;
                        while (std::getline(ss, tok, ',')) { try { vals.push_back(std::stoi(TrimExe(tok))); } catch (...) {} }
                        if (vals.size() >= 3) {
                            m_state.bronzeMedal = vals[0];
                            m_state.silverMedal = vals[1];
                            m_state.goldMedal = vals[2];
                        }
                    }
                    else if (k == "hiscore") { m_state.hasHiScore = true; try { m_state.hiScore = std::stoi(v); } catch (...) {} }
                    else if (k == "screens") { m_state.galaoScreens = v; }
                    else if (k == "numanims") { try { m_state.keyKillNumAnims = std::stoi(v); } catch (...) {} }
                    else if (k == "gfx") { m_state.memorizeGfx = v; }
                    else if (k == "smallgame") { try { m_state.checkersSmallGame = (std::stoi(v) != 0); } catch (...) {} }
                    else if (k == "getmedals") { try { m_state.checkersGetMedals = (std::stoi(v) != 0); } catch (...) {} }
                }
            }
        }
    }

    if (m_gameKind == ExeGameKind::Checkers) {
        if (!m_state.rawKeys.count("smallgame")) m_state.rawKeys["smallgame"] = m_state.checkersSmallGame ? "1" : "0";
        if (!m_state.rawKeys.count("getmedals")) m_state.rawKeys["getmedals"] = m_state.checkersGetMedals ? "1" : "0";
    }
}

bool ExeMinigameEditor::SaveToMasterIni() {
    if (!m_projectManager || m_sectionName.empty()) return false;

    std::filesystem::path editRoot = m_projectManager->GetCurrentProject().projectRoot / "Edit";
    std::string relMaster = ResolveMasterIniRelPath();
    std::string fileName = std::filesystem::path(relMaster).filename().string();

    std::filesystem::path origCdr = m_projectManager->GetEditedFilePath(relMaster);
    if (!std::filesystem::exists(origCdr)) origCdr = editRoot / "Edited" / fileName;
    if (!std::filesystem::exists(origCdr)) origCdr = editRoot / relMaster;
    if (!std::filesystem::exists(origCdr)) origCdr = editRoot / fileName;
    if (!std::filesystem::exists(origCdr)) return false;

    std::map<std::string, std::string> toWrite = m_state.rawKeys;
    toWrite[m_medalKey] = std::to_string(m_state.bronzeMedal) + "," +
        std::to_string(m_state.silverMedal) + "," + std::to_string(m_state.goldMedal);

    if (m_state.hasHiScore || m_state.hiScore > 0) toWrite["hiscore"] = std::to_string(m_state.hiScore);
    if (m_gameKind == ExeGameKind::Galao && !m_state.galaoScreens.empty()) toWrite["screens"] = m_state.galaoScreens;
    else if (m_gameKind == ExeGameKind::KeyKill && m_state.keyKillNumAnims >= 0) toWrite["numanims"] = std::to_string(m_state.keyKillNumAnims);
    else if (m_gameKind == ExeGameKind::Memorize && !m_state.memorizeGfx.empty()) toWrite["gfx"] = m_state.memorizeGfx;
    else if (m_gameKind == ExeGameKind::Checkers) {
        toWrite["smallgame"] = m_state.checkersSmallGame ? "1" : "0";
        toWrite["getmedals"] = m_state.checkersGetMedals ? "1" : "0";
    }

    std::ifstream in(origCdr);
    std::vector<std::string> lines;
    std::string line, curSec;
    std::map<std::string, bool> writtenKeys;
    bool sectionFound = false;

    auto flushRemainingKeys = [&]() {
        for (const auto& [k, v] : toWrite) {
            if (!writtenKeys[k]) {
                lines.push_back(k + "=" + v);
                writtenKeys[k] = true;
            }
        }
        };

    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        std::string trimmed = TrimExe(line);

        if (!trimmed.empty() && trimmed.front() == '[' && trimmed.back() == ']') {
            if (curSec == m_sectionName) flushRemainingKeys();
            curSec = trimmed.substr(1, trimmed.size() - 2);
            ToLowerExe(curSec);
            if (curSec == m_sectionName) sectionFound = true;
            lines.push_back(line);
            continue;
        }

        if (curSec == m_sectionName && !trimmed.empty() && trimmed[0] != ';' && trimmed.find("//") != 0) {
            size_t eq = trimmed.find('=');
            if (eq != std::string::npos) {
                std::string k = TrimExe(trimmed.substr(0, eq));
                ToLowerExe(k);
                if (toWrite.count(k)) {
                    lines.push_back(k + "=" + toWrite[k]);
                    writtenKeys[k] = true;
                    continue;
                }
            }
        }
        lines.push_back(line);
    }
    in.close();

    if (curSec == m_sectionName) flushRemainingKeys();
    else if (!sectionFound) {
        lines.push_back("");
        lines.push_back("[" + m_sectionName + "]");
        flushRemainingKeys();
    }

    std::filesystem::path targetCdr = m_projectManager->GetEditedFilePath(relMaster);
    std::ofstream out(targetCdr, std::ios::binary | std::ios::trunc);
    if (!out.is_open()) return false;

    std::ostringstream fullContent;
    for (const auto& l : lines) { out << l << "\r\n"; fullContent << l << "\r\n"; }
    out.close();
    m_projectManager->SaveIniModification(relMaster, fullContent.str());
    return true;
}

void ExeMinigameEditor::ApplySnapshot(const ExeSnapshot& snap) {
    m_state = snap;
    MarkDirty();
    RefreshAllUI();
    if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
}

void ExeMinigameEditor::PushHistory(const std::string& desc, const ExeSnapshot& before, const ExeSnapshot& after) {
    MarkDirty();
    GlobalHistory::GetInstance().AddCommand(std::make_shared<ExeMinigameEditCommand>(
        desc,
        [this, before]() { ApplySnapshot(before); },
        [this, after]() { ApplySnapshot(after); }
    ));
}

void ExeMinigameEditor::MarkDirty() {
    m_isDirty = true;
    UpdateTitleDirtyState();
}

void ExeMinigameEditor::UpdateTitleDirtyState() {
    if (!m_editorTitle) return;
    wxString label = m_editorTitle->GetLabel();
    if (m_isDirty) {
        if (!label.EndsWith(" *")) m_editorTitle->SetLabel(label + " *");
    }
    else {
        if (label.EndsWith(" *")) m_editorTitle->SetLabel(label.Left(label.Length() - 2));
    }
}

void ExeMinigameEditor::EnterEditMode() {
    if (!m_canvas || !m_panel || !m_toolsContainer) return;
    DetectActiveGame();
    if (m_gameKind == ExeGameKind::None) return;

    m_isActive = true;
    m_canvas->SetExeMinigameEditMode(true);
    LoadFromMasterIni();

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
    if (m_gameKind == ExeGameKind::Galao) PopulateGalaoContentBrowser();

    if (m_statusBar) {
        m_statusBar->SetStatusText(wxString::Format(L"Režim úprav EXE minihry [%s] AKTIVOVÁN.", m_sectionName));
    }
}

void ExeMinigameEditor::ExitEditMode() {
    if (!m_isActive) return;
    m_isActive = false;

    if (m_canvas) {
        m_canvas->SetExeMinigameEditMode(false);
        m_canvas->Refresh(false);
    }
    if (m_panel) m_panel->Hide();
    if (cb_OnExitMinigameEdit) cb_OnExitMinigameEdit();
}

void ExeMinigameEditor::ReloadActiveGame() {
    if (!m_isActive) return;
    DetectActiveGame();
    LoadFromMasterIni();
    RefreshAllUI();
    if (m_gameKind == ExeGameKind::Galao) PopulateGalaoContentBrowser();
}

void ExeMinigameEditor::BindPanelEvents() {
    if (!m_panel) return;

    m_panel->Bind(wxEVT_CHAR_HOOK, [this](wxKeyEvent& e) {
        if (m_isActive && e.GetKeyCode() == WXK_ESCAPE) { ExitEditMode(); return; }
        e.Skip();
        });

    m_panel->Btn_BackToRom->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { ExitEditMode(); });

    auto onMedalSpin = [this](wxSpinEvent&) {
        if (m_isUpdatingUI) return;
        ExeSnapshot before = CaptureSnapshot();
        m_state.bronzeMedal = m_panel->SpnCtrl_BronzeMedal->GetValue();
        m_state.silverMedal = m_panel->SpnCtrl_SilverMedal->GetValue();
        m_state.goldMedal = m_panel->SpnCtrl_GoldMedal->GetValue();
        m_state.rawKeys[m_medalKey] = std::to_string(m_state.bronzeMedal) + "," +
            std::to_string(m_state.silverMedal) + "," + std::to_string(m_state.goldMedal);
        PushHistory("Změna medailí [" + m_sectionName + "]", before, CaptureSnapshot());
        RefreshPropertyGrid();
        };
    m_panel->SpnCtrl_BronzeMedal->Bind(wxEVT_SPINCTRL, onMedalSpin);
    m_panel->SpnCtrl_SilverMedal->Bind(wxEVT_SPINCTRL, onMedalSpin);
    m_panel->SpnCtrl_GoldMedal->Bind(wxEVT_SPINCTRL, onMedalSpin);

    m_panel->SpnCtrl_HighScore->Bind(wxEVT_SPINCTRL, [this](wxSpinEvent&) {
        if (m_isUpdatingUI) return;
        ExeSnapshot before = CaptureSnapshot();
        m_state.hasHiScore = true;
        m_state.hiScore = m_panel->SpnCtrl_HighScore->GetValue();
        m_state.rawKeys["hiscore"] = std::to_string(m_state.hiScore);
        PushHistory("Změna High Score [" + m_sectionName + "]", before, CaptureSnapshot());
        RefreshPropertyGrid();
        });

    auto bindTxt = [](wxTextCtrl* c, std::function<void()> fn) {
        if (!c) return;
        c->Bind(wxEVT_TEXT_ENTER, [fn](wxCommandEvent&) { fn(); });
        c->Bind(wxEVT_KILL_FOCUS, [fn](wxFocusEvent& e) { fn(); e.Skip(); });
        };

    // Page 1: Galao screens
    bindTxt(m_panel->TxtCtrl_GalaoScreens, [this]() {
        if (m_isUpdatingUI || m_gameKind != ExeGameKind::Galao) return;
        std::string val = TrimExe(m_panel->TxtCtrl_GalaoScreens->GetValue().ToStdString());
        if (val == m_state.galaoScreens) return;
        ExeSnapshot before = CaptureSnapshot();
        m_state.galaoScreens = val;
        m_state.rawKeys["screens"] = val;
        PushHistory("Změna obrazovek Galao", before, CaptureSnapshot());
        RefreshPropertyGrid();
        });

    // Page 2: KeyKill animation count
    m_panel->SpnCtrl_KeyKillAnims->Bind(wxEVT_SPINCTRL, [this](wxSpinEvent&) {
        if (m_isUpdatingUI || m_gameKind != ExeGameKind::KeyKill) return;
        ExeSnapshot before = CaptureSnapshot();
        m_state.keyKillNumAnims = m_panel->SpnCtrl_KeyKillAnims->GetValue();
        m_state.rawKeys["numanims"] = std::to_string(m_state.keyKillNumAnims);
        PushHistory("Změna počtu animací KeyKill", before, CaptureSnapshot());
        RefreshPropertyGrid();
        });

    // Page 3: Memorize card GFX
    bindTxt(m_panel->TxtCtrl_MemorizeGFX, [this]() {
        if (m_isUpdatingUI || m_gameKind != ExeGameKind::Memorize) return;
        std::string val = TrimExe(m_panel->TxtCtrl_MemorizeGFX->GetValue().ToStdString());
        if (val == m_state.memorizeGfx) return;
        ExeSnapshot before = CaptureSnapshot();
        m_state.memorizeGfx = val;
        m_state.rawKeys["gfx"] = val;
        PushHistory("Změna karet GFX Memorize", before, CaptureSnapshot());
        RefreshPropertyGrid();
        });

    // Page 4: Checkers flags
    m_panel->ChcB_SmallChecker->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent& e) {
        if (m_isUpdatingUI || m_gameKind != ExeGameKind::Checkers) return;
        ExeSnapshot before = CaptureSnapshot();
        m_state.checkersSmallGame = e.IsChecked();
        m_state.rawKeys["smallgame"] = m_state.checkersSmallGame ? "1" : "0";
        PushHistory("Změna režimu Dámy (smallgame)", before, CaptureSnapshot());
        RefreshPropertyGrid();
        });
    m_panel->ChcB_CheckerMedals->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent& e) {
        if (m_isUpdatingUI || m_gameKind != ExeGameKind::Checkers) return;
        ExeSnapshot before = CaptureSnapshot();
        m_state.checkersGetMedals = e.IsChecked();
        m_state.rawKeys["getmedals"] = m_state.checkersGetMedals ? "1" : "0";
        PushHistory("Změna medailí Dámy (getmedals)", before, CaptureSnapshot());
        RefreshPropertyGrid();
        });

    // PropertyGrid: direct edit of any raw INI key in the section
    m_panel->PG_FilesAndProperties->Bind(wxEVT_PG_CHANGED, [this](wxPropertyGridEvent& e) {
        if (m_isUpdatingUI) return;
        wxPGProperty* p = e.GetProperty();
        if (!p) return;
        std::string key = p->GetName().ToStdString();
        std::string val = p->GetValueAsString().ToStdString();
        ExeSnapshot before = CaptureSnapshot();
        m_state.rawKeys[key] = val;
        PushHistory("Úprava parametru [" + m_sectionName + "] " + key, before, CaptureSnapshot());
        });
}

void ExeMinigameEditor::RefreshAllUI() {
    if (!m_panel) return;
    m_isUpdatingUI = true;

    std::string relMaster = ResolveMasterIniRelPath();
    m_panel->Txt_ActiveFileTitle->SetLabel(wxString::Format(L"Aktivní soubor: %s", std::filesystem::path(relMaster).filename().string()));
    m_panel->Txt_IniSection->SetLabel(wxString::Format(L"Sekce INI: [%s]", m_sectionName));

    m_panel->SpnCtrl_BronzeMedal->SetValue(m_state.bronzeMedal);
    m_panel->SpnCtrl_SilverMedal->SetValue(m_state.silverMedal);
    m_panel->SpnCtrl_GoldMedal->SetValue(m_state.goldMedal);

    bool showHi = (m_gameKind == ExeGameKind::Galao || m_gameKind == ExeGameKind::Xixit ||
        m_gameKind == ExeGameKind::Kapky || m_gameKind == ExeGameKind::Pisk ||
        m_gameKind == ExeGameKind::KeyKill || m_state.hasHiScore);
    m_panel->SpnCtrl_HighScore->Enable(showHi);
    m_panel->SpnCtrl_HighScore->SetValue(m_state.hiScore);

    m_panel->ChC_LayerType->Clear();
    if (m_gameKind == ExeGameKind::Galao) {
        m_panel->ChC_LayerType->Append(L"1. Raketky - Galao: Obrazovky");
        m_panel->ChC_LayerType->SetSelection(0);
        m_panel->ChC_LayerType->Enable(true);
        m_panel->SB_ToolsNotebook->SetSelection(0);
        m_panel->TxtCtrl_GalaoScreens->SetValue(m_state.galaoScreens);
    }
    else if (m_gameKind == ExeGameKind::KeyKill) {
        m_panel->ChC_LayerType->Append(L"2. Písař - KeyKill: Počet animací");
        m_panel->ChC_LayerType->SetSelection(0);
        m_panel->ChC_LayerType->Enable(true);
        m_panel->SB_ToolsNotebook->SetSelection(1);
        m_panel->SpnCtrl_KeyKillAnims->SetValue(m_state.keyKillNumAnims);
    }
    else if (m_gameKind == ExeGameKind::Memorize) {
        m_panel->ChC_LayerType->Append(L"3. Pamatovák - Memorize: Karty GFX");
        m_panel->ChC_LayerType->SetSelection(0);
        m_panel->ChC_LayerType->Enable(true);
        m_panel->SB_ToolsNotebook->SetSelection(2);
        m_panel->TxtCtrl_MemorizeGFX->SetValue(m_state.memorizeGfx);
    }
    else if (m_gameKind == ExeGameKind::Checkers) {
        m_panel->ChC_LayerType->Append(L"4. Dáma - Checkers: Malá dáma/Zisk medaile");
        m_panel->ChC_LayerType->SetSelection(0);
        m_panel->ChC_LayerType->Enable(true);
        m_panel->SB_ToolsNotebook->SetSelection(3);
        m_panel->ChcB_SmallChecker->SetValue(m_state.checkersSmallGame);
        m_panel->ChcB_CheckerMedals->SetValue(m_state.checkersGetMedals);
    }
    else {
        m_panel->ChC_LayerType->Append(L"Není potřeba (žádná specifická nastavení)");
        m_panel->ChC_LayerType->SetSelection(0);
        m_panel->ChC_LayerType->Enable(false);
        m_panel->SB_ToolsNotebook->SetSelection(4);
    }

    m_panel->Layout();
    if (m_toolsContainer) { m_toolsContainer->Layout(); m_toolsContainer->FitInside(); }

    m_isUpdatingUI = false;
    RefreshPropertyGrid();
}

void ExeMinigameEditor::PopulateGalaoContentBrowser() {
    if (!m_contentBrowser || !m_canvas) return;
    m_contentBrowser->DeleteAllItems();

    const auto& bmps = m_canvas->GetGalaoBgFrames();
    const auto& scrs = m_canvas->GetGalaoConfig().screens;
    if (bmps.empty()) return;

    wxImageList* imgList = new wxImageList(128, 128, true);
    for (size_t i = 0; i < bmps.size(); ++i) {
        wxImage padded(128, 128, true);
        padded.InitAlpha();
        for (int y = 0; y < 128; ++y)
            for (int x = 0; x < 128; ++x)
                padded.SetAlpha(x, y, 0);

        if (bmps[i].IsOk()) {
            wxImage img = bmps[i].ConvertToImage();
            if (img.IsOk()) {
                int ow = img.GetWidth(), oh = img.GetHeight();
                float scale = std::min(128.0f / std::max(1, ow), 128.0f / std::max(1, oh));
                if (scale > 1.0f) scale = 1.0f;
                int nw = std::max(1, (int)(ow * scale)), nh = std::max(1, (int)(oh * scale));
                wxImage scaled = (scale < 1.0f) ? img.Scale(nw, nh, wxIMAGE_QUALITY_HIGH) : img;
                padded.Paste(scaled, (128 - nw) / 2, (128 - nh) / 2);
            }
        }
        imgList->Add(wxBitmap(padded));
    }

    m_contentBrowser->AssignImageList(imgList, wxIMAGE_LIST_NORMAL);
    for (size_t i = 0; i < bmps.size(); ++i) {
        int matchedSlot = -1;
        for (size_t s = 0; s < scrs.size(); ++s) {
            if (scrs[s] == (int)i) { matchedSlot = (int)s; break; }
        }
        wxString lbl = (matchedSlot >= 0)
            ? wxString::Format(L"screens.gfx [Fr %zu] (Obrazovka #%d)", i, matchedSlot)
            : wxString::Format(L"screens.gfx [Fr %zu] (Nepoužito / Logo)", i);

        wxListItem li;
        li.SetId((long)i);
        li.SetImage((int)i);
        li.SetData((long)i);
        li.SetText(lbl);
        m_contentBrowser->InsertItem(li);
    }
}

void ExeMinigameEditor::OnContentBrowserItemSelected(long itemIndex) {
    if (!m_canvas || m_gameKind != ExeGameKind::Galao) return;
    const auto& scrs = m_canvas->GetGalaoConfig().screens;
    for (size_t s = 0; s < scrs.size(); ++s) {
        if (scrs[s] == (int)itemIndex) {
            m_canvas->SetGalaoSelectedScreen((int)s);
            if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
            return;
        }
    }
    m_canvas->SetGalaoPreviewFrame((int)itemIndex);
}

void ExeMinigameEditor::RefreshPropertyGrid() {
    if (!m_panel) return;
    m_isUpdatingUI = true;
    wxPropertyGrid* pg = m_panel->PG_FilesAndProperties;
    pg->Clear();

    wxPGProperty* cat = pg->Append(new wxPropertyCategory(wxString::Format(L"Sekce [%s]", m_sectionName), "exe_cat"));
    for (const auto& [k, v] : m_state.rawKeys) {
        pg->AppendIn(cat, new wxStringProperty(k, k, v));
    }
    m_isUpdatingUI = false;
}

bool ExeMinigameEditor::SilentSave() {
    if (!SaveToMasterIni()) return false;
    m_isDirty = false;
    UpdateTitleDirtyState();
    if (m_canvas) m_canvas->SetSelectedMazeIndex(m_canvas->GetSelectedMazeIndex());
    if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
    return true;
}

bool ExeMinigameEditor::Save() {
    if (!m_isDirty) {
        wxMessageBox(L"Nejsou k dispozici žádné neuložené změny.", L"Info", wxOK | wxICON_INFORMATION);
        return true;
    }
    if (SilentSave()) {
        if (m_statusBar) m_statusBar->SetStatusText(wxString::Format(L"Sekce [%s] uložena do Edited a DB.", m_sectionName));
        wxMessageBox(wxString::Format(L"Změny v sekci [%s] byly úspěšně uloženy!", m_sectionName), L"Uloženo", wxOK | wxICON_INFORMATION);
        return true;
    }
    wxMessageBox(L"Chyba při ukládání Master INI souboru!", L"Chyba", wxOK | wxICON_ERROR);
    return false;
}

void ExeMinigameEditor::RevertChanges() {
    if (!m_projectManager || !m_canvas) return;
    if (wxMessageBox(L"Obnovit původní Master INI a zahodit úpravy?", L"Obnovit", wxYES_NO | wxICON_WARNING) != wxYES) return;

    std::string relMaster = ResolveMasterIniRelPath();
    m_projectManager->ClearIniModifications(relMaster);
    std::filesystem::path editedPath = m_projectManager->GetEditedFilePath(relMaster);
    if (std::filesystem::exists(editedPath)) { std::error_code ec; std::filesystem::remove(editedPath, ec); }

    GlobalHistory::GetInstance().ClearHistory();
    m_canvas->SetSelectedMazeIndex(m_canvas->GetSelectedMazeIndex());
    LoadFromMasterIni();
    m_isDirty = false;
    UpdateTitleDirtyState();
    RefreshAllUI();
    if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
}
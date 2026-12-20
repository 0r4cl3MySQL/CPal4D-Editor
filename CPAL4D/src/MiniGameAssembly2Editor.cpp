#include "MiniGameAssembly2Editor.h"
#include "BomberEncoder.h"
#include "MinigameUtils.h"
#include <wx/msgdlg.h>
#include <wx/imaglist.h>
#include <wx/tokenzr.h>
#include <queue>
#include <cmath>
#include <algorithm>
#include <sstream>
#include <fstream>

// Undo/redo command wrapping full BomberConfig snapshots.
class MGA2EditCommand : public ICommand {
private:
    std::string m_desc;
    std::function<void()> m_undo;
    std::function<void()> m_execute;
public:
    MGA2EditCommand(std::string desc, std::function<void()> undo, std::function<void()> execute)
        : m_desc(std::move(desc)), m_undo(std::move(undo)), m_execute(std::move(execute)) {}

    void Execute() override { m_execute(); }
    void Undo() override { m_undo(); }
    std::string GetModuleName() const override { return "ROM Editor"; }
    std::string GetDescription() const override { return m_desc; }
};

// ============================================================================
// Construction, Dirty State & History Management
// ============================================================================

MiniGameAssembly2Editor::MiniGameAssembly2Editor(
    RomCanvas* canvas, ProjectManager* pm, wxListCtrl* contentBrowser,
    wxStatusBar* statusBar, wxStaticText* editorTitle, wxScrolledWindow* toolsContainer)
    : m_canvas(canvas), m_projectManager(pm), m_contentBrowser(contentBrowser),
    m_statusBar(statusBar), m_editorTitle(editorTitle), m_toolsContainer(toolsContainer)
{
    if (m_toolsContainer) {
        m_panel = new P_MiniGameAssembly2Panel(m_toolsContainer);
        m_panel->Hide();
        BindPanelEvents();
    }

    if (m_canvas) {
        m_canvas->cb_OnMga2CanvasAction = [this](int gx, int gy, float wx, float wy, bool rClick, bool isDrag) {
            OnCanvasAction(gx, gy, wx, wy, rClick, isDrag);
            };
        m_canvas->cb_OnMga2CanvasMouseUp = [this](int gx, int gy, float wx, float wy) {
            OnCanvasMouseUp(gx, gy, wx, wy);
            };
    }
}

MiniGameAssembly2Editor::~MiniGameAssembly2Editor() {}

void MiniGameAssembly2Editor::SetDirty(bool dirty) {
    m_isDirty = dirty;
    if (!dirty) m_medalsDirty = false;
    if (m_editorTitle) {
        wxString label = m_editorTitle->GetLabel();
        if (m_isDirty || m_medalsDirty) {
            if (!label.EndsWith(" *")) m_editorTitle->SetLabel(label + " *");
        }
        else {
            if (label.EndsWith(" *")) m_editorTitle->SetLabel(label.Left(label.Length() - 2));
        }
    }
}

void MiniGameAssembly2Editor::PushHistoryState(const std::string& actionDesc, const BomberConfig& beforeState, const BomberConfig& afterState) {
    auto execute = [this, afterState]() {
        if (!m_canvas) return;
        m_canvas->GetBomberConfigMutable() = afterState;
        SetDirty(true);
        UpdateUI(true);
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh();
        };
    auto undo = [this, beforeState]() {
        if (!m_canvas) return;
        m_canvas->GetBomberConfigMutable() = beforeState;
        SetDirty(true);
        UpdateUI(true);
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh();
        };
    GlobalHistory::GetInstance().AddCommand(std::make_shared<MGA2EditCommand>(actionDesc, undo, execute));
}

// ============================================================================
// Audio Discovery & Master INI Medal Persistence
// ============================================================================

// Scans Exported-speech.res and Edited once for .wav/.ogg/.mp3 tracks to populate the music dropdown.
void MiniGameAssembly2Editor::ScanAudioFilesOnce() {
    m_cachedAudioFiles.clear();
    if (!m_projectManager) return;

    std::filesystem::path editRoot = m_projectManager->GetCurrentProject().projectRoot / "Edit";
    std::map<std::string, std::string> uniqueFiles;

    auto scanDir = [&](const std::filesystem::path& baseDir) {
        if (!std::filesystem::exists(baseDir)) return;
        for (const auto& entry : std::filesystem::recursive_directory_iterator(baseDir)) {
            if (!entry.is_regular_file()) continue;
            std::string ext = entry.path().extension().string();
            std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
            if (ext == ".wav" || ext == ".ogg" || ext == ".mp3") {
                std::string rel = std::filesystem::relative(entry.path(), baseDir).string();
                std::replace(rel.begin(), rel.end(), '/', '\\');
                std::string lowerRel = rel;
                std::transform(lowerRel.begin(), lowerRel.end(), lowerRel.begin(), ::tolower);
                uniqueFiles[lowerRel] = rel;
            }
        }
        };

    scanDir(editRoot / "Exported-speech.res");
    scanDir(editRoot / "Edited");

    for (const auto& [lowerKey, origRel] : uniqueFiles) m_cachedAudioFiles.push_back(origRel);
    std::sort(m_cachedAudioFiles.begin(), m_cachedAudioFiles.end());

    if (m_panel && m_panel->ChC_MusicFile) {
        m_panel->ChC_MusicFile->Freeze();
        m_panel->ChC_MusicFile->Clear();
        m_panel->ChC_MusicFile->Append("--- Výchozí / Žádná ---");
        for (const auto& af : m_cachedAudioFiles) m_panel->ChC_MusicFile->Append(af);
        m_panel->ChC_MusicFile->Thaw();
    }
}

// Resolves the issue-specific master INI (cdromek_XX.ini) or falls back to cdromek.ini.
static std::filesystem::path FindCdromekIniFile(ProjectManager* pm, const std::filesystem::path& editRoot, const std::string& cdrIssue, std::string& outRelPath) {
    std::string expectedName = cdrIssue.empty() ? "cdromek" : ("cdromek_" + cdrIssue);
    outRelPath = BomberEncoder::ResolveValidatedRelativePath(expectedName, editRoot, cdrIssue);
    if (outRelPath.empty()) outRelPath = BomberEncoder::ResolveValidatedRelativePath("cdromek", editRoot, cdrIssue);
    if (!outRelPath.empty() && pm) {
        std::filesystem::path edited = pm->GetEditedFilePath(outRelPath);
        if (std::filesystem::exists(edited)) return edited;
        std::filesystem::path orig = pm->GetOriginalFilePath(outRelPath);
        if (std::filesystem::exists(orig)) return orig;
    }

    std::string fname = cdrIssue.empty() ? "cdromek.ini" : ("cdromek_" + cdrIssue + ".ini");
    std::filesystem::path p = ResolveRomAssetPath(fname, editRoot);
    if (!std::filesystem::exists(p)) p = ResolveRomAssetPath("cdromek.ini", editRoot);
    if (std::filesystem::exists(p)) outRelPath = "Exported-cdromek.res/" + p.filename().string();
    return p;
}

void MiniGameAssembly2Editor::LoadMedalsFromCdromekIni() {
    m_medalsAfter = { 5, 10, 15 };
    if (!m_projectManager || !m_canvas) return;

    const auto& variants = m_canvas->GetMazeVariants();
    int selVar = m_canvas->GetSelectedMazeIndex();
    std::string varName = (selVar > 0 && selVar < (int)variants.size()) ? variants[selVar].name : "blud3";
    std::transform(varName.begin(), varName.end(), varName.begin(), ::tolower);

    std::filesystem::path editRoot = m_projectManager->GetCurrentProject().projectRoot / "Edit";
    std::string cdrIssue = m_projectManager->GetCurrentProject().cdrIssue;

    std::string relCdromek;
    std::filesystem::path cdromekPath = FindCdromekIniFile(m_projectManager, editRoot, cdrIssue, relCdromek);
    if (cdromekPath.empty() || !std::filesystem::exists(cdromekPath)) return;

    std::ifstream file(cdromekPath);
    if (!file.is_open()) return;

    std::string line, currentSection;
    std::map<std::string, std::string> secToLevelIni, secToMedals;

    auto trim = [](const std::string& s) -> std::string {
        size_t first = s.find_first_not_of(" \t\r\n\v");
        if (first == std::string::npos) return "";
        return s.substr(first, s.find_last_not_of(" \t\r\n\v") - first + 1);
        };

    while (std::getline(file, line)) {
        std::string t = trim(line);
        if (t.empty() || t[0] == ';' || t[0] == '#' || t.find("//") == 0) continue;
        if (t.front() == '[' && t.back() == ']') {
            currentSection = t.substr(1, t.size() - 2);
            std::transform(currentSection.begin(), currentSection.end(), currentSection.begin(), ::tolower);
        }
        else {
            size_t eq = t.find('=');
            if (eq != std::string::npos) {
                std::string k = trim(t.substr(0, eq));
                std::string v = trim(t.substr(eq + 1));
                size_t cPos = v.find_first_of(";#");
                if (cPos != std::string::npos) v = trim(v.substr(0, cPos));
                std::transform(k.begin(), k.end(), k.begin(), ::tolower);
                if (k == "levelini") {
                    std::string normV = v;
                    std::replace(normV.begin(), normV.end(), '\\', '/');
                    std::string stem = std::filesystem::path(normV).stem().string();
                    std::transform(stem.begin(), stem.end(), stem.begin(), ::tolower);
                    secToLevelIni[currentSection] = stem;
                }
                else if (k == "medalsafter") {
                    secToMedals[currentSection] = v;
                }
            }
        }
    }

    // Prefer non-_ed section referencing this levelini, then fall back to section name or [bomber]
    std::string matchedMedalsStr;
    for (const auto& [sec, stem] : secToLevelIni) {
        if (stem == varName && secToMedals.count(sec)) {
            matchedMedalsStr = secToMedals[sec];
            if (sec.find("_ed") == std::string::npos) break;
        }
    }
    if (matchedMedalsStr.empty() && secToMedals.count(varName)) matchedMedalsStr = secToMedals[varName];
    if (matchedMedalsStr.empty() && varName == "blud3" && secToMedals.count("bomber")) matchedMedalsStr = secToMedals["bomber"];

    if (!matchedMedalsStr.empty()) {
        std::stringstream ss(matchedMedalsStr);
        std::string item;
        int idx = 0;
        while (std::getline(ss, item, ',') && idx < 3) {
            try { m_medalsAfter[idx] = std::stoi(trim(item)); }
            catch (...) {}
            idx++;
        }
    }
}

bool MiniGameAssembly2Editor::SaveMedalsToCdromekIni() {
    if (!m_projectManager || !m_canvas) return false;

    if (m_panel) {
        if (m_panel->SpnCtrl_BronzeMedal) m_medalsAfter[0] = m_panel->SpnCtrl_BronzeMedal->GetValue();
        if (m_panel->SpnCtrl_SilverMedal) m_medalsAfter[1] = m_panel->SpnCtrl_SilverMedal->GetValue();
        if (m_panel->SpnCtrl_GoldMedal)   m_medalsAfter[2] = m_panel->SpnCtrl_GoldMedal->GetValue();
    }

    const auto& variants = m_canvas->GetMazeVariants();
    int selVar = m_canvas->GetSelectedMazeIndex();
    std::string varName = (selVar > 0 && selVar < (int)variants.size()) ? variants[selVar].name : "blud3";
    std::transform(varName.begin(), varName.end(), varName.begin(), ::tolower);

    std::filesystem::path editRoot = m_projectManager->GetCurrentProject().projectRoot / "Edit";
    std::string cdrIssue = m_projectManager->GetCurrentProject().cdrIssue;

    std::string relCdromekPath;
    std::filesystem::path sourceToRead = FindCdromekIniFile(m_projectManager, editRoot, cdrIssue, relCdromekPath);
    if (sourceToRead.empty() || !std::filesystem::exists(sourceToRead) || relCdromekPath.empty()) return false;

    std::filesystem::path editedPath = m_projectManager->GetEditedFilePath(relCdromekPath);

    std::ifstream in(sourceToRead, std::ios::binary);
    if (!in.is_open()) return false;

    std::vector<std::string> lines;
    std::string rawLine;
    while (std::getline(in, rawLine)) {
        if (!rawLine.empty() && rawLine.back() == '\r') rawLine.pop_back();
        lines.push_back(rawLine);
    }
    in.close();

    auto trim = [](const std::string& s) -> std::string {
        size_t first = s.find_first_not_of(" \t\r\n\v");
        if (first == std::string::npos) return "";
        return s.substr(first, s.find_last_not_of(" \t\r\n\v") - first + 1);
        };

    // Pass 1: Collect all sections referencing varName (e.g. [bomber], [bomber_ed1..4])
    std::map<std::string, bool> targetSections;
    std::vector<std::string> baseSectionNames;
    std::string curSec;

    for (const auto& l : lines) {
        std::string t = trim(l);
        if (t.empty() || t[0] == ';' || t[0] == '#' || t.find("//") == 0) continue;
        if (t.front() == '[' && t.back() == ']') {
            curSec = t.substr(1, t.size() - 2);
            std::transform(curSec.begin(), curSec.end(), curSec.begin(), ::tolower);
            if (curSec == varName || curSec.find(varName + "_ed") == 0 || (varName == "blud3" && (curSec == "bomber" || curSec.find("bomber_ed") == 0))) {
                targetSections[curSec] = true;
            }
        }
        else {
            size_t eq = t.find('=');
            if (eq != std::string::npos) {
                std::string k = trim(t.substr(0, eq));
                std::string v = trim(t.substr(eq + 1));
                size_t cPos = v.find_first_of(";#");
                if (cPos != std::string::npos) v = trim(v.substr(0, cPos));
                std::transform(k.begin(), k.end(), k.begin(), ::tolower);
                if (k == "levelini") {
                    std::string normV = v;
                    std::replace(normV.begin(), normV.end(), '\\', '/');
                    std::string stem = std::filesystem::path(normV).stem().string();
                    std::transform(stem.begin(), stem.end(), stem.begin(), ::tolower);
                    if (stem == varName) {
                        targetSections[curSec] = true;
                        baseSectionNames.push_back(curSec);
                    }
                }
            }
        }
    }

    // Also include editor-difficulty variants (<baseSec>_ed*) for any matched base section
    for (const auto& l : lines) {
        std::string t = trim(l);
        if (!t.empty() && t.front() == '[' && t.back() == ']') {
            std::string sec = t.substr(1, t.size() - 2);
            std::transform(sec.begin(), sec.end(), sec.begin(), ::tolower);
            for (const auto& baseSec : baseSectionNames) {
                if (sec.find(baseSec + "_ed") == 0) targetSections[sec] = true;
            }
        }
    }

    if (targetSections.empty()) return false;

    std::string newMedalsVal = std::to_string(m_medalsAfter[0]) + "," +
        std::to_string(m_medalsAfter[1]) + "," +
        std::to_string(m_medalsAfter[2]);

    // Pass 2: Rewrite medalsafter in all matched sections
    curSec.clear();
    for (auto& l : lines) {
        std::string t = trim(l);
        if (t.empty() || t[0] == ';' || t[0] == '#' || t.find("//") == 0) continue;
        if (t.front() == '[' && t.back() == ']') {
            curSec = t.substr(1, t.size() - 2);
            std::transform(curSec.begin(), curSec.end(), curSec.begin(), ::tolower);
        }
        else if (targetSections.count(curSec)) {
            size_t eq = t.find('=');
            if (eq != std::string::npos) {
                std::string k = trim(t.substr(0, eq));
                std::transform(k.begin(), k.end(), k.begin(), ::tolower);
                if (k == "medalsafter") l = "medalsafter=" + newMedalsVal;
            }
        }
    }

    std::error_code ec;
    std::filesystem::create_directories(editedPath.parent_path(), ec);
    std::ofstream out(editedPath, std::ios::binary | std::ios::trunc);
    if (!out.is_open()) return false;

    for (const auto& l : lines) out << l << "\r\n";
    out.close();

    m_projectManager->SaveIniModification(relCdromekPath, "MedalsEdited");
    m_medalsDirty = false;
    return true;
}

// ============================================================================
// Edit Mode Activation, Tool Switching & Entity Deletion
// ============================================================================

void MiniGameAssembly2Editor::EnterEditMode() {
    if (!m_canvas || !m_panel || !m_toolsContainer) return;

    m_isActive = true;
    m_isUpdatingUI = true;
    m_ignoreBrowserEventCount = 0;

    m_lastTileLayer = 0;
    m_selectedBrowserIndex = 0;
    m_activeTileChar = '1';
    m_selectedEntityCategory = 0;
    m_selectedEntityIndex = -1;
    m_pgExpandStates.clear();

    m_canvas->SetCameraTestEnabled(false);
    m_canvas->SetMga2EditMode(true);
    m_canvas->SetMga2ActiveLayer(0);
    m_canvas->SetMga2ToolMode(0);
    m_canvas->SetBomberSelectedInspectorItem("none");

    if (m_panel->ChC_LayerType) m_panel->ChC_LayerType->SetSelection(0);
    if (m_panel->SB_ToolsNotebook) m_panel->SB_ToolsNotebook->SetSelection(0);

    // Swap active panel inside the shared tools container
    for (auto node = m_toolsContainer->GetChildren().GetFirst(); node; node = node->GetNext()) {
        if (node->GetData() != m_panel) node->GetData()->Hide();
    }
    wxSizer* sizer = m_toolsContainer->GetSizer();
    if (!sizer) { sizer = new wxBoxSizer(wxVERTICAL); m_toolsContainer->SetSizer(sizer); }
    sizer->Clear(false);
    sizer->Add(m_panel, 0, wxEXPAND | wxALL, 0);
    m_panel->Show();

    m_toolsContainer->SetScrollRate(5, 5);

    // Configure brush, coordinate, speed, time, and medal spinbox ranges
    m_panel->SpnCtrl_XSizeBrush->SetRange(1, 15);
    m_panel->SpnCtrl_YSizeBrush->SetRange(1, 15);
    if (m_panel->SpnCtrl_XSizeBrush->GetValue() < 1) m_panel->SpnCtrl_XSizeBrush->SetValue(1);
    if (m_panel->SpnCtrl_YSizeBrush->GetValue() < 1) m_panel->SpnCtrl_YSizeBrush->SetValue(1);
    m_canvas->SetMga2BrushSize(m_panel->SpnCtrl_XSizeBrush->GetValue(), m_panel->SpnCtrl_YSizeBrush->GetValue());

    m_panel->SpnCtrl_XPos->SetRange(0, 10000);
    m_panel->SpnCtrl_YPos->SetRange(0, 10000);
    m_panel->SpnCtrl_EntitSpeed->SetRange(0, 999);
    m_panel->SpnCtrl_TimeLimit->SetRange(0, 9999999);

    if (m_panel->SpnCtrl_BronzeMedal) m_panel->SpnCtrl_BronzeMedal->SetRange(0, 999);
    if (m_panel->SpnCtrl_SilverMedal) m_panel->SpnCtrl_SilverMedal->SetRange(0, 999);
    if (m_panel->SpnCtrl_GoldMedal) m_panel->SpnCtrl_GoldMedal->SetRange(0, 999);
    if (m_panel->PG_FilesAndPropertios) m_panel->PG_FilesAndPropertios->SetMinSize(wxSize(-1, 260));

    m_canvas->GetBomberModule().showGround = true;
    m_canvas->GetBomberModule().showOntop = true;
    m_canvas->SetBomberShowGround(true);
    m_canvas->SetBomberShowOntop(true);

    LoadMedalsFromCdromekIni();
    ScanAudioFilesOnce();
    PopulatePropertyGrid();
    PopulateContentBrowserForLayer();

    m_isUpdatingUI = false;
    UpdateUI(false);
    SetDirty(false);

    m_panel->Layout();
    m_toolsContainer->Layout();
    m_toolsContainer->FitInside();

    if (m_statusBar) m_statusBar->SetStatusText(L"Editor minihry (Assembly 2) AKTIVOVÁN.");
}

void MiniGameAssembly2Editor::ExitEditMode() {
    if (!m_isActive) return;
    m_isActive = false;

    if (m_canvas) m_canvas->SetMga2EditMode(false);
    if (m_panel) m_panel->Hide();

    if (cb_OnExitMinigameEdit) cb_OnExitMinigameEdit();
}

void MiniGameAssembly2Editor::ClearSelection() {
    if (!m_canvas) return;
    m_selectedEntityIndex = -1;
    m_canvas->SetBomberSelectedInspectorItem("none");
    UpdateUI(false);
    m_canvas->Refresh(false);
}

void MiniGameAssembly2Editor::SetToolMode(int mode) {
    if (!m_canvas || !m_panel) return;
    m_canvas->SetMga2ToolMode(mode);

    int currentLayer = m_panel->ChC_LayerType->GetSelection();
    if (currentLayer == 0 || currentLayer == 1) m_lastTileLayer = currentLayer;

    // Auto-switch layer and notebook tab to match the selected tool
    if (mode == 6) {
        m_panel->SB_ToolsNotebook->SetSelection(1);
        if (m_panel->ChC_LayerType->GetSelection() != 2) {
            m_panel->ChC_LayerType->SetSelection(2);
            m_canvas->SetMga2ActiveLayer(2);
            PopulateContentBrowserForLayer();
        }
    }
    else if (mode == 7 || mode == 8) {
        m_panel->SB_ToolsNotebook->SetSelection(2);
    }
    else if (mode == 0 || mode == 2) {
        if (currentLayer == 2) m_panel->SB_ToolsNotebook->SetSelection(1);
        else m_panel->SB_ToolsNotebook->SetSelection(0);
    }
    else {
        m_panel->SB_ToolsNotebook->SetSelection(0);
        if (m_panel->ChC_LayerType->GetSelection() == 2) {
            m_panel->ChC_LayerType->SetSelection(m_lastTileLayer);
            m_canvas->SetMga2ActiveLayer(m_lastTileLayer);
            PopulateContentBrowserForLayer();
        }
    }

    UpdateUI(false);
    m_panel->Layout();
    if (m_toolsContainer) { m_toolsContainer->Layout(); m_toolsContainer->FitInside(); }
}

void MiniGameAssembly2Editor::ToggleGrid() {
    if (m_canvas) m_canvas->SetMga2ShowGrid(!m_canvas->IsMga2GridShown());
}

void MiniGameAssembly2Editor::ToggleSnap() {
    if (m_canvas) m_canvas->SetMga2SnapToGrid(!m_canvas->IsMga2SnapEnabled());
}

void MiniGameAssembly2Editor::DeleteSelectedEntity() {
    if (!m_canvas) return;
    BomberConfig before = m_canvas->GetBomberConfig();
    auto& cfg = m_canvas->GetBomberConfigMutable();
    int curId = m_canvas->GetBomberSelectedLevel();
    if (!cfg.levels.count(curId)) return;
    auto& lvl = cfg.levels[curId];

    if (m_selectedEntityCategory == 1 && m_selectedEntityIndex >= 0 && m_selectedEntityIndex < (int)lvl.creatures.size()) {
        lvl.creatures.erase(lvl.creatures.begin() + m_selectedEntityIndex);
        lvl.numcreats = (int)lvl.creatures.size();
        m_selectedEntityIndex = -1;
        m_canvas->SetBomberSelectedInspectorItem("none");
        SetDirty(true);
        PushHistoryState("Smazání potvory", before, cfg);
        UpdateUI(false);
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh();
    }
    else if (m_selectedEntityCategory == 2 && m_selectedEntityIndex >= 0 && m_selectedEntityIndex < (int)lvl.keys.size()) {
        lvl.keys.erase(lvl.keys.begin() + m_selectedEntityIndex);
        lvl.numkeys = (int)lvl.keys.size();
        m_selectedEntityIndex = -1;
        m_canvas->SetBomberSelectedInspectorItem("none");
        SetDirty(true);
        PushHistoryState("Smazání klíče/zámku", before, cfg);
        UpdateUI(false);
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh();
    }
}

// ============================================================================
// Panel Event Bindings
// ============================================================================

void MiniGameAssembly2Editor::BindPanelEvents() {
    if (!m_panel) return;

    if (m_panel->Btn_BackToRom) m_panel->Btn_BackToRom->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { ExitEditMode(); });
    if (m_panel->PG_FilesAndPropertios) m_panel->PG_FilesAndPropertios->Bind(wxEVT_PG_CHANGED, &MiniGameAssembly2Editor::OnPropertyGridChanged, this);

    // --- Level selection & CRUD ---
    if (m_panel->ChC_LevelSelect) {
        m_panel->ChC_LevelSelect->Bind(wxEVT_CHOICE, [this](wxCommandEvent& e) {
            if (m_isUpdatingUI || !m_canvas) return;
            const auto& cfg = m_canvas->GetBomberConfig();
            int sel = e.GetSelection(), idx = 0;
            for (const auto& [id, lvl] : cfg.levels) {
                if (idx == sel) { m_canvas->SetBomberSelectedLevel(id); break; }
                idx++;
            }
            m_selectedEntityIndex = -1;
            m_canvas->SetBomberSelectedInspectorItem("none");
            UpdateUI(false);
            if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
            });
    }

    if (m_panel->Btn_AddLevel) {
        m_panel->Btn_AddLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
            if (!m_canvas) return;
            BomberConfig before = m_canvas->GetBomberConfig();
            auto& cfg = m_canvas->GetBomberConfigMutable();

            int newId = cfg.levels.empty() ? 1 : (cfg.levels.rbegin()->first + 1);
            BomberLevel newLvl;
            newLvl.id = newId;
            newLvl.time = 100000;
            newLvl.plrX = 60; newLvl.plrY = 60; newLvl.plrDir = 1;
            for (int r = 0; r < 80; ++r) {
                newLvl.lines[r] = std::string(100, '0');
                newLvl.ontop[r] = std::string(100, '0');
            }
            cfg.levels[newId] = newLvl;
            cfg.numLevels = (int)cfg.levels.size();
            cfg.extraParams["numlevels"] = std::to_string(cfg.numLevels);
            m_canvas->SetBomberSelectedLevel(newId);

            SetDirty(true);
            PushHistoryState("Přidání nové úrovně " + std::to_string(newId), before, cfg);
            UpdateUI(true);
            if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
            });
    }

    if (m_panel->Btn_DuplicateLevel) {
        m_panel->Btn_DuplicateLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
            if (!m_canvas) return;
            BomberConfig before = m_canvas->GetBomberConfig();
            auto& cfg = m_canvas->GetBomberConfigMutable();
            int curId = m_canvas->GetBomberSelectedLevel();
            if (!cfg.levels.count(curId)) return;

            int newId = cfg.levels.rbegin()->first + 1;
            cfg.levels[newId] = cfg.levels[curId];
            cfg.levels[newId].id = newId;
            cfg.numLevels = (int)cfg.levels.size();
            cfg.extraParams["numlevels"] = std::to_string(cfg.numLevels);
            m_canvas->SetBomberSelectedLevel(newId);

            SetDirty(true);
            PushHistoryState("Duplikace úrovně " + std::to_string(curId), before, cfg);
            UpdateUI(true);
            if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
            });
    }

    if (m_panel->Btn_RemoveLevel) {
        m_panel->Btn_RemoveLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
            if (!m_canvas) return;
            auto& cfg = m_canvas->GetBomberConfigMutable();
            if (cfg.levels.size() <= 1) {
                wxMessageBox(L"Nelze smazat poslední zbývající úroveň! Minihra musí obsahovat alespoň 1 úroveň.", L"Upozornění", wxOK | wxICON_WARNING);
                return;
            }

            int curId = m_canvas->GetBomberSelectedLevel();
            if (!cfg.levels.count(curId)) return;

            if (wxMessageBox(wxString::Format(L"Opravdu chcete trvale odstranit Úroveň %d?\nOstatní úrovně budou automaticky přečíslovány a 'numlevels' v INI se sníží na %d.", curId, (int)cfg.levels.size() - 1),
                L"Smazat úroveň", wxYES_NO | wxICON_WARNING) != wxYES) return;

            BomberConfig before = cfg;
            cfg.levels.erase(curId);

            // Reindex remaining levels sequentially starting at 1
            std::map<int, BomberLevel> reindexed;
            int nextIdx = 1;
            for (auto& [oldId, lvlData] : cfg.levels) {
                lvlData.id = nextIdx;
                reindexed[nextIdx] = std::move(lvlData);
                nextIdx++;
            }
            cfg.levels = std::move(reindexed);
            cfg.numLevels = (int)cfg.levels.size();
            cfg.extraParams["numlevels"] = std::to_string(cfg.numLevels);

            m_canvas->SetBomberSelectedLevel(std::clamp(curId, 1, cfg.numLevels));
            m_selectedEntityIndex = -1;
            m_canvas->SetBomberSelectedInspectorItem("none");

            SetDirty(true);
            PushHistoryState("Odstranění úrovně " + std::to_string(curId), before, cfg);
            UpdateUI(true);
            if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
            m_canvas->Refresh();
            });
    }

    if (m_panel->Btn_DeleteLevel) {
        m_panel->Btn_DeleteLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
            if (!m_canvas) return;
            if (wxMessageBox(L"Opravdu chcete vymazat celou dlaždicovou mapu aktuální úrovně do '0'?", L"Smazat mapu", wxYES_NO | wxICON_WARNING) != wxYES) return;

            BomberConfig before = m_canvas->GetBomberConfig();
            auto& cfg = m_canvas->GetBomberConfigMutable();
            int curId = m_canvas->GetBomberSelectedLevel();
            if (!cfg.levels.count(curId)) return;

            auto& lvl = cfg.levels[curId];
            for (auto& [r, str] : lvl.lines) std::fill(str.begin(), str.end(), '0');
            for (auto& [r, str] : lvl.ontop) std::fill(str.begin(), str.end(), '0');

            SetDirty(true);
            PushHistoryState("Vymazání mapy úrovně " + std::to_string(curId), before, cfg);
            m_canvas->Refresh();
            });
    }

    // --- Time limit & master INI medals ---
    if (m_panel->SpnCtrl_TimeLimit) {
        m_panel->SpnCtrl_TimeLimit->Bind(wxEVT_SPINCTRL, [this](wxSpinEvent& e) {
            if (m_isUpdatingUI || !m_canvas) return;
            auto& cfg = m_canvas->GetBomberConfigMutable();
            int curId = m_canvas->GetBomberSelectedLevel();
            if (cfg.levels.count(curId)) {
                int newTime = e.GetPosition();
                if (cfg.levels[curId].time == newTime) return;
                BomberConfig before = cfg;
                cfg.levels[curId].time = newTime;
                SetDirty(true);
                PushHistoryState("Změna časového limitu", before, cfg);
            }
            });
    }

    auto applyMedalChange = [this](int medalIndex, int newVal, bool pushUndo) {
        if (m_isUpdatingUI || medalIndex < 0 || medalIndex > 2 || m_medalsAfter[medalIndex] == newVal) return;

        std::array<int, 3> oldMedals = m_medalsAfter;
        std::array<int, 3> newMedals = m_medalsAfter;
        newMedals[medalIndex] = newVal;

        m_medalsAfter = newMedals;
        m_medalsDirty = true;
        if (m_editorTitle) {
            wxString label = m_editorTitle->GetLabel();
            if (!label.EndsWith(" *")) m_editorTitle->SetLabel(label + " *");
        }

        if (pushUndo) {
            auto applyM = [this](std::array<int, 3> vals) {
                m_medalsAfter = vals;
                m_medalsDirty = true;
                if (m_editorTitle) {
                    wxString label = m_editorTitle->GetLabel();
                    if (!label.EndsWith(" *")) m_editorTitle->SetLabel(label + " *");
                }
                UpdateUI(false);
                };
            GlobalHistory::GetInstance().AddCommand(std::make_shared<MGA2EditCommand>(
                "Změna medailí (cdromek.ini)",
                [applyM, oldMedals]() { applyM(oldMedals); },
                [applyM, newMedals]() { applyM(newMedals); }
            ));
        }
        };

    if (m_panel->SpnCtrl_BronzeMedal) {
        m_panel->SpnCtrl_BronzeMedal->Bind(wxEVT_SPINCTRL, [applyMedalChange](wxSpinEvent& e) { applyMedalChange(0, e.GetPosition(), true); });
        m_panel->SpnCtrl_BronzeMedal->Bind(wxEVT_TEXT, [applyMedalChange](wxCommandEvent& e) { long v = 0; if (e.GetString().ToLong(&v)) applyMedalChange(0, (int)v, false); });
    }
    if (m_panel->SpnCtrl_SilverMedal) {
        m_panel->SpnCtrl_SilverMedal->Bind(wxEVT_SPINCTRL, [applyMedalChange](wxSpinEvent& e) { applyMedalChange(1, e.GetPosition(), true); });
        m_panel->SpnCtrl_SilverMedal->Bind(wxEVT_TEXT, [applyMedalChange](wxCommandEvent& e) { long v = 0; if (e.GetString().ToLong(&v)) applyMedalChange(1, (int)v, false); });
    }
    if (m_panel->SpnCtrl_GoldMedal) {
        m_panel->SpnCtrl_GoldMedal->Bind(wxEVT_SPINCTRL, [applyMedalChange](wxSpinEvent& e) { applyMedalChange(2, e.GetPosition(), true); });
        m_panel->SpnCtrl_GoldMedal->Bind(wxEVT_TEXT, [applyMedalChange](wxCommandEvent& e) { long v = 0; if (e.GetString().ToLong(&v)) applyMedalChange(2, (int)v, false); });
    }

    // --- Layer switcher, brush size & layer visibility ---
    if (m_panel->ChC_LayerType) {
        m_panel->ChC_LayerType->Bind(wxEVT_CHOICE, [this](wxCommandEvent& e) {
            if (m_isUpdatingUI || !m_canvas) return;
            int sel = e.GetSelection();
            if (sel == 0 || sel == 1) m_lastTileLayer = sel;
            m_canvas->SetMga2ActiveLayer(sel);

            m_selectedEntityIndex = -1;
            m_canvas->SetBomberSelectedInspectorItem("none");

            // Clamp active tile character to '1'..'9' when entering the OnTop layer
            if (sel == 1 && (m_activeTileChar < '1' || m_activeTileChar > '9') && m_activeTileChar != '0') {
                m_selectedBrowserIndex = 0;
                m_activeTileChar = '1';
            }

            if (sel == 2) {
                if (m_panel->SB_ToolsNotebook) m_panel->SB_ToolsNotebook->SetSelection(1);
            }
            else {
                if (m_panel->SB_ToolsNotebook) m_panel->SB_ToolsNotebook->SetSelection(0);
                if (m_canvas->GetMga2ToolMode() == 6) m_canvas->SetMga2ToolMode(0);
            }
            PopulateContentBrowserForLayer();
            UpdateUI(false);
            m_panel->Layout();
            if (m_toolsContainer) { m_toolsContainer->Layout(); m_toolsContainer->FitInside(); }
            m_canvas->Refresh();
            });
    }

    auto onBrushSizeChanged = [this](wxSpinEvent&) {
        if (m_isUpdatingUI || !m_canvas || !m_panel) return;
        if (m_panel->SpnCtrl_XSizeBrush && m_panel->SpnCtrl_YSizeBrush) {
            m_canvas->SetMga2BrushSize(m_panel->SpnCtrl_XSizeBrush->GetValue(), m_panel->SpnCtrl_YSizeBrush->GetValue());
        }
        };
    if (m_panel->SpnCtrl_XSizeBrush) m_panel->SpnCtrl_XSizeBrush->Bind(wxEVT_SPINCTRL, onBrushSizeChanged);
    if (m_panel->SpnCtrl_YSizeBrush) m_panel->SpnCtrl_YSizeBrush->Bind(wxEVT_SPINCTRL, onBrushSizeChanged);

    if (m_panel->ChB_MainLayer) {
        m_panel->ChB_MainLayer->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent& e) {
            if (m_isUpdatingUI || !m_canvas) return;
            bool checked = e.IsChecked();
            m_canvas->GetBomberModule().showGround = checked;
            m_canvas->SetBomberShowGround(checked);
            if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
            m_canvas->Refresh();
            });
    }
    if (m_panel->ChB_OnTopLayer) {
        m_panel->ChB_OnTopLayer->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent& e) {
            if (m_isUpdatingUI || !m_canvas) return;
            bool checked = e.IsChecked();
            m_canvas->GetBomberModule().showOntop = checked;
            m_canvas->SetBomberShowOntop(checked);
            if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
            m_canvas->Refresh();
            });
    }

    // --- Entity Inspector (0 = Player, 1 = Creatures, 2 = Keys/Locks) ---
    if (m_panel->ChC_EntitType) {
        m_panel->ChC_EntitType->Bind(wxEVT_CHOICE, [this](wxCommandEvent& e) {
            if (m_isUpdatingUI) return;
            m_selectedEntityCategory = e.GetSelection();
            m_selectedEntityIndex = -1;
            if (m_canvas) { m_canvas->SetBomberSelectedInspectorItem("none"); m_canvas->Refresh(); }
            UpdateUI(false);
            });
    }

    if (m_panel->ChC_Entit) {
        m_panel->ChC_Entit->Bind(wxEVT_CHOICE, [this](wxCommandEvent& e) {
            if (m_isUpdatingUI || !m_canvas) return;
            const auto& cfg = m_canvas->GetBomberConfig();
            int curId = m_canvas->GetBomberSelectedLevel();
            if (!cfg.levels.count(curId)) return;
            const auto& lvl = cfg.levels.at(curId);

            int sel = e.GetSelection();
            if (m_selectedEntityCategory == 0) {
                if (m_panel->ChC_Entit->GetString(0).StartsWith("---") && sel == 0) {
                    m_selectedEntityIndex = -1; m_canvas->SetBomberSelectedInspectorItem("none");
                }
                else {
                    m_selectedEntityIndex = 0; m_canvas->SetBomberSelectedInspectorItem("player");
                }
                m_canvas->Refresh();
                UpdateUI(false);
            }
            else if (m_selectedEntityCategory == 1 && !lvl.creatures.empty()) {
                if (m_panel->ChC_Entit->GetString(0).StartsWith("---")) {
                    if (sel == 0) { m_selectedEntityIndex = -1; m_canvas->SetBomberSelectedInspectorItem("none"); }
                    else { m_selectedEntityIndex = sel - 1; m_canvas->SetBomberSelectedInspectorItem("creature_" + std::to_string(m_selectedEntityIndex)); }
                }
                else {
                    m_selectedEntityIndex = sel; m_canvas->SetBomberSelectedInspectorItem("creature_" + std::to_string(m_selectedEntityIndex));
                }
                m_canvas->Refresh();
                UpdateUI(false);
            }
            });
    }

    if (m_panel->ChC_Keys) {
        m_panel->ChC_Keys->Bind(wxEVT_CHOICE, [this](wxCommandEvent& e) {
            if (m_isUpdatingUI || !m_canvas) return;
            const auto& cfg = m_canvas->GetBomberConfig();
            int curId = m_canvas->GetBomberSelectedLevel();
            if (!cfg.levels.count(curId)) return;
            const auto& lvl = cfg.levels.at(curId);

            if (m_selectedEntityCategory == 2 && !lvl.keys.empty()) {
                int sel = e.GetSelection();
                if (m_panel->ChC_Keys->GetString(0).StartsWith("---")) {
                    if (sel == 0) { m_selectedEntityIndex = -1; m_canvas->SetBomberSelectedInspectorItem("none"); }
                    else { m_selectedEntityIndex = sel - 1; m_canvas->SetBomberSelectedInspectorItem("key_" + std::to_string(m_selectedEntityIndex)); }
                }
                else {
                    m_selectedEntityIndex = sel; m_canvas->SetBomberSelectedInspectorItem("key_" + std::to_string(m_selectedEntityIndex));
                }
                m_canvas->Refresh();
                UpdateUI(false);
            }
            });
    }

    auto onEntPosChanged = [this](wxSpinEvent&) {
        if (m_isUpdatingUI || !m_canvas || !m_panel->SpnCtrl_XPos || !m_panel->SpnCtrl_YPos) return;
        auto& cfg = m_canvas->GetBomberConfigMutable();
        int curId = m_canvas->GetBomberSelectedLevel();
        if (!cfg.levels.count(curId)) return;
        auto& lvl = cfg.levels[curId];

        int nx = m_panel->SpnCtrl_XPos->GetValue(), ny = m_panel->SpnCtrl_YPos->GetValue();
        BomberConfig before = cfg;
        if (m_selectedEntityCategory == 0 && m_selectedEntityIndex == 0) {
            if (lvl.plrX == nx && lvl.plrY == ny) return;
            lvl.plrX = nx; lvl.plrY = ny;
        }
        else if (m_selectedEntityCategory == 1 && m_selectedEntityIndex >= 0 && m_selectedEntityIndex < (int)lvl.creatures.size()) {
            if (lvl.creatures[m_selectedEntityIndex].x == nx && lvl.creatures[m_selectedEntityIndex].y == ny) return;
            lvl.creatures[m_selectedEntityIndex].x = nx; lvl.creatures[m_selectedEntityIndex].y = ny;
        }
        else if (m_selectedEntityCategory == 2 && m_selectedEntityIndex >= 0 && m_selectedEntityIndex < (int)lvl.keys.size()) {
            if (lvl.keys[m_selectedEntityIndex].x == nx && lvl.keys[m_selectedEntityIndex].y == ny) return;
            lvl.keys[m_selectedEntityIndex].x = nx; lvl.keys[m_selectedEntityIndex].y = ny;
        }
        else return;

        SetDirty(true);
        PushHistoryState("Posun entity", before, cfg);
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        m_canvas->Refresh();
        };
    if (m_panel->SpnCtrl_XPos) m_panel->SpnCtrl_XPos->Bind(wxEVT_SPINCTRL, onEntPosChanged);
    if (m_panel->SpnCtrl_YPos) m_panel->SpnCtrl_YPos->Bind(wxEVT_SPINCTRL, onEntPosChanged);

    if (m_panel->ChC_PlayerOrient) {
        m_panel->ChC_PlayerOrient->Bind(wxEVT_CHOICE, [this](wxCommandEvent& e) {
            if (m_isUpdatingUI || !m_canvas) return;
            auto& cfg = m_canvas->GetBomberConfigMutable();
            int curId = m_canvas->GetBomberSelectedLevel();
            if (cfg.levels.count(curId)) {
                int newDir = e.GetSelection();
                if (cfg.levels[curId].plrDir == newDir) return;
                BomberConfig before = cfg;
                cfg.levels[curId].plrDir = newDir;
                SetDirty(true);
                PushHistoryState("Změna směru hráče", before, cfg);
                m_canvas->Refresh();
            }
            });
    }

    if (m_panel->SpnCtrl_EntitSpeed) {
        m_panel->SpnCtrl_EntitSpeed->Bind(wxEVT_SPINCTRL, [this](wxSpinEvent& e) {
            if (m_isUpdatingUI || !m_canvas) return;
            auto& cfg = m_canvas->GetBomberConfigMutable();
            int curId = m_canvas->GetBomberSelectedLevel();
            if (!cfg.levels.count(curId)) return;
            const auto& lvl = cfg.levels.at(curId);

            int targetType = -1;
            if (m_selectedEntityCategory == 0 && m_selectedEntityIndex == 0) targetType = (cfg.plrCrType > 0) ? cfg.plrCrType : 5;
            else if (m_selectedEntityCategory == 1 && m_selectedEntityIndex >= 0 && m_selectedEntityIndex < (int)lvl.creatures.size()) targetType = lvl.creatures[m_selectedEntityIndex].type;

            if (targetType != -1) {
                int newSpeed = e.GetPosition();
                if (cfg.creatSpeeds.count(targetType) && cfg.creatSpeeds[targetType] == newSpeed) return;
                BomberConfig before = cfg;
                cfg.creatSpeeds[targetType] = newSpeed;
                cfg.extraParams["creat" + std::to_string(targetType) + "_speed"] = std::to_string(newSpeed);
                SetDirty(true);
                PushHistoryState("Změna rychlosti entity", before, cfg);
                SyncPropertyGridValues();
                if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
            }
            });
    }

    if (m_panel->Btn_DeleteEntit) m_panel->Btn_DeleteEntit->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { DeleteSelectedEntity(); });

    if (m_panel->ChC_MusicFile) {
        m_panel->ChC_MusicFile->Bind(wxEVT_CHOICE, [this](wxCommandEvent& e) {
            if (m_isUpdatingUI || !m_canvas) return;
            int sel = e.GetSelection();
            std::string newMusic = (sel == 0) ? "" : m_panel->ChC_MusicFile->GetString(sel).ToStdString();
            auto& cfg = m_canvas->GetBomberConfigMutable();
            std::string curMusic = cfg.extraParams.count("music") ? cfg.extraParams.at("music") : "";
            if (curMusic == newMusic) return;

            BomberConfig before = cfg;
            if (newMusic.empty()) cfg.extraParams.erase("music");
            else cfg.extraParams["music"] = newMusic;

            SetDirty(true);
            PushHistoryState("Změna hudby minihry", before, cfg);
            SyncPropertyGridValues();
            if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
            });
    }
}

// ============================================================================
// Content Browser Synchronization & Placement Validation
// ============================================================================

void MiniGameAssembly2Editor::SyncContentBrowserSelection() {
    if (!m_contentBrowser || !m_canvas || m_isSyncingBrowser) return;
    m_isSyncingBrowser = true;

    int layer = m_canvas->GetMga2ActiveLayer();
    long targetIdx = -1;

    if (layer == 0 || layer == 1) {
        if (m_activeTileChar >= '1') targetIdx = m_activeTileChar - '1';
    }
    else if (layer == 2) {
        const auto& cfg = m_canvas->GetBomberConfig();
        int curId = m_canvas->GetBomberSelectedLevel();
        if (cfg.levels.count(curId)) {
            const auto& lvl = cfg.levels.at(curId);
            if (m_selectedEntityCategory == 0) {
                if (m_selectedEntityIndex == 0 || m_canvas->GetMga2ToolMode() == 6) targetIdx = 0;
            }
            else if (m_selectedEntityCategory == 1) {
                int cType = (m_selectedEntityIndex >= 0 && m_selectedEntityIndex < (int)lvl.creatures.size()) ? lvl.creatures[m_selectedEntityIndex].type : m_spawnCreatureType;
                if ((m_selectedEntityIndex >= 0 || m_canvas->GetMga2ToolMode() == 6) && cType >= 6 && cType <= 11) targetIdx = cType - 5;
            }
            else if (m_selectedEntityCategory == 2) {
                int kType = (m_selectedEntityIndex >= 0 && m_selectedEntityIndex < (int)lvl.keys.size()) ? lvl.keys[m_selectedEntityIndex].type : m_spawnKeyType;
                if ((m_selectedEntityIndex >= 0 || m_canvas->GetMga2ToolMode() == 6) && kType >= 0 && kType <= 5) targetIdx = 7 + kType;
            }
        }
    }

    int count = m_contentBrowser->GetItemCount();
    for (int i = 0; i < count; ++i) {
        bool select = (i == targetIdx);
        int curState = m_contentBrowser->GetItemState(i, wxLIST_STATE_SELECTED);
        if (select && !curState) {
            m_ignoreBrowserEventCount++;
            m_contentBrowser->SetItemState(i, wxLIST_STATE_SELECTED | wxLIST_STATE_FOCUSED, wxLIST_STATE_SELECTED | wxLIST_STATE_FOCUSED);
            m_contentBrowser->EnsureVisible(i);
        }
        else if (!select && curState) {
            m_contentBrowser->SetItemState(i, 0, wxLIST_STATE_SELECTED | wxLIST_STATE_FOCUSED);
        }
    }

    m_isSyncingBrowser = false;
}

void MiniGameAssembly2Editor::OnContentBrowserItemSelected(long itemIndex) {
    if (!m_isActive || itemIndex < 0 || !m_canvas) return;
    if (m_isSyncingBrowser || m_ignoreBrowserEventCount > 0) {
        if (m_ignoreBrowserEventCount > 0) m_ignoreBrowserEventCount--;
        return;
    }

    int layer = m_canvas->GetMga2ActiveLayer();

    if (layer == 2) {
        if (itemIndex == 0) {
            m_selectedEntityCategory = 0; m_selectedEntityIndex = -1;
            m_canvas->SetBomberSelectedInspectorItem("none");
        }
        else if (itemIndex >= 1 && itemIndex <= 6) {
            m_selectedEntityCategory = 1; m_selectedEntityIndex = -1;
            m_spawnCreatureType = 5 + (int)itemIndex;
            m_canvas->SetBomberSelectedInspectorItem("none");
        }
        else if (itemIndex >= 7 && itemIndex <= 12) {
            m_selectedEntityCategory = 2; m_selectedEntityIndex = -1;
            m_spawnKeyType = (int)itemIndex - 7;
            m_canvas->SetBomberSelectedInspectorItem("none");
        }
        SetToolMode(6);
        UpdateUI(false);
        return;
    }

    m_selectedBrowserIndex = (int)itemIndex;
    m_activeTileChar = (char)('1' + m_selectedBrowserIndex);
    if (m_canvas->GetMga2ToolMode() == 0 || m_canvas->GetMga2ToolMode() == 6) m_canvas->SetMga2ToolMode(1);
    UpdateUI(false);
}

// Returns true if cell (gx, gy) is a walkable floor frame (0..29, 33..39, or 51).
bool MiniGameAssembly2Editor::IsGroundTileOnly(const BomberLevel& lvl, int gx, int gy) const {
    if (gx < 0 || gy < 0 || gx >= 100 || gy >= 80) return false;
    auto it = lvl.lines.find(gy);
    if (it == lvl.lines.end() || gx >= (int)it->second.size()) return false;
    int frameIdx = it->second[gx] - '1';
    return (frameIdx >= 0 && frameIdx <= 29) || (frameIdx >= 33 && frameIdx <= 39) || (frameIdx == 51);
}

// OnTop objects require walkable ground with no player, creature, or key/lock standing on the cell.
bool MiniGameAssembly2Editor::IsValidCellForOntop(const BomberLevel& lvl, int gx, int gy) const {
    if (!IsGroundTileOnly(lvl, gx, gy)) return false;

    if (m_canvas) {
        const auto& cfg = m_canvas->GetBomberConfig();
        int tileW = (cfg.wallXSz > 0) ? cfg.wallXSz : 40;
        int tileH = (cfg.wallYSz > 0) ? cfg.wallYSz : 40;

        if ((lvl.plrX > 0 || lvl.plrY > 0) && (lvl.plrX / tileW) == gx && (lvl.plrY / tileH) == gy) return false;
        for (const auto& cr : lvl.creatures) if ((cr.x / tileW) == gx && (cr.y / tileH) == gy) return false;
        for (const auto& k : lvl.keys) if ((k.x / tileW) == gx && (k.y / tileH) == gy) return false;
    }
    return true;
}

// Entities require walkable ground with no OnTop object occupying the cell.
bool MiniGameAssembly2Editor::IsValidCellForEntity(const BomberLevel& lvl, int gx, int gy) const {
    if (!IsGroundTileOnly(lvl, gx, gy)) return false;

    auto itOntop = lvl.ontop.find(gy);
    if (itOntop != lvl.ontop.end() && gx >= 0 && gx < (int)itOntop->second.size()) {
        char oc = itOntop->second[gx];
        if (oc != '0' && oc != ' ') return false;
    }
    return true;
}

// ============================================================================
// Grid Painting, Flood Fill & Canvas Mouse-Up
// ============================================================================

void MiniGameAssembly2Editor::ApplyTileAt(BomberLevel& lvl, int gx, int gy, char tileChar, int layer) {
    int brushW = m_panel ? std::max(1, m_panel->SpnCtrl_XSizeBrush->GetValue()) : 1;
    int brushH = m_panel ? std::max(1, m_panel->SpnCtrl_YSizeBrush->GetValue()) : 1;

    auto& targetMap = (layer == 1) ? lvl.ontop : lvl.lines;

    for (int dy = 0; dy < brushH; ++dy) {
        for (int dx = 0; dx < brushW; ++dx) {
            int tx = gx + dx, ty = gy + dy;
            if (tx < 0 || ty < 0 || tx >= 100 || ty >= 80) continue;
            if (layer == 1 && tileChar != '0' && !IsValidCellForOntop(lvl, tx, ty)) continue;

            if (!targetMap.count(ty)) targetMap[ty] = std::string(100, '0');
            if ((int)targetMap[ty].size() <= tx) targetMap[ty].resize(100, '0');
            targetMap[ty][tx] = tileChar;
        }
    }
}

void MiniGameAssembly2Editor::FloodFillLayer(BomberLevel& lvl, int startX, int startY, char replacementChar, int layer) {
    if (startX < 0 || startY < 0 || startX >= 100 || startY >= 80) return;
    auto& targetMap = (layer == 1) ? lvl.ontop : lvl.lines;
    if (!targetMap.count(startY) || startX >= (int)targetMap[startY].size()) return;

    char targetChar = targetMap[startY][startX];
    if (targetChar == replacementChar) return;

    std::queue<std::pair<int, int>> q;
    q.push({ startX, startY });

    while (!q.empty()) {
        auto [x, y] = q.front(); q.pop();
        if (x < 0 || y < 0 || x >= 100 || y >= 80) continue;
        if (!targetMap.count(y)) targetMap[y] = std::string(100, '0');
        if (targetMap[y][x] != targetChar) continue;
        if (layer == 1 && replacementChar != '0' && !IsValidCellForOntop(lvl, x, y)) continue;

        targetMap[y][x] = replacementChar;
        q.push({ x + 1, y }); q.push({ x - 1, y });
        q.push({ x, y + 1 }); q.push({ x, y - 1 });
    }
}

void MiniGameAssembly2Editor::OnCanvasMouseUp(int gridX, int gridY, float worldX, float worldY) {
    (void)worldX; (void)worldY;
    bool wasDraggingEntity = m_isDraggingEntity;
    m_isDraggingEntity = false;

    if (!m_isActive || !m_canvas || !m_hasStrokeSnapshot) return;
    auto& cfg = m_canvas->GetBomberConfigMutable();
    int curId = m_canvas->GetBomberSelectedLevel();
    if (!cfg.levels.count(curId)) { m_hasStrokeSnapshot = false; m_strokeChanged = false; return; }
    auto& lvl = cfg.levels[curId];

    int tool = m_canvas->GetMga2ToolMode();
    int layer = m_canvas->GetMga2ActiveLayer();

    // Finalize rectangle fill on Layer 0 or Layer 1
    if (tool == 4 && layer < 2 && m_rectStartCell.x >= 0) {
        int x1 = std::min(m_rectStartCell.x, gridX), y1 = std::min(m_rectStartCell.y, gridY);
        int x2 = std::max(m_rectStartCell.x, gridX), y2 = std::max(m_rectStartCell.y, gridY);
        auto& targetMap = (layer == 1) ? lvl.ontop : lvl.lines;

        for (int y = y1; y <= y2; ++y) {
            for (int x = x1; x <= x2; ++x) {
                if (x >= 0 && y >= 0 && x < 100 && y < 80) {
                    if (layer == 1 && m_activeTileChar != '0' && !IsValidCellForOntop(lvl, x, y)) continue;
                    if (!targetMap.count(y)) targetMap[y] = std::string(100, '0');
                    targetMap[y][x] = m_activeTileChar;
                    SetDirty(true);
                    m_strokeChanged = true;
                }
            }
        }
    }

    if ((tool == 0 || tool == 6) && wasDraggingEntity) UpdateUI(false);

    if (m_strokeChanged) {
        std::string toolNames[] = { "Posun entity (Výběr)", "Malování dlaždic", "Mazání", "Výplň oblasti", "Obdélníková výplň", "Kapátko", "Posun / Vložení entity" };
        std::string desc = (tool >= 0 && tool <= 6) ? toolNames[tool] : "Úprava mapy";
        PushHistoryState(desc, m_strokeSnapshot, cfg);
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
    }

    m_hasStrokeSnapshot = false;
    m_strokeChanged = false;
}

// ============================================================================
// Embedded PropertyGrid ([general] INI Parameters)
// ============================================================================

void MiniGameAssembly2Editor::SyncPropertyGridValues() {
    if (!m_panel || !m_panel->PG_FilesAndPropertios || !m_canvas) return;
    bool prevUpdating = m_isUpdatingUI;
    m_isUpdatingUI = true;

    wxPropertyGrid* pg = m_panel->PG_FilesAndPropertios;
    const auto& cfg = m_canvas->GetBomberConfig();

    if (wxPGProperty* p = pg->GetProperty("ini_numlevels")) p->SetValue(cfg.numLevels);
    if (wxPGProperty* p = pg->GetProperty("ini_startlevel")) p->SetValue(cfg.startLevel);
    if (wxPGProperty* p = pg->GetProperty("ini_music")) {
        std::string m = cfg.extraParams.count("music") ? cfg.extraParams.at("music") : "";
        p->SetValue(wxString(m));
    }
    for (int t : {5, 6, 7, 8, 9, 10, 11}) {
        if (wxPGProperty* p = pg->GetProperty(wxString::Format("ini_creat%d_speed", t))) {
            if (cfg.creatSpeeds.count(t)) p->SetValue(cfg.creatSpeeds.at(t));
        }
    }
    pg->Refresh();
    m_isUpdatingUI = prevUpdating;
}

void MiniGameAssembly2Editor::PopulatePropertyGrid() {
    if (!m_panel || !m_panel->PG_FilesAndPropertios || !m_canvas) return;
    bool prevUpdating = m_isUpdatingUI;
    m_isUpdatingUI = true;

    wxPropertyGrid* pg = m_panel->PG_FilesAndPropertios;

    // Preserve category expand/collapse state across rebuilds
    if (pg->GetRoot()) {
        for (wxPropertyGridIterator it = pg->GetIterator(wxPG_ITERATE_ALL); !it.AtEnd(); ++it) {
            if ((*it)->IsCategory()) m_pgExpandStates[(*it)->GetName()] = (*it)->IsExpanded();
        }
    }

    pg->Freeze();
    pg->Clear();

    const auto& cfg = m_canvas->GetBomberConfig();

    auto joinVec = [](const std::vector<int>& v) -> wxString {
        wxString s;
        for (size_t i = 0; i < v.size(); ++i) { s += wxString::Format("%d", v[i]); if (i + 1 < v.size()) s += ","; }
        return s;
        };
    auto getExtraStr = [&](const std::string& key, const std::string& defVal = "") -> wxString {
        auto it = cfg.extraParams.find(key);
        return (it != cfg.extraParams.end()) ? wxString(it->second) : wxString(defVal);
        };
    auto getExtraInt = [&](const std::string& key, int defVal = 0) -> int {
        auto it = cfg.extraParams.find(key);
        if (it != cfg.extraParams.end()) { try { return std::stoi(it->second); } catch (...) {} }
        return defVal;
        };
    auto getSpeedVal = [&](int type, int defVal) -> int {
        return cfg.creatSpeeds.count(type) ? cfg.creatSpeeds.at(type) : getExtraInt("creat" + std::to_string(type) + "_speed", defVal);
        };
    auto addInt = [&](wxPGProperty* parent, const wxString& label, const wxString& name, int val, const wxString& help) {
        wxPGProperty* p = pg->AppendIn(parent, new wxIntProperty(label, name, val));
        pg->SetPropertyHelpString(p, help);
        return p;
        };
    auto addStr = [&](wxPGProperty* parent, const wxString& label, const wxString& name, const wxString& val, const wxString& help) {
        wxPGProperty* p = pg->AppendIn(parent, new wxStringProperty(label, name, val));
        pg->SetPropertyHelpString(p, help);
        return p;
        };

    wxPGProperty* catRoot = pg->Append(new wxPropertyCategory(L"Konfigurace INI ([general])", "cat_mga2_root"));
    pg->SetPropertyHelpString(catRoot, L"Kompletní nastavení minihry ze sekce [general] v INI souboru. Všechny hodnoty lze přímo upravovat.");

    wxPGProperty* catBasic = pg->AppendIn(catRoot, new wxPropertyCategory(L"Základní", "cat_mga2_basic"));
    addInt(catBasic, "numlevels", "ini_numlevels", cfg.numLevels, L"Celkový počet úrovní definovaných v INI souboru.");
    addInt(catBasic, "startlevel", "ini_startlevel", cfg.startLevel, L"Výchozí startovní úroveň při spuštění minihry (0 nebo 1).");
    addInt(catBasic, "fallenable", "ini_fallenable", getExtraInt("fallenable", 0), L"Povolení gravitace / padání objektů (0 = vypnuto pro pohled shora, 1 = zapnuto).");
    addInt(catBasic, "cursorenable", "ini_cursorenable", getExtraInt("cursorenable", 2), L"Režim zobrazení kurzoru myši ve hře (2 = výchozí chování).");

    wxPGProperty* catGfxFiles = pg->AppendIn(catRoot, new wxPropertyCategory(L"GFX soubory", "cat_mga2_gfxfiles"));
    addStr(catGfxFiles, "backgfx", "ini_backgfx", getExtraStr("backgfx", ""), L"Cesta k souboru pozadí (.gfx), pokud minihra používá statické/dlážděné pozadí.");
    addInt(catGfxFiles, "back_ds", "ini_back_ds", getExtraInt("back_ds", 0), L"Index snímku / režim vykreslení pozadí (back_ds).");
    addStr(catGfxFiles, "maingfx", "ini_maingfx", cfg.mainGfx, L"Hlavní grafický soubor dlaždic podlahy, zdí a východu (např. blud\\blud3.gfx).");
    addStr(catGfxFiles, "ontopgfx", "ini_ontopgfx", cfg.ontopGfx, L"Grafický soubor objektů na druhé vrstvě - stromy, bomby, bonusy, generátory (např. blud\\blud3_ontop.gfx).");
    addStr(catGfxFiles, "firegfx", "ini_firegfx", cfg.fireGfx, L"Grafický soubor výbuchů bomb a plamenů (např. blud\\blud3_game.gfx).");
    addStr(catGfxFiles, "keygfx", "ini_keygfx", cfg.keyGfx, L"Grafický soubor klíčů a zámků (např. blud\\blud3_keys.gfx).");

    wxPGProperty* catEncoding = pg->AppendIn(catRoot, new wxPropertyCategory(L"Zakódování", "cat_mga2_encoding"));
    addInt(catEncoding, "assemblytype", "ini_assemblytype", getExtraInt("assemblytype", 2), L"Interní typ herního modulu v enginu CPal2D (2 = BomberGirl / Assembly 2).");
    addInt(catEncoding, "PLRCRTYPE", "ini_plrcrtype", cfg.plrCrType, L"ID typu entity představující hráče v souboru potvory3.gfx (5 = Hráč / BomberGirl).");

    wxPGProperty* catGfxCfg = pg->AppendIn(catRoot, new wxPropertyCategory(L"GFX Nastavení", "cat_mga2_gfxcfg"));
    addInt(catGfxCfg, "GFXIN0", "ini_gfxin0", getExtraInt("gfxin0", 0), L"Počáteční snímek (frame) průchozí podlahy v maingfx.");
    addInt(catGfxCfg, "GFXINS", "ini_gfxins", getExtraInt("gfxins", 33), L"Počet snímků průchozí podlahy v maingfx.");
    addInt(catGfxCfg, "GFXWALL0", "ini_gfxwall0", getExtraInt("gfxwall0", 33), L"Počáteční snímek pevných neprůchozích zdí v maingfx.");
    addInt(catGfxCfg, "GFXWALLS", "ini_gfxwalls", getExtraInt("gfxwalls", 19), L"Počet snímků pevných zdí v maingfx.");
    addInt(catGfxCfg, "GFXFLOAT0", "ini_gfxfloat0", getExtraInt("gfxfloat0", -1), L"Počáteční snímek plovoucích dlaždic (-1 = nepoužito).");
    addInt(catGfxCfg, "GFXFLOATS", "ini_gfxfloats", getExtraInt("gfxfloats", 0), L"Počet snímků plovoucích dlaždic.");
    addInt(catGfxCfg, "GFXEXIT0", "ini_gfxexit0", cfg.gfxExit0, L"Počáteční snímek otevřeného východu z úrovně (52).");
    addInt(catGfxCfg, "GFXEXITS", "ini_gfxexits", getExtraInt("gfxexits", 6), L"Počet snímků animace otevřeného východu.");
    addInt(catGfxCfg, "GFXEXITGATE0", "ini_gfxexitgate0", getExtraInt("gfxexitgate0", 58), L"Počáteční snímek zavřené brány východu (58).");
    addInt(catGfxCfg, "GFXEXITGATES", "ini_gfxexitgates", getExtraInt("gfxexitgates", 6), L"Počet snímků brány východu.");
    addInt(catGfxCfg, "GFXKEY0", "ini_gfxkey0", getExtraInt("gfxkey0", 0), L"Počáteční snímek klíčů v keygfx.");
    addInt(catGfxCfg, "GFXKEYS", "ini_gfxkeys", getExtraInt("gfxkeys", 3), L"Počet barevných variant klíčů (3 = červený, fialový, žlutý).");
    addInt(catGfxCfg, "GFXLOCK0", "ini_gfxlock0", getExtraInt("gfxlock0", 3), L"Počáteční snímek zámků v keygfx.");
    addInt(catGfxCfg, "GFXLOCKS", "ini_gfxlocks", getExtraInt("gfxlocks", 3), L"Počet barevných variant zámků (3).");

    wxPGProperty* catOntopCfg = pg->AppendIn(catRoot, new wxPropertyCategory(L"OnTop GFX nastavení", "cat_mga2_ontopcfg"));
    addStr(catOntopCfg, "GFXONTOP0", "ini_gfxontop0", joinVec(cfg.ontopMap), L"Počáteční snímky v ontopgfx pro znaky '1' až '9' (Strom, Electron, Bomba, Bonusy...).");
    addStr(catOntopCfg, "GFXONTOPS", "ini_gfxontops", getExtraStr("gfxontops", "1, 6,11, 1, 6, 1, 1, 1, 1"), L"Počty animačních snímků pro jednotlivé OnTop objekty.");
    addStr(catOntopCfg, "ONTOPLOOP", "ini_ontoploop", getExtraStr("ontoploop", "-1,-1, 1,-1, 4,-1,-1,-1,-1"), L"Smyčkování animací OnTop objektů (-1 = bez smyčky, jinak cílový index).");
    addStr(catOntopCfg, "ONTOPWALK", "ini_ontopwalk", joinVec(cfg.ontopWalk), L"Průchodnost OnTop objektů (0 = překážka, 1 = hráč/potvora může projít).");
    addStr(catOntopCfg, "ONTOPFX", "ini_ontopfx", joinVec(cfg.ontopFx), L"Herní logika/efekt OnTop objektů (1=Strom, 2=Electron, 3=Bomba, 4..7=Bonusy, 8..9=Zničené stavy).");

    wxPGProperty* catWalls = pg->AppendIn(catRoot, new wxPropertyCategory(L"Zdi (Velikost pole)", "cat_mga2_walls"));
    addInt(catWalls, "WALLXSZ", "ini_wallxsz", cfg.wallXSz, L"Šířka jedné buňky mřížky v pixelech (standardně 40 px).");
    addInt(catWalls, "WALLYSZ", "ini_wallysz", cfg.wallYSz, L"Výška jedné buňky mřížky v pixelech (standardně 40 px).");

    wxPGProperty* catExit = pg->AppendIn(catRoot, new wxPropertyCategory(L"Konec (Podmínka výhry)", "cat_mga2_exit"));
    addInt(catExit, "EXITTYPE", "ini_exittype", getExtraInt("exittype", 0), L"Podmínka otevření východu (0 = po zničení všech Electronů / cílových objektů).");

    wxPGProperty* catSounds = pg->AppendIn(catRoot, new wxPropertyCategory(L"Zvuky úrovně", "cat_mga2_sounds"));
    addStr(catSounds, "music", "ini_music", getExtraStr("music", ""), L"Hudba na pozadí minihry (cesta k .wav/.ogg v speech.res). Synchronizováno s roletkou Hudba nahoře.");
    addStr(catSounds, "cps_gate_open", "ini_cps_gate_open", getExtraStr("cps_gate_open", "sounds\\bomber\\dvere.wav"), L"Zvuk otevření výchozí brány po splnění úkolu.");
    addStr(catSounds, "cps_kill", "ini_cps_kill", getExtraStr("cps_kill", "sounds\\laser\\koneccas.wav"), L"Zvuk při vypršení časového limitu úrovně.");
    addStr(catSounds, "cps_ontop_bombdrop", "ini_cps_ontop_bombdrop", getExtraStr("cps_ontop_bombdrop", "sounds\\bomber\\Bmdrop.wav"), L"Zvuk položení bomby.");
    addStr(catSounds, "cps_ontop_bombexplo1", "ini_cps_ontop_bombexplo1", getExtraStr("cps_ontop_bombexplo1", "sounds\\bomber\\Bombsmall.wav"), L"Zvuk malého výbuchu bomby.");
    addStr(catSounds, "cps_ontop_bombexplo2", "ini_cps_ontop_bombexplo2", getExtraStr("cps_ontop_bombexplo2", "sounds\\bomber\\Bomb_mid.wav"), L"Zvuk středního výbuchu bomby.");
    addStr(catSounds, "cps_ontop_bombexplo3", "ini_cps_ontop_bombexplo3", getExtraStr("cps_ontop_bombexplo3", "sounds\\bomber\\Bomb_big.wav"), L"Zvuk velkého výbuchu bomby.");
    addStr(catSounds, "cps_ontop_bonus1", "ini_cps_ontop_bonus1", getExtraStr("cps_ontop_bonus1", "sounds\\bomber\\bonus.wav"), L"Zvuk sebrání bonusu 1 (Plamen+).");
    addStr(catSounds, "cps_ontop_bonus2", "ini_cps_ontop_bonus2", getExtraStr("cps_ontop_bonus2", "sounds\\bomber\\bonus2.wav"), L"Zvuk sebrání bonusu 2 (Bomba+).");
    addStr(catSounds, "cps_ontop_bonus3", "ini_cps_ontop_bonus3", getExtraStr("cps_ontop_bonus3", "sounds\\bomber\\bonus3.wav"), L"Zvuk sebrání bonusu 3 (Rychlost+).");
    addStr(catSounds, "cps_ontop_bush", "ini_cps_ontop_bush", getExtraStr("cps_ontop_bush", "sounds\\bomber\\ker.wav"), L"Zvuk spálení stromu / keře výbuchem.");
    addStr(catSounds, "cps_ontop_degener", "ini_cps_ontop_degener", getExtraStr("cps_ontop_degener", "sounds\\bomber\\gener.wav"), L"Zvuk zničení generátoru (Electronu).");
    addStr(catSounds, "cps_winlevel", "ini_cps_winlevel", getExtraStr("cps_winlevel", "sounds\\bomber\\konec.wav"), L"Zvuk úspěšného dokončení úrovně.");

    wxPGProperty* catCreatProps = pg->AppendIn(catRoot, new wxPropertyCategory(L"Vlastnosti potvor", "cat_mga2_creats"));
    addStr(catCreatProps, "creat10_cps_kill", "ini_creat10_cps_kill", getExtraStr("creat10_cps_kill", "sounds\\bomber\\golemdeath2.wav"), L"Zvuk smrti: Golem 2 (creat10).");
    addInt(catCreatProps, "creat10_speed", "ini_creat10_speed", getSpeedVal(10, 25), L"Rychlost pohybu: Golem 2 (creat10).");
    addStr(catCreatProps, "creat11_cps_kill", "ini_creat11_cps_kill", getExtraStr("creat11_cps_kill", "sounds\\bomber\\kouledeath.wav"), L"Zvuk smrti: Koule (creat11).");
    addInt(catCreatProps, "creat11_speed", "ini_creat11_speed", getSpeedVal(11, 7), L"Rychlost pohybu: Koule (creat11).");
    addStr(catCreatProps, "creat5_cps_kill", "ini_creat5_cps_kill", getExtraStr("creat5_cps_kill", "sounds\\bomber\\girldeath.wav"), L"Zvuk smrti: Hráč / BomberGirl (creat5).");
    addInt(catCreatProps, "creat5_speed", "ini_creat5_speed", getSpeedVal(5, 10), L"Rychlost pohybu: Hráč / BomberGirl (creat5).");
    addStr(catCreatProps, "creat6_cps_kill", "ini_creat6_cps_kill", getExtraStr("creat6_cps_kill", "sounds\\bomber\\creatdeath.wav"), L"Zvuk smrti: Robot (creat6).");
    addInt(catCreatProps, "creat6_speed", "ini_creat6_speed", getSpeedVal(6, 20), L"Rychlost pohybu: Robot (creat6).");
    addStr(catCreatProps, "creat7_cps_kill", "ini_creat7_cps_kill", getExtraStr("creat7_cps_kill", "sounds\\bomber\\letavecdeath.wav"), L"Zvuk smrti: Letavec (creat7).");
    addInt(catCreatProps, "creat7_speed", "ini_creat7_speed", getSpeedVal(7, 10), L"Rychlost pohybu: Letavec (creat7).");
    addStr(catCreatProps, "creat8_cps_kill", "ini_creat8_cps_kill", getExtraStr("creat8_cps_kill", "sounds\\bomber\\pruzinkadeath.wav"), L"Zvuk smrti: Pero / Pružinka (creat8).");
    addInt(catCreatProps, "creat8_speed", "ini_creat8_speed", getSpeedVal(8, 15), L"Rychlost pohybu: Pero / Pružinka (creat8).");
    addStr(catCreatProps, "creat9_cps_kill", "ini_creat9_cps_kill", getExtraStr("creat9_cps_kill", "sounds\\bomber\\golemdeath.wav"), L"Zvuk smrti: Golem 1 (creat9).");
    addInt(catCreatProps, "creat9_speed", "ini_creat9_speed", getSpeedVal(9, 25), L"Rychlost pohybu: Golem 1 (creat9).");

    wxPGProperty* catOther = pg->AppendIn(catRoot, new wxPropertyCategory(L"Ostatní", "cat_mga2_other"));
    addInt(catOther, "dtptype", "ini_dtptype", getExtraInt("dtptype", 1), L"Typ interního datového zpracování / desktop chování enginu (dtptype=1).");

    // Append any unrecognized keys from [general] under "Ostatní"
    const std::vector<std::string> knownKeys = {
        "numlevels", "startlevel", "fallenable", "cursorenable", "backgfx", "back_ds",
        "maingfx", "ontopgfx", "firegfx", "keygfx", "assemblytype", "plrcrtype",
        "gfxin0", "gfxins", "gfxwall0", "gfxwalls", "gfxfloat0", "gfxfloats",
        "gfxexit0", "gfxexits", "gfxexitgate0", "gfxexitgates", "gfxkey0", "gfxkeys",
        "gfxlock0", "gfxlocks", "gfxontop0", "gfxontops", "ontoploop", "ontopwalk",
        "ontopfx", "wallxsz", "wallysz", "exittype", "music",
        "cps_gate_open", "cps_kill", "cps_ontop_bombdrop", "cps_ontop_bombexplo1",
        "cps_ontop_bombexplo2", "cps_ontop_bombexplo3", "cps_ontop_bonus1",
        "cps_ontop_bonus2", "cps_ontop_bonus3", "cps_ontop_bush", "cps_ontop_degener",
        "cps_winlevel", "creat10_cps_kill", "creat10_speed", "creat11_cps_kill",
        "creat11_speed", "creat5_cps_kill", "creat5_speed", "creat6_cps_kill",
        "creat6_speed", "creat7_cps_kill", "creat7_speed", "creat8_cps_kill",
        "creat8_speed", "creat9_cps_kill", "creat9_speed", "dtptype"
    };

    for (const auto& [k, v] : cfg.extraParams) {
        if (std::find(knownKeys.begin(), knownKeys.end(), k) == knownKeys.end()) {
            addStr(catOther, k, "ini_" + k, v, L"Další parametr ze sekce [general] v INI souboru.");
        }
    }

    for (wxPropertyGridIterator it = pg->GetIterator(wxPG_ITERATE_ALL); !it.AtEnd(); ++it) {
        wxPGProperty* p = *it;
        if (p->IsCategory()) {
            auto st = m_pgExpandStates.find(p->GetName());
            if (st != m_pgExpandStates.end()) {
                if (st->second) pg->Expand(p); else pg->Collapse(p);
            }
            else {
                if (p->GetName() == "cat_mga2_root") pg->Expand(p); else pg->Collapse(p);
            }
        }
    }

    pg->Thaw();
    m_isUpdatingUI = prevUpdating;
}

void MiniGameAssembly2Editor::OnPropertyGridChanged(wxPropertyGridEvent& e) {
    if (m_isUpdatingUI || !m_canvas) return;
    wxPGProperty* prop = e.GetProperty();
    if (!prop) return;

    wxString name = prop->GetName();
    if (!name.StartsWith("ini_")) return;

    std::string key = name.Mid(4).ToStdString();
    std::transform(key.begin(), key.end(), key.begin(), ::tolower);
    std::string valStr = prop->GetValueAsString().ToStdString();

    BomberConfig before = m_canvas->GetBomberConfig();
    auto& cfg = m_canvas->GetBomberConfigMutable();

    auto parseCSV = [](const std::string& str, std::vector<int>& outVec) {
        outVec.clear();
        std::stringstream ss(str);
        std::string item;
        while (std::getline(ss, item, ',')) {
            try {
                size_t s = item.find_first_not_of(" \t"), e = item.find_last_not_of(" \t");
                if (s != std::string::npos) outVec.push_back(std::stoi(item.substr(s, e - s + 1)));
                else outVec.push_back(0);
            }
            catch (...) { outVec.push_back(0); }
        }
        };

    try {
        if (key == "numlevels") { cfg.numLevels = prop->GetValue().GetInteger(); cfg.extraParams[key] = std::to_string(cfg.numLevels); }
        else if (key == "startlevel") { cfg.startLevel = prop->GetValue().GetInteger(); cfg.extraParams[key] = std::to_string(cfg.startLevel); }
        else if (key == "maingfx") { cfg.mainGfx = valStr; cfg.extraParams[key] = valStr; }
        else if (key == "ontopgfx") { cfg.ontopGfx = valStr; cfg.extraParams[key] = valStr; }
        else if (key == "firegfx") { cfg.fireGfx = valStr; cfg.extraParams[key] = valStr; }
        else if (key == "keygfx") { cfg.keyGfx = valStr; cfg.extraParams[key] = valStr; }
        else if (key == "plrcrtype") { cfg.plrCrType = prop->GetValue().GetInteger(); cfg.extraParams[key] = std::to_string(cfg.plrCrType); }
        else if (key == "gfxexit0") { cfg.gfxExit0 = prop->GetValue().GetInteger(); cfg.extraParams[key] = std::to_string(cfg.gfxExit0); }
        else if (key == "wallxsz") { cfg.wallXSz = std::max(1, (int)prop->GetValue().GetInteger()); cfg.extraParams[key] = std::to_string(cfg.wallXSz); }
        else if (key == "wallysz") { cfg.wallYSz = std::max(1, (int)prop->GetValue().GetInteger()); cfg.extraParams[key] = std::to_string(cfg.wallYSz); }
        else if (key == "gfxontop0") { parseCSV(valStr, cfg.ontopMap); }
        else if (key == "ontopwalk") { parseCSV(valStr, cfg.ontopWalk); }
        else if (key == "ontopfx") { parseCSV(valStr, cfg.ontopFx); }
        else if (key == "music") {
            if (valStr.empty()) cfg.extraParams.erase("music");
            else cfg.extraParams["music"] = valStr;
        }
        else if (key.find("creat") == 0 && key.find("_speed") != std::string::npos) {
            int cId = std::stoi(key.substr(5, key.find('_') - 5));
            int spd = prop->GetValue().GetInteger();
            cfg.creatSpeeds[cId] = spd;
            cfg.extraParams[key] = std::to_string(spd);
        }
        else {
            cfg.extraParams[key] = valStr;
        }
    }
    catch (...) {}

    SetDirty(true);
    PushHistoryState("Úprava INI parametru: " + key, before, cfg);
    UpdateUI(false);
    if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
    m_canvas->Refresh();
}

// ============================================================================
// UI Synchronization & Content Browser Population
// ============================================================================

void MiniGameAssembly2Editor::UpdateUI(bool rebuildPG) {
    if (!m_panel || !m_canvas) return;
    bool prevUpdating = m_isUpdatingUI;
    m_isUpdatingUI = true;

    const auto& cfg = m_canvas->GetBomberConfig();
    const auto& bmod = m_canvas->GetBomberModule();
    const auto& variants = m_canvas->GetMazeVariants();
    int selVar = m_canvas->GetSelectedMazeIndex();
    std::string varName = (selVar > 0 && selVar < (int)variants.size()) ? variants[selVar].name : "blud3";

    if (m_panel->Txt_ActiveFileTitle) m_panel->Txt_ActiveFileTitle->SetLabel(wxString::Format(L"Aktivní soubor: %s.ini (BomberGirl)", varName));
    if (m_panel->ChB_MainLayer) m_panel->ChB_MainLayer->SetValue(bmod.showGround);
    if (m_panel->ChB_OnTopLayer) m_panel->ChB_OnTopLayer->SetValue(bmod.showOntop);

    if (m_panel->SpnCtrl_BronzeMedal) m_panel->SpnCtrl_BronzeMedal->SetValue(m_medalsAfter[0]);
    if (m_panel->SpnCtrl_SilverMedal) m_panel->SpnCtrl_SilverMedal->SetValue(m_medalsAfter[1]);
    if (m_panel->SpnCtrl_GoldMedal) m_panel->SpnCtrl_GoldMedal->SetValue(m_medalsAfter[2]);

    if (m_panel->ChC_EntitType) m_panel->ChC_EntitType->SetSelection(std::clamp(m_selectedEntityCategory, 0, 2));

    if (m_panel->Txt_OnTopTitle) {
        if (m_activeTileChar == '0') m_panel->Txt_OnTopTitle->SetLabel(L"Aktivní: Prázdno / Díra (0)");
        else if (m_activeTileChar == (char)('1' + 52) || m_activeTileChar == 'e') m_panel->Txt_OnTopTitle->SetLabel(L"Aktivní: Východ z Levelu (3x2)");
        else if (m_activeTileChar == '~') m_panel->Txt_OnTopTitle->SetLabel(L"Aktivní: Interakční bod (~)");
        else {
            int rawId = m_activeTileChar - '1';
            if (m_canvas->GetMga2ActiveLayer() == 1 && rawId >= 0 && rawId < (int)cfg.ontopMap.size()) {
                int tileId = cfg.ontopMap[rawId];
                int fx = (rawId < (int)cfg.ontopFx.size()) ? cfg.ontopFx[rawId] : -1;
                wxString desc = "Objekt";
                if (tileId == 0) desc = "Strom";
                else if (tileId == 1) desc = "Spálený strom";
                else if (tileId == 12) desc = "Zničený Electron";
                else if (tileId == 13) desc = "Electron";
                else if (tileId == 19) desc = "Bomba";
                else if (tileId == 25) desc = "Bonus: Plamen+";
                else if (tileId == 26) desc = "Bonus: Bomba+";
                else if (tileId == 27) desc = "Bonus: Život+";
                else if (tileId == 28) desc = "Bonus: Rychlost+";
                m_panel->Txt_OnTopTitle->SetLabel(wxString::Format(L"Aktivní: %s (Frame %d, ONTOPFX=%d)", desc, tileId, fx));
            }
            else {
                m_panel->Txt_OnTopTitle->SetLabel(wxString::Format(L"Aktivní: Dlaždice '%c' (Frame %d)", m_activeTileChar, rawId));
            }
        }
    }

    if (m_panel->ChC_MusicFile) {
        if (m_panel->ChC_MusicFile->GetCount() == 0) ScanAudioFilesOnce();
        std::string currentMusic = cfg.extraParams.count("music") ? cfg.extraParams.at("music") : "";
        std::replace(currentMusic.begin(), currentMusic.end(), '/', '\\');

        int musicSelIdx = 0;
        if (!currentMusic.empty()) {
            for (unsigned int i = 1; i < m_panel->ChC_MusicFile->GetCount(); ++i) {
                if (m_panel->ChC_MusicFile->GetString(i).IsSameAs(currentMusic, false)) { musicSelIdx = (int)i; break; }
            }
            if (musicSelIdx == 0) musicSelIdx = m_panel->ChC_MusicFile->Append(currentMusic);
        }
        m_panel->ChC_MusicFile->SetSelection(musicSelIdx);
    }

    if (m_panel->ChC_LevelSelect) {
        int curLvl = m_canvas->GetBomberSelectedLevel();
        if (m_panel->ChC_LevelSelect->GetCount() != cfg.levels.size()) {
            m_panel->ChC_LevelSelect->Clear();
            for (const auto& [id, lvl] : cfg.levels) m_panel->ChC_LevelSelect->Append(wxString::Format("Úroveň: %d", id));
        }
        int selIdx = 0, idx = 0;
        for (const auto& [id, lvl] : cfg.levels) { if (id == curLvl) { selIdx = idx; break; } idx++; }
        m_panel->ChC_LevelSelect->SetSelection(selIdx);
    }

    int curLvl = m_canvas->GetBomberSelectedLevel();
    if (cfg.levels.count(curLvl)) {
        const auto& lvl = cfg.levels.at(curLvl);
        if (m_panel->SpnCtrl_TimeLimit) m_panel->SpnCtrl_TimeLimit->SetValue(lvl.time);

        int rows = lvl.lines.empty() ? 80 : (lvl.lines.rbegin()->first + 1);
        int cols = lvl.lines.empty() ? 100 : (int)lvl.lines.begin()->second.size();
        if (m_panel->SpnCtrl_XGrid) m_panel->SpnCtrl_XGrid->SetValue(cols);
        if (m_panel->SpnCtrl_YGrid) m_panel->SpnCtrl_YGrid->SetValue(rows);

        auto getSpeed = [&](int type) -> int {
            if (cfg.creatSpeeds.count(type)) return cfg.creatSpeeds.at(type);
            std::string key = "creat" + std::to_string(type) + "_speed";
            if (cfg.extraParams.count(key)) { try { return std::stoi(cfg.extraParams.at(key)); } catch (...) {} }
            switch (type) {
            case 5: return 10; case 6: return 20; case 7: return 10;
            case 8: return 15; case 9: return 25; case 10: return 25;
            case 11: return 7; default: return 10;
            }
            };

        bool hasPlayerInLevel = (lvl.plrX > 0 || lvl.plrY > 0);
        bool validPlayerSelected = hasPlayerInLevel && (m_selectedEntityIndex == 0);
        int plrType = (cfg.plrCrType > 0) ? cfg.plrCrType : 5;

        if (m_selectedEntityCategory == 0) {
            if (m_panel->ChC_PlayerOrient) { m_panel->ChC_PlayerOrient->SetSelection(std::clamp(lvl.plrDir, 0, 3)); m_panel->ChC_PlayerOrient->Enable(validPlayerSelected); }
            if (m_panel->ChC_Entit) {
                m_panel->ChC_Entit->Clear();
                if (!hasPlayerInLevel) { m_panel->ChC_Entit->Append(L"Prázdné"); m_panel->ChC_Entit->SetSelection(0); m_panel->ChC_Entit->Enable(false); }
                else {
                    m_panel->ChC_Entit->Enable(true);
                    if (!validPlayerSelected) m_panel->ChC_Entit->Append(L"--- Vyberte hráče ---");
                    m_panel->ChC_Entit->Append(wxString::Format(L"Hráč (creat%d)", plrType));
                    m_panel->ChC_Entit->SetSelection(0);
                }
            }
            if (m_panel->ChC_Keys) { m_panel->ChC_Keys->Clear(); m_panel->ChC_Keys->Append(L"Nerelevantní"); m_panel->ChC_Keys->SetSelection(0); m_panel->ChC_Keys->Enable(false); }
            if (m_panel->SpnCtrl_XPos) { m_panel->SpnCtrl_XPos->Enable(validPlayerSelected); m_panel->SpnCtrl_XPos->SetValue(validPlayerSelected ? lvl.plrX : 0); }
            if (m_panel->SpnCtrl_YPos) { m_panel->SpnCtrl_YPos->Enable(validPlayerSelected); m_panel->SpnCtrl_YPos->SetValue(validPlayerSelected ? lvl.plrY : 0); }
            if (m_panel->SpnCtrl_EntitSpeed) { m_panel->SpnCtrl_EntitSpeed->Enable(validPlayerSelected); m_panel->SpnCtrl_EntitSpeed->SetValue(validPlayerSelected ? getSpeed(plrType) : 0); }
        }
        else if (m_selectedEntityCategory == 1) {
            if (m_panel->ChC_PlayerOrient) m_panel->ChC_PlayerOrient->Enable(false);
            if (m_panel->ChC_Keys) { m_panel->ChC_Keys->Clear(); m_panel->ChC_Keys->Append(L"Nerelevantní"); m_panel->ChC_Keys->SetSelection(0); m_panel->ChC_Keys->Enable(false); }

            bool validCreatureSelected = (m_selectedEntityIndex >= 0 && m_selectedEntityIndex < (int)lvl.creatures.size());
            if (m_panel->ChC_Entit) {
                m_panel->ChC_Entit->Clear();
                if (lvl.creatures.empty()) { m_panel->ChC_Entit->Append(L"Prázdné"); m_panel->ChC_Entit->SetSelection(0); m_panel->ChC_Entit->Enable(false); }
                else {
                    m_panel->ChC_Entit->Enable(true);
                    if (!validCreatureSelected) m_panel->ChC_Entit->Append(L"--- Vyberte potvoru ---");
                    for (size_t i = 0; i < lvl.creatures.size(); ++i) {
                        int t = lvl.creatures[i].type;
                        wxString cName = (t == 6) ? "Robot" : (t == 7) ? "Letavec" : (t == 8) ? "Pero" : (t == 9) ? "Golem 1" : (t == 10) ? "Golem 2" : (t == 11) ? "Koule" : "Potvora";
                        m_panel->ChC_Entit->Append(wxString::Format("cr%02d: %s (creat%d)", (int)i, cName, t));
                    }
                    m_panel->ChC_Entit->SetSelection(validCreatureSelected ? m_selectedEntityIndex : 0);
                }
            }
            if (m_panel->SpnCtrl_XPos) { m_panel->SpnCtrl_XPos->Enable(validCreatureSelected); m_panel->SpnCtrl_XPos->SetValue(validCreatureSelected ? lvl.creatures[m_selectedEntityIndex].x : 0); }
            if (m_panel->SpnCtrl_YPos) { m_panel->SpnCtrl_YPos->Enable(validCreatureSelected); m_panel->SpnCtrl_YPos->SetValue(validCreatureSelected ? lvl.creatures[m_selectedEntityIndex].y : 0); }
            if (m_panel->SpnCtrl_EntitSpeed) { m_panel->SpnCtrl_EntitSpeed->Enable(validCreatureSelected); m_panel->SpnCtrl_EntitSpeed->SetValue(validCreatureSelected ? getSpeed(lvl.creatures[m_selectedEntityIndex].type) : 0); }
        }
        else if (m_selectedEntityCategory == 2) {
            if (m_panel->ChC_PlayerOrient) m_panel->ChC_PlayerOrient->Enable(false);
            if (m_panel->ChC_Entit) { m_panel->ChC_Entit->Clear(); m_panel->ChC_Entit->Append(L"Nerelevantní"); m_panel->ChC_Entit->SetSelection(0); m_panel->ChC_Entit->Enable(false); }

            bool validKeySelected = (m_selectedEntityIndex >= 0 && m_selectedEntityIndex < (int)lvl.keys.size());
            if (m_panel->ChC_Keys) {
                m_panel->ChC_Keys->Clear();
                if (lvl.keys.empty()) { m_panel->ChC_Keys->Append(L"Prázdné"); m_panel->ChC_Keys->SetSelection(0); m_panel->ChC_Keys->Enable(false); }
                else {
                    m_panel->ChC_Keys->Enable(true);
                    if (!validKeySelected) m_panel->ChC_Keys->Append(L"--- Vyberte klíč/zámek ---");
                    for (size_t i = 0; i < lvl.keys.size(); ++i) {
                        int t = lvl.keys[i].type;
                        wxString kName = (t == 0) ? L"Červený klíč" : (t == 1) ? L"Fialový klíč" : (t == 2) ? L"Žlutý klíč" : (t == 3) ? L"Červený zámek" : (t == 4) ? L"Fialový zámek" : L"Žlutý zámek";
                        m_panel->ChC_Keys->Append(wxString::Format("key%02d: %s [%d]", (int)i, kName, t));
                    }
                    m_panel->ChC_Keys->SetSelection(validKeySelected ? m_selectedEntityIndex : 0);
                }
            }
            if (m_panel->SpnCtrl_XPos) { m_panel->SpnCtrl_XPos->Enable(validKeySelected); m_panel->SpnCtrl_XPos->SetValue(validKeySelected ? lvl.keys[m_selectedEntityIndex].x : 0); }
            if (m_panel->SpnCtrl_YPos) { m_panel->SpnCtrl_YPos->Enable(validKeySelected); m_panel->SpnCtrl_YPos->SetValue(validKeySelected ? lvl.keys[m_selectedEntityIndex].y : 0); }
            if (m_panel->SpnCtrl_EntitSpeed) { m_panel->SpnCtrl_EntitSpeed->SetValue(0); m_panel->SpnCtrl_EntitSpeed->Enable(false); }
        }
    }

    if (m_panel->TxtCtrl_Ini) {
        int framePreview = (m_activeTileChar >= '1') ? (m_activeTileChar - '1') : -1;
        m_panel->TxtCtrl_Ini->SetValue(wxString::Format("'%c' (ASCII %d -> Frame %d)", m_activeTileChar, (int)m_activeTileChar, framePreview));
    }

    if (rebuildPG) PopulatePropertyGrid();
    else SyncPropertyGridValues();

    SyncContentBrowserSelection();
    m_isUpdatingUI = prevUpdating;
}

void MiniGameAssembly2Editor::PopulateContentBrowserForLayer() {
    if (!m_contentBrowser || !m_canvas) return;
    m_contentBrowser->DeleteAllItems();

    auto& bmod = m_canvas->GetBomberModule();
    int layer = m_canvas->GetMga2ActiveLayer();
    wxImageList* imgList = new wxImageList(64, 64, true);

    auto addScaledProportional = [&](const wxImage& img) {
        if (!img.IsOk()) { imgList->Add(wxBitmap(64, 64)); return; }
        int oW = img.GetWidth(), oH = img.GetHeight();
        float scale = std::min(64.0f / oW, 64.0f / oH);
        if (scale > 1.0f) scale = 1.0f;
        int nW = std::max(1, (int)(oW * scale)), nH = std::max(1, (int)(oH * scale));
        wxImage scaled = (scale < 1.0f) ? img.Scale(nW, nH, wxIMAGE_QUALITY_HIGH) : img;
        wxImage padded(64, 64, true);
        padded.InitAlpha();
        for (int y = 0; y < 64; ++y) for (int x = 0; x < 64; ++x) padded.SetAlpha(x, y, 0);
        padded.Paste(scaled, (64 - nW) / 2, (64 - nH) / 2);
        imgList->Add(wxBitmap(padded));
        };

    if (layer == 0) {
        for (size_t i = 0; i < bmod.mainGfxBmps.size(); ++i) {
            wxImage img = bmod.mainGfxBmps[i].IsOk() ? bmod.mainGfxBmps[i].ConvertToImage() : wxImage();
            if (img.IsOk() && !img.HasAlpha()) img.InitAlpha();
            addScaledProportional(img);
        }
        m_contentBrowser->AssignImageList(imgList, wxIMAGE_LIST_NORMAL);
        for (size_t i = 0; i < bmod.mainGfxBmps.size(); ++i) {
            wxListItem item; item.SetId((long)i); item.SetImage((int)i);
            item.SetText(wxString::Format("Fr %d ('%c')", (int)i, (char)('1' + i)));
            m_contentBrowser->InsertItem(item);
        }
    }
    else if (layer == 1) {
        const auto& map = bmod.config.ontopMap;
        for (size_t i = 0; i < map.size(); ++i) {
            int frameIdx = map[i];
            wxBitmap bmp = (frameIdx >= 0 && frameIdx < (int)bmod.ontopGfxBmps.size()) ? bmod.ontopGfxBmps[frameIdx] : wxNullBitmap;
            wxImage img = bmp.IsOk() ? bmp.ConvertToImage() : wxImage();
            if (img.IsOk() && !img.HasAlpha()) img.InitAlpha();
            addScaledProportional(img);
        }
        m_contentBrowser->AssignImageList(imgList, wxIMAGE_LIST_NORMAL);

        for (size_t i = 0; i < map.size(); ++i) {
            int tileId = map[i];
            wxString desc = "Neznámý objekt";
            if (tileId == 0) desc = "Strom";
            else if (tileId == 1) desc = "Spálený strom";
            else if (tileId == 12) desc = "Zničený Electron";
            else if (tileId == 13) desc = "Electron";
            else if (tileId == 19) desc = "Bomba";
            else if (tileId == 25) desc = "Bonus: Plamen";
            else if (tileId == 26) desc = "Bonus: Extra bomba";
            else if (tileId == 27) desc = "Bonus: Extra život";
            else if (tileId == 28) desc = "Bonus: Rychlá chůze";

            wxListItem item; item.SetId((long)i); item.SetImage((int)i);
            item.SetText(wxString::Format("'%c': %s", (char)('1' + i), desc));
            m_contentBrowser->InsertItem(item);
        }
    }
    else if (layer == 2) {
        struct EntPaletteItem { wxString label; wxBitmap bmp; };
        std::vector<EntPaletteItem> items;

        auto getCreatBmp = [&](int frameIdx) -> wxBitmap {
            return (frameIdx >= 0 && frameIdx < (int)bmod.creatureGfxBmps.size()) ? bmod.creatureGfxBmps[frameIdx] : wxNullBitmap;
            };
        auto getKeyBmp = [&](int frameIdx) -> wxBitmap {
            return (frameIdx >= 0 && frameIdx < (int)bmod.keyGfxBmps.size()) ? bmod.keyGfxBmps[frameIdx] : wxNullBitmap;
            };

        items.push_back({ L"[Hráč] BomberGirl", getCreatBmp(8) });
        items.push_back({ L"[Potvora 6] Robot", getCreatBmp(46) });
        items.push_back({ L"[Potvora 7] Letavec", getCreatBmp(52) });
        items.push_back({ L"[Potvora 8] Pero", getCreatBmp(58) });
        items.push_back({ L"[Potvora 9] Golem 1", getCreatBmp(64) });
        items.push_back({ L"[Potvora 10] Golem 2", getCreatBmp(70) });
        items.push_back({ L"[Potvora 11] Koule", getCreatBmp(76) });

        items.push_back({ L"[Klíč 0] Červený klíč", getKeyBmp(0) });
        items.push_back({ L"[Klíč 1] Fialový klíč", getKeyBmp(1) });
        items.push_back({ L"[Klíč 2] Žlutý klíč", getKeyBmp(2) });
        items.push_back({ L"[Zámek 3] Červený zámek", getKeyBmp(3) });
        items.push_back({ L"[Zámek 4] Fialový zámek", getKeyBmp(4) });
        items.push_back({ L"[Zámek 5] Žlutý zámek", getKeyBmp(5) });

        for (const auto& it : items) {
            wxImage img = it.bmp.IsOk() ? it.bmp.ConvertToImage() : wxImage();
            if (img.IsOk() && !img.HasAlpha()) img.InitAlpha();
            addScaledProportional(img);
        }
        m_contentBrowser->AssignImageList(imgList, wxIMAGE_LIST_NORMAL);

        for (size_t i = 0; i < items.size(); ++i) {
            wxListItem item; item.SetId((long)i); item.SetImage((int)i);
            item.SetText(items[i].label);
            m_contentBrowser->InsertItem(item);
        }
    }

    SyncContentBrowserSelection();
}

// ============================================================================
// Canvas Interaction (Select, Brush, Eraser, Flood Fill, Eyedropper, Entities)
// ============================================================================

void MiniGameAssembly2Editor::OnCanvasAction(int gridX, int gridY, float worldX, float worldY, bool isRightClick, bool isDrag) {
    if (!m_isActive || !m_canvas) return;

    if (isRightClick && !isDrag) { ClearSelection(); return; }

    auto& cfg = m_canvas->GetBomberConfigMutable();
    int curId = m_canvas->GetBomberSelectedLevel();
    if (!cfg.levels.count(curId)) return;
    auto& lvl = cfg.levels[curId];

    int tool = m_canvas->GetMga2ToolMode();
    int layer = m_canvas->GetMga2ActiveLayer();

    if (!isDrag || !m_hasStrokeSnapshot) {
        m_strokeSnapshot = cfg;
        m_hasStrokeSnapshot = true;
        m_strokeChanged = false;
        m_rectStartCell = wxPoint(gridX, gridY);
    }

    int snapX_Center = m_canvas->IsMga2SnapEnabled() ? (gridX * cfg.wallXSz + cfg.wallXSz / 2) : (int)worldX;
    int snapY_Center = m_canvas->IsMga2SnapEnabled() ? (gridY * cfg.wallYSz + cfg.wallYSz / 2) : (int)worldY;
    int snapX_TopLeft = m_canvas->IsMga2SnapEnabled() ? (gridX * cfg.wallXSz) : (int)worldX;
    int snapY_TopLeft = m_canvas->IsMga2SnapEnabled() ? (gridY * cfg.wallYSz) : (int)worldY;

    int checkGridX = (cfg.wallXSz > 0) ? (snapX_Center / cfg.wallXSz) : gridX;
    int checkGridY = (cfg.wallYSz > 0) ? (snapY_Center / cfg.wallYSz) : gridY;

    auto isSpotOccupied = [&](int targetCenterX, int targetCenterY, int ignoreCat, int ignoreIdx) -> bool {
        if (ignoreCat != 0 && (lvl.plrX > 0 || lvl.plrY > 0) && std::hypot(targetCenterX - lvl.plrX, targetCenterY - lvl.plrY) < 20) return true;
        for (size_t i = 0; i < lvl.creatures.size(); ++i) {
            if (ignoreCat == 1 && (int)i == ignoreIdx) continue;
            if (std::hypot(targetCenterX - lvl.creatures[i].x, targetCenterY - lvl.creatures[i].y) < 20) return true;
        }
        for (size_t i = 0; i < lvl.keys.size(); ++i) {
            if (ignoreCat == 2 && (int)i == ignoreIdx) continue;
            float kcx = lvl.keys[i].x + (cfg.wallXSz / 2.0f), kcy = lvl.keys[i].y + (cfg.wallYSz / 2.0f);
            if (std::hypot(targetCenterX - kcx, targetCenterY - kcy) < 20) return true;
        }
        return false;
        };

    // Tool 0: Select (and drag-move entities on Layer 2)
    if (tool == 0) {
        if (layer == 0) {
            char picked = (lvl.lines.count(gridY) && gridX >= 0 && gridX < (int)lvl.lines[gridY].size()) ? lvl.lines[gridY][gridX] : '0';
            m_activeTileChar = picked;
            if (picked != '0' && picked != ' ') {
                if (picked >= '1') m_selectedBrowserIndex = picked - '1';
                m_canvas->SetBomberSelectedInspectorItem(wxString::Format("tile_%d_%d", gridX, gridY).ToStdString());
            }
            else m_canvas->SetBomberSelectedInspectorItem("none");
            if (m_panel && m_panel->SB_ToolsNotebook) m_panel->SB_ToolsNotebook->SetSelection(0);
            UpdateUI(false);
            m_canvas->Refresh(false);
        }
        else if (layer == 1) {
            char picked = (lvl.ontop.count(gridY) && gridX >= 0 && gridX < (int)lvl.ontop[gridY].size()) ? lvl.ontop[gridY][gridX] : '0';
            if (picked != '0' && picked != ' ') {
                m_activeTileChar = picked;
                if (picked >= '1' && picked <= '9') m_selectedBrowserIndex = picked - '1';
                m_canvas->SetBomberSelectedInspectorItem(wxString::Format("tile_%d_%d", gridX, gridY).ToStdString());
            }
            else m_canvas->SetBomberSelectedInspectorItem("none");
            if (m_panel && m_panel->SB_ToolsNotebook) m_panel->SB_ToolsNotebook->SetSelection(0);
            UpdateUI(false);
            m_canvas->Refresh(false);
        }
        else if (layer == 2) {
            if (!isDrag) {
                m_isDraggingEntity = false;
                bool hit = false;
                int hitCategory = m_selectedEntityCategory, hitIndex = -1;

                if ((lvl.plrX > 0 || lvl.plrY > 0) && std::hypot(worldX - lvl.plrX, worldY - lvl.plrY) < 22) {
                    hitCategory = 0; hitIndex = 0; hit = true;
                }
                if (!hit) {
                    for (size_t i = 0; i < lvl.creatures.size(); ++i) {
                        if (std::hypot(worldX - lvl.creatures[i].x, worldY - lvl.creatures[i].y) < 22) {
                            hitCategory = 1; hitIndex = (int)i; hit = true; break;
                        }
                    }
                }
                if (!hit) {
                    for (size_t i = 0; i < lvl.keys.size(); ++i) {
                        float kcx = lvl.keys[i].x + (cfg.wallXSz / 2.0f), kcy = lvl.keys[i].y + (cfg.wallYSz / 2.0f);
                        if (std::hypot(worldX - kcx, worldY - kcy) < 22) {
                            hitCategory = 2; hitIndex = (int)i; hit = true; break;
                        }
                    }
                }

                if (hit) {
                    m_selectedEntityCategory = hitCategory; m_selectedEntityIndex = hitIndex; m_isDraggingEntity = true;
                    if (m_selectedEntityCategory == 0) m_canvas->SetBomberSelectedInspectorItem("player");
                    else if (m_selectedEntityCategory == 1) m_canvas->SetBomberSelectedInspectorItem("creature_" + std::to_string(hitIndex));
                    else if (m_selectedEntityCategory == 2) m_canvas->SetBomberSelectedInspectorItem("key_" + std::to_string(hitIndex));
                    if (m_panel && m_panel->SB_ToolsNotebook) m_panel->SB_ToolsNotebook->SetSelection(1);
                    UpdateUI(false);
                    m_canvas->Refresh(false);
                }
                else if (m_selectedEntityIndex >= 0) {
                    if (!IsValidCellForEntity(lvl, checkGridX, checkGridY)) {
                        wxMessageBox(L"Entitu lze přesunout pouze na průchozí podlahu (dlaždice Frame 0 až 29, 33 až 39 a 51) bez objektů na Vrstvě 2 (OnTop)!", L"Nepovolená pozice", wxOK | wxICON_WARNING);
                        return;
                    }
                    if (isSpotOccupied(snapX_Center, snapY_Center, m_selectedEntityCategory, m_selectedEntityIndex)) {
                        wxMessageBox(L"Na této pozici se již nachází jiná entita!", L"Pozice obsazena", wxOK | wxICON_WARNING);
                        return;
                    }
                    if (m_selectedEntityCategory == 0 && m_selectedEntityIndex == 0) {
                        lvl.plrX = snapX_Center; lvl.plrY = snapY_Center; m_isDraggingEntity = true; m_strokeChanged = true; SetDirty(true);
                    }
                    else if (m_selectedEntityCategory == 1 && m_selectedEntityIndex < (int)lvl.creatures.size()) {
                        lvl.creatures[m_selectedEntityIndex].x = snapX_Center; lvl.creatures[m_selectedEntityIndex].y = snapY_Center; m_isDraggingEntity = true; m_strokeChanged = true; SetDirty(true);
                    }
                    else if (m_selectedEntityCategory == 2 && m_selectedEntityIndex < (int)lvl.keys.size()) {
                        lvl.keys[m_selectedEntityIndex].x = snapX_TopLeft; lvl.keys[m_selectedEntityIndex].y = snapY_TopLeft; m_isDraggingEntity = true; m_strokeChanged = true; SetDirty(true);
                    }
                    UpdateUI(false);
                    m_canvas->Refresh(false);
                }
            }
            else if (m_isDraggingEntity && m_selectedEntityIndex >= 0) {
                if (!IsValidCellForEntity(lvl, checkGridX, checkGridY) || isSpotOccupied(snapX_Center, snapY_Center, m_selectedEntityCategory, m_selectedEntityIndex)) return;

                if (m_selectedEntityCategory == 0 && m_selectedEntityIndex == 0) { lvl.plrX = snapX_Center; lvl.plrY = snapY_Center; SetDirty(true); m_strokeChanged = true; }
                else if (m_selectedEntityCategory == 1 && m_selectedEntityIndex < (int)lvl.creatures.size()) { lvl.creatures[m_selectedEntityIndex].x = snapX_Center; lvl.creatures[m_selectedEntityIndex].y = snapY_Center; SetDirty(true); m_strokeChanged = true; }
                else if (m_selectedEntityCategory == 2 && m_selectedEntityIndex < (int)lvl.keys.size()) { lvl.keys[m_selectedEntityIndex].x = snapX_TopLeft; lvl.keys[m_selectedEntityIndex].y = snapY_TopLeft; SetDirty(true); m_strokeChanged = true; }

                // Fast spinbox sync without rebuilding dropdowns during drag
                if (m_panel) {
                    m_isUpdatingUI = true;
                    if (m_selectedEntityCategory == 0) { if (m_panel->SpnCtrl_XPos) m_panel->SpnCtrl_XPos->SetValue(lvl.plrX); if (m_panel->SpnCtrl_YPos) m_panel->SpnCtrl_YPos->SetValue(lvl.plrY); }
                    else if (m_selectedEntityCategory == 1 && m_selectedEntityIndex < (int)lvl.creatures.size()) { if (m_panel->SpnCtrl_XPos) m_panel->SpnCtrl_XPos->SetValue(lvl.creatures[m_selectedEntityIndex].x); if (m_panel->SpnCtrl_YPos) m_panel->SpnCtrl_YPos->SetValue(lvl.creatures[m_selectedEntityIndex].y); }
                    else if (m_selectedEntityCategory == 2 && m_selectedEntityIndex < (int)lvl.keys.size()) { if (m_panel->SpnCtrl_XPos) m_panel->SpnCtrl_XPos->SetValue(lvl.keys[m_selectedEntityIndex].x); if (m_panel->SpnCtrl_YPos) m_panel->SpnCtrl_YPos->SetValue(lvl.keys[m_selectedEntityIndex].y); }
                    m_isUpdatingUI = false;
                }
                m_canvas->Refresh(false);
            }
        }
    }
    // Tool 1: Brush
    else if (tool == 1 && layer < 2) {
        char charToPaint = m_activeTileChar;
        if (layer == 1) {
            if (charToPaint != '0' && (charToPaint < '1' || charToPaint > '9')) {
                charToPaint = '1'; m_activeTileChar = '1'; m_selectedBrowserIndex = 0;
            }
            if (charToPaint >= '1') {
                int rawId = charToPaint - '1';
                // ONTOPFX == 27 ("Extra life") is unused in the BomberGirl engine
                if (rawId >= 0 && rawId < (int)cfg.ontopFx.size() && cfg.ontopFx[rawId] == 27) {
                    if (!isDrag) wxMessageBox(L"Upozornění: Bonus 'Extra život' není v enginu hry využíván. \n\nUmístění tohoto objektu nebude mít ve hře žádný efekt a engine ho ignoruje.", L"Nepoužitý objekt", wxOK | wxICON_INFORMATION);
                    return;
                }
            }
            if (charToPaint != '0' && !IsValidCellForOntop(lvl, gridX, gridY)) {
                if (!isDrag) wxMessageBox(L"Objekt na Vrstvě 2 (OnTop) lze umístit pouze na průchozí podlahu (dlaždice Frame 0 až 32) a nesmí na něm stát žádná entita!", L"Nepovolená pozice", wxOK | wxICON_WARNING);
                return;
            }
        }
        ApplyTileAt(lvl, gridX, gridY, charToPaint, layer);
        SetDirty(true);
        m_strokeChanged = true;
        m_canvas->Refresh(false);
    }
    // Tool 2: Eraser
    else if (tool == 2) {
        if (layer < 2) {
            ApplyTileAt(lvl, gridX, gridY, '0', layer);
            SetDirty(true);
            m_strokeChanged = true;
            m_canvas->Refresh(false);
        }
        else {
            bool erased = false;
            for (auto it = lvl.creatures.begin(); it != lvl.creatures.end(); ) {
                if (std::hypot(worldX - it->x, worldY - it->y) < 28) {
                    it = lvl.creatures.erase(it); lvl.numcreats = (int)lvl.creatures.size();
                    m_selectedEntityIndex = -1; m_canvas->SetBomberSelectedInspectorItem("none"); erased = true; break;
                }
                else ++it;
            }
            if (!erased) {
                for (auto it = lvl.keys.begin(); it != lvl.keys.end(); ) {
                    float kcx = it->x + (cfg.wallXSz / 2.0f), kcy = it->y + (cfg.wallYSz / 2.0f);
                    if (std::hypot(worldX - kcx, worldY - kcy) < 28) {
                        it = lvl.keys.erase(it); lvl.numkeys = (int)lvl.keys.size();
                        m_selectedEntityIndex = -1; m_canvas->SetBomberSelectedInspectorItem("none"); erased = true; break;
                    }
                    else ++it;
                }
            }
            if (erased) { SetDirty(true); m_strokeChanged = true; UpdateUI(false); m_canvas->Refresh(false); }
        }
    }
    // Tool 3: Flood fill
    else if (tool == 3 && !isDrag && layer < 2) {
        FloodFillLayer(lvl, gridX, gridY, m_activeTileChar, layer);
        SetDirty(true);
        m_strokeChanged = true;
        m_canvas->Refresh(false);
    }
    // Tool 5: Eyedropper
    else if (tool == 5 && !isDrag && layer < 2) {
        char picked = '0';
        if (layer == 1 && lvl.ontop.count(gridY) && gridX >= 0 && gridX < (int)lvl.ontop[gridY].size()) picked = lvl.ontop[gridY][gridX];
        else if (lvl.lines.count(gridY) && gridX >= 0 && gridX < (int)lvl.lines[gridY].size()) picked = lvl.lines[gridY][gridX];
        m_activeTileChar = picked;
        SetToolMode(1);
        UpdateUI(false);
    }
    // Tool 6: Entity placement / move mode
    else if (tool == 6) {
        if (!isDrag) {
            m_isDraggingEntity = false;
            if (!IsValidCellForEntity(lvl, checkGridX, checkGridY)) {
                wxMessageBox(L"Entitu lze umístit pouze na průchozí podlahu (dlaždice Frame 0 až 32) a nesmí na ní být žádný objekt z Vrstvy 2 (OnTop)!", L"Nepovolená pozice", wxOK | wxICON_WARNING);
                return;
            }

            if (m_selectedEntityCategory == 0) {
                if (isSpotOccupied(snapX_Center, snapY_Center, 0, 0)) {
                    wxMessageBox(L"Na této pozici se již nachází jiná entita! Nelze umístit více entit na stejné místo.", L"Pozice obsazena", wxOK | wxICON_WARNING);
                    return;
                }
                lvl.plrX = snapX_Center; lvl.plrY = snapY_Center;
                m_selectedEntityIndex = -1; m_isDraggingEntity = true; m_strokeChanged = true;
                m_canvas->SetBomberSelectedInspectorItem("player");
            }
            else if (m_selectedEntityCategory == 1) {
                if (m_selectedEntityIndex >= 0 && m_selectedEntityIndex < (int)lvl.creatures.size()) {
                    if (isSpotOccupied(snapX_Center, snapY_Center, 1, m_selectedEntityIndex)) {
                        wxMessageBox(L"Na této pozici se již nachází jiná entita! Nelze umístit více entit na stejné místo.", L"Pozice obsazena", wxOK | wxICON_WARNING);
                        return;
                    }
                    lvl.creatures[m_selectedEntityIndex].x = snapX_Center; lvl.creatures[m_selectedEntityIndex].y = snapY_Center;
                    m_isDraggingEntity = true; m_strokeChanged = true;
                    m_canvas->SetBomberSelectedInspectorItem("creature_" + std::to_string(m_selectedEntityIndex));
                }
                else {
                    if (isSpotOccupied(snapX_Center, snapY_Center, -1, -1)) {
                        wxMessageBox(L"Na této pozici se již nachází jiná entita! Nelze umístit více entit na stejné místo.", L"Pozice obsazena", wxOK | wxICON_WARNING);
                        return;
                    }
                    BomberCreature cr; cr.type = m_spawnCreatureType; cr.x = snapX_Center; cr.y = snapY_Center; cr.numways = 0;
                    lvl.creatures.push_back(cr); lvl.numcreats = (int)lvl.creatures.size();
                    m_selectedEntityIndex = -1; m_strokeChanged = true;
                    m_canvas->SetBomberSelectedInspectorItem("creature_" + std::to_string((int)lvl.creatures.size() - 1));
                }
            }
            else if (m_selectedEntityCategory == 2) {
                if (m_selectedEntityIndex >= 0 && m_selectedEntityIndex < (int)lvl.keys.size()) {
                    if (isSpotOccupied(snapX_Center, snapY_Center, 2, m_selectedEntityIndex)) {
                        wxMessageBox(L"Na této pozici se již nachází jiná entita! Nelze umístit více entit na stejné místo.", L"Pozice obsazena", wxOK | wxICON_WARNING);
                        return;
                    }
                    lvl.keys[m_selectedEntityIndex].x = snapX_TopLeft; lvl.keys[m_selectedEntityIndex].y = snapY_TopLeft;
                    m_isDraggingEntity = true; m_strokeChanged = true;
                    m_canvas->SetBomberSelectedInspectorItem("key_" + std::to_string(m_selectedEntityIndex));
                }
                else {
                    if (isSpotOccupied(snapX_Center, snapY_Center, -1, -1)) {
                        wxMessageBox(L"Na této pozici se již nachází jiná entita! Nelze umístit více entit na stejné místo.", L"Pozice obsazena", wxOK | wxICON_WARNING);
                        return;
                    }
                    BomberKey k; k.type = m_spawnKeyType; k.x = snapX_TopLeft; k.y = snapY_TopLeft;
                    lvl.keys.push_back(k); lvl.numkeys = (int)lvl.keys.size();
                    m_selectedEntityIndex = -1; m_strokeChanged = true;
                    m_canvas->SetBomberSelectedInspectorItem("key_" + std::to_string((int)lvl.keys.size() - 1));
                }
            }
            SetDirty(true);
            UpdateUI(false);
            m_canvas->Refresh(false);
        }
        else if (m_isDraggingEntity) {
            if (!IsValidCellForEntity(lvl, checkGridX, checkGridY)) return;

            if (m_selectedEntityCategory == 0 && !isSpotOccupied(snapX_Center, snapY_Center, 0, 0)) {
                lvl.plrX = snapX_Center; lvl.plrY = snapY_Center; SetDirty(true); m_strokeChanged = true;
            }
            else if (m_selectedEntityCategory == 1 && m_selectedEntityIndex >= 0 && m_selectedEntityIndex < (int)lvl.creatures.size() && !isSpotOccupied(snapX_Center, snapY_Center, 1, m_selectedEntityIndex)) {
                lvl.creatures[m_selectedEntityIndex].x = snapX_Center; lvl.creatures[m_selectedEntityIndex].y = snapY_Center; SetDirty(true); m_strokeChanged = true;
            }
            else if (m_selectedEntityCategory == 2 && m_selectedEntityIndex >= 0 && m_selectedEntityIndex < (int)lvl.keys.size() && !isSpotOccupied(snapX_Center, snapY_Center, 2, m_selectedEntityIndex)) {
                lvl.keys[m_selectedEntityIndex].x = snapX_TopLeft; lvl.keys[m_selectedEntityIndex].y = snapY_TopLeft; SetDirty(true); m_strokeChanged = true;
            }

            if (m_panel) {
                m_isUpdatingUI = true;
                if (m_selectedEntityCategory == 0) { if (m_panel->SpnCtrl_XPos) m_panel->SpnCtrl_XPos->SetValue(lvl.plrX); if (m_panel->SpnCtrl_YPos) m_panel->SpnCtrl_YPos->SetValue(lvl.plrY); }
                else if (m_selectedEntityCategory == 1 && m_selectedEntityIndex >= 0 && m_selectedEntityIndex < (int)lvl.creatures.size()) { if (m_panel->SpnCtrl_XPos) m_panel->SpnCtrl_XPos->SetValue(lvl.creatures[m_selectedEntityIndex].x); if (m_panel->SpnCtrl_YPos) m_panel->SpnCtrl_YPos->SetValue(lvl.creatures[m_selectedEntityIndex].y); }
                else if (m_selectedEntityCategory == 2 && m_selectedEntityIndex >= 0 && m_selectedEntityIndex < (int)lvl.keys.size()) { if (m_panel->SpnCtrl_XPos) m_panel->SpnCtrl_XPos->SetValue(lvl.keys[m_selectedEntityIndex].x); if (m_panel->SpnCtrl_YPos) m_panel->SpnCtrl_YPos->SetValue(lvl.keys[m_selectedEntityIndex].y); }
                m_isUpdatingUI = false;
            }
            m_canvas->Refresh(false);
        }
    }
}

// ============================================================================
// Save & Revert
// ============================================================================

bool MiniGameAssembly2Editor::SilentSave() {
    if (!IsDirty() || !m_canvas || !m_projectManager) return true;

    bool ok = true;
    if (m_medalsDirty && !SaveMedalsToCdromekIni()) ok = false;

    if (m_isDirty) {
        const auto& variants = m_canvas->GetMazeVariants();
        int selVar = m_canvas->GetSelectedMazeIndex();
        if (selVar <= 0 || selVar >= (int)variants.size()) return false;

        std::filesystem::path editRoot = m_projectManager->GetCurrentProject().projectRoot / "Edit";
        std::string cdrIssue = m_projectManager->GetCurrentProject().cdrIssue;

        std::string relIniPath = BomberEncoder::ResolveValidatedRelativePath(variants[selVar].name, editRoot, cdrIssue);
        if (relIniPath.empty()) return false;

        std::filesystem::path origPath = m_projectManager->GetOriginalFilePath(relIniPath);
        std::filesystem::path targetEditedPath = m_projectManager->GetEditedFilePath(relIniPath);

        if (BomberEncoder::Encode(m_canvas->GetBomberConfig(), origPath, targetEditedPath)) {
            m_projectManager->SaveIniModification(relIniPath, "BomberEdited");
        }
        else ok = false;
    }

    if (ok) SetDirty(false);
    return ok;
}

bool MiniGameAssembly2Editor::Save() {
    if (!IsDirty()) {
        wxMessageBox(L"Nejsou k dispozici žádné neuložené změny minihry.", L"Info", wxOK | wxICON_INFORMATION);
        return true;
    }
    if (SilentSave()) {
        if (m_statusBar) m_statusBar->SetStatusText(L"Minihra byla úspěšně uložena do složky Edited!");
        wxMessageBox(L"Změny v INI souboru minihry byly úspěšně uloženy!", L"Uloženo", wxOK | wxICON_INFORMATION);
        return true;
    }
    wxMessageBox(L"Chyba při ukládání INI souboru minihry!", L"Chyba", wxOK | wxICON_ERROR);
    return false;
}

void MiniGameAssembly2Editor::RevertChanges() {
    if (!m_canvas || !m_projectManager) return;
    if (wxMessageBox(L"Opravdu chcete zahodit všechny úpravy této minihry a obnovit původní INI soubor?", L"Obnova", wxYES_NO | wxICON_WARNING) != wxYES) return;

    const auto& variants = m_canvas->GetMazeVariants();
    int selVar = m_canvas->GetSelectedMazeIndex();
    if (selVar <= 0 || selVar >= (int)variants.size()) return;

    std::filesystem::path editRoot = m_projectManager->GetCurrentProject().projectRoot / "Edit";
    std::string cdrIssue = m_projectManager->GetCurrentProject().cdrIssue;
    std::string relIniPath = BomberEncoder::ResolveValidatedRelativePath(variants[selVar].name, editRoot, cdrIssue);

    if (!relIniPath.empty()) {
        m_projectManager->ClearIniModifications(relIniPath);
        std::filesystem::path editedPath = m_projectManager->GetEditedFilePath(relIniPath);
        if (std::filesystem::exists(editedPath)) std::filesystem::remove(editedPath);
    }

    std::string relCdromekPath;
    FindCdromekIniFile(m_projectManager, editRoot, cdrIssue, relCdromekPath);
    if (!relCdromekPath.empty()) {
        m_projectManager->ClearIniModifications(relCdromekPath);
        std::filesystem::path editedCdromek = m_projectManager->GetEditedFilePath(relCdromekPath);
        if (std::filesystem::exists(editedCdromek)) std::filesystem::remove(editedCdromek);
    }

    GlobalHistory::GetInstance().ClearHistory();
    m_canvas->SetSelectedMazeIndex(selVar);
    LoadMedalsFromCdromekIni();
    SetDirty(false);
    UpdateUI(true);
    if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
    wxMessageBox(L"Původní INI soubor minihry byl obnoven.", L"Obnoveno", wxOK | wxICON_INFORMATION);
}
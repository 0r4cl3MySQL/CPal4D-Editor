#include "XQuestEditor.h"
#include "XQuestEncoder.h"
#include "RomCanvas.h"
#include "ProjectManager.h"
#include "GlobalHistory.h"
#include <wx/msgdlg.h>
#include <fstream>
#include <sstream>
#include <algorithm>

// Undo/redo command wrapping full XQuestEditor state snapshots.
class XQuestEditCommand : public ICommand {
private:
    std::string m_desc;
    std::function<void()> m_undo;
    std::function<void()> m_redo;
public:
    XQuestEditCommand(std::string desc, std::function<void()> undo, std::function<void()> redo)
        : m_desc(std::move(desc)), m_undo(std::move(undo)), m_redo(std::move(redo)) {}
    void Execute() override { if (m_redo) m_redo(); }
    void Undo() override { if (m_undo) m_undo(); }
    std::string GetModuleName() const override { return "ROM Editor"; }
    std::string GetDescription() const override { return m_desc; }
};

static void ToLowerXq(std::string& s) {
    std::transform(s.begin(), s.end(), s.begin(),
        [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
}

// CSV parsing and formatting helpers for xQuest INI arrays (l_enemies, g_XX_object_gfx, etc.).
static std::vector<int> ParseIntCsvXq(const std::string& s) {
    std::vector<int> out;
    std::stringstream ss(s);
    std::string item;
    while (std::getline(ss, item, ',')) {
        try { out.push_back(std::stoi(item)); }
        catch (...) {}
    }
    return out;
}

static std::string JoinIntCsvXq(const std::vector<int>& v) {
    std::ostringstream ss;
    for (size_t i = 0; i < v.size(); ++i) {
        if (i > 0) ss << ",";
        ss << v[i];
    }
    return ss.str();
}

static std::string JoinStrCsvXq(const std::vector<std::string>& v) {
    std::ostringstream ss;
    for (size_t i = 0; i < v.size(); ++i) {
        if (i > 0) ss << ",";
        ss << v[i];
    }
    return ss.str();
}

static std::vector<std::string> ParseStrCsvXq(const std::string& s) {
    std::vector<std::string> out;
    std::stringstream ss(s);
    std::string item;
    while (std::getline(ss, item, ',')) {
        size_t f = item.find_first_not_of(" \t");
        if (f != std::string::npos) {
            out.push_back(item.substr(f, item.find_last_not_of(" \t") - f + 1));
        }
    }
    return out;
}

// ============================================================================
// Construction & Object Page Control Mapping
// ============================================================================

XQuestEditor::XQuestEditor(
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
        m_panel = new P_MiniGameXQuestPanel(m_toolsContainer);
        // Expand SpinCtrl ranges to fit high score and destruct values from xquest.ini
        if (m_panel->SpnCtrl_DesctructPlayer) m_panel->SpnCtrl_DesctructPlayer->SetRange(0, 99);
        if (m_panel->SpnCtrl_DesctructEntite) m_panel->SpnCtrl_DesctructEntite->SetRange(0, 99);
        if (m_panel->SpnCtrl_DesctructPwrUp) m_panel->SpnCtrl_DesctructPwrUp->SetRange(0, 99);
        if (m_panel->SpnCtrl_DesctructEnemies) m_panel->SpnCtrl_DesctructEnemies->SetRange(0, 99);
        if (m_panel->SpnCtrl_ScoreEnemies) m_panel->SpnCtrl_ScoreEnemies->SetRange(0, 99999);
        if (m_panel->SpnCtrl_BonusGeneral) m_panel->SpnCtrl_BonusGeneral->SetRange(0, 99999);
        if (m_panel->SpnCtrl_Gem1General) m_panel->SpnCtrl_Gem1General->SetRange(0, 99999);
        if (m_panel->SpnCtrl_Gem2General) m_panel->SpnCtrl_Gem2General->SetRange(0, 99999);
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

XQuestEditor::~XQuestEditor() {}

// Maps each of the 4 object-inspector notebook pages (Player, Entities, PowerUps, Enemies)
// into a uniform ObjPageControls struct so binding and refreshing share one code path.
XQuestEditor::ObjPageControls XQuestEditor::GetPlayerControls() const {
    return {
        m_panel->SpnCtrlD_SpeedPlayer, m_panel->SpnCtrl_AniSpeedPlayer, m_panel->TxtCtrl_GFXPlayer,
        m_panel->SpnCtrl_ShotTypePlayer, m_panel->SpnCtrlD_ShotSpeedKoefPlayer, m_panel->TxtCtrl_ShotRatePlayer,
        m_panel->SpnCtrl_ShotReturnPlayer, m_panel->SpnCtrl_DesctructPlayer, nullptr,
        m_panel->SpnCtrl_MoveStalyPlayer, nullptr, nullptr,
        m_panel->SpnCtrl_GFXDistPlayer, m_panel->TxtCtrl_CollisionPlayer, nullptr, nullptr, nullptr
    };
}

XQuestEditor::ObjPageControls XQuestEditor::GetEntityControls() const {
    return {
        m_panel->SpnCtrlD_SpeedEntite, m_panel->SpnCtrl_AniSpeedEntite, m_panel->TxtCtrl_GFXEntite,
        m_panel->SpnCtrl_ShotTypeEntite, m_panel->SpnCtrlD_ShotSpeedKoefEntite, m_panel->TxtCtrl_ShotRateEntite,
        m_panel->SpnCtrl_ShotReturnEntite, m_panel->SpnCtrl_DesctructEntite, nullptr,
        m_panel->SpnCtrl_MoveStalyEntite, nullptr, nullptr,
        m_panel->SpnCtrl_GFXDistEntite, m_panel->TxtCtrl_CollisionEntite, nullptr, nullptr, nullptr
    };
}

XQuestEditor::ObjPageControls XQuestEditor::GetPowerUpControls() const {
    return {
        m_panel->SpnCtrlD_SpeedPwrUp, m_panel->SpnCtrl_AniSpeedPwrUp, m_panel->TxtCtrl_GFXPwrUp,
        m_panel->SpnCtrl_ShotTypePwrUp, m_panel->SpnCtrlD_ShotSpeedKoefPwrUp, m_panel->TxtCtrl_ShotRatePwrUp,
        m_panel->SpnCtrl_ShotReturnPwrUp, m_panel->SpnCtrl_DesctructPwrUp, nullptr,
        m_panel->SpnCtrl_MoveStalyPwrUp, nullptr, nullptr,
        m_panel->SpnCtrl_GFXDistPwrUp, m_panel->TxtCtrl_CollisionPwrUp,
        m_panel->SpnCtrl_PointColPwrUp, m_panel->SpnCtrl_GFXRndPwrUp, nullptr
    };
}

XQuestEditor::ObjPageControls XQuestEditor::GetEnemyControls() const {
    return {
        m_panel->SpnCtrlD_SpeedEnemies, m_panel->SpnCtrl_AniSpeedEnemies, m_panel->TxtCtrl_GFXEnemies,
        m_panel->SpnCtrl_ShotTypeEnemies, m_panel->SpnCtrlD_ShotSpeedKoefEnemies, m_panel->TxtCtrl_ShotRateEnemies,
        m_panel->SpnCtrl_ShotReturnEnemies, m_panel->SpnCtrl_DesctructEnemies, m_panel->TxtCtrl_MineRateEnemies,
        m_panel->SpnCtrl_MoveStalyEnemies, m_panel->TxtCtrl_MoveDirChangeEnemies, m_panel->TxtCtrl_MoveDirChangeSpeedEnemies,
        m_panel->SpnCtrl_GFXDistEnemies, m_panel->TxtCtrl_CollisionEnemies,
        m_panel->SpnCtrl_PointColEnemies, m_panel->SpnCtrl_GFXRndEnemies, m_panel->SpnCtrl_ScoreEnemies
    };
}

wxString XQuestEditor::GetObjectDisplayName(int objId) const {
    switch (objId) {
    case 0: return L"Player (00)";
    case 1: return L"Gem (01)";
    case 2: return L"Mine (02)";
    case 3: return L"Smartbomb (03)";
    case 4: return L"Powercharge (04)";
    case 5: return L"Explosion (05)";
    case 6: return L"Shot Player (06)";
    case 7: return L"Shot Enemy (07)";
    case 8: return L"Enemy Mine (08)";
    default:
        if (objId >= 9) return wxString::Format(L"Enemy %d (%02d)", objId - 9, objId);
        return wxString::Format(L"Object %02d", objId);
    }
}

int XQuestEditor::GetSelectedEntityId() const {
    int sel = m_panel ? m_panel->ChC_EntiteSelect->GetSelection() : wxNOT_FOUND;
    return (sel >= 0 && sel < (int)m_entityIds.size()) ? m_entityIds[sel] : -1;
}

int XQuestEditor::GetSelectedPowerUpId() const {
    int sel = m_panel ? m_panel->ChC_PowerUpSelect->GetSelection() : wxNOT_FOUND;
    return (sel >= 0 && sel < (int)m_powerUpIds.size()) ? m_powerUpIds[sel] : -1;
}

int XQuestEditor::GetSelectedEnemyId() const {
    int sel = m_panel ? m_panel->ChC_EnemieSelect->GetSelection() : wxNOT_FOUND;
    return (sel >= 0 && sel < (int)m_enemyIds.size()) ? m_enemyIds[sel] : -1;
}

int XQuestEditor::GetActiveLevelId() const {
    return m_canvas ? m_canvas->GetXQuestSelectedLevel() : 0;
}

void XQuestEditor::SetActiveLevelId(int lvl) {
    if (!m_canvas) return;
    m_canvas->SetXQuestSelectedLevel(lvl);
    m_canvas->Refresh(false);
}

// ============================================================================
// Snapshot, History & Master INI Medals
// ============================================================================

XQuestEditor::XQuestSnapshot XQuestEditor::CaptureSnapshot() const {
    XQuestSnapshot snap;
    if (m_canvas) {
        snap.cfg = m_canvas->GetXQuestConfig();
        snap.selectedLevel = GetActiveLevelId();
    }
    snap.bronzeMedal = m_bronzeMedal;
    snap.silverMedal = m_silverMedal;
    snap.goldMedal = m_goldMedal;
    return snap;
}

void XQuestEditor::ApplySnapshot(const XQuestSnapshot& snap) {
    if (!m_canvas) return;
    m_canvas->GetXQuestConfigMutable() = snap.cfg;
    m_canvas->SetXQuestSelectedLevel(snap.selectedLevel);
    m_bronzeMedal = snap.bronzeMedal;
    m_silverMedal = snap.silverMedal;
    m_goldMedal = snap.goldMedal;
    MarkDirty();
    RefreshAllUI();
    if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
}

void XQuestEditor::PushHistory(const std::string& desc, const XQuestSnapshot& before, const XQuestSnapshot& after) {
    MarkDirty();
    GlobalHistory::GetInstance().AddCommand(std::make_shared<XQuestEditCommand>(
        desc,
        [this, before]() { ApplySnapshot(before); },
        [this, after]() { ApplySnapshot(after); }
    ));
}

void XQuestEditor::MarkDirty() {
    m_isDirty = true;
    UpdateTitleDirtyState();
}

void XQuestEditor::UpdateTitleDirtyState() {
    if (!m_editorTitle) return;
    wxString label = m_editorTitle->GetLabel();
    if (m_isDirty) {
        if (!label.EndsWith(" *")) m_editorTitle->SetLabel(label + " *");
    }
    else {
        if (label.EndsWith(" *")) m_editorTitle->SetLabel(label.Left(label.Length() - 2));
    }
}

std::string XQuestEditor::ResolveMasterIniRelPath() const {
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

void XQuestEditor::LoadMedalsFromCdromekIni() {
    m_bronzeMedal = 0; m_silverMedal = 0; m_goldMedal = 0;
    if (!m_canvas) return;
    const auto& meds = m_canvas->GetXQuestConfig().medals;
    if (meds.size() >= 3) {
        m_bronzeMedal = meds[0];
        m_silverMedal = meds[1];
        m_goldMedal = meds[2];
    }
}

void XQuestEditor::SaveMedalsToCdromekIni() {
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
    std::string targetSec = m_minigameName;
    ToLowerXq(targetSec);
    std::string medalsVal = std::to_string(m_bronzeMedal) + "," + std::to_string(m_silverMedal) + "," + std::to_string(m_goldMedal);

    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        std::string trimmed = line;
        size_t f = trimmed.find_first_not_of(" \t");
        if (f != std::string::npos) trimmed = trimmed.substr(f);

        if (!trimmed.empty() && trimmed.front() == '[' && trimmed.back() == ']') {
            curSec = trimmed.substr(1, trimmed.size() - 2);
            ToLowerXq(curSec);
            lines.push_back(line);
            continue;
        }
        if (curSec == targetSec) {
            size_t eq = trimmed.find('=');
            if (eq != std::string::npos && trimmed[0] != ';') {
                std::string k = trimmed.substr(0, eq);
                ToLowerXq(k);
                if (k == "medalsafter" || k == "med") { lines.push_back(k + "=" + medalsVal); continue; }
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
// Edit Mode & Shared Object Page Binding / Refresh
// ============================================================================

void XQuestEditor::EnterEditMode() {
    if (!m_canvas || !m_panel || !m_toolsContainer) return;
    if (!m_canvas->GetXQuestConfig().isXQuest) return;

    int idx = m_canvas->GetSelectedMazeIndex();
    const auto& vars = m_canvas->GetMazeVariants();
    m_minigameName = (idx > 0 && idx < (int)vars.size()) ? vars[idx].name : "xquest";

    m_isActive = true;
    m_activeLayer = 0;
    m_canvas->SetXQuestEditMode(true);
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
        m_statusBar->SetStatusText(wxString::Format(L"Režim úprav xQuest (%s) AKTIVOVÁN.", m_minigameName));
    }
}

void XQuestEditor::ExitEditMode() {
    if (!m_isActive) return;
    m_isActive = false;

    if (m_canvas) {
        m_canvas->SetXQuestEditMode(false);
        m_canvas->Refresh(false);
    }
    if (m_panel) m_panel->Hide();
    if (cb_OnExitMinigameEdit) cb_OnExitMinigameEdit();
}

// Binds all controls of a given object inspector page to commit changes to the object returned by getObjId().
void XQuestEditor::BindObjectPage(const ObjPageControls& ui, std::function<int()> getObjId) {
    auto applyObjEdit = [this, ui, getObjId](const std::string& desc) {
        if (m_isUpdatingUI || !m_canvas) return;
        int objId = getObjId();
        auto& objs = m_canvas->GetXQuestConfigMutable().objects;
        if (!objs.count(objId)) return;

        XQuestSnapshot before = CaptureSnapshot();
        auto& o = objs[objId];

        if (ui.speed && ui.speed->IsEnabled()) o.speed = (float)ui.speed->GetValue();
        if (ui.aniSpeed && ui.aniSpeed->IsEnabled()) o.aniSpeed = ui.aniSpeed->GetValue();
        if (ui.gfx && ui.gfx->IsEnabled()) o.gfx = ParseIntCsvXq(ui.gfx->GetValue().ToStdString());
        if (ui.collision && ui.collision->IsEnabled()) o.collision = ParseIntCsvXq(ui.collision->GetValue().ToStdString());
        if (ui.score && ui.score->IsEnabled()) o.score = ui.score->GetValue();

        auto setExtraInt = [&](wxSpinCtrl* c, const std::string& key) {
            if (c && c->IsEnabled()) o.extraParams[key] = std::to_string(c->GetValue());
            };
        auto setExtraStr = [&](wxTextCtrl* c, const std::string& key) {
            if (c && c->IsEnabled()) o.extraParams[key] = c->GetValue().ToStdString();
            };

        setExtraInt(ui.shotType, "shottype");
        if (ui.shotSpeedKoef && ui.shotSpeedKoef->IsEnabled()) {
            std::ostringstream ss; ss << ui.shotSpeedKoef->GetValue();
            o.extraParams["shotspeedcoef"] = ss.str();
        }
        setExtraStr(ui.shotRate, "shotrate");
        setExtraInt(ui.shotReturn, "shotreturn");
        setExtraInt(ui.destruct, "destruct");
        setExtraStr(ui.mineRate, "minerate");
        setExtraInt(ui.moveStyle, "move_style");
        setExtraStr(ui.moveDirChg, "move_dir_chg");
        setExtraStr(ui.moveSpeedChg, "move_speed_chg");
        setExtraInt(ui.gfxDist, "gfx_dist");
        if (ui.pointCol && ui.pointCol->IsEnabled()) {
            std::string k = o.extraParams.count("point") ? "point" : "point_col";
            o.extraParams[k] = std::to_string(ui.pointCol->GetValue());
        }
        setExtraInt(ui.gfxRnd, "gfx_rnd");

        PushHistory(desc, before, CaptureSnapshot());
        };

    auto bindSpin = [&](wxSpinCtrl* c) {
        if (c) c->Bind(wxEVT_SPINCTRL, [applyObjEdit](wxSpinEvent&) { applyObjEdit("Úprava objektu xQuest"); });
        };
    auto bindSpinD = [&](wxSpinCtrlDouble* c) {
        if (c) c->Bind(wxEVT_SPINCTRLDOUBLE, [applyObjEdit](wxSpinDoubleEvent&) { applyObjEdit("Úprava objektu xQuest"); });
        };
    auto bindTxt = [&](wxTextCtrl* c) {
        if (!c) return;
        if (c->HasFlag(wxTE_PROCESS_ENTER)) c->Bind(wxEVT_TEXT_ENTER, [applyObjEdit](wxCommandEvent&) { applyObjEdit("Úprava objektu xQuest"); });
        c->Bind(wxEVT_KILL_FOCUS, [applyObjEdit](wxFocusEvent& e) { applyObjEdit("Úprava objektu xQuest"); e.Skip(); });
        };

    bindSpinD(ui.speed); bindSpin(ui.aniSpeed); bindTxt(ui.gfx);
    bindSpin(ui.shotType); bindSpinD(ui.shotSpeedKoef); bindTxt(ui.shotRate);
    bindSpin(ui.shotReturn); bindSpin(ui.destruct); bindTxt(ui.mineRate);
    bindSpin(ui.moveStyle); bindTxt(ui.moveDirChg); bindTxt(ui.moveSpeedChg);
    bindSpin(ui.gfxDist); bindTxt(ui.collision); bindSpin(ui.pointCol);
    bindSpin(ui.gfxRnd); bindSpin(ui.score);
}

// Populates an object inspector page, disabling any fields that aren't defined for objId in xquest.ini.
void XQuestEditor::RefreshObjectPage(const ObjPageControls& ui, int objId) {
    if (!m_canvas) return;
    m_isUpdatingUI = true;

    const auto& objs = m_canvas->GetXQuestConfig().objects;
    bool exists = objs.count(objId) > 0;

    auto setSpin = [&](wxSpinCtrl* c, bool present, int val = 0) {
        if (!c) return; c->Enable(exists && present); c->SetValue(present ? val : 0);
        };
    auto setSpinD = [&](wxSpinCtrlDouble* c, bool present, double val = 0.0) {
        if (!c) return; c->Enable(exists && present); c->SetValue(present ? val : 0.0);
        };
    auto setTxt = [&](wxTextCtrl* c, bool present, const std::string& val = "") {
        if (!c) return; c->Enable(exists && present); c->SetValue(present ? wxString(val) : wxString(""));
        };

    if (exists) {
        const auto& o = objs.at(objId);
        auto hasK = [&](const std::string& k) { return o.extraParams.count(k) > 0; };
        auto getI = [&](const std::string& k) {
            if (!o.extraParams.count(k)) return 0;
            try { return std::stoi(o.extraParams.at(k)); }
            catch (...) { return 0; }
            };
        auto getD = [&](const std::string& k) {
            if (!o.extraParams.count(k)) return 0.0;
            try { return std::stod(o.extraParams.at(k)); }
            catch (...) { return 0.0; }
            };
        auto getS = [&](const std::string& k) -> std::string {
            return o.extraParams.count(k) ? o.extraParams.at(k) : "";
            };

        setSpinD(ui.speed, true, o.speed);
        setSpin(ui.aniSpeed, true, o.aniSpeed);
        setTxt(ui.gfx, !o.gfx.empty(), JoinIntCsvXq(o.gfx));
        setSpin(ui.shotType, hasK("shottype"), getI("shottype"));
        setSpinD(ui.shotSpeedKoef, hasK("shotspeedcoef"), getD("shotspeedcoef"));
        setTxt(ui.shotRate, hasK("shotrate"), getS("shotrate"));
        setSpin(ui.shotReturn, hasK("shotreturn"), getI("shotreturn"));
        setSpin(ui.destruct, hasK("destruct"), getI("destruct"));
        setTxt(ui.mineRate, hasK("minerate"), getS("minerate"));
        setSpin(ui.moveStyle, hasK("move_style"), getI("move_style"));
        setTxt(ui.moveDirChg, hasK("move_dir_chg"), getS("move_dir_chg"));
        setTxt(ui.moveSpeedChg, hasK("move_speed_chg"), getS("move_speed_chg"));
        setSpin(ui.gfxDist, hasK("gfx_dist"), getI("gfx_dist"));
        setTxt(ui.collision, !o.collision.empty(), JoinIntCsvXq(o.collision));

        bool hasPoint = hasK("point_col") || hasK("point");
        setSpin(ui.pointCol, hasPoint, hasK("point_col") ? getI("point_col") : getI("point"));
        setSpin(ui.gfxRnd, hasK("gfx_rnd"), getI("gfx_rnd"));
        setSpin(ui.score, objId >= 9 || o.score != 0, o.score);
    }
    else {
        setSpinD(ui.speed, false); setSpin(ui.aniSpeed, false); setTxt(ui.gfx, false);
        setSpin(ui.shotType, false); setSpinD(ui.shotSpeedKoef, false); setTxt(ui.shotRate, false);
        setSpin(ui.shotReturn, false); setSpin(ui.destruct, false); setTxt(ui.mineRate, false);
        setSpin(ui.moveStyle, false); setTxt(ui.moveDirChg, false); setTxt(ui.moveSpeedChg, false);
        setSpin(ui.gfxDist, false); setTxt(ui.collision, false); setSpin(ui.pointCol, false);
        setSpin(ui.gfxRnd, false); setSpin(ui.score, false);
    }

    m_isUpdatingUI = false;
}

// ============================================================================
// Panel Event Bindings
// ============================================================================

void XQuestEditor::BindPanelEvents() {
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
            for (const auto& [id, lvl] : m_canvas->GetXQuestConfig().levels) {
                if (idx == sel) { lvlId = id; break; }
                idx++;
            }
            SetActiveLevelId(lvlId);
            RefreshLevelPageUI();
            RefreshLevelPropertyGrid();
            if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        }
        });

    m_panel->Btn_AddLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        XQuestSnapshot before = CaptureSnapshot();
        auto& cfg = m_canvas->GetXQuestConfigMutable();
        int newId = cfg.levels.empty() ? 0 : (cfg.levels.rbegin()->first + 1);

        XQuestLevelDef newLvl;
        newLvl.id = newId;
        newLvl.numEnemies = 1;
        newLvl.enemies = { 9 };
        newLvl.gems = 15;
        newLvl.mines = 6;
        newLvl.time = 25;

        cfg.levels[newId] = newLvl;
        cfg.numLevels = (int)cfg.levels.size();
        SetActiveLevelId(newId);

        PushHistory("Přidání nové úrovně xQuest", before, CaptureSnapshot());
        RefreshAllUI();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        });

    m_panel->Btn_DuplicateLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        int curId = GetActiveLevelId();
        auto& cfg = m_canvas->GetXQuestConfigMutable();
        if (!cfg.levels.count(curId)) return;

        XQuestSnapshot before = CaptureSnapshot();
        int newId = cfg.levels.rbegin()->first + 1;
        cfg.levels[newId] = cfg.levels[curId];
        cfg.levels[newId].id = newId;
        cfg.numLevels = (int)cfg.levels.size();
        SetActiveLevelId(newId);

        PushHistory("Duplikování úrovně xQuest", before, CaptureSnapshot());
        RefreshAllUI();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        });

    m_panel->Btn_RemoveLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        int curId = GetActiveLevelId();
        auto& cfg = m_canvas->GetXQuestConfigMutable();
        if (cfg.levels.size() <= 1) {
            wxMessageBox(L"Nelze smazat poslední úroveň!", L"Upozornění", wxOK | wxICON_WARNING);
            return;
        }
        if (wxMessageBox(wxString::Format(L"Opravdu smazat úroveň %d?", curId), L"Smazat úroveň", wxYES_NO | wxICON_WARNING) != wxYES) return;

        XQuestSnapshot before = CaptureSnapshot();
        cfg.levels.erase(curId);
        // xQuest levels are 0-indexed ([0], [1], ...)
        std::map<int, XQuestLevelDef> reindexed;
        int idx = 0;
        for (auto& [oldId, lvl] : cfg.levels) { lvl.id = idx; reindexed[idx++] = lvl; }
        cfg.levels = reindexed;
        cfg.numLevels = (int)cfg.levels.size();
        SetActiveLevelId(std::min(curId, std::max(0, cfg.numLevels - 1)));

        PushHistory("Smazání úrovně xQuest", before, CaptureSnapshot());
        RefreshAllUI();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        });

    m_panel->Btn_DeleteLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
        if (!m_canvas) return;
        int curId = GetActiveLevelId();
        if (wxMessageBox(wxString::Format(L"Resetovat parametry úrovně %d?", curId), L"Reset úrovně", wxYES_NO | wxICON_WARNING) != wxYES) return;

        XQuestSnapshot before = CaptureSnapshot();
        auto& lvl = m_canvas->GetXQuestConfigMutable().levels[curId];
        lvl.enemies = { 9 }; lvl.numEnemies = 1; lvl.gems = 15; lvl.mines = 0; lvl.time = 20;
        PushHistory("Reset úrovně xQuest", before, CaptureSnapshot());
        RefreshLevelPageUI();
        RefreshLevelPropertyGrid();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        });

    auto onMedalSpin = [this](wxSpinEvent&) {
        if (m_isUpdatingUI) return;
        XQuestSnapshot before = CaptureSnapshot();
        m_bronzeMedal = m_panel->SpnCtrl_BronzeMedal->GetValue();
        m_silverMedal = m_panel->SpnCtrl_SilverMedal->GetValue();
        m_goldMedal = m_panel->SpnCtrl_GoldMedal->GetValue();
        m_medalsDirty = true;
        PushHistory("Změna medailí xQuest", before, CaptureSnapshot());
        };
    m_panel->SpnCtrl_BronzeMedal->Bind(wxEVT_SPINCTRL, onMedalSpin);
    m_panel->SpnCtrl_SilverMedal->Bind(wxEVT_SPINCTRL, onMedalSpin);
    m_panel->SpnCtrl_GoldMedal->Bind(wxEVT_SPINCTRL, onMedalSpin);

    m_panel->ChC_LayerType->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) {
        if (m_isUpdatingUI) return;
        m_activeLayer = m_panel->ChC_LayerType->GetSelection();
        RefreshLayerNotebookPage();
        });

    // --- Page 0: Level wave parameters ---
    auto onLevelSpin = [this](wxSpinEvent&) {
        if (m_isUpdatingUI || !m_canvas) return;
        int curId = GetActiveLevelId();
        auto& lvls = m_canvas->GetXQuestConfigMutable().levels;
        if (!lvls.count(curId)) return;

        XQuestSnapshot before = CaptureSnapshot();
        auto& lvl = lvls[curId];
        lvl.numEnemies = m_panel->SpnCtrl_NumEnemies->GetValue();
        int firstEn = m_panel->SpnCtrl_Enemies->GetValue();
        if (lvl.enemies.empty()) lvl.enemies.push_back(firstEn);
        else lvl.enemies[0] = firstEn;
        lvl.gems = m_panel->SpnCtrl_Gems->GetValue();
        lvl.mines = m_panel->SpnCtrl_Mines->GetValue();
        lvl.time = m_panel->SpnCtrl_Time->GetValue();

        PushHistory("Úprava nastavení úrovně xQuest", before, CaptureSnapshot());
        RefreshLevelPropertyGrid();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        };
    m_panel->SpnCtrl_NumEnemies->Bind(wxEVT_SPINCTRL, onLevelSpin);
    m_panel->SpnCtrl_Enemies->Bind(wxEVT_SPINCTRL, onLevelSpin);
    m_panel->SpnCtrl_Gems->Bind(wxEVT_SPINCTRL, onLevelSpin);
    m_panel->SpnCtrl_Mines->Bind(wxEVT_SPINCTRL, onLevelSpin);
    m_panel->SpnCtrl_Time->Bind(wxEVT_SPINCTRL, onLevelSpin);

    // --- Page 1: [general] global rules & object ID mappings ---
    auto applyGeneral = [this]() {
        if (m_isUpdatingUI || !m_canvas) return;
        XQuestSnapshot before = CaptureSnapshot();
        auto& cfg = m_canvas->GetXQuestConfigMutable();
        cfg.startLives = m_panel->SpnCtrl_StartLivesGeneral->GetValue();
        cfg.startSmarts = m_panel->SpnCtrl_StartMinesGeneral->GetValue();
        cfg.gdhFiles = ParseStrCsvXq(m_panel->TxtCtrl_GFXGeneral->GetValue().ToStdString());
        cfg.numObjects = m_panel->SpnCtrl_ObjectsGeneral->GetValue();

        auto setG = [&](wxSpinCtrl* c, const std::string& k) {
            if (c && c->IsEnabled()) cfg.generalParams[k] = std::to_string(c->GetValue());
            };
        auto setGS = [&](wxTextCtrl* c, const std::string& k) {
            if (c && c->IsEnabled()) cfg.generalParams[k] = c->GetValue().ToStdString();
            };

        setG(m_panel->SpnCtrl_PlayerGeneral, "g_player_object");
        setG(m_panel->SpnCtrl_GemGeneral, "g_gem_object");
        setG(m_panel->SpnCtrl_MineGeneral, "g_mine_object");
        setG(m_panel->SpnCtrl_EmineGeneral, "g_e_mine_object");
        setG(m_panel->SpnCtrl_SmartMineGeneral, "g_smartbomb_object");
        setG(m_panel->SpnCtrl_RndSmartMineGeneral, "g_smartbomb_random");
        setG(m_panel->SpnCtrl_PCGeneral, "g_pc_object");
        setGS(m_panel->TxtCtrl_PCLive, "g_pc_lifetime");
        setG(m_panel->SpnCtrl_ExplosionGeneral, "g_explo_object");
        setG(m_panel->SpnCtrl_ShotGeneral, "g_shot_object");
        setG(m_panel->SpnCtrl_EnemyShotGeneral, "g_shot_enemy_object");
        setG(m_panel->SpnCtrl_NextLiveGeneral, "g_score_nextlive");
        setG(m_panel->SpnCtrl_BonusGeneral, "g_score_bonus");
        setG(m_panel->SpnCtrl_Gem1General, "g_score_gem");
        setG(m_panel->SpnCtrl_Gem2General, "g_score_gem_2");
        setG(m_panel->SpnCtrl_NextShotGeneral, "g_shot_timeout");
        setGS(m_panel->TxtCTRL_EnemyTimeGeneral, "l_enemy_time");
        setGS(m_panel->TxtCtrl_PCTimeGeneral, "l_pc_time");

        PushHistory("Úprava [general] xQuest", before, CaptureSnapshot());
        };

    auto bindGenSpin = [&](wxSpinCtrl* c) {
        if (c) c->Bind(wxEVT_SPINCTRL, [applyGeneral](wxSpinEvent&) { applyGeneral(); });
        };
    auto bindGenTxt = [&](wxTextCtrl* c) {
        if (!c) return;
        if (c->HasFlag(wxTE_PROCESS_ENTER)) c->Bind(wxEVT_TEXT_ENTER, [applyGeneral](wxCommandEvent&) { applyGeneral(); });
        c->Bind(wxEVT_KILL_FOCUS, [applyGeneral](wxFocusEvent& e) { applyGeneral(); e.Skip(); });
        };

    bindGenSpin(m_panel->SpnCtrl_StartLivesGeneral); bindGenSpin(m_panel->SpnCtrl_StartMinesGeneral);
    bindGenTxt(m_panel->TxtCtrl_GFXGeneral); bindGenSpin(m_panel->SpnCtrl_ObjectsGeneral);
    bindGenSpin(m_panel->SpnCtrl_PlayerGeneral); bindGenSpin(m_panel->SpnCtrl_GemGeneral);
    bindGenSpin(m_panel->SpnCtrl_MineGeneral); bindGenSpin(m_panel->SpnCtrl_EmineGeneral);
    bindGenSpin(m_panel->SpnCtrl_SmartMineGeneral); bindGenSpin(m_panel->SpnCtrl_RndSmartMineGeneral);
    bindGenSpin(m_panel->SpnCtrl_PCGeneral); bindGenTxt(m_panel->TxtCtrl_PCLive);
    bindGenSpin(m_panel->SpnCtrl_ExplosionGeneral); bindGenSpin(m_panel->SpnCtrl_ShotGeneral);
    bindGenSpin(m_panel->SpnCtrl_EnemyShotGeneral); bindGenSpin(m_panel->SpnCtrl_NextLiveGeneral);
    bindGenSpin(m_panel->SpnCtrl_BonusGeneral); bindGenSpin(m_panel->SpnCtrl_Gem1General);
    bindGenSpin(m_panel->SpnCtrl_Gem2General); bindGenSpin(m_panel->SpnCtrl_NextShotGeneral);
    bindGenTxt(m_panel->TxtCTRL_EnemyTimeGeneral); bindGenTxt(m_panel->TxtCtrl_PCTimeGeneral);

    // --- Pages 2..5: Object inspectors ---
    BindObjectPage(GetPlayerControls(), []() { return 0; });
    BindObjectPage(GetEntityControls(), [this]() { return GetSelectedEntityId(); });
    BindObjectPage(GetPowerUpControls(), [this]() { return GetSelectedPowerUpId(); });
    BindObjectPage(GetEnemyControls(), [this]() { return GetSelectedEnemyId(); });

    m_panel->ChC_EntiteSelect->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) {
        if (!m_isUpdatingUI) RefreshObjectPage(GetEntityControls(), GetSelectedEntityId());
        });
    m_panel->ChC_PowerUpSelect->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) {
        if (!m_isUpdatingUI) RefreshObjectPage(GetPowerUpControls(), GetSelectedPowerUpId());
        });
    m_panel->ChC_EnemieSelect->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) {
        if (!m_isUpdatingUI) RefreshObjectPage(GetEnemyControls(), GetSelectedEnemyId());
        });

    // --- PropertyGrid (Level params + g_startlevel) ---
    m_panel->PG_FilesAndProperties->Bind(wxEVT_PG_CHANGED, [this](wxPropertyGridEvent& e) {
        if (m_isUpdatingUI || !m_canvas) return;
        wxPGProperty* prop = e.GetProperty();
        if (!prop) return;
        wxString key = prop->GetName();

        XQuestSnapshot before = CaptureSnapshot();
        auto& cfg = m_canvas->GetXQuestConfigMutable();
        int curId = GetActiveLevelId();

        if (key == "g_startlevel") cfg.startLevel = prop->GetValue().GetInteger();
        else if (cfg.levels.count(curId)) {
            auto& lvl = cfg.levels[curId];
            if (key == "l_gems") lvl.gems = prop->GetValue().GetInteger();
            else if (key == "l_mines") lvl.mines = prop->GetValue().GetInteger();
            else if (key == "l_time") lvl.time = prop->GetValue().GetInteger();
            else if (key == "l_enemies") {
                lvl.enemies = ParseIntCsvXq(prop->GetValueAsString().ToStdString());
                lvl.numEnemies = (int)lvl.enemies.size();
            }
        }

        PushHistory("Úprava parametrů úrovně xQuest", before, CaptureSnapshot());
        RefreshLevelPageUI();
        if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
        });
}

// ============================================================================
// UI Refresh Helpers
// ============================================================================

void XQuestEditor::RefreshAllUI() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;

    std::string relPath = XQuestEncoder::ResolveValidatedRelativePath(
        m_canvas->GetXQuestConfig(), m_projectManager->GetCurrentProject().projectRoot / "Edit");
    m_panel->Txt_ActiveFileTitle->SetLabel(wxString::Format(L"Aktivní soubor: %s", std::filesystem::path(relPath).filename().string()));

    m_panel->SpnCtrl_BronzeMedal->SetValue(m_bronzeMedal);
    m_panel->SpnCtrl_SilverMedal->SetValue(m_silverMedal);
    m_panel->SpnCtrl_GoldMedal->SetValue(m_goldMedal);

    m_isUpdatingUI = false;
    RefreshLevelDropdown();
    RefreshObjectDropdowns();
    RefreshLayerNotebookPage();
    RefreshLevelPageUI();
    RefreshGeneralPageUI();
    RefreshObjectPage(GetPlayerControls(), 0);
    RefreshObjectPage(GetEntityControls(), GetSelectedEntityId());
    RefreshObjectPage(GetPowerUpControls(), GetSelectedPowerUpId());
    RefreshObjectPage(GetEnemyControls(), GetSelectedEnemyId());
    RefreshLevelPropertyGrid();
}

void XQuestEditor::RefreshLevelDropdown() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;
    m_panel->ChC_LevelSelect->Clear();
    int activeId = GetActiveLevelId(), selIdx = 0, idx = 0;
    for (const auto& [id, lvl] : m_canvas->GetXQuestConfig().levels) {
        m_panel->ChC_LevelSelect->Append(wxString::Format(L"Úroveň %d", id));
        if (id == activeId) selIdx = idx;
        idx++;
    }
    if (m_panel->ChC_LevelSelect->GetCount() > 0) m_panel->ChC_LevelSelect->SetSelection(selIdx);
    m_isUpdatingUI = false;
}

// Categorizes objects by ID range: 1..4 = Entities, 5..8 = PowerUps/Projectiles, 9+ = Enemies.
void XQuestEditor::RefreshObjectDropdowns() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;

    int prevEnt = GetSelectedEntityId(), prevPwr = GetSelectedPowerUpId(), prevEn = GetSelectedEnemyId();
    m_entityIds.clear(); m_powerUpIds.clear(); m_enemyIds.clear();
    m_panel->ChC_EntiteSelect->Clear();
    m_panel->ChC_PowerUpSelect->Clear();
    m_panel->ChC_EnemieSelect->Clear();

    for (const auto& [id, obj] : m_canvas->GetXQuestConfig().objects) {
        if (id >= 1 && id <= 4) { m_entityIds.push_back(id); m_panel->ChC_EntiteSelect->Append(GetObjectDisplayName(id)); }
        else if (id >= 5 && id <= 8) { m_powerUpIds.push_back(id); m_panel->ChC_PowerUpSelect->Append(GetObjectDisplayName(id)); }
        else if (id >= 9) { m_enemyIds.push_back(id); m_panel->ChC_EnemieSelect->Append(GetObjectDisplayName(id)); }
    }

    auto restoreSel = [](wxChoice* ch, const std::vector<int>& ids, int prevId) {
        if (ids.empty()) return;
        int idx = 0;
        for (size_t i = 0; i < ids.size(); ++i) if (ids[i] == prevId) { idx = (int)i; break; }
        ch->SetSelection(idx);
        };
    restoreSel(m_panel->ChC_EntiteSelect, m_entityIds, prevEnt);
    restoreSel(m_panel->ChC_PowerUpSelect, m_powerUpIds, prevPwr);
    restoreSel(m_panel->ChC_EnemieSelect, m_enemyIds, prevEn);

    m_isUpdatingUI = false;
}

void XQuestEditor::RefreshLayerNotebookPage() {
    if (!m_panel) return;
    m_isUpdatingUI = true;
    m_panel->ChC_LayerType->SetSelection(std::clamp(m_activeLayer, 0, 5));
    m_panel->SB_ToolsNotebook->SetSelection(std::clamp(m_activeLayer, 0, 5));
    m_panel->Layout();
    if (m_toolsContainer) { m_toolsContainer->Layout(); m_toolsContainer->FitInside(); }
    m_isUpdatingUI = false;
}

void XQuestEditor::RefreshLevelPageUI() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;

    const auto& lvls = m_canvas->GetXQuestConfig().levels;
    int curId = GetActiveLevelId();
    if (lvls.count(curId)) {
        const auto& lvl = lvls.at(curId);
        m_panel->SpnCtrl_NumEnemies->SetValue(lvl.numEnemies);
        m_panel->SpnCtrl_Enemies->SetValue(lvl.enemies.empty() ? 0 : lvl.enemies[0]);
        m_panel->SpnCtrl_Gems->SetValue(lvl.gems);
        m_panel->SpnCtrl_Mines->SetValue(lvl.mines);
        m_panel->SpnCtrl_Time->SetValue(lvl.time);
    }

    m_isUpdatingUI = false;
}

void XQuestEditor::RefreshGeneralPageUI() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;

    const auto& cfg = m_canvas->GetXQuestConfig();
    const auto& gp = cfg.generalParams;
    auto hasG = [&](const std::string& k) { return gp.count(k) > 0; };
    auto getGI = [&](const std::string& k) {
        if (!gp.count(k)) return 0;
        try { return std::stoi(gp.at(k)); }
        catch (...) { return 0; }
        };

    m_panel->SpnCtrl_StartLivesGeneral->SetValue(cfg.startLives);
    m_panel->SpnCtrl_StartMinesGeneral->SetValue(cfg.startSmarts);
    m_panel->TxtCtrl_GFXGeneral->SetValue(JoinStrCsvXq(cfg.gdhFiles));
    m_panel->SpnCtrl_ObjectsGeneral->SetValue(cfg.numObjects);

    auto setGSpin = [&](wxSpinCtrl* c, const std::string& k) {
        if (!c) return; c->Enable(hasG(k)); c->SetValue(hasG(k) ? getGI(k) : 0);
        };
    auto setGTxt = [&](wxTextCtrl* c, const std::string& k) {
        if (!c) return; c->Enable(hasG(k)); c->SetValue(hasG(k) ? wxString(gp.at(k)) : wxString(""));
        };

    setGSpin(m_panel->SpnCtrl_PlayerGeneral, "g_player_object");
    setGSpin(m_panel->SpnCtrl_GemGeneral, "g_gem_object");
    setGSpin(m_panel->SpnCtrl_MineGeneral, "g_mine_object");
    setGSpin(m_panel->SpnCtrl_EmineGeneral, "g_e_mine_object");
    setGSpin(m_panel->SpnCtrl_SmartMineGeneral, "g_smartbomb_object");
    setGSpin(m_panel->SpnCtrl_RndSmartMineGeneral, "g_smartbomb_random");
    setGSpin(m_panel->SpnCtrl_PCGeneral, "g_pc_object");
    setGTxt(m_panel->TxtCtrl_PCLive, "g_pc_lifetime");
    setGSpin(m_panel->SpnCtrl_ExplosionGeneral, "g_explo_object");
    setGSpin(m_panel->SpnCtrl_ShotGeneral, "g_shot_object");
    setGSpin(m_panel->SpnCtrl_EnemyShotGeneral, "g_shot_enemy_object");
    setGSpin(m_panel->SpnCtrl_NextLiveGeneral, "g_score_nextlive");
    setGSpin(m_panel->SpnCtrl_BonusGeneral, "g_score_bonus");
    setGSpin(m_panel->SpnCtrl_Gem1General, "g_score_gem");
    setGSpin(m_panel->SpnCtrl_Gem2General, "g_score_gem_2");
    setGSpin(m_panel->SpnCtrl_NextShotGeneral, "g_shot_timeout");
    setGTxt(m_panel->TxtCTRL_EnemyTimeGeneral, "l_enemy_time");
    setGTxt(m_panel->TxtCtrl_PCTimeGeneral, "l_pc_time");

    m_isUpdatingUI = false;
}

void XQuestEditor::RefreshLevelPropertyGrid() {
    if (!m_panel || !m_canvas) return;
    m_isUpdatingUI = true;
    wxPropertyGrid* pg = m_panel->PG_FilesAndProperties;
    pg->Clear();

    const auto& cfg = m_canvas->GetXQuestConfig();
    int curId = GetActiveLevelId();

    if (cfg.levels.count(curId)) {
        const auto& lvl = cfg.levels.at(curId);
        wxPGProperty* catLvl = pg->Append(new wxPropertyCategory(wxString::Format(L"Parametry úrovně [%d]", curId), "xq_cat_lvl"));
        pg->AppendIn(catLvl, new wxStringProperty("l_enemies (ID)", "l_enemies", JoinIntCsvXq(lvl.enemies)));
        pg->AppendIn(catLvl, new wxIntProperty("l_gems", "l_gems", lvl.gems));
        pg->AppendIn(catLvl, new wxIntProperty("l_mines", "l_mines", lvl.mines));
        pg->AppendIn(catLvl, new wxIntProperty("l_time", "l_time", lvl.time));
    }

    wxPGProperty* catGen = pg->Append(new wxPropertyCategory(L"Sekce [general]", "xq_cat_gen"));
    pg->AppendIn(catGen, new wxIntProperty("g_numlevels", "g_numlevels", (int)cfg.levels.size()))->Enable(false);
    pg->AppendIn(catGen, new wxIntProperty("g_startlevel", "g_startlevel", cfg.startLevel));
    m_isUpdatingUI = false;
}

// ============================================================================
// Save & Revert
// ============================================================================

bool XQuestEditor::SilentSave() {
    if (!m_projectManager || !m_canvas) return false;
    std::filesystem::path editRoot = m_projectManager->GetCurrentProject().projectRoot / "Edit";
    std::string relPath = XQuestEncoder::ResolveValidatedRelativePath(m_canvas->GetXQuestConfig(), editRoot);
    std::filesystem::path targetEditedPath = m_projectManager->GetEditedFilePath(relPath);

    if (XQuestEncoder::Encode(m_canvas->GetXQuestConfig(), targetEditedPath)) {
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

bool XQuestEditor::Save() {
    if (!m_isDirty) { wxMessageBox(L"Nejsou k dispozici žádné neuložené změny.", L"Info", wxOK | wxICON_INFORMATION); return true; }
    if (SilentSave()) {
        if (m_statusBar) m_statusBar->SetStatusText(L"Minihra xQuest uložena do Edited a DB.");
        wxMessageBox(L"Změny v minihře xQuest byly úspěšně uloženy!", L"Uloženo", wxOK | wxICON_INFORMATION);
        return true;
    }
    return false;
}

void XQuestEditor::RevertChanges() {
    if (!m_projectManager || !m_canvas) return;
    if (wxMessageBox(L"Obnovit původní INI soubor minihry xQuest a zahodit úpravy?", L"Obnovit", wxYES_NO | wxICON_WARNING) != wxYES) return;

    std::filesystem::path editRoot = m_projectManager->GetCurrentProject().projectRoot / "Edit";
    std::string relPath = XQuestEncoder::ResolveValidatedRelativePath(m_canvas->GetXQuestConfig(), editRoot);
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
#include "GratulaceEditor.h"
#include "RomCanvas.h"
#include "ProjectManager.h"
#include "MinigameUtils.h"
#include "GfxDecoder.h"
#include "GlobalHistory.h"
#include <wx/msgdlg.h>
#include <fstream>
#include <sstream>
#include <set>
#include <algorithm>

namespace fs = std::filesystem;

// Undo/redo command wrapping full GratulaceConfig snapshots.
class GratulaceHistoryCommand : public ICommand {
private:
    std::string m_desc;
    std::function<void()> m_undo;
    std::function<void()> m_execute;
public:
    GratulaceHistoryCommand(std::string desc, std::function<void()> undo, std::function<void()> execute)
        : m_desc(std::move(desc)), m_undo(std::move(undo)), m_execute(std::move(execute)) {}

    void Execute() override { m_execute(); }
    void Undo() override { m_undo(); }
    std::string GetModuleName() const override { return "Gratulace Editor"; }
    std::string GetDescription() const override { return m_desc; }
};

static const std::vector<std::pair<int, wxString>> kGratulaceTypes = {
    { 0, L"0 - Flappy" },
    { 1, L"1 - Ksichty" },
    { 2, L"2 - Pexeso" },
    { 3, L"3 - Hiscore (Gratulace)" },
    { 4, L"4 - Global Hiscore" },
    { 5, L"5 - Puzzle" },
    { 6, L"6 - Angličtina (Slovíčka)" },
    { 7, L"7 - Zkoušení (Opakování)" },
    { 8, L"8 - Zkoušení (Umisťování)" },
    { 9, L"9 - Adventure" },
    { 10, L"10 - Galao" },
    { 11, L"11 - Quixy" },
    { 12, L"12 - Kapky" },
    { 13, L"13 - Spustit jiné EXE" },
    { 14, L"14 - Locomotion" },
    { 15, L"15 - Omalovánky" },
    { 16, L"16 - Matematika" },
    { 17, L"17 - Atomix" },
    { 18, L"18 - Astro" },
    { 19, L"19 - Bludiště" },
    { 20, L"20 - Xixit" },
    { 21, L"21 - Básničky" },
    { 22, L"22 - Ugh" },
    { 23, L"23 - Pamatovák" },
    { 24, L"24 - Písař" },
    { 25, L"25 - Banditti" },
    { 26, L"26 - Puzzle 2" },
    { 27, L"27 - Piškvorky" },
    { 28, L"28 - Puzzle 3D" },
    { 29, L"29 - Arkanoid" },
    { 30, L"30 - xQuest" },
    { 31, L"31 - Zeměpis" },
    { 32, L"32 - Atomica" },
    { 33, L"33 - Zkoušení (Psaní)" },
    { 34, L"34 - Tapper" },
    { 35, L"35 - Dáma" },
    { 36, L"36 - Boulder Dash" },
    { 37, L"37 - Křížovka" }
};

GratulaceEditor::GratulaceEditor(RomCanvas* canvas, ProjectManager* pm, wxStatusBar* statusBar, wxStaticText* title, wxScrolledWindow* toolsPanel)
    : m_canvas(canvas), m_pm(pm), m_statusBar(statusBar), m_editorTitle(title), m_toolsPanel(toolsPanel)
{}

GratulaceEditor::~GratulaceEditor() {
    if (m_ui) { m_ui->Destroy(); m_ui = nullptr; }
}

void GratulaceEditor::UpdateTitleDirtyState() {
    if (!m_editorTitle) return;
    wxString label = m_editorTitle->GetLabel();
    if (m_isDirty) {
        if (!label.EndsWith(" *")) m_editorTitle->SetLabel(label + " *");
    }
    else if (label.EndsWith(" *")) {
        m_editorTitle->SetLabel(label.Left(label.Length() - 2));
    }
}

void GratulaceEditor::PushConfigCommand(const std::string& desc, const GratulaceConfig& before, const GratulaceConfig& after, int selBefore, int selAfter) {
    auto apply = [this](const GratulaceConfig& cfg, int sel) {
        m_config = cfg;
        m_selectedColId = sel;
        m_isDirty = true;
        UpdateTitleDirtyState();
        RefreshColList();
        SyncSelectedColToUI();
        PushConfigToCanvas();
        };
    GlobalHistory::GetInstance().AddCommand(std::make_shared<GratulaceHistoryCommand>(
        desc,
        [apply, before, selBefore]() { apply(before, selBefore); },
        [apply, after, selAfter]() { apply(after, selAfter); }
    ));
}

void GratulaceEditor::BuildUI() {
    if (!m_toolsPanel) return;
    if (m_ui) { m_ui->Destroy(); m_ui = nullptr; }

    m_ui = new P_MiniGameGratulacePanel(m_toolsPanel);

    m_ui->ChC_GameType->Clear();
    for (const auto& [val, lbl] : kGratulaceTypes) {
        m_ui->ChC_GameType->Append(lbl, reinterpret_cast<void*>(static_cast<intptr_t>(val)));
    }

    m_ui->LstB_IconsList->Bind(wxEVT_LISTBOX, &GratulaceEditor::OnColListSelected, this);
    m_ui->Btn_AddIcon->Bind(wxEVT_BUTTON, &GratulaceEditor::OnAddCol, this);
    m_ui->Btn_RemoveIcon->Bind(wxEVT_BUTTON, &GratulaceEditor::OnRemoveCol, this);
    m_ui->Btn_MoveLeft->Bind(wxEVT_BUTTON, &GratulaceEditor::OnMoveLeft, this);
    m_ui->Btn_MoveRight->Bind(wxEVT_BUTTON, &GratulaceEditor::OnMoveRight, this);
    m_ui->Btn_DeleteIcons->Bind(wxEVT_BUTTON, &GratulaceEditor::OnDeleteAllCols, this);
    m_ui->Btn_BackToRom->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { ExitEditMode(); });

    auto onSpin = [this](wxSpinEvent&) { OnPropertyChanged(); };
    m_ui->SpnCtrl_IconId->Bind(wxEVT_SPINCTRL, onSpin);
    m_ui->SpnCtrl_GfxId->Bind(wxEVT_SPINCTRL, onSpin);
    m_ui->ChC_GameType->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) { OnPropertyChanged(); });
    m_ui->ChC_Section->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) { OnPropertyChanged(); });

    for (auto node = m_toolsPanel->GetChildren().GetFirst(); node; node = node->GetNext()) {
        if (node->GetData() != m_ui) node->GetData()->Hide();
    }

    if (wxSizer* sizer = m_toolsPanel->GetSizer()) {
        sizer->Clear(false);
        sizer->Add(m_ui, 1, wxEXPAND | wxALL, 0);
        m_ui->Show();
        m_toolsPanel->Layout();
        m_toolsPanel->FitInside();
    }
}

void GratulaceEditor::EnterEditMode() {
    if (!m_canvas || !m_pm) return;
    m_isActive = true;
    m_editRoot = m_pm->GetCurrentProject().projectRoot / "Edit";
    m_cdrIssue = m_canvas->GetCurrentCdrIssue();

    std::string expectedName = m_cdrIssue.empty() ? "cdromek.ini" : "cdromek_" + m_cdrIssue + ".ini";
    m_sourceIniPath = m_pm->ResolveGameFile(expectedName);
    if (!fs::exists(m_sourceIniPath)) m_sourceIniPath = m_pm->ResolveGameFile("cdromek.ini");

    m_config = m_canvas->GetGratulaceConfig();
    m_originalConfig = m_config;
    m_isDirty = false;
    m_toolMode = 0;

    BuildUI();
    LoadIcons();
    LoadIniSections();

    if (m_ui) m_ui->Txt_ActiveFileTitle->SetLabel(wxString::Format(L"Aktivní soubor: %s", m_sourceIniPath.filename().string()));

    m_canvas->cb_OnGratulaceCanvasAction = [this](float wx, float wy, bool rc) { HandleCanvasAction(wx, wy, rc); };
    m_canvas->SetGratulaceEditMode(true);
    m_canvas->SetGratulaceToolMode(0);

    RefreshColList();
    SelectColById(m_config.cols.empty() ? -1 : m_config.cols.begin()->first);
    m_canvas->SetFocus();
}

void GratulaceEditor::ExitEditMode() {
    if (!m_isActive) return;

    if (m_isDirty) {
        if (wxMessageBox(L"Máte neuložené změny v Gratulaci. Chcete je zahodit?",
            L"Neuložené změny", wxYES_NO | wxICON_WARNING | wxNO_DEFAULT) != wxYES) return;
        m_config = m_originalConfig;
        m_isDirty = false;
        UpdateTitleDirtyState();
        if (m_canvas) m_canvas->GetGratulaceConfigMutable() = m_config;
    }

    m_isActive = false;
    if (m_canvas) {
        m_canvas->SetCursor(wxNullCursor);
        m_canvas->SetGratulaceEditMode(false);
        m_canvas->cb_OnGratulaceCanvasAction = nullptr;
    }

    if (m_ui) {
        m_ui->Hide();
        if (m_toolsPanel && m_toolsPanel->GetSizer()) m_toolsPanel->GetSizer()->Detach(m_ui);
        m_ui->Destroy();
        m_ui = nullptr;
    }

    if (cb_OnExitMinigameEdit) cb_OnExitMinigameEdit();
}

void GratulaceEditor::LoadIcons() {
    m_iconsGfx.clear();
    if (m_canvas && !m_canvas->GetGratulaceIconsGfxMutable().empty()) {
        m_iconsGfx = m_canvas->GetGratulaceIconsGfxMutable();
        return;
    }
    fs::path iconsPath = ResolveRomAssetPath("icons.gfx", m_editRoot);
    if (fs::exists(iconsPath)) {
        for (const auto& img : GfxDecoder::DecodeInRAM(iconsPath.string())) {
            m_iconsGfx.push_back(img.IsOk() ? wxBitmap(img) : wxNullBitmap);
        }
    }
}

// Populates the target section dropdown from the master INI, filtering out internal/sub-definition sections.
void GratulaceEditor::LoadIniSections() {
    if (!m_ui) return;
    m_ui->ChC_Section->Clear();

    std::set<std::string> sections = { "adventure" };
    auto isSubDef = [](const std::string& sec) {
        if (sec == "global" || sec == "mainmenu" || sec == "gratulace" || sec == "gg" || sec.rfind("locoedit", 0) == 0) return true;
        if (sec.size() > 6 && sec.rfind("puzzle", 0) == 0 && std::isdigit(static_cast<unsigned char>(sec[6]))) return true;
        if (sec.size() > 4 && sec.rfind("omal", 0) == 0 && std::isdigit(static_cast<unsigned char>(sec[4]))) return true;
        return false;
        };

    std::ifstream in(m_sourceIniPath);
    std::string line;
    while (std::getline(in, line)) {
        size_t a = line.find_first_not_of(" \t\r\n");
        if (a == std::string::npos) continue;
        line = line.substr(a, line.find_last_not_of(" \t\r\n") - a + 1);
        if (line.size() > 2 && line.front() == '[' && line.back() == ']') {
            std::string sec = line.substr(1, line.size() - 2);
            std::string low = sec;
            std::transform(low.begin(), low.end(), low.begin(), ::tolower);
            if (!isSubDef(low)) sections.insert(sec);
        }
    }
    for (const auto& [id, col] : m_config.cols) {
        if (!col.area.empty()) sections.insert(col.area);
    }
    for (const auto& s : sections) m_ui->ChC_Section->Append(wxString(s));
}

void GratulaceEditor::RefreshColList() {
    if (!m_ui) return;
    m_isUpdatingUI = true;
    m_ui->LstB_IconsList->Clear();

    int selIdx = -1, idx = 0;
    for (const auto& [id, col] : m_config.cols) {
        wxString lbl = wxString::Format(L"col%d  |  %s  (GFX:%d, Typ:%d)", id, col.area, col.gfxFrame, col.typ);
        m_ui->LstB_IconsList->Append(lbl, reinterpret_cast<void*>(static_cast<intptr_t>(id)));
        if (id == m_selectedColId) selIdx = idx;
        idx++;
    }
    if (selIdx >= 0) m_ui->LstB_IconsList->SetSelection(selIdx);
    m_ui->Btn_DeleteIcons->Enable(!m_config.cols.empty());
    m_isUpdatingUI = false;
}

void GratulaceEditor::SyncSelectedColToUI() {
    if (!m_ui) return;
    m_isUpdatingUI = true;

    auto it = m_config.cols.find(m_selectedColId);
    bool valid = (it != m_config.cols.end());

    m_ui->Btn_RemoveIcon->Enable(valid);
    m_ui->Btn_MoveLeft->Enable(valid && m_config.cols.begin()->first != m_selectedColId);
    m_ui->Btn_MoveRight->Enable(valid && m_config.cols.rbegin()->first != m_selectedColId);

    m_ui->SpnCtrl_IconId->Enable(valid);
    m_ui->SpnCtrl_GfxId->Enable(valid);
    m_ui->ChC_GameType->Enable(valid);
    m_ui->ChC_Section->Enable(valid);

    if (valid) {
        const auto& col = it->second;
        m_ui->SpnCtrl_IconId->SetValue(col.id);
        m_ui->SpnCtrl_GfxId->SetValue(col.gfxFrame);

        int typeSel = 0;
        for (unsigned int i = 0; i < m_ui->ChC_GameType->GetCount(); ++i) {
            int v = static_cast<int>(reinterpret_cast<intptr_t>(m_ui->ChC_GameType->GetClientData(i)));
            if (v == col.typ) { typeSel = static_cast<int>(i); break; }
        }
        m_ui->ChC_GameType->SetSelection(typeSel);

        int secIdx = m_ui->ChC_Section->FindString(wxString(col.area));
        if (secIdx == wxNOT_FOUND && !col.area.empty()) secIdx = m_ui->ChC_Section->Append(wxString(col.area));
        if (secIdx != wxNOT_FOUND) m_ui->ChC_Section->SetSelection(secIdx);

        UpdateIconPreview(col.gfxFrame);
    }
    else {
        m_ui->Bmp_IconPreview->SetBitmap(wxNullBitmap);
    }

    m_isUpdatingUI = false;
}

void GratulaceEditor::UpdateIconPreview(int gfxFrame) {
    if (!m_ui) return;
    if (gfxFrame >= 0 && gfxFrame < static_cast<int>(m_iconsGfx.size()) && m_iconsGfx[gfxFrame].IsOk())
        m_ui->Bmp_IconPreview->SetBitmap(m_iconsGfx[gfxFrame]);
    else
        m_ui->Bmp_IconPreview->SetBitmap(wxNullBitmap);
    m_ui->WP_IconPanel->Layout();
}

void GratulaceEditor::OnColListSelected(wxCommandEvent&) {
    if (m_isUpdatingUI || !m_ui) return;
    int sel = m_ui->LstB_IconsList->GetSelection();
    if (sel != wxNOT_FOUND) {
        SelectColById(static_cast<int>(reinterpret_cast<intptr_t>(m_ui->LstB_IconsList->GetClientData(sel))));
    }
}

void GratulaceEditor::SelectColById(int colId) {
    m_selectedColId = colId;
    RefreshColList();
    SyncSelectedColToUI();
    PushConfigToCanvas();
}

void GratulaceEditor::OnPropertyChanged() {
    if (m_isUpdatingUI || !m_ui) return;
    auto it = m_config.cols.find(m_selectedColId);
    if (it == m_config.cols.end()) return;

    GratulaceConfig beforeCfg = m_config;
    int oldSel = m_selectedColId;

    int newId = m_ui->SpnCtrl_IconId->GetValue();
    if (newId != m_selectedColId) {
        if (m_config.cols.count(newId)) {
            wxMessageBox(wxString::Format(L"Sloupec col%d již existuje!", newId), L"Chyba", wxOK | wxICON_WARNING);
            m_isUpdatingUI = true;
            m_ui->SpnCtrl_IconId->SetValue(m_selectedColId);
            m_isUpdatingUI = false;
            return;
        }
        GratulaceCol moved = it->second;
        moved.id = newId;
        m_config.cols.erase(it);
        m_config.cols[newId] = moved;
        m_selectedColId = newId;
        it = m_config.cols.find(m_selectedColId);
    }

    it->second.gfxFrame = m_ui->SpnCtrl_GfxId->GetValue();
    it->second.area = m_ui->ChC_Section->GetStringSelection().ToStdString();

    int typeIdx = m_ui->ChC_GameType->GetSelection();
    if (typeIdx != wxNOT_FOUND) {
        it->second.typ = static_cast<int>(reinterpret_cast<intptr_t>(m_ui->ChC_GameType->GetClientData(typeIdx)));
    }

    UpdateIconPreview(it->second.gfxFrame);
    m_isDirty = true;
    UpdateTitleDirtyState();
    RefreshColList();
    PushConfigToCanvas();
    PushConfigCommand("Úprava sloupce col" + std::to_string(m_selectedColId), beforeCfg, m_config, oldSel, m_selectedColId);
}

void GratulaceEditor::OnAddCol(wxCommandEvent&) { AddCol(); }
void GratulaceEditor::OnRemoveCol(wxCommandEvent&) { DeleteSelectedCol(); }
void GratulaceEditor::OnMoveLeft(wxCommandEvent&) { MoveSelectedCol(-1); }
void GratulaceEditor::OnMoveRight(wxCommandEvent&) { MoveSelectedCol(1); }

void GratulaceEditor::AddCol() {
    GratulaceConfig beforeCfg = m_config;
    int oldSel = m_selectedColId;

    int nextId = 1;
    while (m_config.cols.count(nextId)) nextId++;

    GratulaceCol col;
    col.id = nextId;
    col.gfxFrame = 0;
    col.typ = 0;
    col.area = "flappy";

    m_config.cols[nextId] = col;
    m_isDirty = true;
    UpdateTitleDirtyState();
    SelectColById(nextId);
    PushConfigCommand("Přidání sloupce col" + std::to_string(nextId), beforeCfg, m_config, oldSel, nextId);
}

void GratulaceEditor::DeleteSelectedCol() {
    if (m_selectedColId < 0 || !m_config.cols.count(m_selectedColId)) return;
    GratulaceConfig beforeCfg = m_config;
    int oldSel = m_selectedColId;

    m_config.cols.erase(m_selectedColId);
    m_selectedColId = m_config.cols.empty() ? -1 : m_config.cols.begin()->first;
    m_isDirty = true;
    UpdateTitleDirtyState();
    RefreshColList();
    SyncSelectedColToUI();
    PushConfigToCanvas();
    PushConfigCommand("Smazání sloupce col" + std::to_string(oldSel), beforeCfg, m_config, oldSel, m_selectedColId);
}

// Swaps the selected column's payload with its adjacent left/right neighbor while keeping column IDs in order.
void GratulaceEditor::MoveSelectedCol(int delta) {
    if (m_selectedColId < 0) return;
    auto it = m_config.cols.find(m_selectedColId);
    if (it == m_config.cols.end()) return;

    auto targetIt = it;
    if (delta < 0) {
        if (it == m_config.cols.begin()) return;
        --targetIt;
    }
    else {
        ++targetIt;
        if (targetIt == m_config.cols.end()) return;
    }

    GratulaceConfig beforeCfg = m_config;
    int oldSel = m_selectedColId;
    int targetId = targetIt->first;

    GratulaceCol tmp = it->second;
    it->second = targetIt->second;
    it->second.id = it->first;
    targetIt->second = tmp;
    targetIt->second.id = targetId;

    m_selectedColId = targetId;
    m_isDirty = true;
    UpdateTitleDirtyState();
    RefreshColList();
    SyncSelectedColToUI();
    PushConfigToCanvas();
    PushConfigCommand("Posun sloupce col" + std::to_string(oldSel), beforeCfg, m_config, oldSel, m_selectedColId);
}

void GratulaceEditor::OnDeleteAllCols(wxCommandEvent&) {
    if (m_config.cols.empty()) return;
    if (wxMessageBox(L"Opravdu smazat VŠECHNY sloupce z [gratulace]?", L"Smazat vše", wxYES_NO | wxICON_WARNING) != wxYES) return;

    GratulaceConfig beforeCfg = m_config;
    int oldSel = m_selectedColId;
    m_config.cols.clear();
    m_selectedColId = -1;
    m_isDirty = true;
    UpdateTitleDirtyState();
    RefreshColList();
    SyncSelectedColToUI();
    PushConfigToCanvas();
    PushConfigCommand("Smazání všech sloupců Gratulace", beforeCfg, m_config, oldSel, -1);
}

void GratulaceEditor::SetToolMode(int mode) {
    m_toolMode = (mode == 2) ? 2 : 0;
    if (m_canvas) m_canvas->SetCursor(m_toolMode == 2 ? wxCursor(wxCURSOR_CROSS) : wxNullCursor);
    PushConfigToCanvas();
}

void GratulaceEditor::RevertChanges() {
    if (!m_pm || !m_canvas) return;
    if (wxMessageBox(L"Opravdu chcete obnovit původní nastavení Gratulace a zahodit úpravy?",
        L"Obnovit původní soubor", wxYES_NO | wxICON_WARNING) != wxYES) return;

    std::string fname = m_sourceIniPath.empty() ? "cdromek.ini" : m_sourceIniPath.filename().string();
    std::string relPath = "Exported-cdromek.res/" + fname;
    m_pm->ClearIniModifications(relPath);

    fs::path editedPath = m_pm->GetEditedFilePath(relPath);
    if (fs::exists(editedPath)) {
        std::error_code ec;
        fs::remove(editedPath, ec);
    }

    GlobalHistory::GetInstance().ClearHistory();
    m_canvas->SetSelectedMazeIndex(m_canvas->GetSelectedMazeIndex());

    m_config = m_canvas->GetGratulaceConfig();
    m_originalConfig = m_config;
    m_selectedColId = m_config.cols.empty() ? -1 : m_config.cols.begin()->first;
    m_isDirty = false;
    UpdateTitleDirtyState();
    RefreshColList();
    SyncSelectedColToUI();
    PushConfigToCanvas();
}

bool GratulaceEditor::SilentSave() {
    if (!m_pm || !m_canvas) return false;
    if (!m_isDirty) return true;

    std::string fname = m_sourceIniPath.empty() ? "cdromek.ini" : m_sourceIniPath.filename().string();
    std::string relPath = "Exported-" + m_pm->GetCurrentProject().primaryGameRes + "/" + fname;
    fs::path srcPath = m_pm->ResolveGameFile(fname);
    fs::path editedPath = m_pm->GetEditedFilePath(relPath);

    if (!GratulaceEncoder::Save(m_config, srcPath, editedPath)) return false;

    std::ifstream in(editedPath, std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    m_pm->SaveIniModification(relPath, ss.str());

    m_originalConfig = m_config;
    m_isDirty = false;
    UpdateTitleDirtyState();
    return true;
}

bool GratulaceEditor::Save() {
    if (!m_isDirty) {
        wxMessageBox(L"Nejsou k dispozici žádné neuložené změny.", L"Info", wxOK | wxICON_INFORMATION);
        return true;
    }
    if (SilentSave()) {
        if (m_statusBar) m_statusBar->SetStatusText(L"Gratulace byla úspěšně uložena.");
        wxMessageBox(L"Změny v Gratulaci byly úspěšně uloženy!", L"Uloženo", wxOK | wxICON_INFORMATION);
        return true;
    }
    wxMessageBox(L"Uložení [gratulace] selhalo!", L"Chyba", wxOK | wxICON_ERROR);
    return false;
}

void GratulaceEditor::PushConfigToCanvas() {
    if (!m_canvas) return;
    m_canvas->GetGratulaceConfigMutable() = m_config;
    m_canvas->SetGratulaceToolMode(m_toolMode);
    m_canvas->SetGratulaceSelectedInspectorItem(m_selectedColId >= 0 ? ("col_" + std::to_string(m_selectedColId)) : "none");
    m_canvas->Refresh(false);
    if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
}

void GratulaceEditor::HandleCanvasAction(float worldX, float worldY, bool isRightClick) {
    if (isRightClick) { SelectColById(-1); return; }
    if (m_toolMode == 2) { AddCol(); return; }

    int numIcons = static_cast<int>(m_config.cols.size());
    if (numIcons == 0) return;

    double startX = 20.0 + 35.0 + 110.0;
    double iconsAreaW = (760.0 - 70.0) - 110.0;
    double cellW = std::min(80.0, iconsAreaW / numIcons);

    int hitId = -1;
    int i = 0;
    for (const auto& [id, col] : m_config.cols) {
        double dx = startX + i * cellW;
        if (worldX >= dx && worldX <= dx + cellW && worldY >= 50.0 && worldY <= 520.0) {
            hitId = id;
            break;
        }
        i++;
    }
    SelectColById(hitId);
}
#include "MainMenuEditor.h"
#include "RomCanvas.h"
#include "ProjectManager.h"
#include "MinigameUtils.h"
#include "GfxDecoder.h"
#include "TxfEncoder.h"
#include "TxfCanvas.h"
#include "GlobalHistory.h"
#include <wx/msgdlg.h>
#include <wx/strconv.h>
#include <fstream>
#include <set>
#include <algorithm>
#include <cmath>
#include <sstream>

namespace fs = std::filesystem;

// Undo/redo command wrapping full MainMenuConfig snapshots.
class MainMenuHistoryCommand : public ICommand {
private:
    std::string m_desc;
    std::function<void()> m_undo;
    std::function<void()> m_execute;
public:
    MainMenuHistoryCommand(std::string desc, std::function<void()> undo, std::function<void()> execute)
        : m_desc(std::move(desc)), m_undo(std::move(undo)), m_execute(std::move(execute)) {}

    void Execute() override { m_execute(); }
    void Undo() override { m_undo(); }
    std::string GetModuleName() const override { return "MainMenu Editor"; }
    std::string GetDescription() const override { return m_desc; }
};

static const std::vector<wxString> kMainMenuTypes = {
    L"0 - Flappy", L"1 - Ksichty", L"2 - Pexeso", L"3 - Hiscore (Gratulace)",
    L"4 - Global Hiscore", L"5 - Puzzle", L"6 - Angličtina (Slovíčka)",
    L"7 - Zkoušení (Opakování)", L"8 - Zkoušení (Umisťování)", L"9 - Adventure",
    L"10 - Galao", L"11 - Quixy", L"12 - Kapky", L"13 - Spustit jiné EXE",
    L"14 - Locomotion", L"15 - Omalovánky", L"16 - Matematika"
};

MainMenuEditor::MainMenuEditor(RomCanvas* canvas, ProjectManager* pm, wxStatusBar* statusBar, wxStaticText* title, wxScrolledWindow* toolsPanel)
    : m_canvas(canvas), m_pm(pm), m_statusBar(statusBar), m_editorTitle(title), m_toolsPanel(toolsPanel)
{}

MainMenuEditor::~MainMenuEditor() {
    if (m_ui) { m_ui->Destroy(); m_ui = nullptr; }
}

void MainMenuEditor::UpdateTitleDirtyState() {
    if (!m_editorTitle) return;
    wxString label = m_editorTitle->GetLabel();
    if (m_isDirty) {
        if (!label.EndsWith(" *")) m_editorTitle->SetLabel(label + " *");
    }
    else if (label.EndsWith(" *")) {
        m_editorTitle->SetLabel(label.Left(label.Length() - 2));
    }
}

void MainMenuEditor::PushConfigCommand(const std::string& desc, const MainMenuConfig& before, const MainMenuConfig& after, int selBefore, int selAfter) {
    auto apply = [this](const MainMenuConfig& cfg, int sel) {
        m_config = cfg;
        m_selectedIconId = sel;
        m_isDirty = true;
        UpdateTitleDirtyState();
        RefreshIconList();
        SyncSelectedIconToUI();
        PushConfigToCanvas();
        };
    GlobalHistory::GetInstance().AddCommand(std::make_shared<MainMenuHistoryCommand>(
        desc,
        [apply, before, selBefore]() { apply(before, selBefore); },
        [apply, after, selAfter]() { apply(after, selAfter); }
    ));
}

void MainMenuEditor::BuildUI() {
    if (!m_toolsPanel) return;
    if (m_ui) { m_ui->Destroy(); m_ui = nullptr; }

    m_ui = new P_MiniGameMainMenuPanel(m_toolsPanel);
    m_ui->ChC_GameType->Clear();
    for (const auto& t : kMainMenuTypes) m_ui->ChC_GameType->Append(t);

    m_ui->LstB_IconsList->Bind(wxEVT_LISTBOX, &MainMenuEditor::OnIconListSelected, this);
    m_ui->Btn_AddIcon->Bind(wxEVT_BUTTON, &MainMenuEditor::OnAddIcon, this);
    m_ui->Btn_RemoveIcon->Bind(wxEVT_BUTTON, &MainMenuEditor::OnRemoveIcon, this);
    m_ui->Btn_DeleteIcons->Bind(wxEVT_BUTTON, &MainMenuEditor::OnDeleteAllIcons, this);
    m_ui->Btn_AddText->Bind(wxEVT_BUTTON, &MainMenuEditor::OnAddText, this);
    m_ui->Btn_BackToRom->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { ExitEditMode(); });

    auto onSpin = [this](wxSpinEvent&) { OnPropertyChanged(); };
    m_ui->SpnCtrl_IconId->Bind(wxEVT_SPINCTRL, onSpin);
    m_ui->SpnCtrl_GfxId->Bind(wxEVT_SPINCTRL, onSpin);
    m_ui->SpnCtrl_XPos->Bind(wxEVT_SPINCTRL, onSpin);
    m_ui->SpnCtrl_YPos->Bind(wxEVT_SPINCTRL, onSpin);
    m_ui->SpnCtrl_TextId->Bind(wxEVT_SPINCTRL, onSpin);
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

void MainMenuEditor::EnterEditMode() {
    if (!m_canvas || !m_pm) return;
    m_isActive = true;
    m_editRoot = m_pm->GetCurrentProject().projectRoot / "Edit";
    m_cdrIssue = m_canvas->GetCurrentCdrIssue();

    std::string expectedName = m_cdrIssue.empty() ? "cdromek.ini" : "cdromek_" + m_cdrIssue + ".ini";
    m_sourceIniPath = m_pm->ResolveGameFile(expectedName);
    if (!fs::exists(m_sourceIniPath)) m_sourceIniPath = m_pm->ResolveGameFile("cdromek.ini");
    m_destIniPath = m_editRoot / "Edited" / m_sourceIniPath.filename();

    m_config = m_canvas->GetMainMenuConfig();
    m_originalConfig = m_config;
    m_isDirty = false;
    m_toolMode = 0;

    BuildUI();
    LoadTxfAndIcons();
    LoadIniSections();

    if (m_ui) m_ui->Txt_ActiveFileTitle->SetLabel(wxString::Format(L"Aktivní soubor: %s", m_sourceIniPath.filename().string()));

    m_canvas->cb_OnMainMenuCanvasAction = [this](float wx, float wy, bool rc, bool drag) { HandleCanvasAction(wx, wy, rc, drag); };
    m_canvas->cb_OnMainMenuCanvasMouseUp = [this](float wx, float wy) { HandleCanvasMouseUp(wx, wy); };
    m_canvas->cb_OnMainMenuDrawOverlay = [this](wxGraphicsContext* gc) { DrawOverlay(gc); };
    m_canvas->SetMainMenuEditMode(true);
    m_canvas->SetMainMenuToolMode(0);

    RefreshIconList();
    SelectIconById(m_config.icons.empty() ? -1 : m_config.icons.begin()->first);
}

void MainMenuEditor::ExitEditMode() {
    if (!m_isActive) return;

    if (m_isDirty) {
        if (wxMessageBox(L"Máte neuložené změny v Hlavním menu. Chcete je zahodit?",
            L"Neuložené změny", wxYES_NO | wxICON_WARNING | wxNO_DEFAULT) != wxYES) return;
        m_config = m_originalConfig;
        m_isDirty = false;
        UpdateTitleDirtyState();
        if (m_canvas) m_canvas->GetMainMenuConfigMutable() = m_config;
    }

    m_isActive = false;
    if (m_canvas) {
        m_canvas->SetCursor(wxNullCursor);
        m_canvas->SetMainMenuEditMode(false);
        m_canvas->cb_OnMainMenuCanvasAction = nullptr;
        m_canvas->cb_OnMainMenuCanvasMouseUp = nullptr;
        m_canvas->cb_OnMainMenuDrawOverlay = nullptr;
    }

    if (m_ui) {
        m_ui->Hide();
        if (m_toolsPanel && m_toolsPanel->GetSizer()) m_toolsPanel->GetSizer()->Detach(m_ui);
        m_ui->Destroy();
        m_ui = nullptr;
    }

    if (cb_OnExitMinigameEdit) cb_OnExitMinigameEdit();
}

void MainMenuEditor::LoadTxfAndIcons() {
    m_iconsGfx.clear();

    if (m_canvas && !m_canvas->GetMainMenuIconsGfxMutable().empty()) {
        m_iconsGfx = m_canvas->GetMainMenuIconsGfxMutable();
    }
    else {
        fs::path iconsPath = m_pm->ResolveGameFile("icons.gfx");
        if (fs::exists(iconsPath)) {
            for (const auto& img : GfxDecoder::DecodeInRAM(iconsPath.string())) {
                m_iconsGfx.push_back(img.IsOk() ? wxBitmap(img) : wxNullBitmap);
            }
        }
    }

    m_txfOrigPath = m_pm->ResolveGameFile("texts.txf");
    m_txfEditedPath = m_editRoot / "Edited" / "texts.txf";
    fs::path activeTxf = fs::exists(m_txfEditedPath) ? m_txfEditedPath : m_txfOrigPath;
    bool isRo = m_pm && m_pm->GetCurrentProject().isRomanian;
    if (fs::exists(activeTxf)) m_txfScene = TxfDecoder::Decode(activeTxf, isRo);
}

void MainMenuEditor::LoadIniSections() {
    if (!m_ui) return;
    m_ui->ChC_Section->Clear();

    std::set<std::string> sections = { "adventure", "gg", "gratulace" };
    auto isSubDef = [](const std::string& sec) {
        if (sec == "global" || sec == "mainmenu" || sec.rfind("locoedit", 0) == 0) return true;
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
    for (const auto& [id, ic] : m_config.icons) {
        if (!ic.area.empty()) sections.insert(ic.area);
    }
    for (const auto& s : sections) m_ui->ChC_Section->Append(wxString(s));
}

wxString MainMenuEditor::LookupTxfText(int textId) const {
    if (textId < 0) return L"";
    for (const auto& e : m_txfScene.entries) {
        if (e.id == textId) {
            wxString s;
            if (m_txfScene.isV42) s = wxString::FromUTF8(e.rawText.c_str());
            else {
                wxCSConv conv(wxFONTENCODING_CP1250);
                s = wxString(e.rawText.c_str(), conv);
                if (s.IsEmpty()) s = wxString::From8BitData(e.rawText.c_str());
            }
            s.Replace("\n", " ");
            s.Replace("\r", "");
            return s;
        }
    }
    return L"";
}

int MainMenuEditor::FindNextFreeTxfId(int startHint) const {
    std::set<int> used;
    for (const auto& e : m_txfScene.entries) used.insert(e.id);
    int candidate = std::max(1, startHint);
    while (used.count(candidate)) candidate++;
    return candidate;
}

void MainMenuEditor::RefreshIconList() {
    if (!m_ui) return;
    m_isUpdatingUI = true;
    m_ui->LstB_IconsList->Clear();
    int selIdx = -1, idx = 0;
    for (const auto& [id, ic] : m_config.icons) {
        wxString lbl = wxString::Format(L"ico%d  |  %s  (X:%d, Y:%d)", id, ic.area, ic.xPos, ic.yPos);
        m_ui->LstB_IconsList->Append(lbl, reinterpret_cast<void*>(static_cast<intptr_t>(id)));
        if (id == m_selectedIconId) selIdx = idx;
        idx++;
    }
    if (selIdx >= 0) m_ui->LstB_IconsList->SetSelection(selIdx);
    m_isUpdatingUI = false;
}

void MainMenuEditor::SyncSelectedIconToUI() {
    if (!m_ui) return;
    m_isUpdatingUI = true;

    auto it = m_config.icons.find(m_selectedIconId);
    bool valid = (it != m_config.icons.end());

    m_ui->SpnCtrl_IconId->Enable(valid);
    m_ui->SpnCtrl_GfxId->Enable(valid);
    m_ui->SpnCtrl_XPos->Enable(valid);
    m_ui->SpnCtrl_YPos->Enable(valid);
    m_ui->TxtCtrl_IconText->SetEditable(valid);
    m_ui->SpnCtrl_TextId->Enable(valid);
    m_ui->Btn_AddText->Enable(valid);
    m_ui->ChC_GameType->Enable(valid);
    m_ui->ChC_Section->Enable(valid);

    if (valid) {
        const auto& ic = it->second;
        m_ui->SpnCtrl_IconId->SetValue(ic.id);
        m_ui->SpnCtrl_GfxId->SetValue(ic.gfxFrame);
        m_ui->SpnCtrl_XPos->SetValue(ic.xPos);
        m_ui->SpnCtrl_YPos->SetValue(ic.yPos);
        m_ui->SpnCtrl_TextId->SetValue(std::max(0, ic.textId));
        m_ui->TxtCtrl_IconText->ChangeValue(LookupTxfText(ic.textId));

        m_ui->ChC_GameType->SetSelection((ic.type >= 0 && ic.type < static_cast<int>(m_ui->ChC_GameType->GetCount())) ? ic.type : 0);

        int secIdx = m_ui->ChC_Section->FindString(wxString(ic.area));
        if (secIdx == wxNOT_FOUND && !ic.area.empty()) secIdx = m_ui->ChC_Section->Append(wxString(ic.area));
        if (secIdx != wxNOT_FOUND) m_ui->ChC_Section->SetSelection(secIdx);

        UpdateIconPreview(ic.gfxFrame);
    }
    else {
        m_ui->TxtCtrl_IconText->ChangeValue("");
        m_ui->Bmp_IconPreview->SetBitmap(wxNullBitmap);
    }

    m_isUpdatingUI = false;
}

void MainMenuEditor::UpdateIconPreview(int gfxFrame) {
    if (!m_ui) return;
    if (gfxFrame >= 0 && gfxFrame < static_cast<int>(m_iconsGfx.size()) && m_iconsGfx[gfxFrame].IsOk())
        m_ui->Bmp_IconPreview->SetBitmap(m_iconsGfx[gfxFrame]);
    else
        m_ui->Bmp_IconPreview->SetBitmap(wxNullBitmap);
    m_ui->WP_IconPanel->Layout();
}

void MainMenuEditor::OnIconListSelected(wxCommandEvent&) {
    if (m_isUpdatingUI || !m_ui) return;
    int sel = m_ui->LstB_IconsList->GetSelection();
    if (sel != wxNOT_FOUND) {
        SelectIconById(static_cast<int>(reinterpret_cast<intptr_t>(m_ui->LstB_IconsList->GetClientData(sel))));
    }
}

void MainMenuEditor::SelectIconById(int iconId) {
    m_selectedIconId = iconId;
    RefreshIconList();
    SyncSelectedIconToUI();
    PushConfigToCanvas();
}

// Draws the optional 100px / 50px icon placement grid overlay.
void MainMenuEditor::DrawOverlay(wxGraphicsContext* gc) {
    if (!gc || !m_canvas || !m_canvas->GetMainMenuShowGrid()) return;
    int mult = m_config.gridMult > 0 ? m_config.gridMult : 100;
    double offX = 145.0 - mult;
    double offY = 125.0 - mult;

    gc->SetPen(wxPen(wxColour(255, 255, 255, 40), 1, wxPENSTYLE_SOLID));
    wxGraphicsPath gp = gc->CreatePath();
    for (int gx = 0; gx <= 16; ++gx) {
        double x = gx * mult + offX;
        if (x >= 0 && x <= 800) { gp.MoveToPoint(x, 0); gp.AddLineToPoint(x, 600); }
    }
    for (int gy = 0; gy <= 12; ++gy) {
        double y = gy * mult + offY;
        if (y >= 0 && y <= 600) { gp.MoveToPoint(0, y); gp.AddLineToPoint(800, y); }
    }
    gc->StrokePath(gp);
}

void MainMenuEditor::OnPropertyChanged() {
    if (m_isUpdatingUI || !m_ui) return;
    auto it = m_config.icons.find(m_selectedIconId);
    if (it == m_config.icons.end()) return;

    MainMenuConfig beforeCfg = m_config;
    int oldSel = m_selectedIconId;

    int newId = m_ui->SpnCtrl_IconId->GetValue();
    if (newId != m_selectedIconId) {
        if (m_config.icons.count(newId)) {
            wxMessageBox(wxString::Format(L"Ikona s ID %d již existuje!", newId), L"Chyba", wxOK | wxICON_WARNING);
            m_isUpdatingUI = true;
            m_ui->SpnCtrl_IconId->SetValue(m_selectedIconId);
            m_isUpdatingUI = false;
            return;
        }
        MainMenuIcon moved = it->second;
        moved.id = newId;
        m_config.icons.erase(it);
        m_config.icons[newId] = moved;
        m_selectedIconId = newId;
        it = m_config.icons.find(m_selectedIconId);
    }

    it->second.gfxFrame = m_ui->SpnCtrl_GfxId->GetValue();
    it->second.xPos = m_ui->SpnCtrl_XPos->GetValue();
    it->second.yPos = m_ui->SpnCtrl_YPos->GetValue();
    it->second.textId = m_ui->SpnCtrl_TextId->GetValue();
    it->second.type = m_ui->ChC_GameType->GetSelection();
    it->second.area = m_ui->ChC_Section->GetStringSelection().ToStdString();

    m_isUpdatingUI = true;
    m_ui->TxtCtrl_IconText->ChangeValue(LookupTxfText(it->second.textId));
    m_isUpdatingUI = false;

    UpdateIconPreview(it->second.gfxFrame);
    m_isDirty = true;
    UpdateTitleDirtyState();
    RefreshIconList();
    PushConfigToCanvas();
    PushConfigCommand("Úprava vlastností ikony ico" + std::to_string(m_selectedIconId), beforeCfg, m_config, oldSel, m_selectedIconId);
}

void MainMenuEditor::OnAddText(wxCommandEvent&) {
    if (!m_ui || m_selectedIconId < 0) return;
    auto it = m_config.icons.find(m_selectedIconId);
    if (it == m_config.icons.end()) return;

    wxString newText = m_ui->TxtCtrl_IconText->GetValue().Trim(true).Trim(false);
    if (newText.IsEmpty()) {
        wxMessageBox(L"Nejprve zadejte text do pole 'Text ikony'!", L"Upozornění", wxOK | wxICON_WARNING);
        return;
    }

    int maxMenuTextId = 199;
    for (const auto& [id, ic] : m_config.icons) if (ic.textId > maxMenuTextId) maxMenuTextId = ic.textId;
    int newTextId = FindNextFreeTxfId(maxMenuTextId + 1);

    if (!fs::exists(m_txfEditedPath) && fs::exists(m_txfOrigPath)) {
        fs::create_directories(m_txfEditedPath.parent_path());
        fs::copy_file(m_txfOrigPath, m_txfEditedPath, fs::copy_options::overwrite_existing);
    }

    UiEntry uiEntry;
    uiEntry.originalId = newTextId;
    uiEntry.partIndex = 0;
    uiEntry.decodedText = newText;
    uiEntry.translatedText = newText;
    uiEntry.animTrigger = 0;
    uiEntry.isEdited = true;
    uiEntry.isNewInjection = true;

    if (TxfEncoder::Save(m_txfEditedPath, { uiEntry })) {
        if (m_pm) m_pm->SaveTxfTranslation("texts.txf", newTextId, 0, std::string(newText.ToUTF8().data()), 0, "", true);
        TxfEntry te;
        te.id = newTextId;
        te.partIndex = 0;
        te.rawText = std::string(newText.ToUTF8().data());
        m_txfScene.entries.push_back(te);

        MainMenuConfig beforeCfg = m_config;
        it->second.textId = newTextId;
        m_isUpdatingUI = true;
        m_ui->SpnCtrl_TextId->SetValue(newTextId);
        m_isUpdatingUI = false;

        m_isDirty = true;
        UpdateTitleDirtyState();
        PushConfigToCanvas();
        PushConfigCommand("Přiřazení nového textu (ID " + std::to_string(newTextId) + ")", beforeCfg, m_config, m_selectedIconId, m_selectedIconId);
        if (m_statusBar) m_statusBar->SetStatusText(wxString::Format(L"Nový text uložen pod ID %d do texts.txf.", newTextId));
    }
    else {
        wxMessageBox(L"Nepodařilo se zapsat nový text do texts.txf!", L"Chyba", wxOK | wxICON_ERROR);
    }
}

void MainMenuEditor::OnAddIcon(wxCommandEvent&) { AddIconAt(1, 1); }
void MainMenuEditor::OnRemoveIcon(wxCommandEvent&) { DeleteSelectedIcon(); }

void MainMenuEditor::OnDeleteAllIcons(wxCommandEvent&) {
    if (m_config.icons.empty()) return;
    if (wxMessageBox(L"Opravdu smazat VŠECHNY ikony z [mainmenu]?", L"Smazat vše", wxYES_NO | wxICON_WARNING) != wxYES) return;

    MainMenuConfig beforeCfg = m_config;
    int oldSel = m_selectedIconId;
    m_config.icons.clear();
    m_selectedIconId = -1;
    m_isDirty = true;
    UpdateTitleDirtyState();
    RefreshIconList();
    SyncSelectedIconToUI();
    PushConfigToCanvas();
    PushConfigCommand("Smazání všech ikon", beforeCfg, m_config, oldSel, -1);
}

void MainMenuEditor::AddIconAt(int gridX, int gridY) {
    MainMenuConfig beforeCfg = m_config;
    int oldSel = m_selectedIconId;

    int nextId = 1;
    while (m_config.icons.count(nextId)) nextId++;

    MainMenuIcon ic;
    ic.id = nextId;
    ic.gfxFrame = 0;
    ic.xPos = std::max(0, gridX);
    ic.yPos = std::max(0, gridY);
    ic.textId = 200;
    ic.type = 0;
    ic.area = "flappy";

    m_config.icons[nextId] = ic;
    m_isDirty = true;
    UpdateTitleDirtyState();
    SelectIconById(nextId);
    PushConfigCommand("Přidání ikony ico" + std::to_string(nextId), beforeCfg, m_config, oldSel, nextId);
}

void MainMenuEditor::DeleteSelectedIcon() {
    if (m_selectedIconId < 0) return;
    MainMenuConfig beforeCfg = m_config;
    int oldSel = m_selectedIconId;

    m_config.icons.erase(m_selectedIconId);
    m_selectedIconId = m_config.icons.empty() ? -1 : m_config.icons.begin()->first;
    m_isDirty = true;
    UpdateTitleDirtyState();
    RefreshIconList();
    SyncSelectedIconToUI();
    PushConfigToCanvas();
    PushConfigCommand("Smazání ikony ico" + std::to_string(oldSel), beforeCfg, m_config, oldSel, m_selectedIconId);
}

void MainMenuEditor::MoveSelectedIconToGrid(int gridX, int gridY) {
    auto it = m_config.icons.find(m_selectedIconId);
    if (it == m_config.icons.end()) return;
    it->second.xPos = std::max(0, gridX);
    it->second.yPos = std::max(0, gridY);
    m_isDirty = true;
    UpdateTitleDirtyState();
    SyncSelectedIconToUI();
    RefreshIconList();
    PushConfigToCanvas();
}

void MainMenuEditor::SetToolMode(int mode) {
    m_toolMode = (mode == 2) ? 2 : 0;
    if (m_canvas) m_canvas->SetCursor(m_toolMode == 2 ? wxCursor(wxCURSOR_CROSS) : wxNullCursor);
    PushConfigToCanvas();
}

void MainMenuEditor::ToggleGrid() {
    if (m_canvas) m_canvas->SetMainMenuShowGrid(!m_canvas->GetMainMenuShowGrid());
}

void MainMenuEditor::ToggleSnap() {
    if (m_canvas) m_canvas->SetMainMenuSnapToGrid(!m_canvas->IsMainMenuSnapEnabled());
}

void MainMenuEditor::RevertChanges() {
    if (!m_pm || !m_canvas) return;
    if (wxMessageBox(L"Opravdu chcete obnovit původní nastavení Hlavního menu a zahodit úpravy?",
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

    m_config = m_canvas->GetMainMenuConfig();
    m_originalConfig = m_config;
    m_selectedIconId = m_config.icons.empty() ? -1 : m_config.icons.begin()->first;
    m_canvas->SetMainMenuSelectedId(m_selectedIconId);

    m_isDirty = false;
    UpdateTitleDirtyState();
    RefreshIconList();
    SyncSelectedIconToUI();
    if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
    m_canvas->Refresh(false);
}

bool MainMenuEditor::SilentSave() {
    if (!m_pm || !m_canvas) return false;
    if (!m_isDirty) return true;

    std::string fname = m_sourceIniPath.empty() ? "cdromek.ini" : m_sourceIniPath.filename().string();
    std::string relPath = "Exported-" + m_pm->GetCurrentProject().primaryGameRes + "/" + fname;
    fs::path srcPath = m_pm->ResolveGameFile(fname);
    fs::path editedPath = m_pm->GetEditedFilePath(relPath);

    if (!MainMenuEncoder::Save(m_config, srcPath, editedPath)) return false;

    std::ifstream in(editedPath, std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    m_pm->SaveIniModification(relPath, ss.str());

    m_originalConfig = m_config;
    m_isDirty = false;
    UpdateTitleDirtyState();
    return true;
}

bool MainMenuEditor::Save() {
    if (!m_isDirty) {
        wxMessageBox(L"Nejsou k dispozici žádné neuložené změny.", L"Info", wxOK | wxICON_INFORMATION);
        return true;
    }
    if (SilentSave()) {
        if (m_statusBar) m_statusBar->SetStatusText(L"Hlavní menu bylo úspěšně uloženo.");
        wxMessageBox(L"Změny v Hlavním menu byly úspěšně uloženy!", L"Uloženo", wxOK | wxICON_INFORMATION);
        return true;
    }
    wxMessageBox(L"Uložení [mainmenu] selhalo!", L"Chyba", wxOK | wxICON_ERROR);
    return false;
}

void MainMenuEditor::PushConfigToCanvas() {
    if (!m_canvas) return;
    m_canvas->GetMainMenuConfigMutable() = m_config;
    m_canvas->GetMainMenuIconsGfxMutable() = m_iconsGfx;
    m_canvas->GetTxfSceneMutable() = m_txfScene;
    m_canvas->SetMainMenuToolMode(m_toolMode);
    m_canvas->SetMainMenuSelectedId(m_selectedIconId);
    m_canvas->Refresh(false);
    if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
}

void MainMenuEditor::HandleCanvasAction(float worldX, float worldY, bool isRightClick, bool isDrag) {
    if (isRightClick) { SelectIconById(-1); return; }

    int mult = m_config.gridMult > 0 ? m_config.gridMult : 100;
    double offX = 145.0 - mult;
    double offY = 125.0 - mult;

    if (m_toolMode == 2 && !isDrag) {
        int gx = std::max(0, static_cast<int>(std::round((worldX - offX - 50.0) / mult)));
        int gy = std::max(0, static_cast<int>(std::round((worldY - offY - 50.0) / mult)));
        AddIconAt(gx, gy);
        return;
    }

    if (!isDrag) {
        int hitId = -1;
        for (const auto& [id, ic] : m_config.icons) {
            double dx = ic.xPos * mult + offX;
            double dy = ic.yPos * mult + offY;
            double w = (ic.gfxFrame >= 0 && ic.gfxFrame < static_cast<int>(m_iconsGfx.size()) && m_iconsGfx[ic.gfxFrame].IsOk()) ? m_iconsGfx[ic.gfxFrame].GetWidth() : 100.0;
            double h = (ic.gfxFrame >= 0 && ic.gfxFrame < static_cast<int>(m_iconsGfx.size()) && m_iconsGfx[ic.gfxFrame].IsOk()) ? m_iconsGfx[ic.gfxFrame].GetHeight() : 100.0;
            if (worldX >= dx && worldX <= dx + w && worldY >= dy && worldY <= dy + h) {
                hitId = id;
                break;
            }
        }

        if (hitId >= 0) {
            SelectIconById(hitId);
            m_isMovingDrag = true;
            m_configBeforeDrag = m_config;
        }
        else {
            SelectIconById(-1);
        }
        return;
    }

    if (m_isMovingDrag && m_selectedIconId >= 0 && m_config.icons.count(m_selectedIconId)) {
        int gx = static_cast<int>(std::round((worldX - offX - 50.0) / mult));
        int gy = static_cast<int>(std::round((worldY - offY - 50.0) / mult));
        if (gx != m_config.icons[m_selectedIconId].xPos || gy != m_config.icons[m_selectedIconId].yPos) {
            MoveSelectedIconToGrid(gx, gy);
        }
    }
}

void MainMenuEditor::HandleCanvasMouseUp(float, float) {
    if (m_isMovingDrag && m_selectedIconId >= 0) {
        m_isMovingDrag = false;
        if (m_configBeforeDrag.icons.count(m_selectedIconId) && m_config.icons.count(m_selectedIconId)) {
            const auto& oldIc = m_configBeforeDrag.icons[m_selectedIconId];
            const auto& newIc = m_config.icons[m_selectedIconId];
            if (oldIc.xPos != newIc.xPos || oldIc.yPos != newIc.yPos) {
                PushConfigCommand("Posun ikony ico" + std::to_string(m_selectedIconId),
                    m_configBeforeDrag, m_config, m_selectedIconId, m_selectedIconId);
            }
        }
    }
}
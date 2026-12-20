#include "MainMenu2Editor.h"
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
#include <sstream>
#include <set>
#include <algorithm>

namespace fs = std::filesystem;

// Undo/redo command wrapping full MainMenu2Config snapshots.
class MainMenu2HistoryCommand : public ICommand {
private:
    std::string m_desc;
    std::function<void()> m_undo;
    std::function<void()> m_execute;
public:
    MainMenu2HistoryCommand(std::string desc, std::function<void()> undo, std::function<void()> execute)
        : m_desc(std::move(desc)), m_undo(std::move(undo)), m_execute(std::move(execute)) {}

    void Execute() override { m_execute(); }
    void Undo() override { m_undo(); }
    std::string GetModuleName() const override { return "MainMenu 2 Editor"; }
    std::string GetDescription() const override { return m_desc; }
};

static const std::vector<std::pair<int, wxString>> kMainMenu2Types = {
    { -2, L"-2 - Submenu (Puzzle)" },
    { -1, L"-1 - Submenu" },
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

MainMenu2Editor::MainMenu2Editor(RomCanvas* canvas, ProjectManager* pm, wxStatusBar* statusBar, wxStaticText* title, wxScrolledWindow* toolsPanel)
    : m_canvas(canvas), m_pm(pm), m_statusBar(statusBar), m_editorTitle(title), m_toolsPanel(toolsPanel)
{}

MainMenu2Editor::~MainMenu2Editor() {
    if (m_ui) { m_ui->Destroy(); m_ui = nullptr; }
}

std::string MainMenu2Editor::GetActiveGroupKey() const {
    switch (m_selectedScreen) {
    case 1: return "kn";
    case 2: return "ku";
    case 3: return "la";
    case 4: return "sk";
    default: return "";
    }
}

void MainMenu2Editor::UpdateTitleDirtyState() {
    if (!m_editorTitle) return;
    wxString label = m_editorTitle->GetLabel();
    if (m_isDirty) {
        if (!label.EndsWith(" *")) m_editorTitle->SetLabel(label + " *");
    }
    else if (label.EndsWith(" *")) {
        m_editorTitle->SetLabel(label.Left(label.Length() - 2));
    }
}

void MainMenu2Editor::PushConfigCommand(const std::string& desc, const MainMenu2Config& before, const MainMenu2Config& after, int scrBefore, int scrAfter, int selBefore, int selAfter) {
    auto apply = [this](const MainMenu2Config& cfg, int scr, int sel) {
        m_config = cfg;
        m_selectedScreen = scr;
        m_selectedIconId = sel;
        m_isDirty = true;
        UpdateTitleDirtyState();
        if (m_ui) {
            m_isUpdatingUI = true;
            m_ui->ChC_RoomSelect->SetSelection(m_selectedScreen);
            m_isUpdatingUI = false;
        }
        RefreshIconList();
        SyncSelectedIconToUI();
        PushConfigToCanvas();
        };
    GlobalHistory::GetInstance().AddCommand(std::make_shared<MainMenu2HistoryCommand>(
        desc,
        [apply, before, scrBefore, selBefore]() { apply(before, scrBefore, selBefore); },
        [apply, after, scrAfter, selAfter]() { apply(after, scrAfter, selAfter); }
    ));
}

void MainMenu2Editor::BuildUI() {
    if (!m_toolsPanel) return;
    if (m_ui) { m_ui->Destroy(); m_ui = nullptr; }

    m_ui = new P_MiniGameMainMenu2Panel(m_toolsPanel);
    m_ui->SpnCtrl_TextId->SetRange(-1, 9999);
    m_ui->SpnCtrl_DescriptionId->SetRange(-1, 9999);

    m_ui->ChC_GameType->Clear();
    for (const auto& [val, lbl] : kMainMenu2Types) {
        m_ui->ChC_GameType->Append(lbl, reinterpret_cast<void*>(static_cast<intptr_t>(val)));
    }

    m_ui->ChC_RoomSelect->Bind(wxEVT_CHOICE, &MainMenu2Editor::OnRoomChanged, this);
    m_ui->LstB_IconsList->Bind(wxEVT_LISTBOX, &MainMenu2Editor::OnIconListSelected, this);
    m_ui->Btn_AddIcon->Bind(wxEVT_BUTTON, &MainMenu2Editor::OnAddIcon, this);
    m_ui->Btn_RemoveIcon->Bind(wxEVT_BUTTON, &MainMenu2Editor::OnRemoveIcon, this);
    m_ui->Btn_MoveUp->Bind(wxEVT_BUTTON, &MainMenu2Editor::OnMoveUp, this);
    m_ui->Btn_MoveDown->Bind(wxEVT_BUTTON, &MainMenu2Editor::OnMoveDown, this);
    m_ui->Btn_DeleteIcons->Bind(wxEVT_BUTTON, &MainMenu2Editor::OnDeleteAllIcons, this);
    m_ui->Btn_AddText->Bind(wxEVT_BUTTON, &MainMenu2Editor::OnAddTitleText, this);
    m_ui->Btn_AddDescription->Bind(wxEVT_BUTTON, &MainMenu2Editor::OnAddDescText, this);
    m_ui->Btn_BackToRom->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { ExitEditMode(); });

    auto onSpin = [this](wxSpinEvent&) { OnPropertyChanged(); };
    m_ui->SpnCtrl_IconId->Bind(wxEVT_SPINCTRL, onSpin);
    m_ui->SpnCtrl_GfxId->Bind(wxEVT_SPINCTRL, onSpin);
    m_ui->SpnCtrl_TextId->Bind(wxEVT_SPINCTRL, onSpin);
    m_ui->SpnCtrl_DescriptionId->Bind(wxEVT_SPINCTRL, onSpin);
    m_ui->ChC_GameType->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) { OnPropertyChanged(); });
    m_ui->ChC_Section->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) { OnPropertyChanged(); });
    m_ui->ChcB_Choose1->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent&) { OnPropertyChanged(); });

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

void MainMenu2Editor::EnterEditMode() {
    if (!m_canvas || !m_pm) return;
    m_isActive = true;
    m_editRoot = m_pm->GetCurrentProject().projectRoot / "Edit";
    m_cdrIssue = m_canvas->GetCurrentCdrIssue();

    std::string expectedName = m_cdrIssue.empty() ? "cdromek.ini" : "cdromek_" + m_cdrIssue + ".ini";
    m_sourceIniPath = ResolveRomAssetPath(expectedName, m_editRoot);
    if (!fs::exists(m_sourceIniPath)) m_sourceIniPath = ResolveRomAssetPath("cdromek.ini", m_editRoot);

    m_config = m_canvas->GetMainMenu2Config();
    m_originalConfig = m_config;
    m_selectedScreen = m_canvas->GetMainMenu2SelectedScreen();
    m_selectedIconId = -1;
    m_isDirty = false;
    m_toolMode = 0;

    BuildUI();
    LoadTxfAndIcons();
    LoadIniSections();

    if (m_ui) {
        m_ui->Txt_ActiveFileTitle->SetLabel(wxString::Format(L"Aktivní soubor: %s", m_sourceIniPath.filename().string()));
        m_isUpdatingUI = true;
        m_ui->ChC_RoomSelect->SetSelection(m_selectedScreen);
        m_isUpdatingUI = false;
    }

    m_canvas->cb_OnMainMenu2CanvasAction = [this](float wx, float wy, bool rc) { HandleCanvasAction(wx, wy, rc); };
    m_canvas->SetMainMenu2EditMode(true);
    m_canvas->SetMainMenu2ToolMode(0);

    SelectRoom(m_selectedScreen);
    m_canvas->SetFocus();
}

void MainMenu2Editor::ExitEditMode() {
    if (!m_isActive) return;

    if (m_isDirty) {
        if (wxMessageBox(L"Máte neuložené změny v Hlavním menu 2. Chcete je zahodit?",
            L"Neuložené změny", wxYES_NO | wxICON_WARNING | wxNO_DEFAULT) != wxYES) return;
        m_config = m_originalConfig;
        m_isDirty = false;
        UpdateTitleDirtyState();
        if (m_canvas) m_canvas->GetMainMenu2ConfigMutable() = m_config;
    }

    m_isActive = false;
    if (m_canvas) {
        m_canvas->SetCursor(wxNullCursor);
        m_canvas->SetMainMenu2EditMode(false);
        m_canvas->cb_OnMainMenu2CanvasAction = nullptr;
    }

    if (m_ui) {
        m_ui->Hide();
        if (m_toolsPanel && m_toolsPanel->GetSizer()) m_toolsPanel->GetSizer()->Detach(m_ui);
        m_ui->Destroy();
        m_ui = nullptr;
    }

    if (cb_OnExitMinigameEdit) cb_OnExitMinigameEdit();
}

void MainMenu2Editor::LoadTxfAndIcons() {
    m_iconsGfx.clear();

    if (m_canvas && !m_canvas->GetMainMenu2IconsGfxMutable().empty()) {
        m_iconsGfx = m_canvas->GetMainMenu2IconsGfxMutable();
    }
    else {
        fs::path iconsPath = ResolveRomAssetPath("icons.gfx", m_editRoot);
        if (fs::exists(iconsPath)) {
            for (const auto& img : GfxDecoder::DecodeInRAM(iconsPath.string())) {
                m_iconsGfx.push_back(img.IsOk() ? wxBitmap(img) : wxNullBitmap);
            }
        }
    }

    m_txfOrigPath = ResolveRomAssetPath("texts.txf", m_editRoot);
    m_txfEditedPath = m_editRoot / "Edited" / "texts.txf";
    fs::path activeTxf = fs::exists(m_txfEditedPath) ? m_txfEditedPath : m_txfOrigPath;
    bool isRo = m_pm && m_pm->GetCurrentProject().isRomanian;
    if (fs::exists(activeTxf)) m_txfScene = TxfDecoder::Decode(activeTxf, isRo);
}

void MainMenu2Editor::LoadIniSections() {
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
    for (const auto& [gKey, grp] : m_config.groups) {
        for (const auto& [id, ic] : grp.icons) {
            if (!ic.area.empty()) sections.insert(ic.area);
        }
    }
    for (const auto& s : sections) m_ui->ChC_Section->Append(wxString(s));
}

wxString MainMenu2Editor::LookupTxfText(int textId) const {
    if (textId < 0) return L"";
    for (const auto& e : m_txfScene.entries) {
        if (e.id == textId) {
            wxString s = m_txfScene.isV42
                ? wxString::FromUTF8(e.rawText.c_str())
                : wxString(e.rawText.c_str(), wxCSConv(wxFONTENCODING_CP1250));
            if (s.IsEmpty()) s = wxString::From8BitData(e.rawText.c_str());
            s.Replace("\n", " ");
            s.Replace("\r", "");
            return s;
        }
    }
    return L"";
}

int MainMenu2Editor::FindNextFreeTxfId(int startHint) const {
    std::set<int> used;
    for (const auto& e : m_txfScene.entries) used.insert(e.id);
    int candidate = std::max(1, startHint);
    while (used.count(candidate)) candidate++;
    return candidate;
}

void MainMenu2Editor::OnRoomChanged(wxCommandEvent&) {
    if (m_isUpdatingUI || !m_ui) return;
    SelectRoom(m_ui->ChC_RoomSelect->GetSelection());
}

void MainMenu2Editor::SelectRoom(int screenIndex) {
    m_selectedScreen = std::clamp(screenIndex, 0, 4);
    if (m_ui) {
        m_isUpdatingUI = true;
        m_ui->ChC_RoomSelect->SetSelection(m_selectedScreen);
        m_isUpdatingUI = false;
    }

    std::string grpKey = GetActiveGroupKey();
    if (!grpKey.empty() && !m_config.groups[grpKey].icons.empty()) {
        m_selectedIconId = m_config.groups[grpKey].icons.begin()->first;
    }
    else {
        m_selectedIconId = -1;
    }

    RefreshIconList();
    SyncSelectedIconToUI();
    PushConfigToCanvas();
}

void MainMenu2Editor::RefreshIconList() {
    if (!m_ui) return;
    m_isUpdatingUI = true;
    m_ui->LstB_IconsList->Clear();

    std::string grpKey = GetActiveGroupKey();
    bool inRoom = !grpKey.empty();
    m_ui->Btn_AddIcon->Enable(inRoom);
    m_ui->Btn_DeleteIcons->Enable(inRoom && !m_config.groups[grpKey].icons.empty());

    if (inRoom) {
        int selIdx = -1, idx = 0;
        for (const auto& [id, ic] : m_config.groups[grpKey].icons) {
            wxString lbl = wxString::Format(L"%s%d  |  %s  (GFX:%d)", grpKey, id, ic.area, ic.gfxFrame);
            m_ui->LstB_IconsList->Append(lbl, reinterpret_cast<void*>(static_cast<intptr_t>(id)));
            if (id == m_selectedIconId) selIdx = idx;
            idx++;
        }
        if (selIdx >= 0) m_ui->LstB_IconsList->SetSelection(selIdx);
    }
    else {
        // Hub (Screen 0): list all icons across all 4 rooms
        const std::vector<std::pair<int, std::string>> rooms = {
            { 1, "kn" },{ 2, "ku" },{ 3, "la" },{ 4, "sk" }
        };
        for (const auto& [scrIdx, rKey] : rooms) {
            auto it = m_config.groups.find(rKey);
            if (it == m_config.groups.end()) continue;
            for (const auto& [id, ic] : it->second.icons) {
                wxString lbl = wxString::Format(L"[%s] %s%d  |  %s  (GFX:%d)", rKey, rKey, id, ic.area, ic.gfxFrame);
                intptr_t packed = (static_cast<intptr_t>(scrIdx) << 16) | (id & 0xFFFF);
                m_ui->LstB_IconsList->Append(lbl, reinterpret_cast<void*>(packed));
            }
        }
    }

    m_isUpdatingUI = false;
}

void MainMenu2Editor::SyncSelectedIconToUI() {
    if (!m_ui) return;
    m_isUpdatingUI = true;

    std::string grpKey = GetActiveGroupKey();
    bool valid = (!grpKey.empty() && m_config.groups[grpKey].icons.count(m_selectedIconId) > 0);

    m_ui->Btn_RemoveIcon->Enable(valid);
    m_ui->Btn_MoveUp->Enable(valid && m_config.groups[grpKey].icons.begin()->first != m_selectedIconId);
    m_ui->Btn_MoveDown->Enable(valid && m_config.groups[grpKey].icons.rbegin()->first != m_selectedIconId);

    m_ui->SpnCtrl_IconId->Enable(valid);
    m_ui->SpnCtrl_GfxId->Enable(valid);
    m_ui->TxtCtrl_IconText->SetEditable(valid);
    m_ui->SpnCtrl_TextId->Enable(valid);
    m_ui->Btn_AddText->Enable(valid);
    m_ui->TxtCtrl_Description->SetEditable(valid);
    m_ui->SpnCtrl_DescriptionId->Enable(valid);
    m_ui->Btn_AddDescription->Enable(valid);
    m_ui->ChC_GameType->Enable(valid);
    m_ui->ChC_Section->Enable(valid);
    m_ui->ChcB_Choose1->Enable(valid);

    if (valid) {
        const auto& ic = m_config.groups[grpKey].icons.at(m_selectedIconId);
        m_ui->SpnCtrl_IconId->SetValue(ic.id);
        m_ui->SpnCtrl_GfxId->SetValue(ic.gfxFrame);
        m_ui->SpnCtrl_TextId->SetValue(ic.titleId);
        m_ui->TxtCtrl_IconText->ChangeValue(LookupTxfText(ic.titleId));
        m_ui->SpnCtrl_DescriptionId->SetValue(ic.textId);
        m_ui->TxtCtrl_Description->ChangeValue(LookupTxfText(ic.textId));
        m_ui->ChcB_Choose1->SetValue(ic.choose != 0);

        int typeSel = 0;
        for (unsigned int i = 0; i < m_ui->ChC_GameType->GetCount(); ++i) {
            int v = static_cast<int>(reinterpret_cast<intptr_t>(m_ui->ChC_GameType->GetClientData(i)));
            if (v == ic.type) { typeSel = static_cast<int>(i); break; }
        }
        m_ui->ChC_GameType->SetSelection(typeSel);

        int secIdx = m_ui->ChC_Section->FindString(wxString(ic.area));
        if (secIdx == wxNOT_FOUND && !ic.area.empty()) secIdx = m_ui->ChC_Section->Append(wxString(ic.area));
        if (secIdx != wxNOT_FOUND) m_ui->ChC_Section->SetSelection(secIdx);

        UpdateIconPreview(ic.gfxFrame);
    }
    else {
        m_ui->TxtCtrl_IconText->ChangeValue("");
        m_ui->TxtCtrl_Description->ChangeValue("");
        m_ui->Bmp_IconPreview->SetBitmap(wxNullBitmap);
    }

    m_isUpdatingUI = false;
}

void MainMenu2Editor::UpdateIconPreview(int gfxFrame) {
    if (!m_ui) return;
    if (gfxFrame >= 0 && gfxFrame < static_cast<int>(m_iconsGfx.size()) && m_iconsGfx[gfxFrame].IsOk())
        m_ui->Bmp_IconPreview->SetBitmap(m_iconsGfx[gfxFrame]);
    else
        m_ui->Bmp_IconPreview->SetBitmap(wxNullBitmap);
    m_ui->WP_IconPanel->Layout();
}

void MainMenu2Editor::OnIconListSelected(wxCommandEvent&) {
    if (m_isUpdatingUI || !m_ui) return;
    int sel = m_ui->LstB_IconsList->GetSelection();
    if (sel == wxNOT_FOUND) return;

    intptr_t data = reinterpret_cast<intptr_t>(m_ui->LstB_IconsList->GetClientData(sel));
    if (m_selectedScreen == 0) {
        int targetScreen = static_cast<int>((data >> 16) & 0xFFFF);
        int targetId = static_cast<int>(data & 0xFFFF);
        SelectRoom(targetScreen);
        SelectIconById(targetId);
    }
    else {
        SelectIconById(static_cast<int>(data));
    }
}

void MainMenu2Editor::SelectIconById(int iconId) {
    m_selectedIconId = iconId;
    RefreshIconList();
    SyncSelectedIconToUI();
    PushConfigToCanvas();
}

void MainMenu2Editor::OnPropertyChanged() {
    if (m_isUpdatingUI || !m_ui) return;
    std::string grpKey = GetActiveGroupKey();
    if (grpKey.empty()) return;
    auto& icons = m_config.groups[grpKey].icons;
    auto it = icons.find(m_selectedIconId);
    if (it == icons.end()) return;

    MainMenu2Config beforeCfg = m_config;
    int oldSel = m_selectedIconId;

    int newId = m_ui->SpnCtrl_IconId->GetValue();
    if (newId != m_selectedIconId) {
        if (icons.count(newId)) {
            wxMessageBox(wxString::Format(L"Ikona %s%d již existuje!", grpKey, newId), L"Chyba", wxOK | wxICON_WARNING);
            m_isUpdatingUI = true;
            m_ui->SpnCtrl_IconId->SetValue(m_selectedIconId);
            m_isUpdatingUI = false;
            return;
        }
        MainMenu2Icon moved = it->second;
        moved.id = newId;
        icons.erase(it);
        icons[newId] = moved;
        m_selectedIconId = newId;
        it = icons.find(m_selectedIconId);
    }

    it->second.gfxFrame = m_ui->SpnCtrl_GfxId->GetValue();
    it->second.titleId = m_ui->SpnCtrl_TextId->GetValue();
    it->second.textId = m_ui->SpnCtrl_DescriptionId->GetValue();
    it->second.choose = m_ui->ChcB_Choose1->GetValue() ? 1 : 0;
    it->second.area = m_ui->ChC_Section->GetStringSelection().ToStdString();

    int typeIdx = m_ui->ChC_GameType->GetSelection();
    if (typeIdx != wxNOT_FOUND) {
        it->second.type = static_cast<int>(reinterpret_cast<intptr_t>(m_ui->ChC_GameType->GetClientData(typeIdx)));
    }

    m_isUpdatingUI = true;
    m_ui->TxtCtrl_IconText->ChangeValue(LookupTxfText(it->second.titleId));
    m_ui->TxtCtrl_Description->ChangeValue(LookupTxfText(it->second.textId));
    m_isUpdatingUI = false;

    UpdateIconPreview(it->second.gfxFrame);
    m_isDirty = true;
    UpdateTitleDirtyState();
    RefreshIconList();
    PushConfigToCanvas();
    PushConfigCommand("Úprava vlastností " + grpKey + std::to_string(m_selectedIconId), beforeCfg, m_config, m_selectedScreen, m_selectedScreen, oldSel, m_selectedIconId);
}

static bool InjectNewTxfText(
    const wxString& newText, int newTextId,
    const fs::path& txfOrigPath, const fs::path& txfEditedPath,
    TxfScene& txfScene, ProjectManager* pm)
{
    if (!fs::exists(txfEditedPath) && fs::exists(txfOrigPath)) {
        fs::create_directories(txfEditedPath.parent_path());
        fs::copy_file(txfOrigPath, txfEditedPath, fs::copy_options::overwrite_existing);
    }

    UiEntry uiEntry;
    uiEntry.originalId = newTextId;
    uiEntry.partIndex = 0;
    uiEntry.decodedText = newText;
    uiEntry.translatedText = newText;
    uiEntry.animTrigger = 0;
    uiEntry.isEdited = true;
    uiEntry.isNewInjection = true;

    if (!TxfEncoder::Save(txfEditedPath, { uiEntry })) return false;
    if (pm) pm->SaveTxfTranslation("texts.txf", newTextId, 0, std::string(newText.ToUTF8().data()), 0, "", true);

    TxfEntry te;
    te.id = newTextId;
    te.partIndex = 0;
    te.rawText = std::string(newText.ToUTF8().data());
    txfScene.entries.push_back(te);
    return true;
}

void MainMenu2Editor::OnAddTitleText(wxCommandEvent&) {
    std::string grpKey = GetActiveGroupKey();
    if (!m_ui || grpKey.empty() || !m_config.groups[grpKey].icons.count(m_selectedIconId)) return;

    wxString newText = m_ui->TxtCtrl_IconText->GetValue().Trim(true).Trim(false);
    if (newText.IsEmpty()) {
        wxMessageBox(L"Nejprve zadejte text do pole 'Nadpis ikony'!", L"Upozornění", wxOK | wxICON_WARNING);
        return;
    }

    int newId = FindNextFreeTxfId(1000);
    if (InjectNewTxfText(newText, newId, m_txfOrigPath, m_txfEditedPath, m_txfScene, m_pm)) {
        MainMenu2Config beforeCfg = m_config;
        m_config.groups[grpKey].icons[m_selectedIconId].titleId = newId;
        m_isUpdatingUI = true;
        m_ui->SpnCtrl_TextId->SetValue(newId);
        m_isUpdatingUI = false;
        m_isDirty = true;
        UpdateTitleDirtyState();
        PushConfigToCanvas();
        PushConfigCommand("Přidání nadpisu (TXF " + std::to_string(newId) + ")", beforeCfg, m_config, m_selectedScreen, m_selectedScreen, m_selectedIconId, m_selectedIconId);
        if (m_statusBar) m_statusBar->SetStatusText(wxString::Format(L"Nový nadpis uložen pod ID %d do texts.txf.", newId));
    }
    else {
        wxMessageBox(L"Nepodařilo se zapsat nadpis do texts.txf!", L"Chyba", wxOK | wxICON_ERROR);
    }
}

void MainMenu2Editor::OnAddDescText(wxCommandEvent&) {
    std::string grpKey = GetActiveGroupKey();
    if (!m_ui || grpKey.empty() || !m_config.groups[grpKey].icons.count(m_selectedIconId)) return;

    wxString newText = m_ui->TxtCtrl_Description->GetValue().Trim(true).Trim(false);
    if (newText.IsEmpty()) {
        wxMessageBox(L"Nejprve zadejte text do pole 'Popis minihry'!", L"Upozornění", wxOK | wxICON_WARNING);
        return;
    }

    int newId = FindNextFreeTxfId(1000);
    if (InjectNewTxfText(newText, newId, m_txfOrigPath, m_txfEditedPath, m_txfScene, m_pm)) {
        MainMenu2Config beforeCfg = m_config;
        m_config.groups[grpKey].icons[m_selectedIconId].textId = newId;
        m_isUpdatingUI = true;
        m_ui->SpnCtrl_DescriptionId->SetValue(newId);
        m_isUpdatingUI = false;
        m_isDirty = true;
        UpdateTitleDirtyState();
        PushConfigToCanvas();
        PushConfigCommand("Přidání popisu (TXF " + std::to_string(newId) + ")", beforeCfg, m_config, m_selectedScreen, m_selectedScreen, m_selectedIconId, m_selectedIconId);
        if (m_statusBar) m_statusBar->SetStatusText(wxString::Format(L"Nový popis uložen pod ID %d do texts.txf.", newId));
    }
    else {
        wxMessageBox(L"Nepodařilo se zapsat popis do texts.txf!", L"Chyba", wxOK | wxICON_ERROR);
    }
}

void MainMenu2Editor::OnAddIcon(wxCommandEvent&) { AddIcon(); }
void MainMenu2Editor::OnRemoveIcon(wxCommandEvent&) { DeleteSelectedIcon(); }
void MainMenu2Editor::OnMoveUp(wxCommandEvent&) { MoveSelectedIcon(-1); }
void MainMenu2Editor::OnMoveDown(wxCommandEvent&) { MoveSelectedIcon(1); }

void MainMenu2Editor::AddIcon() {
    std::string grpKey = GetActiveGroupKey();
    if (grpKey.empty()) {
        wxMessageBox(L"Nejprve vyberte místnost (kn, ku, la nebo sk)!", L"Info", wxOK | wxICON_INFORMATION);
        return;
    }

    MainMenu2Config beforeCfg = m_config;
    int oldSel = m_selectedIconId;

    auto& icons = m_config.groups[grpKey].icons;
    int nextId = 1;
    while (icons.count(nextId)) nextId++;

    MainMenu2Icon ic;
    ic.id = nextId;
    ic.gfxFrame = 0;
    ic.titleId = 200;
    ic.textId = -1;
    ic.type = 0;
    ic.choose = 0;
    ic.area = "flappy";

    icons[nextId] = ic;
    m_isDirty = true;
    UpdateTitleDirtyState();
    SelectIconById(nextId);
    PushConfigCommand("Přidání ikony " + grpKey + std::to_string(nextId), beforeCfg, m_config, m_selectedScreen, m_selectedScreen, oldSel, nextId);
}

void MainMenu2Editor::DeleteSelectedIcon() {
    std::string grpKey = GetActiveGroupKey();
    if (grpKey.empty() || m_selectedIconId < 0) return;

    auto& icons = m_config.groups[grpKey].icons;
    if (!icons.count(m_selectedIconId)) return;

    MainMenu2Config beforeCfg = m_config;
    int oldSel = m_selectedIconId;

    icons.erase(m_selectedIconId);
    m_selectedIconId = icons.empty() ? -1 : icons.begin()->first;
    m_isDirty = true;
    UpdateTitleDirtyState();
    RefreshIconList();
    SyncSelectedIconToUI();
    PushConfigToCanvas();
    PushConfigCommand("Smazání ikony " + grpKey + std::to_string(oldSel), beforeCfg, m_config, m_selectedScreen, m_selectedScreen, oldSel, m_selectedIconId);
}

void MainMenu2Editor::MoveSelectedIcon(int delta) {
    std::string grpKey = GetActiveGroupKey();
    if (grpKey.empty() || m_selectedIconId < 0) return;

    auto& icons = m_config.groups[grpKey].icons;
    auto it = icons.find(m_selectedIconId);
    if (it == icons.end()) return;

    auto targetIt = it;
    if (delta < 0) {
        if (it == icons.begin()) return;
        --targetIt;
    }
    else {
        ++targetIt;
        if (targetIt == icons.end()) return;
    }

    MainMenu2Config beforeCfg = m_config;
    int oldSel = m_selectedIconId;
    int targetId = targetIt->first;

    // Swap icon payloads while keeping IDs sorted
    MainMenu2Icon tmp = it->second;
    it->second = targetIt->second;
    it->second.id = it->first;
    targetIt->second = tmp;
    targetIt->second.id = targetId;

    m_selectedIconId = targetId;
    m_isDirty = true;
    UpdateTitleDirtyState();
    RefreshIconList();
    SyncSelectedIconToUI();
    PushConfigToCanvas();
    PushConfigCommand("Posun ikony " + grpKey + std::to_string(oldSel), beforeCfg, m_config, m_selectedScreen, m_selectedScreen, oldSel, m_selectedIconId);
}

void MainMenu2Editor::OnDeleteAllIcons(wxCommandEvent&) {
    std::string grpKey = GetActiveGroupKey();
    if (grpKey.empty() || m_config.groups[grpKey].icons.empty()) return;

    if (wxMessageBox(L"Opravdu smazat VŠECHNY ikony v této místnosti?", L"Smazat vše", wxYES_NO | wxICON_WARNING) != wxYES) return;

    MainMenu2Config beforeCfg = m_config;
    int oldSel = m_selectedIconId;

    m_config.groups[grpKey].icons.clear();
    m_selectedIconId = -1;
    m_isDirty = true;
    UpdateTitleDirtyState();
    RefreshIconList();
    SyncSelectedIconToUI();
    PushConfigToCanvas();
    PushConfigCommand("Smazání všech ikon v místnosti " + grpKey, beforeCfg, m_config, m_selectedScreen, m_selectedScreen, oldSel, -1);
}

void MainMenu2Editor::SetToolMode(int mode) {
    m_toolMode = (mode == 2) ? 2 : 0;
    if (m_canvas) m_canvas->SetCursor(m_toolMode == 2 ? wxCursor(wxCURSOR_CROSS) : wxNullCursor);
    PushConfigToCanvas();
}

void MainMenu2Editor::RevertChanges() {
    if (!m_pm || !m_canvas) return;
    if (wxMessageBox(L"Opravdu chcete obnovit původní nastavení Hlavního menu 2 a zahodit úpravy?",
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

    m_config = m_canvas->GetMainMenu2Config();
    m_originalConfig = m_config;
    m_isDirty = false;
    UpdateTitleDirtyState();
    SelectRoom(m_selectedScreen);
    if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
    m_canvas->Refresh(false);
}

bool MainMenu2Editor::SilentSave() {
    if (!m_pm || !m_canvas) return false;
    if (!m_isDirty) return true;

    std::string fname = m_sourceIniPath.empty() ? "cdromek.ini" : m_sourceIniPath.filename().string();
    std::string relPath = "Exported-cdromek.res/" + fname;
    fs::path origPath = m_pm->GetOriginalFilePath(relPath);
    fs::path editedPath = m_pm->GetEditedFilePath(relPath);

    fs::path srcPath = fs::exists(editedPath) ? editedPath : origPath;
    if (!MainMenu2Encoder::Save(m_config, srcPath, editedPath)) return false;

    std::ifstream in(editedPath, std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    m_pm->SaveIniModification(relPath, ss.str());

    m_originalConfig = m_config;
    m_isDirty = false;
    UpdateTitleDirtyState();
    return true;
}

bool MainMenu2Editor::Save() {
    if (!m_isDirty) {
        wxMessageBox(L"Nejsou k dispozici žádné neuložené změny.", L"Info", wxOK | wxICON_INFORMATION);
        return true;
    }
    if (SilentSave()) {
        if (m_statusBar) m_statusBar->SetStatusText(L"Hlavní menu 2 bylo úspěšně uloženo.");
        wxMessageBox(L"Změny v Hlavním menu 2 byly úspěšně uloženy!", L"Uloženo", wxOK | wxICON_INFORMATION);
        return true;
    }
    wxMessageBox(L"Uložení [mainmenu] selhalo!", L"Chyba", wxOK | wxICON_ERROR);
    return false;
}

void MainMenu2Editor::PushConfigToCanvas() {
    if (!m_canvas) return;
    m_canvas->GetMainMenu2ConfigMutable() = m_config;
    m_canvas->GetTxfSceneMutable() = m_txfScene;
    m_canvas->SetMainMenu2SelectedScreen(m_selectedScreen);
    m_canvas->SetMainMenu2ToolMode(m_toolMode);

    std::string grpKey = GetActiveGroupKey();
    std::string selStr = (!grpKey.empty() && m_selectedIconId >= 0) ? (grpKey + "_" + std::to_string(m_selectedIconId)) : "none";
    m_canvas->SetMainMenu2SelectedInspectorItem(selStr);
    m_canvas->Refresh(false);
    if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
}

void MainMenu2Editor::HandleCanvasAction(float worldX, float worldY, bool isRightClick) {
    if (isRightClick) {
        SelectIconById(-1);
        return;
    }

    // Hub (0): click a room CBX polygon to enter that room
    if (m_selectedScreen == 0) {
        int cbxId = m_canvas ? m_canvas->HitTestCbxPolygon(worldX, worldY) : -1;
        if (cbxId == 6) SelectRoom(1);      // kn
        else if (cbxId == 4) SelectRoom(2); // ku
        else if (cbxId == 5) SelectRoom(3); // la
        else if (cbxId == 3) SelectRoom(4); // sk
        return;
    }

    // Submenu (1–4)
    if (m_toolMode == 2) {
        AddIcon();
        return;
    }

    int hitId = m_canvas ? m_canvas->HitTestMainMenu2Row(worldX, worldY) : -1;
    SelectIconById(hitId);
}
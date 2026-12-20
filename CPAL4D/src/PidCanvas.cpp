#include "PidCanvas.h"
#include <wx/sizer.h>
#include <wx/colordlg.h>
#include <wx/choicdlg.h>
#include "GlobalHistory.h"

// Generic lambda-backed undo/redo command for PID character ID, color, font, and row additions.
class PidChangeCommand : public ICommand {
private:
    std::function<void()> m_undo;
    std::function<void()> m_execute;
    std::string m_desc;

public:
    PidChangeCommand(std::string desc, std::function<void()> undo, std::function<void()> execute)
        : m_desc(std::move(desc)), m_undo(std::move(undo)), m_execute(std::move(execute)) {}

    void Execute() override { m_execute(); }
    void Undo() override { m_undo(); }
    std::string GetModuleName() const override { return "PID Editor"; }
    std::string GetDescription() const override { return m_desc; }
};

// Maps known Centauri CDROMEK speaker/character IDs (0..48) to their Czech display names.
wxString PidGetCharacterName(int type) {
    switch (type) {
    case 0: return "Fifinka (0)";
    case 1: return "Myšpulín (1)";
    case 2: return "Pinďa (2)";
    case 3: return "Bobík (3)";
    case 4: return "Tim (4)";
    case 15: return "Tapetář (15)";
    case 16: return "Tělocvikář (16)";
    case 17: return "Naštvaná Fifinka (17)";
    case 18: return "Prodavač na nádraží (18)";
    case 19: return "Lupič hub (19)";
    case 20: return "Lupička hub (20)";
    case 21: return "Slečna Lucie (21)";
    case 22: return "Výpravčí (22)";
    case 23: return "Všichni (Čtyřlístek) (23)";
    case 24: return "Kamarád (chovatel Lucky) (24)";
    case 25: return "Lucka (Ovce) (25)";
    case 26: return "Ufon (26)";
    case 27: return "Ufonka (27)";
    case 28: return "TV Hlasatel (28)";
    case 29: return "Bobík / Čtyřlístek (29)";
    case 30: return "Přednosta stanice (30)";
    case 31: return "Výpravčí (31)";
    case 32: return "Rytíř 1 (32)";
    case 33: return "Rytíř 2 (33)";
    case 34: return "Rytíř 3 (34)";
    case 35: return "Rytíř 4 (35)";
    case 36: return "Kastelán na hradě";
    case 37: return "Čtyřlístek - různě (37)";
    case 38: return "Jirka Kos (38)";
    case 39: return "Říďa (39)";
    case 40: return "Hlasatel na pouti (40)";
    case 41: return "Hlídač bludiště (41)";
    case 42: return "Prodavač balónků (42)";
    case 43: return "Prodavačka na střelnici (43)";
    case 44: return "Silák (44)";
    case 45: return "Jiskřík (45)";
    case 46: return "Pišišmalka (46)";
    case 47: return "Duchové a Myšpulín (47)";
    case 48: return "Bonifác (48)";
    default: return wxString::Format("Objekt / Neznámý (%d)", type);
    }
}

// Initializes the 3-column dark-mode wxGrid and binds cell-edit and keyboard handlers.
PidCanvas::PidCanvas(wxWindow* parent)
    : wxPanel(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize)
{
    wxBoxSizer* sizer = new wxBoxSizer(wxVERTICAL);

    m_grid = new wxGrid(this, wxID_ANY);
    m_grid->CreateGrid(0, 3);

    m_grid->SetColLabelValue(0, "Postava (ID)");
    m_grid->SetColLabelValue(1, "Barva Titulků");
    m_grid->SetColLabelValue(2, "Font ID (z FTI)");
    m_grid->SetColLabelAlignment(wxALIGN_CENTER, wxALIGN_CENTER);

    m_grid->SetScrollLineX(10);
    m_grid->SetScrollLineY(24);
    m_grid->SetDoubleBuffered(true);
    m_grid->EnableEditing(false);
    m_grid->DisableDragRowSize();
    m_grid->SetSelectionMode(wxGrid::wxGridSelectRows);
    m_grid->HideRowLabels();

    bool isDark = wxSystemSettings::GetAppearance().IsDark();
    wxColour bgDef = isDark ? wxColour(30, 30, 30) : wxSystemSettings::GetColour(wxSYS_COLOUR_WINDOW);
    wxColour fgDef = isDark ? wxColour(220, 220, 220) : wxSystemSettings::GetColour(wxSYS_COLOUR_WINDOWTEXT);

    m_grid->SetBackgroundColour(bgDef);
    m_grid->GetGridWindow()->SetBackgroundColour(bgDef);
    m_grid->SetGridLineColour(isDark ? wxColour(55, 55, 58) : wxColour(215, 218, 224));

    m_grid->SetDefaultCellBackgroundColour(bgDef);
    m_grid->SetDefaultCellTextColour(fgDef);
    m_grid->SetLabelBackgroundColour(isDark ? wxColour(45, 45, 45) : wxSystemSettings::GetColour(wxSYS_COLOUR_BTNFACE));
    m_grid->SetLabelTextColour(isDark ? wxColour(200, 200, 200) : wxSystemSettings::GetColour(wxSYS_COLOUR_BTNTEXT));
    m_grid->SetDefaultCellOverflow(false);
    m_grid->SetDefaultRowSize(28, true);

    wxGridCellAttr* readOnlyAttr = new wxGridCellAttr();
    readOnlyAttr->SetReadOnly(true);
    readOnlyAttr->SetAlignment(wxALIGN_CENTER, wxALIGN_CENTER);
    for (int i = 0; i < 3; i++) m_grid->SetColAttr(i, readOnlyAttr->Clone());
    readOnlyAttr->DecRef();

    sizer->Add(m_grid, 1, wxEXPAND | wxALL, 0);
    SetSizer(sizer);

    Bind(wxEVT_CHAR_HOOK, &PidCanvas::OnCharHook, this);
    Bind(wxEVT_SIZE, &PidCanvas::OnSize, this);
    m_grid->Bind(wxEVT_GRID_CELL_LEFT_DCLICK, &PidCanvas::OnGridCellDClick, this);
    m_grid->Bind(wxEVT_GRID_CELL_CHANGED, &PidCanvas::OnGridCellChange, this);
}

PidCanvas::~PidCanvas() {}

void PidCanvas::ClearCanvas() {
    if (m_grid->GetNumberRows() > 0) m_grid->DeleteRows(0, m_grid->GetNumberRows());
    m_entries.clear();
}

// Styles a row based on edit/modified state and fills column 1 with a live RGB swatch and contrasting label.
void PidCanvas::ApplyRowStyles(int i) {
    m_grid->SetReadOnly(i, 0, true);
    m_grid->SetReadOnly(i, 1, true);
    m_grid->SetReadOnly(i, 2, !m_editMode);

    bool isDark = wxSystemSettings::GetAppearance().IsDark();
    wxColour bgDef = isDark ? wxColour(30, 30, 30) : wxSystemSettings::GetColour(wxSYS_COLOUR_WINDOW);
    wxColour bgEdit = isDark ? wxColour(40, 40, 40) : wxColour(245, 247, 252);
    wxColour bgMod = isDark ? wxColour(0, 100, 0) : wxColour(190, 245, 190);
    wxColour fg = isDark ? wxColour(220, 220, 220) : wxSystemSettings::GetColour(wxSYS_COLOUR_WINDOWTEXT);

    wxColour bg = m_modifiedRows[i] ? bgMod : (m_editMode ? bgEdit : bgDef);
    m_grid->SetCellBackgroundColour(i, 0, bg);
    m_grid->SetCellBackgroundColour(i, 2, bg);
    m_grid->SetCellTextColour(i, 0, fg);
    m_grid->SetCellTextColour(i, 2, fg);

    m_grid->SetCellBackgroundColour(i, 1, m_entries[i].color);
    if (m_entries[i].color.Red() + m_entries[i].color.Green() + m_entries[i].color.Blue() > 400) {
        m_grid->SetCellTextColour(i, 1, wxColour(0, 0, 0));
    }
    else {
        m_grid->SetCellTextColour(i, 1, wxColour(255, 255, 255));
    }
}

void PidCanvas::LoadPidScene(const PidScene& scene, const std::string& filename, const std::vector<ProjectManager::DbPidRow>& dbMods) {
    ClearCanvas();
    m_entries = scene.entries;
    m_version = scene.version;
    m_modifiedRows.assign(m_entries.size(), false);

    for (size_t i = 0; i < m_entries.size(); i++) {
        for (const auto& mod : dbMods) {
            if (m_entries[i].characterId == mod.characterId) {
                m_entries[i].color = wxColour(mod.r, mod.g, mod.b);
                m_entries[i].fontId = mod.fontId;
                m_modifiedRows[i] = true;
                break;
            }
        }
    }

    if (m_entries.empty()) return;

    m_grid->BeginBatch();
    m_grid->AppendRows(m_entries.size());

    for (size_t i = 0; i < m_entries.size(); i++) {
        m_grid->SetCellValue((int)i, 0, PidGetCharacterName(m_entries[i].characterId));
        m_grid->SetCellValue((int)i, 1, wxString::Format("RGB(%d, %d, %d)", m_entries[i].color.Red(), m_entries[i].color.Green(), m_entries[i].color.Blue()));
        m_grid->SetCellValue((int)i, 2, m_entries[i].fontId == -1 ? wxString("N/A") : wxString::Format("%d", m_entries[i].fontId));

        ApplyRowStyles((int)i);
    }

    m_grid->EndBatch();
    m_grid->ClearSelection();

    wxSizeEvent dummy;
    OnSize(dummy);
}

std::vector<ProjectManager::DbPidRow> PidCanvas::GetModifiedRows() const {
    std::vector<ProjectManager::DbPidRow> mods;
    for (size_t i = 0; i < m_modifiedRows.size(); i++) {
        if (m_modifiedRows[i]) {
            ProjectManager::DbPidRow r;
            r.characterId = m_entries[i].characterId;
            r.r = m_entries[i].color.Red();
            r.g = m_entries[i].color.Green();
            r.b = m_entries[i].color.Blue();
            r.fontId = m_entries[i].fontId;
            mods.push_back(r);
        }
    }
    return mods;
}

PidScene PidCanvas::GetScene() const {
    PidScene s;
    s.entries = m_entries;
    s.totalCount = m_entries.size();
    s.version = m_version;
    return s;
}

void PidCanvas::ToggleEditMode() {
    m_editMode = !m_editMode;
    m_grid->EnableEditing(m_editMode);

    m_grid->BeginBatch();
    for (int i = 0; i < m_grid->GetNumberRows(); i++) {
        ApplyRowStyles(i);
    }
    m_grid->EndBatch();
    m_grid->ForceRefresh();
}

void PidCanvas::ExitEditModeAndClear() {
    if (!m_editMode) return;
    if (m_grid->IsCellEditControlEnabled()) {
        m_grid->SaveEditControlValue();
        m_grid->HideCellEditControl();
    }
    ToggleEditMode();
}

// Records inline Font ID cell edits into undo history.
void PidCanvas::OnGridCellChange(wxGridEvent& event) {
    if (!m_editMode) return;

    int row = event.GetRow();
    int col = event.GetCol();
    wxString val = m_grid->GetCellValue(row, col);

    CallAfter([this, row, col, val]() {
        PidEntry oldEntry = m_entries[row];
        bool wasModified = m_modifiedRows[row];

        PidEntry newEntry = oldEntry;
        if (col == 2) {
            newEntry.fontId = wxAtoi(val);
        }

        auto undo = [this, row, oldEntry, wasModified]() {
            m_entries[row] = oldEntry;
            m_modifiedRows[row] = wasModified;
            m_grid->SetCellValue(row, 2, oldEntry.fontId == -1 ? wxString("N/A") : wxString::Format("%d", oldEntry.fontId));
            ApplyRowStyles(row);
            m_grid->ForceRefresh();
            m_hasUnsavedChanges = true;
            wxGridEvent evt(wxID_ANY, wxEVT_GRID_SELECT_CELL, m_grid, row, 0);
            wxPostEvent(m_grid, evt);
            };

        auto execute = [this, row, newEntry]() {
            m_entries[row] = newEntry;
            m_modifiedRows[row] = true;
            m_grid->SetCellValue(row, 2, newEntry.fontId == -1 ? wxString("N/A") : wxString::Format("%d", newEntry.fontId));
            ApplyRowStyles(row);
            m_grid->ForceRefresh();
            m_hasUnsavedChanges = true;
            wxGridEvent evt(wxID_ANY, wxEVT_GRID_SELECT_CELL, m_grid, row, 0);
            wxPostEvent(m_grid, evt);
            };

        std::string desc = wxString::Format("Úprava font ID u postavy %d", newEntry.characterId).ToStdString();
        GlobalHistory::GetInstance().AddCommand(std::make_shared<PidChangeCommand>(desc, undo, execute));
        });
}

// Opens a character picker (col 0) or RGB color dialog (col 1) on double-click in Edit Mode.
void PidCanvas::OnGridCellDClick(wxGridEvent& event) {
    if (!m_editMode) {
        event.Skip();
        return;
    }

    int row = event.GetRow();
    int col = event.GetCol();
    PidEntry oldEntry = m_entries[row];
    bool wasModified = m_modifiedRows[row];

    if (col == 0) {
        wxArrayString choices;
        std::vector<int> typeIds;
        int preselectedIndex = 0;
        for (int i = 0; i <= 48; i++) {
            wxString name = PidGetCharacterName(i);
            if (!name.Contains("Neznámý")) {
                if (i == oldEntry.characterId) preselectedIndex = (int)choices.GetCount();
                choices.Add(name);
                typeIds.push_back(i);
            }
        }
        wxSingleChoiceDialog dlg(this, "Vyberte novou postavu:", "Změna postavy", choices);
        dlg.SetSelection(preselectedIndex);

        wxWindow* btnOk = dlg.FindWindow(wxID_OK);
        if (btnOk) btnOk->SetLabel("Vybrat");
        wxWindow* btnCancel = dlg.FindWindow(wxID_CANCEL);
        if (btnCancel) btnCancel->SetLabel("Zrušit");

        if (dlg.ShowModal() == wxID_OK) {
            int sel = dlg.GetSelection();
            PidEntry newEntry = oldEntry;
            newEntry.characterId = typeIds[sel];

            auto undo = [this, row, oldEntry, wasModified]() {
                m_entries[row] = oldEntry; m_modifiedRows[row] = wasModified;
                m_grid->SetCellValue(row, 0, PidGetCharacterName(oldEntry.characterId)); ApplyRowStyles(row); m_hasUnsavedChanges = true;
                };
            auto execute = [this, row, newEntry]() {
                m_entries[row] = newEntry; m_modifiedRows[row] = true;
                m_grid->SetCellValue(row, 0, PidGetCharacterName(newEntry.characterId)); ApplyRowStyles(row); m_hasUnsavedChanges = true;
                };
            GlobalHistory::GetInstance().AddCommand(std::make_shared<PidChangeCommand>("Změna ID postavy", undo, execute));
        }
    }
    else if (col == 1) {
        wxColourData data;
        data.SetChooseFull(true);
        data.SetColour(oldEntry.color);
        wxColourDialog dialog(this, &data);

        if (dialog.ShowModal() == wxID_OK) {
            PidEntry newEntry = oldEntry;
            newEntry.color = dialog.GetColourData().GetColour();

            auto undo = [this, row, oldEntry, wasModified]() {
                m_entries[row] = oldEntry; m_modifiedRows[row] = wasModified;
                m_grid->SetCellValue(row, 1, wxString::Format("RGB(%d, %d, %d)", oldEntry.color.Red(), oldEntry.color.Green(), oldEntry.color.Blue()));
                ApplyRowStyles(row); m_hasUnsavedChanges = true;
                };
            auto execute = [this, row, newEntry]() {
                m_entries[row] = newEntry; m_modifiedRows[row] = true;
                m_grid->SetCellValue(row, 1, wxString::Format("RGB(%d, %d, %d)", newEntry.color.Red(), newEntry.color.Green(), newEntry.color.Blue()));
                ApplyRowStyles(row); m_hasUnsavedChanges = true;
                };
            GlobalHistory::GetInstance().AddCommand(std::make_shared<PidChangeCommand>("Změna barvy", undo, execute));
        }
    }
    event.Skip();
}

void PidCanvas::OnCharHook(wxKeyEvent& event) {
    int key = event.GetKeyCode();
    bool ctrl = event.ControlDown();

    if (ctrl && (key == 'N' || key == 'n')) {
        if (cb_AddPerson) cb_AddPerson();
        return;
    }
    if (ctrl && (key == 'S' || key == 's')) {
        ExitEditModeAndClear();
        if (cb_Save) cb_Save();
        return;
    }

    event.Skip();
}

void PidCanvas::OnSize(wxSizeEvent& event) {
    if (m_grid && m_grid->GetNumberCols() == 3) {
        int width = GetClientSize().GetWidth();
        if (width > 50) {
            int colW = (width - 20) / 3;
            if (colW < 120) colW = 120;
            for (int i = 0; i < 3; i++) m_grid->SetColSize(i, colW);
        }
    }
    event.Skip();
}

// Appends a new unique PidEntry row to the grid and records it in undo history.
bool PidCanvas::InjectNewEntry(const PidEntry& newEntry) {
    for (const auto& e : m_entries) {
        if (e.characterId == newEntry.characterId) {
            wxMessageBox(wxString::Format("Postava s ID %d již existuje!", newEntry.characterId), "Duplikát", wxICON_WARNING);
            return false;
        }
    }

    auto undo = [this, newEntry]() {
        for (int i = 0; i < m_grid->GetNumberRows(); i++) {
            if (m_grid->GetCellValue(i, 0) == PidGetCharacterName(newEntry.characterId)) {
                m_grid->DeleteRows(i, 1);
                break;
            }
        }
        for (size_t i = 0; i < m_entries.size(); i++) {
            if (m_entries[i].characterId == newEntry.characterId) {
                m_entries.erase(m_entries.begin() + i);
                m_modifiedRows.erase(m_modifiedRows.begin() + i);
                break;
            }
        }
        m_grid->ForceRefresh();
        m_hasUnsavedChanges = true;
        };

    auto execute = [this, newEntry]() {
        m_entries.push_back(newEntry);
        m_modifiedRows.push_back(true);
        m_hasUnsavedChanges = true;

        int newRow = m_grid->GetNumberRows();
        m_grid->AppendRows(1);

        m_grid->SetCellValue(newRow, 0, PidGetCharacterName(newEntry.characterId));
        m_grid->SetCellValue(newRow, 1, wxString::Format("RGB(%d, %d, %d)", newEntry.color.Red(), newEntry.color.Green(), newEntry.color.Blue()));
        m_grid->SetCellValue(newRow, 2, newEntry.fontId == -1 ? wxString("N/A") : wxString::Format("%d", newEntry.fontId));

        ApplyRowStyles(newRow);

        m_grid->ForceRefresh();
        m_grid->GoToCell(newRow, 0);

        wxGridEvent evt(wxID_ANY, wxEVT_GRID_SELECT_CELL, m_grid, newRow, 0);
        wxPostEvent(m_grid, evt);
        };

    std::string desc = wxString::Format("Přidána nová postava: %s", PidGetCharacterName(newEntry.characterId)).ToStdString();
    GlobalHistory::GetInstance().AddCommand(std::make_shared<PidChangeCommand>(desc, undo, execute));
    return true;
}
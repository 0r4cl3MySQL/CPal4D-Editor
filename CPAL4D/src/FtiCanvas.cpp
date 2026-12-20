#include "FtiCanvas.h"
#include <wx/sizer.h>
#include <wx/dcbuffer.h>
#include <wx/fontdlg.h>
#include "GlobalHistory.h"

static wxColour FtiBgDefault() { return wxSystemSettings::GetAppearance().IsDark() ? wxColour(30, 30, 30) : wxSystemSettings::GetColour(wxSYS_COLOUR_WINDOW); }
static wxColour FtiBgEdit() { return wxSystemSettings::GetAppearance().IsDark() ? wxColour(40, 40, 40) : wxColour(245, 247, 252); }
static wxColour FtiBgModified() { return wxSystemSettings::GetAppearance().IsDark() ? wxColour(0, 100, 0) : wxColour(190, 245, 190); }

// Generic lambda-backed undo/redo command for FTI font edits and insertions.
class FtiFontChangeCommand : public ICommand {
private:
    std::function<void()> m_undo;
    std::function<void()> m_execute;
    std::string m_desc;

public:
    FtiFontChangeCommand(std::string desc, std::function<void()> undo, std::function<void()> execute)
        : m_desc(std::move(desc)), m_undo(std::move(undo)), m_execute(std::move(execute)) {}

    void Execute() override { m_execute(); }
    void Undo() override { m_undo(); }
    std::string GetModuleName() const override { return "FTI Editor"; }
    std::string GetDescription() const override { return m_desc; }
};

// Right-hand preview pane that renders Czech pangram and character-set samples using the selected font.
class FtiPreviewPanel : public wxPanel {
private:
    wxFont m_previewFont;
    wxString m_faceName;
    int m_height = 0;
    int m_weight = 0;
    bool m_italic = false;

public:
    FtiPreviewPanel(wxWindow* parent) : wxPanel(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxFULL_REPAINT_ON_RESIZE) {
        SetDoubleBuffered(true);
        SetBackgroundStyle(wxBG_STYLE_PAINT);
        Bind(wxEVT_PAINT, &FtiPreviewPanel::OnPaint, this);
    }

    // Updates the preview wxFont and metadata header from the selected FtiEntry.
    void SetFontData(const FtiEntry& entry) {
        m_faceName = wxString::FromUTF8(entry.faceName.c_str());
        m_height = std::abs(entry.height);
        m_weight = entry.weight;
        m_italic = entry.italic;

        wxFontWeight wxWt = (m_weight >= 700) ? wxFONTWEIGHT_BOLD : wxFONTWEIGHT_NORMAL;
        wxFontStyle wxSt = m_italic ? wxFONTSTYLE_ITALIC : wxFONTSTYLE_NORMAL;

        m_previewFont = wxFont(m_height > 0 ? m_height : 16, wxFONTFAMILY_DEFAULT, wxSt, wxWt, entry.underline, m_faceName);
        Refresh();
    }

    void ClearPreview() {
        m_faceName = "";
        Refresh();
    }

    // Draws the flat font metadata header and clipped sample text lines with ellipsis truncation.
    void OnPaint(wxPaintEvent& event) {
        wxAutoBufferedPaintDC dc(this);
        wxSize size = GetClientSize();

        bool isDark = wxSystemSettings::GetAppearance().IsDark();
        wxColour bgCol = isDark ? wxColour(30, 30, 30) : wxSystemSettings::GetColour(wxSYS_COLOUR_WINDOW);
        wxColour headerBg = isDark ? wxColour(42, 42, 45) : wxColour(238, 240, 244);
        wxColour borderCol = isDark ? wxColour(62, 62, 66) : wxColour(205, 208, 214);
        wxColour fgCol = isDark ? wxColour(235, 235, 235) : wxSystemSettings::GetColour(wxSYS_COLOUR_WINDOWTEXT);
        wxColour mutedCol = isDark ? wxColour(160, 160, 165) : wxColour(100, 105, 115);

        dc.SetBackground(wxBrush(bgCol));
        dc.Clear();

        if (m_faceName.IsEmpty()) {
            dc.SetFont(wxFont(10, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_NORMAL));
            dc.SetTextForeground(mutedCol);
            wxString msg = L"Vyberte font z tabulky pro zobrazení náhledu.";
            wxSize ext = dc.GetTextExtent(msg);
            dc.DrawText(msg, (size.GetWidth() - ext.GetWidth()) / 2, (size.GetHeight() - ext.GetHeight()) / 2);
            return;
        }

        // Flat metadata header bar
        const int headerH = 58;
        dc.SetBrush(wxBrush(headerBg));
        dc.SetPen(*wxTRANSPARENT_PEN);
        dc.DrawRectangle(0, 0, size.GetWidth(), headerH);

        dc.SetPen(wxPen(borderCol, 1));
        dc.DrawLine(0, headerH, size.GetWidth(), headerH);

        dc.SetFont(wxFont(12, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD));
        dc.SetTextForeground(fgCol);
        dc.DrawText(m_faceName, 14, 10);

        dc.SetFont(wxFont(9, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_NORMAL));
        dc.SetTextForeground(mutedCol);
        wxString meta = wxString::Format(
            L"Výška: %d px   |   Váha: %d   |   Styl: %s",
            m_height, m_weight, m_italic ? L"Kurzíva" : L"Normální"
        );
        dc.DrawText(meta, 14, 34);

        // Sample text preview area
        dc.SetClippingRegion(0, headerH + 1, size.GetWidth(), size.GetHeight() - headerH - 1);
        dc.SetFont(m_previewFont);
        dc.SetTextForeground(fgCol);

        wxString texts[] = {
            L"Příliš žluťoučký kůň úpěl ďábelské ódy",
            L"A B C D E F G H I J K L M N O P Q R S T U V W X Y Z",
            L"a b c d e f g h i j k l m n o p q r s t u v w x y z",
            L"0 1 2 3 4 5 6 7 8 9 ! @ # $ % ^ & * ( ) _ + - ="
        };

        const int padX = 14;
        int currentY = headerH + 16;
        int maxTextWidth = size.GetWidth() - (padX * 2);

        for (wxString line : texts) {
            wxSize ext = dc.GetTextExtent(line);
            if (currentY + ext.GetHeight() > size.GetHeight() - 8) break;

            if (ext.GetWidth() > maxTextWidth && maxTextWidth > 50) {
                while (ext.GetWidth() > maxTextWidth && line.Length() > 0) {
                    line.RemoveLast();
                    ext = dc.GetTextExtent(line + L"...");
                }
                line += L"...";
            }

            dc.DrawText(line, padX, currentY);
            currentY += ext.GetHeight() + 12;
        }

        dc.DestroyClippingRegion();
    }
};

// Initializes the split layout (5-column dark-mode wxGrid on the left, live font preview on the right).
FtiCanvas::FtiCanvas(wxWindow* parent)
    : wxPanel(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize)
{
    wxBoxSizer* sizer = new wxBoxSizer(wxVERTICAL);

    m_splitter = new wxSplitterWindow(this, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxSP_LIVE_UPDATE);
    m_splitter->SetMinimumPaneSize(300);

    m_grid = new wxGrid(m_splitter, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxBORDER_NONE);
    m_grid->CreateGrid(0, 5);
    m_grid->SetMargins(0, 0);
    bool isDark = wxSystemSettings::GetAppearance().IsDark();
    m_grid->SetBackgroundColour(FtiBgDefault());
    m_grid->GetGridWindow()->SetBackgroundColour(FtiBgDefault());
    m_grid->SetGridLineColour(isDark ? wxColour(55, 55, 58) : wxColour(215, 218, 224));

    m_grid->SetColLabelValue(0, "ID Fontu");
    m_grid->SetColLabelValue(1, "Rodina (Název)");
    m_grid->SetColLabelValue(2, "Výška");
    m_grid->SetColLabelValue(3, "Váha (Tučnost)");
    m_grid->SetColLabelValue(4, "Kurzíva");
    m_grid->SetColLabelAlignment(wxALIGN_CENTER, wxALIGN_CENTER);

    m_grid->SetScrollLineX(10);
    m_grid->SetScrollLineY(24);
    m_grid->SetDoubleBuffered(true);
    m_grid->EnableEditing(false);
    m_grid->DisableDragRowSize();
    m_grid->SetSelectionMode(wxGrid::wxGridSelectRows);
    m_grid->HideRowLabels();

    m_grid->SetDefaultCellBackgroundColour(FtiBgDefault());
    m_grid->SetDefaultCellTextColour(isDark ? wxColour(220, 220, 220) : wxSystemSettings::GetColour(wxSYS_COLOUR_WINDOWTEXT));
    m_grid->SetLabelBackgroundColour(isDark ? wxColour(45, 45, 45) : wxSystemSettings::GetColour(wxSYS_COLOUR_BTNFACE));
    m_grid->SetLabelTextColour(isDark ? wxColour(200, 200, 200) : wxSystemSettings::GetColour(wxSYS_COLOUR_BTNTEXT));

    m_grid->SetDefaultCellOverflow(false);
    m_grid->SetDefaultRowSize(24, true);

    wxGridCellAttr* readOnlyAttr = new wxGridCellAttr();
    readOnlyAttr->SetReadOnly(true);
    readOnlyAttr->SetAlignment(wxALIGN_CENTER, wxALIGN_CENTER);
    for (int i = 0; i < 5; i++) m_grid->SetColAttr(i, readOnlyAttr->Clone());
    readOnlyAttr->DecRef();

    m_previewPanel = new FtiPreviewPanel(m_splitter);

    m_splitter->SplitVertically(m_grid, m_previewPanel, 450);

    sizer->Add(m_splitter, 1, wxEXPAND | wxALL, 0);
    SetSizer(sizer);

    Bind(wxEVT_CHAR_HOOK, &FtiCanvas::OnCharHook, this);
    Bind(wxEVT_SIZE, &FtiCanvas::OnSize, this);

    m_splitter->Bind(wxEVT_SPLITTER_SASH_POS_CHANGED, [this](wxSplitterEvent& e) {
        CallAfter([this]() { wxSizeEvent dummy; OnSize(dummy); });
        e.Skip();
        });

    m_grid->Bind(wxEVT_GRID_SELECT_CELL, &FtiCanvas::OnGridCellSelected, this);
    m_grid->Bind(wxEVT_GRID_CELL_LEFT_CLICK, &FtiCanvas::OnGridCellSelected, this);
    m_grid->Bind(wxEVT_GRID_CELL_LEFT_DCLICK, &FtiCanvas::OnGridCellDClick, this);
    m_grid->Bind(wxEVT_GRID_CELL_CHANGED, &FtiCanvas::OnGridCellChange, this);
}

FtiCanvas::~FtiCanvas() {}

void FtiCanvas::ClearCanvas() {
    if (m_grid->GetNumberRows() > 0) m_grid->DeleteRows(0, m_grid->GetNumberRows());
    m_previewPanel->ClearPreview();
    m_entries.clear();
}

// Populates the font grid from a decoded FtiScene, overlays DB modifications, and highlights modified rows in green.
void FtiCanvas::LoadFtiScene(const FtiScene& scene, const std::string& filename, const std::vector<ProjectManager::DbFtiRow>& dbMods) {
    ClearCanvas();
    m_entries = scene.entries;
    m_rawHeader = scene.rawHeader;

    m_modifiedRows.assign(m_entries.size(), false);

    // Apply saved DB modifications over the base file entries
    for (size_t i = 0; i < m_entries.size(); i++) {
        for (const auto& mod : dbMods) {
            if (m_entries[i].id == mod.id) {
                m_entries[i].height = mod.height;
                m_entries[i].width = mod.width;
                m_entries[i].weight = mod.weight;
                m_entries[i].italic = mod.italic;
                m_entries[i].underline = mod.underline;
                m_entries[i].strikeOut = mod.strikeOut;
                m_entries[i].charSet = mod.charSet;
                m_entries[i].faceName = mod.faceName;
                m_modifiedRows[i] = true;
                break;
            }
        }
    }

    if (m_entries.empty()) return;

    m_grid->BeginBatch();
    m_grid->AppendRows(m_entries.size());

    wxString italicChoices[] = { L"Ano", L"Ne" };

    for (size_t i = 0; i < m_entries.size(); i++) {
        m_grid->SetCellValue((int)i, 0, wxString::Format("%d", m_entries[i].id));
        m_grid->SetCellValue((int)i, 1, wxString::FromUTF8(m_entries[i].faceName.c_str()));
        m_grid->SetCellValue((int)i, 2, wxString::Format("%d", std::abs(m_entries[i].height)));
        m_grid->SetCellValue((int)i, 3, wxString::Format("%d", m_entries[i].weight));
        m_grid->SetCellValue((int)i, 4, m_entries[i].italic ? L"Ano" : L"Ne");

        // Assign dropdown editor once so ToggleEditMode only toggles read-only flags
        m_grid->SetCellEditor((int)i, 4, new wxGridCellChoiceEditor(2, italicChoices));

        m_grid->SetReadOnly((int)i, 0, true);
        m_grid->SetReadOnly((int)i, 1, true);
        m_grid->SetReadOnly((int)i, 2, true);
        m_grid->SetReadOnly((int)i, 3, true);
        m_grid->SetReadOnly((int)i, 4, true);

        if (m_modifiedRows[i]) {
            for (int c = 0; c < 5; c++) m_grid->SetCellBackgroundColour(i, c, wxColour(0, 100, 0));
        }
    }
    m_grid->EndBatch();
    m_grid->ClearSelection();

    CallAfter([this]() { wxSizeEvent dummy; OnSize(dummy); });
}

// Collects all rows flagged as modified for SQLite persistence.
std::vector<ProjectManager::DbFtiRow> FtiCanvas::GetModifiedRows() const {
    std::vector<ProjectManager::DbFtiRow> mods;
    for (size_t i = 0; i < m_modifiedRows.size(); i++) {
        if (m_modifiedRows[i]) {
            ProjectManager::DbFtiRow r;
            r.id = m_entries[i].id;
            r.height = m_entries[i].height;
            r.width = m_entries[i].width;
            r.weight = m_entries[i].weight;
            r.italic = m_entries[i].italic;
            r.underline = m_entries[i].underline;
            r.strikeOut = m_entries[i].strikeOut;
            r.charSet = m_entries[i].charSet;
            r.faceName = m_entries[i].faceName;
            mods.push_back(r);
        }
    }
    return mods;
}

FtiScene FtiCanvas::GetScene() const {
    FtiScene s;
    s.entries = m_entries;
    s.totalCount = m_entries.size();
    s.rawHeader = m_rawHeader;
    return s;
}

// Double-clicking the FaceName column in Edit Mode opens the system font picker dialog.
void FtiCanvas::OnGridCellDClick(wxGridEvent& event) {
    if (m_editMode && event.GetCol() == 1) {
        EditSelectedFont();
    }
    event.Skip();
}

// Commits inline edits to Height, Weight, or Italic cells and pushes an undoable command.
void FtiCanvas::OnGridCellChange(wxGridEvent& event) {
    if (!m_editMode) return;

    int row = event.GetRow();
    int col = event.GetCol();
    wxString val = m_grid->GetCellValue(row, col);

    CallAfter([this, row, col, val]() {
        FtiEntry oldEntry = m_entries[row];
        bool wasModified = m_modifiedRows[row];

        FtiEntry newEntry = oldEntry;
        if (col == 2) {
            int h = wxAtoi(val);
            newEntry.height = (oldEntry.height < 0) ? -std::abs(h) : std::abs(h);
        }
        else if (col == 3) {
            newEntry.weight = wxAtoi(val);
        }
        else if (col == 4) {
            newEntry.italic = (val.Lower() == L"ano" || val == "1");
        }

        auto undo = [this, row, oldEntry, wasModified]() {
            m_entries[row] = oldEntry;
            m_modifiedRows[row] = wasModified;

            m_grid->SetCellValue(row, 2, wxString::Format("%d", std::abs(oldEntry.height)));
            m_grid->SetCellValue(row, 3, wxString::Format("%d", oldEntry.weight));
            m_grid->SetCellValue(row, 4, oldEntry.italic ? L"Ano" : L"Ne");

            wxColour bg = wasModified ? wxColour(0, 100, 0) : (m_editMode ? wxColour(40, 40, 40) : wxColour(30, 30, 30));
            for (int c = 0; c < 5; c++) {
                if (c == 0 && !wasModified) m_grid->SetCellBackgroundColour(row, c, wxColour(30, 30, 30));
                else m_grid->SetCellBackgroundColour(row, c, bg);
            }

            m_grid->ForceRefresh();
            m_hasUnsavedChanges = true;
            wxGridEvent evt(wxID_ANY, wxEVT_GRID_SELECT_CELL, m_grid, row, 0);
            wxPostEvent(m_grid, evt);
            };

        auto execute = [this, row, newEntry]() {
            m_entries[row] = newEntry;
            m_modifiedRows[row] = true;

            m_grid->SetCellValue(row, 2, wxString::Format("%d", std::abs(newEntry.height)));
            m_grid->SetCellValue(row, 3, wxString::Format("%d", newEntry.weight));
            m_grid->SetCellValue(row, 4, newEntry.italic ? L"Ano" : L"Ne");

            for (int c = 0; c < 5; c++) m_grid->SetCellBackgroundColour(row, c, wxColour(0, 100, 0));

            m_grid->ForceRefresh();
            m_hasUnsavedChanges = true;
            wxGridEvent evt(wxID_ANY, wxEVT_GRID_SELECT_CELL, m_grid, row, 0);
            wxPostEvent(m_grid, evt);
            };

        std::string desc = wxString::Format("Úprava parametru fontu: %s", newEntry.faceName).ToStdString();
        GlobalHistory::GetInstance().AddCommand(std::make_shared<FtiFontChangeCommand>(desc, undo, execute));
        });
}

// Proportionally sizes the 5 grid columns to fill the left splitter pane cleanly.
void FtiCanvas::OnSize(wxSizeEvent& event) {
    if (m_grid && m_grid->GetNumberCols() == 5) {
        int width = m_grid->GetGridWindow()->GetClientSize().GetWidth();
        if (width <= 50) width = m_splitter->GetSashPosition() - 4;
        if (width > 100) {
            int w0 = std::max(60, width * 14 / 100);  // ID Fontu
            int w2 = std::max(55, width * 14 / 100);  // Výška
            int w3 = std::max(75, width * 18 / 100);  // Váha
            int w4 = std::max(60, width * 14 / 100);  // Kurzíva
            int w1 = std::max(80, width - (w0 + w2 + w3 + w4)); // Rodina (absorbs remainder)

            m_grid->SetColSize(0, w0);
            m_grid->SetColSize(1, w1);
            m_grid->SetColSize(2, w2);
            m_grid->SetColSize(3, w3);
            m_grid->SetColSize(4, w4);
        }
    }
    if (event.GetEventObject()) event.Skip();
}

// Toggles inline editing for Height, Weight, and Italic columns (ID and FaceName stay read-only; FaceName uses double-click dialog).
void FtiCanvas::ToggleEditMode() {
    m_editMode = !m_editMode;
    m_grid->EnableEditing(m_editMode);

    for (int i = 0; i < m_grid->GetNumberRows(); i++) {
        m_grid->SetReadOnly(i, 0, true);
        m_grid->SetReadOnly(i, 1, true);
        m_grid->SetReadOnly(i, 2, !m_editMode);
        m_grid->SetReadOnly(i, 3, !m_editMode);
        m_grid->SetReadOnly(i, 4, !m_editMode);

        wxColour bg = m_modifiedRows[i] ? wxColour(0, 100, 0) : (m_editMode ? wxColour(40, 40, 40) : wxColour(30, 30, 30));

        for (int c = 1; c < 5; c++) {
            m_grid->SetCellBackgroundColour(i, c, bg);
        }
    }
    m_grid->ForceRefresh();
}

// Opens the system wxFontDialog for the selected row and pushes an undoable change command on confirmation.
bool FtiCanvas::EditSelectedFont() {
    wxArrayInt selections = m_grid->GetSelectedRows();
    if (selections.IsEmpty()) {
        wxMessageBox(_("Nejprve vyberte font z tabulky, který chcete upravit."), _("Úprava fontu"), wxICON_INFORMATION);
        return false;
    }

    int row = selections[0];
    FtiEntry oldEntry = m_entries[row];
    bool wasModified = m_modifiedRows[row];

    wxFontData data;
    wxFont initialFont(std::abs(oldEntry.height) > 0 ? std::abs(oldEntry.height) : 16,
        wxFONTFAMILY_DEFAULT, oldEntry.italic ? wxFONTSTYLE_ITALIC : wxFONTSTYLE_NORMAL,
        (oldEntry.weight >= 700) ? wxFONTWEIGHT_BOLD : wxFONTWEIGHT_NORMAL,
        oldEntry.underline, wxString::FromUTF8(oldEntry.faceName.c_str()));
    data.SetInitialFont(initialFont);

    wxFontDialog dialog(this, data);
    if (dialog.ShowModal() == wxID_OK) {
        wxFont chosenFont = dialog.GetFontData().GetChosenFont();

        FtiEntry newEntry = oldEntry;
        newEntry.faceName = chosenFont.GetFaceName().utf8_string();
        int pxHeight = (chosenFont.GetPointSize() * 4) / 3;
        newEntry.height = (oldEntry.height < 0) ? -pxHeight : pxHeight;
        newEntry.weight = (chosenFont.GetWeight() == wxFONTWEIGHT_BOLD) ? 700 : 400;
        newEntry.italic = (chosenFont.GetStyle() == wxFONTSTYLE_ITALIC);
        newEntry.underline = chosenFont.GetUnderlined();
        newEntry.strikeOut = chosenFont.GetStrikethrough();

        auto undo = [this, row, oldEntry, wasModified]() {
            m_entries[row] = oldEntry;
            m_modifiedRows[row] = wasModified;
            m_grid->SetCellValue(row, 1, wxString::FromUTF8(oldEntry.faceName.c_str()));
            m_grid->SetCellValue(row, 2, wxString::Format("%d", std::abs(oldEntry.height)));
            m_grid->SetCellValue(row, 3, wxString::Format("%d", oldEntry.weight));
            m_grid->SetCellValue(row, 4, oldEntry.italic ? L"Ano" : L"Ne");

            wxColour bg = wasModified ? wxColour(0, 100, 0) : (m_editMode ? wxColour(40, 40, 40) : wxColour(30, 30, 30));
            for (int c = 0; c < 5; c++) {
                if (c == 0 && !wasModified) m_grid->SetCellBackgroundColour(row, c, wxColour(30, 30, 30));
                else m_grid->SetCellBackgroundColour(row, c, bg);
            }

            m_grid->ForceRefresh();
            m_hasUnsavedChanges = true;
            wxGridEvent evt(wxID_ANY, wxEVT_GRID_SELECT_CELL, m_grid, row, 0);
            wxPostEvent(m_grid, evt);
            };

        auto execute = [this, row, newEntry]() {
            m_entries[row] = newEntry;
            m_modifiedRows[row] = true;
            m_grid->SetCellValue(row, 1, wxString::FromUTF8(newEntry.faceName.c_str()));
            m_grid->SetCellValue(row, 2, wxString::Format("%d", std::abs(newEntry.height)));
            m_grid->SetCellValue(row, 3, wxString::Format("%d", newEntry.weight));
            m_grid->SetCellValue(row, 4, newEntry.italic ? L"Ano" : L"Ne");

            for (int c = 0; c < 5; c++) m_grid->SetCellBackgroundColour(row, c, wxColour(0, 100, 0));

            m_grid->ForceRefresh();
            m_hasUnsavedChanges = true;
            wxGridEvent evt(wxID_ANY, wxEVT_GRID_SELECT_CELL, m_grid, row, 0);
            wxPostEvent(m_grid, evt);
            };

        std::string desc = wxString::Format("Úprava fontu: %s", newEntry.faceName).ToStdString();
        GlobalHistory::GetInstance().AddCommand(std::make_shared<FtiFontChangeCommand>(desc, undo, execute));
        return true;
    }
    return false;
}

// Appends a new font entry (rejecting duplicate IDs) and pushes an undoable insertion command.
bool FtiCanvas::InjectNewEntry(const FtiEntry& newEntry) {
    for (const auto& e : m_entries) {
        if (e.id == newEntry.id) {
            wxMessageBox(wxString::Format("Font s ID %d již existuje!", newEntry.id), "Duplikát", wxICON_WARNING);
            return false;
        }
    }

    auto undo = [this, newEntry]() {
        for (int i = 0; i < m_grid->GetNumberRows(); i++) {
            if (m_grid->GetCellValue(i, 0) == wxString::Format("%d", newEntry.id)) {
                m_grid->DeleteRows(i, 1);
                break;
            }
        }
        for (size_t i = 0; i < m_entries.size(); i++) {
            if (m_entries[i].id == newEntry.id) {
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

        m_grid->SetCellValue(newRow, 0, wxString::Format("%d", newEntry.id));
        m_grid->SetCellValue(newRow, 1, wxString::FromUTF8(newEntry.faceName.c_str()));
        m_grid->SetCellValue(newRow, 2, wxString::Format("%d", std::abs(newEntry.height)));
        m_grid->SetCellValue(newRow, 3, wxString::Format("%d", newEntry.weight));
        m_grid->SetCellValue(newRow, 4, newEntry.italic ? L"Ano" : L"Ne");

        wxString italicChoices[] = { L"Ano", L"Ne" };
        m_grid->SetCellEditor(newRow, 4, new wxGridCellChoiceEditor(2, italicChoices));

        for (int c = 0; c < 5; c++) m_grid->SetCellBackgroundColour(newRow, c, wxColour(0, 100, 0));

        m_grid->SetReadOnly(newRow, 0, true);
        m_grid->SetReadOnly(newRow, 1, true);
        m_grid->SetReadOnly(newRow, 2, !m_editMode);
        m_grid->SetReadOnly(newRow, 3, !m_editMode);
        m_grid->SetReadOnly(newRow, 4, !m_editMode);

        m_grid->ForceRefresh();
        m_grid->GoToCell(newRow, 0);

        wxGridEvent evt(wxID_ANY, wxEVT_GRID_SELECT_CELL, m_grid, newRow, 0);
        wxPostEvent(m_grid, evt);
        };

    std::string desc = wxString::Format("Přidán font: %s", newEntry.faceName).ToStdString();
    GlobalHistory::GetInstance().AddCommand(std::make_shared<FtiFontChangeCommand>(desc, undo, execute));
    return true;
}

void FtiCanvas::ExitEditModeAndClear() {
    if (m_editMode) {
        ToggleEditMode();
    }
}

// Handles Ctrl+T (Add Font) and Ctrl+S (exit Edit Mode and Save) shortcuts.
void FtiCanvas::OnCharHook(wxKeyEvent& event) {
    int key = event.GetKeyCode();
    bool ctrl = event.ControlDown();

    if (ctrl && (key == 'T' || key == 't')) {
        if (cb_AddFont) cb_AddFont();
        return;
    }

    if (ctrl && (key == 'S' || key == 's')) {
        ExitEditModeAndClear();
        if (cb_Save) cb_Save();
        return;
    }

    event.Skip();
}

void FtiCanvas::OnGridCellSelected(wxGridEvent& event) {
    int row = event.GetRow();
    if (row >= 0 && row < m_entries.size()) {
        m_previewPanel->SetFontData(m_entries[row]);
    }
    event.Skip();
}
#include "FtiEditor.h"
#include "FtiEncoder.h"
#include "DG_AddFtiFont.h"
#include <wx/msgdlg.h>
#include "GlobalHistory.h"

// Modal dialog wrapper for creating a new FtiEntry, with an auto-fill system font picker.
class FtiAddDialogImpl : public DG_AddFtiFont {
private:
    FtiEntry m_entry;

    // Populates the form fields whenever the user picks a font from the system picker.
    void OnFontPicked(wxFontPickerEvent& event) {
        wxFont font = event.GetFont();
        TxtCtrl_FontName->SetValue(font.GetFaceName());
        SpnCtrl_FontHeight->SetValue(font.GetPointSize());
        SpnCtrl_FontWidth->SetValue(0);
        ChC_FontThickness->SetSelection(font.GetWeight() == wxFONTWEIGHT_BOLD ? 1 : 0);
        ChcB_Italic->SetValue(font.GetStyle() == wxFONTSTYLE_ITALIC);
        ChcB_Underline->SetValue(font.GetUnderlined());
        ChcB_Cross->SetValue(font.GetStrikethrough());
    }

public:
    FtiAddDialogImpl(wxWindow* parent, int suggestedId) : DG_AddFtiFont(parent) {
        ChC_CharSet->Append("ANSI (0)", (void*)0);
        ChC_CharSet->Append("EASTEUROPE (238)", (void*)238);
        ChC_CharSet->Append("DEFAULT (1)", (void*)1);
        ChC_CharSet->SetSelection(1);

        ChC_FontThickness->Append("Normální (400)", (void*)400);
        ChC_FontThickness->Append("Tučné (700)", (void*)700);
        ChC_FontThickness->SetSelection(0);

        SpnCtrl_FontId->SetValue(suggestedId);

        // Seed fields from the picker's initial default font
        wxFont defaultFont = FntP_AutoFontPicker->GetSelectedFont();
        TxtCtrl_FontName->SetValue(defaultFont.GetFaceName());
        SpnCtrl_FontHeight->SetValue(defaultFont.GetPointSize());
        SpnCtrl_FontWidth->SetValue(0);
        ChC_FontThickness->SetSelection(defaultFont.GetWeight() == wxFONTWEIGHT_BOLD ? 1 : 0);
        ChcB_Italic->SetValue(defaultFont.GetStyle() == wxFONTSTYLE_ITALIC);
        ChcB_Underline->SetValue(defaultFont.GetUnderlined());
        ChcB_Cross->SetValue(defaultFont.GetStrikethrough());

        FntP_AutoFontPicker->Bind(wxEVT_FONTPICKER_CHANGED, &FtiAddDialogImpl::OnFontPicked, this);
        Btn_Create->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
            if (TxtCtrl_FontName->GetValue().IsEmpty()) {
                wxMessageBox(_("Zadejte název fontu!"), _("Chyba"), wxICON_WARNING);
                return;
            }
            m_entry.id = SpnCtrl_FontId->GetValue();
            m_entry.charSet = (int)(intptr_t)ChC_CharSet->GetClientData(ChC_CharSet->GetSelection());
            m_entry.faceName = TxtCtrl_FontName->GetValue().utf8_string();

            // Store negative height to match Win32 LOGFONT character-height convention
            int pSize = SpnCtrl_FontHeight->GetValue();
            m_entry.height = (pSize > 0) ? -pSize : pSize;

            m_entry.width = SpnCtrl_FontWidth->GetValue();
            m_entry.weight = (int)(intptr_t)ChC_FontThickness->GetClientData(ChC_FontThickness->GetSelection());
            m_entry.italic = ChcB_Italic->GetValue();
            m_entry.underline = ChcB_Underline->GetValue();
            m_entry.strikeOut = ChcB_Cross->GetValue();
            EndModal(wxID_OK);
            });

        Btn_Close->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { EndModal(wxID_CANCEL); });
    }

    FtiEntry GetNewFontEntry() const { return m_entry; }
};

// Wires FtiCanvas shortcut callbacks (Add Font / Save) to the editor's OnAction handler.
FtiEditor::FtiEditor(FtiCanvas* canvas, ProjectManager* projectManager, wxStatusBar* statusBar)
    : m_canvas(canvas), m_projectManager(projectManager), m_statusBar(statusBar)
{
    if (m_canvas) {
        m_canvas->cb_AddFont = [this]() {
            OnAction(EditorAction::AddString);
            };

        m_canvas->cb_Save = [this]() {
            OnAction(EditorAction::SaveMemory);
            };
    }
}

// Decodes the .fti file (preferring Edited/), fetches DB modifications, and populates the grid canvas.
void FtiEditor::LoadFile(const std::string& relativePath, const std::filesystem::path& editRoot) {
    if (!m_canvas) return;

    m_relativePath = relativePath;
    m_fullPath = editRoot / relativePath;
    m_savePath = editRoot / "Edited" / relativePath;

    std::filesystem::path ftiLoadPath = m_projectManager->GetEditedFilePath(relativePath);
    if (!std::filesystem::exists(ftiLoadPath)) {
        ftiLoadPath = m_fullPath;
    }
    m_fileName = ftiLoadPath.filename().string();

    if (m_canvas) m_canvas->ClearUnsavedChanges();
    if (m_statusBar) m_statusBar->SetStatusText("Načítání FTI (Font) slovníku...");

    m_scene = FtiDecoder::Decode(ftiLoadPath.string());

    std::vector<ProjectManager::DbFtiRow> dbMods;
    if (m_projectManager) {
        dbMods = m_projectManager->GetAllFtiModifications(relativePath);
    }

    m_canvas->LoadFtiScene(m_scene, m_fileName, dbMods);

    if (m_statusBar) m_statusBar->SetStatusText(wxString::Format("FTI načteno: Nalezeno %d definicí fontů.", m_scene.totalCount));
}

void FtiEditor::Clear() {
    if (m_canvas) m_canvas->ClearCanvas();
    m_scene = FtiScene();
}

// Populates the PropertyGrid with read-only FTI source filename and font count.
void FtiEditor::BuildPropertyGrid(wxPropertyGrid* pg) {
    wxPGProperty* catBase = pg->Append(new wxPropertyCategory("Vlastnosti FTI", "Cat_FTI_Base"));

    pg->AppendIn(catBase, new wxStringProperty("Zdrojový soubor", "fti_src", m_fileName))->ChangeFlag(wxPG_PROP_READONLY, true);
    pg->AppendIn(catBase, new wxIntProperty("Definovaných fontů", "fti_count", m_scene.totalCount))->ChangeFlag(wxPG_PROP_READONLY, true);
}

bool FtiEditor::IsDirty() const {
    return m_canvas ? m_canvas->HasUnsavedChanges() : false;
}

// Routes shared toolbar actions: toggle inline Edit Mode, open Add Font dialog, or save changes.
void FtiEditor::OnAction(EditorAction action) {
    if (!m_canvas) return;

    if (action == EditorAction::ToggleEditMode) {
        m_canvas->ToggleEditMode();
        if (m_statusBar) m_statusBar->SetStatusText(m_canvas->IsEditMode() ? "FTI Režim úprav zapnut." : "FTI Režim úprav vypnut.");
    }
    else if (action == EditorAction::AddString) {
        SetDialogOpen(true);

        int highestId = -1;
        for (const auto& entry : m_canvas->GetEntries()) {
            if (entry.id > highestId) highestId = entry.id;
        }

        FtiAddDialogImpl dlg(m_canvas, std::max(highestId + 1, (int)m_canvas->GetEntries().size()));
        if (dlg.ShowModal() == wxID_OK) {
            m_canvas->InjectNewEntry(dlg.GetNewFontEntry());
            if (m_statusBar) m_statusBar->SetStatusText("Nový font přidán do paměti.");
        }

        SetDialogOpen(false);
    }
    else if (action == EditorAction::SaveMemory) {
        Save();
    }
}

// Deletes the Edited .fti file and DB records, clears undo history, and reloads the original file.
void FtiEditor::RevertChanges() {
    if (!m_projectManager || m_relativePath.empty()) return;

    int answer = wxMessageBox(L"Opravdu chcete vymazat veškeré úpravy a obnovit původní FTI fonty ze hry?",
        L"Potvrzení obnovy", wxYES_NO | wxNO_DEFAULT | wxICON_WARNING);

    if (answer == wxYES) {
        m_projectManager->ClearFtiModifications(m_relativePath);

        std::filesystem::path editedPath = m_projectManager->GetEditedFilePath(m_relativePath);
        if (std::filesystem::exists(editedPath)) {
            std::filesystem::remove(editedPath);
        }

        GlobalHistory::GetInstance().ClearHistory();

        LoadFile(m_relativePath, m_projectManager->GetCurrentProject().projectRoot / "Edit");
        if (m_canvas) m_canvas->Refresh();

        wxMessageBox(L"Soubor byl úspěšně obnoven do původního stavu.", L"Obnoveno", wxOK | wxICON_INFORMATION);
    }
}

// Persists modified font rows to SQLite and encodes the binary .fti file into Edited/.
bool FtiEditor::InternalSave(bool silent) {
    if (!m_projectManager || !m_canvas) return false;

    m_canvas->ExitEditModeAndClear();

    auto modifiedRows = m_canvas->GetModifiedRows();
    for (const auto& row : modifiedRows) {
        m_projectManager->SaveFtiModification(m_relativePath, row.id, row.height, row.width, row.weight, row.italic, row.underline, row.strikeOut, row.charSet, row.faceName);
    }

    FtiScene currentScene = m_canvas->GetScene();
    std::filesystem::path savePath = m_projectManager->GetEditedFilePath(m_relativePath);

    if (FtiEncoder::Encode(savePath, currentScene)) {
        m_canvas->ClearUnsavedChanges();

        if (m_statusBar) m_statusBar->SetStatusText(silent ? "Auto-Save: FTI fonty uloženy." : "FTI soubor úspěšně uložen do Edited složky.");

        if (!silent) {
            wxMessageBox(wxString::Format("Změny byly úspěšně uloženy do DB a fyzického souboru:\n%s", savePath.filename().string()),
                "Uloženo", wxOK | wxICON_INFORMATION);
        }
        return true;
    }
    else {
        if (!silent) {
            wxMessageBox("Nepodařilo se zapsat fyzický soubor!", "Chyba uložení", wxOK | wxICON_ERROR);
        }
        return false;
    }
}

bool FtiEditor::Save() {
    if (!IsDirty()) {
        wxMessageBox(L"Nejsou k dispozici žádné neuložené změny.", L"Info", wxOK | wxICON_INFORMATION);
        return true;
    }
    return InternalSave(false);
}

bool FtiEditor::SilentSave() {
    if (!IsDirty()) return true;
    return InternalSave(true);
}
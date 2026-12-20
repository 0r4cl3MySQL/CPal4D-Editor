#include "PidEditor.h"
#include "PidEncoder.h"
#include <wx/msgdlg.h>
#include "DG_AddPidPerson.h"
#include "FtiDecoder.h"
#include <wx/dcbuffer.h>
#include "GlobalHistory.h"

// Modal dialog wrapper for creating a new PidEntry with a live 1:1 FTI font & color preview.
class PidAddDialogImpl : public DG_AddPidPerson {
private:
    PidEntry m_entry;
    std::vector<FtiEntry> m_ftiFonts;
    wxFont m_previewFont;

    void UpdatePreview() {
        int sel = ChC_FontSelection->GetSelection();
        if (sel >= 0 && sel < m_ftiFonts.size()) {
            const FtiEntry& f = m_ftiFonts[sel];

            int height = std::abs(f.height) > 0 ? std::abs(f.height) : 16;
            wxFontWeight weight = (f.weight >= 700) ? wxFONTWEIGHT_BOLD : wxFONTWEIGHT_NORMAL;
            wxFontStyle style = f.italic ? wxFONTSTYLE_ITALIC : wxFONTSTYLE_NORMAL;

            m_previewFont = wxFont(height, wxFONTFAMILY_DEFAULT, style, weight, f.underline, wxString::FromUTF8(f.faceName.c_str()));
            m_entry.fontId = f.id;
        }
        else {
            m_entry.fontId = -1;
        }

        m_entry.color = ClrPck_PersonTextColor->GetColour();
        WP_TextPreview->Refresh();
    }

public:
    PidAddDialogImpl(wxWindow* parent, int suggestedId, ProjectManager* pm, const std::filesystem::path& editRoot)
        : DG_AddPidPerson(parent)
    {
        SpnCtrl_PidId->SetValue(suggestedId);

        // Locate the project's .fti font table (preferring Edited/) to populate the font dropdown
        std::filesystem::path ftiPath;
        if (std::filesystem::exists(editRoot)) {
            for (const auto& entry : std::filesystem::recursive_directory_iterator(editRoot)) {
                if (entry.is_regular_file() && entry.path().extension() == ".fti") {
                    std::string relPath = std::filesystem::relative(entry.path(), editRoot).string();
                    std::filesystem::path editedPath = pm->GetEditedFilePath(relPath);

                    ftiPath = std::filesystem::exists(editedPath) ? editedPath : entry.path();
                    break;
                }
            }
        }

        if (!ftiPath.empty() && std::filesystem::exists(ftiPath)) {
            FtiScene ftiScene = FtiDecoder::Decode(ftiPath.string());
            m_ftiFonts = ftiScene.entries;

            for (const auto& f : m_ftiFonts) {
                ChC_FontSelection->Append(wxString::Format("ID: %d - %s", f.id, wxString::FromUTF8(f.faceName.c_str())));
            }
            if (!m_ftiFonts.empty()) ChC_FontSelection->SetSelection(0);
        }
        else {
            ChC_FontSelection->Append("FTI soubor nenalezen");
            ChC_FontSelection->SetSelection(0);
        }

        ChC_FontSelection->Bind(wxEVT_CHOICE, [this](wxCommandEvent&) { UpdatePreview(); });
        ClrPck_PersonTextColor->Bind(wxEVT_COLOURPICKER_CHANGED, [this](wxColourPickerEvent&) { UpdatePreview(); });

        // Live 1:1 subtitle text preview panel
        WP_TextPreview->SetDoubleBuffered(true);
        WP_TextPreview->SetBackgroundStyle(wxBG_STYLE_PAINT);
        WP_TextPreview->Bind(wxEVT_PAINT, [this](wxPaintEvent&) {
            wxAutoBufferedPaintDC dc(WP_TextPreview);
            wxSize size = WP_TextPreview->GetClientSize();

            dc.SetBrush(wxBrush(wxColour(30, 30, 30)));
            dc.SetPen(*wxTRANSPARENT_PEN);
            dc.DrawRectangle(0, 0, size.GetWidth(), size.GetHeight());

            if (m_previewFont.IsOk()) {
                dc.SetFont(m_previewFont);
                dc.SetTextForeground(m_entry.color);

                wxString text = L"Ahoj tady Čtyřlístek!";
                wxSize textSize = dc.GetTextExtent(text);

                int x = 10;
                int y = (size.GetHeight() - textSize.GetHeight()) / 2;
                dc.DrawText(text, x, y);
            }
            });

        Btn_Create->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
            m_entry.characterId = SpnCtrl_PidId->GetValue();
            m_entry.unk1 = 0;
            m_entry.shad = 0;
            EndModal(wxID_OK);
            });

        Btn_Cancel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { EndModal(wxID_CANCEL); });

        UpdatePreview();
    }

    PidEntry GetNewEntry() const { return m_entry; }
};

PidEditor::PidEditor(PidCanvas* canvas, ProjectManager* projectManager, wxStatusBar* statusBar)
    : m_canvas(canvas), m_projectManager(projectManager), m_statusBar(statusBar)
{
    if (m_canvas) {
        m_canvas->cb_AddPerson = [this]() {
            OnAction(EditorAction::AddString);
            };
        m_canvas->cb_Save = [this]() {
            OnAction(EditorAction::SaveMemory);
            };
    }
}

void PidEditor::LoadFile(const std::string& relativePath, const std::filesystem::path& editRoot) {
    if (!m_canvas) return;

    m_relativePath = relativePath;

    std::filesystem::path pidLoadPath = m_projectManager->GetEditedFilePath(relativePath);
    if (!std::filesystem::exists(pidLoadPath)) {
        pidLoadPath = editRoot / relativePath;
    }
    m_fileName = pidLoadPath.filename().string();

    if (m_canvas) m_canvas->ClearUnsavedChanges();
    if (m_statusBar) m_statusBar->SetStatusText("Načítání PID profilů postav...");

    m_scene = PidDecoder::Decode(pidLoadPath.string());

    std::vector<ProjectManager::DbPidRow> dbMods;
    if (m_projectManager) {
        dbMods = m_projectManager->GetAllPidModifications(relativePath);
    }

    m_canvas->LoadPidScene(m_scene, m_fileName, dbMods);

    if (m_statusBar) m_statusBar->SetStatusText(wxString::Format("PID načteno: Nalezeno %d profilů (Verze %s).", m_scene.totalCount, m_scene.version));
}

void PidEditor::Clear() {
    if (m_canvas) m_canvas->ClearCanvas();
    m_scene = PidScene();
}

void PidEditor::BuildPropertyGrid(wxPropertyGrid* pg) {
    wxPGProperty* cat = pg->Append(new wxPropertyCategory("Vlastnosti PID", "Cat_PID_Base"));
    pg->AppendIn(cat, new wxStringProperty("Zdrojový soubor", "pid_src", m_fileName))->ChangeFlag(wxPG_PROP_READONLY, true);
    pg->AppendIn(cat, new wxStringProperty("Verze formátu", "pid_ver", m_scene.version))->ChangeFlag(wxPG_PROP_READONLY, true);
    pg->AppendIn(cat, new wxIntProperty("Počet definic postav", "pid_count", m_scene.totalCount))->ChangeFlag(wxPG_PROP_READONLY, true);
}

bool PidEditor::IsDirty() const {
    return m_canvas ? m_canvas->HasUnsavedChanges() : false;
}

void PidEditor::OnAction(EditorAction action) {
    if (!m_canvas) return;

    if (action == EditorAction::ToggleEditMode) {
        m_canvas->ToggleEditMode();
        if (m_statusBar) m_statusBar->SetStatusText(m_canvas->IsEditMode() ? "PID Režim úprav zapnut." : "PID Režim úprav vypnut.");
    }
    else if (action == EditorAction::AddString) {
        SetDialogOpen(true);

        int highestId = -1;
        for (const auto& entry : m_canvas->GetEntries()) {
            if (entry.characterId > highestId) highestId = entry.characterId;
        }

        PidAddDialogImpl dlg(m_canvas, highestId + 1, m_projectManager, m_projectManager->GetCurrentProject().projectRoot / "Edit");
        if (dlg.ShowModal() == wxID_OK) {
            m_canvas->InjectNewEntry(dlg.GetNewEntry());
            if (m_statusBar) m_statusBar->SetStatusText("Nový PID záznam přidán do paměti.");
        }

        SetDialogOpen(false);
    }
    else if (action == EditorAction::SaveMemory) {
        Save();
    }
}

// Deletes the Edited .pid file and DB records, clears undo history, and reloads the original file.
void PidEditor::RevertChanges() {
    if (!m_projectManager || m_relativePath.empty()) return;

    int answer = wxMessageBox(L"Opravdu chcete vymazat veškeré úpravy a obnovit původní PID slovník ze hry?",
        L"Potvrzení obnovy", wxYES_NO | wxNO_DEFAULT | wxICON_WARNING);

    if (answer == wxYES) {
        m_projectManager->ClearPidModifications(m_relativePath);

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

// Commits active cell edits, saves modified rows to SQLite, and encodes the binary .pid file to Edited/.
bool PidEditor::InternalSave(bool silent) {
    if (!m_projectManager || !m_canvas) return false;

    m_canvas->ExitEditModeAndClear();

    auto modifiedRows = m_canvas->GetModifiedRows();
    for (const auto& row : modifiedRows) {
        m_projectManager->SavePidModification(m_relativePath, row.characterId, row.r, row.g, row.b, row.fontId);
    }

    PidScene currentScene = m_canvas->GetScene();
    std::filesystem::path savePath = m_projectManager->GetEditedFilePath(m_relativePath);

    if (PidEncoder::Encode(savePath, currentScene)) {
        m_canvas->ClearUnsavedChanges();

        if (m_statusBar) m_statusBar->SetStatusText(silent ? "Auto-Save: PID profily uloženy." : "PID soubor úspěšně uložen do Edited složky.");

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

bool PidEditor::Save() {
    if (!IsDirty()) {
        wxMessageBox(L"Nejsou k dispozici žádné neuložené změny.", L"Info", wxOK | wxICON_INFORMATION);
        return true;
    }
    return InternalSave(false);
}

bool PidEditor::SilentSave() {
    if (!IsDirty()) return true;
    return InternalSave(true);
}
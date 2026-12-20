#include "HEditor.h"
#include "HEncoder.h"
#include "GlobalHistory.h"
#include <wx/msgdlg.h>

HEditor::HEditor(HCanvas* canvas, wxStatusBar* statusBar, ProjectManager* pm)
    : m_canvas(canvas), m_statusBar(statusBar), m_projectManager(pm) {}

// Loads a .h file (preferring Edited/), populates the syntax-highlighted canvas, and displays an informational notice.
void HEditor::LoadFile(const std::string& relativePath, const std::filesystem::path& editRoot) {
    if (!m_canvas) return;
    m_relativePath = relativePath;

    std::filesystem::path fullPath = m_projectManager->GetEditedFilePath(relativePath);
    if (!std::filesystem::exists(fullPath)) {
        fullPath = editRoot / relativePath;
    }

    m_fileName = fullPath.filename().string();
    m_fileSize = std::filesystem::exists(fullPath) ? std::filesystem::file_size(fullPath) : 0;

    m_scene = HDecoder::Decode(fullPath.string());
    m_canvas->LoadHScene(m_scene);
    m_canvas->SetEditMode(false);
    m_canvas->MarkSaved();

    if (m_statusBar) {
        m_statusBar->SetStatusText(wxString::Format(L"Hlavičkový soubor (.h) načten (%d řádků).", m_scene.lineCount));
    }

    // Inform the user that .h files are development leftovers and do not affect the compiled game
    wxMessageBox(
        L"Tento soubor (.h) nic ve hře nezmění — jedná se pouze o pozůstatek z vývoje hry (hlavičkový soubor ze zdrojových kódů).",
        L"Informace o souboru (.h)",
        wxOK | wxICON_INFORMATION,
        m_canvas
    );
}

void HEditor::Clear() {
    if (m_canvas) m_canvas->ClearCanvas();
    m_scene = HScene();
    m_fileSize = 0;
}

// Populates the PropertyGrid with read-only file size, line count, and #define macro count.
void HEditor::BuildPropertyGrid(wxPropertyGrid* pg) {
    wxPGProperty* catBase = pg->Append(new wxPropertyCategory(L"Vlastnosti hlavičkového souboru (.h)", "Cat_H_Base"));
    pg->AppendIn(catBase, new wxStringProperty(L"Zdrojový soubor", "h_src", m_fileName))->ChangeFlag(wxPG_PROP_READONLY, true);
    pg->AppendIn(catBase, new wxStringProperty(L"Velikost na disku", "h_size", wxString::Format("%ju B", m_fileSize)))->ChangeFlag(wxPG_PROP_READONLY, true);
    pg->AppendIn(catBase, new wxIntProperty(L"Počet řádků", "h_lines", m_scene.lineCount))->ChangeFlag(wxPG_PROP_READONLY, true);
    pg->AppendIn(catBase, new wxIntProperty(L"Počet #define maker", "h_defs", m_scene.defineCount))->ChangeFlag(wxPG_PROP_READONLY, true);
}

// Toggles read-only lock on ToggleEditMode or triggers Save on SaveMemory.
void HEditor::OnAction(EditorAction action) {
    if (!m_canvas) return;
    if (action == EditorAction::ToggleEditMode) {
        bool next = !m_canvas->IsEditMode();
        m_canvas->SetEditMode(next);
        if (m_statusBar) m_statusBar->SetStatusText(next ? L"H Editor ODEMČEN." : L"H Editor UZAMČEN.");
    }
    else if (action == EditorAction::SaveMemory) {
        Save();
    }
}

bool HEditor::IsDirty() const { return m_canvas ? m_canvas->HasUnsavedChanges() : false; }

bool HEditor::Save() {
    if (!IsDirty()) {
        wxMessageBox(L"Nejsou k dispozici žádné neuložené změny.", L"Info", wxOK | wxICON_INFORMATION);
        return true;
    }
    return InternalSave(false);
}

bool HEditor::SilentSave() {
    if (!IsDirty()) return true;
    return InternalSave(true);
}

// Writes the edited header text to the project's Edited folder and clears the dirty flag.
bool HEditor::InternalSave(bool silent) {
    if (!m_canvas || !m_projectManager) return false;
    std::filesystem::path savePath = m_projectManager->GetEditedFilePath(m_relativePath);
    std::string content = m_canvas->GetText().ToStdString();

    if (!HEncoder::Encode(savePath.string(), content)) {
        if (!silent) wxMessageBox(L"Nepodařilo se uložit .h soubor!", L"Chyba", wxOK | wxICON_ERROR);
        return false;
    }

    m_scene.content = content;
    m_fileSize = content.size();
    m_canvas->MarkSaved();

    if (m_statusBar) m_statusBar->SetStatusText(silent ? L"Auto-Save: .h uložen." : L"Soubor .h uložen do složky Edited.");
    if (!silent) {
        wxMessageBox(wxString::Format(L"Soubor byl uložen:\n%s", savePath.filename().string()), L"Uloženo", wxOK | wxICON_INFORMATION);
    }
    return true;
}

// Deletes the Edited .h file, clears undo history, and reloads the original file.
void HEditor::RevertChanges() {
    if (!m_projectManager || m_relativePath.empty()) return;
    if (wxMessageBox(L"Opravdu chcete obnovit původní .h soubor?", L"Potvrzení", wxYES_NO | wxICON_WARNING) == wxYES) {
        std::filesystem::path editedPath = m_projectManager->GetEditedFilePath(m_relativePath);
        if (std::filesystem::exists(editedPath)) std::filesystem::remove(editedPath);
        GlobalHistory::GetInstance().ClearHistory();
        LoadFile(m_relativePath, m_projectManager->GetCurrentProject().projectRoot / "Edit");
    }
}
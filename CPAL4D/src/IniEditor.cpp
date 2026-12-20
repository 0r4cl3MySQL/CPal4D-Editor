#include "IniEditor.h"
#include "IniEncoder.h"
#include <fstream>
#include <wx/msgdlg.h>
#include "GlobalHistory.h"

// Undo/redo command that persists INI text snapshots to both SQLite and the Edited file on disk.
class IniSaveCommand : public ICommand {
private:
    std::string m_relativePath;
    std::string m_oldContent;
    std::string m_newContent;
    ProjectManager* m_pm;
    IniCanvas* m_canvas;

public:
    IniSaveCommand(const std::string& path, const std::string& oldC, const std::string& newC, ProjectManager* pm, IniCanvas* canvas)
        : m_relativePath(path), m_oldContent(oldC), m_newContent(newC), m_pm(pm), m_canvas(canvas) {}

    void Execute() override {
        m_pm->SaveIniModification(m_relativePath, m_newContent);
        IniEncoder::Encode(m_pm->GetEditedFilePath(m_relativePath).string(), m_newContent);

        if (m_canvas) {
            IniScene scene = IniDecoder::Decode(m_pm->GetEditedFilePath(m_relativePath).string());
            bool wasEditing = m_canvas->IsEditMode();
            m_canvas->LoadIniScene(scene);
            m_canvas->SetEditMode(wasEditing);
            m_canvas->MarkSaved();
        }
    }

    void Undo() override {
        m_pm->SaveIniModification(m_relativePath, m_oldContent);
        IniEncoder::Encode(m_pm->GetEditedFilePath(m_relativePath).string(), m_oldContent);

        if (m_canvas) {
            IniScene scene = IniDecoder::Decode(m_pm->GetEditedFilePath(m_relativePath).string());
            bool wasEditing = m_canvas->IsEditMode();
            m_canvas->LoadIniScene(scene);
            m_canvas->SetEditMode(wasEditing);
            m_canvas->MarkSaved();
        }
    }

    std::string GetModuleName() const override { return "INI Editor"; }
    std::string GetDescription() const override { return "Uložení INI konfigurace"; }
};

IniEditor::IniEditor(IniCanvas* canvas, wxStatusBar* statusBar, ProjectManager* pm)
    : m_canvas(canvas), m_statusBar(statusBar), m_projectManager(pm)
{
    if (m_canvas) {
        m_canvas->cb_ShowNodeGraph = [this]() {
            this->OnAction(EditorAction::ToggleSpectrogram);
            };
    }
}

// Decodes the .ini file (preferring Edited/), populates the canvas in read-only mode, and updates the status bar.
void IniEditor::LoadFile(const std::string& relativePath, const std::filesystem::path& editRoot) {
    if (!m_canvas) return;
    m_relativePath = relativePath;

    std::filesystem::path fullPath = m_projectManager->GetEditedFilePath(relativePath);
    if (!std::filesystem::exists(fullPath)) {
        fullPath = editRoot / relativePath;
    }

    m_fileName = fullPath.filename().string();
    m_fileSize = std::filesystem::file_size(fullPath);

    if (m_statusBar) m_statusBar->SetStatusText("Načítání INI konfigurace...");

    m_scene = IniDecoder::Decode(fullPath.string());
    m_canvas->LoadIniScene(m_scene);
    m_canvas->SetEditMode(false);
    m_canvas->MarkSaved();

    if (m_statusBar) m_statusBar->SetStatusText(wxString::Format("INI soubor načten. Nalezeno %d herních sekcí.", (int)m_scene.parsedSections.size()));
}

void IniEditor::Clear() {
    if (m_canvas) m_canvas->ClearCanvas();
    m_scene = IniScene();
    m_fileSize = 0;
}

// Populates the PropertyGrid with read-only file metadata and collapsed categories for each [Section].
void IniEditor::BuildPropertyGrid(wxPropertyGrid* pg) {
    wxPGProperty* catBase = pg->Append(new wxPropertyCategory("Základní Vlastnosti INI", "Cat_INI_Base"));
    pg->AppendIn(catBase, new wxStringProperty("Zdrojový soubor", "ini_src", m_fileName))->ChangeFlag(wxPG_PROP_READONLY, true);
    pg->AppendIn(catBase, new wxStringProperty("Velikost na disku", "ini_size", wxString::Format("%ju Bytes", m_fileSize)))->ChangeFlag(wxPG_PROP_READONLY, true);

    wxPGProperty* catStruct = pg->Append(new wxPropertyCategory("Struktura Configu", "Cat_INI_Struct"));
    pg->AppendIn(catStruct, new wxIntProperty("Počet sekcí", "ini_sec_count", (int)m_scene.parsedSections.size()))->ChangeFlag(wxPG_PROP_READONLY, true);

    for (size_t i = 0; i < m_scene.parsedSections.size(); i++) {
        const auto& sec = m_scene.parsedSections[i];

        wxString secTitle = wxString::Format("[%s] (%d klíčů)", wxString::FromUTF8(sec.name.c_str()), (int)sec.items.size());
        wxPGProperty* catSec = pg->AppendIn(catStruct, new wxPropertyCategory(secTitle, wxString::Format("ini_sec_cat_%d", (int)i)));

        for (size_t j = 0; j < sec.items.size(); j++) {
            const auto& kv = sec.items[j];
            wxString propName = wxString::Format("ini_sec_%d_kv_%d", (int)i, (int)j);
            pg->AppendIn(catSec, new wxStringProperty(wxString::FromUTF8(kv.key.c_str()), propName, wxString::FromUTF8(kv.value.c_str())))->ChangeFlag(wxPG_PROP_READONLY, true);
        }

        pg->Collapse(catSec);
    }
}

// Handles Edit Mode toggle (with Master Config safety warning), read-only Node Graph toggle, and Save.
void IniEditor::OnAction(EditorAction action) {
    if (!m_canvas) return;

    if (action == EditorAction::ToggleEditMode) {
        if (m_canvas->IsGraphShown()) {
            m_canvas->ToggleNodeGraph();
            if (m_statusBar) m_statusBar->SetStatusText(L"Režim: Textový editor");
        }

        if (!m_canvas->IsEditMode()) {
            int result = wxMessageBox(
                L"VAROVÁNÍ: Tento soubor slouží jako Master Config pro všechny minihry a boot sekvence enginu.\n\nNesprávná úprava může způsobit pád celé hry. Opravdu chcete odemknout textový editor?",
                L"Master Config Varování", wxYES_NO | wxICON_WARNING | wxNO_DEFAULT);

            if (result == wxYES) {
                m_canvas->SetEditMode(true);
                if (m_statusBar) m_statusBar->SetStatusText(L"INI Editor ODEMČEN. Postupujte opatrně.");
            }
        }
        else {
            m_canvas->SetEditMode(false);
            if (m_statusBar) m_statusBar->SetStatusText(L"INI Editor UZAMČEN.");
        }
    }
    else if (action == EditorAction::ToggleNodeGraph) {
        if (m_canvas->IsEditMode()) {
            wxMessageBox(L"Před zobrazením Node Graphu musíte nejprve uzamknout textový editor (CTRL+E).", L"Info", wxOK | wxICON_INFORMATION);
            return;
        }

        m_canvas->ToggleNodeGraph();

        if (m_statusBar) {
            m_statusBar->SetStatusText(m_canvas->IsGraphShown() ? L"Režim: Node Graph (Pouze pro čtení)" : L"Režim: Textový editor");
        }
    }
    else if (action == EditorAction::SaveMemory) {
        Save();
    }
}

bool IniEditor::IsDirty() const { return m_canvas ? m_canvas->HasUnsavedChanges() : false; }

bool IniEditor::Save() {
    if (!IsDirty()) {
        wxMessageBox(L"Nejsou k dispozici žádné neuložené změny.", L"Info", wxOK | wxICON_INFORMATION);
        return true;
    }
    return InternalSave(false);
}

bool IniEditor::SilentSave() {
    if (!IsDirty()) return true;
    return InternalSave(true);
}

// Executes an undoable IniSaveCommand to persist the modified text to SQLite and Edited/.
bool IniEditor::InternalSave(bool silent) {
    if (!m_canvas || !m_projectManager) return false;

    std::filesystem::path savePath = m_projectManager->GetEditedFilePath(m_relativePath);

    std::string oldContent = m_projectManager->GetIniModification(m_relativePath).content;
    if (oldContent.empty()) oldContent = m_scene.content;

    m_scene.content = m_canvas->GetText().ToStdString();
    std::string newContent = m_scene.content;

    auto saveCommand = std::make_shared<IniSaveCommand>(m_relativePath, oldContent, newContent, m_projectManager, m_canvas);
    saveCommand->Execute();
    GlobalHistory::GetInstance().AddCommand(saveCommand);

    m_fileSize = m_scene.content.size();

    if (m_statusBar) {
        m_statusBar->SetStatusText(silent ? "Auto-Save: INI uložen." : "INI soubor úspěšně uložen do Edited složky.");
    }

    if (!silent) {
        wxMessageBox(wxString::Format("Změny byly úspěšně uloženy do DB a fyzického souboru:\n%s", savePath.filename().string()),
            "Uloženo", wxOK | wxICON_INFORMATION);
    }

    return true;
}

// Deletes the Edited .ini file and DB record, clears undo history, and reloads the original file.
void IniEditor::RevertChanges() {
    if (!m_projectManager || m_relativePath.empty()) return;

    if (wxMessageBox(L"Opravdu chcete vymazat veškeré úpravy a obnovit původní INI ze hry?", L"Potvrzení", wxYES_NO | wxICON_WARNING) == wxYES) {
        m_projectManager->ClearIniModifications(m_relativePath);

        std::filesystem::path editedPath = m_projectManager->GetEditedFilePath(m_relativePath);
        if (std::filesystem::exists(editedPath)) std::filesystem::remove(editedPath);

        GlobalHistory::GetInstance().ClearHistory();
        LoadFile(m_relativePath, m_projectManager->GetCurrentProject().projectRoot / "Edit");
        wxMessageBox(L"Soubor byl úspěšně obnoven.", L"Obnoveno", wxOK | wxICON_INFORMATION);
    }
}
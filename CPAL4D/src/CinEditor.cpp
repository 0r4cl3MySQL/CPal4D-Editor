#include "CinEditor.h"
#include "CinEncoder.h"
#include "GlobalHistory.h"
#include "DG_EditCin.h"
#include <wx/msgdlg.h>
#include <wx/textdlg.h>
#include <sstream>

// Generic lambda-backed undo/redo command for CIN configuration dialog edits.
class CinEditCommand : public ICommand {
private:
    std::function<void()> m_undo, m_execute;
public:
    CinEditCommand(std::function<void()> undo, std::function<void()> execute)
        : m_undo(std::move(undo)), m_execute(std::move(execute)) {}
    void Execute() override { m_execute(); }
    void Undo() override { m_undo(); }
    std::string GetModuleName() const override { return "CIN Editor"; }
    std::string GetDescription() const override { return "Změna boot konfigurace enginu"; }
};

// Modal dialog wrapper for editing .cin engine boot parameters and global file dependencies.
class CinDialogImpl : public DG_EditCin {
public:
    CinScene resultScene;

    CinDialogImpl(wxWindow* parent, const CinScene& current, const std::filesystem::path& editRoot)
        : DG_EditCin(parent), resultScene(current) {

        TxtCtrl_RegKey->SetValue(current.regKey);
        m_textCtrl8->SetValue(current.gameName);
        m_textCtrl9->SetValue(current.windowTitle);
        SpnCtrl_WindowWidth->SetValue(current.width);
        SpnCtrl_WindowHeight->SetValue(current.height);
        SpnCtrl_ColorDepth->SetValue(current.bpp);
        SpnCtrl_AudioChannels->SetValue(current.audioChannels);
        SpnCtrl_AudioFreqTitle->SetValue(current.audioSampleRate);
        SpnCtrl_AudioBits->SetValue(current.audioBits);

        for (const auto& file : current.linkedFiles) {
            LstBx_GlobalBinds->Append(file);
        }

        // File picker that converts selected paths into CPal2D-relative backslash paths (max 63 chars)
        Btn_AddBind->Bind(wxEVT_BUTTON, [this, editRoot](wxCommandEvent&) {
            std::string defaultDir = (editRoot / "Exported-cdromek.res").string();

            wxFileDialog openFileDialog(this, L"Vyberte soubor závislosti", defaultDir, "",
                "Engine soubory|*.rom;*.gfx;*.cbx;*.ani;*.pth;*.spr;*.flt;*.ans;*.pa;*.lev;*.tlk;*.lay;*.dsk;*.itm;*.mnu;*.def;*.pid;*.fti;*.gid;*.txf;*.cin;*.ini;*.crs;*.wav;*.ogg;*.mp3;*.avi;*.smk;*.mp4;*.txt;*.res|Všechny soubory (*.*)|*.*",
                wxFD_OPEN | wxFD_FILE_MUST_EXIST);

            if (openFileDialog.ShowModal() == wxID_CANCEL) return;

            std::string absPath = openFileDialog.GetPath().ToStdString();
            std::string relPath = absPath;

            // Strip the project/archive root prefix to obtain an engine-relative path
            std::string cdromekStr = (editRoot / "Exported-cdromek.res").string();
            std::string speechStr = (editRoot / "Exported-speech.res").string();
            std::string baseStr = editRoot.string();

            if (absPath.find(cdromekStr) == 0) {
                relPath = absPath.substr(cdromekStr.length() + 1);
            }
            else if (absPath.find(speechStr) == 0) {
                relPath = absPath.substr(speechStr.length() + 1);
            }
            else if (absPath.find(baseStr) == 0) {
                relPath = absPath.substr(baseStr.length() + 1);
            }

            // CPal2D strictly expects Windows backslash separators
            std::replace(relPath.begin(), relPath.end(), '/', '\\');

            if (relPath.length() > 63) {
                wxMessageBox(L"Výsledná cesta k souboru je příliš dlouhá (max 63 znaků)!", L"Chyba", wxICON_ERROR);
                return;
            }

            LstBx_GlobalBinds->Append(wxString::From8BitData(relPath.c_str()));
            });

        Btn_RemoveBind->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
            int sel = LstBx_GlobalBinds->GetSelection();
            if (sel != wxNOT_FOUND) LstBx_GlobalBinds->Delete(sel);
            });

        Btn_Edit->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
            resultScene.regKey = TxtCtrl_RegKey->GetValue().ToStdString();
            resultScene.gameName = m_textCtrl8->GetValue().ToStdString();
            resultScene.windowTitle = m_textCtrl9->GetValue().ToStdString();
            resultScene.width = SpnCtrl_WindowWidth->GetValue();
            resultScene.height = SpnCtrl_WindowHeight->GetValue();
            resultScene.bpp = SpnCtrl_ColorDepth->GetValue();
            resultScene.audioChannels = SpnCtrl_AudioChannels->GetValue();
            resultScene.audioSampleRate = SpnCtrl_AudioFreqTitle->GetValue();
            resultScene.audioBits = SpnCtrl_AudioBits->GetValue();

            resultScene.linkedFiles.clear();
            for (unsigned int i = 0; i < LstBx_GlobalBinds->GetCount(); i++) {
                resultScene.linkedFiles.push_back(LstBx_GlobalBinds->GetString(i).ToStdString());
            }

            EndModal(wxID_OK);
            });
        Btn_Cancel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { EndModal(wxID_CANCEL); });
    }
};

CinEditor::CinEditor(CinCanvas* canvas, wxStatusBar* statusBar, ProjectManager* pm)
    : m_canvas(canvas), m_statusBar(statusBar), m_projectManager(pm) {}

// Decodes the .cin file, overlays any saved DB modifications, and populates the graph canvas.
void CinEditor::LoadFile(const std::string& relativePath, const std::filesystem::path& editRoot) {
    if (!m_canvas) return;
    m_relativePath = relativePath;
    std::filesystem::path fullPath = editRoot / relativePath;
    m_fileName = fullPath.filename().string();

    m_scene = CinDecoder::Decode(fullPath.string());

    if (m_projectManager) {
        auto dbMod = m_projectManager->GetCinModification(m_relativePath);
        if (dbMod.exists) {
            m_scene.regKey = dbMod.regKey;
            m_scene.gameName = dbMod.gameName;
            m_scene.windowTitle = dbMod.windowTitle;
            m_scene.width = dbMod.width;
            m_scene.height = dbMod.height;
            m_scene.bpp = dbMod.bpp;
            m_scene.audioChannels = dbMod.audioChannels;
            m_scene.audioSampleRate = dbMod.audioSampleRate;
            m_scene.audioBits = dbMod.audioBits;

            m_scene.linkedFiles.clear();
            std::stringstream ss(dbMod.linkedFilesStr);
            std::string item;
            while (std::getline(ss, item, '|')) {
                if (!item.empty()) m_scene.linkedFiles.push_back(item);
            }
        }
    }

    m_isDirty = false;
    m_canvas->LoadCinScene(m_scene);
    if (m_statusBar) m_statusBar->SetStatusText("CIN Konfigurace načtena.");
}

// Clears the canvas, loaded scene, and dirty flag.
void CinEditor::Clear() {
    if (m_canvas) m_canvas->ClearCanvas();
    m_scene = CinScene();
    m_isDirty = false;
}

// Populates the PropertyGrid with read-only boot metadata, display/audio settings, and linked files.
void CinEditor::BuildPropertyGrid(wxPropertyGrid* pg) {
    m_pg = pg;
    pg->Clear();
    wxPGProperty* catBase = pg->Append(new wxPropertyCategory("Základní Boot Vlastnosti", "Cat_CIN_Base"));
    pg->AppendIn(catBase, new wxStringProperty("Verze Enginu", "cin_ver", m_scene.header))->ChangeFlag(wxPG_PROP_READONLY, true);
    pg->AppendIn(catBase, new wxStringProperty("Registry Cesta", "cin_reg", m_scene.regKey))->ChangeFlag(wxPG_PROP_READONLY, true);
    pg->AppendIn(catBase, new wxStringProperty("Název Hry", "cin_name", m_scene.gameName))->ChangeFlag(wxPG_PROP_READONLY, true);
    pg->AppendIn(catBase, new wxStringProperty("Název Okna", "cin_win", m_scene.windowTitle))->ChangeFlag(wxPG_PROP_READONLY, true);

    wxPGProperty* catDisp = pg->Append(new wxPropertyCategory("Zobrazení a Zvuk", "Cat_CIN_Disp"));
    wxString resStr = wxString::Format("%d x %d (%d bit)", m_scene.width, m_scene.height, m_scene.bpp);
    pg->AppendIn(catDisp, new wxStringProperty("Rozlišení", "cin_res", resStr))->ChangeFlag(wxPG_PROP_READONLY, true);

    wxString audStr = wxString::Format("%d Hz (%d bit), %d Ch", m_scene.audioSampleRate, m_scene.audioBits, m_scene.audioChannels);
    pg->AppendIn(catDisp, new wxStringProperty("Kvalita Zvuku", "cin_aud", audStr))->ChangeFlag(wxPG_PROP_READONLY, true);

    wxPGProperty* catDeps = pg->Append(new wxPropertyCategory("Globální závislosti (Soubory)", "Cat_CIN_Deps"));
    pg->AppendIn(catDeps, new wxIntProperty("Počet souborů", "cin_dep_count", (int)m_scene.linkedFiles.size()))->ChangeFlag(wxPG_PROP_READONLY, true);

    for (size_t i = 0; i < m_scene.linkedFiles.size(); ++i) {
        wxString propName = wxString::Format("cin_dep_%d", (int)i);
        pg->AppendIn(catDeps, new wxStringProperty(wxString::Format("Soubor %d", (int)i + 1), propName, m_scene.linkedFiles[i]))->ChangeFlag(wxPG_PROP_READONLY, true);
    }
}

// Opens the modal CIN edit dialog on ToggleEditMode (pushing changes to undo history) or triggers Save.
void CinEditor::OnAction(EditorAction action) {
    if (action == EditorAction::ToggleEditMode) {
        SetDialogOpen(true);

        CinScene oldScene = m_scene;
        std::filesystem::path editRoot = m_projectManager->GetCurrentProject().projectRoot / "Edit";

        CinDialogImpl dlg(m_canvas, m_scene, editRoot);
        if (dlg.ShowModal() == wxID_OK) {
            CinScene newScene = dlg.resultScene;
            auto execute = [this, newScene]() {
                m_scene = newScene;
                m_canvas->LoadCinScene(m_scene);
                m_isDirty = true;
                if (m_pg) BuildPropertyGrid(m_pg);
                };
            auto undo = [this, oldScene]() {
                m_scene = oldScene;
                m_canvas->LoadCinScene(m_scene);
                m_isDirty = true;
                if (m_pg) BuildPropertyGrid(m_pg);
                };
            GlobalHistory::GetInstance().AddCommand(std::make_shared<CinEditCommand>(undo, execute));
            execute();
        }

        SetDialogOpen(false);
    }
    else if (action == EditorAction::SaveMemory) {
        Save();
    }
}

bool CinEditor::IsDirty() const {
    return m_isDirty;
}

bool CinEditor::Save() {
    if (!m_isDirty) {
        wxMessageBox(L"Nejsou k dispozici žádné neuložené změny.", L"Info", wxOK | wxICON_INFORMATION);
        return true;
    }
    return InternalSave(false);
}

bool CinEditor::SilentSave() {
    if (!m_isDirty) return true;
    return InternalSave(true);
}

// Persists modified CIN fields to the project database and encodes the binary .cin file to Edited/.
bool CinEditor::InternalSave(bool silent) {
    if (!m_projectManager || !m_isDirty) return false;

    ProjectManager::DbCinRow dbRow;
    dbRow.regKey = m_scene.regKey;
    dbRow.gameName = m_scene.gameName;
    dbRow.windowTitle = m_scene.windowTitle;
    dbRow.width = m_scene.width;
    dbRow.height = m_scene.height;
    dbRow.bpp = m_scene.bpp;
    dbRow.audioChannels = m_scene.audioChannels;
    dbRow.audioSampleRate = m_scene.audioSampleRate;
    dbRow.audioBits = m_scene.audioBits;

    std::string serializedFiles = "";
    for (size_t i = 0; i < m_scene.linkedFiles.size(); ++i) {
        serializedFiles += m_scene.linkedFiles[i];
        if (i < m_scene.linkedFiles.size() - 1) serializedFiles += "|";
    }
    dbRow.linkedFilesStr = serializedFiles;

    m_projectManager->SaveCinModification(m_relativePath, dbRow);

    std::filesystem::path savePath = m_projectManager->GetEditedFilePath(m_relativePath);
    bool success = CinEncoder::Encode(savePath.string(), m_scene);

    if (success) {
        m_isDirty = false;
        if (m_statusBar) m_statusBar->SetStatusText(silent ? "Auto-Save: CIN uloženo." : "CIN úspěšně uloženo!");
        if (!silent) wxMessageBox(L"Konfigurace Enginu byla úspěšně uložena!", L"Uloženo", wxOK | wxICON_INFORMATION);
        return true;
    }
    else {
        if (!silent) wxMessageBox(L"Nepodařilo se zapsat CIN soubor na disk!", L"Chyba uložení", wxOK | wxICON_ERROR);
        return false;
    }
}

// Deletes the Edited .cin file and DB record, clears undo history, and reloads the original file.
void CinEditor::RevertChanges() {
    if (!m_projectManager || m_relativePath.empty()) return;

    if (wxMessageBox(L"Opravdu chcete obnovit původní boot konfiguraci enginu?", L"Potvrzení", wxYES_NO | wxICON_WARNING) == wxYES) {
        std::filesystem::path editedPath = m_projectManager->GetEditedFilePath(m_relativePath);
        if (std::filesystem::exists(editedPath)) std::filesystem::remove(editedPath);
        m_projectManager->ClearCinModifications(m_relativePath);
        GlobalHistory::GetInstance().ClearHistory();
        LoadFile(m_relativePath, m_projectManager->GetCurrentProject().projectRoot / "Edit");
        if (m_pg) BuildPropertyGrid(m_pg);
        wxMessageBox(L"Soubor byl úspěšně obnoven.", L"Obnoveno", wxOK | wxICON_INFORMATION);
    }
}
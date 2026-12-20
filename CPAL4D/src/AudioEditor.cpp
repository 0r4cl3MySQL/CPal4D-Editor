#include "AudioEditor.h"
#include "GlobalHistory.h"
#include "ProjectManager.h"
#include <wx/msgdlg.h>
#include <wx/progdlg.h>

AudioEditor::AudioEditor(AudioCanvas* canvas, ProjectManager* projectManager, wxStatusBar* statusBar)
    : m_canvas(canvas), m_projectManager(projectManager), m_statusBar(statusBar) {}

// Loads an audio file (preferring Edited/ if present) into AudioCanvas and caches format metadata.
void AudioEditor::LoadFile(const std::string& relativePath, const std::filesystem::path& editRoot) {
    if (!m_canvas) return;
    m_relativePath = relativePath;

    std::filesystem::path fullPath = editRoot / relativePath;
    if (m_projectManager && m_projectManager->IsProjectLoaded()) {
        std::filesystem::path editedPath = m_projectManager->GetEditedFilePath(relativePath);
        if (std::filesystem::exists(editedPath)) {
            fullPath = editedPath;
        }
    }

    m_fileName = fullPath.filename().string();
    if (m_statusBar) m_statusBar->SetStatusText("Načítání zvukové stopy...");

    m_fileSize = std::filesystem::exists(fullPath) ? std::filesystem::file_size(fullPath) : 0;

    if (m_canvas->LoadAudioFile(fullPath.string(), m_format, m_sampleRate, m_channels, m_duration)) {
        if (m_statusBar) m_statusBar->SetStatusText("Zvukový editor načten.");
        m_canvas->SetFocus();
    }
    else {
        if (m_statusBar) m_statusBar->SetStatusText("Chyba při dekódování zvuku.");
        m_format = "Neznámý";
        m_sampleRate = "-";
        m_channels = "-";
        m_duration = "-";
    }
}

void AudioEditor::Undo() {
    GlobalHistory::GetInstance().Undo();
    if (m_canvas) m_canvas->Refresh();
}

void AudioEditor::Redo() {
    GlobalHistory::GetInstance().Redo();
    if (m_canvas) m_canvas->Refresh();
}

void AudioEditor::Clear() {
    if (m_canvas) m_canvas->ClearCanvas();
    m_format.clear();
    m_sampleRate.clear();
    m_channels.clear();
    m_duration.clear();
    m_fileSize = 0;
}

void AudioEditor::BuildPropertyGrid(wxPropertyGrid* pg) {
    if (!m_canvas) return;

    wxPGProperty* catBase = pg->Append(new wxPropertyCategory("Vlastnosti zvuku", "Cat_SND_Base"));
    pg->AppendIn(catBase, new wxStringProperty("Název souboru", "snd_name", m_fileName))->ChangeFlag(wxPG_PROP_READONLY, true);
    pg->AppendIn(catBase, new wxStringProperty("Formát", "snd_fmt", m_format))->ChangeFlag(wxPG_PROP_READONLY, true);
    pg->AppendIn(catBase, new wxStringProperty("Cesta", "snd_path", m_relativePath))->ChangeFlag(wxPG_PROP_READONLY, true);
    pg->AppendIn(catBase, new wxStringProperty("Délka stopy", "snd_dur", m_duration))->ChangeFlag(wxPG_PROP_READONLY, true);
    pg->AppendIn(catBase, new wxStringProperty("Vzorkovací frekvence", "snd_sr", m_sampleRate))->ChangeFlag(wxPG_PROP_READONLY, true);
    pg->AppendIn(catBase, new wxStringProperty("Kanály", "snd_ch", m_channels))->ChangeFlag(wxPG_PROP_READONLY, true);
    pg->AppendIn(catBase, new wxStringProperty("Velikost na disku", "snd_size", std::to_string(m_fileSize) + " B"))->ChangeFlag(wxPG_PROP_READONLY, true);

    wxPGProperty* catTrack = pg->Append(new wxPropertyCategory("Vlastnosti stopy", "Cat_SND_Track"));
    pg->AppendIn(catTrack, new wxStringProperty("Název stopy", "Název stopy", m_canvas->GetSelectedTrackName()));

    const auto& meta = m_canvas->GetMetadata();
    if (!meta.empty()) {
        wxPGProperty* catMeta = pg->Append(new wxPropertyCategory("Metadata", "Cat_SND_Meta"));
        int idx = 0;
        for (const auto& [k, v] : meta) {
            pg->AppendIn(catMeta, new wxStringProperty(wxString::FromUTF8(k), wxString::Format("snd_meta_%d", idx++), wxString::FromUTF8(v)))
                ->ChangeFlag(wxPG_PROP_READONLY, true);
        }
    }
}

void AudioEditor::OnPropertyChanged(wxPropertyGridEvent& event) {
    if (event.GetProperty()->GetName() == "Název stopy" && m_canvas) {
        m_canvas->SetSelectedTrackName(event.GetProperty()->GetValueAsString().ToStdString());
    }
}

// Dispatches toolbar/shortcut actions to AudioCanvas (blocks destructive edits while playback is active).
void AudioEditor::OnAction(EditorAction action) {
    if (!m_canvas) return;

    bool isPlaying = m_canvas->IsPlaying();
    if (isPlaying &&
        action != EditorAction::Play &&
        action != EditorAction::Pause &&
        action != EditorAction::Stop &&
        action != EditorAction::SkipForward &&
        action != EditorAction::SkipBackward) {
        return;
    }

    switch (action) {
    case EditorAction::Play: m_canvas->TogglePlay(); break;
    case EditorAction::Pause: m_canvas->Pause(); break;
    case EditorAction::Stop: m_canvas->Stop(); break;
    case EditorAction::SkipForward: m_canvas->Skip(5.0f); break;
    case EditorAction::SkipBackward: m_canvas->Skip(-5.0f); break;
    case EditorAction::ToggleSpectrogram: m_canvas->ToggleSpectrogram(); break;
    case EditorAction::FadeIn: m_canvas->ApplyFadeIn(); break;
    case EditorAction::FadeOut: m_canvas->ApplyFadeOut(); break;
    case EditorAction::Cut: m_canvas->CutSelection(); break;
    case EditorAction::Copy: m_canvas->CopySelection(); break;
    case EditorAction::Paste: m_canvas->PasteSelection(); break;
    case EditorAction::AddTrack: m_canvas->AddNewTrack(); break;
    case EditorAction::RemoveTrack: m_canvas->RemoveSelectedTrack(); break;
    case EditorAction::InsertSilence: m_canvas->InsertSilence(1.0f); break;
    case EditorAction::SaveMemory: Save(); break;
    case EditorAction::DeleteSelected: m_canvas->DeleteSelection(); break;
    default: break;
    }
}

bool AudioEditor::IsDirty() const {
    return m_canvas ? m_canvas->IsDirty() : false;
}

bool AudioEditor::InternalSave(bool silent) {
    if (!m_canvas) return false;
    if (!m_projectManager || !m_projectManager->IsProjectLoaded() || m_relativePath.empty()) {
        if (!silent) {
            wxMessageBox(_("Nelze uložit audio: není načten projekt nebo platný soubor."), _("Chyba"), wxOK | wxICON_ERROR);
        }
        return false;
    }

    std::filesystem::path outPath = m_projectManager->GetEditedFilePath(m_relativePath);
    std::filesystem::create_directories(outPath.parent_path());

    bool ok = false;
    if (!silent) {
        wxProgressDialog prog(_("Ukládání zvuku"), _("Kódování a ukládání zvukového souboru..."), 100, m_canvas,
            wxPD_APP_MODAL | wxPD_AUTO_HIDE | wxPD_SMOOTH);
        ok = m_canvas->ExportToGameFormat(outPath.string(), [&](int pct) {
            return prog.Update(pct);
            });
    }
    else {
        ok = m_canvas->ExportToGameFormat(outPath.string());
    }

    if (!ok) {
        if (!silent) wxMessageBox(_("Nepodařilo se uložit upravený zvukový soubor."), _("Chyba uložení"), wxOK | wxICON_ERROR);
        return false;
    }

    m_canvas->ResetDirty();
    if (m_statusBar) {
        m_statusBar->SetStatusText(silent ? _("Auto-Save: Zvuk uložen.") : _("Zvukový soubor byl uložen do složky Edited."));
    }
    if (!silent) {
        wxMessageBox(wxString::Format(_("Zvuk byl úspěšně uložen:\n%s"), outPath.filename().string()),
            _("Uloženo"), wxOK | wxICON_INFORMATION);
    }
    return true;
}

bool AudioEditor::Save() {
    if (!IsDirty()) {
        wxMessageBox(_("Nejsou k dispozici žádné neuložené změny."), _("Info"), wxOK | wxICON_INFORMATION);
        return true;
    }
    return InternalSave(false);
}

bool AudioEditor::SilentSave() {
    if (!IsDirty()) return true;
    return InternalSave(true);
}

// Reverts to the original game audio file (by deleting Edited/) or restores an imported audio backup from SQLite.
void AudioEditor::RevertChanges() {
    if (!m_projectManager || !m_projectManager->IsProjectLoaded() || m_relativePath.empty()) return;

    std::filesystem::path origPath = m_projectManager->GetOriginalFilePath(m_relativePath);
    std::filesystem::path editedPath = m_projectManager->GetEditedFilePath(m_relativePath);
    bool isOriginalGameFile = std::filesystem::exists(origPath);

    if (!isOriginalGameFile && !m_projectManager->HasImportedAudioBackup(m_relativePath)) {
        wxMessageBox(_("Pro tento importovaný soubor neexistuje v databázi záloha pro obnovení."), _("Info"), wxOK | wxICON_INFORMATION);
        return;
    }

    int answer = wxMessageBox(
        isOriginalGameFile
        ? _("Opravdu chcete vymazat veškeré úpravy a obnovit původní zvukový soubor ze hry?")
        : _("Opravdu chcete obnovit tento importovaný zvuk do původního stavu z doby importu?"),
        _("Potvrzení obnovy"),
        wxYES_NO | wxNO_DEFAULT | wxICON_WARNING
    );
    if (answer != wxYES) return;

    if (isOriginalGameFile) {
        if (std::filesystem::exists(editedPath)) {
            std::error_code ec;
            std::filesystem::remove(editedPath, ec);
        }
    }
    else {
        if (!m_projectManager->RestoreImportedAudioBackup(m_relativePath, editedPath)) {
            wxMessageBox(_("Obnovení z databáze projektu selhalo!"), _("Chyba"), wxOK | wxICON_ERROR);
            return;
        }
    }

    GlobalHistory::GetInstance().ClearHistory();
    LoadFile(m_relativePath, m_projectManager->GetCurrentProject().projectRoot / "Edit");

    if (m_statusBar) m_statusBar->SetStatusText(_("Zvukový soubor byl úspěšně obnoven."));
    wxMessageBox(_("Zvukový soubor byl úspěšně obnoven do původního stavu."), _("Obnoveno"), wxOK | wxICON_INFORMATION);
}
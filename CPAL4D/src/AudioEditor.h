#pragma once

#include "IEditorBase.h"
#include "AudioCanvas.h"
#include "ProjectManager.h"
#include <wx/statusbr.h>

/// Controller for editing game audio assets (.wav, .ogg, .mp3, .flac) via AudioCanvas and PropertyGrid.
class AudioEditor : public IEditorBase {
private:
    // Non-owning UI and project references managed by the main frame
    AudioCanvas* m_canvas;
    ProjectManager* m_projectManager;
    wxStatusBar* m_statusBar;

    // Active document metadata
    std::string m_fileName;
    std::string m_relativePath;
    std::string m_format;
    std::string m_sampleRate;
    std::string m_channels;
    std::string m_duration;
    uintmax_t m_fileSize = 0;

    bool InternalSave(bool silent);

public:
    /// Initializes the audio editor controller.
    AudioEditor(AudioCanvas* canvas, ProjectManager* projectManager, wxStatusBar* statusBar);

    /// Loads an audio file (preferring Edited/) into AudioCanvas and caches file metadata.
    void LoadFile(const std::string& relativePath, const std::filesystem::path& editRoot) override;
    /// Clears the canvas and cached metadata.
    void Clear() override;
    /// Populates the PropertyGrid with file info, editable track name, and embedded audio tags.
    void BuildPropertyGrid(wxPropertyGrid* pg) override;
    /// Applies track-name edits from the PropertyGrid to AudioCanvas.
    void OnPropertyChanged(wxPropertyGridEvent& event) override;
    /// Routes shared main-toolbar actions (transport, editing, track management, save) to AudioCanvas.
    void OnAction(EditorAction action) override;

    bool IsDirty() const override;
    /// Encodes and saves the modified audio to the project's Edited folder with a progress dialog.
    bool Save() override;
    /// Saves without UI dialogs (used for auto-save and pack-and-play).
    bool SilentSave();
    /// Restores either the original game audio file or the imported audio backup from SQLite.
    void RevertChanges();
    void Undo() override;
    void Redo() override;
};
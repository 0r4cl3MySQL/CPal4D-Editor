#pragma once

#include "IEditorBase.h"
#include "GidCanvas.h"
#include "GidDecoder.h"
#include "GidEncoder.h"
#include "TxfDecoder.h"
#include "ProjectManager.h"
#include <wx/statusbr.h>
#include <wx/toolbar.h>

/// Controller for viewing and editing .gid files via GidCanvas, linked .txf strings, and PropertyGrid.
class GidEditor : public IEditorBase {
private:
    // Non-owning UI and project references managed by the main frame
    GidCanvas* m_canvas;
    ProjectManager* m_projectManager;
    wxStatusBar* m_statusBar;
    wxToolBar* m_toolbar;

    // Active document state
    std::string m_fileName;
    std::string m_relativePath;
    GidScene m_scene;

    bool InternalSave(bool silent);

public:
    /// Initializes the GID editor controller and binds canvas callbacks.
    GidEditor(GidCanvas* canvas, ProjectManager* projectManager, wxStatusBar* statusBar, wxToolBar* toolbar);

    /// Decodes a .gid file and its paired .txf strings, overlays DB modifications, and populates the canvas.
    void LoadFile(const std::string& relativePath, const std::filesystem::path& editRoot) override;
    /// Clears the canvas and resets the loaded scene.
    void Clear() override;
    /// Populates the PropertyGrid with GID metadata and editable fields for the selected row.
    void BuildPropertyGrid(wxPropertyGrid* pg) override;
    /// Routes shared main-toolbar actions (Edit Mode, Add Entry, Play Audio, Save) to the GID editor.
    void OnAction(EditorAction action) override;
    /// Applies PropertyGrid edits (type, flag) to the selected GID entry.
    void OnPropertyChanged(wxPropertyGridEvent& event) override;
    /// Refreshes the PropertyGrid when the active row changes in the GID list.
    void OnGridCellSelected(int row, int col) override;
    /// Returns the audio file path for the currently selected GID row for voiceover preview.
    std::string GetAudioPreviewPath() const override;

    /// Encodes and saves modified .gid data to the project's Edited folder and DB.
    bool Save() override;
    /// Saves without showing confirmation dialogs (used for auto-save and pack-and-play).
    bool SilentSave();
    bool IsDirty() const override;

    /// Discards edited .gid changes and reloads the original game file.
    void RevertChanges();
};
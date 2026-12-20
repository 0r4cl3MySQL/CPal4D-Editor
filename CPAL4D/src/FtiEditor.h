#pragma once

#include "IEditorBase.h"
#include "FtiCanvas.h"
#include "FtiDecoder.h"
#include "ProjectManager.h"
#include <wx/statusbr.h>
#include <filesystem>

/// Controller for viewing and editing .fti font-info files via FtiCanvas and PropertyGrid.
class FtiEditor : public IEditorBase {
private:
    // Non-owning UI and project references managed by the main frame
    FtiCanvas* m_canvas;
    ProjectManager* m_projectManager;
    wxStatusBar* m_statusBar;

    // Active document state
    std::string m_fileName;
    std::string m_relativePath;
    std::filesystem::path m_fullPath;
    std::filesystem::path m_savePath;
    FtiScene m_scene;

    bool InternalSave(bool silent);

public:
    /// Initializes the FTI editor controller and binds canvas add/save callbacks.
    FtiEditor(FtiCanvas* canvas, ProjectManager* projectManager, wxStatusBar* statusBar);

    /// Decodes an .fti file, overlays DB modifications, and populates the grid canvas.
    void LoadFile(const std::string& relativePath, const std::filesystem::path& editRoot) override;
    /// Clears the canvas and resets the loaded scene.
    void Clear() override;
    /// Populates the PropertyGrid with read-only FTI file metadata.
    void BuildPropertyGrid(wxPropertyGrid* pg) override;

    /// Routes shared main-toolbar actions (Edit Mode, Add Font, Save) to the FTI editor.
    void OnAction(EditorAction action) override;
    bool IsDirty() const override;
    /// Encodes and saves modified .fti data to the project's Edited folder and DB.
    bool Save() override;
    /// Saves without showing confirmation dialogs (used for auto-save and pack-and-play).
    bool SilentSave();

    /// Discards edited .fti changes and reloads the original game file.
    void RevertChanges();
};
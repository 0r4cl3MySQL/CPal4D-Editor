#pragma once

#include "IEditorBase.h"
#include "PidCanvas.h"
#include "PidDecoder.h"
#include "ProjectManager.h"
#include <wx/statusbr.h>
#include <filesystem>

/// Controller for viewing and editing .pid character profile files via PidCanvas and PropertyGrid.
class PidEditor : public IEditorBase {
private:
    // Non-owning UI and project references managed by the main frame
    PidCanvas* m_canvas;
    ProjectManager* m_projectManager;
    wxStatusBar* m_statusBar;

    // Active document state
    std::string m_fileName;
    std::string m_relativePath;
    PidScene m_scene;

    bool InternalSave(bool silent);

public:
    /// Initializes the PID editor controller and wires canvas shortcut callbacks.
    PidEditor(PidCanvas* canvas, ProjectManager* projectManager, wxStatusBar* statusBar);

    /// Decodes a .pid file (preferring Edited/), overlays DB modifications, and populates the grid.
    void LoadFile(const std::string& relativePath, const std::filesystem::path& editRoot) override;
    /// Clears the canvas and loaded scene.
    void Clear() override;
    /// Populates the PropertyGrid with read-only file metadata (filename, version, entry count).
    void BuildPropertyGrid(wxPropertyGrid* pg) override;
    /// Routes shared main-toolbar actions (Toggle Edit Mode, Add Person dialog, Save) to the PID editor.
    void OnAction(EditorAction action) override;
    bool IsDirty() const override;
    /// Encodes and saves modified .pid data to the project's Edited folder and DB.
    bool Save() override;
    /// Saves without showing confirmation dialogs (used for auto-save and pack-and-play).
    bool SilentSave();

    /// Discards edited .pid changes and reloads the original game file.
    void RevertChanges();
};
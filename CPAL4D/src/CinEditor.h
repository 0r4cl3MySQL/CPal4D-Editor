#pragma once

#include "IEditorBase.h"
#include "CinCanvas.h"
#include "CinDecoder.h"
#include "ProjectManager.h"
#include <wx/statusbr.h>
#include <wx/propgrid/propgrid.h>

/// Controller for viewing and editing .cin configuration files via CinCanvas and PropertyGrid.
class CinEditor : public IEditorBase {
private:
    // Non-owning UI and project references managed by the main frame
    CinCanvas* m_canvas;
    wxStatusBar* m_statusBar;
    ProjectManager* m_projectManager;
    wxPropertyGrid* m_pg = nullptr;

    // Active document state
    std::string m_fileName;
    std::string m_relativePath;
    CinScene m_scene;
    bool m_isDirty = false;

    bool InternalSave(bool silent);

public:
    /// Initializes the CIN editor controller with its canvas, status bar, and project manager.
    CinEditor(CinCanvas* canvas, wxStatusBar* statusBar, ProjectManager* pm);

    /// Decodes a .cin file (preferring any Edited copy) and populates the graph canvas.
    void LoadFile(const std::string& relativePath, const std::filesystem::path& editRoot) override;
    /// Clears the canvas, loaded scene, and PropertyGrid reference.
    void Clear() override;
    /// Populates the PropertyGrid with engine configuration parameters and linked files.
    void BuildPropertyGrid(wxPropertyGrid* pg) override;

    /// Routes shared main-toolbar actions (Edit Mode toggle, Save) to the CIN editor.
    void OnAction(EditorAction action) override;
    /// Encodes and saves modified .cin data to the project's Edited folder and DB.
    bool Save() override;
    /// Saves without showing confirmation dialogs (used for auto-save and pack-and-play).
    bool SilentSave();
    bool IsDirty() const override;
    /// Discards edited .cin changes and reloads the original game file.
    void RevertChanges();
};
#pragma once

#include "IEditorBase.h"
#include "DefCanvas.h"
#include "DefDecoder.h"
#include "ProjectManager.h"
#include <wx/statusbr.h>
#include <wx/propgrid/propgrid.h>
#include <filesystem>

/// Controller for viewing and editing .def lip-sync files via DefCanvas and PropertyGrid.
class DefEditor : public IEditorBase {
private:
    // Non-owning UI and project references managed by the main frame
    DefCanvas* m_canvas;
    ProjectManager* m_projectManager;
    wxStatusBar* m_statusBar;
    wxPropertyGrid* m_pg = nullptr;

    // Active document state
    std::string m_fileName;
    std::string m_relativePath;
    std::filesystem::path m_editRoot;
    DefScene m_scene;

    bool InternalSave(bool silent);

public:
    /// Initializes the DEF editor controller and wires canvas callbacks.
    DefEditor(DefCanvas* canvas, ProjectManager* projectManager, wxStatusBar* statusBar);

    /// Decodes a .def file (preferring any Edited copy) and populates the graph canvas.
    void LoadFile(const std::string& relativePath, const std::filesystem::path& editRoot) override;
    /// Clears the canvas, loaded scene, and PropertyGrid reference.
    void Clear() override;
    /// Populates the PropertyGrid with file metadata and editable properties for the selected node.
    void BuildPropertyGrid(wxPropertyGrid* pg) override;

    /// Routes shared main-toolbar actions (Edit Mode, Add Entry, Save) to the DEF editor.
    void OnAction(EditorAction action) override;
    /// Applies PropertyGrid edits to the selected root or phoneme node.
    void OnPropertyChanged(wxPropertyGridEvent& event) override;
    /// Encodes and saves modified .def data to the project's Edited folder and DB.
    bool Save() override;
    /// Saves without showing confirmation dialogs (used for auto-save and pack-and-play).
    bool SilentSave();

    bool IsDirty() const override;
    /// Discards edited .def changes and reloads the original game file.
    void RevertChanges();
};
#pragma once

#include "IEditorBase.h"
#include "IniCanvas.h"
#include "IniDecoder.h"
#include "ProjectManager.h"
#include <wx/statusbr.h>

/// Controller for viewing and editing .ini master configuration files via IniCanvas and PropertyGrid.
class IniEditor : public IEditorBase {
private:
    // Non-owning UI and project references managed by the main frame
    IniCanvas* m_canvas;
    wxStatusBar* m_statusBar;
    ProjectManager* m_projectManager;

    // Active document metadata
    std::string m_fileName;
    std::string m_relativePath;
    uintmax_t m_fileSize = 0;
    IniScene m_scene;

    bool InternalSave(bool silent);

public:
    /// Initializes the INI editor controller and binds canvas callbacks.
    IniEditor(IniCanvas* canvas, wxStatusBar* statusBar, ProjectManager* pm);

    /// Decodes an .ini file (preferring any Edited copy) and populates the canvas in read-only mode.
    void LoadFile(const std::string& relativePath, const std::filesystem::path& editRoot) override;
    /// Clears the canvas, loaded scene, and file size metadata.
    void Clear() override;
    /// Populates the PropertyGrid with file metadata and collapsed categories for each [Section].
    void BuildPropertyGrid(wxPropertyGrid* pg) override;

    /// Routes shared main-toolbar actions (Edit Mode with warning, Node Graph toggle, Save) to the INI editor.
    void OnAction(EditorAction action) override;
    /// Saves modified .ini text to the project's Edited folder and DB (pushing an undoable save command).
    bool Save() override;
    /// Saves without showing confirmation dialogs (used for auto-save and pack-and-play).
    bool SilentSave();
    bool IsDirty() const override;
    /// Discards edited .ini changes and reloads the original game file.
    void RevertChanges();
};
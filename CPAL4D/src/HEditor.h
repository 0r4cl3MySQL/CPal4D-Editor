#pragma once

#include "IEditorBase.h"
#include "HCanvas.h"
#include "HDecoder.h"
#include "ProjectManager.h"
#include <wx/statusbr.h>

/// Controller for viewing and editing leftover .h header files via HCanvas and PropertyGrid.
class HEditor : public IEditorBase {
private:
    // Non-owning UI and project references managed by the main frame
    HCanvas* m_canvas;
    wxStatusBar* m_statusBar;
    ProjectManager* m_projectManager;

    // Active document metadata
    std::string m_fileName;
    std::string m_relativePath;
    uintmax_t m_fileSize = 0;
    HScene m_scene;

    bool InternalSave(bool silent);

public:
    /// Initializes the H editor controller with its canvas, status bar, and project manager.
    HEditor(HCanvas* canvas, wxStatusBar* statusBar, ProjectManager* pm);

    /// Loads a .h file (preferring any Edited copy), populates the canvas, and notifies the user that .h files do not affect runtime behavior.
    void LoadFile(const std::string& relativePath, const std::filesystem::path& editRoot) override;
    /// Clears the canvas, loaded scene, and file size metadata.
    void Clear() override;
    /// Populates the PropertyGrid with read-only file size, line count, and #define count.
    void BuildPropertyGrid(wxPropertyGrid* pg) override;
    /// Routes shared main-toolbar actions (Edit Mode toggle, Save) to the H editor.
    void OnAction(EditorAction action) override;

    /// Saves modified .h text to the project's Edited folder.
    bool Save() override;
    /// Saves without showing confirmation dialogs (used for auto-save and pack-and-play).
    bool SilentSave();
    bool IsDirty() const override;
    /// Discards edited .h changes and reloads the original file.
    void RevertChanges();
};
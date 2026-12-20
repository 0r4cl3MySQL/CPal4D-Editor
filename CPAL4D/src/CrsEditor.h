#pragma once

#include "IEditorBase.h"
#include "CrsCanvas.h"
#include "CrsDecoder.h"
#include "ProjectManager.h"
#include <wx/statusbr.h>
#include <wx/propgrid/propgrid.h>

/// Controller for viewing and editing .crs cursor files: coordinates CrsCanvas, content browser, and PropertyGrid.
class CrsEditor : public IEditorBase {
private:
    // Non-owning UI and project references managed by the main frame
    CrsCanvas* m_canvas;
    wxListCtrl* m_contentBrowser;
    wxStatusBar* m_statusBar;
    ProjectManager* m_projectManager;
    wxPropertyGrid* m_pg = nullptr;

    // Active document state
    std::string m_fileName;
    std::string m_relativePath;
    std::filesystem::path m_editRoot;
    CrsScene m_scene;
    std::vector<wxImage> m_frames;
    bool m_isDirty = false;

    // Resolves a game-internal asset path (GFX or ANI) against Edited and exported archive roots.
    std::filesystem::path ResolveInternalPath(const std::filesystem::path& editRoot, const std::string& internalPath);
    bool InternalSave(bool silent);

public:
    /// Initializes the CRS editor controller with its canvas, browser, status bar, and project manager.
    CrsEditor(CrsCanvas* canvas, wxListCtrl* browser, wxStatusBar* statusBar, ProjectManager* pm);

    /// Decodes a .crs file, loads its main .gfx sprite sheet, and populates the canvas and browser.
    void LoadFile(const std::string& relativePath, const std::filesystem::path& editRoot) override;
    /// Clears the canvas, cached frames, browser items, and PropertyGrid reference.
    void Clear() override;
    /// Populates the PropertyGrid with file metadata and per-cursor properties.
    void BuildPropertyGrid(wxPropertyGrid* pg) override;
    /// Syncs cursor list selection and preview when a cursor property is clicked in the PropertyGrid.
    void OnPropertySelected(wxPropertyGridEvent& event) override;
    /// Updates the preview pane (static frame or animated .ani) when a cursor row is selected.
    void OnCrsItemSelected(long itemIndex);

    /// Routes shared main-toolbar actions (Edit dialog, Save) to the CRS editor.
    void OnAction(EditorAction action) override;
    /// Encodes and saves modified .crs data to the project's Edited folder and DB.
    bool Save() override;
    /// Saves without showing confirmation dialogs (used for auto-save and pack-and-play).
    bool SilentSave();
    bool IsDirty() const override;
    /// Discards edited .crs changes and reloads the original game file.
    void RevertChanges();
};
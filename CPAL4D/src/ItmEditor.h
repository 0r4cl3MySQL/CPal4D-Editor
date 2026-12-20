#pragma once

#include "IEditorBase.h"
#include "ItmCanvas.h"
#include "ItmDecoder.h"
#include "CrsDecoder.h"
#include "ProjectManager.h"
#include <wx/statusbr.h>
#include <vector>

/// Controller for viewing and editing .itm item databases via ItmCanvas, content browser, and PropertyGrid.
class ItmEditor : public IEditorBase {
private:
    // Non-owning UI and project references managed by the main frame
    ItmCanvas* m_canvas;
    wxListCtrl* m_contentBrowser;
    wxStatusBar* m_statusBar;
    ProjectManager* m_projectManager;
    wxPropertyGrid* m_pg = nullptr;

    // Active document & auxiliary asset caches
    std::string m_fileName;
    std::string m_relativePath;
    std::filesystem::path m_editRoot;
    ItmScene m_scene;
    std::vector<wxImage> m_frames;
    CrsScene m_crsScene;
    std::vector<wxImage> m_crsFrames;
    bool m_isDirty = false;

    // Resolves a game-internal asset path against exported archive roots inside editRoot.
    std::filesystem::path ResolveInternalPath(const std::filesystem::path& editRoot, const std::string& internalPath);
    bool InternalSave(bool silent);

public:
    /// Initializes the ITM editor controller with its canvas, browser, status bar, and project manager.
    ItmEditor(ItmCanvas* canvas, wxListCtrl* browser, wxStatusBar* statusBar, ProjectManager* pm);

    /// Decodes the .itm file, overlays DB modifications, loads linked .gfx and cursors.crs frames, and populates the UI.
    void LoadFile(const std::string& relativePath, const std::filesystem::path& editRoot) override;
    /// Clears the canvas, cached frames, loaded scene, and content browser.
    void Clear() override;
    /// Populates the PropertyGrid with file metadata and collapsed read-only item categories.
    void BuildPropertyGrid(wxPropertyGrid* pg) override;
    /// Syncs table and content browser selection when an item property is clicked in the PropertyGrid.
    void OnPropertySelected(wxPropertyGridEvent& event) override;

    /// Routes shared main-toolbar actions (Edit dialog, Add dialog, Save) to the ITM editor.
    void OnAction(EditorAction action) override;
    /// Encodes and saves modified .itm data to the project's Edited folder and DB.
    bool Save() override;
    /// Saves without showing confirmation dialogs (used for auto-save and pack-and-play).
    bool SilentSave();
    bool IsDirty() const override;
    /// Discards edited .itm changes and reloads the original game file.
    void RevertChanges();
};
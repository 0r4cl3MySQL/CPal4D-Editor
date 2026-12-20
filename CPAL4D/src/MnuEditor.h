#pragma once

#include <wx/wx.h>
#include <wx/listctrl.h>
#include <wx/propgrid/propgrid.h>
#include <wx/propgrid/advprops.h>
#include <filesystem>
#include <vector>
#include "MnuCanvas.h"
#include "ProjectManager.h"
#include "IEditorBase.h"
#include "MnuToolsPage.h"

/// Controller for editing .mnu UI menu files: coordinates MnuCanvas, PropertyGrid, GFX frame browser, and the MNU tools sidebar.
class MnuEditor : public IEditorBase {
public:
    /// Initializes the MNU editor controller, mounts the tools panel, and binds canvas callbacks.
    MnuEditor(MnuCanvas* canvas, wxListCtrl* browser, ProjectManager* projectManager, wxStatusBar* statusBar, wxScrolledWindow* toolsPanel);

    /// Decodes an .mnu file (preferring Edited/), overlays DB modifications, loads its .gfx backdrop, and shows tools.
    void LoadFile(const std::string& relativePath, const std::filesystem::path& editRoot);
    /// Disables Edit Mode and clears the canvas, frames, content browser, and PropertyGrid reference.
    void Clear();
    /// Encodes and saves modified .mnu data to the project's Edited folder and DB.
    bool Save();
    /// Saves without showing confirmation dialogs (used for auto-save and pack-and-play).
    bool SilentSave();
    bool IsDirty() const;
    /// Discards edited .mnu changes and reloads the original game file while preserving camera position.
    void RevertChanges();

    /// Populates the PropertyGrid with file metadata and categorized hitbox coordinate/visibility properties.
    void BuildPropertyGrid(wxPropertyGrid* pg);
    /// Applies PropertyGrid edits (name, bounds, visibility) to the canvas with undo history.
    void OnPropertyChanged(wxPropertyGridEvent& event);
    /// Routes shared main-toolbar actions (Edit Mode, Draw Hitbox, Save) to the MNU editor.
    void OnAction(EditorAction action);

    /// Toggles grid visibility, snap-to-grid, and Free Transform mode (requires Edit Mode).
    void ToggleGrid();
    void ToggleSnap();
    void ToggleFreeTransform();

    void BuildToolsUI();

    /// Shows, hides, or synchronizes the MNU-specific tools panel in the sidebar.
    void ShowTools();
    void HideTools();
    void UpdateToolsUI();

private:
    // Non-owning UI and project references managed by the main frame
    MnuCanvas* m_canvas = nullptr;
    wxListCtrl* m_contentBrowser = nullptr;
    ProjectManager* m_projectManager = nullptr;
    wxStatusBar* m_statusBar = nullptr;
    wxScrolledWindow* m_toolsPanel = nullptr;
    wxPropertyGrid* m_pg = nullptr;
    P_MnuToolsPanel* m_toolsUI = nullptr;

    // Active document & decoded GFX backdrop frames
    MnuScene m_scene;
    std::vector<wxImage> m_frames;
    std::string m_relativePath;
    std::string m_fileName;
    std::filesystem::path m_editRoot;
    bool m_editMode = false;

    std::filesystem::path ResolveInternalPath(const std::filesystem::path& editRoot, const std::string& internalPath);
};
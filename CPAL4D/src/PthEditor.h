#pragma once

#include "IEditorBase.h"
#include "PthCanvas.h"
#include "ProjectManager.h"
#include "PthToolsPage.h"
#include <wx/statusbr.h>
#include <wx/propgrid/propgrid.h>
#include <string>

/// Controller for editing .pth navigation path files: coordinates PthCanvas, PropertyGrid, and the PTH tools sidebar.
class PthEditor : public IEditorBase {
private:
    // Non-owning UI and project references managed by the main frame
    PthCanvas* m_canvas;
    ProjectManager* m_projectManager;
    wxStatusBar* m_statusBar;
    wxPropertyGrid* m_pg = nullptr;
    P_PthToolsPanel* m_toolsPanel = nullptr;
    wxScrolledWindow* m_toolsContainer = nullptr;

    // Active document state
    std::string m_fileName;
    std::string m_relativePath;
    bool m_isUpdatingUI = false;

public:
    /// Initializes the PTH editor controller, mounts the tools panel, and binds sidebar/canvas events.
    PthEditor(PthCanvas* canvas, ProjectManager* pm, wxStatusBar* statusBar, wxScrolledWindow* toolsContainer);

    /// Loads a .pth file (preferring Edited/) into PthCanvas and displays the tools panel.
    void LoadFile(const std::string& relativePath, const std::filesystem::path& editRoot) override;
    /// Exits Edit Mode and clears the canvas, layer lists, and PropertyGrid reference.
    void Clear() override;
    /// Populates the PropertyGrid with file metadata, contours, and raw 35-int32 path headers.
    void BuildPropertyGrid(wxPropertyGrid* pg) override;
    /// Applies PropertyGrid edits (white backdrop, visibility, raw header/link values) with undo history.
    void OnPropertyChanged(wxPropertyGridEvent& event) override;

    /// Encodes and saves modified .pth data to the project's Edited folder and DB.
    bool Save() override;
    /// Saves without showing confirmation dialogs (used for auto-save and pack-and-play).
    bool SilentSave();
    bool IsDirty() const override;
    /// Discards edited .pth changes and reloads the original game file.
    void RevertChanges();
    /// Routes shared main-toolbar actions (Edit Mode, drawing tools, Delete, Save) to the PTH editor.
    void OnAction(EditorAction action) override;
    bool InternalSave(bool silent);

    /// Tool, dummy-test, grid, snap, and auto-bind controls.
    void SetToolMode(int mode);
    void DeleteNode();
    void FlipLine();
    void ToggleDummyTest();
    void ToggleGrid();
    void ToggleSnap();
    void ToggleAutoBind();

    /// Shows, hides, or synchronizes the PTH-specific tools panel in the sidebar.
    void ShowTools();
    void HideTools();
    void UpdateToolsUI();
};
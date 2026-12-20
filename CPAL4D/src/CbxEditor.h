#pragma once

#include "IEditorBase.h"
#include "CbxCanvas.h"
#include "ProjectManager.h"
#include "CbxToolsPage.h"
#include <wx/statusbr.h>
#include <wx/propgrid/propgrid.h>
#include <string>

/// Controller for editing .cbx collision files: coordinates CbxCanvas, PropertyGrid, and the CBX tools sidebar.
class CbxEditor : public IEditorBase {
private:
    // Non-owning UI and project references managed by the main frame
    CbxCanvas* m_canvas;
    ProjectManager* m_projectManager;
    wxStatusBar* m_statusBar;
    wxScrolledWindow* m_toolsContainer;
    P_CbxToolsPanel* m_toolsPanel = nullptr;
    wxPropertyGrid* m_pg = nullptr;

    // Active document state
    std::string m_fileName;
    std::string m_relativePath;
    bool m_isUpdatingUI = false; // Guards against recursive UI/PropertyGrid callbacks

public:
    /// Initializes the CBX editor controller and binds canvas and tools-panel callbacks.
    CbxEditor(CbxCanvas* canvas, ProjectManager* pm, wxStatusBar* statusBar, wxScrolledWindow* toolsContainer);

    /// Loads a .cbx file (preferring any Edited copy) and mounts the CBX tools sidebar.
    void LoadFile(const std::string& relativePath, const std::filesystem::path& editRoot) override;
    /// Clears the canvas, tools list, and PropertyGrid reference.
    void Clear() override;
    /// Populates the PropertyGrid with file metadata, display options, and per-polygon properties.
    void BuildPropertyGrid(wxPropertyGrid* pg) override;
    /// Applies PropertyGrid edits (visibility, flags, background toggle) to the canvas.
    void OnPropertyChanged(wxPropertyGridEvent& event) override;

    /// Encodes and saves modified .cbx data to the project's Edited folder and DB.
    bool Save() override;
    /// Saves without showing confirmation dialogs (used for auto-save and pack-and-play).
    bool SilentSave();
    /// Shared save implementation used by Save() and SilentSave().
    bool InternalSave(bool silent);
    bool IsDirty() const override;
    /// Discards edited .cbx changes and reloads the original game file.
    void RevertChanges();
    /// Routes shared main-toolbar actions to the canvas or save handler.
    void OnAction(EditorAction action) override;

    /// Switches the active canvas tool (0 = Select/Move, 1 = Draw).
    void SetToolMode(int mode);
    /// Deletes the currently selected vertex or polygon.
    void DeleteNode();
    void ToggleGrid();
    void ToggleSnap();

    /// Shows, hides, or synchronizes the CBX-specific tools panel in the sidebar.
    void ShowTools();
    void HideTools();
    void UpdateToolsUI();
};
#pragma once

#include "IEditorBase.h"
#include "FltCanvas.h"
#include "ProjectManager.h"
#include "FltToolsPage.h"
#include <wx/statusbr.h>
#include <wx/propgrid/propgrid.h>
#include <string>

class FltColorPickerCtrl;

/// Controller for editing .flt lighting/filter files: coordinates FltCanvas, PropertyGrid, and the FLT tools sidebar.
class FltEditor : public IEditorBase {
private:
    // Non-owning UI and project references managed by the main frame
    FltCanvas* m_canvas;
    ProjectManager* m_projectManager;
    wxStatusBar* m_statusBar;
    wxScrolledWindow* m_toolsContainer;
    P_FltToolsPanel* m_toolsPanel = nullptr;
    wxPropertyGrid* m_pg = nullptr;
    FltColorPickerCtrl* m_colorPicker = nullptr;
    FltColorPickerCtrl* m_colorPickerEdge = nullptr;

    // Active document & color-drag undo state
    std::string m_fileName;
    std::string m_relativePath;
    bool m_isUpdatingUI = false; // Guards against recursive UI/PropertyGrid callbacks
    FltScene m_colorStartScene;

public:
    /// Initializes the FLT editor controller and binds canvas and tools-panel callbacks.
    FltEditor(FltCanvas* canvas, ProjectManager* pm, wxStatusBar* statusBar, wxScrolledWindow* toolsContainer);

    /// Loads a .flt file (preferring any Edited copy) and mounts the FLT tools sidebar.
    void LoadFile(const std::string& relativePath, const std::filesystem::path& editRoot) override;
    /// Clears the canvas, tools list, and PropertyGrid reference.
    void Clear() override;
    /// Populates the PropertyGrid with file metadata, display options, and per-filter properties.
    void BuildPropertyGrid(wxPropertyGrid* pg) override;
    /// Applies PropertyGrid edits (visibility, blend mode, radius, colors, white background) to the canvas.
    void OnPropertyChanged(wxPropertyGridEvent& event) override;

    /// Encodes and saves modified .flt data to the project's Edited folder and DB.
    bool Save() override;
    /// Saves without showing confirmation dialogs (used for auto-save and pack-and-play).
    bool SilentSave();
    /// Shared save implementation used by Save() and SilentSave().
    bool InternalSave(bool silent);
    bool IsDirty() const override;
    /// Discards edited .flt changes and reloads the original game file.
    void RevertChanges();
    /// Routes shared main-toolbar actions to the canvas or save handler.
    void OnAction(EditorAction action) override;

    /// Switches the active canvas tool (0 = Select/Move, 1 = Draw).
    void SetToolMode(int mode);
    /// Deletes the currently selected vertex or filter polygon.
    void DeleteNode();
    void ToggleGrid();
    void ToggleSnap();

    /// Shows, hides, or synchronizes the FLT-specific tools panel in the sidebar.
    void ShowTools();
    void HideTools();
    void UpdateToolsUI();

    /// Toggles the dummy-character filter preview and sibling walk-path overlay.
    void ToggleDummyMode();
    void ToggleShowPaths();
};
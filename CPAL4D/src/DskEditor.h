#pragma once

#include "IEditorBase.h"
#include "DskCanvas.h"
#include "DskDecoder.h"
#include "DskToolsPage.h"
#include "ProjectManager.h"
#include <wx/statusbr.h>

/// Controller for viewing and editing .dsk interface layout files via DskCanvas, PropertyGrid, and the DSK tools sidebar.
class DskEditor : public IEditorBase {
private:
    // Non-owning UI and project references managed by the main frame
    DskCanvas* m_canvas;
    wxStatusBar* m_statusBar;
    ProjectManager* m_projectManager;
    wxScrolledWindow* m_toolsPanel = nullptr;
    P_DskToolsPanel* m_toolsUI = nullptr;
    wxPropertyGrid* m_pg = nullptr;

    // Active document state
    std::string m_fileName;
    std::string m_relativePath;
    DskScene m_scene;
    bool m_editMode = false;

public:
    /// Initializes the DSK editor controller and binds canvas and tools-panel callbacks.
    DskEditor(DskCanvas* canvas, ProjectManager* projectManager, wxStatusBar* statusBar, wxScrolledWindow* toolsPanel);

    /// Decodes a .dsk file (preferring any Edited copy) and mounts the DSK tools sidebar.
    void LoadFile(const std::string& relativePath, const std::filesystem::path& editRoot) override;
    /// Clears the canvas, loaded scene, and PropertyGrid reference.
    void Clear() override;
    /// Populates the PropertyGrid with file metadata, zone rectangles, and display colors.
    void BuildPropertyGrid(wxPropertyGrid* pg) override;
    /// Applies PropertyGrid edits (visibility, coordinates, colors, white background) to the canvas.
    void OnPropertyChanged(wxPropertyGridEvent& event) override;

    /// Shared save implementation used by Save() and SilentSave().
    bool InternalSave(bool silent = false);
    /// Replaces the active scene data and refreshes both the canvas and PropertyGrid.
    void SetSceneData(const DskScene& newScene);

    /// Saves without showing confirmation dialogs (used for auto-save and pack-and-play).
    bool SilentSave();
    /// Discards edited .dsk changes and reloads the original game file.
    void RevertChanges();

    /// Encodes and saves modified .dsk data to the project's Edited folder and DB.
    bool Save() override;
    bool IsDirty() const override;

    /// Routes shared main-toolbar actions (Edit Mode, Save, Free Transform) to the DSK editor.
    void OnAction(EditorAction action) override;

    /// Shows, hides, or synchronizes the DSK-specific tools panel in the sidebar.
    void ShowTools();
    void HideTools();
    void ToggleGrid();
    void ToggleSnap();
    void ToggleFreeTransform();
    void UpdateToolsUI();
};
#pragma once

#include "IEditorBase.h"
#include "LayCanvas.h"
#include "LayToolsPage.h"
#include "ProjectManager.h"
#include <wx/statusbr.h>
#include <wx/stattext.h>
#include <wx/listctrl.h>
#include <filesystem>
#include <string>

/// Controller for editing .lay parallax files: coordinates LayCanvas, PropertyGrid, sprite browser, and the LAY tools sidebar.
class LayEditor : public IEditorBase {
private:
    // Non-owning UI and project references managed by the main frame
    LayCanvas* m_canvas = nullptr;
    ProjectManager* m_projectManager = nullptr;
    wxStatusBar* m_statusBar = nullptr;
    wxWindow* m_toolsContainer = nullptr;
    wxStaticText* m_titleLabel = nullptr;
    wxListCtrl* m_contentBrowser = nullptr;
    wxPropertyGrid* m_pg = nullptr;
    P_LayToolsPanel* m_toolsPanel = nullptr;

    // Active document state
    std::string m_fileName;
    std::string m_relativePath;
    std::filesystem::path m_editRoot;
    bool m_isUpdatingUI = false; // Guards against recursive UI/PropertyGrid callbacks

    bool InternalSave(bool silent);
    void UpdateTitleDirtyState();
    void SyncToolsUI();
    void SyncCamOffsetUI();
    void PopulateContentBrowser();

public:
    /// Initializes the LAY editor controller, mounts the tools panel, and wires canvas callbacks.
    LayEditor(
        LayCanvas* canvas,
        ProjectManager* pm,
        wxStatusBar* statusBar,
        wxWindow* toolsContainer = nullptr,
        wxStaticText* titleLabel = nullptr,
        wxListCtrl* contentBrowser = nullptr
    );
    ~LayEditor() override;

    /// Loads a .lay file (preferring Edited/), populates the canvas and sprite browser, and syncs the tools panel.
    void LoadFile(const std::string& relativePath, const std::filesystem::path& editRoot) override;
    /// Clears the canvas.
    void Clear() override;
    /// Populates the PropertyGrid with file metadata, per-layer parallax settings, and a room sprite Z-order overview.
    void BuildPropertyGrid(wxPropertyGrid* pg) override;
    /// Applies PropertyGrid edits (camera test offset, layer visibility, threshold, ScaleX/ScaleY) to the canvas.
    void OnPropertyChanged(wxPropertyGridEvent& event) override;
    /// Highlights or adds a layer for the clicked sprite thumbnail in the content browser.
    void OnListItemSelected(long index) override;
    /// Routes shared main-toolbar actions (Edit Mode, Select/Create tools, Delete, Save) to the LAY editor.
    void OnAction(EditorAction action) override;

    bool IsDirty() const override { return m_canvas ? m_canvas->HasUnsavedChanges() : false; }
    /// Encodes and saves modified .lay data to the project's Edited folder and DB.
    bool Save() override;
    /// Saves without showing confirmation dialogs (used for auto-save and pack-and-play).
    bool SilentSave() { return InternalSave(true); }

    /// Tool, camera-test, layer, and grid controls.
    void SetToolMode(int mode);
    void ToggleCameraTest();
    void AddRecord();
    void DeleteLayer();
    void RevertChanges();
    void ToggleGrid();
    void ToggleSnap();

    /// Shows or hides the LAY-specific tools panel in the sidebar.
    void ShowTools();
    void HideTools();
};
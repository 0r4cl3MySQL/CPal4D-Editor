#pragma once

#include "IEditorBase.h"
#include "SprCanvas.h"
#include "ProjectManager.h"
#include "SprToolsPage.h"
#include <wx/statusbr.h>
#include <wx/scrolwin.h>
#include <wx/listctrl.h>
#include <wx/filedlg.h>
#include <wx/propgrid/propgrid.h>
#include <vector>
#include <string>
#include <filesystem>
#include <utility>

/// Controller for editing .spr sprite manifests: coordinates SprCanvas, PropertyGrid, Content Browser, and the SPR tools sidebar.
class SprEditor : public IEditorBase {
private:
    // Non-owning UI and project references managed by the main frame
    SprCanvas* m_canvas;
    ProjectManager* m_projectManager;
    wxStatusBar* m_statusBar;
    wxStaticText* m_editorTitleLabel;
    wxScrolledWindow* m_toolsContainer;
    P_SprToolsPanel* m_toolsPanel = nullptr;
    wxListCtrl* m_contentBrowser;
    wxPropertyGrid* m_pg = nullptr;

    // Active document state
    std::string m_fileName;
    std::string m_internalPath;
    std::string m_relativePath;

    // Maps each Content Browser thumbnail index to its {gfxPath, frameIndex}
    std::vector<std::pair<std::string, int>> m_browserAssets;
    bool m_isUpdatingUI = false;

    void ScanAvailableGfxFiles();
    void MoveLayerUp();
    void MoveLayerDown();
    std::filesystem::path ResolveGfxPath(const std::string& gfxPath);
    void RefreshContentBrowser();

public:
    /// Initializes the SPR editor controller, mounts the tools panel, and binds sidebar/canvas events.
    SprEditor(SprCanvas* canvas, ProjectManager* pm, wxStatusBar* statusBar, wxStaticText* titleLabel, wxScrolledWindow* toolsContainer, wxListCtrl* browser);

    /// Loads a .spr file (preferring Edited/), scans project .gfx files, and populates the Content Browser.
    void LoadFile(const std::string& relativePath, const std::filesystem::path& editRoot) override;
    /// Exits Edit Mode and clears the canvas, layer list, and Content Browser.
    void Clear() override;
    /// Populates the PropertyGrid with sprite metadata, custom DB names, and visibility toggles.
    void BuildPropertyGrid(wxPropertyGrid* pg) override;
    /// Applies visibility and custom-name edits from the PropertyGrid.
    void OnPropertyChanged(wxPropertyGridEvent& event) override;
    /// Selects the clicked Content Browser .gfx frame as the active placement preview.
    void OnListItemSelected(long itemIndex) override;

    bool Save() override;
    bool SilentSave();
    bool InternalSave(bool silent);
    bool IsDirty() const override;
    /// Discards edited .spr changes and reloads the original game file.
    void RevertChanges();
    /// Routes shared main-toolbar actions (Edit Mode, Select/Create tools, Delete, Save) to the SPR editor.
    void OnAction(EditorAction action) override;

    void ShowTools();
    void HideTools();
    void UpdateToolsUI();

    void SetToolMode(int mode);
    void DeleteNode();
    void ToggleGrid();
    void ToggleSnap();

    void UpdateGfxFrameLimit();
    void UpdateAddPreview();

    // Actions delegated to GfxEditor via cb_RequestOpenGfx (1=Delete, 2=Import, 3=Export Selected, 4=Export All)
    void ImportGfx();
    void ExportSelectedFrameToPng();
    void ExportAllFramesToPng();
    void PromptSwitchToGfx(int action);

    std::function<void(const std::string&, int, int)> cb_RequestOpenGfx;
};
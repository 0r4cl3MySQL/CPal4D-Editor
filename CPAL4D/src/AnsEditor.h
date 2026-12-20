#pragma once

#include "IEditorBase.h"
#include "AnsCanvas.h"
#include "ProjectManager.h"
#include "PidDecoder.h"
#include "AnsToolsPage.h"
#include <wx/statusbr.h>
#include <wx/stattext.h>
#include <wx/propgrid/propgrid.h>
#include <wx/scrolwin.h>
#include <string>
#include <map>

/// Controller for editing .ans files: coordinates AnsCanvas, PropertyGrid, and the ANS tools sidebar.
class AnsEditor : public IEditorBase {
private:
    // Non-owning UI and project references managed by the main frame
    AnsCanvas* m_canvas = nullptr;
    ProjectManager* m_projectManager = nullptr;
    wxStatusBar* m_statusBar = nullptr;
    wxScrolledWindow* m_toolsContainer = nullptr;
    P_AnsToolsPanel* m_toolsPanel = nullptr;
    wxStaticText* m_titleLabel = nullptr;
    wxPropertyGrid* m_pg = nullptr;

    // Active document and auxiliary asset caches
    std::string m_fileName;
    std::string m_relativePath;
    std::filesystem::path m_editRoot;
    std::map<int, PidEntry> m_pidMap;
    std::map<int, wxFont> m_fontMap;
    bool m_isUpdatingUI = false; // Guards against recursive UI/PropertyGrid callbacks

    void UpdateTitleDirtyState();
    // Locates and decodes the matching room background image for Visual Mode preview.
    wxBitmap LoadRoomBackgroundBitmap(const std::string& ansRelPath, const std::filesystem::path& editRoot);
    // Loads .fti font definitions from the project for legacy subtitle rendering.
    void LoadFtiFonts(const std::filesystem::path& editRoot);

public:
    /// Initializes the ANS editor controller and binds canvas/tools-panel callbacks.
    AnsEditor(
        AnsCanvas* canvas,
        ProjectManager* pm,
        wxStatusBar* statusBar,
        wxScrolledWindow* toolsContainer,
        wxStaticText* titleLabel = nullptr
    );

    /// Loads an .ans file along with persons.pid, .fti fonts, and the room background bitmap.
    void LoadFile(const std::string& relativePath, const std::filesystem::path& editRoot) override;
    /// Clears the canvas, cached maps, and PropertyGrid reference.
    void Clear() override;
    /// Populates the PropertyGrid with file metadata and editable channel properties.
    void BuildPropertyGrid(wxPropertyGrid* pg) override;
    /// Applies PropertyGrid edits to the selected Answerer channel with undo support.
    void OnPropertyChanged(wxPropertyGridEvent& event) override;

    /// Saves modified .ans data to the project's Edited folder and DB.
    bool Save() override;
    /// Saves without showing confirmation dialogs (e.g. before auto-save or pack-and-play).
    bool SilentSave();
    /// Shared save implementation used by Save() and SilentSave().
    bool InternalSave(bool silent);
    bool IsDirty() const override;
    /// Discards edited .ans changes and reloads the original game file.
    void RevertChanges();
    /// Routes shared main-toolbar actions to the canvas or save handler.
    void OnAction(EditorAction action) override;

    void ToggleGrid();
    void ToggleSnap();

    /// Shows, hides, or synchronizes the ANS-specific tools panel in the sidebar.
    void ShowTools();
    void HideTools();
    void UpdateToolsUI();
};
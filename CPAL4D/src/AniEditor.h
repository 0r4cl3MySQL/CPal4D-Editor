#pragma once

#include "IEditorBase.h"
#include "AniCanvas.h"
#include "AniDecoder.h"
#include "ProjectManager.h"
#include <wx/statusbr.h>
#include <wx/listctrl.h>
#include <wx/toolbar.h>
#include <wx/stattext.h>
#include <wx/propgrid/propgrid.h>
#include <vector>

/// Controller for editing .ani files: coordinates AniCanvas, PropertyGrid, and frame edit dialogs.
class AniEditor : public IEditorBase {
private:
    // Non-owning UI and project references managed by the main frame
    AniCanvas* m_canvas = nullptr;
    wxListCtrl* m_contentBrowser = nullptr;
    wxStatusBar* m_statusBar = nullptr;
    wxToolBar* m_toolbar = nullptr;
    ProjectManager* m_projectManager = nullptr;
    wxStaticText* m_titleLabel = nullptr;
    wxPropertyGrid* m_pg = nullptr;

    // Active document state
    std::string m_fileName;
    std::string m_relativePath;
    AniSequence m_scene;
    std::vector<wxImage> m_frames;
    int m_activeDialog = 0; // 0 = None, 1 = Single Edit, 2 = Bulk Edit
    bool m_isUpdatingPG = false; // Guards against recursive PropertyGrid change events

    // Resolves an internal archive/game path (e.g. GFX reference) to an on-disk project path.
    std::filesystem::path ResolveInternalPath(const std::filesystem::path& editRoot, const std::string& internalPath);
    void SyncLivePropertyGrid(int stepIdx);
    void UpdateTitleDirtyState();
    bool InternalSave(bool silent);

public:
    /// Initializes the ANI editor controller and binds canvas step/dirty callbacks.
    AniEditor(
        AniCanvas* canvas,
        wxListCtrl* browser,
        wxStatusBar* statusBar,
        wxToolBar* toolbar = nullptr,
        ProjectManager* pm = nullptr,
        wxStaticText* titleLabel = nullptr
    );

    /// Decodes the .ani file, loads its linked .gfx frames into the browser, and populates the canvas.
    void LoadFile(const std::string& relativePath, const std::filesystem::path& editRoot) override;
    /// Clears the canvas, cached frames, PropertyGrid pointer, and content browser.
    void Clear() override;
    /// Populates the PropertyGrid with file metadata, global playback override, and active step fields.
    void BuildPropertyGrid(wxPropertyGrid* pg) override;
    /// Applies PropertyGrid edits to the playback override or active keyframe with undo support.
    void OnPropertyChanged(wxPropertyGridEvent& event) override;
    /// Jumps the timeline to the first sequence step referencing the selected GFX thumbnail.
    void OnListItemSelected(long index) override;
    /// Routes shared main-toolbar actions to the canvas or frame edit dialog.
    void OnAction(EditorAction action) override;

    bool IsDirty() const override { return m_canvas ? m_canvas->HasUnsavedChanges() : false; }
    /// Encodes and saves the modified .ani file to the project's Edited folder and DB.
    bool Save() override;
    /// Saves without showing confirmation dialogs (used for auto-save and pack-and-play).
    bool SilentSave();
    /// Discards edited .ani changes and reloads the original game asset.
    void RevertChanges();

    /// Opens the modal dialog to edit absolute properties of the selected keyframe.
    void OpenSingleEditDialog();
    /// Opens the modal dialog to apply relative offsets or overrides across all keyframes.
    void OpenBulkEditDialog();

    bool IsSingleEditOpen() const { return m_activeDialog == 1; }
    bool IsBulkEditOpen() const { return m_activeDialog == 2; }
};
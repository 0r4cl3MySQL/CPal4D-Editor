#pragma once

#include "IEditorBase.h"
#include "PaCanvas.h"
#include "PaDecoder.h"
#include "ProjectManager.h"
#include <wx/statusbr.h>
#include <wx/listctrl.h>
#include <wx/toolbar.h>
#include <wx/propgrid/propgrid.h>

/// Command IDs for PA-specific toolbar actions.
enum {
    wxID_PATPLAYANIM = 2900,
    wxID_PATPAUSEANIM,
    wxID_PATADDFRAME,
    wxID_PATREMOVEFRAME,
    wxID_PATEDITFRAMES,
    wxID_PATSAVE
};

/// Controller for viewing and editing .pa 2D animation scripts via PaCanvas, GFX frame browser, and PropertyGrid.
class PaEditor : public IEditorBase {
private:
    // Non-owning UI and project references managed by the main frame
    PaCanvas* m_canvas;
    wxListCtrl* m_contentBrowser;
    wxStatusBar* m_statusBar;
    wxToolBar* m_toolbar;
    wxPropertyGrid* m_pg = nullptr;
    ProjectManager* m_projectManager;

    // Active document & timeline selection state
    std::string m_fileName;
    std::string m_relativePath;
    int m_pgSelectedSeq = -1;
    int m_pgSelectedFrame = -1;

    // Active modal dialog indicator (0 = none, 1 = Single Edit, 2 = Bulk Edit)
    int m_activeDialog = 0;

    std::filesystem::path ResolveInternalPath(const std::filesystem::path& editRoot, const std::string& internalPath);
    bool InternalSave(bool silent);

public:
    /// Initializes the PA editor controller and wires canvas frame-selection callbacks.
    PaEditor(PaCanvas* canvas, wxListCtrl* browser, wxStatusBar* statusBar, wxToolBar* toolbar, ProjectManager* projectManager);

    /// Decodes a .pa file, overlays DB modifications, loads its .gfx sheet into the browser, and populates the canvas.
    void LoadFile(const std::string& relativePath, const std::filesystem::path& editRoot) override;
    /// Clears the canvas and resets timeline selection indices.
    void Clear() override;
    /// Populates the PropertyGrid with file metadata, sequence filter, and editable fields for the selected frame.
    void BuildPropertyGrid(wxPropertyGrid* pg) override;
    /// Applies PropertyGrid edits (sequence filter or frame properties) with undo history.
    void OnPropertyChanged(wxPropertyGridEvent& event) override;

    /// Routes shared main-toolbar actions (Play, Pause, Add Frame, Single Edit, Save) to the PA editor.
    void OnAction(EditorAction action) override;

    /// Encodes and saves modified .pa data to the project's Edited folder and DB.
    bool Save() override;
    /// Saves without showing confirmation dialogs (used for auto-save and pack-and-play).
    bool SilentSave();

    bool IsDirty() const override { return m_canvas ? m_canvas->HasUnsavedChanges() : false; }

    /// Opens the modal dialog for editing a single selected frame (absolute values) or an entire sequence group (relative GFX shift).
    void OpenSingleEditDialog();
    void OpenBulkEditDialog();

    /// Discards edited .pa changes and reloads the original game file.
    void RevertChanges();

    bool IsSingleEditOpen() const { return m_activeDialog == 1; }
    bool IsBulkEditOpen() const { return m_activeDialog == 2; }
};
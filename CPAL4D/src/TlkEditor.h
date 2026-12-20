#pragma once

#include "IEditorBase.h"
#include "TlkCanvas.h"
#include "TlkDecoder.h"
#include "TlkEncoder.h"
#include "ProjectManager.h"
#include <wx/statusbr.h>
#include <wx/toolbar.h>
#include <wx/propgrid/propgrid.h>
#include <map>
#include <set>

/// Controller for viewing and editing .tlk dialogue trees paired with .txf texts and .gid character IDs.
class TlkEditor : public IEditorBase {
private:
    // Non-owning UI and project references managed by the main frame
    TlkCanvas* m_canvas;
    ProjectManager* m_projectManager;
    wxStatusBar* m_statusBar;
    wxToolBar* m_toolbar;
    wxPropertyGrid* m_pg = nullptr;

    // Active document and character-filtering state
    std::string m_fileName;
    std::string m_relativePath;
    TlkScene m_scene;
    std::map<int, int> m_gidMap;
    std::set<int> m_allowedCharacters;

    bool m_isDirty = false;
    int m_activeDialog = 0; // 0 = none, 1 = Edit modal open, 2 = Add modal open

    bool InternalSave(bool silent);

public:
    /// Initializes the TLK editor controller and binds canvas callbacks.
    TlkEditor(TlkCanvas* canvas, ProjectManager* projectManager, wxStatusBar* statusBar, wxToolBar* toolbar);

    /// Loads a .tlk file (preferring Edited/), resolves sibling/parent .txf and .gid files, and overlays DB edits/layouts.
    void LoadFile(const std::string& relativePath, const std::filesystem::path& editRoot) override;
    /// Clears the canvas and loaded scene.
    void Clear() override;
    /// Populates the PropertyGrid with scene settings, palette colors, and sorted dialogue nodes.
    void BuildPropertyGrid(wxPropertyGrid* pg) override;

    /// Routes Edit/Add node dialogs and Save actions to the TLK editor.
    void OnAction(EditorAction action) override;
    void OnPropertyChanged(wxPropertyGridEvent& event) override;
    void OnGridCellSelected(int row, int col) override;
    std::string GetAudioPreviewPath() const override;

    bool Save() override;
    bool SilentSave();
    bool IsDirty() const override;

    /// Deletes saved TLK modifications and layouts, clears undo history, and reloads the original file.
    void RevertChanges();

    bool IsEditDialogOpen() const { return m_activeDialog == 1; }
    bool IsAddDialogOpen() const { return m_activeDialog == 2; }
};
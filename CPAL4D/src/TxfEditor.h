#pragma once

#include "IEditorBase.h"
#include "TxfCanvas.h"
#include "TxfDecoder.h"
#include "ProjectManager.h"
#include "GlobalHistory.h"
#include <wx/statusbr.h>
#include <wx/toolbar.h>

/// Controller for editing .txf text tables: coordinates TxfCanvas, PropertyGrid, SQLite translations, and TxfEncoder.
class TxfEditor : public IEditorBase {
private:
    // Non-owning UI and project references managed by the main frame
    TxfCanvas* m_canvas;
    ProjectManager* m_projectManager;
    wxStatusBar* m_statusBar;
    wxToolBar* m_toolbar;

    std::string m_fileName;
    std::string m_relativePath;
    TxfScene m_scene;

    void ShowAddStringDialog();
    bool InternalSave(bool silent);

public:
    /// Initializes the TXF editor controller and binds canvas shortcut callbacks.
    TxfEditor(TxfCanvas* canvas, ProjectManager* pm, wxStatusBar* statusBar, wxToolBar* toolbar);

    /// Decodes a .txf file and overlays saved DB translations plus any Edited/ modifications.
    void LoadFile(const std::string& relativePath, const std::filesystem::path& editRoot) override;
    /// Clears the canvas and loaded scene.
    void Clear() override;

    /// Populates the PropertyGrid with translation statistics and editable Anim Trigger / Audio Path fields.
    void BuildPropertyGrid(wxPropertyGrid* pg) override;
    /// Applies PropertyGrid edits (Anim Trigger, Audio Path) to the active row.
    void OnPropertyChanged(wxPropertyGridEvent& event) override;

    bool Save() override;
    bool SilentSave();
    bool IsDirty() const override;

    void OnGridCellSelected(int row, int col) override;
    void OnAction(EditorAction action) override;
    std::string GetAudioPreviewPath() const override;

    /// Clears DB translations, deletes Edited/.txf, resets undo history, and reloads the original file.
    void RevertChanges();
};
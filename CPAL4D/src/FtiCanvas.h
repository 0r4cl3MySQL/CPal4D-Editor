#pragma once

#include <wx/wx.h>
#include <wx/grid.h>
#include <wx/splitter.h>
#include <vector>
#include <functional>
#include "FtiDecoder.h"
#include "ProjectManager.h"

class FtiPreviewPanel;

/// Split-view panel for inspecting and editing .fti font tables: editable wxGrid on one side and a live rendered font preview on the other.
class FtiCanvas : public wxPanel {
public:
    /// Initializes the split layout, font table grid, and live preview pane.
    FtiCanvas(wxWindow* parent);
    ~FtiCanvas();

    /// Callbacks consumed by FtiEditor to trigger add-font dialogs and saves.
    std::function<void()> cb_AddFont;
    std::function<void()> cb_Save;

    /// Disables Edit Mode and resets all grid rows, preview state, and dirty flags.
    void ExitEditModeAndClear();

    /// Populates the font grid from a decoded FtiScene and overlays any saved DB modifications.
    void LoadFtiScene(const FtiScene& scene, const std::string& filename, const std::vector<ProjectManager::DbFtiRow>& dbMods);
    /// Clears all grid rows, cached entries, and the preview panel.
    void ClearCanvas();

    /// Toggles interactive editing on the font grid.
    void ToggleEditMode();
    bool IsEditMode() const { return m_editMode; }

    bool HasUnsavedChanges() const { return m_hasUnsavedChanges; }
    void ClearUnsavedChanges() { m_hasUnsavedChanges = false; }

    /// Reconstructs an FtiScene from the current grid entries and preserved raw header.
    FtiScene GetScene() const;
    const std::vector<FtiEntry>& GetEntries() const { return m_entries; }
    /// Returns only the font rows modified during the current session for DB persistence.
    std::vector<ProjectManager::DbFtiRow> GetModifiedRows() const;

    /// Opens the modal font-edit dialog for the currently selected grid row.
    bool EditSelectedFont();
    /// Appends a new font entry to the grid and marks it as modified.
    bool InjectNewEntry(const FtiEntry& newEntry);

private:
    // Split UI layout
    wxSplitterWindow* m_splitter;
    wxGrid* m_grid;
    FtiPreviewPanel* m_previewPanel;

    // Active font entries & dirty tracking
    std::vector<FtiEntry> m_entries;
    std::vector<unsigned char> m_rawHeader;
    std::vector<bool> m_modifiedRows;

    bool m_editMode = false;
    bool m_hasUnsavedChanges = false;

    void OnSize(wxSizeEvent& event);
    void OnGridCellSelected(wxGridEvent& event);
    void OnGridCellDClick(wxGridEvent& event);
    void OnGridCellChange(wxGridEvent& event);
    void OnCharHook(wxKeyEvent& event);
};
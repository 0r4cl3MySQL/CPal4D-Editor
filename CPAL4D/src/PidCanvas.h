#pragma once

#include <wx/wx.h>
#include <wx/grid.h>
#include <vector>
#include <functional>
#include "PidDecoder.h"
#include "ProjectManager.h"

/// Editable 3-column table view (Character ID, Subtitle RGB Color, Font ID) for inspecting and modifying .pid files.
class PidCanvas : public wxPanel {
public:
    /// Initializes the 3-column dark-mode wxGrid and binds edit/keyboard handlers.
    PidCanvas(wxWindow* parent);
    ~PidCanvas();

    /// Callbacks invoked on Ctrl+N (add person) and Ctrl+S (save).
    std::function<void()> cb_AddPerson;
    std::function<void()> cb_Save;

    /// Commits any active cell editor and exits Edit Mode.
    void ExitEditModeAndClear();
    /// Toggles interactive editing for character IDs, RGB colors, and Font IDs.
    void ToggleEditMode();
    bool IsEditMode() const { return m_editMode; }

    bool HasUnsavedChanges() const { return m_hasUnsavedChanges; }
    void ClearUnsavedChanges() { m_hasUnsavedChanges = false; }

    /// Populates the grid from a decoded PidScene, overlaying and highlighting any DB modifications.
    void LoadPidScene(const PidScene& scene, const std::string& filename, const std::vector<ProjectManager::DbPidRow>& dbMods);
    /// Clears all grid rows and cached entries.
    void ClearCanvas();

    /// Returns the current in-memory PidScene or raw entry list.
    PidScene GetScene() const;
    const std::vector<PidEntry>& GetEntries() const { return m_entries; }
    /// Returns only the rows modified since loading for SQLite persistence.
    std::vector<ProjectManager::DbPidRow> GetModifiedRows() const;

    /// Appends a new unique PidEntry to the table with undo/redo history; returns false if characterId already exists.
    bool InjectNewEntry(const PidEntry& newEntry);

private:
    wxGrid* m_grid;
    std::vector<PidEntry> m_entries;
    std::vector<bool> m_modifiedRows;
    std::string m_version;

    bool m_editMode = false;
    bool m_hasUnsavedChanges = false;

    void ApplyRowStyles(int i);
    void OnSize(wxSizeEvent& event);
    void OnGridCellDClick(wxGridEvent& event);
    void OnGridCellChange(wxGridEvent& event);
    void OnCharHook(wxKeyEvent& event);
};
#pragma once

#include <wx/wx.h>
#include <wx/listctrl.h>
#include <wx/splitter.h>
#include <vector>
#include <map>
#include <functional>
#include "GidDecoder.h"
#include "TxfDecoder.h"
#include "ProjectManager.h"

/// Custom event posted when a GID row with an associated audio/voiceover path is selected.
wxDECLARE_EVENT(wxEVT_GID_AUDIO_SELECTED, wxCommandEvent);

/// Command IDs for GID-specific toolbar/context actions.
enum {
    wxID_GIDEDIT = 40001,
    wxID_GIDPLAYDABING = 40002,
    wxID_GIDSAVEEDIT = 40003,
    wxID_GIDADD = 40004
};

/// Logical node categories displayed in the GID execution/dialog flow graph.
enum class GidNodeType { Init, Part, Text, Audio, End };

/// Visual layout and text content for a single node card in the GID flow graph.
struct GidUiNode {
    int id;
    GidNodeType type;
    wxRect2DDouble bounds;
    wxPoint2DDouble inPin;
    wxPoint2DDouble outPin;
    wxString title;
    wxColor headerColor;
    std::vector<wxString> lines;
    std::string audioPath;
};

/// Directed connection wire between two GID graph node IDs.
struct GidUiWire {
    int fromNodeId;
    int toNodeId;
    wxColor color;
};

/// Cached node graph layout for a specific GID entry.
struct GidGraphState {
    bool isInitialized = false;
    std::vector<GidUiNode> nodes;
    std::vector<GidUiWire> wires;
};

class GidNodeView;
class GidListCtrl;

/// Split-view panel for inspecting and editing .gid files: virtual entry list on one side and an interactive flow graph on the other.
class GidCanvas : public wxPanel {
public:
    /// Initializes the split layout, virtual GID list, and node-graph view.
    GidCanvas(wxWindow* parent);
    ~GidCanvas();

    /// Callbacks consumed by GidEditor to trigger add-entry, save, and voiceover playback actions.
    std::function<void()> cb_AddString;
    std::function<void()> cb_Save;
    std::function<void()> cb_PlaySound;

    const std::vector<TxfEntry>& GetTxfEntries() const { return m_txfEntries; }
    const std::vector<GidEntry>& GetGidEntries() const { return m_entries; }

    /// Exits Edit Mode and clears active selection/edit state.
    void ExitEditModeAndClear();

    /// Populates the list and graph cache from decoded GID/TXF scenes and overlays saved DB modifications.
    void LoadGidScene(const GidScene& scene, const TxfScene& txfScene, const std::string& filename, const std::vector<ProjectManager::DbGidRow>& dbMods);
    /// Clears all entries, cached graphs, and resets the list and graph view.
    void ClearCanvas();

    /// Appends a new GID entry to the list and marks it as modified.
    bool InjectNewEntry(int id, int partIndex, int type, int flag);

    /// Toggles Edit Mode on the GID canvas; returns the new Edit Mode state.
    bool ToggleEditMode();
    bool IsEditMode() const { return m_editMode; }
    /// Clears the unsaved-changes flag and refreshes row styling.
    void MarkSaved();
    bool HasUnsavedChanges() const { return m_hasUnsavedChanges; }

    /// Returns the resolved voiceover/audio path for the currently selected GID row, if any.
    std::string GetSelectedAudioPath() const;

    /// Returns only the GID rows modified during the current session for SQLite persistence.
    std::vector<ProjectManager::DbGidRow> GetModifiedRows() const {
        std::vector<ProjectManager::DbGidRow> mods;
        for (size_t i = 0; i < m_modifiedRows.size(); i++) {
            if (m_modifiedRows[i]) {
                ProjectManager::DbGidRow r;
                r.id = m_entries[i].id;
                r.partIndex = m_entries[i].partIndex;
                r.type = m_entries[i].type;
                r.flag = m_entries[i].flag;
                mods.push_back(r);
            }
        }
        return mods;
    }

    /// Reconstructs a GidScene snapshot from the current entry list.
    GidScene GetCurrentScene() const {
        GidScene scene;
        scene.totalCount = static_cast<int>(m_entries.size());
        scene.entries = m_entries;
        return scene;
    }

    /// Returns the underlying virtual list control.
    wxListCtrl* GetList() const { return (wxListCtrl*)m_list; }

    int GetSelectedRow() const;
    const GidEntry& GetEntry(int row) const { return m_entries[row]; }
    bool IsRowModified(int row) const { return row >= 0 && row < m_modifiedRows.size() ? m_modifiedRows[row] : false; }

    /// Updates the type or flag field for the specified row and marks it modified.
    void SetEntryType(int row, int newType);
    void SetEntryFlag(int row, int newFlag);

    friend class GidListCtrl;

private:
    // Split UI layout
    wxSplitterWindow* m_splitter;
    GidListCtrl* m_list;
    GidNodeView* m_nodeView;

    // Active GID/TXF data, dirty flags, and per-entry graph layout cache
    std::vector<GidEntry> m_entries;
    std::vector<TxfEntry> m_txfEntries;
    std::vector<bool> m_modifiedRows;
    std::map<int, GidGraphState> m_graphCache;

    bool m_editMode = false;
    bool m_hasUnsavedChanges = false;

    void OnSize(wxSizeEvent& event);
    void OnListItemSelected(wxListEvent& event);
    void OnListActivated(wxListEvent& event);
    void OnCharHook(wxKeyEvent& event);
};
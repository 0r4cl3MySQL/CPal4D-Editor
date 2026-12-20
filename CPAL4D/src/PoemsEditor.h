#pragma once
#include "PoemsToolsPage.h"
#include "PoemsDecoder.h"
#include "TxfEncoder.h"
#include <wx/statusbr.h>
#include <wx/scrolwin.h>
#include <functional>
#include <string>
#include <vector>

class RomCanvas;
class ProjectManager;

/// Interactive editor controller for Poems (poem/word bank management and synchronized TXF text editing).
class PoemsEditor {
public:
    /// Tracks a newly created TXF text entry and its role in the Poems minigame.
    struct AddedTxfItem {
        int id = 0;
        int type = 0; // 0 = Poem, 1 = Answer word, 2 = Distractor word
    };

    /// Undo/redo state snapshot capturing the Poems config, selection, and staged TXF entries.
    struct PoemsSnapshot {
        PoemsConfig cfg;
        int selectedPoem = 0;
        int selectedExtra = 0;
        std::vector<UiEntry> pendingTxf;
        std::vector<AddedTxfItem> addedTxf;
        std::vector<TxfEntry> txfEntries;
    };

private:
    RomCanvas* m_canvas = nullptr;
    ProjectManager* m_projectManager = nullptr;
    wxStatusBar* m_statusBar = nullptr;
    wxStaticText* m_editorTitle = nullptr;
    wxScrolledWindow* m_toolsContainer = nullptr;
    P_MiniGamePoemsPanel* m_panel = nullptr;

    std::vector<UiEntry> m_pendingTxfEntries;
    std::vector<AddedTxfItem> m_addedTxfItems;
    int m_selectedExtraIndex = 0;

    bool m_isActive = false;
    bool m_isDirty = false;
    bool m_isUpdatingUI = false;

    void BindPanelEvents();
    PoemsSnapshot CaptureSnapshot() const;
    void ApplySnapshot(const PoemsSnapshot& snap);
    void PushHistory(const std::string& desc, const PoemsSnapshot& before, const PoemsSnapshot& after);
    void MarkDirty();
    void UpdateTitleDirtyState();

    void RefreshAllUI();
    void RefreshPoemDropdown();
    void RefreshSelectedPoemFields();
    void RefreshExtraTextUI();
    void RefreshWordsList();
    void RefreshPropertiesGrid();

    wxString LookupTxfText(int id) const;
    int FindFirstFreeTxfId() const;

public:
    PoemsEditor(
        RomCanvas* canvas,
        ProjectManager* pm,
        wxStatusBar* statusBar,
        wxStaticText* editorTitle,
        wxScrolledWindow* toolsContainer);
    ~PoemsEditor();

    /// Activates the Poems tools panel.
    void EnterEditMode();
    /// Deactivates the Poems editor and restores standard ROM preview controls.
    void ExitEditMode();
    bool IsActive() const { return m_isActive; }
    bool IsDirty() const { return m_isDirty; }

    /// Saves modified Poems INI data and pending TXF edits without confirmation dialogs.
    bool SilentSave();
    /// Saves modified Poems INI data and pending TXF edits with user feedback.
    bool Save();
    /// Discards all edits and reloads the original Poems configuration.
    void RevertChanges();

    std::function<void()> cb_OnExitMinigameEdit;
    std::function<void()> cb_OnRebuildPropertyGrid;
};

#pragma once
#include "KrizovkaToolsPage.h"
#include "KrizovkaDecoder.h"
#include "TxfCanvas.h"
#include <wx/statusbr.h>
#include <wx/scrolwin.h>
#include <wx/listctrl.h>
#include <functional>
#include <string>
#include <map>

class RomCanvas;
class ProjectManager;

/// Interactive editor controller for Krizovka (crossword levels, word ordering, clue icons, and TXF text edits).
class KrizovkaEditor {
public:
    /// Undo/redo state snapshot capturing the Krizovka config, active level, selected word, and staged TXF edits.
    struct KrizovkaSnapshot {
        KrizovkaConfig cfg;
        std::string selectedLevel;
        int selectedWord = -1;
        std::map<int, wxString> pendingTxfEdits;
    };

private:
    RomCanvas* m_canvas = nullptr;
    ProjectManager* m_projectManager = nullptr;
    wxListCtrl* m_contentBrowser = nullptr;
    wxStatusBar* m_statusBar = nullptr;
    wxStaticText* m_editorTitle = nullptr;
    wxScrolledWindow* m_toolsContainer = nullptr;
    P_MiniGameKrizovkaPanel* m_panel = nullptr;

    bool m_isActive = false;
    bool m_isDirty = false;
    bool m_isUpdatingUI = false;
    int m_selectedWord = -1;
    std::map<int, wxString> m_pendingTxfEdits; // TXF textId -> edited Unicode text

    void BindPanelEvents();
    KrizovkaSnapshot CaptureSnapshot() const;
    void ApplySnapshot(const KrizovkaSnapshot& snap);
    void PushHistory(const std::string& desc, const KrizovkaSnapshot& before, const KrizovkaSnapshot& after);
    void MarkDirty();
    void UpdateTitleDirtyState();

    KrizovkaLevel* GetActiveLevel();
    const KrizovkaLevel* GetActiveLevel() const;

    wxString ResolveTxfText(int textId, bool* outExists = nullptr) const;
    void ApplyTxfTextInMemory(int textId, const wxString& newText);
    int FindNextFreeTxfId() const;

    void RefreshLevelDropdown();
    void RefreshWordsList();
    void RefreshSelectedWordFields();
    void RefreshTajenkaPreview();
    void RefreshPropertiesGrid();

    void RemoveCurrentLevel();
    void OnCanvasAction(float worldX, float worldY, bool isRightClick);

public:
    KrizovkaEditor(
        RomCanvas* canvas,
        ProjectManager* pm,
        wxListCtrl* contentBrowser,
        wxStatusBar* statusBar,
        wxStaticText* editorTitle,
        wxScrolledWindow* toolsContainer);
    ~KrizovkaEditor();

    void RefreshAllUI();
    void PopulateContentBrowser();
    /// Synchronizes editor UI after the active crossword level is changed externally.
    void OnExternalLevelChanged();

    /// Activates the Krizovka tools panel and binds canvas/browser interactions.
    void EnterEditMode();
    /// Deactivates the Krizovka editor and restores standard ROM preview controls.
    void ExitEditMode();
    bool IsActive() const { return m_isActive; }
    bool IsDirty() const { return m_isDirty; }

    void SetToolMode(int mode); // 0 = Select
    void AddWord();
    void RemoveSelectedWord();
    void MoveSelectedWord(int delta);
    /// Assigns the selected clue icon from the Content Browser to the active crossword word.
    void OnContentBrowserItemSelected(long itemIndex);

    /// Saves modified Krizovka INI sections and pending TXF edits without confirmation dialogs.
    bool SilentSave();
    /// Saves modified Krizovka INI sections and pending TXF edits with user feedback.
    bool Save();
    /// Discards all edits and reloads the original Krizovka configuration.
    void RevertChanges();

    std::function<void()> cb_OnExitMinigameEdit;
    std::function<void()> cb_OnRebuildPropertyGrid;
};

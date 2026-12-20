#pragma once
#include "EnglishToolsPage.h"
#include "EnglishDecoder.h"
#include "TxfCanvas.h"
#include <wx/statusbr.h>
#include <wx/scrolwin.h>
#include <wx/listctrl.h>
#include <functional>
#include <string>
#include <map>

class RomCanvas;
class ProjectManager;

/// Interactive editor controller for English lessons and exams with synchronized TXF text editing.
class EnglishEditor {
public:
    /// Undo/redo state snapshot capturing the English config, active mode, selection, and staged TXF edits.
    struct EnglishSnapshot {
        EnglishConfig cfg;
        int activeMode = 0; // 0 = Lesson, 1 = Exam
        int selectedItem = -1;
        std::map<int, wxString> pendingTxfEdits;
    };

private:
    RomCanvas* m_canvas = nullptr;
    ProjectManager* m_projectManager = nullptr;
    wxListCtrl* m_contentBrowser = nullptr;
    wxStatusBar* m_statusBar = nullptr;
    wxStaticText* m_editorTitle = nullptr;
    wxScrolledWindow* m_toolsContainer = nullptr;
    P_MiniGameEnglishPanel* m_panel = nullptr;

    bool m_isActive = false;
    bool m_isDirty = false;
    bool m_isUpdatingUI = false;
    int m_activeMode = 0; // 0 = Lesson, 1 = Exam
    int m_selectedItem = -1;
    std::map<int, wxString> m_pendingTxfEdits;

    void BindPanelEvents();
    EnglishSnapshot CaptureSnapshot() const;
    void ApplySnapshot(const EnglishSnapshot& snap);
    void PushHistory(const std::string& desc, const EnglishSnapshot& before, const EnglishSnapshot& after);
    void MarkDirty();
    void UpdateTitleDirtyState();

    wxString ResolveTxfText(int textId, bool* outExists = nullptr) const;
    void ApplyTxfTextInMemory(int textId, const wxString& newText);
    int FindNextFreeTxfId() const;

    void RefreshAllUI();
    void RefreshItemsList();
    void RefreshSelectedItemFields();
    void RefreshPropertiesGrid();
    void SyncCanvasHighlight();

    void OnCanvasAction(float worldX, float worldY, bool isRightClick);

public:
    EnglishEditor(
        RomCanvas* canvas,
        ProjectManager* pm,
        wxListCtrl* contentBrowser,
        wxStatusBar* statusBar,
        wxStaticText* editorTitle,
        wxScrolledWindow* toolsContainer);
    ~EnglishEditor();

    /// Activates the English tools panel and binds canvas selection.
    void EnterEditMode();
    /// Deactivates the English editor and restores standard ROM preview controls.
    void ExitEditMode();
    bool IsActive() const { return m_isActive; }
    bool IsDirty() const { return m_isDirty; }

    void SetToolMode(int mode); // 0 = Select
    void AddItem();
    void RemoveSelectedItem();

    /// Saves modified English INI sections and pending TXF edits without confirmation dialogs.
    bool SilentSave();
    /// Saves modified English INI sections and pending TXF edits with user feedback.
    bool Save();
    /// Discards all edits and reloads the original English configuration.
    void RevertChanges();

    std::function<void()> cb_OnExitMinigameEdit;
    std::function<void()> cb_OnRebuildPropertyGrid;
};

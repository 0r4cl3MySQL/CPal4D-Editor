#pragma once

#include <wx/wx.h>
#include <wx/listctrl.h>
#include <wx/splitter.h>
#include <wx/spinctrl.h>
#include <functional>
#include <vector>
#include "TxfDecoder.h"
#include "GlobalHistory.h"

class TxfSearchDialogImpl;
class TxfListCtrl;

/// Editable UI row representing a single .txf text entry and its translation/dirty state.
struct UiEntry {
    int originalId;
    int partIndex = 0;
    wxString idStr;
    wxString audioPath;
    wxString decodedText;

    int animTrigger;
    wxString translatedText;

    bool isEdited = false;
    bool isNewInjection = false;
    bool isAudioEdited = false;
    bool isTriggerEdited = false;
    bool isDbLoaded = false;
};

/// Virtual-list TXF translation editor with a Poedit-style split bottom panel, sorting, search, and undo history.
class TxfCanvas : public wxPanel {
public:
    /// Initializes the virtual wxListCtrl, split translation editor panel, and event bindings.
    TxfCanvas(wxWindow* parent);
    ~TxfCanvas();

    friend class TxfListCtrl;

    TxfListCtrl* m_list = nullptr;

    /// Populates the virtual list from a decoded TxfScene.
    void LoadTxfScene(const TxfScene& scene, const std::string& filename);
    /// Clears all entries, sorting state, and the virtual list.
    void ClearCanvas();

    /// Sets translation text for listIndex (used by undo/redo commands) and syncs the bottom editor if active.
    void SetTranslation(long listIndex, const wxString& text);
    /// Commits any pending text edit in the active row to GlobalHistory.
    void CommitCurrentEditToHistory();
    void FocusTranslationBox();

    /// Toggles the bottom translation editor split panel (prompts if unsaved changes exist when closing).
    bool ToggleEditMode();
    bool IsEditMode() const { return m_editMode; }
    bool HasUnsavedChanges() const { return m_hasUnsavedChanges; }
    /// Marks all dirty entries as saved (transitioning edited rows to DB-loaded blue highlight).
    void MarkSaved();

    const UiEntry* GetSelectedEntry(long listIndex) const;
    void ApplyTranslation(long listIndex, const wxString& newTranslation);
    /// Overlays a saved DB or Edited-file translation, PA byte, and optional audio path onto an existing entry.
    void ApplyDbTranslation(int id, int partIndex, const wxString& translation, int paByte, const wxString& audioPath = wxEmptyString);
    /// Returns all modified/injected entries with escaped "\n" sequences restored to 0x0A for TxfEncoder::Save.
    std::vector<UiEntry> GetEntriesForExport() const;

    void RefreshGrid();
    void SelectFirstRow();

    wxListCtrl* GetList() const { return (wxListCtrl*)m_list; }
    /// Appends a new unique text ID entry; returns false if the ID already exists.
    bool InjectNewEntry(int id, int animTrigger, const wxString& audioPath, bool quiet = false);
    long GetSelectedRowIndex() const;

    void SetEntryAudio(long listIndex, const wxString& newAudio);
    void SetEntryTrigger(long listIndex, int newTrigger);
    std::vector<UiEntry> GetModifiedEntries() const;

    // Floating search dialog controls
    void ShowSearchDialog();
    void CloseSearchDialog();
    bool IsSearchDialogOpen() const { return m_searchDialog != nullptr; }
    bool PerformSearch(const wxString& query, bool searchDown);
    void PerformSearchAll(const wxString& query, std::vector<wxString>& outResults, std::vector<int>& outRows);
    void JumpToRow(int row);

    /// Shortcut callbacks wired by TxfEditor (Ctrl+N, Space/Ctrl+P, Ctrl+S).
    std::function<void()> cb_AddString = nullptr;
    std::function<void()> cb_PlaySound = nullptr;
    std::function<void()> cb_Save = nullptr;

private:
    wxSplitterWindow* m_splitter;
    wxPanel* m_bottomPanel;
    wxTextCtrl* m_txtOriginal;
    wxTextCtrl* m_txtTranslated;
    wxSpinCtrl* m_spinPA;

    std::vector<UiEntry> m_baseEntries;
    std::vector<const UiEntry*> m_viewEntries;

    bool m_isLoaded = false;
    bool m_editMode = false;
    bool m_hasUnsavedChanges = false;
    long m_activeRowIndex = -1;
    bool m_isUpdatingUI = false;
    int m_sortCol = -1;
    int m_sortState = 0;

    wxString m_textBeforeEdit = "";

    TxfSearchDialogImpl* m_searchDialog = nullptr;
    int m_lastSearchRow = -1;
    wxString m_lastSearchQuery = "";

    void OnSize(wxSizeEvent& event);
    void OnListItemSelected(wxListEvent& event);
    void OnListColClick(wxListEvent& event);
    void OnListKeyDown(wxKeyEvent& event);
    void OnTranslationTextChanged(wxCommandEvent& event);
    void OnTranslationKeyDown(wxKeyEvent& event);
    void OnPaByteChanged(wxSpinEvent& event);
    void UpdateBottomPanel();
};
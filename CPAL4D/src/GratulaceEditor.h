#pragma once
#include <wx/wx.h>
#include <wx/scrolwin.h>
#include <filesystem>
#include <functional>
#include <vector>
#include <string>
#include "GratulaceDecoder.h"
#include "GratulaceEncoder.h"
#include "GratulaceToolsPage.h"

class RomCanvas;
class ProjectManager;

/// Interactive editor controller for the Gratulace scoreboard columns (ordering, icons, and target areas).
class GratulaceEditor {
private:
    RomCanvas* m_canvas = nullptr;
    ProjectManager* m_pm = nullptr;
    wxStatusBar* m_statusBar = nullptr;
    wxStaticText* m_editorTitle = nullptr;
    wxScrolledWindow* m_toolsPanel = nullptr;

    P_MiniGameGratulacePanel* m_ui = nullptr;

    GratulaceConfig m_config;
    GratulaceConfig m_originalConfig;
    std::filesystem::path m_sourceIniPath;
    std::filesystem::path m_editRoot;
    std::string m_cdrIssue;
    std::vector<wxBitmap> m_iconsGfx;

    int m_selectedColId = -1;
    int m_toolMode = 0; // 0 = Select, 2 = Add
    bool m_isUpdatingUI = false;
    bool m_isDirty = false;
    bool m_isActive = false;

    void BuildUI();
    void LoadIcons();
    void LoadIniSections();
    void RefreshColList();
    void SyncSelectedColToUI();
    void UpdateIconPreview(int gfxFrame);
    void PushConfigToCanvas();
    void UpdateTitleDirtyState();
    void PushConfigCommand(const std::string& desc, const GratulaceConfig& before, const GratulaceConfig& after, int selBefore, int selAfter);

    void HandleCanvasAction(float worldX, float worldY, bool isRightClick);

    void OnColListSelected(wxCommandEvent& e);
    void OnAddCol(wxCommandEvent& e);
    void OnRemoveCol(wxCommandEvent& e);
    void OnMoveLeft(wxCommandEvent& e);
    void OnMoveRight(wxCommandEvent& e);
    void OnDeleteAllCols(wxCommandEvent& e);
    void OnPropertyChanged();

public:
    std::function<void()> cb_OnExitMinigameEdit = nullptr;
    std::function<void()> cb_OnRebuildPropertyGrid = nullptr;

    GratulaceEditor(RomCanvas* canvas, ProjectManager* pm, wxStatusBar* statusBar, wxStaticText* title, wxScrolledWindow* toolsPanel);
    ~GratulaceEditor();

    /// Activates the Gratulace tools panel and loads icon/INI data.
    void EnterEditMode();
    /// Deactivates the Gratulace editor and restores standard ROM preview controls.
    void ExitEditMode();
    bool IsActive() const { return m_isActive; }

    void SetToolMode(int mode);
    int GetToolMode() const { return m_toolMode; }
    void SelectColById(int colId);

    void AddCol();
    void DeleteSelectedCol();
    void MoveSelectedCol(int delta);
    /// Discards all edits and restores the original Gratulace configuration.
    void RevertChanges();
    /// Saves modified Gratulace columns with user feedback.
    bool Save();
    /// Saves modified Gratulace columns without confirmation dialogs.
    bool SilentSave();
    bool IsDirty() const { return m_isDirty; }
};

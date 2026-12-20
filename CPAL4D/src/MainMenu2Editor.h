#pragma once
#include <wx/wx.h>
#include <wx/scrolwin.h>
#include <filesystem>
#include <functional>
#include <vector>
#include <string>
#include "MainMenu2Decoder.h"
#include "MainMenu2Encoder.h"
#include "MainMenu2ToolsPage.h"
#include "TxfDecoder.h"

class RomCanvas;
class ProjectManager;

/// Interactive editor controller for MainMenu2 (multi-room sub-menus, icon ordering, and TXF title/description texts).
class MainMenu2Editor {
private:
    RomCanvas* m_canvas = nullptr;
    ProjectManager* m_pm = nullptr;
    wxStatusBar* m_statusBar = nullptr;
    wxStaticText* m_editorTitle = nullptr;
    wxScrolledWindow* m_toolsPanel = nullptr;

    P_MiniGameMainMenu2Panel* m_ui = nullptr;

    MainMenu2Config m_config;
    MainMenu2Config m_originalConfig;
    std::filesystem::path m_sourceIniPath;
    std::filesystem::path m_editRoot;
    std::string m_cdrIssue;

    TxfScene m_txfScene;
    std::filesystem::path m_txfOrigPath;
    std::filesystem::path m_txfEditedPath;
    std::vector<wxBitmap> m_iconsGfx;

    int m_selectedScreen = 0; // 0=Hub, 1=kn, 2=ku, 3=la, 4=sk
    int m_selectedIconId = -1;
    int m_toolMode = 0;       // 0=Select, 2=Add
    bool m_isUpdatingUI = false;
    bool m_isDirty = false;
    bool m_isActive = false;

    std::string GetActiveGroupKey() const;
    void BuildUI();
    void LoadTxfAndIcons();
    void LoadIniSections();
    void RefreshIconList();
    void SyncSelectedIconToUI();
    void UpdateIconPreview(int gfxFrame);
    wxString LookupTxfText(int textId) const;
    int FindNextFreeTxfId(int startHint) const;
    void PushConfigToCanvas();
    void UpdateTitleDirtyState();
    void PushConfigCommand(const std::string& desc, const MainMenu2Config& before, const MainMenu2Config& after, int scrBefore, int scrAfter, int selBefore, int selAfter);

    void HandleCanvasAction(float worldX, float worldY, bool isRightClick);

    void OnRoomChanged(wxCommandEvent& e);
    void OnIconListSelected(wxCommandEvent& e);
    void OnAddIcon(wxCommandEvent& e);
    void OnRemoveIcon(wxCommandEvent& e);
    void OnMoveUp(wxCommandEvent& e);
    void OnMoveDown(wxCommandEvent& e);
    void OnDeleteAllIcons(wxCommandEvent& e);
    void OnAddTitleText(wxCommandEvent& e);
    void OnAddDescText(wxCommandEvent& e);
    void OnPropertyChanged();

public:
    std::function<void()> cb_OnExitMinigameEdit = nullptr;
    std::function<void()> cb_OnRebuildPropertyGrid = nullptr;

    MainMenu2Editor(RomCanvas* canvas, ProjectManager* pm, wxStatusBar* statusBar, wxStaticText* title, wxScrolledWindow* toolsPanel);
    ~MainMenu2Editor();

    /// Activates the MainMenu2 tools panel and loads icon/TXF assets.
    void EnterEditMode();
    /// Deactivates the MainMenu2 editor and restores standard ROM preview controls.
    void ExitEditMode();
    bool IsActive() const { return m_isActive; }

    void SetToolMode(int mode);
    int GetToolMode() const { return m_toolMode; }
    /// Switches the active room sub-screen (0=Hub, 1=kn, 2=ku, 3=la, 4=sk).
    void SelectRoom(int screenIndex);
    void SelectIconById(int iconId);

    void AddIcon();
    void DeleteSelectedIcon();
    void MoveSelectedIcon(int delta);
    /// Discards all edits and restores the original MainMenu2 configuration.
    void RevertChanges();
    /// Saves modified MainMenu2 INI sections and TXF texts with user feedback.
    bool Save();
    /// Saves modified MainMenu2 INI sections and TXF texts without confirmation dialogs.
    bool SilentSave();
    bool IsDirty() const { return m_isDirty; }
};

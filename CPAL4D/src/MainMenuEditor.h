#pragma once
#include <wx/wx.h>
#include <wx/scrolwin.h>
#include <wx/graphics.h>
#include <filesystem>
#include <functional>
#include <vector>
#include <string>
#include "MainMenuDecoder.h"
#include "MainMenuEncoder.h"
#include "MainMenuToolsPage.h"
#include "TxfDecoder.h"

class RomCanvas;
class ProjectManager;

/// Interactive editor controller for MainMenu (grid-based icon placement, drag-to-move, and TXF labels).
class MainMenuEditor {
private:
    RomCanvas* m_canvas = nullptr;
    ProjectManager* m_pm = nullptr;
    wxStatusBar* m_statusBar = nullptr;
    wxStaticText* m_editorTitle = nullptr;
    wxScrolledWindow* m_toolsPanel = nullptr;

    P_MiniGameMainMenuPanel* m_ui = nullptr;

    MainMenuConfig m_config;
    MainMenuConfig m_originalConfig;
    std::filesystem::path m_sourceIniPath;
    std::filesystem::path m_destIniPath;
    std::filesystem::path m_editRoot;
    std::string m_cdrIssue;

    TxfScene m_txfScene;
    std::filesystem::path m_txfOrigPath;
    std::filesystem::path m_txfEditedPath;
    std::vector<wxBitmap> m_iconsGfx;

    int m_selectedIconId = -1;
    int m_toolMode = 0; // 0 = Select/Move, 2 = Add Icon
    bool m_isUpdatingUI = false;
    bool m_isDirty = false;
    bool m_isActive = false;

    bool m_isMovingDrag = false;
    MainMenuConfig m_configBeforeDrag;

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
    void PushConfigCommand(const std::string& desc, const MainMenuConfig& before, const MainMenuConfig& after, int selBefore, int selAfter);

    void DrawOverlay(wxGraphicsContext* gc);
    void HandleCanvasAction(float worldX, float worldY, bool isRightClick, bool isDrag);
    void HandleCanvasMouseUp(float worldX, float worldY);

    void OnIconListSelected(wxCommandEvent& e);
    void OnAddIcon(wxCommandEvent& e);
    void OnRemoveIcon(wxCommandEvent& e);
    void OnDeleteAllIcons(wxCommandEvent& e);
    void OnAddText(wxCommandEvent& e);
    void OnPropertyChanged();

public:
    std::function<void()> cb_OnExitMinigameEdit = nullptr;
    std::function<void()> cb_OnRebuildPropertyGrid = nullptr;

    MainMenuEditor(RomCanvas* canvas, ProjectManager* pm, wxStatusBar* statusBar, wxStaticText* title, wxScrolledWindow* toolsPanel);
    ~MainMenuEditor();

    /// Activates the MainMenu tools panel and loads icon/TXF assets.
    void EnterEditMode();
    /// Deactivates the MainMenu editor and restores standard ROM preview controls.
    void ExitEditMode();
    bool IsActive() const { return m_isActive; }

    void SetToolMode(int mode);
    int GetToolMode() const { return m_toolMode; }
    void SelectIconById(int iconId);
    /// Moves the currently selected icon to the specified grid coordinates.
    void MoveSelectedIconToGrid(int gridX, int gridY);

    void AddIconAt(int gridX = 1, int gridY = 1);
    void DeleteSelectedIcon();
    void ToggleGrid();
    void ToggleSnap();
    /// Discards all edits and restores the original MainMenu configuration.
    void RevertChanges();
    /// Saves modified MainMenu INI section and TXF texts with user feedback.
    bool Save();
    /// Saves modified MainMenu INI section and TXF texts without confirmation dialogs.
    bool SilentSave();
    bool IsDirty() const { return m_isDirty; }
};

#pragma once
#include "ExeDrivenMinigameToolsPage.h"
#include <wx/listctrl.h>
#include <wx/statusbr.h>
#include <wx/scrolwin.h>
#include <functional>
#include <string>
#include <map>
#include <vector>

class RomCanvas;
class ProjectManager;

/// Identifies which executable-driven minigame is currently active in ExeMinigameEditor.
enum class ExeGameKind {
    None,
    Galao,
    KeyKill,
    Memorize,
    Checkers,
    Xixit,
    Kapky,
    Pisk,
    Atomica
};

/// Unified INI parameter editor for hardcoded/EXE-driven minigames (medals, high scores, and game-specific keys).
class ExeMinigameEditor {
public:
    /// Undo/redo state snapshot capturing medal thresholds, high scores, and game-specific INI keys.
    struct ExeSnapshot {
        int bronzeMedal = 0;
        int silverMedal = 0;
        int goldMedal = 0;
        bool hasHiScore = false;
        int hiScore = 0;

        std::string galaoScreens;
        int keyKillNumAnims = -1;
        std::string memorizeGfx;
        bool checkersSmallGame = false;
        bool checkersGetMedals = false;

        std::map<std::string, std::string> rawKeys;
    };

private:
    RomCanvas* m_canvas = nullptr;
    ProjectManager* m_projectManager = nullptr;
    wxListCtrl* m_contentBrowser = nullptr;
    wxStatusBar* m_statusBar = nullptr;
    wxStaticText* m_editorTitle = nullptr;
    wxScrolledWindow* m_toolsContainer = nullptr;
    P_ExeMiniGamePanel* m_panel = nullptr;
    wxPanel* m_emptyPage = nullptr;

    bool m_isActive = false;
    bool m_isDirty = false;
    bool m_isUpdatingUI = false;

    ExeGameKind m_gameKind = ExeGameKind::None;
    std::string m_sectionName;
    std::string m_medalKey = "medalsafter";

    ExeSnapshot m_state;

    void BindPanelEvents();
    ExeSnapshot CaptureSnapshot() const { return m_state; }
    void ApplySnapshot(const ExeSnapshot& snap);
    void PushHistory(const std::string& desc, const ExeSnapshot& before, const ExeSnapshot& after);
    void MarkDirty();
    void UpdateTitleDirtyState();

    std::string ResolveMasterIniRelPath() const;
    void DetectActiveGame();
    void LoadFromMasterIni();
    bool SaveToMasterIni();

    void PopulateGalaoContentBrowser();
    void RefreshAllUI();
    void RefreshPropertyGrid();

public:
    ExeMinigameEditor(
        RomCanvas* canvas,
        ProjectManager* pm,
        wxListCtrl* contentBrowser,
        wxStatusBar* statusBar,
        wxStaticText* editorTitle,
        wxScrolledWindow* toolsContainer);
    ~ExeMinigameEditor();

    /// Activates the EXE-driven minigame tools panel and detects the loaded game.
    void EnterEditMode();
    /// Deactivates the editor and restores standard ROM preview controls.
    void ExitEditMode();
    /// Re-detects the active minigame and reloads its INI parameters.
    void ReloadActiveGame();
    bool IsActive() const { return m_isActive; }
    bool IsDirty() const { return m_isDirty; }

    /// Handles Content Browser selection (e.g. previewing Galao screen frames).
    void OnContentBrowserItemSelected(long itemIndex);

    /// Saves modified INI keys to the master INI without confirmation dialogs.
    bool SilentSave();
    /// Saves modified INI keys to the master INI with user feedback.
    bool Save();
    /// Discards all edits and reloads the original INI section.
    void RevertChanges();

    std::function<void()> cb_OnExitMinigameEdit;
    std::function<void()> cb_OnRebuildPropertyGrid;
};

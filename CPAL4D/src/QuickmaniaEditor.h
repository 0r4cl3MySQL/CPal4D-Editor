#pragma once
#include "QuickmaniaToolsPage.h"
#include "QuickmaniaDecoder.h"
#include <wx/listctrl.h>
#include <wx/statusbr.h>
#include <wx/scrolwin.h>
#include <functional>
#include <string>

class RomCanvas;
class ProjectManager;

/// Interactive editor controller for Quickmania (levels, bonus tables, scoring rules, and medals).
class QuickmaniaEditor {
public:
    /// Undo/redo state snapshot capturing the Quickmania config, active level, and medal thresholds.
    struct QuickmaniaSnapshot {
        QuickmaniaConfig cfg;
        int selectedLevel = 1;
        int bronzeMedal = 0;
        int silverMedal = 0;
        int goldMedal = 0;
    };

private:
    RomCanvas* m_canvas = nullptr;
    ProjectManager* m_projectManager = nullptr;
    wxListCtrl* m_contentBrowser = nullptr;
    wxStatusBar* m_statusBar = nullptr;
    wxStaticText* m_editorTitle = nullptr;
    wxScrolledWindow* m_toolsContainer = nullptr;
    P_MiniGameQuickmaniaPanel* m_panel = nullptr;

    bool m_isActive = false;
    bool m_isDirty = false;
    bool m_medalsDirty = false;
    bool m_isUpdatingUI = false;

    std::string m_minigameName = "quickmania";
    int m_activeLayer = 0; // 0=Levels, 1=Bonuses, 2=Points
    int m_bronzeMedal = 0;
    int m_silverMedal = 0;
    int m_goldMedal = 0;

    void BindPanelEvents();
    QuickmaniaSnapshot CaptureSnapshot() const;
    void ApplySnapshot(const QuickmaniaSnapshot& snap);
    void PushHistory(const std::string& desc, const QuickmaniaSnapshot& before, const QuickmaniaSnapshot& after);
    void MarkDirty();
    void UpdateTitleDirtyState();

    std::string ResolveMasterIniRelPath() const;
    void LoadMedalsFromCdromekIni();
    void SaveMedalsToCdromekIni();

    void RefreshAllUI();
    void RefreshLevelDropdown();
    void RefreshLayerNotebookPage();
    void RefreshLevelPageUI();
    void RefreshBonusPageUI();
    void RefreshPointsPageUI();
    void RefreshGlobalPropertyGrid();

public:
    QuickmaniaEditor(
        RomCanvas* canvas,
        ProjectManager* pm,
        wxListCtrl* contentBrowser,
        wxStatusBar* statusBar,
        wxStaticText* editorTitle,
        wxScrolledWindow* toolsContainer);
    ~QuickmaniaEditor();

    /// Activates the Quickmania tools panel.
    void EnterEditMode();
    /// Deactivates the Quickmania editor and restores standard ROM preview controls.
    void ExitEditMode();
    bool IsActive() const { return m_isActive; }
    bool IsDirty() const { return m_isDirty; }

    int GetActiveLevelId() const;
    void SetActiveLevelId(int lvl);

    /// Saves modified Quickmania INI data and medals without confirmation dialogs.
    bool SilentSave();
    /// Saves modified Quickmania INI data and medals with user feedback.
    bool Save();
    /// Discards all edits and reloads the original Quickmania configuration.
    void RevertChanges();

    std::function<void()> cb_OnExitMinigameEdit;
    std::function<void()> cb_OnRebuildPropertyGrid;
};

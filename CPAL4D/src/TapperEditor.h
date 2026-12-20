#pragma once
#include "TapperToolsPage.h"
#include "TapperDecoder.h"
#include <wx/listctrl.h>
#include <wx/statusbr.h>
#include <wx/scrolwin.h>
#include <functional>
#include <vector>
#include <string>

class RomCanvas;
class ProjectManager;

/// Interactive editor controller for Tapper (pub levels, bar tables, NPC wave definitions, and medals).
class TapperEditor {
public:
    /// Undo/redo state snapshot capturing the Tapper config, active level/NPC, and medal thresholds.
    struct TapperSnapshot {
        TapperConfig cfg;
        int selectedLevel = 1;
        int selectedNpc = 1;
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
    P_MiniGameTapperPanel* m_panel = nullptr;

    bool m_isActive = false;
    bool m_isDirty = false;
    bool m_medalsDirty = false;
    bool m_isUpdatingUI = false;

    std::string m_minigameName = "tapper";
    int m_activeLayer = 0; // 0=Levels, 1=NPCs
    int m_selectedNpcId = 1;
    int m_bronzeMedal = 0;
    int m_silverMedal = 0;
    int m_goldMedal = 0;

    std::vector<int> m_npcIds;
    std::vector<std::string> m_availableGfx;

    void BindPanelEvents();
    TapperSnapshot CaptureSnapshot() const;
    void ApplySnapshot(const TapperSnapshot& snap);
    void PushHistory(const std::string& desc, const TapperSnapshot& before, const TapperSnapshot& after);
    void MarkDirty();
    void UpdateTitleDirtyState();

    std::string ResolveMasterIniRelPath() const;
    void LoadMedalsFromCdromekIni();
    void SaveMedalsToCdromekIni();
    void ScanAvailableTapperGfx();

    void RefreshAllUI();
    void RefreshLevelDropdown();
    void RefreshNpcDropdown();
    void RefreshLayerNotebookPage();
    void RefreshLevelPageUI();
    void RefreshNpcPageUI();
    void RefreshGeneralPropertyGrid();

public:
    TapperEditor(
        RomCanvas* canvas,
        ProjectManager* pm,
        wxListCtrl* contentBrowser,
        wxStatusBar* statusBar,
        wxStaticText* editorTitle,
        wxScrolledWindow* toolsContainer);
    ~TapperEditor();

    /// Activates the Tapper tools panel and scans available pub GFX assets.
    void EnterEditMode();
    /// Deactivates the Tapper editor and restores standard ROM preview controls.
    void ExitEditMode();
    bool IsActive() const { return m_isActive; }
    bool IsDirty() const { return m_isDirty; }

    int GetActiveLevelId() const;
    void SetActiveLevelId(int lvl);

    /// Saves modified Tapper INI data and medals without confirmation dialogs.
    bool SilentSave();
    /// Saves modified Tapper INI data and medals with user feedback.
    bool Save();
    /// Discards all edits and reloads the original Tapper configuration.
    void RevertChanges();

    std::function<void()> cb_OnExitMinigameEdit;
    std::function<void()> cb_OnRebuildPropertyGrid;
};

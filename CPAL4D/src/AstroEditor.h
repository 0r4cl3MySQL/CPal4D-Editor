#pragma once
#include "AstroToolsPage.h"
#include "AstroDecoder.h"
#include <wx/listctrl.h>
#include <wx/statusbr.h>
#include <wx/scrolwin.h>
#include <functional>
#include <string>

class RomCanvas;
class ProjectManager;

/// Interactive editor controller for Astro (global gameplay settings, meteor waves, UFO parameters, and medals).
class AstroEditor {
public:
    /// Undo/redo state snapshot capturing the Astro config, active level, and medal thresholds.
    struct AstroSnapshot {
        AstroConfig cfg;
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
    P_MiniGameAstroPanel* m_panel = nullptr;

    bool m_isActive = false;
    bool m_isDirty = false;
    bool m_medalsDirty = false;
    bool m_isUpdatingUI = false;

    std::string m_minigameName = "astro";
    int m_activeLayer = 0; // 0=Global, 1=Meteors/Bonus, 2=UFO
    int m_bronzeMedal = 0;
    int m_silverMedal = 0;
    int m_goldMedal = 0;

    void BindPanelEvents();
    AstroSnapshot CaptureSnapshot() const;
    void ApplySnapshot(const AstroSnapshot& snap);
    void PushHistory(const std::string& desc, const AstroSnapshot& before, const AstroSnapshot& after);
    void MarkDirty();
    void UpdateTitleDirtyState();

    std::string ResolveMasterIniRelPath() const;
    void LoadMedalsFromCdromekIni();
    void SaveMedalsToCdromekIni();

    void RefreshAllUI();
    void RefreshLevelDropdown();
    void RefreshLayerNotebookPage();
    void RefreshGlobalUI();
    void RefreshMeteorUI();
    void RefreshUfoUI();
    void RefreshGeneralGrid();

public:
    AstroEditor(
        RomCanvas* canvas,
        ProjectManager* pm,
        wxListCtrl* contentBrowser,
        wxStatusBar* statusBar,
        wxStaticText* editorTitle,
        wxScrolledWindow* toolsContainer);
    ~AstroEditor();

    /// Activates the Astro tools panel.
    void EnterEditMode();
    /// Deactivates the Astro editor and restores standard ROM preview controls.
    void ExitEditMode();
    bool IsActive() const { return m_isActive; }
    bool IsDirty() const { return m_isDirty; }

    int GetActiveLevelId() const;
    void SetActiveLevelId(int lvl);

    /// Saves modified Astro INI data and medals without showing confirmation dialogs.
    bool SilentSave();
    /// Saves modified Astro INI data and medals with user feedback.
    bool Save();
    /// Discards all edits and reloads the original Astro configuration.
    void RevertChanges();

    std::function<void()> cb_OnExitMinigameEdit;
    std::function<void()> cb_OnRebuildPropertyGrid;
};

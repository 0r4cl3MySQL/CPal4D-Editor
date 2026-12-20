#pragma once
#include "XQuestToolsPage.h"
#include "XQuestDecoder.h"
#include <wx/listctrl.h>
#include <wx/statusbr.h>
#include <wx/scrolwin.h>
#include <functional>
#include <vector>
#include <string>

class RomCanvas;
class ProjectManager;

/// Interactive editor controller for XQuest (levels, global settings, and player/entity/power-up/enemy object definitions).
class XQuestEditor {
public:
    /// Undo/redo state snapshot capturing the XQuest config, active level, and medal thresholds.
    struct XQuestSnapshot {
        XQuestConfig cfg;
        int selectedLevel = 0;
        int bronzeMedal = 0;
        int silverMedal = 0;
        int goldMedal = 0;
    };

private:
    /// Grouped UI control pointers shared across the Player, Entity, PowerUp, and Enemy notebook pages.
    struct ObjPageControls {
        wxSpinCtrlDouble* speed = nullptr;
        wxSpinCtrl* aniSpeed = nullptr;
        wxTextCtrl* gfx = nullptr;
        wxSpinCtrl* shotType = nullptr;
        wxSpinCtrlDouble* shotSpeedKoef = nullptr;
        wxTextCtrl* shotRate = nullptr;
        wxSpinCtrl* shotReturn = nullptr;
        wxSpinCtrl* destruct = nullptr;
        wxTextCtrl* mineRate = nullptr;
        wxSpinCtrl* moveStyle = nullptr;
        wxTextCtrl* moveDirChg = nullptr;
        wxTextCtrl* moveSpeedChg = nullptr;
        wxSpinCtrl* gfxDist = nullptr;
        wxTextCtrl* collision = nullptr;
        wxSpinCtrl* pointCol = nullptr;
        wxSpinCtrl* gfxRnd = nullptr;
        wxSpinCtrl* score = nullptr;
    };

    RomCanvas* m_canvas = nullptr;
    ProjectManager* m_projectManager = nullptr;
    wxListCtrl* m_contentBrowser = nullptr;
    wxStatusBar* m_statusBar = nullptr;
    wxStaticText* m_editorTitle = nullptr;
    wxScrolledWindow* m_toolsContainer = nullptr;
    P_MiniGameXQuestPanel* m_panel = nullptr;

    bool m_isActive = false;
    bool m_isDirty = false;
    bool m_medalsDirty = false;
    bool m_isUpdatingUI = false;

    std::string m_minigameName = "xquest";
    int m_activeLayer = 0; // 0=Level, 1=General, 2=Player, 3=Entities, 4=PowerUps, 5=Enemies
    int m_bronzeMedal = 0;
    int m_silverMedal = 0;
    int m_goldMedal = 0;

    std::vector<int> m_entityIds;
    std::vector<int> m_powerUpIds;
    std::vector<int> m_enemyIds;

    ObjPageControls GetPlayerControls() const;
    ObjPageControls GetEntityControls() const;
    ObjPageControls GetPowerUpControls() const;
    ObjPageControls GetEnemyControls() const;

    wxString GetObjectDisplayName(int objId) const;
    int GetSelectedEntityId() const;
    int GetSelectedPowerUpId() const;
    int GetSelectedEnemyId() const;

    void BindPanelEvents();
    void BindObjectPage(const ObjPageControls& ui, std::function<int()> getObjId);
    void RefreshObjectPage(const ObjPageControls& ui, int objId);

    XQuestSnapshot CaptureSnapshot() const;
    void ApplySnapshot(const XQuestSnapshot& snap);
    void PushHistory(const std::string& desc, const XQuestSnapshot& before, const XQuestSnapshot& after);
    void MarkDirty();
    void UpdateTitleDirtyState();

    std::string ResolveMasterIniRelPath() const;
    void LoadMedalsFromCdromekIni();
    void SaveMedalsToCdromekIni();

    void RefreshAllUI();
    void RefreshLevelDropdown();
    void RefreshObjectDropdowns();
    void RefreshLayerNotebookPage();
    void RefreshLevelPageUI();
    void RefreshGeneralPageUI();
    void RefreshLevelPropertyGrid();

public:
    XQuestEditor(
        RomCanvas* canvas,
        ProjectManager* pm,
        wxListCtrl* contentBrowser,
        wxStatusBar* statusBar,
        wxStaticText* editorTitle,
        wxScrolledWindow* toolsContainer);
    ~XQuestEditor();

    /// Activates the XQuest tools panel.
    void EnterEditMode();
    /// Deactivates the XQuest editor and restores standard ROM preview controls.
    void ExitEditMode();
    bool IsActive() const { return m_isActive; }
    bool IsDirty() const { return m_isDirty; }

    int GetActiveLevelId() const;
    void SetActiveLevelId(int lvl);

    /// Saves modified XQuest INI data and medals without confirmation dialogs.
    bool SilentSave();
    /// Saves modified XQuest INI data and medals with user feedback.
    bool Save();
    /// Discards all edits and reloads the original XQuest configuration.
    void RevertChanges();

    std::function<void()> cb_OnExitMinigameEdit;
    std::function<void()> cb_OnRebuildPropertyGrid;
};

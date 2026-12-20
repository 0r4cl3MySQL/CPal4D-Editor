#pragma once
#include "Puzzle3dToolsPage.h"
#include "Puzzle3dDecoder.h"
#include <wx/statusbr.h>
#include <wx/scrolwin.h>
#include <wx/listctrl.h>
#include <functional>
#include <string>

class RomCanvas;
class ProjectManager;

/// Interactive editor controller for Puzzle3D (3x3x3 isometric slot editing, piece swapping, and camera rotation).
class Puzzle3dEditor {
public:
    /// Undo/redo state snapshot capturing the Puzzle3D config, active screen, and selected slot index.
    struct Puzzle3dSnapshot {
        Puzzle3dConfig cfg;
        std::string selectedScreen;
        int selectedSlot = -1;
    };

private:
    RomCanvas* m_canvas = nullptr;
    ProjectManager* m_projectManager = nullptr;
    wxListCtrl* m_contentBrowser = nullptr;
    wxStatusBar* m_statusBar = nullptr;
    wxStaticText* m_editorTitle = nullptr;
    wxScrolledWindow* m_toolsContainer = nullptr;
    P_MiniGamePuzzle3dPanel* m_panel = nullptr;

    bool m_isActive = false;
    bool m_isDirty = false;
    bool m_isUpdatingUI = false;
    int m_selectedSlot = -1;
    int m_selectedCbPieceId = 0; // Base frame ID (0, 4, 8 ... 104)
    int m_swapFirstSlot = -1;

    void BindPanelEvents();
    Puzzle3dSnapshot CaptureSnapshot() const;
    void ApplySnapshot(const Puzzle3dSnapshot& snap);
    void PushHistory(const std::string& desc, const Puzzle3dSnapshot& before, const Puzzle3dSnapshot& after);
    void MarkDirty();
    void UpdateTitleDirtyState();

    Puzzle3dScreenDef* GetActiveScreen();
    const Puzzle3dScreenDef* GetActiveScreen() const;

    static bool IsCenterPillar(int slot);
    static int FindDuplicateFrameSlot(const Puzzle3dScreenDef& scr, int frameId, int ignoreSlot);
    void ShowCenterPillarLockedPopup() const;
    void ShowDuplicateFramePopup(int frameId, int existingSlot) const;
    bool ValidateBeforeSave() const;

    void RefreshAllUI();
    void RefreshLevelDropdown();
    void RefreshSlotsList();
    void RefreshSelectedSlotFields();
    void RefreshPropertiesGrid();
    void PopulateContentBrowser();
    void SyncRotationDropdown();

    void OnCanvasAction(float worldX, float worldY, bool isRightClick);

public:
    Puzzle3dEditor(
        RomCanvas* canvas,
        ProjectManager* pm,
        wxListCtrl* contentBrowser,
        wxStatusBar* statusBar,
        wxStaticText* editorTitle,
        wxScrolledWindow* toolsContainer);
    ~Puzzle3dEditor();

    /// Activates the Puzzle3D tools panel and binds canvas/browser interactions.
    void EnterEditMode();
    /// Deactivates the Puzzle3D editor and restores standard ROM preview controls.
    void ExitEditMode();
    bool IsActive() const { return m_isActive; }
    bool IsDirty() const { return m_isDirty; }

    /// Sets the active editing tool (0=Select, 1=Brush, 2=Swap, 3=Erase).
    void SetToolMode(int mode);
    /// Rotates the isometric preview camera in 90-degree increments.
    void RotateCamera(int delta);
    void ToggleDebug();
    void ToggleGrid();
    void ToggleRulers();
    void ClearSelectedSlot();
    void FillDefaultSequence();
    void ClearAllSlots();
    /// Selects the base piece frame ID when clicked in the Content Browser.
    void OnContentBrowserItemSelected(long itemIndex);

    /// Saves modified Puzzle3D INI sections without confirmation dialogs.
    bool SilentSave();
    /// Validates and saves modified Puzzle3D INI sections with user feedback.
    bool Save();
    /// Discards all edits and reloads the original Puzzle3D configuration.
    void RevertChanges();

    std::function<void()> cb_OnExitMinigameEdit;
    std::function<void()> cb_OnRebuildPropertyGrid;
};

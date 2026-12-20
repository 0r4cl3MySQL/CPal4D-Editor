#pragma once
#include "OmalToolsPage.h"
#include "OmalDecoder.h"
#include <wx/statusbr.h>
#include <wx/scrolwin.h>
#include <wx/panel.h>
#include <functional>
#include <string>
#include <vector>

class RomCanvas;
class ProjectManager;

/// Interactive editor controller for Omal (coloring book segment painting and palette assignment).
class OmalEditor {
public:
    /// Undo/redo state snapshot capturing the Omal config, active coloring page, and selected segment.
    struct OmalSnapshot {
        OmalConfig cfg;
        int selectedLevel = 0;
        int selectedSegment = -1;
    };

private:
    RomCanvas* m_canvas = nullptr;
    ProjectManager* m_projectManager = nullptr;
    wxStatusBar* m_statusBar = nullptr;
    wxStaticText* m_editorTitle = nullptr;
    wxScrolledWindow* m_toolsContainer = nullptr;
    P_MiniGameOmalPanel* m_panel = nullptr;
    wxPanel* m_colorPreview = nullptr;

    bool m_isActive = false;
    bool m_isDirty = false;
    bool m_isUpdatingUI = false;

    int m_activeColorId = 1; // Palette index 0..13

    void BindPanelEvents();
    OmalSnapshot CaptureSnapshot() const;
    void ApplySnapshot(const OmalSnapshot& snap);
    void PushHistory(const std::string& desc, const OmalSnapshot& before, const OmalSnapshot& after);
    void MarkDirty();
    void UpdateTitleDirtyState();
    void UpdateColorPreview();

    void RefreshAllUI();
    void RefreshLevelDropdown();
    void RefreshSegmentsList();
    void RefreshPropertiesGrid();

    void FillAllWhite();
    void OnCanvasAction(float worldX, float worldY, bool isRightClick, bool isDrag);

    static wxString GetColorName(int id);
    static wxColour GetOmalColor(int id);

public:
    OmalEditor(
        RomCanvas* canvas,
        ProjectManager* pm,
        wxStatusBar* statusBar,
        wxStaticText* editorTitle,
        wxScrolledWindow* toolsContainer);
    ~OmalEditor();

    /// Activates the Omal tools panel and binds canvas segment painting.
    void EnterEditMode();
    /// Deactivates the Omal editor and restores standard ROM preview controls.
    void ExitEditMode();
    bool IsActive() const { return m_isActive; }
    bool IsDirty() const { return m_isDirty; }

    /// Sets the active tool mode (0=Select, 1=Paint, 2=Eyedropper).
    void SetToolMode(int mode);

    /// Saves modified Omal INI sections without confirmation dialogs.
    bool SilentSave();
    /// Saves modified Omal INI sections with user feedback.
    bool Save();
    /// Discards all edits and reloads the original Omal configuration.
    void RevertChanges();

    std::function<void()> cb_OnExitMinigameEdit;
    std::function<void()> cb_OnRebuildPropertyGrid;
};

#pragma once
#include "PexesoToolsPage.h"
#include "PexesoDecoder.h"
#include <wx/statusbr.h>
#include <wx/scrolwin.h>
#include <functional>
#include <string>

class RomCanvas;
class ProjectManager;

/// Interactive editor controller for Pexeso (variant selection, card pair editing, and face/back preview).
class PexesoEditor {
public:
    /// Undo/redo state snapshot capturing the Pexeso config, active variant, and selected pair index.
    struct PexesoSnapshot {
        PexesoConfig cfg;
        std::string selectedVariant;
        int selectedPair = -1;
    };

private:
    RomCanvas* m_canvas = nullptr;
    ProjectManager* m_projectManager = nullptr;
    wxStatusBar* m_statusBar = nullptr;
    wxStaticText* m_editorTitle = nullptr;
    wxScrolledWindow* m_toolsContainer = nullptr;
    P_MiniGamePexesoPanel* m_panel = nullptr;

    bool m_isActive = false;
    bool m_isDirty = false;
    bool m_isUpdatingUI = false;
    int m_selectedPair = -1;

    void BindPanelEvents();
    PexesoSnapshot CaptureSnapshot() const;
    void ApplySnapshot(const PexesoSnapshot& snap);
    void PushHistory(const std::string& desc, const PexesoSnapshot& before, const PexesoSnapshot& after);
    void MarkDirty();
    void UpdateTitleDirtyState();

    PexesoVariant* GetActiveVariant();
    const PexesoVariant* GetActiveVariant() const;

    void RefreshAllUI();
    void RefreshVariantDropdown();
    void RefreshPairsList();
    void RefreshSelectedPairFields();
    void RefreshPropertiesGrid();
    void OnPreviewPaint(wxPaintEvent& evt);
    void OnCanvasAction(float worldX, float worldY, bool isRightClick);

public:
    PexesoEditor(
        RomCanvas* canvas,
        ProjectManager* pm,
        wxStatusBar* statusBar,
        wxStaticText* editorTitle,
        wxScrolledWindow* toolsContainer);
    ~PexesoEditor();

    /// Activates the Pexeso tools panel and binds canvas pair selection.
    void EnterEditMode();
    /// Deactivates the Pexeso editor and restores standard ROM preview controls.
    void ExitEditMode();
    bool IsActive() const { return m_isActive; }
    bool IsDirty() const { return m_isDirty; }

    /// Toggles whether card backs or card faces are rendered on the canvas.
    void SetShowBacks(bool showBacks);
    void SetToolMode(int mode);

    /// Saves modified Pexeso INI sections without confirmation dialogs.
    bool SilentSave();
    /// Saves modified Pexeso INI sections with user feedback.
    bool Save();
    /// Discards all edits and reloads the original Pexeso configuration.
    void RevertChanges();

    std::function<void()> cb_OnExitMinigameEdit;
    std::function<void()> cb_OnRebuildPropertyGrid;
};

#pragma once
#include "KsichtyToolsPage.h"
#include "KsichtyDecoder.h"
#include <wx/statusbr.h>
#include <wx/scrolwin.h>
#include <functional>
#include <string>

class RomCanvas;
class ProjectManager;

/// Interactive editor controller for Ksichty (face part categories, GFX frame ranges, and default variants).
class KsichtyEditor {
public:
    /// Undo/redo state snapshot capturing the Ksichty config, selected category, and active part indices.
    struct KsichtySnapshot {
        KsichtyConfig cfg;
        int selectedCategory = 0;
        int selectedParts[8] = { 0 };
    };

private:
    RomCanvas* m_canvas = nullptr;
    ProjectManager* m_projectManager = nullptr;
    wxStatusBar* m_statusBar = nullptr;
    wxStaticText* m_editorTitle = nullptr;
    wxScrolledWindow* m_toolsContainer = nullptr;
    P_MiniGameKsichtyPanel* m_panel = nullptr;

    bool m_isActive = false;
    bool m_isDirty = false;
    bool m_isUpdatingUI = false;
    int m_selectedCategory = 0; // 0..7

    void BindPanelEvents();
    KsichtySnapshot CaptureSnapshot() const;
    void ApplySnapshot(const KsichtySnapshot& snap);
    void PushHistory(const std::string& desc, const KsichtySnapshot& before, const KsichtySnapshot& after);
    void MarkDirty();
    void UpdateTitleDirtyState();

    void RefreshAllUI();
    void RefreshCategoryFields();
    void RefreshVariantDropdown();
    void RefreshPropertiesGrid();
    void OnPreviewPaint(wxPaintEvent& evt);

public:
    KsichtyEditor(
        RomCanvas* canvas,
        ProjectManager* pm,
        wxStatusBar* statusBar,
        wxStaticText* editorTitle,
        wxScrolledWindow* toolsContainer);
    ~KsichtyEditor();

    /// Activates the Ksichty tools panel.
    void EnterEditMode();
    /// Deactivates the Ksichty editor and restores standard ROM preview controls.
    void ExitEditMode();
    bool IsActive() const { return m_isActive; }
    bool IsDirty() const { return m_isDirty; }

    /// Saves modified Ksichty INI settings without confirmation dialogs.
    bool SilentSave();
    /// Saves modified Ksichty INI settings with user feedback.
    bool Save();
    /// Discards all edits and reloads the original Ksichty configuration.
    void RevertChanges();

    std::function<void()> cb_OnExitMinigameEdit;
    std::function<void()> cb_OnRebuildPropertyGrid;
};

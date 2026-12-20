#pragma once
#include "MathToolsPage.h"
#include "MathDecoder.h"
#include <wx/statusbr.h>
#include <wx/scrolwin.h>
#include <functional>
#include <string>

class RomCanvas;
class ProjectManager;

/// Interactive editor controller for Math exercises (formula validation, answer evaluation, and medal settings).
class MathEditor {
public:
    /// Undo/redo state snapshot capturing the Math config and selected exercise index.
    struct MathSnapshot {
        MathConfig cfg;
        int selectedExercise = 0;
    };

private:
    RomCanvas* m_canvas = nullptr;
    ProjectManager* m_projectManager = nullptr;
    wxStatusBar* m_statusBar = nullptr;
    wxStaticText* m_editorTitle = nullptr;
    wxScrolledWindow* m_toolsContainer = nullptr;
    P_MiniGameMathPanel* m_panel = nullptr;

    bool m_isActive = false;
    bool m_isDirty = false;
    bool m_isUpdatingUI = false;

    void BindPanelEvents();
    MathSnapshot CaptureSnapshot() const;
    void ApplySnapshot(const MathSnapshot& snap);
    void PushHistory(const std::string& desc, const MathSnapshot& before, const MathSnapshot& after);
    void MarkDirty();
    void UpdateTitleDirtyState();

    void RefreshAllUI();
    void RefreshExerciseDropdown();
    void RefreshSelectedExerciseFields();
    void RefreshPropertiesGrid();

    void CommitFormulaFromUI();
    bool ValidateAllExercises(wxString& outError) const;

public:
    /// Parses and evaluates a math expression string (e.g. "3+5"), writing the result or an error message.
    static bool EvaluateFormula(const std::string& expr, int& outResult, wxString& outError);

    MathEditor(
        RomCanvas* canvas,
        ProjectManager* pm,
        wxStatusBar* statusBar,
        wxStaticText* editorTitle,
        wxScrolledWindow* toolsContainer);
    ~MathEditor();

    /// Activates the Math tools panel.
    void EnterEditMode();
    /// Deactivates the Math editor and restores standard ROM preview controls.
    void ExitEditMode();
    bool IsActive() const { return m_isActive; }
    bool IsDirty() const { return m_isDirty; }

    /// Saves modified Math exercises without confirmation dialogs.
    bool SilentSave();
    /// Validates and saves modified Math exercises with user feedback.
    bool Save();
    /// Discards all edits and reloads the original Math configuration.
    void RevertChanges();

    std::function<void()> cb_OnExitMinigameEdit;
    std::function<void()> cb_OnRebuildPropertyGrid;
};

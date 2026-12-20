#pragma once
#include "ZemepisToolsPage.h"
#include "ZemepisDecoder.h"
#include "TxfEncoder.h"
#include <wx/statusbr.h>
#include <wx/scrolwin.h>
#include <functional>
#include <string>
#include <vector>
#include <map>

class RomCanvas;
class ProjectManager;

/// Interactive editor controller for Zemepis (geography map target points, drag-to-reposition, and TXF region labels).
class ZemepisEditor {
public:
    /// Undo/redo state snapshot capturing the Zemepis config, active map section, selected point, and staged TXF edits.
    struct ZemepisSnapshot {
        ZemepisConfig cfg;
        std::string selectedGeoPart;
        int selectedPointKey = -1;
        std::vector<UiEntry> pendingTxf;
        std::map<int, std::string> mapTexts;
        std::vector<TxfEntry> txfEntries;
    };

private:
    RomCanvas* m_canvas = nullptr;
    ProjectManager* m_projectManager = nullptr;
    wxStatusBar* m_statusBar = nullptr;
    wxStaticText* m_editorTitle = nullptr;
    wxScrolledWindow* m_toolsContainer = nullptr;
    P_MiniGameZemepisPanel* m_panel = nullptr;

    std::vector<UiEntry> m_pendingTxfEntries;
    std::vector<int> m_pointKeys;    // Maps LstB_PointsList row -> dataPoints key
    std::vector<int> m_txfChoiceIds; // Maps ChC_MapTextChange index -> TXF ID

    bool m_isActive = false;
    bool m_isDirty = false;
    bool m_isUpdatingUI = false;

    // Point drag state
    bool m_isDraggingPoint = false;
    int m_dragPointKey = -1;
    ZemepisSnapshot m_dragStartSnap;

    void BindPanelEvents();
    ZemepisSnapshot CaptureSnapshot() const;
    void ApplySnapshot(const ZemepisSnapshot& snap);
    void PushHistory(const std::string& desc, const ZemepisSnapshot& before, const ZemepisSnapshot& after);
    void MarkDirty();
    void UpdateTitleDirtyState();

    void RefreshAllUI();
    void RefreshGeoDropdown();
    void RefreshPointsList();
    void RefreshSelectedPointFields();
    void RefreshTxfDropdown();
    void RefreshPropertiesGrid();

    wxString LookupTxfText(int id) const;
    int FindFirstFreeTxfId() const;
    ZemepisGeoPart* GetActiveGeoPart();
    const ZemepisGeoPart* GetActiveGeoPart() const;

    void OnCanvasAction(float worldX, float worldY, bool isRightClick, bool isDrag);
    void OnCanvasMouseUp(float worldX, float worldY);

public:
    ZemepisEditor(
        RomCanvas* canvas,
        ProjectManager* pm,
        wxStatusBar* statusBar,
        wxStaticText* editorTitle,
        wxScrolledWindow* toolsContainer);
    ~ZemepisEditor();

    /// Activates the Zemepis tools panel and binds canvas point editing.
    void EnterEditMode();
    /// Deactivates the Zemepis editor and restores standard ROM preview controls.
    void ExitEditMode();
    bool IsActive() const { return m_isActive; }
    bool IsDirty() const { return m_isDirty; }

    void SetToolMode(int mode);
    void ToggleGrid();
    void ToggleSnap();
    void DeleteSelectedPoint();

    /// Saves modified Zemepis INI sections and pending TXF edits without confirmation dialogs.
    bool SilentSave();
    /// Saves modified Zemepis INI sections and pending TXF edits with user feedback.
    bool Save();
    /// Discards all edits and reloads the original Zemepis configuration.
    void RevertChanges();

    std::function<void()> cb_OnExitMinigameEdit;
    std::function<void()> cb_OnRebuildPropertyGrid;
};

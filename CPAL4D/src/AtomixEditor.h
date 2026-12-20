#pragma once
#include "AtomixToolsPage.h"
#include "AtomixDecoder.h"
#include <wx/listctrl.h>
#include <wx/statusbr.h>
#include <wx/scrolwin.h>
#include <functional>
#include <vector>
#include <string>

class RomCanvas;
class ProjectManager;

/// Interactive editor controller for Atomix (map tiles, atom placement, and 4x9 target molecule solution matrix).
class AtomixEditor {
public:
    /// Undo/redo state snapshot capturing the Atomix config, active level, and medal thresholds.
    struct AtomixSnapshot {
        AtomixConfig cfg;
        int selectedLevel = 1;
        int bronzeMedal = 5;
        int silverMedal = 10;
        int goldMedal = 15;
    };

    /// Metadata for a tile or atom entry displayed in the Content Browser.
    struct BrowserItemMeta {
        int category = 0; // 0 = Tile (Layer 1), 1 = Atom (Layer 2)
        int tileOrAtomType = 1;
        int frameIndex = 0;
        wxString defaultSymbol;
        wxString label;
    };

private:
    RomCanvas* m_canvas = nullptr;
    ProjectManager* m_projectManager = nullptr;
    wxListCtrl* m_contentBrowser = nullptr;
    wxStatusBar* m_statusBar = nullptr;
    wxStaticText* m_editorTitle = nullptr;
    wxScrolledWindow* m_toolsContainer = nullptr;
    P_MiniGameAtomixPanel* m_panel = nullptr;

    wxChoice* m_slotRowChoice = nullptr;
    wxChoice* m_slotColChoice = nullptr;

    bool m_isActive = false;
    bool m_isDirty = false;
    bool m_medalsDirty = false;
    bool m_isUpdatingUI = false;

    std::string m_minigameName = "atomix";
    int m_activeLayer = 0; // 0 = Map (lineXX), 1 = Atoms (molXX), 2 = Molecule bonds (4x9 matrix)
    int m_toolMode = 0;    // 0=Select, 1=Brush, 2=Erase, 3=Fill, 4=Rect, 5=Eyedropper, 6=PlaceAtom, 7=LinkAtoms

    int m_selectedTileVal = 1;      // 1 = Floor, 2 = Wall, 0 = Empty
    int m_selectedAtomIndex = 0;    // Index of the selected atom in lvl.molecules
    int m_linkSourceAtomIndex = -1; // Source atom index when linking bonds
    int m_selectedAtomType = 9;     // molXX_typ (0..22 -> GFX 9..31)
    std::string m_selectedAtomSymbol = "H";

    int m_bronzeMedal = 5;
    int m_silverMedal = 10;
    int m_goldMedal = 15;

    bool m_hasDragSnapshot = false;
    AtomixSnapshot m_dragStartSnapshot;
    std::vector<BrowserItemMeta> m_browserMeta;

    void BindPanelEvents();
    AtomixSnapshot CaptureSnapshot() const;
    void ApplySnapshot(const AtomixSnapshot& snap);
    void PushHistory(const std::string& desc, const AtomixSnapshot& before, const AtomixSnapshot& after);
    void MarkDirty();
    void UpdateTitleDirtyState();

    void LoadMedalsFromCdromekIni();
    void SaveMedalsToCdromekIni();

    void RefreshAllUI();
    void RefreshLevelDropdown();
    void RefreshLayerNotebookPage();
    void RefreshAtomInspectorUI();
    void RefreshSolutionMatrixUI();
    void RefreshFilesAndPropertiesGrid();
    void PopulateContentBrowserForLayer();

    int GetLevelCell(int levelId, int gX, int gY) const;
    void SetLevelCell(int levelId, int gX, int gY, int val);
    void FloodFillLayer(int levelId, int startX, int startY, int replacement);

    int GetSolutionMatrixCell(const AtomixLevel& lvl, int row, int col) const;
    void SetSolutionMatrixCell(AtomixLevel& lvl, int row, int col, int atomIdx);
    wxString LookupTxfText(int textId) const;

public:
    AtomixEditor(
        RomCanvas* canvas,
        ProjectManager* pm,
        wxListCtrl* contentBrowser,
        wxStatusBar* statusBar,
        wxStaticText* editorTitle,
        wxScrolledWindow* toolsContainer);
    ~AtomixEditor();

    /// Activates the Atomix tools panel and binds canvas/browser interactions.
    void EnterEditMode();
    /// Deactivates the Atomix editor and restores standard ROM preview controls.
    void ExitEditMode();
    bool IsActive() const { return m_isActive; }
    bool IsDirty() const { return m_isDirty; }

    int GetActiveLevelId() const;
    void SetActiveLevelId(int lvl);

    /// Sets the active editing tool (0=Select .. 7=LinkAtoms).
    void SetToolMode(int mode);
    void ToggleLinkAtomsTool();
    void ToggleGrid();
    void ToggleSnap();
    void DeleteSelected();

    /// Updates the active tile or atom brush when an item is clicked in the Content Browser.
    void OnContentBrowserItemSelected(long itemIndex);
    /// Processes canvas clicks and drags according to the active layer and tool mode.
    void HandleCanvasAction(int gX, int gY, float worldX, float worldY, bool isRightClick, bool isDrag);
    /// Commits a batched drag operation to the undo history on mouse release.
    void HandleCanvasMouseUp(int gX, int gY, float worldX, float worldY);

    /// Saves modified Atomix INI data and medals without showing confirmation dialogs.
    bool SilentSave();
    /// Saves modified Atomix INI data and medals with user feedback.
    bool Save();
    /// Discards all edits and reloads the original Atomix configuration.
    void RevertChanges();

    std::function<void()> cb_OnExitMinigameEdit;
    std::function<void()> cb_OnRebuildPropertyGrid;
};

#pragma once

#include "IEditorBase.h"
#include "LevCanvas.h"
#include "LevDecoder.h"
#include "LevToolsPage.h"
#include "ProjectManager.h"
#include <wx/statusbr.h>
#include <wx/scrolwin.h>
#include <vector>
#include <map>
#include <functional>

/// Controller for editing Flappy .lev maze files: coordinates LevCanvas, sprite browser, PropertyGrid, medal thresholds in cdromek.ini, and the LEV tools sidebar.
class LevEditor : public IEditorBase {
public:
    /// Full state snapshot used for undo/redo history commands.
    struct LevSnapshot {
        LevScene scene;
        int selectedEntityIdx = -1;
        int bronzeMedal = 0;
        int silverMedal = 0;
        int goldMedal = 0;
    };

private:
    // Non-owning UI and project references managed by the main frame
    LevCanvas* m_canvas = nullptr;
    wxListCtrl* m_contentBrowser = nullptr;
    wxStatusBar* m_statusBar = nullptr;
    ProjectManager* m_projectManager = nullptr;
    wxStaticText* m_editorTitle = nullptr;
    wxScrolledWindow* m_toolsContainer = nullptr;
    P_LevToolsPage* m_toolsPanel = nullptr;

    // Active document & decoded GFX caches
    std::string m_relativePath;
    std::string m_fileName;
    LevScene m_scene;
    std::vector<wxImage> m_wallFrames;
    std::map<std::string, std::vector<wxImage>> m_extraGfxFrames;

    // Dirty flags, UI recursion guard, and pre-stroke undo snapshot
    bool m_isDirty = false;
    bool m_medalsDirty = false;
    bool m_isUpdatingUI = false;
    bool m_hasStrokeSnapshot = false;
    LevSnapshot m_strokeBefore;

    // Active layer (0 = Walls, 1 = Entities), selected tile, and Flappy medal thresholds
    int m_activeLayer = 0;
    int m_selectedTileId = 1;
    int m_bronzeMedal = 0;
    int m_silverMedal = 0;
    int m_goldMedal = 0;

    std::vector<uint8_t> m_entityPaletteIds;

    std::filesystem::path ResolveInternalPath(const std::filesystem::path& editRoot, const std::string& internalPath);
    std::string ResolveMasterIniRelPath() const;
    void LoadMedalsFromCdromekIni();
    void SaveMedalsToCdromekIni();

    void BindPanelEvents();
    void OnCanvasAction(int gX, int gY, bool isRightClick, bool isDrag);
    void OnCanvasMouseUp(int gX, int gY);
    void RebuildContentBrowser();

    // Returns the list of solid 16x16 grid cells occupied by wallId based on its sprite alpha/mask.
    std::vector<wxPoint> GetWallSolidCells(uint8_t wallId) const;

    bool CanPlaceWallAt(const LevScene& scn, int x, int y, uint8_t wallId) const;
    bool CanPlaceEntityAt(const LevScene& scn, int x, int y, uint8_t entId) const;

    void PlaceWallAt(LevScene& scn, int x, int y, uint8_t wallId);
    void EraseWallAt(LevScene& scn, int x, int y);

    LevSnapshot CaptureSnapshot() const;
    void ApplySnapshot(const LevSnapshot& snap);
    void PushHistory(const std::string& desc, const LevSnapshot& before, const LevSnapshot& after);
    void MarkDirty();
    void UpdateTitleDirtyState();
    void SyncTabs();

    void RefreshToolsUI();
    void RefreshEntityUI();
    void RefreshHeaderPropertyGrid();

public:
    /// Initializes the LEV editor controller, mounts the tools panel, and wires canvas callbacks.
    LevEditor(
        LevCanvas* canvas,
        wxListCtrl* browser,
        wxStatusBar* statusBar,
        ProjectManager* pm,
        wxStaticText* editorTitle,
        wxScrolledWindow* toolsContainer);
    ~LevEditor();

    /// Decodes a .lev file along with walls.gfx, back2.gfx, entity sprites, and medal thresholds from cdromek.ini.
    void LoadFile(const std::string& relativePath, const std::filesystem::path& editRoot) override;
    /// Clears the canvas, decoded GFX caches, and content browser.
    void Clear() override;
    /// Populates the PropertyGrid with player start, overlay toggles, background selector, and grid tuning parameters.
    void BuildPropertyGrid(wxPropertyGrid* pg) override;
    /// Applies PropertyGrid tuning changes to LevCanvas.
    void OnPropertyChanged(wxPropertyGridEvent& event) override;
    /// Selects a wall tile or entity type when clicked in the content browser.
    void OnListItemSelected(long itemIndex) override;
    /// Routes shared main-toolbar actions (Edit Mode, Delete Entity, Save) to the LEV editor.
    void OnAction(EditorAction action) override;

    /// Shows or hides the LEV-specific tools panel in the sidebar.
    void ShowTools();
    void HideTools();

    /// Switches the active canvas tool (auto-switching to Layer 1 when Place Entity is chosen).
    void SetToolMode(int mode);
    void ToggleGrid();
    void ToggleSnap();

    bool IsDirty() const { return m_isDirty; }
    /// Encodes the .lev file (and cdromek.ini medals if modified) without confirmation dialogs.
    bool SilentSave();
    /// Saves modified .lev data to Edited/ with user feedback.
    bool Save();
    /// Discards edited .lev changes and reloads the original game file.
    void RevertChanges();
};
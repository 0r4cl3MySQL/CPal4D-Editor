#pragma once

#include "IEditorBase.h"
#include "GfxCanvas.h"
#include "ProjectManager.h"
#include "MainAppUI.h"
#include "GfxToolsPage.h"
#include <vector>
#include <filesystem>
#include <wx/scrolwin.h>
#include <wx/overlay.h>

/// Controller for editing .gfx sprite-sheet files: manages multi-frame browser, layer stack, raster tools sidebar, clipboard, and PNG import/export.
class GfxEditor : public IEditorBase {
private:
    // Non-owning UI and project references managed by the main frame
    GfxCanvas* m_canvas = nullptr;
    wxListCtrl* m_contentBrowser = nullptr;
    wxStatusBar* m_statusBar = nullptr;
    ProjectManager* m_projectManager = nullptr;
    wxStaticText* m_titleLabel = nullptr;
    wxPropertyGrid* m_pg = nullptr;

    wxScrolledWindow* m_toolsContainer = nullptr;
    P_GfxToolsPanel* m_toolsPanel = nullptr;

    // Active document metadata
    std::string m_fileName;
    std::string m_relativePath;
    std::filesystem::path m_editRoot;
    std::filesystem::path m_fullPath;
    uintmax_t m_fileSizeBytes = 0;

    // Decoded frames & UI recursion guards
    std::vector< wxImage > m_frames;
    int m_selectedFrameIdx = 0;
    bool m_isDirty = false;
    bool m_isUpdatingPG = false;
    bool m_isSyncingLayers = false;

    // Internal raster clipboard for copy/paste across layers or frames
    wxImage m_gfxClipboardImage;
    int m_gfxClipboardX = 0;
    int m_gfxClipboardY = 0;

    wxOverlay m_overlay;

    // Active frame's working layer stack & drag-reorder state
    std::vector<GfxLayer> m_layers;
    int m_activeLayerIdx = 0;
    int m_draggedLayerIdx = -1;

    void InitLayersFromCurrentFrame();
    void FlattenLayersToCurrentFrame();
    void SyncLayersUI();

    wxBitmap BuildThumbnailBitmap(const wxImage& img) const;
    void RefreshContentBrowser();
    void UpdateContentBrowserFrame(int index);
    void UpdateTitleDirtyState();

public:
    /// Initializes the GFX editor controller, sidebar tools panel, and canvas callbacks.
    GfxEditor(
        GfxCanvas* canvas,
        wxListCtrl* browser,
        wxStatusBar* statusBar,
        ProjectManager* pm = nullptr,
        wxStaticText* titleLabel = nullptr,
        wxScrolledWindow* toolsContainer = nullptr
    );

    /// Decodes a .gfx file (preferring Edited/), populates the frame browser, and loads frame 0 into the canvas.
    void LoadFile(const std::string& relativePath, const std::filesystem::path& editRoot) override;
    /// Clears the canvas, decoded frames, layer stack, and content browser.
    void Clear() override;
    /// Populates the PropertyGrid with file metadata, frame dimensions, offsets, and viewport toggles.
    void BuildPropertyGrid(wxPropertyGrid* pg) override;
    /// Applies PropertyGrid edits (frame offsets, display toggles) to the canvas.
    void OnPropertyChanged(wxPropertyGridEvent& event) override;
    /// Switches the active frame when a thumbnail is selected in the content browser.
    void OnListItemSelected(long itemIndex) override;
    /// Routes shared main-toolbar actions (Edit Mode, tools, Save) to the GFX editor.
    void OnAction(EditorAction action) override;

    bool IsDirty() const override { return m_isDirty; }
    /// Flattens active layers, encodes the .gfx file to Edited/, and records the modification in the DB.
    bool Save() override;
    /// Saves without showing confirmation dialogs (used for auto-save and pack-and-play).
    bool SilentSave();
    /// Discards edited .gfx changes and reloads the original game asset.
    void RevertChanges();

    /// Switches the active raster tool and syncs sidebar controls and notebook tabs.
    void SetToolMode(int mode);
    void UpdateToolsUI();
    void SyncTabs();

    /// Shows or hides the GFX-specific tools panel in the sidebar.
    void ShowTools();
    void HideTools();

    /// Frame management and PNG import/export operations.
    void ImportPngToSelectedFrame();
    void ExportSelectedFrameToPng();
    void ExportAllFramesToPng();
    void DeleteSelectedFrame();
    void SetSelectedFrame(int index);

    /// Layer stack operations for the active frame.
    void AddLayer();
    void DeleteLayer();
    void DuplicateLayer();
    void MergeSelectedLayers();

    /// Appends a new blank frame to the sprite sheet.
    void AddNewCanvasFrame();
    /// Aligns the active layer within the frame bounds (left/center/right/top/middle/bottom).
    void AlignActiveLayer(int alignType);

    /// Clears any active Marquee or Magic Wand selection on the canvas.
    void ClearSelection() { if (m_canvas) m_canvas->ClearSelection(); }
};
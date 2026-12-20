#pragma once

#include "IEditorBase.h"
#include "VideoCanvas.h"
#include "VideoToolsPage.h"
#include "ProjectManager.h"
#include <wx/statusbr.h>
#include <wx/scrolwin.h>
#include <wx/listctrl.h>
#include <filesystem>
#include <map>
#include <string>
#include <vector>

/// Controller for the NLE video editor: coordinates VideoCanvas, PropertyGrid, Media Pool browser, sidebar tools, and FFmpeg export.
class VideoEditor : public wxEvtHandler, public IEditorBase {
public:
    /// Initializes the video editor controller, mounts the tools sidebar, and binds Media Pool hover-scrub/drag handlers.
    VideoEditor(VideoCanvas* canvas, ProjectManager* pm, wxStatusBar* statusBar,
        wxStaticText* title, wxScrolledWindow* toolsContainer = nullptr, wxListCtrl* contentBrowser = nullptr);
    ~VideoEditor();

    /// Loads a video file into VideoCanvas, restores any saved timeline state from SQLite, and populates the Media Pool.
    void LoadFile(const std::string& relativePath, const std::filesystem::path& editRoot) override;
    /// Hides tools and clears the canvas, Media Pool, and scrub thumbnail cache.
    void Clear() override;
    /// Populates the PropertyGrid with container/stream metadata, timeline stats, and selected clip details.
    void BuildPropertyGrid(wxPropertyGrid* pg) override;
    void OnPropertyChanged(wxPropertyGridEvent& event) override {}
    void OnPropertySelected(wxPropertyGridEvent& event) override {}
    void OnListItemSelected(long itemIndex) override {}
    /// Routes shared main-toolbar actions (transport, Edit Mode, Delete, Save) to VideoCanvas.
    void OnAction(EditorAction action) override;

    bool IsDirty() const override { return m_isDirty; }
    bool Save() override;
    bool SilentSave();
    /// Discards saved timeline edits and rendered Edited/ video, then reloads the original file.
    void RevertChanges();

    /// Renders and exports the timeline to an external AVI or MP4 file chosen by the user.
    void ExportVideoOutside();
    /// Prompts for an external video file and inserts it onto the selected track.
    void ImportReplacementVideo();
    /// Opens a picker dialog to add an FX track or insert an effect clip at the playhead.
    void PromptAddEffect();

    void ShowTools();
    void HideTools();
    void UpdateToolsUI();

private:
    VideoCanvas* m_canvas = nullptr;
    ProjectManager* m_projectManager = nullptr;
    wxStatusBar* m_statusBar = nullptr;
    wxStaticText* m_editorTitle = nullptr;
    wxScrolledWindow* m_toolsContainer = nullptr;
    wxPropertyGrid* m_pg = nullptr;
    wxListCtrl* m_contentBrowser = nullptr;
    P_VideoToolsPanel* m_toolsPanel = nullptr;

    std::string m_relativePath;
    std::filesystem::path m_editRoot;
    std::vector<std::filesystem::path> m_mediaPoolPaths;

    // Hover-scrub thumbnail strip cache for the Media Pool browser
    std::map<long, std::vector<wxBitmap>> m_scrubCache;
    long m_hoveredPoolIdx = -1;
    int m_hoveredPoolFrame = -1;

    bool m_isDirty = false;
    bool m_isUpdatingUI = false;
    bool m_isActive = false;

    void BindToolsPanelEvents();
    void RefreshTrackList();
    void PopulateMediaPool();
    void UpdateTitleDirtyState();
    void SyncTabs();
    void PushHistoryCommand(const VideoTimelineState& oldState, const VideoTimelineState& newState, const std::string& desc);

    bool RenderTimelineToFile(const std::filesystem::path& outPath, int codecChoice, int resChoice, int fpsChoice, int qualityPct, bool showProgress);
};
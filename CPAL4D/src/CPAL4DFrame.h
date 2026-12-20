#pragma once

#include <wx/wx.h>
#include <wx/config.h>
#include <wx/listctrl.h>
#include <wx/scrolwin.h>
#include <wx/treectrl.h>
#include <wx/timer.h>
#include <filesystem>
#include <functional>
#include <set>
#include <map>
#include <string>
#include <vector>

// Core application headers
#include "MainAppUI.h"
#include "ProjectManager.h"
#include "AppDialogs.h"
#include "IEditorBase.h"

// Format-specific canvases
#include "AudioCanvas.h"
#include "RomCanvas.h"
#include "SprCanvas.h"
#include "AniCanvas.h"
#include "GfxCanvas.h"
#include "FltCanvas.h"
#include "CbxCanvas.h"
#include "PthCanvas.h"
#include "AnsCanvas.h"
#include "LayCanvas.h"
#include "PaCanvas.h"
#include "TlkCanvas.h"
#include "TxfCanvas.h"
#include "GidCanvas.h"
#include "FtiCanvas.h"
#include "PidCanvas.h"
#include "DefCanvas.h"
#include "MnuCanvas.h"
#include "ItmCanvas.h"
#include "CinCanvas.h"
#include "DskCanvas.h"
#include "CrsCanvas.h"
#include "IniCanvas.h"
#include "LevCanvas.h"
#include "HEditor.h"
#include "VideoCanvas.h"

#include "RawCanvas.h"
#include "RawAnalyzers.h"

#include "Help.h"
#include "DG_AboutDialog.h"
#include "DG_CuriositesDialog.h"
#include "Curiosites.h"

/// Main application window hosting the project tree, format editors, PropertyGrid, history panel, and archive packing tools.
class CPal4DFrame : public MainFrame {
private:
    // Lazily instantiated editor controllers keyed by notebook page index
    std::map<int, IEditorBase*> m_editors;
    IEditorBase* m_activeEditor = nullptr;

    ProjectManager m_projectManager;

    std::string m_currentNodeText;
    std::string m_currentRelativePath;

    // Format-specific viewport canvases
    AudioCanvas* m_soundCanvas = nullptr;
    RomCanvas* m_romCanvas = nullptr;
    SprCanvas* m_sprCanvas = nullptr;
    AniCanvas* m_aniCanvas = nullptr;
    GfxCanvas* m_gfxCanvas = nullptr;
    FltCanvas* m_fltCanvas = nullptr;
    CbxCanvas* m_cbxCanvas = nullptr;
    PthCanvas* m_pthCanvas = nullptr;
    AnsCanvas* m_ansCanvas = nullptr;
    LayCanvas* m_layCanvas = nullptr;
    PaCanvas* m_paCanvas = nullptr;
    TlkCanvas* m_tlkCanvas = nullptr;
    TxfCanvas* m_txfCanvas = nullptr;
    GidCanvas* m_gidCanvas = nullptr;
    FtiCanvas* m_ftiCanvas = nullptr;
    PidCanvas* m_pidCanvas = nullptr;
    DefCanvas* m_defCanvas = nullptr;
    MnuCanvas* m_mnuCanvas = nullptr;
    ItmCanvas* m_itmCanvas = nullptr;
    CinCanvas* m_cinCanvas = nullptr;
    DskCanvas* m_dskCanvas = nullptr;
    CrsCanvas* m_crsCanvas = nullptr;
    IniCanvas* m_iniCanvas = nullptr;
    LevCanvas* m_levCanvas = nullptr;
    HCanvas* m_hCanvas = nullptr;
    VideoCanvas* m_videoCanvas = nullptr;
    RawCanvas* m_rawCanvas = nullptr;

    // Editor-specific sidebar containers
    wxScrolledWindow* m_sidebarContainer = nullptr;
    wxPanel* m_polySidebar = nullptr;
    wxBoxSizer* m_polySidebarSizer = nullptr;
    wxPanel* m_pathSidebar = nullptr;
    wxBoxSizer* m_pathSidebarSizer = nullptr;
    wxPanel* m_sprSidebar = nullptr;
    wxBoxSizer* m_sprSidebarSizer = nullptr;

    // Raw binary inspector state
    int m_rawReturnPage = 0;
    wxString m_rawReturnTitle;
    int m_rawPgLoadedCount = 0;
    std::map<std::string, wxPGProperty*> m_rawPgCategories;
    void OpenRawView();
    void CloseRawView();
    void BuildRawPropertyGrid();
    void AppendRawPropertyGridChunk(int targetCount);

    // Help, About, and Curiosities dialogs
    HelpDialog* m_helpDialog = nullptr;
    CuriositesDialog* m_curiositesDialog = nullptr;
    std::string GetCurrentHelpTopicId() const;
    void OpenContextHelp();
    void OpenAboutDialog();
    void OpenCuriositiesDialog();

    // Sequential voiceover playback queue for TLK dialogue chains
    std::vector<std::string> m_audioQueue;
    wxTimer m_audioQueueTimer;
    void PlayNextAudioInQueue();
    void OnAudioQueueTimer(wxTimerEvent& event);

    // Global undo/redo history panel state
    wxString m_historyFilter = _("Všechny moduly");
    std::vector<int> m_historyRowToGlobalMap;
    void SetupHistoryTab();
    void RefreshHistoryList();
    void OnHistoryDoubleClicked(wxListEvent& event);
    void OnHistoryFilterSelected(wxCommandEvent& event);

    // Editor initialization and playback-locked toolbar sync
    void InitEditors();
    IEditorBase* GetOrCreateEditor(int pageIndex);
    void UpdateAudioUI();
    void UpdatePaUI();
    void UpdateAniUI();

    // Theme & SVG icon caching
    wxColour m_cachedIconColor;
    std::map<wxString, wxBitmapBundle> m_svgCache;
    std::set<wxToolBar*> m_themedToolbars;
    void OnOpenSettings();
    void ApplyTheme();
    void ApplyThemeToToolbar(wxToolBar* tb);

    // Project tree and file routing
    void UpdateWelcomePropertyGrid();
    void ProcessExtraction(const std::string& resFileName, const std::string& exportFolderName);
    std::string GetFullPathFromTreeItem(wxTreeItemId itemId);
    wxTreeItemId FindTreeItemByPath(wxTreeItemId parent, const std::string& targetPath);
    void BuildTreeRecursively(wxTreeItemId parentNode, const std::filesystem::path& folderPath);
    void RefreshProjectTree();
    int GetEditorPageIndex(const std::string& fileName, wxString& outTitleName);

    // UI & global shortcut event handlers
    void OnWelcomeLinkClick(wxTextUrlEvent& event);
    void OnOpenHistory(wxCommandEvent& event);
    void OnTreeItemSelected(wxTreeEvent& event);
    void OnTreeItemChanging(wxTreeEvent& event);
    void OnListItemSelected(wxListEvent& event);
    void OnOpenProject(wxCommandEvent& event);
    void OnNewProject(wxCommandEvent& event);
    void OnGlobalKeyDown(wxKeyEvent& event);

    // .res archive unpacking, repacking, export, and game launch
    void OnUnpackGameRes(wxCommandEvent& event);
    void OnUnpackSoundRes(wxCommandEvent& event);
    void OnPackGameRes(wxCommandEvent& event);
    void OnPackSoundRes(wxCommandEvent& event);
    void OnExportSelectedFile(wxCommandEvent& event);
    void OnUnpackPatchRes(wxCommandEvent& event);
    void OnPackPatchRes(wxCommandEvent& event);
    void OnPackAndCopy(wxCommandEvent& event);
    void OnPackAndPlay(wxCommandEvent& event);
    bool PerformPackAndCopy();
    void OnPlayGame(wxCommandEvent& event);

    // Recent projects & welcome screen
    void AddRecentProject(const std::string& dbPath);
    std::vector<std::string> GetRecentProjects() const;
    void LoadProjectFromPath(const std::string& dbPath);
    void BuildWelcomeScreen();
    void SetWelcomeMode(bool isWelcome);

    // Directory browser view (shown when a folder node is selected in the project tree)
    struct FolderEntry {
        wxTreeItemId item;
        wxString name;
        wxString typeLabel;
        wxString sizeLabel;
        bool isDir = false;
    };

    int m_folderPageIdx = -1;
    wxPanel* m_folderPanel = nullptr;
    wxStaticText* m_folderBreadcrumb = nullptr;
    wxStaticText* m_folderTitle = nullptr;
    wxStaticText* m_folderInfo = nullptr;
    wxButton* m_btnFolderUp = nullptr;
    wxButton* m_btnFolderExplorer = nullptr;
    wxSearchCtrl* m_folderFilter = nullptr;
    wxListCtrl* m_folderItemsList = nullptr;

    wxTreeItemId m_currentFolderItem;
    std::filesystem::path m_currentFolderPath;
    std::vector<FolderEntry> m_folderEntries;
    std::vector<wxTreeItemId> m_folderVisibleIds;

    void BuildFolderView();
    void ShowFolderView(wxTreeItemId folderItem, const std::filesystem::path& folderPath);
    void RefreshFolderList();
    void SetContentBrowserVisible(bool show);

    // WebScore patch detection & installation
    bool IsWebScorePatchInstalled() const;
    void OnInstallWebScorePatch(wxCommandEvent& event);

public:
    /// Constructs the main frame, initializes canvases/toolbars, and reports startup progress via onProgress.
    CPal4DFrame(wxWindow* parent = nullptr, std::function<void(int, const wxString&)> onProgress = nullptr);
    ~CPal4DFrame();

    /// Shows or hides the editor-specific Tools tab in the right-hand notebook.
    void ShowToolsTab(bool show);
    /// Automatically reopens the last active project if enabled in settings.
    void AutoLoadLastProject();
};
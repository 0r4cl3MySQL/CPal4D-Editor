#pragma once

#include "IEditorBase.h"
#include "RomCanvas.h"
#include "ProjectManager.h"
#include "RomToolsPage.h"
#include "PidDecoder.h"
#include "ExeMinigameEditor.h"
#include "MiniGameAssembly0Editor.h"
#include "MiniGameAssembly1Editor.h"
#include "MiniGameAssembly2Editor.h"
#include "MiniGameAssembly3Editor.h"
#include "AtomixEditor.h"
#include "LocoEditor.h"
#include "UghEditor.h"
#include "BoulderEditor.h"
#include "ArkEditor.h"
#include "QuixyEditor.h"
#include "AstroEditor.h"
#include "XQuestEditor.h"
#include "TapperEditor.h"
#include "QuickmaniaEditor.h"
#include "MathEditor.h"
#include "PoemsEditor.h"
#include "ZemepisEditor.h"
#include "OmalEditor.h"
#include "KsichtyEditor.h"
#include "PexesoEditor.h"
#include "PuzzleEditor.h"
#include "Puzzle2Editor.h"
#include "Puzzle3dEditor.h"
#include "KrizovkaEditor.h"
#include "EnglishEditor.h"
#include "MainMenuEditor.h"
#include "MainMenu2Editor.h"
#include "GratulaceEditor.h"
#include <wx/statusbr.h>
#include <wx/toolbar.h>
#include <wx/scrolwin.h>
#include <wx/listctrl.h>
#include <map>

/// Top-level room & minigame controller: coordinates RomCanvas, PropertyGrid, layer sidebars,
/// and lazily instantiated sub-editors for every supported CPal2D minigame.
class RomEditor : public wxEvtHandler, public IEditorBase {
private:
    // Non-owning UI and project references managed by the main frame
    RomCanvas* m_canvas;
    ProjectManager* m_projectManager;
    wxListCtrl* m_contentBrowser;
    wxStatusBar* m_statusBar;
    wxStaticText* m_editorTitle;
    wxPropertyGrid* m_pg = nullptr;

    // Layer visibility sidebars (CBX polygons, PTH paths, SPR sprites)
    wxPanel* m_polySidebar;
    wxBoxSizer* m_polySidebarSizer;
    wxPanel* m_pathSidebar;
    wxBoxSizer* m_pathSidebarSizer;
    wxPanel* m_sprSidebar;
    wxBoxSizer* m_sprSidebarSizer;

    // Sidebar tools container & ROM tools panel
    wxScrolledWindow* m_toolsContainer = nullptr;
    P_RomToolsPanel* m_toolsPanel = nullptr;

    // Active document state & UI recursion guards
    bool m_isDirty = false;
    bool m_isUpdatingPG = false;
    bool m_isUpdatingUI = false;

    std::string m_fileName;
    std::string m_relativePath;
    std::vector<wxImage> m_currentFrames;
    std::vector<std::string> m_currentFrameNames;

    std::map<wxString, bool> m_pgExpansionStates;
    std::map<int, std::string> m_sprCustomNames;
    std::map<int, PidEntry> m_pidMap;

    std::filesystem::path ResolveInternalPath(const std::filesystem::path& editRoot, const std::string& internalPath);

    void OnPolyCheckboxToggled(wxCommandEvent& event);
    void OnPathCheckboxToggled(wxCommandEvent& event);
    void OnSprCheckboxToggled(wxCommandEvent& event);

    void PopulateDropdowns();
    void UpdateTitleDirtyState();
    void RestoreContentBrowserSprites();

    // Lazy sub-editor factories
    ExeMinigameEditor* GetOrCreateExeMinigameEditor();
    MiniGameAssembly0Editor* GetOrCreateMga0Editor();
    MiniGameAssembly1Editor* GetOrCreateMga1Editor();
    MiniGameAssembly2Editor* GetOrCreateMga2Editor();
    MiniGameAssembly3Editor* GetOrCreateMga3Editor();
    AtomixEditor* GetOrCreateAtomixEditor();
    LocoEditor* GetOrCreateLocoEditor();
    UghEditor* GetOrCreateUghEditor();
    BoulderEditor* GetOrCreateBoulderEditor();
    ArkEditor* GetOrCreateArkEditor();
    QuixyEditor* GetOrCreateQuixyEditor();
    AstroEditor* GetOrCreateAstroEditor();
    XQuestEditor* GetOrCreateXQuestEditor();
    TapperEditor* GetOrCreateTapperEditor();
    QuickmaniaEditor* GetOrCreateQuickmaniaEditor();
    MainMenuEditor* GetOrCreateMainMenuEditor();
    MainMenu2Editor* GetOrCreateMainMenu2Editor();
    GratulaceEditor* GetOrCreateGratulaceEditor();

    // Lazily allocated minigame sub-editors (owned by RomEditor)
    ExeMinigameEditor* m_exeMinigameEditor = nullptr;
    MiniGameAssembly0Editor* m_mga0Editor = nullptr;
    MiniGameAssembly1Editor* m_mga1Editor = nullptr;
    MiniGameAssembly2Editor* m_mga2Editor = nullptr;
    MiniGameAssembly3Editor* m_mga3Editor = nullptr;
    AtomixEditor* m_atomixEditor = nullptr;
    LocoEditor* m_locoEditor = nullptr;
    UghEditor* m_ughEditor = nullptr;
    BoulderEditor* m_boulderEditor = nullptr;
    ArkEditor* m_arkEditor = nullptr;
    QuixyEditor* m_quixyEditor = nullptr;
    AstroEditor* m_astroEditor = nullptr;
    XQuestEditor* m_xquestEditor = nullptr;
    TapperEditor* m_tapperEditor = nullptr;
    QuickmaniaEditor* m_quickmaniaEditor = nullptr;
    MathEditor* m_mathEditor = nullptr;
    PoemsEditor* m_poemsEditor = nullptr;
    ZemepisEditor* m_zemepisEditor = nullptr;
    OmalEditor* m_omalEditor = nullptr;
    KsichtyEditor* m_ksichtyEditor = nullptr;
    PexesoEditor* m_pexesoEditor = nullptr;
    PuzzleEditor* m_puzzleEditor = nullptr;
    Puzzle2Editor* m_puzzle2Editor = nullptr;
    Puzzle3dEditor* m_puzzle3dEditor = nullptr;
    KrizovkaEditor* m_krizovkaEditor = nullptr;
    EnglishEditor* m_englishEditor = nullptr;
    MainMenuEditor* m_mainMenuEditor = nullptr;
    MainMenu2Editor* m_mainMenu2Editor = nullptr;
    GratulaceEditor* m_gratulaceEditor = nullptr;

public:
    /// Initializes the ROM editor controller, mounts the ROM tools panel, and binds sidebar/canvas events.
    RomEditor(RomCanvas* canvas, ProjectManager* pm, wxListCtrl* browser, wxStatusBar* statusBar, wxStaticText* title,
        wxPanel* polySb, wxBoxSizer* polySz, wxPanel* pathSb, wxBoxSizer* pathSz, wxPanel* sprSb, wxBoxSizer* sprSz,
        wxScrolledWindow* toolsContainer = nullptr);

    ~RomEditor();

    /// Loads a .rom file into RomCanvas, populates the sprite content browser, and refreshes sidebars and tools.
    void LoadFile(const std::string& relativePath, const std::filesystem::path& editRoot) override;
    /// Exits any active minigame sub-editor and clears the canvas, sidebars, and content browser.
    void Clear() override;
    /// Populates the PropertyGrid with room metadata, layer toggles, and active minigame inspector properties.
    void BuildPropertyGrid(wxPropertyGrid* pg) override;
    /// Applies PropertyGrid edits to RomCanvas or the active minigame sub-editor.
    void OnPropertyChanged(wxPropertyGridEvent& event) override;
    /// Highlights the selected object in RomCanvas when clicked in the PropertyGrid.
    void OnPropertySelected(wxPropertyGridEvent& event) override;
    /// Routes content browser thumbnail clicks to the active minigame sub-editor or sprite preview.
    void OnListItemSelected(long itemIndex) override;
    /// Routes shared main-toolbar actions to the ROM editor or whichever minigame sub-editor is active.
    void OnAction(EditorAction action) override;

    /// Returns true if the .rom file, custom sprite names, or any active minigame sub-editor has unsaved changes.
    bool IsDirty() const {
        return m_isDirty || HasUnsavedSprChanges() ||
            (m_exeMinigameEditor && m_exeMinigameEditor->IsDirty()) ||
            (m_mga0Editor && m_mga0Editor->IsDirty()) ||
            (m_mga1Editor && m_mga1Editor->IsDirty()) ||
            (m_mga2Editor && m_mga2Editor->IsDirty()) ||
            (m_mga3Editor && m_mga3Editor->IsDirty()) ||
            (m_atomixEditor && m_atomixEditor->IsDirty()) ||
            (m_locoEditor && m_locoEditor->IsDirty()) ||
            (m_ughEditor && m_ughEditor->IsDirty()) ||
            (m_boulderEditor && m_boulderEditor->IsDirty() ||
                (m_arkEditor && m_arkEditor->IsDirty()) ||
                (m_quixyEditor && m_quixyEditor->IsDirty()) ||
                (m_astroEditor && m_astroEditor->IsDirty()) ||
                (m_xquestEditor && m_xquestEditor->IsDirty()) ||
                (m_tapperEditor && m_tapperEditor->IsDirty()) ||
                (m_quickmaniaEditor && m_quickmaniaEditor->IsDirty()) ||
                (m_mathEditor && m_mathEditor->IsDirty()) ||
                (m_poemsEditor && m_poemsEditor->IsDirty()) ||
                (m_zemepisEditor && m_zemepisEditor->IsDirty()) ||
                (m_omalEditor && m_omalEditor->IsDirty()) ||
                (m_ksichtyEditor && m_ksichtyEditor->IsDirty()) ||
                (m_pexesoEditor && m_pexesoEditor->IsDirty()) ||
                (m_puzzleEditor && m_puzzleEditor->IsDirty()) ||
                (m_puzzle2Editor && m_puzzle2Editor->IsDirty()) ||
                (m_puzzle3dEditor && m_puzzle3dEditor->IsDirty()) ||
                (m_krizovkaEditor && m_krizovkaEditor->IsDirty()) ||
                (m_englishEditor && m_englishEditor->IsDirty()) ||
                (m_mainMenuEditor && m_mainMenuEditor->IsDirty()) ||
                (m_mainMenu2Editor && m_mainMenu2Editor->IsDirty()) ||
                (m_gratulaceEditor && m_gratulaceEditor->IsDirty()));
    }

    /// Saves modified .rom data (and delegates to any dirty minigame sub-editors).
    bool Save() override;
    /// Saves without showing confirmation dialogs (used for auto-save and pack-and-play).
    bool SilentSave();
    /// Discards edited .rom changes and reloads the original game file.
    void RevertChanges();

    /// Toggles simulated LAY parallax camera testing when Edit Mode is active.
    void ToggleCameraTest() {
        if (m_canvas && m_canvas->IsEditMode()) {
            m_canvas->SetCameraTestEnabled(!m_canvas->IsCameraTestEnabled());
            UpdateToolsUI();
            if (m_pg) BuildPropertyGrid(m_pg);
        }
    }

    /// Shows, hides, or synchronizes the ROM tools panel and sidebar notebook tab.
    void ShowTools();
    void HideTools();
    void UpdateToolsUI();
    void SyncTabs();

    bool HasUnsavedSprChanges() const { return !m_sprCustomNames.empty(); }
    /// Persists custom sprite names edited in the ROM inspector to the project DB.
    void SaveSprChanges(const std::string& sprFile);

    // -------------------------------------------------------------------------
    // Minigame Sub-Editor Accessors & Toolbar Toggle Callbacks
    // -------------------------------------------------------------------------

    std::function<void(bool)> cb_OnToggleExeMinigameToolbar;
    ExeMinigameEditor* GetExeMinigameEditor() const { return m_exeMinigameEditor; }
    bool IsExeMinigameEditActive() const { return m_exeMinigameEditor && m_exeMinigameEditor->IsActive(); }

    // Assembly 0 Editor
    std::function<void(bool)> cb_OnToggleMga0Toolbar;
    MiniGameAssembly0Editor* GetMga0Editor() const { return m_mga0Editor; }
    bool IsMga0EditActive() const { return m_mga0Editor && m_mga0Editor->IsActive(); }

    // Assembly 1 Editor
    std::function<void(bool)> cb_OnToggleMga1Toolbar;
    MiniGameAssembly1Editor* GetMga1Editor() const { return m_mga1Editor; }
    bool IsMga1EditActive() const { return m_mga1Editor && m_mga1Editor->IsActive(); }

    // Assembly 2 Editor
    std::function<void(bool)> cb_OnToggleMga2Toolbar;
    MiniGameAssembly2Editor* GetMga2Editor() const { return m_mga2Editor; }
    bool IsMga2EditActive() const { return m_mga2Editor && m_mga2Editor->IsActive(); }

    // Assembly 3 Editor
    std::function<void(bool)> cb_OnToggleMga3Toolbar;
    MiniGameAssembly3Editor* GetMga3Editor() const { return m_mga3Editor; }
    bool IsMga3EditActive() const { return m_mga3Editor && m_mga3Editor->IsActive(); }

    // Atomix Editor
    std::function<void(bool)> cb_OnToggleAtomixToolbar;
    AtomixEditor* GetAtomixEditor() const { return m_atomixEditor; }
    bool IsAtomixEditActive() const { return m_atomixEditor && m_atomixEditor->IsActive(); }

    // Loco Editor
    std::function<void(bool)> cb_OnToggleLocoToolbar;
    LocoEditor* GetLocoEditor() const { return m_locoEditor; }
    bool IsLocoEditActive() const { return m_locoEditor && m_locoEditor->IsActive(); }
    
    // UGH Editor
    std::function<void(bool)> cb_OnToggleUghToolbar;
    UghEditor* GetUghEditor() const { return m_ughEditor; }
    bool IsUghEditActive() const { return m_ughEditor && m_ughEditor->IsActive(); }

    // Boulder Editor
    std::function<void(bool)> cb_OnToggleBoulderToolbar;
    BoulderEditor* GetBoulderEditor() const { return m_boulderEditor; }
    bool IsBoulderEditActive() const { return m_boulderEditor && m_boulderEditor->IsActive(); }

    // Ark Editor
    std::function<void(bool)> cb_OnToggleArkToolbar;
    ArkEditor* GetArkEditor() const { return m_arkEditor; }
    bool IsArkEditActive() const { return m_arkEditor && m_arkEditor->IsActive(); }

    // Quixy Editor
    std::function<void(bool)> cb_OnToggleQuixyToolbar;
    QuixyEditor* GetQuixyEditor() const { return m_quixyEditor; }
    bool IsQuixyEditActive() const { return m_quixyEditor && m_quixyEditor->IsActive(); }

    // Astro Editor
    std::function<void(bool)> cb_OnToggleAstroToolbar;
    AstroEditor* GetAstroEditor() const { return m_astroEditor; }
    bool IsAstroEditActive() const { return m_astroEditor && m_astroEditor->IsActive(); }

    // xQuest Editor
    std::function<void(bool)> cb_OnToggleXQuestToolbar;
    XQuestEditor* GetXQuestEditor() const { return m_xquestEditor; }
    bool IsXQuestEditActive() const { return m_xquestEditor && m_xquestEditor->IsActive(); }
    
    // Tapper Editor
    std::function<void(bool)> cb_OnToggleTapperToolbar;
    TapperEditor* GetTapperEditor() const { return m_tapperEditor; }
    bool IsTapperEditActive() const { return m_tapperEditor && m_tapperEditor->IsActive(); }

    /// Callback invoked from Flappy inspector to jump directly to a .lev file in LevEditor.
    std::function<void(const std::string& levFileName)> cb_RequestOpenLev;

    // Quickmania Editor
    std::function<void(bool)> cb_OnToggleQuickmaniaToolbar;
    QuickmaniaEditor* GetQuickmaniaEditor() const { return m_quickmaniaEditor; }
    bool IsQuickmaniaEditActive() const { return m_quickmaniaEditor && m_quickmaniaEditor->IsActive(); }

    // Math Editor
    MathEditor* GetMathEditor() { return m_mathEditor; }
    MathEditor* GetOrCreateMathEditor();
    std::function<void(bool)> cb_OnToggleMathToolbar;

    // Poems Editor
    PoemsEditor* GetPoemsEditor() { return m_poemsEditor; }
    PoemsEditor* GetOrCreatePoemsEditor();
    std::function<void(bool)> cb_OnTogglePoemsToolbar;

    // Zemepis Editor
    ZemepisEditor* GetZemepisEditor() { return m_zemepisEditor; }
    ZemepisEditor* GetOrCreateZemepisEditor();
    std::function<void(bool)> cb_OnToggleZemepisToolbar;

    // Omal Editor
    OmalEditor* GetOmalEditor() { return m_omalEditor; }
    OmalEditor* GetOrCreateOmalEditor();
    std::function<void(bool)> cb_OnToggleOmalToolbar;

    // Ksichty Editor
    KsichtyEditor* GetKsichtyEditor() { return m_ksichtyEditor; }
    KsichtyEditor* GetOrCreateKsichtyEditor();
    std::function<void(bool)> cb_OnToggleKsichtyToolbar;

    // Pexeso Editor
    PexesoEditor* GetPexesoEditor() { return m_pexesoEditor; }
    PexesoEditor* GetOrCreatePexesoEditor();
    std::function<void(bool)> cb_OnTogglePexesoToolbar;

    // Puzzle Editor
    PuzzleEditor* GetPuzzleEditor() { return m_puzzleEditor; }
    PuzzleEditor* GetOrCreatePuzzleEditor();
    std::function<void(bool)> cb_OnTogglePuzzleToolbar;

    // Puzzle 2 Editor
    Puzzle2Editor* GetPuzzle2Editor() { return m_puzzle2Editor; }
    Puzzle2Editor* GetOrCreatePuzzle2Editor();
    std::function<void(bool)> cb_OnTogglePuzzle2Toolbar;

    // Puzzle 3D Editor
    Puzzle3dEditor* GetPuzzle3dEditor() { return m_puzzle3dEditor; }
    Puzzle3dEditor* GetOrCreatePuzzle3dEditor();
    std::function<void(bool)> cb_OnTogglePuzzle3dToolbar;

    // Krizovka Editor
    KrizovkaEditor* GetKrizovkaEditor() { return m_krizovkaEditor; }
    KrizovkaEditor* GetOrCreateKrizovkaEditor();
    std::function<void(bool)> cb_OnToggleKrizovkaToolbar;

    // English Editor
    EnglishEditor* GetEnglishEditor() { return m_englishEditor; }
    EnglishEditor* GetOrCreateEnglishEditor();
    std::function<void(bool)> cb_OnToggleEnglishToolbar;

    // MainMenu Editor
    MainMenuEditor* GetMainMenuEditor() { return m_mainMenuEditor; }
    std::function<void(bool)> cb_OnToggleMainMenuToolbar;

    // MainMenu2 Editor
    MainMenu2Editor* GetMainMenu2Editor() { return m_mainMenu2Editor; }
    std::function<void(bool)> cb_OnToggleMainMenu2Toolbar;

    // Gratulace Editor
    GratulaceEditor* GetGratulaceEditor() { return m_gratulaceEditor; }
    std::function<void(bool)> cb_OnToggleGratulaceToolbar;
};
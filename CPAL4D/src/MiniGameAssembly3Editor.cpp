#include "MiniGameAssembly3Editor.h"
#include "MinigameUtils.h"
#include "GlobalHistory.h"
#include "LaserEncoder.h"
#include "SokoEncoder.h"
#include "WormEncoder.h"
#include <wx/msgdlg.h>
#include <wx/imaglist.h>
#include <wx/bookctrl.h>
#include <wx/tokenzr.h>
#include <fstream>
#include <sstream>
#include <queue>
#include <cmath>
#include <algorithm>

// Undo/redo command wrapping full MiniGameAssembly3Editor level snapshots (Laser, Soko, Worm).
class Mga3EditCommand : public ICommand {
private:
	std::string m_desc;
	std::function<void()> m_undo;
	std::function<void()> m_execute;
public:
	Mga3EditCommand(std::string desc, std::function<void()> undo, std::function<void()> execute)
		: m_desc(std::move(desc)), m_undo(std::move(undo)), m_execute(std::move(execute)) {}

	void Execute() override { if (m_execute) m_execute(); }
	void Undo() override { if (m_undo) m_undo(); }
	std::string GetModuleName() const override { return "ROM Editor"; }
	std::string GetDescription() const override { return m_desc; }
};

// ============================================================================
// String, Laser Ontop & Master INI Helpers
// ============================================================================

static std::string TrimMga3Str(const std::string& s) {
	size_t first = s.find_first_not_of(" \t\r\n\v");
	if (first == std::string::npos) return "";
	size_t last = s.find_last_not_of(" \t\r\n\v");
	return s.substr(first, last - first + 1);
}

// Converts an ontop character to its 0-based index ('~' / ';' maps to index 10, Ontop #11, Frame 26).
static int GetLaserOntopRawIndex(char c) {
	if (c <= '0') return -1;
	if (c == '~' || c == ';') return 10;
	return (int)((unsigned char)c - '1');
}

// Returns true for non-functional open-door animation states (Ontop #42..#49, indices 41..48).
static bool IsLaserInvalidOpenDoorOntop(int rawIdx) {
	return (rawIdx >= 41 && rawIdx <= 48);
}

// Returns true for inactive/used target & button states (Ontop #2, #4, #6, #8, #10 -> indices 1, 3, 5, 7, 9).
static bool IsLaserInvalidUsedTargetOntop(int rawIdx) {
	return (rawIdx == 1 || rawIdx == 3 || rawIdx == 5 || rawIdx == 7 || rawIdx == 9);
}

// Resolves the issue-specific master INI (cdromek_XX.ini) or falls back to cdromek.ini.
static std::filesystem::path FindCdromekIniForMga3(ProjectManager* pm, const std::filesystem::path& editRoot, const std::string& cdrIssue, std::string& outRelPath) {
	std::string fname = cdrIssue.empty() ? "cdromek.ini" : ("cdromek_" + cdrIssue + ".ini");
	outRelPath = "Exported-cdromek.res/" + fname;
	if (pm) {
		std::filesystem::path edited = pm->GetEditedFilePath(outRelPath);
		if (std::filesystem::exists(edited)) return edited;
		std::filesystem::path orig = pm->GetOriginalFilePath(outRelPath);
		if (std::filesystem::exists(orig)) return orig;
	}
	std::filesystem::path p = ResolveRomAssetPath(fname, editRoot);
	if (!std::filesystem::exists(p)) {
		outRelPath = "Exported-cdromek.res/cdromek.ini";
		p = ResolveRomAssetPath("cdromek.ini", editRoot);
	}
	return p;
}

// ============================================================================
// Construction, Game Detection & Map Sanitization
// ============================================================================

MiniGameAssembly3Editor::MiniGameAssembly3Editor(RomCanvas* canvas, ProjectManager* pm, wxListCtrl* browser,
	wxStatusBar* statusBar, wxStaticText* title, wxScrolledWindow* toolsContainer)
	: m_canvas(canvas), m_projectManager(pm), m_contentBrowser(browser),
	m_statusBar(statusBar), m_editorTitle(title), m_toolsContainer(toolsContainer)
{
	if (m_toolsContainer) {
		m_panel = new P_MiniGameAssembly3Panel(m_toolsContainer);
		m_panel->Hide();
		BindEvents();
	}
}

MiniGameAssembly3Editor::~MiniGameAssembly3Editor() {}

void MiniGameAssembly3Editor::DetectActiveGame() {
	m_gameType = Mga3GameType::None;
	m_minigameName.clear();
	if (!m_canvas) return;

	int idx = m_canvas->GetSelectedMazeIndex();
	const auto& variants = m_canvas->GetMazeVariants();
	if (idx > 0 && idx < (int)variants.size()) m_minigameName = variants[idx].name;

	if (m_canvas->GetLaserConfig().isLaser) {
		m_gameType = Mga3GameType::Laser;
		m_currentLevel = m_canvas->GetLaserSelectedLevel();
		if (m_minigameName.empty()) m_minigameName = "laser";
	}
	else if (m_canvas->GetSokoConfig().isSoko) {
		m_gameType = Mga3GameType::Soko;
		m_currentLevel = m_canvas->GetSokoSelectedLevel();
		if (m_minigameName.empty()) m_minigameName = "soko";
	}
	else if (m_canvas->GetWormConfig().isWorm) {
		m_gameType = Mga3GameType::Worm;
		m_currentLevel = m_canvas->GetWormSelectedLevel();
		if (m_currentLevel <= 0 && !m_canvas->GetWormConfig().levels.empty()) {
			m_currentLevel = m_canvas->GetWormConfig().levels.begin()->first;
			m_canvas->SetWormSelectedLevel(m_currentLevel);
		}
		if (m_minigameName.empty()) m_minigameName = "worm";
	}
}

// Repairs control characters (< '0') and escapes ';' as '~' so INI parsers never truncate map rows as comments.
void MiniGameAssembly3Editor::SanitizeCorruptedMapChars() {
	if (!m_canvas) return;
	bool healed = false;
	if (m_gameType == Mga3GameType::Soko) {
		for (auto& [lvlId, lvl] : m_canvas->GetSokoConfigMutable().levels) {
			for (auto& [r, rowStr] : lvl.lines) {
				for (char& c : rowStr) {
					if ((unsigned char)c < '0') { c = '1'; healed = true; }
					else if (c == ';') { c = '~'; healed = true; }
				}
			}
		}
	}
	else if (m_gameType == Mga3GameType::Laser) {
		for (auto& [lvlId, lvl] : m_canvas->GetLaserConfigMutable().levels) {
			for (auto& [r, rowStr] : lvl.lines) {
				for (char& c : rowStr) {
					if ((unsigned char)c < '0') { c = '1'; healed = true; }
					else if (c == ';') { c = '~'; healed = true; }
				}
			}
			for (auto& [r, rowStr] : lvl.ontop) {
				for (char& c : rowStr) {
					if ((unsigned char)c < '0') { c = '0'; healed = true; }
					else if (c == ';') { c = '~'; healed = true; }
				}
			}
		}
	}
	else if (m_gameType == Mga3GameType::Worm) {
		for (auto& [lvlId, lvl] : m_canvas->GetWormConfigMutable().levels) {
			for (auto& [r, rowStr] : lvl.lines) {
				for (char& c : rowStr) if ((unsigned char)c < '0') { c = '0'; healed = true; }
			}
			for (auto& [r, rowStr] : lvl.ontop) {
				for (char& c : rowStr) if ((unsigned char)c < '0') { c = '0'; healed = true; }
			}
		}
	}

	if (healed) MarkDirty();
}

// ============================================================================
// Edit Mode Activation, Tool Switching & Link Mode Toggles
// ============================================================================

void MiniGameAssembly3Editor::EnterEditMode() {
	if (!m_canvas || !m_panel || !m_toolsContainer) return;

	DetectActiveGame();
	if (m_gameType == Mga3GameType::None) return;

	m_isActive = true;
	m_activeLayer = 0;
	m_lastNormalLayer = 0;
	m_lastNormalTool = 0;
	m_selectedGroundChar = '1';
	m_selectedOntopChar = '1';
	m_linkConnectionMode = 0;
	m_subLinkToolsEnabled = false;
	CancelLinkDrawing();

	SanitizeCorruptedMapChars();

	m_canvas->SetCameraTestEnabled(false);
	m_canvas->SetMga3EditMode(true);
	m_canvas->SetMga3ToolMode(0);

	m_canvas->cb_OnMga3CanvasAction = [this](int gX, int gY, float wX, float wY, bool rClick, bool isDrag) {
		OnCanvasAction(gX, gY, wX, wY, rClick, isDrag);
		};
	m_canvas->cb_OnMga3CanvasMouseUp = [this](int gX, int gY, float wX, float wY) {
		OnCanvasMouseUp(gX, gY, wX, wY);
		};

	// Swap active panel inside the shared tools container
	for (auto node = m_toolsContainer->GetChildren().GetFirst(); node; node = node->GetNext()) {
		if (node->GetData() != m_panel) node->GetData()->Hide();
	}
	wxSizer* sizer = m_toolsContainer->GetSizer();
	if (!sizer) { sizer = new wxBoxSizer(wxVERTICAL); m_toolsContainer->SetSizer(sizer); }
	sizer->Clear(false);
	sizer->Add(m_panel, 0, wxEXPAND | wxALL, 0);
	m_panel->Show();
	m_toolsContainer->SetScrollRate(5, 5);

	// Configure game-specific dropdowns (Laser vs Soko vs Worm)
	m_isUpdatingUI = true;
	m_panel->Txt_ActiveFileTitle->SetLabel(wxString::Format(L"Aktivní soubor: %s.ini (Assembly 3)", m_minigameName.c_str()));
	m_panel->ChC_LayerType->SetSelection(0);
	m_panel->SB_ToolsNotebook->SetSelection(0);
	m_panel->SpnCtrl_XSizeBrush->SetRange(1, 15);
	m_panel->SpnCtrl_YSizeBrush->SetRange(1, 15);
	m_panel->SpnCtrl_XSizeBrush->SetValue(1);
	m_panel->SpnCtrl_YSizeBrush->SetValue(1);
	m_panel->ChcB_AutoEdge->SetValue(true);
	m_panel->ChcB_AutoEdge->Enable(true);
	m_panel->ChB_MainLayer->SetValue(true);
	m_panel->ChB_OnTopLayer->SetValue(true);
	m_panel->ChcB_ShowLogic->SetValue(m_gameType != Mga3GameType::Worm);
	m_panel->ChcB_ShowLogic->Enable(m_gameType != Mga3GameType::Worm);
	m_panel->ChcB_ShowLinks->SetValue(m_gameType != Mga3GameType::Worm);
	m_panel->ChcB_ShowLinks->Enable(m_gameType != Mga3GameType::Worm);

	if (m_panel->ChC_LayerType) {
		m_panel->ChC_LayerType->Clear();
		m_panel->ChC_LayerType->Append(L"0: Základní síť (Podlaha / Zdi)");
		m_panel->ChC_LayerType->Append(L"1: Objekty (OnTop vrstva)");
		m_panel->ChC_LayerType->Append(L"2: Entity (Start hráče)");
		if (m_gameType != Mga3GameType::Worm) m_panel->ChC_LayerType->Append(L"3: Vazby (Propojení objektů)");
		if (m_activeLayer >= (int)m_panel->ChC_LayerType->GetCount()) m_activeLayer = 0;
		m_panel->ChC_LayerType->SetSelection(m_activeLayer);
	}

	if (m_panel->ChC_LinkModes) {
		m_panel->ChC_LinkModes->Clear();
		if (m_gameType == Mga3GameType::Laser) {
			m_panel->ChC_LinkModes->Append(L"Vazba Cíl > Dveře");
			m_panel->ChC_LinkModes->Append(L"Vazba Tlačítko > Zrcadlo");
			m_panel->ChC_LinkModes->Enable(true);
		}
		else if (m_gameType == Mga3GameType::Soko) {
			m_panel->ChC_LinkModes->Append(L"Vazba Entita > Entita (Cíl > Dveře/Laser)");
			m_panel->ChC_LinkModes->Append(L"Vazba Entit > AND (Cíl > AND)");
			m_panel->ChC_LinkModes->Append(L"Vazba AND > Entitě (AND > Dveře/Laser)");
			m_panel->ChC_LinkModes->Enable(true);
		}
		else {
			m_panel->ChC_LinkModes->Append(L"--- Worm nemá logické vazby ---");
			m_panel->ChC_LinkModes->Enable(false);
		}
		m_panel->ChC_LinkModes->SetSelection(0);
	}

	if (m_panel->ChC_EntitType) {
		m_panel->ChC_EntitType->Clear();
		if (m_gameType == Mga3GameType::Worm) {
			m_panel->ChC_EntitType->Append(L"Startovní pozice (Housenka)");
			m_panel->ChC_EntitType->SetSelection(0);
			m_panel->ChC_EntitType->Enable(false);
		}
		else {
			m_panel->ChC_EntitType->Append(L"Startovní pozice (Hráč)");
			m_panel->ChC_EntitType->Append(L"Klíče / Zámky");
			m_panel->ChC_EntitType->SetSelection(0);
			m_panel->ChC_EntitType->Enable(true);
		}
	}

	if (m_panel->ChC_PlayerOrient) {
		m_panel->ChC_PlayerOrient->Clear();
		if (m_gameType == Mga3GameType::Worm) {
			m_panel->ChC_PlayerOrient->Append(L"Fixní (Bez směru - kulička)");
			m_panel->ChC_PlayerOrient->SetSelection(0);
			m_panel->ChC_PlayerOrient->Enable(false);
		}
		else {
			m_panel->ChC_PlayerOrient->Append(L"0: Nahoru");
			m_panel->ChC_PlayerOrient->Append(L"1: Vpravo");
			m_panel->ChC_PlayerOrient->Append(L"2: Dolů");
			m_panel->ChC_PlayerOrient->Append(L"3: Vlevo");
			m_panel->ChC_PlayerOrient->Enable(true);
		}
	}

	m_canvas->GetSokoModule().enableAutoShadows = m_panel->ChcB_AutoEdge->GetValue();
	m_canvas->GetLaserModule().enableAutoShadows = m_panel->ChcB_AutoEdge->GetValue();
	m_canvas->GetWormModule().enableAutoShadows = m_panel->ChcB_AutoEdge->GetValue();

	if (m_panel->PG_FilesAndProperties) m_panel->PG_FilesAndProperties->SetMinSize(wxSize(-1, 260));

	// Hide unused creature-specific controls from the shared Assembly 3 panel template
	m_panel->Txt_EntitTitle->Hide();
	m_panel->ChC_Entit->Hide();
	m_panel->SplitterEntitTypeEntit->Hide();
	m_panel->Txt_EntitSpeed->Hide();
	m_panel->SpnCtrl_EntitSpeed->Hide();
	m_panel->SplitterYPosPlayerOrient->Hide();
	m_isUpdatingUI = false;

	LoadMedalsFromCdromekIni();
	PopulateLevelChoice();
	PopulateMusicChoice();
	PopulateMedalsUI();
	PopulateEmbeddedPropertyGrid();
	RefreshUI();
	PopulateContentBrowser();
	UpdateTitleDirtyState();

	if (m_panel->SB_ToolsNotebook) {
		if (wxWindow* curPage = m_panel->SB_ToolsNotebook->GetCurrentPage()) {
			curPage->Layout();
			curPage->Fit();
			m_panel->SB_ToolsNotebook->SetMinSize(wxSize(-1, curPage->GetBestSize().y + 8));
		}
	}
	m_panel->Layout();
	m_panel->Fit();
	m_toolsContainer->Layout();
	m_toolsContainer->FitInside();

	if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();

	if (m_statusBar) {
		m_statusBar->SetStatusText(wxString::Format(L"Editor Assembly 3 (%s.ini) aktivován.", m_minigameName.c_str()));
	}
}

void MiniGameAssembly3Editor::ExitEditMode() {
	if (!m_isActive) return;
	m_isActive = false;
	m_subLinkToolsEnabled = false;
	CancelLinkDrawing();

	if (m_canvas) {
		m_canvas->SetMga3EditMode(false);
		SetActiveSelectedInspectorItem("none");
		m_canvas->cb_OnMga3CanvasAction = nullptr;
		m_canvas->cb_OnMga3CanvasMouseUp = nullptr;
	}
	if (m_panel) m_panel->Hide();

	if (cb_OnExitMinigameEdit) cb_OnExitMinigameEdit();
}

void MiniGameAssembly3Editor::CancelLinkDrawing() {
	m_isDrawingLink = false;
	m_linkSourceCell = wxPoint(-1, -1);
	m_linkSourceTriggerRank = -1;
	if (m_canvas) {
		m_canvas->GetSokoModule().isDrawingLink = false;
		m_canvas->GetSokoModule().linkPreviewStart = wxPoint(-1, -1);
		m_canvas->GetSokoModule().linkPreviewEnd = wxPoint(-1, -1);
		m_canvas->GetLaserModule().isDrawingLink = false;
		m_canvas->GetLaserModule().linkPreviewStart = wxPoint(-1, -1);
		m_canvas->GetLaserModule().linkPreviewEnd = wxPoint(-1, -1);
	}
}

void MiniGameAssembly3Editor::SetActiveSelectedInspectorItem(const std::string& item) {
	if (!m_canvas) return;
	m_canvas->SetSokoSelectedInspectorItem(item);
	m_canvas->SetLaserSelectedInspectorItem(item);
	m_canvas->SetWormSelectedInspectorItem(item);
}

void MiniGameAssembly3Editor::SyncContentBrowserSelection() {
	if (!m_contentBrowser || m_activeLayer >= 2) return;
	bool prevUpdating = m_isUpdatingUI;
	m_isUpdatingUI = true;

	char targetChar = (m_activeLayer == 0) ? m_selectedGroundChar : m_selectedOntopChar;
	long matchIdx = -1;
	for (size_t i = 0; i < m_paletteItems.size(); ++i) {
		if (m_paletteItems[i].layer == m_activeLayer && m_paletteItems[i].iniChar == targetChar) {
			matchIdx = (long)i;
			break;
		}
	}
	int count = m_contentBrowser->GetItemCount();
	for (int i = 0; i < count; ++i) {
		bool sel = (i == matchIdx);
		int state = m_contentBrowser->GetItemState(i, wxLIST_STATE_SELECTED);
		if (sel && !state) {
			m_contentBrowser->SetItemState(i, wxLIST_STATE_SELECTED | wxLIST_STATE_FOCUSED, wxLIST_STATE_SELECTED | wxLIST_STATE_FOCUSED);
			m_contentBrowser->EnsureVisible(i);
		}
		else if (!sel && state) {
			m_contentBrowser->SetItemState(i, 0, wxLIST_STATE_SELECTED | wxLIST_STATE_FOCUSED);
		}
	}

	m_isUpdatingUI = prevUpdating;
}

void MiniGameAssembly3Editor::ToggleLinkObjectsTool() {
	if (!m_canvas || !m_panel) return;
	if (m_gameType == Mga3GameType::Worm) {
		wxMessageBox(
			L"Minihra Housenka (Worm) neobsahuje žádné logické vazby ani propojitelné objekty (dveře, tlačítka, lasery).",
			L"Režim vazeb není dostupný",
			wxOK | wxICON_INFORMATION
		);
		if (m_statusBar) m_statusBar->SetStatusText(L"Minihra Housenka (Worm) neobsahuje žádné propojitelné objekty.");
		return;
	}
	int curMode = m_canvas->GetMga3ToolMode();
	if (curMode == 7 || curMode == 8 || curMode == 9 || m_activeLayer == 3) {
		m_subLinkToolsEnabled = false;
		CancelLinkDrawing();
		int prevLayer = m_activeLayer;
		m_activeLayer = m_lastNormalLayer;
		m_isUpdatingUI = true;
		m_panel->ChC_LayerType->SetSelection(m_activeLayer);
		m_panel->SB_ToolsNotebook->SetSelection(m_activeLayer == 2 ? 1 : 0);
		m_isUpdatingUI = false;
		m_canvas->SetMga3ToolMode(0);
		if (prevLayer != m_activeLayer) PopulateContentBrowser();
		RefreshUI();
		if (m_statusBar) m_statusBar->SetStatusText(L"Režim propojování objektů vypnut.");
		m_canvas->Refresh(false);
	}
	else {
		m_lastNormalLayer = (m_activeLayer < 3) ? m_activeLayer : 0;
		m_subLinkToolsEnabled = true;
		SetToolMode(m_gameType == Mga3GameType::Laser ? 8 : 7);
	}
}

void MiniGameAssembly3Editor::ToggleSubLinkMode(int subMode) {
	if (!m_canvas || !m_panel || !m_subLinkToolsEnabled) return;
	int curMode = m_canvas->GetMga3ToolMode();
	if (curMode == subMode) {
		m_subLinkToolsEnabled = false;
		CancelLinkDrawing();
		int prevLayer = m_activeLayer;
		m_activeLayer = m_lastNormalLayer;
		m_isUpdatingUI = true;
		m_panel->ChC_LayerType->SetSelection(m_activeLayer);
		m_panel->SB_ToolsNotebook->SetSelection(m_activeLayer == 2 ? 1 : 0);
		m_isUpdatingUI = false;
		m_canvas->SetMga3ToolMode(0);
		if (prevLayer != m_activeLayer) PopulateContentBrowser();
		RefreshUI();
		if (m_statusBar) m_statusBar->SetStatusText(L"Režim propojování ukončen, návrat do normálních úprav.");
		m_canvas->Refresh(false);
	}
	else {
		SetToolMode(subMode);
	}
}

void MiniGameAssembly3Editor::SetToolMode(int mode) {
	if (!m_canvas || !m_panel) return;
	CancelLinkDrawing();
	int prevLayer = m_activeLayer;

	if (mode >= 0 && mode <= 5) {
		m_subLinkToolsEnabled = false;
		if (m_activeLayer >= 2) {
			m_activeLayer = m_lastNormalLayer;
			m_isUpdatingUI = true;
			m_panel->ChC_LayerType->SetSelection(m_activeLayer);
			m_isUpdatingUI = false;
		}
		m_panel->SB_ToolsNotebook->SetSelection(0);
		m_canvas->SetMga3ToolMode(mode);
		if (prevLayer != m_activeLayer) PopulateContentBrowser();
	}
	else if (mode == 6) {
		m_subLinkToolsEnabled = false;
		m_activeLayer = 2;
		m_isUpdatingUI = true;
		m_panel->ChC_LayerType->SetSelection(2);
		m_panel->SB_ToolsNotebook->SetSelection(1);
		m_isUpdatingUI = false;
		m_canvas->SetMga3ToolMode(6);
		SetActiveSelectedInspectorItem("player");
		if (prevLayer != m_activeLayer) PopulateContentBrowser();
	}
	else if (mode == 7 || mode == 8 || mode == 9) {
		if (m_gameType == Mga3GameType::Worm) {
			wxMessageBox(
				L"Minihra Housenka (Worm) neobsahuje žádné logické vazby ani propojitelné objekty.",
				L"Režim vazeb není dostupný",
				wxOK | wxICON_INFORMATION
			);
			if (m_statusBar) m_statusBar->SetStatusText(L"Minihra Housenka (Worm) neobsahuje žádné logické vazby.");
			return;
		}
		if (m_activeLayer < 3) m_lastNormalLayer = m_activeLayer;
		m_activeLayer = 3;
		m_subLinkToolsEnabled = true;

		if (m_gameType == Mga3GameType::Laser) m_linkConnectionMode = (mode == 9) ? 1 : 0;
		else m_linkConnectionMode = (mode == 7) ? 0 : (mode == 8 ? 1 : 2);

		m_isUpdatingUI = true;
		m_panel->ChC_LayerType->SetSelection(3);
		m_panel->SB_ToolsNotebook->SetSelection(2);
		if (m_panel->ChC_LinkModes) m_panel->ChC_LinkModes->SetSelection(m_linkConnectionMode);
		m_isUpdatingUI = false;

		m_canvas->SetMga3ToolMode(mode);
		PopulateLinksUI();
		if (prevLayer != m_activeLayer) PopulateContentBrowser();

		if (m_statusBar) {
			if (m_gameType == Mga3GameType::Laser) {
				if (m_linkConnectionMode == 0) m_statusBar->SetStatusText(L"Režim vazeb [T: Vazba Cíl > Dveře]: Klikněte na Laser Cíl (#3, #5, #7, #9) a poté na Zavřené Dveře (#34..#41)! Pravé tlačítko = zrušit.");
				else m_statusBar->SetStatusText(L"Režim vazeb [A: Vazba Tlačítko > Zrcadlo]: Klikněte na Tlačítko (#1) a poté na Zrcadlo (#24..#27)! Pravé tlačítko = zrušit.");
			}
			else {
				if (m_linkConnectionMode == 0) m_statusBar->SetStatusText(L"Režim vazeb [Cíl > Dveře/Laser]: Klikněte na Cíl a poté na Dveře nebo Laser (T = Cíl>AND, A = AND>Dveře).");
				else if (m_linkConnectionMode == 1) m_statusBar->SetStatusText(L"Režim vazeb [T: Cíl > AND]: Klikněte na Cíl a poté na Hradlo AND. Pravé tlačítko = zrušit.");
				else m_statusBar->SetStatusText(L"Režim vazeb [A: AND > Dveře/Laser]: Klikněte na Hradlo AND a poté na Dveře nebo Laser. Pravé tlačítko = zrušit.");
			}
		}
	}

	if (m_panel->SB_ToolsNotebook) {
		if (wxWindow* curPage = m_panel->SB_ToolsNotebook->GetCurrentPage()) {
			curPage->Layout();
			curPage->Fit();
			m_panel->SB_ToolsNotebook->SetMinSize(wxSize(-1, curPage->GetBestSize().y + 8));
		}
	}
	m_panel->Layout();
	m_panel->Fit();
	if (m_toolsContainer) { m_toolsContainer->Layout(); m_toolsContainer->FitInside(); }
	m_canvas->Refresh(false);
}

void MiniGameAssembly3Editor::ToggleGrid() {
	if (m_canvas) m_canvas->SetMga3ShowGrid(!m_canvas->IsMga3GridShown());
}

void MiniGameAssembly3Editor::ToggleSnap() {
	if (m_canvas) m_canvas->SetMga3SnapToGrid(!m_canvas->IsMga3SnapEnabled());
}

void MiniGameAssembly3Editor::UpdateTitleDirtyState() {
	if (!m_editorTitle) return;
	wxString label = m_editorTitle->GetLabel();
	if (m_isDirty || m_medalsDirty) {
		if (!label.EndsWith(" *")) m_editorTitle->SetLabel(label + " *");
	}
	else {
		if (label.EndsWith(" *")) m_editorTitle->SetLabel(label.Left(label.Length() - 2));
	}
}

void MiniGameAssembly3Editor::MarkDirty() {
	m_isDirty = true;
	UpdateTitleDirtyState();
}

// ============================================================================
// Master INI Medal Persistence
// ============================================================================

void MiniGameAssembly3Editor::LoadMedalsFromCdromekIni() {
	m_medalsAfter = { 5, 10, 15 };
	if (!m_projectManager || !m_canvas || m_minigameName.empty()) return;

	std::string varName = m_minigameName;
	std::transform(varName.begin(), varName.end(), varName.begin(), ::tolower);

	std::filesystem::path editRoot = m_projectManager->GetCurrentProject().projectRoot / "Edit";
	std::string cdrIssue = m_projectManager->GetCurrentProject().cdrIssue;

	std::string relCdromek;
	std::filesystem::path cdromekPath = FindCdromekIniForMga3(m_projectManager, editRoot, cdrIssue, relCdromek);
	if (cdromekPath.empty() || !std::filesystem::exists(cdromekPath)) return;

	std::ifstream file(cdromekPath);
	if (!file.is_open()) return;

	std::string line, currentSection;
	std::map<std::string, std::string> secToLevelIni, secToMedals;

	while (std::getline(file, line)) {
		std::string t = TrimMga3Str(line);
		if (t.empty() || t[0] == ';' || t[0] == '#' || t.find("//") == 0) continue;
		if (t.front() == '[' && t.back() == ']') {
			currentSection = t.substr(1, t.size() - 2);
			std::transform(currentSection.begin(), currentSection.end(), currentSection.begin(), ::tolower);
		}
		else {
			size_t eq = t.find('=');
			if (eq != std::string::npos) {
				std::string k = TrimMga3Str(t.substr(0, eq));
				std::string v = TrimMga3Str(t.substr(eq + 1));
				size_t cPos = v.find_first_of(";#");
				if (cPos != std::string::npos) v = TrimMga3Str(v.substr(0, cPos));
				std::transform(k.begin(), k.end(), k.begin(), ::tolower);
				if (k == "levelini") {
					std::string normV = v;
					std::replace(normV.begin(), normV.end(), '\\', '/');
					std::string stem = std::filesystem::path(normV).stem().string();
					std::transform(stem.begin(), stem.end(), stem.begin(), ::tolower);
					secToLevelIni[currentSection] = stem;
				}
				else if (k == "medalsafter") secToMedals[currentSection] = v;
			}
		}
	}

	std::string matchedMedalsStr;
	for (const auto& [sec, stem] : secToLevelIni) {
		if (stem == varName && secToMedals.count(sec)) {
			matchedMedalsStr = secToMedals[sec];
			if (sec.find("_ed") == std::string::npos) break;
		}
	}
	if (matchedMedalsStr.empty() && secToMedals.count(varName)) matchedMedalsStr = secToMedals[varName];

	if (!matchedMedalsStr.empty()) {
		std::stringstream ss(matchedMedalsStr);
		std::string item;
		int idx = 0;
		while (std::getline(ss, item, ',') && idx < 3) {
			try { m_medalsAfter[idx] = std::stoi(TrimMga3Str(item)); }
			catch (...) {}
			idx++;
		}
	}
}

bool MiniGameAssembly3Editor::SaveMedalsToCdromekIni() {
	if (!m_projectManager || !m_canvas || m_minigameName.empty()) return false;

	if (m_panel) {
		m_medalsAfter[0] = m_panel->SpnCtrl_BronzeMedal->GetValue();
		m_medalsAfter[1] = m_panel->SpnCtrl_SilverMedal->GetValue();
		m_medalsAfter[2] = m_panel->SpnCtrl_GoldMedal->GetValue();
	}

	std::string varName = m_minigameName;
	std::transform(varName.begin(), varName.end(), varName.begin(), ::tolower);

	std::filesystem::path editRoot = m_projectManager->GetCurrentProject().projectRoot / "Edit";
	std::string cdrIssue = m_projectManager->GetCurrentProject().cdrIssue;

	std::string relCdromekPath;
	std::filesystem::path sourceToRead = FindCdromekIniForMga3(m_projectManager, editRoot, cdrIssue, relCdromekPath);
	if (sourceToRead.empty() || !std::filesystem::exists(sourceToRead) || relCdromekPath.empty()) return false;

	std::filesystem::path editedPath = m_projectManager->GetEditedFilePath(relCdromekPath);

	std::ifstream in(sourceToRead, std::ios::binary);
	if (!in.is_open()) return false;

	std::vector<std::string> lines;
	std::string rawLine;
	while (std::getline(in, rawLine)) {
		if (!rawLine.empty() && rawLine.back() == '\r') rawLine.pop_back();
		lines.push_back(rawLine);
	}
	in.close();

	// Pass 1: Collect all sections referencing varName (including *_ed variants)
	std::map<std::string, bool> targetSections;
	std::vector<std::string> baseSectionNames;
	std::string curSec;

	for (const auto& l : lines) {
		std::string t = TrimMga3Str(l);
		if (t.empty() || t[0] == ';' || t[0] == '#' || t.find("//") == 0) continue;
		if (t.front() == '[' && t.back() == ']') {
			curSec = t.substr(1, t.size() - 2);
			std::transform(curSec.begin(), curSec.end(), curSec.begin(), ::tolower);
			if (curSec == varName || curSec.find(varName + "_ed") == 0) targetSections[curSec] = true;
		}
		else {
			size_t eq = t.find('=');
			if (eq != std::string::npos) {
				std::string k = TrimMga3Str(t.substr(0, eq));
				std::string v = TrimMga3Str(t.substr(eq + 1));
				size_t cPos = v.find_first_of(";#");
				if (cPos != std::string::npos) v = TrimMga3Str(v.substr(0, cPos));
				std::transform(k.begin(), k.end(), k.begin(), ::tolower);
				if (k == "levelini") {
					std::string normV = v;
					std::replace(normV.begin(), normV.end(), '\\', '/');
					std::string stem = std::filesystem::path(normV).stem().string();
					std::transform(stem.begin(), stem.end(), stem.begin(), ::tolower);
					if (stem == varName) { targetSections[curSec] = true; baseSectionNames.push_back(curSec); }
				}
			}
		}
	}

	for (const auto& l : lines) {
		std::string t = TrimMga3Str(l);
		if (!t.empty() && t.front() == '[' && t.back() == ']') {
			std::string sec = t.substr(1, t.size() - 2);
			std::transform(sec.begin(), sec.end(), sec.begin(), ::tolower);
			for (const auto& baseSec : baseSectionNames) {
				if (sec.find(baseSec + "_ed") == 0) targetSections[sec] = true;
			}
		}
	}

	if (targetSections.empty()) return false;

	std::string newMedalsVal = std::to_string(m_medalsAfter[0]) + "," +
		std::to_string(m_medalsAfter[1]) + "," +
		std::to_string(m_medalsAfter[2]);

	// Pass 2: Rewrite medalsafter in all matched sections
	curSec.clear();
	for (auto& l : lines) {
		std::string t = TrimMga3Str(l);
		if (t.empty() || t[0] == ';' || t[0] == '#' || t.find("//") == 0) continue;
		if (t.front() == '[' && t.back() == ']') {
			curSec = t.substr(1, t.size() - 2);
			std::transform(curSec.begin(), curSec.end(), curSec.begin(), ::tolower);
		}
		else if (targetSections.count(curSec)) {
			size_t eq = t.find('=');
			if (eq != std::string::npos) {
				std::string k = TrimMga3Str(t.substr(0, eq));
				std::transform(k.begin(), k.end(), k.begin(), ::tolower);
				if (k == "medalsafter") l = "medalsafter=" + newMedalsVal;
			}
		}
	}

	std::error_code ec;
	std::filesystem::create_directories(editedPath.parent_path(), ec);
	std::ofstream out(editedPath, std::ios::binary | std::ios::trunc);
	if (!out.is_open()) return false;

	for (const auto& l : lines) out << l << "\r\n";
	out.close();

	m_projectManager->SaveIniModification(relCdromekPath, "MedalsEdited");
	m_medalsDirty = false;
	return true;
}

// ============================================================================
// Snapshots, History & Game-Agnostic Data Accessors
// ============================================================================

Mga3LevelSnapshot MiniGameAssembly3Editor::CaptureSnapshot() {
	Mga3LevelSnapshot snap;
	if (auto* l = GetActiveLinesMap()) snap.lines = *l;
	if (auto* o = GetActiveOntopMap()) snap.ontop = *o;
	if (auto* k = GetActiveLinksMap()) snap.links = *k;
	GetActivePlayerInfo(snap.plrX, snap.plrY, snap.plrDir);
	snap.timeMs = GetActiveLevelTime();
	return snap;
}

void MiniGameAssembly3Editor::RestoreSnapshot(const Mga3LevelSnapshot& snap) {
	if (auto* l = GetActiveLinesMap()) *l = snap.lines;
	if (auto* o = GetActiveOntopMap()) *o = snap.ontop;
	if (auto* k = GetActiveLinksMap()) *k = snap.links;
	SetActivePlayerInfo(snap.plrX, snap.plrY, snap.plrDir);
	SetActiveLevelTime(snap.timeMs);
	RefreshUI();
	PopulateEmbeddedPropertyGrid();
	if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
	if (m_canvas) m_canvas->Refresh(false);
}

void MiniGameAssembly3Editor::PushHistoryCommand(const std::string& description, const Mga3LevelSnapshot& beforeSnap, const Mga3LevelSnapshot& afterSnap) {
	int targetLevel = m_currentLevel;
	auto undoFn = [this, targetLevel, beforeSnap]() { m_currentLevel = targetLevel; RestoreSnapshot(beforeSnap); MarkDirty(); };
	auto execFn = [this, targetLevel, afterSnap]() { m_currentLevel = targetLevel; RestoreSnapshot(afterSnap); MarkDirty(); };
	GlobalHistory::GetInstance().AddCommand(std::make_shared<Mga3EditCommand>(description, undoFn, execFn));
}

std::map<int, std::string>* MiniGameAssembly3Editor::GetActiveLinesMap() {
	if (m_gameType == Mga3GameType::Laser) {
		auto& lvls = m_canvas->GetLaserConfigMutable().levels;
		if (lvls.count(m_currentLevel)) return &lvls[m_currentLevel].lines;
	}
	else if (m_gameType == Mga3GameType::Soko) {
		auto& lvls = m_canvas->GetSokoConfigMutable().levels;
		if (lvls.count(m_currentLevel)) return &lvls[m_currentLevel].lines;
	}
	else if (m_gameType == Mga3GameType::Worm) {
		auto& lvls = m_canvas->GetWormConfigMutable().levels;
		if (lvls.count(m_currentLevel)) return &lvls[m_currentLevel].lines;
	}
	return nullptr;
}

std::map<int, std::string>* MiniGameAssembly3Editor::GetActiveOntopMap() {
	if (m_gameType == Mga3GameType::Laser) {
		auto& lvls = m_canvas->GetLaserConfigMutable().levels;
		if (lvls.count(m_currentLevel)) return &lvls[m_currentLevel].ontop;
	}
	else if (m_gameType == Mga3GameType::Soko) {
		auto& lvls = m_canvas->GetSokoConfigMutable().levels;
		if (lvls.count(m_currentLevel)) return &lvls[m_currentLevel].ontop;
	}
	else if (m_gameType == Mga3GameType::Worm) {
		auto& lvls = m_canvas->GetWormConfigMutable().levels;
		if (lvls.count(m_currentLevel)) return &lvls[m_currentLevel].ontop;
	}
	return nullptr;
}

std::map<int, std::pair<int, int>>* MiniGameAssembly3Editor::GetActiveLinksMap() {
	if (m_gameType == Mga3GameType::Laser) {
		auto& lvls = m_canvas->GetLaserConfigMutable().levels;
		if (lvls.count(m_currentLevel)) return &lvls[m_currentLevel].ontopData2;
	}
	else if (m_gameType == Mga3GameType::Soko) {
		auto& lvls = m_canvas->GetSokoConfigMutable().levels;
		if (lvls.count(m_currentLevel)) return &lvls[m_currentLevel].ontopData2;
	}
	return nullptr;
}

std::map<std::string, std::string>* MiniGameAssembly3Editor::GetActiveExtraParamsMap() {
	if (m_gameType == Mga3GameType::Laser) return &m_canvas->GetLaserConfigMutable().extraParams;
	if (m_gameType == Mga3GameType::Soko) return &m_canvas->GetSokoConfigMutable().extraParams;
	if (m_gameType == Mga3GameType::Worm) return &m_canvas->GetWormConfigMutable().extraParams;
	return nullptr;
}

std::string MiniGameAssembly3Editor::GetActiveMusic() const {
	if (m_gameType == Mga3GameType::Laser) {
		const auto& cfg = m_canvas->GetLaserConfig();
		if (!cfg.music.empty()) return cfg.music;
		if (cfg.extraParams.count("music")) return cfg.extraParams.at("music");
	}
	else if (m_gameType == Mga3GameType::Soko) {
		const auto& cfg = m_canvas->GetSokoConfig();
		if (cfg.extraParams.count("music")) return cfg.extraParams.at("music");
	}
	else if (m_gameType == Mga3GameType::Worm) {
		const auto& cfg = m_canvas->GetWormConfig();
		if (cfg.extraParams.count("music")) return cfg.extraParams.at("music");
	}
	return "";
}

void MiniGameAssembly3Editor::SetActiveMusic(const std::string& musicPath) {
	if (m_gameType == Mga3GameType::Laser) {
		m_canvas->GetLaserConfigMutable().music = musicPath;
		m_canvas->GetLaserConfigMutable().extraParams["music"] = musicPath;
	}
	else if (m_gameType == Mga3GameType::Soko) m_canvas->GetSokoConfigMutable().extraParams["music"] = musicPath;
	else if (m_gameType == Mga3GameType::Worm) m_canvas->GetWormConfigMutable().extraParams["music"] = musicPath;
}

int MiniGameAssembly3Editor::GetActiveLevelTime() const {
	if (m_gameType == Mga3GameType::Laser) {
		const auto& lvls = m_canvas->GetLaserConfig().levels;
		if (lvls.count(m_currentLevel)) return lvls.at(m_currentLevel).time;
	}
	else if (m_gameType == Mga3GameType::Soko) {
		const auto& lvls = m_canvas->GetSokoConfig().levels;
		if (lvls.count(m_currentLevel)) return lvls.at(m_currentLevel).time;
	}
	else if (m_gameType == Mga3GameType::Worm) {
		const auto& lvls = m_canvas->GetWormConfig().levels;
		if (lvls.count(m_currentLevel)) return lvls.at(m_currentLevel).timeMs;
	}
	return 60000;
}

void MiniGameAssembly3Editor::SetActiveLevelTime(int timeMs) {
	if (m_gameType == Mga3GameType::Laser) {
		auto& lvls = m_canvas->GetLaserConfigMutable().levels;
		if (lvls.count(m_currentLevel)) lvls[m_currentLevel].time = timeMs;
	}
	else if (m_gameType == Mga3GameType::Soko) {
		auto& lvls = m_canvas->GetSokoConfigMutable().levels;
		if (lvls.count(m_currentLevel)) lvls[m_currentLevel].time = timeMs;
	}
	else if (m_gameType == Mga3GameType::Worm) {
		auto& lvls = m_canvas->GetWormConfigMutable().levels;
		if (lvls.count(m_currentLevel)) lvls[m_currentLevel].timeMs = timeMs;
	}
}

void MiniGameAssembly3Editor::GetActivePlayerInfo(int& x, int& y, int& dir) const {
	x = 400; y = 300; dir = 3;
	if (m_gameType == Mga3GameType::Laser) {
		const auto& lvls = m_canvas->GetLaserConfig().levels;
		if (lvls.count(m_currentLevel)) { x = lvls.at(m_currentLevel).plrX; y = lvls.at(m_currentLevel).plrY; dir = lvls.at(m_currentLevel).plrDir; }
	}
	else if (m_gameType == Mga3GameType::Soko) {
		const auto& lvls = m_canvas->GetSokoConfig().levels;
		if (lvls.count(m_currentLevel)) { x = lvls.at(m_currentLevel).plrX; y = lvls.at(m_currentLevel).plrY; dir = lvls.at(m_currentLevel).plrDir; }
	}
	else if (m_gameType == Mga3GameType::Worm) {
		const auto& lvls = m_canvas->GetWormConfig().levels;
		if (lvls.count(m_currentLevel)) { x = lvls.at(m_currentLevel).plrX; y = lvls.at(m_currentLevel).plrY; dir = lvls.at(m_currentLevel).plrDir; }
	}
}

void MiniGameAssembly3Editor::SetActivePlayerInfo(int x, int y, int dir) {
	if (m_gameType == Mga3GameType::Laser) {
		auto& lvls = m_canvas->GetLaserConfigMutable().levels;
		if (lvls.count(m_currentLevel)) { lvls[m_currentLevel].plrX = x; lvls[m_currentLevel].plrY = y; lvls[m_currentLevel].plrDir = dir; }
	}
	else if (m_gameType == Mga3GameType::Soko) {
		auto& lvls = m_canvas->GetSokoConfigMutable().levels;
		if (lvls.count(m_currentLevel)) { lvls[m_currentLevel].plrX = x; lvls[m_currentLevel].plrY = y; lvls[m_currentLevel].plrDir = dir; }
	}
	else if (m_gameType == Mga3GameType::Worm) {
		auto& lvls = m_canvas->GetWormConfigMutable().levels;
		if (lvls.count(m_currentLevel)) { lvls[m_currentLevel].plrX = x; lvls[m_currentLevel].plrY = y; lvls[m_currentLevel].plrDir = dir; }
	}
}

// ============================================================================
// UI Population & Embedded PropertyGrid
// ============================================================================

void MiniGameAssembly3Editor::PopulateLevelChoice() {
	if (!m_panel) return;
	m_isUpdatingUI = true;
	m_panel->ChC_LevelSelect->Clear();

	int selIdx = 0, count = 0;
	auto addLevel = [&](int lvlId) {
		m_panel->ChC_LevelSelect->Append(wxString::Format(L"Úroveň: %d", lvlId), (void*)(intptr_t)lvlId);
		if (lvlId == m_currentLevel) selIdx = count;
		count++;
		};

	if (m_gameType == Mga3GameType::Laser) for (const auto& kv : m_canvas->GetLaserConfig().levels) addLevel(kv.first);
	else if (m_gameType == Mga3GameType::Soko) for (const auto& kv : m_canvas->GetSokoConfig().levels) addLevel(kv.first);
	else if (m_gameType == Mga3GameType::Worm) for (const auto& kv : m_canvas->GetWormConfig().levels) addLevel(kv.first);

	if (count > 0) m_panel->ChC_LevelSelect->SetSelection(selIdx);
	m_isUpdatingUI = false;
}

void MiniGameAssembly3Editor::PopulateMusicChoice() {
	if (!m_panel || !m_projectManager) return;
	m_isUpdatingUI = true;
	m_panel->ChC_MusicFile->Clear();
	m_panel->ChC_MusicFile->Append(L"--- Výchozí / Žádná ---");

	std::string currentMusic = GetActiveMusic();
	std::string normCurrent = currentMusic;
	std::replace(normCurrent.begin(), normCurrent.end(), '/', '\\');
	std::transform(normCurrent.begin(), normCurrent.end(), normCurrent.begin(), ::tolower);

	std::vector<std::string> wavFiles;
	std::filesystem::path editRoot = m_projectManager->GetCurrentProject().projectRoot / "Edit";

	auto scanWavs = [&](const std::filesystem::path& dir) {
		if (!std::filesystem::exists(dir)) return;
		for (const auto& entry : std::filesystem::recursive_directory_iterator(dir)) {
			if (entry.is_regular_file()) {
				std::string ext = entry.path().extension().string();
				std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
				if (ext == ".wav" || ext == ".mp3" || ext == ".ogg") {
					std::string rel = std::filesystem::relative(entry.path(), dir).string();
					std::replace(rel.begin(), rel.end(), '/', '\\');
					if (std::find(wavFiles.begin(), wavFiles.end(), rel) == wavFiles.end()) wavFiles.push_back(rel);
				}
			}
		}
		};

	scanWavs(editRoot / "Exported-speech.res");
	scanWavs(editRoot / "Edited");
	std::sort(wavFiles.begin(), wavFiles.end());

	if (!currentMusic.empty()) {
		bool found = false;
		for (const auto& w : wavFiles) {
			std::string lw = w; std::transform(lw.begin(), lw.end(), lw.begin(), ::tolower);
			if (lw == normCurrent) { found = true; break; }
		}
		if (!found) wavFiles.insert(wavFiles.begin(), currentMusic);
	}

	int selIdx = 0;
	for (size_t i = 0; i < wavFiles.size(); ++i) {
		m_panel->ChC_MusicFile->Append(wavFiles[i]);
		std::string lw = wavFiles[i]; std::transform(lw.begin(), lw.end(), lw.begin(), ::tolower);
		if (!normCurrent.empty() && lw == normCurrent) selIdx = (int)i + 1;
	}

	m_panel->ChC_MusicFile->SetSelection(selIdx);
	m_isUpdatingUI = false;
}

void MiniGameAssembly3Editor::PopulateMedalsUI() {
	if (!m_panel) return;
	m_isUpdatingUI = true;
	m_panel->SpnCtrl_BronzeMedal->SetValue(m_medalsAfter[0]);
	m_panel->SpnCtrl_SilverMedal->SetValue(m_medalsAfter[1]);
	m_panel->SpnCtrl_GoldMedal->SetValue(m_medalsAfter[2]);
	m_isUpdatingUI = false;
}

void MiniGameAssembly3Editor::PopulateEmbeddedPropertyGrid() {
	if (!m_panel || !m_panel->PG_FilesAndProperties) return;
	bool prevUpdating = m_isUpdatingUI;
	m_isUpdatingUI = true;

	wxPropertyGrid* pg = m_panel->PG_FilesAndProperties;

	// Preserve category expand/collapse state across rebuilds
	if (pg->GetRoot()) {
		for (wxPropertyGridIterator it = pg->GetIterator(wxPG_ITERATE_ALL); !it.AtEnd(); ++it) {
			if ((*it)->IsCategory()) m_pgExpandStates[(*it)->GetName()] = (*it)->IsExpanded();
		}
	}

	pg->Freeze();
	pg->Clear();

	auto* extra = GetActiveExtraParamsMap();
	if (!extra) { pg->Thaw(); m_isUpdatingUI = prevUpdating; return; }

	wxPGProperty* catRoot = pg->Append(new wxPropertyCategory(L"Konfigurace INI ([general])", "cat_mga3_root"));
	wxPGProperty* catBasic = pg->AppendIn(catRoot, new wxPropertyCategory(L"Základní", "cat_mga3_basic"));
	wxPGProperty* catGfxFiles = pg->AppendIn(catRoot, new wxPropertyCategory(L"GFX soubory", "cat_mga3_gfxfiles"));
	wxPGProperty* catEncoding = pg->AppendIn(catRoot, new wxPropertyCategory(L"Zakódování", "cat_mga3_encoding"));
	wxPGProperty* catGfxCfg = pg->AppendIn(catRoot, new wxPropertyCategory(L"GFX Nastavení", "cat_mga3_gfxcfg"));
	wxPGProperty* catWalls = pg->AppendIn(catRoot, new wxPropertyCategory(L"Zdi (Velikost pole)", "cat_mga3_walls"));
	wxPGProperty* catExit = pg->AppendIn(catRoot, new wxPropertyCategory(L"Konec (Podmínka výhry)", "cat_mga3_exit"));
	wxPGProperty* catSounds = pg->AppendIn(catRoot, new wxPropertyCategory(L"Zvuky a Hudba", "cat_mga3_sounds"));
	wxPGProperty* catCreats = pg->AppendIn(catRoot, new wxPropertyCategory(L"Vlastnosti entit (creatX)", "cat_mga3_creats"));
	wxPGProperty* catOther = pg->AppendIn(catRoot, new wxPropertyCategory(L"Ostatní", "cat_mga3_other"));

	for (const auto& [key, val] : *extra) {
		wxPGProperty* targetCat = catOther;
		if (key == "numlevels" || key == "startlevel" || key == "fallenable" || key == "cursorenable") targetCat = catBasic;
		else if (key.find("gfx") != std::string::npos && (val.find(".gfx") != std::string::npos || key == "backgfx" || key == "maingfx" || key == "ontopgfx" || key == "beamgfx" || key == "keygfx" || key == "firegfx" || key == "back_ds")) targetCat = catGfxFiles;
		else if (key == "assemblytype" || key == "plrcrtype") targetCat = catEncoding;
		else if (key.find("gfx") == 0) targetCat = catGfxCfg;
		else if (key == "wallxsz" || key == "wallysz") targetCat = catWalls;
		else if (key == "exittype") targetCat = catExit;
		else if (key == "music" || key.find("cps_") == 0) targetCat = catSounds;
		else if (key.find("creat") == 0) targetCat = catCreats;

		wxPGProperty* prop = pg->AppendIn(targetCat, new wxStringProperty(key, "mga3_ini_" + key, val));
		if (prop && (targetCat == catGfxFiles || targetCat == catSounds)) pg->SetPropertyTextColour(prop, wxColour(100, 200, 255));
	}

	for (wxPropertyGridIterator it = pg->GetIterator(wxPG_ITERATE_ALL); !it.AtEnd(); ++it) {
		wxPGProperty* p = *it;
		if (p->IsCategory()) {
			auto st = m_pgExpandStates.find(p->GetName());
			if (st != m_pgExpandStates.end()) {
				if (st->second) pg->Expand(p); else pg->Collapse(p);
			}
			else {
				if (p->GetName() == "cat_mga3_root") pg->Expand(p); else pg->Collapse(p);
			}
		}
	}

	pg->Thaw();
	m_isUpdatingUI = prevUpdating;
}

void MiniGameAssembly3Editor::OnEmbeddedPropertyChanged(wxPropertyGridEvent& event) {
	if (m_isUpdatingUI || !m_canvas) return;
	wxPGProperty* prop = event.GetProperty();
	if (!prop) return;
	wxString name = prop->GetName();
	if (!name.StartsWith("mga3_ini_")) return;

	std::string key = name.Mid(9).ToStdString();
	std::string newVal = prop->GetValueAsString().ToStdString();
	auto* extra = GetActiveExtraParamsMap();
	if (extra) {
		(*extra)[key] = newVal;
		if (key == "music") { SetActiveMusic(newVal); PopulateMusicChoice(); }
		else if (m_gameType == Mga3GameType::Soko) {
			auto& scfg = m_canvas->GetSokoConfigMutable();
			try {
				if (key == "numlevels") scfg.numLevels = std::stoi(newVal);
				else if (key == "startlevel") scfg.startLevel = std::stoi(newVal);
				else if (key == "maingfx") scfg.mainGfx = newVal;
				else if (key == "ontopgfx") scfg.ontopGfx = newVal;
				else if (key == "beamgfx") scfg.beamGfx = newVal;
				else if (key == "keygfx") scfg.keyGfx = newVal;
				else if (key == "wallxsz") scfg.wallXSz = std::max(1, std::stoi(newVal));
				else if (key == "wallysz") scfg.wallYSz = std::max(1, std::stoi(newVal));
				else if (key == "plrcrtype") scfg.plrCrType = std::stoi(newVal);
			}
			catch (...) {}
		}
		MarkDirty();
		if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
		m_canvas->Refresh(false);
	}
}

void MiniGameAssembly3Editor::RefreshUI() {
	if (!m_panel || !m_canvas) return;
	m_isUpdatingUI = true;

	m_panel->SpnCtrl_TimeLimit->SetValue(GetActiveLevelTime());

	int cols = 100, rows = 80;
	if (m_gameType == Mga3GameType::Worm) {
		cols = 25; rows = 19;
	}
	else {
		auto* lines = GetActiveLinesMap();
		if (lines && !lines->empty()) {
			rows = lines->rbegin()->first + 1;
			cols = (int)lines->begin()->second.length();
		}
	}
	m_panel->SpnCtrl_XGrid->SetValue(cols);
	m_panel->SpnCtrl_YGrid->SetValue(rows);

	char activeChar = (m_activeLayer == 0) ? m_selectedGroundChar : m_selectedOntopChar;
	m_panel->TxtCtrl_Ini->SetValue(wxString::Format("'%c' (ASCII %d)", activeChar, (int)activeChar));

	PopulateEntitiesUI();
	PopulateLinksUI();
	m_isUpdatingUI = false;
}

void MiniGameAssembly3Editor::PopulateEntitiesUI() {
	if (!m_panel) return;
	int px, py, pdir;
	GetActivePlayerInfo(px, py, pdir);

	int maxW = (m_gameType == Mga3GameType::Worm) ? 800 : 4000;
	int maxH = (m_gameType == Mga3GameType::Worm) ? 600 : 4000;
	m_panel->SpnCtrl_XPos->SetRange(0, maxW);
	m_panel->SpnCtrl_YPos->SetRange(0, maxH);
	m_panel->SpnCtrl_XPos->SetValue(px);
	m_panel->SpnCtrl_YPos->SetValue(py);
	if (m_gameType == Mga3GameType::Worm) m_panel->ChC_PlayerOrient->SetSelection(0);
	else if (pdir >= 0 && pdir < 4) m_panel->ChC_PlayerOrient->SetSelection(pdir);
}

// ============================================================================
// Logic Link Validation & Inspector UI (Laser & Soko)
// ============================================================================

int MiniGameAssembly3Editor::FindActiveEntityAt(int gX, int gY) const {
	for (size_t i = 0; i < m_activeEntities.size(); ++i) {
		if (m_activeEntities[i].x == gX && m_activeEntities[i].y == gY) return (int)i;
	}
	return -1;
}

// Validates that the clicked source entity matches the active link mode (e.g. Target -> Door, Button -> Mirror, Goal -> AND).
bool MiniGameAssembly3Editor::ValidateLinkSource(const Mga3ActiveEntityItem& src, wxString& outErr) const {
	if (m_gameType == Mga3GameType::Laser) {
		int rawId = GetLaserOntopRawIndex(src.ontopChar);
		int ontopNum = rawId + 1;

		if (IsLaserInvalidUsedTargetOntop(rawId)) {
			outErr = wxString::Format(
				L"Tento objekt (Ontop #%d, Frame ID %d, znak '%c') je již použitý/neaktivní stav (ONTOPEDIT=2) a ve hře NEBUDE fungovat jako spouštěč vazby!\n\n"
				L"Použijte aktivní spouštěče:\n"
				L"• Ontop #1 (znak '1') pro Tlačítko\n"
				L"• Ontop #3, #5, #7, #9 (znaky '3', '5', '7', '9') pro Laser Cíle.",
				ontopNum, src.tileId, src.ontopChar);
			return false;
		}
		if (IsLaserInvalidOpenDoorOntop(rawId)) {
			outErr = wxString::Format(
				L"Tento objekt (Ontop #%d, Frame ID %d, znak '%c') je stav otevřených dveří a nemůže být zdrojem ani cílem vazby!\n\n"
				L"Pro dveře použijte zavřené dveře Ontop #34 až #41.",
				ontopNum, src.tileId, src.ontopChar);
			return false;
		}
		if (src.triggerRank < 0) {
			outErr = wxString::Format(L"Tento objekt (Ontop #%d, znak '%c') nemůže být zdrojem vazby! Zdrojem může být pouze aktivní Tlačítko (#1) nebo Laser Cíl (#3, #5, #7, #9).", ontopNum, src.ontopChar);
			return false;
		}
		if (m_linkConnectionMode == 0 && src.ontopChar != '3' && src.ontopChar != '5' && src.ontopChar != '7' && src.ontopChar != '9') {
			outErr = L"V režimu 'Vazba Cíl > Dveře' musí vazba začínat na aktivním Laser Cíli (Ontop #3, #5, #7 nebo #9)!";
			return false;
		}
		if (m_linkConnectionMode == 1 && src.ontopChar != '1') {
			outErr = L"V režimu 'Vazba Tlačítko > Zrcadlo' musí vazba začínat na aktivním Tlačítku (Ontop #1)!";
			return false;
		}
		return true;
	}

	if (src.triggerRank < 0) {
		outErr = L"Tento objekt nemůže být zdrojem vazby! Zdrojem může být pouze aktivní Tlačítko, Cíl nebo Hradlo AND.";
		return false;
	}
	if (m_gameType == Mga3GameType::Soko) {
		if ((m_linkConnectionMode == 0 || m_linkConnectionMode == 1) && src.tileId == 132) {
			outErr = L"V tomto režimu musí vazba začínat na Cíli! Pro tažení z Hradla AND přepněte na 'Vazba AND > Entitě' (klávesa A).";
			return false;
		}
		else if (m_linkConnectionMode == 2 && src.tileId != 132) {
			outErr = L"V režimu 'Vazba AND > Entitě' musí vazba začínat na Hradle AND (Frame 132)!";
			return false;
		}
	}
	return true;
}

bool MiniGameAssembly3Editor::ValidateLinkDestination(const Mga3ActiveEntityItem& src, int dstX, int dstY, wxString& outErr) {
	if (src.x == dstX && src.y == dstY) { outErr = L"Nelze propojit blok sám se sebou!"; return false; }

	char destChar = GetCellChar(1, dstX, dstY);
	if (destChar <= '0') { outErr = L"Na cílové buňce není žádný OnTop objekt!"; return false; }

	if (m_gameType == Mga3GameType::Soko) {
		int rawId = destChar - '1';
		const auto& scfg = m_canvas->GetSokoConfig();
		int dstTileId = (rawId >= 0 && rawId < (int)scfg.ontopMap.size()) ? scfg.ontopMap[rawId] : -1;
		int dstFx = (rawId >= 0 && rawId < (int)scfg.ontopFx.size()) ? scfg.ontopFx[rawId] : -1;

		bool isAnd = (dstTileId == 132);
		bool isDoorOrLaser = (dstTileId >= 79 && dstTileId <= 126) || (dstTileId >= 35 && dstTileId <= 38) || (dstTileId >= 133 && dstTileId <= 144) || (dstFx == 12 || dstFx == 13 || dstFx == 17);

		if (m_linkConnectionMode == 0 && !isDoorOrLaser) { outErr = L"V režimu 'Cíl > Dveře/Laser' musíte kliknout na Dveře nebo Laser!"; return false; }
		if (m_linkConnectionMode == 1 && !isAnd) { outErr = L"V režimu 'Cíl > AND' musíte jako cíl kliknout na Hradlo AND (Frame 132)!"; return false; }
		if (m_linkConnectionMode == 2 && !isDoorOrLaser) { outErr = L"V režimu 'AND > Dveře/Laser' musíte z Hradla AND kliknout na Dveře nebo Laser!"; return false; }
	}
	else if (m_gameType == Mga3GameType::Laser) {
		int rawId = GetLaserOntopRawIndex(destChar);
		int ontopNum = rawId + 1;
		const auto& lcfg = m_canvas->GetLaserConfig();
		int dstFrame = (rawId >= 0 && rawId < (int)lcfg.ontopMap.size()) ? lcfg.ontopMap[rawId] : -1;
		int dstFx = (rawId >= 0 && rawId < (int)lcfg.ontopFx.size()) ? lcfg.ontopFx[rawId]
			: ((rawId >= 0 && rawId < (int)(sizeof(LaserLogic::ONTOPFX) / sizeof(int))) ? LaserLogic::ONTOPFX[rawId] : -1);

		if (IsLaserInvalidOpenDoorOntop(rawId)) {
			outErr = wxString::Format(
				L"Tento objekt (Ontop #%d, Frame ID %d, znak '%c') je stav otevřených dveří (ONTOPFX=0) a NEBUDE ve hře fungovat jako dveře!\n\n"
				L"Nahraďte jej standardními zavřenými dveřmi (Ontop #34 až #41, znaky 'R' až 'Y').",
				ontopNum, dstFrame, destChar);
			return false;
		}
		if (IsLaserInvalidUsedTargetOntop(rawId)) {
			outErr = wxString::Format(L"Tento objekt (Ontop #%d, Frame ID %d, znak '%c') je neaktivní stav použitého cíle/tlačítka a nelze na něj vést vazbu!", ontopNum, dstFrame, destChar);
			return false;
		}
		if (m_linkConnectionMode == 0 && dstFx != 17) {
			outErr = wxString::Format(L"V režimu 'Vazba Cíl > Dveře' musíte kliknout na Zavřené Dveře (Ontop #34 až #41, FX 17).\nVybraný objekt (Ontop #%d, Frame ID %d) má FX %d.", ontopNum, dstFrame, dstFx);
			return false;
		}
		if (m_linkConnectionMode == 1 && dstFx != 14) {
			outErr = wxString::Format(L"V režimu 'Vazba Tlačítko > Zrcadlo' musíte kliknout na otočné Zrcadlo (Ontop #24 až #27, FX 14).\nVybraný objekt (Ontop #%d, Frame ID %d) má FX %d.", ontopNum, dstFrame, dstFx);
			return false;
		}
	}
	return true;
}

void MiniGameAssembly3Editor::PopulateLinksUI() {
	if (!m_panel || !m_panel->ChC_ActiveEntite) return;
	bool prevUpdating = m_isUpdatingUI;
	m_isUpdatingUI = true;

	m_activeEntities.clear();
	m_panel->ChC_ActiveEntite->Clear();

	// Scan the OnTop grid in scanline order so triggerRankCounter matches ontop_data2_N indices
	auto* ontop = GetActiveOntopMap();
	if (ontop) {
		int triggerRankCounter = 0;

		for (int ty = 0; ty < 80; ++ty) {
			auto it = ontop->find(ty);
			if (it == ontop->end()) continue;
			const std::string& rowStr = it->second;

			for (int tx = 0; tx < (int)rowStr.length(); ++tx) {
				char c = rowStr[tx];
				if (c <= '0') continue;
				int rawId = (m_gameType == Mga3GameType::Laser) ? GetLaserOntopRawIndex(c) : (c - '1');

				int tileId = -1, fx = -1;
				bool isTrigger = IsTriggerOntopChar(c);
				bool isInteractive = false;
				wxString typeName;

				if (m_gameType == Mga3GameType::Soko) {
					const auto& scfg = m_canvas->GetSokoConfig();
					if (rawId >= 0 && rawId < (int)scfg.ontopMap.size()) {
						tileId = scfg.ontopMap[rawId];
						if (rawId < (int)scfg.ontopFx.size()) fx = scfg.ontopFx[rawId];

						if (tileId == 128) { isInteractive = true; typeName = L"Cíl (Bílý)"; }
						else if (tileId == 129) { isInteractive = true; typeName = L"Cíl (Červený)"; }
						else if (tileId == 130) { isInteractive = true; typeName = L"Cíl (Modrý)"; }
						else if (tileId == 131) { isInteractive = true; typeName = L"Cíl (Zelený)"; }
						else if (tileId == 132) { isInteractive = true; typeName = L"AND Blok"; }
						else if (tileId >= 79 && tileId <= 126) { isInteractive = true; typeName = L"Dveře"; }
						else if ((tileId >= 35 && tileId <= 38) || (tileId >= 133 && tileId <= 144)) { isInteractive = true; typeName = L"Laser Emitor"; }
					}
				}
				else if (m_gameType == Mga3GameType::Laser) {
					const auto& lcfg = m_canvas->GetLaserConfig();
					if (rawId >= 0 && rawId < (int)lcfg.ontopMap.size()) {
						tileId = lcfg.ontopMap[rawId];
						if (rawId < (int)lcfg.ontopFx.size()) fx = lcfg.ontopFx[rawId];
						else if (rawId < (int)(sizeof(LaserLogic::ONTOPFX) / sizeof(int))) fx = LaserLogic::ONTOPFX[rawId];

						if (IsLaserInvalidUsedTargetOntop(rawId)) { isInteractive = true; typeName = wxString::Format(L"NEAKTIVNÍ Cíl/Tlačítko (Ontop #%d)", rawId + 1); }
						else if (IsLaserInvalidOpenDoorOntop(rawId)) { isInteractive = true; typeName = wxString::Format(L"NEFUNKČNÍ Otevřené Dveře (Ontop #%d)", rawId + 1); }
						else if (fx == 10) { isInteractive = true; typeName = wxString::Format(L"Tlačítko (Ontop #%d)", rawId + 1); }
						else if (fx == 11) { isInteractive = true; typeName = wxString::Format(L"Laser Cíl (Ontop #%d)", rawId + 1); }
						else if (fx == 14) { isInteractive = true; typeName = wxString::Format(L"Zrcadlo (Ontop #%d)", rawId + 1); }
						else if (fx == 17) { isInteractive = true; typeName = wxString::Format(L"Dveře Zavřené (Ontop #%d)", rawId + 1); }
						else if (fx == 13) { isInteractive = true; typeName = wxString::Format(L"Laser Emitor (Ontop #%d)", rawId + 1); }
					}
				}

				int assignedRank = -1;
				if (isTrigger) { assignedRank = triggerRankCounter++; isInteractive = true; }

				if (isInteractive) {
					Mga3ActiveEntityItem item;
					item.x = tx; item.y = ty; item.ontopChar = c;
					item.tileId = tileId; item.fx = fx; item.triggerRank = assignedRank;
					item.label = (assignedRank >= 0)
						? wxString::Format(L"[IN:%d] %s na [%d, %d]", assignedRank, typeName.c_str(), tx, ty)
						: wxString::Format(L"[Objekt] %s na [%d, %d]", typeName.c_str(), tx, ty);
					m_activeEntities.push_back(item);
				}
			}
		}
	}

	if (m_activeEntities.empty()) {
		m_panel->ChC_ActiveEntite->Append(L"--- Žádné aktivní entity na mapě ---");
		m_panel->ChC_ActiveEntite->SetSelection(0);
		m_panel->LstB_LinksPointsList->Clear();
		m_panel->SpnCtrl_TargetX->SetValue(0);
		m_panel->SpnCtrl_TargetY->SetValue(0);
		m_isUpdatingUI = prevUpdating;
		return;
	}

	for (size_t i = 0; i < m_activeEntities.size(); ++i) m_panel->ChC_ActiveEntite->Append(m_activeEntities[i].label);

	if (m_selectedEntityIdx < 0 || m_selectedEntityIdx >= (int)m_activeEntities.size()) m_selectedEntityIdx = 0;
	m_panel->ChC_ActiveEntite->SetSelection(m_selectedEntityIdx);

	const auto& selEnt = m_activeEntities[m_selectedEntityIdx];
	auto* links = GetActiveLinksMap();
	if (selEnt.triggerRank >= 0 && links && links->count(selEnt.triggerRank)) {
		m_panel->SpnCtrl_TargetX->Enable(true); m_panel->SpnCtrl_TargetY->Enable(true);
		m_panel->SpnCtrl_TargetX->SetValue((*links)[selEnt.triggerRank].first);
		m_panel->SpnCtrl_TargetY->SetValue((*links)[selEnt.triggerRank].second);
	}
	else {
		m_panel->SpnCtrl_TargetX->Enable(selEnt.triggerRank >= 0);
		m_panel->SpnCtrl_TargetY->Enable(selEnt.triggerRank >= 0);
		m_panel->SpnCtrl_TargetX->SetValue(selEnt.x);
		m_panel->SpnCtrl_TargetY->SetValue(selEnt.y);
	}

	RefreshLinkPointsListBox();
	m_isUpdatingUI = prevUpdating;
}

void MiniGameAssembly3Editor::RefreshLinkPointsListBox() {
	if (!m_panel || !m_panel->LstB_LinksPointsList) return;
	m_panel->LstB_LinksPointsList->Clear();
	m_linkListCoords.clear();

	if (m_selectedEntityIdx < 0 || m_selectedEntityIdx >= (int)m_activeEntities.size()) return;

	const auto& selEnt = m_activeEntities[m_selectedEntityIdx];
	auto* links = GetActiveLinksMap();

	m_panel->LstB_LinksPointsList->Append(wxString::Format(L"VYBRÁNO: %s", selEnt.label.c_str()));
	m_linkListCoords.push_back(wxPoint(selEnt.x, selEnt.y));

	// Outgoing link controlled by this trigger
	if (selEnt.triggerRank >= 0) {
		if (links && links->count(selEnt.triggerRank)) {
			auto dst = (*links)[selEnt.triggerRank];
			if (dst.first > 0 || dst.second > 0) {
				int dstEntIdx = FindActiveEntityAt(dst.first, dst.second);
				wxString dstName = (dstEntIdx >= 0) ? m_activeEntities[dstEntIdx].label : wxString::Format(L"Buňka [%d, %d]", dst.first, dst.second);
				m_panel->LstB_LinksPointsList->Append(wxString::Format(L"  -> OVLÁDÁ (ontop_data2_%d): %s", selEnt.triggerRank, dstName.c_str()));
				m_linkListCoords.push_back(wxPoint(dst.first, dst.second));
			}
			else {
				m_panel->LstB_LinksPointsList->Append(wxString::Format(L"  -> OVLÁDÁ (ontop_data2_%d): [Nenapojeno (0,0)]", selEnt.triggerRank));
				m_linkListCoords.push_back(wxPoint(selEnt.x, selEnt.y));
			}
		}
		else {
			m_panel->LstB_LinksPointsList->Append(wxString::Format(L"  -> OVLÁDÁ (ontop_data2_%d): [Nenapojeno]", selEnt.triggerRank));
			m_linkListCoords.push_back(wxPoint(selEnt.x, selEnt.y));
		}
	}

	// Incoming links targeting this cell
	if (links) {
		for (const auto& ent : m_activeEntities) {
			if (ent.triggerRank >= 0 && links->count(ent.triggerRank)) {
				auto dst = (*links)[ent.triggerRank];
				if (dst.first == selEnt.x && dst.second == selEnt.y) {
					m_panel->LstB_LinksPointsList->Append(wxString::Format(L"  <- VSTUP Z (ontop_data2_%d): %s", ent.triggerRank, ent.label.c_str()));
					m_linkListCoords.push_back(wxPoint(ent.x, ent.y));
				}
			}
		}
	}
}

// ============================================================================
// Content Browser Population & Grid Editing Helpers
// ============================================================================

void MiniGameAssembly3Editor::PopulateContentBrowser() {
	if (!m_contentBrowser || !m_canvas) return;
	m_contentBrowser->DeleteAllItems();
	m_paletteItems.clear();
	if (m_activeLayer == 3) return;

	const std::vector<wxBitmap>* mainBmps = nullptr;
	const std::vector<wxBitmap>* ontopBmps = nullptr;
	const std::vector<wxBitmap>* heroBmps = nullptr;
	int gfxIn0 = 6, gfxWall0 = 28, gfxWalls = 22, heroFrame = 44;
	std::vector<int> ontopMap;

	if (m_gameType == Mga3GameType::Laser) {
		mainBmps = &m_canvas->GetLaserMainBmps();
		ontopBmps = &m_canvas->GetLaserOntopBmps();
		heroBmps = &m_canvas->GetLaserModule().creatureGfxBmps;
		const auto& cfg = m_canvas->GetLaserConfig();
		gfxIn0 = cfg.gfxIn0; gfxWall0 = cfg.gfxWall0; gfxWalls = cfg.gfxWalls;
		ontopMap = cfg.ontopMap; heroFrame = 44;
	}
	else if (m_gameType == Mga3GameType::Soko) {
		mainBmps = &m_canvas->GetSokoMainBmps();
		ontopBmps = &m_canvas->GetSokoOntopBmps();
		heroBmps = &m_canvas->GetSokoModule().creatureGfxBmps;
		const auto& cfg = m_canvas->GetSokoConfig();
		gfxIn0 = cfg.gfxIn0; gfxWall0 = cfg.gfxWall0; gfxWalls = 22;
		ontopMap = cfg.ontopMap; heroFrame = 44;
	}
	else if (m_gameType == Mga3GameType::Worm) {
		mainBmps = &m_canvas->GetWormMainBmps();
		ontopBmps = &m_canvas->GetWormOntopBmps();
		heroBmps = &m_canvas->GetWormKeyBmps();
		const auto& cfg = m_canvas->GetWormConfig();
		gfxIn0 = cfg.gfxIn0; gfxWall0 = cfg.gfxWall0; gfxWalls = 6;
		ontopMap = cfg.gfxOntop0; heroFrame = 7;
	}

	wxImageList* imgList = new wxImageList(64, 64, true);

	auto makeThumb = [](const wxBitmap& bmp) -> wxBitmap {
		if (!bmp.IsOk()) {
			wxImage empty(64, 64); empty.SetRGB(wxRect(0, 0, 64, 64), 45, 45, 45);
			return wxBitmap(empty);
		}
		wxImage img = bmp.ConvertToImage();
		if (!img.HasAlpha()) img.InitAlpha();
		int w = img.GetWidth(), h = img.GetHeight();
		float sc = std::min(64.0f / w, 64.0f / h);
		if (sc > 1.0f) sc = 1.0f;
		int nw = std::max(1, (int)(w * sc)), nh = std::max(1, (int)(h * sc));
		wxImage scaled = (sc < 1.0f) ? img.Scale(nw, nh, wxIMAGE_QUALITY_NEAREST) : img;
		wxImage canvasImg(64, 64, true);
		canvasImg.InitAlpha();
		memset(canvasImg.GetAlpha(), 0, 64 * 64);
		canvasImg.Paste(scaled, (64 - nw) / 2, (64 - nh) / 2);
		return wxBitmap(canvasImg);
		};

	if (m_activeLayer == 0 && mainBmps) {
		m_paletteItems.push_back({ 0, '1', gfxIn0, L"['1'] Podlaha (Chodba)" });
		imgList->Add(makeThumb(mainBmps->size() > (size_t)gfxIn0 ? (*mainBmps)[gfxIn0] : wxNullBitmap));

		for (int w = 0; w < gfxWalls; ++w) {
			char ch = (char)('2' + w);
			int fr = gfxWall0 + w;
			if ((m_gameType == Mga3GameType::Soko || m_gameType == Mga3GameType::Laser) && ch == ';') ch = '~';
			m_paletteItems.push_back({ 0, ch, fr, wxString::Format(L"['%c'] Zeď #%d (Frame %d)", ch, w + 1, fr) });
			imgList->Add(makeThumb(mainBmps->size() > (size_t)fr ? (*mainBmps)[fr] : wxNullBitmap));
		}

		if (m_gameType == Mga3GameType::Soko) {
			int w1 = m_canvas->GetSokoConfig().gfxWall1;
			m_paletteItems.push_back({ 0, '~', w1, wxString::Format(L"['~'] Speciální zeď (Frame %d)", w1) });
			imgList->Add(makeThumb(mainBmps->size() > (size_t)w1 ? (*mainBmps)[w1] : wxNullBitmap));

			for (int ex = 0; ex < 4; ++ex) {
				int fr = 50 + ex;
				char ch = (char)('2' + (fr - gfxWall0));
				m_paletteItems.push_back({ 0, ch, fr, wxString::Format(L"['%c'] Cíl / Finish #%d (Frame %d)", ch, ex + 1, fr) });
				imgList->Add(makeThumb(mainBmps->size() > (size_t)fr ? (*mainBmps)[fr] : wxNullBitmap));
			}
		}
		else if (m_gameType == Mga3GameType::Laser) {
			int exitFr = 39;
			m_paletteItems.push_back({ 0, '=', exitFr, L"['='] Exit Brána" });
			imgList->Add(makeThumb(mainBmps->size() > (size_t)exitFr ? (*mainBmps)[exitFr] : wxNullBitmap));
		}
	}
	else if (m_activeLayer == 1 && ontopBmps) {
		static const wchar_t* wormOntopNames[7] = {
			L"Budík (+15s čas)", L"Hruška (Zkrátí ocas -1)", L"Jablko (Zkrátí ocas -2)",
			L"Třešně (Zkrátí ocas -3)", L"Kytka 1 (Dekorace)", L"Kytka 2 (Dekorace)", L"Jídlo HAM (Cíl úrovně)"
		};
		for (size_t i = 0; i < ontopMap.size(); ++i) {
			char ch = (char)('1' + i);
			if (m_gameType == Mga3GameType::Laser && ch == ';') ch = '~';
			int fr = ontopMap[i];
			wxString itemLabel = wxString::Format(L"['%c'] Ontop #%d (Fr %d)", ch, (int)i + 1, fr);
			if (m_gameType == Mga3GameType::Laser) {
				if (IsLaserInvalidOpenDoorOntop((int)i)) itemLabel = wxString::Format(L"[NEFUNKČNÍ DVEŘE '%c'] Ontop #%d (Fr %d)", ch, (int)i + 1, fr);
				else if (IsLaserInvalidUsedTargetOntop((int)i)) itemLabel = wxString::Format(L"[NEAKTIVNÍ '%c'] Ontop #%d (Fr %d)", ch, (int)i + 1, fr);
			}
			else if (m_gameType == Mga3GameType::Worm && i < 7) {
				itemLabel = wxString::Format(L"['%c'] %s (Fr %d)", ch, wormOntopNames[i], fr);
			}
			m_paletteItems.push_back({ 1, ch, fr, itemLabel });
			imgList->Add(makeThumb((fr >= 0 && (size_t)fr < ontopBmps->size()) ? (*ontopBmps)[fr] : wxNullBitmap));
		}
	}
	else if (m_activeLayer == 2 && heroBmps) {
		wxString heroLabel = (m_gameType == Mga3GameType::Worm) ? L"[Housenka] Startovní pozice (plr_pos)" : L"[Hráč] Startovní pozice (plr_pos)";
		m_paletteItems.push_back({ 2, 'P', heroFrame, heroLabel });
		imgList->Add(makeThumb((heroFrame >= 0 && (size_t)heroFrame < heroBmps->size()) ? (*heroBmps)[heroFrame] : wxNullBitmap));
	}

	m_contentBrowser->AssignImageList(imgList, wxIMAGE_LIST_NORMAL);
	for (size_t i = 0; i < m_paletteItems.size(); ++i) {
		wxListItem item; item.SetId((long)i); item.SetImage((int)i); item.SetText(m_paletteItems[i].label);
		m_contentBrowser->InsertItem(item);
	}
	SyncContentBrowserSelection();
}

void MiniGameAssembly3Editor::OnContentBrowserItemSelected(long itemIndex) {
	if (m_isUpdatingUI || itemIndex < 0 || itemIndex >= (long)m_paletteItems.size()) return;
	const auto& item = m_paletteItems[itemIndex];
	if (item.layer == 0) {
		m_selectedGroundChar = item.iniChar;
		if (m_canvas->GetMga3ToolMode() == 0 || m_canvas->GetMga3ToolMode() == 6) {
			m_canvas->SetMga3ToolMode(0);
		}
	}
	else if (item.layer == 1) {
		if (m_gameType == Mga3GameType::Laser) {
			int rawIdx = GetLaserOntopRawIndex(item.iniChar);
			int ontopNum = rawIdx + 1;
			if (IsLaserInvalidOpenDoorOntop(rawIdx)) {
				wxMessageBox(
					wxString::Format(
						L"POZOR: Vybraný objekt Ontop #%d (Frame ID %d, znak '%c') je pouze animační stav otevřených dveří (ONTOPFX=0) a NEBUDE ve hře fungovat jako dveře!\n\n"
						L"Pro funkční dveře vyberte Ontop #34 až #41 (znaky 'R' až 'Y').",
						ontopNum, item.gfxFrame, item.iniChar),
					L"Upozornění – tento obrázek nebude fungovat jako dveře",
					wxOK | wxICON_WARNING);
			}
			else if (IsLaserInvalidUsedTargetOntop(rawIdx)) {
				wxMessageBox(
					wxString::Format(
						L"POZOR: Vybraný objekt Ontop #%d (Frame ID %d, znak '%c') je již použitý/neaktivní stav (ONTOPEDIT=2) a NEBUDE ve hře fungovat jako cíl ani tlačítko!\n\n"
						L"Pro funkční spouštěče vyberte:\n"
						L"• Ontop #1 (znak '1') pro Tlačítko\n"
						L"• Ontop #3, #5, #7, #9 (znaky '3', '5', '7', '9') pro Laser Cíle.",
						ontopNum, item.gfxFrame, item.iniChar),
					L"Upozornění – neaktivní cíl / tlačítko",
					wxOK | wxICON_WARNING);
			}
		}

		m_selectedOntopChar = item.iniChar;
		if (m_canvas->GetMga3ToolMode() == 0 || m_canvas->GetMga3ToolMode() == 6) m_canvas->SetMga3ToolMode(1);
	}
	else if (item.layer == 2) {
		SetToolMode(6);
		return;
	}
	m_panel->TxtCtrl_Ini->SetValue(wxString::Format("'%c' (ASCII %d -> Frame %d)", item.iniChar, (int)item.iniChar, item.gfxFrame));
	m_panel->Txt_OnTopTitle->SetLabel(wxString::Format(L"Vybráno: %s", item.label.c_str()));
}

char MiniGameAssembly3Editor::GetCellChar(int layer, int gX, int gY) {
	if (gX < 0 || gY < 0 || gX >= 100 || gY >= 80) return '0';
	auto* mp = (layer == 0) ? GetActiveLinesMap() : GetActiveOntopMap();
	if (!mp) return '0';
	auto it = mp->find(gY);
	if (it == mp->end() || gX >= (int)it->second.length()) return '0';
	return it->second[gX];
}

void MiniGameAssembly3Editor::SetCellChar(int layer, int gX, int gY, char ch) {
	if (gX < 0 || gY < 0 || gX >= 100 || gY >= 80) return;
	if ((unsigned char)ch < '0') ch = (layer == 0) ? '1' : '0';
	if (ch == ';') ch = '~';
	auto* mp = (layer == 0) ? GetActiveLinesMap() : GetActiveOntopMap();
	if (!mp) return;
	if (mp->find(gY) == mp->end()) (*mp)[gY] = std::string(100, '0');
	if ((int)(*mp)[gY].length() <= gX) (*mp)[gY].resize(100, '0');
	(*mp)[gY][gX] = ch;
}

bool MiniGameAssembly3Editor::IsValidSokoFloor(int gX, int gY) {
	char c = GetCellChar(0, gX, gY);
	if (c == '0' || c == ' ') return false;
	if (c == '1' || (unsigned char)c < '0') return true;
	if (m_gameType == Mga3GameType::Soko) {
		const auto& scfg = m_canvas->GetSokoConfig();
		int tileId = (c == '~') ? scfg.gfxWall1 : (c - '2') + scfg.gfxWall0;
		return (tileId >= 0 && tileId <= 27);
	}
	return (c == '1');
}

bool MiniGameAssembly3Editor::IsValidSokoWall(int gX, int gY) {
	char c = GetCellChar(0, gX, gY);
	if (c <= '1') return false;
	if (m_gameType == Mga3GameType::Soko) {
		const auto& scfg = m_canvas->GetSokoConfig();
		int tileId = (c == '~') ? scfg.gfxWall1 : (c - '2') + scfg.gfxWall0;
		return (tileId >= 28 && tileId <= 49);
	}
	return (c >= '2');
}

bool MiniGameAssembly3Editor::CanPlaceSokoOntopAt(char ontopChar, int gX, int gY, wxString* outReason) {
	if (ontopChar == '0' || m_gameType != Mga3GameType::Soko) return true;
	if (IsAndBlockChar(ontopChar)) return true;

	int oneBasedId = (ontopChar - '1') + 1;
	bool isWallAllowed = (oneBasedId >= 20 && oneBasedId <= 23) || (oneBasedId >= 56 && oneBasedId <= 83);
	if (isWallAllowed) {
		if (IsValidSokoWall(gX, gY) || IsValidSokoFloor(gX, gY)) return true;
		if (outReason) *outReason = L"Tento ontop objekt lze umístit pouze na zeď nebo podlahu!";
		return false;
	}
	if (IsValidSokoFloor(gX, gY)) return true;
	if (outReason) *outReason = L"Tento Ontop objekt lze umístit pouze na průchozí podlahu ('1')!";
	return false;
}

bool MiniGameAssembly3Editor::IsAndBlockChar(char ontopChar) const {
	if (m_gameType != Mga3GameType::Soko || ontopChar <= '0') return false;
	int rawId = ontopChar - '1';
	const auto& scfg = m_canvas->GetSokoConfig();
	return (rawId >= 0 && rawId < (int)scfg.ontopMap.size() && scfg.ontopMap[rawId] == 132);
}

bool MiniGameAssembly3Editor::IsTriggerOntopChar(char ontopChar) const {
	if (ontopChar <= '0' || !m_canvas) return false;
	if (m_gameType == Mga3GameType::Soko) {
		int rawId = ontopChar - '1';
		const auto& scfg = m_canvas->GetSokoConfig();
		if (rawId >= 0 && rawId < (int)scfg.ontopMap.size()) {
			int tileId = scfg.ontopMap[rawId];
			return (tileId >= 128 && tileId <= 132);
		}
	}
	else if (m_gameType == Mga3GameType::Laser) {
		return (ontopChar == '1' || ontopChar == '3' || ontopChar == '5' || ontopChar == '7' || ontopChar == '9');
	}
	return false;
}

// Captures existing trigger links keyed by source (x, y) coordinate before modifying the ontop grid.
std::map<std::pair<int, int>, std::pair<int, int>> MiniGameAssembly3Editor::CaptureCoordinateLinks() {
	std::map<std::pair<int, int>, std::pair<int, int>> coordLinks;
	auto* ontop = GetActiveOntopMap();
	auto* links = GetActiveLinksMap();
	if (!ontop || !links) return coordLinks;

	int triggerRank = 0;
	for (int ty = 0; ty < 80; ++ty) {
		auto it = ontop->find(ty);
		if (it == ontop->end()) continue;
		const std::string& rowStr = it->second;
		for (int tx = 0; tx < (int)rowStr.length(); ++tx) {
			if (IsTriggerOntopChar(rowStr[tx])) {
				if (links->count(triggerRank)) {
					auto dst = (*links)[triggerRank];
					if (dst.first > 0 || dst.second > 0) coordLinks[{tx, ty}] = dst;
				}
				triggerRank++;
			}
		}
	}
	return coordLinks;
}

// Rebuilds sequential ontop_data2_N indices in scanline order (Y=0..79, X=0..99) from saved coordinates.
void MiniGameAssembly3Editor::RebuildSequentialLinksFromCoords(const std::map<std::pair<int, int>, std::pair<int, int>>& coordLinks) {
	auto* ontop = GetActiveOntopMap();
	auto* links = GetActiveLinksMap();
	if (!ontop || !links) return;

	links->clear();
	int newRank = 0;
	for (int ty = 0; ty < 80; ++ty) {
		auto it = ontop->find(ty);
		if (it == ontop->end()) continue;
		const std::string& rowStr = it->second;
		for (int tx = 0; tx < (int)rowStr.length(); ++tx) {
			if (IsTriggerOntopChar(rowStr[tx])) {
				auto found = coordLinks.find({ tx, ty });
				if (found != coordLinks.end()) {
					int dstX = found->second.first, dstY = found->second.second;
					if ((dstX > 0 || dstY > 0) && GetCellChar(1, dstX, dstY) > '0') (*links)[newRank] = { dstX, dstY };
					else if (m_gameType == Mga3GameType::Laser) (*links)[newRank] = { 0, 0 };
				}
				else if (m_gameType == Mga3GameType::Laser) {
					(*links)[newRank] = { 0, 0 };
				}
				newRank++;
			}
		}
	}
}

void MiniGameAssembly3Editor::ApplyAutoEdgesAround(int cx, int cy, int w, int h) {
	(void)cx; (void)cy; (void)w; (void)h;
}

// ============================================================================
// Brush, Rect, Flood Fill & Canvas Interaction
// ============================================================================

void MiniGameAssembly3Editor::PaintBrushAt(int gX, int gY, bool erase) {
	int bw = m_panel->SpnCtrl_XSizeBrush->GetValue();
	int bh = m_panel->SpnCtrl_YSizeBrush->GetValue();

	char targetChar = erase ? '0' : ((m_activeLayer == 0) ? m_selectedGroundChar : m_selectedOntopChar);

	std::map<std::pair<int, int>, std::pair<int, int>> savedCoordLinks;
	if (m_activeLayer == 1) savedCoordLinks = CaptureCoordinateLinks();

	int maxCols = (m_gameType == Mga3GameType::Worm) ? 25 : 100;
	int maxRows = (m_gameType == Mga3GameType::Worm) ? 19 : 80;

	for (int dy = 0; dy < bh; ++dy) {
		for (int dx = 0; dx < bw; ++dx) {
			int tx = gX + dx, ty = gY + dy;
			if (tx < 0 || ty < 0 || tx >= maxCols || ty >= maxRows) continue;

			if (m_activeLayer == 1 && targetChar != '0' && m_gameType == Mga3GameType::Soko) {
				wxString reason;
				if (!CanPlaceSokoOntopAt(targetChar, tx, ty, &reason)) {
					if (m_statusBar && !reason.IsEmpty()) m_statusBar->SetStatusText(reason);
					continue;
				}
			}

			if (m_activeLayer == 1 && GetCellChar(1, tx, ty) != targetChar) savedCoordLinks.erase({ tx, ty });

			SetCellChar(m_activeLayer, tx, ty, targetChar);

			// Worm collectibles require walkable floor ('1') underneath
			if (m_activeLayer == 1 && m_gameType == Mga3GameType::Worm && targetChar > '0' && GetCellChar(0, tx, ty) != '1') {
				SetCellChar(0, tx, ty, '1');
			}

			// Laser targets require walkable floor ('1') underneath so the beam can enter
			if (m_activeLayer == 1 && m_gameType == Mga3GameType::Laser &&
				(targetChar == '3' || targetChar == '5' || targetChar == '7' || targetChar == '9')) {
				char groundUnder = GetCellChar(0, tx, ty);
				if (groundUnder != '0' && groundUnder != '1') SetCellChar(0, tx, ty, '1');
			}
		}
	}

	if (m_activeLayer == 1) RebuildSequentialLinksFromCoords(savedCoordLinks);
	RecomputeWallShadowsAndLights();
	MarkDirty();
}

void MiniGameAssembly3Editor::PaintRectAt(int x1, int y1, int x2, int y2) {
	int maxCol = (m_gameType == Mga3GameType::Worm) ? 24 : 99;
	int maxRow = (m_gameType == Mga3GameType::Worm) ? 18 : 79;
	int startX = std::max(0, std::min(x1, x2)), endX = std::min(maxCol, std::max(x1, x2));
	int startY = std::max(0, std::min(y1, y2)), endY = std::min(maxRow, std::max(y1, y2));

	char targetChar = (m_activeLayer == 0) ? m_selectedGroundChar : m_selectedOntopChar;

	std::map<std::pair<int, int>, std::pair<int, int>> savedCoordLinks;
	if (m_activeLayer == 1) savedCoordLinks = CaptureCoordinateLinks();

	for (int y = startY; y <= endY; ++y) {
		for (int x = startX; x <= endX; ++x) {
			if (m_activeLayer == 1 && targetChar != '0' && m_gameType == Mga3GameType::Soko && !CanPlaceSokoOntopAt(targetChar, x, y)) continue;
			if (m_activeLayer == 1 && GetCellChar(1, x, y) != targetChar) savedCoordLinks.erase({ x, y });
			SetCellChar(m_activeLayer, x, y, targetChar);
		}
	}

	if (m_activeLayer == 1) { RebuildSequentialLinksFromCoords(savedCoordLinks); PopulateLinksUI(); }
	RecomputeWallShadowsAndLights();
	MarkDirty();
}

void MiniGameAssembly3Editor::RecomputeWallShadowsAndLights() {
	if (m_canvas) m_canvas->Refresh(false);
}

void MiniGameAssembly3Editor::FloodFillAt(int layer, int startX, int startY, char replacementChar) {
	char targetChar = GetCellChar(layer, startX, startY);
	if (targetChar == replacementChar) return;
	if (layer == 1 && m_gameType == Mga3GameType::Soko && replacementChar != '0' && !CanPlaceSokoOntopAt(replacementChar, startX, startY)) return;

	std::map<std::pair<int, int>, std::pair<int, int>> savedCoordLinks;
	if (layer == 1) { savedCoordLinks = CaptureCoordinateLinks(); savedCoordLinks.erase({ startX, startY }); }

	std::queue<wxPoint> q;
	q.push(wxPoint(startX, startY));
	SetCellChar(layer, startX, startY, replacementChar);

	const int dx[4] = { 1, -1, 0, 0 }, dy[4] = { 0, 0, 1, -1 };
	int maxCols = (m_gameType == Mga3GameType::Worm) ? 25 : 100;
	int maxRows = (m_gameType == Mga3GameType::Worm) ? 19 : 80;

	int safetyCount = 0;
	while (!q.empty() && safetyCount < 8000) {
		wxPoint pt = q.front(); q.pop();
		safetyCount++;

		for (int d = 0; d < 4; ++d) {
			int nx = pt.x + dx[d], ny = pt.y + dy[d];
			if (nx >= 0 && nx < maxCols && ny >= 0 && ny < maxRows && GetCellChar(layer, nx, ny) == targetChar) {
				if (layer == 1 && m_gameType == Mga3GameType::Soko && replacementChar != '0' && !CanPlaceSokoOntopAt(replacementChar, nx, ny)) continue;
				if (layer == 1) savedCoordLinks.erase({ nx, ny });
				SetCellChar(layer, nx, ny, replacementChar);
				q.push(wxPoint(nx, ny));
			}
		}
	}

	if (layer == 1) { RebuildSequentialLinksFromCoords(savedCoordLinks); PopulateLinksUI(); }
	RecomputeWallShadowsAndLights();
	MarkDirty();
}

void MiniGameAssembly3Editor::OnCanvasAction(int gX, int gY, float worldX, float worldY, bool isRightClick, bool isDrag) {
	if (!m_canvas || gX < 0 || gY < 0 || gX >= 100 || gY >= 80) return;

	if (isRightClick && !isDrag) {
		if (m_isDrawingLink) {
			CancelLinkDrawing();
			if (m_statusBar) m_statusBar->SetStatusText(L"Spojování vazby zrušeno.");
			m_canvas->Refresh(false);
			return;
		}
		SetActiveSelectedInspectorItem("none");
		if (m_contentBrowser) {
			bool prevUpd = m_isUpdatingUI;
			m_isUpdatingUI = true;
			for (int i = 0; i < m_contentBrowser->GetItemCount(); ++i) {
				if (m_contentBrowser->GetItemState(i, wxLIST_STATE_SELECTED)) {
					m_contentBrowser->SetItemState(i, 0, wxLIST_STATE_SELECTED | wxLIST_STATE_FOCUSED);
				}
			}
			m_isUpdatingUI = prevUpd;
		}
		if (m_statusBar) m_statusBar->SetStatusText(L"Výběr buňky zrušen.");
		m_canvas->Refresh(false);
		return;
	}

	if (!isDrag) {
		m_strokeBeforeSnapshot = CaptureSnapshot();
		m_hasStrokeSnapshot = true;
		m_dragStartCell = wxPoint(gX, gY);
	}

	int tool = m_canvas->GetMga3ToolMode();

	// Layer 3 / Tools 7, 8, 9: Two-click logic link creation
	if (m_activeLayer == 3 || tool == 7 || tool == 8 || tool == 9) {
		if (isDrag) return;

		auto savedCoordLinks = CaptureCoordinateLinks();
		RebuildSequentialLinksFromCoords(savedCoordLinks);
		PopulateLinksUI();

		auto* links = GetActiveLinksMap();
		if (!links) return;

		int clickedEntIdx = FindActiveEntityAt(gX, gY);

		if ((!m_subLinkToolsEnabled || tool == 0) && !m_isDrawingLink) {
			if (clickedEntIdx >= 0) {
				m_selectedEntityIdx = clickedEntIdx;
				const auto& ent = m_activeEntities[clickedEntIdx];
				if (ent.triggerRank >= 0) SetActiveSelectedInspectorItem("teleport_" + std::to_string(ent.triggerRank));
				else SetActiveSelectedInspectorItem(wxString::Format("tile_%d_%d", gX, gY).ToStdString());
				PopulateLinksUI();
				if (m_statusBar) m_statusBar->SetStatusText(wxString::Format(L"Vybrána entita %s. Klikněte na 'Přidat vazbu' pro propojení!", ent.label.c_str()));
				m_canvas->Refresh(false);
			}
			m_hasStrokeSnapshot = false;
			return;
		}

		if (!m_isDrawingLink) {
			if (clickedEntIdx < 0) {
				char rawCellChar = GetCellChar(1, gX, gY);
				if (m_gameType == Mga3GameType::Laser && rawCellChar > '0') {
					int rawIdx = GetLaserOntopRawIndex(rawCellChar);
					if (IsLaserInvalidUsedTargetOntop(rawIdx) || IsLaserInvalidOpenDoorOntop(rawIdx)) {
						wxMessageBox(wxString::Format(L"Tento objekt (Ontop #%d, znak '%c') je neaktivní stav a nelze z něj vytvořit vazbu!", rawIdx + 1, rawCellChar),
							L"Neplatný objekt", wxOK | wxICON_WARNING);
						m_hasStrokeSnapshot = false;
						return;
					}
				}
				if (m_statusBar) m_statusBar->SetStatusText(L"Klikněte na aktivní spouštěč (Cíl, Tlačítko nebo Hradlo AND) pro zahájení vazby!");
				m_hasStrokeSnapshot = false;
				return;
			}

			const auto& srcEnt = m_activeEntities[clickedEntIdx];
			// Auto-switch Laser link mode based on whether a Button ('1') or Target ('3','5','7','9') was clicked
			if (m_gameType == Mga3GameType::Laser && srcEnt.triggerRank >= 0) {
				if (srcEnt.ontopChar == '1' && m_linkConnectionMode != 1) {
					m_linkConnectionMode = 1;
					if (m_panel->ChC_LinkModes) m_panel->ChC_LinkModes->SetSelection(1);
					m_canvas->SetMga3ToolMode(9);
				}
				else if ((srcEnt.ontopChar == '3' || srcEnt.ontopChar == '5' || srcEnt.ontopChar == '7' || srcEnt.ontopChar == '9') && m_linkConnectionMode != 0) {
					m_linkConnectionMode = 0;
					if (m_panel->ChC_LinkModes) m_panel->ChC_LinkModes->SetSelection(0);
					m_canvas->SetMga3ToolMode(8);
				}
			}

			wxString err;
			if (!ValidateLinkSource(srcEnt, err)) {
				if (m_statusBar) m_statusBar->SetStatusText(err);
				wxMessageBox(err, L"Neplatný zdroj vazby", wxOK | wxICON_WARNING);
				m_hasStrokeSnapshot = false;
				return;
			}

			m_selectedEntityIdx = clickedEntIdx;
			m_isDrawingLink = true;
			m_linkSourceCell = wxPoint(srcEnt.x, srcEnt.y);
			m_linkSourceTriggerRank = srcEnt.triggerRank;

			m_canvas->GetSokoModule().isDrawingLink = true;
			m_canvas->GetSokoModule().linkPreviewStart = wxPoint(srcEnt.x, srcEnt.y);
			m_canvas->GetSokoModule().linkPreviewEnd = wxPoint(gX, gY);

			m_canvas->GetLaserModule().isDrawingLink = true;
			m_canvas->GetLaserModule().linkPreviewStart = wxPoint(srcEnt.x, srcEnt.y);
			m_canvas->GetLaserModule().linkPreviewEnd = wxPoint(gX, gY);

			SetActiveSelectedInspectorItem("teleport_" + std::to_string(srcEnt.triggerRank));
			PopulateLinksUI();
			if (m_statusBar) m_statusBar->SetStatusText(wxString::Format(L"Zdroj %s vybrán! Nyní klikněte na cílovou entitu. Pravé tlačítko = ukončit.", srcEnt.label.c_str()));
			m_hasStrokeSnapshot = false;
			m_canvas->Refresh(false);
		}
		else {
			if (m_selectedEntityIdx < 0 || m_selectedEntityIdx >= (int)m_activeEntities.size()) {
				CancelLinkDrawing();
				m_hasStrokeSnapshot = false;
				return;
			}

			const auto& srcEnt = m_activeEntities[m_selectedEntityIdx];
			wxString err;
			if (!ValidateLinkDestination(srcEnt, gX, gY, err)) {
				if (m_statusBar) m_statusBar->SetStatusText(err);
				wxMessageBox(err, L"Neplatný cíl vazby", wxOK | wxICON_WARNING);
				m_hasStrokeSnapshot = false;
				return;
			}

			(*links)[m_linkSourceTriggerRank] = { gX, gY };
			CancelLinkDrawing();
			PopulateLinksUI();
			MarkDirty();
			if (m_statusBar) m_statusBar->SetStatusText(wxString::Format(L"Vazba ontop_data2_%d úspěšně propojena do [%d, %d]!", m_linkSourceTriggerRank, gX, gY));
			m_canvas->Refresh(false);
		}
		return;
	}

	// Tool 0: Select
	if (tool == 0) {
		int maxCols = (m_gameType == Mga3GameType::Worm) ? 25 : 100;
		int maxRows = (m_gameType == Mga3GameType::Worm) ? 19 : 80;
		if (gX < 0 || gY < 0 || gX >= maxCols || gY >= maxRows) { m_hasStrokeSnapshot = false; return; }

		if (m_activeLayer == 0 || m_activeLayer == 1) {
			char picked = GetCellChar(m_activeLayer, gX, gY);
			if (picked != '0' && picked != ' ') {
				if (m_activeLayer == 0) m_selectedGroundChar = picked;
				else m_selectedOntopChar = picked;

				SetActiveSelectedInspectorItem(wxString::Format("tile_%d_%d", gX, gY).ToStdString());
				m_panel->TxtCtrl_Ini->SetValue(wxString::Format("'%c' (ASCII %d)", picked, (int)picked));
				SyncContentBrowserSelection();
				if (m_statusBar) m_statusBar->SetStatusText(wxString::Format(L"Vybrána buňka [%d, %d] (vrstva %d): znak '%c' (ASCII %d). Pravé tlačítko = zrušit výběr.", gX, gY, m_activeLayer, picked, (int)picked));
			}
			else {
				SetActiveSelectedInspectorItem("none");
				m_panel->TxtCtrl_Ini->SetValue(L"'0' (Prázdné)");
				if (m_contentBrowser) {
					bool prevUpd = m_isUpdatingUI; m_isUpdatingUI = true;
					for (int i = 0; i < m_contentBrowser->GetItemCount(); ++i) {
						if (m_contentBrowser->GetItemState(i, wxLIST_STATE_SELECTED)) m_contentBrowser->SetItemState(i, 0, wxLIST_STATE_SELECTED | wxLIST_STATE_FOCUSED);
					}
					m_isUpdatingUI = prevUpd;
				}
				if (m_statusBar) m_statusBar->SetStatusText(wxString::Format(L"Buňka [%d, %d] je ve vrstvě %d prázdná.", gX, gY, m_activeLayer));
			}
			m_hasStrokeSnapshot = false;
			m_canvas->Refresh(false);
			return;
		}
		else if (m_activeLayer == 2) {
			int curPx, curPy, curDir;
			GetActivePlayerInfo(curPx, curPy, curDir);
			int tileW, tileH, cols, rows;
			m_canvas->GetActiveMga3GridInfo(tileW, tileH, cols, rows);

			if (!isDrag && std::hypot(worldX - curPx, worldY - curPy) < 25.0) {
				m_isDraggingPlayer = true;
				SetActiveSelectedInspectorItem("player");
				m_canvas->Refresh(false);
				return;
			}
			if (m_isDraggingPlayer || !isDrag) {
				if (m_gameType == Mga3GameType::Soko && !IsValidSokoFloor(gX, gY)) { m_hasStrokeSnapshot = false; return; }
				int px = m_canvas->IsMga3SnapEnabled() ? (gX * tileW + (tileW / 2)) : (int)worldX;
				int py = m_canvas->IsMga3SnapEnabled() ? (gY * tileH + (tileH / 2)) : (int)worldY;
				SetActivePlayerInfo(px, py, curDir);
				SetActiveSelectedInspectorItem("player");
				PopulateEntitiesUI();
				MarkDirty();
				m_canvas->Refresh(false);
			}
			return;
		}
	}

	// Layer 2 / Tool 6: Place / Move player
	if (m_activeLayer == 2 || tool == 6) {
		if (m_gameType == Mga3GameType::Soko && !IsValidSokoFloor(gX, gY)) {
			if (!isDrag && m_statusBar) m_statusBar->SetStatusText(L"Hráče lze umístit pouze na průchozí podlahu ('1')!");
			m_hasStrokeSnapshot = false;
			return;
		}
		int tileW, tileH, cols, rows;
		m_canvas->GetActiveMga3GridInfo(tileW, tileH, cols, rows);
		int px = m_canvas->IsMga3SnapEnabled() ? (gX * tileW + (tileW / 2)) : (int)worldX;
		int py = m_canvas->IsMga3SnapEnabled() ? (gY * tileH + (tileH / 2)) : (int)worldY;
		int oldX, oldY, oldDir;
		GetActivePlayerInfo(oldX, oldY, oldDir);
		SetActivePlayerInfo(px, py, oldDir);
		SetActiveSelectedInspectorItem("player");
		PopulateEntitiesUI();
		MarkDirty();
		return;
	}

	// Layer 0 & Layer 1 drawing tools (Brush, Eraser, Flood Fill, Eyedropper)
	if (tool == 1) { PaintBrushAt(gX, gY, false); if (m_activeLayer == 1) PopulateLinksUI(); }
	else if (tool == 2) { PaintBrushAt(gX, gY, true); if (m_activeLayer == 1) PopulateLinksUI(); }
	else if (tool == 3 && !isDrag) { FloodFillAt(m_activeLayer, gX, gY, (m_activeLayer == 0) ? m_selectedGroundChar : m_selectedOntopChar); }
	else if (tool == 5 && !isDrag) {
		char sampled = GetCellChar(m_activeLayer, gX, gY);
		if (sampled != '0') {
			if (m_activeLayer == 0) m_selectedGroundChar = sampled;
			else m_selectedOntopChar = sampled;
			m_panel->TxtCtrl_Ini->SetValue(wxString::Format("'%c' (ASCII %d)", sampled, (int)sampled));
			SyncContentBrowserSelection();
			SetToolMode(1);
		}
		m_hasStrokeSnapshot = false;
	}
}

void MiniGameAssembly3Editor::OnCanvasMouseUp(int gX, int gY, float worldX, float worldY) {
	(void)worldX; (void)worldY;
	m_isDraggingPlayer = false;
	if (!m_canvas) return;
	int tool = m_canvas->GetMga3ToolMode();

	if (tool == 4 && (m_activeLayer == 0 || m_activeLayer == 1) && m_dragStartCell.x >= 0) {
		PaintRectAt(m_dragStartCell.x, m_dragStartCell.y, gX, gY);
	}

	if (m_hasStrokeSnapshot) {
		m_hasStrokeSnapshot = false;
		Mga3LevelSnapshot afterSnap = CaptureSnapshot();

		std::string actionDesc = "Úprava mapy (Assembly 3)";
		if (m_activeLayer == 2 || tool == 6) actionDesc = "Posun hráče (Assembly 3)";
		else if (m_activeLayer == 3 || tool == 7 || tool == 8 || tool == 9) actionDesc = "Propojení vazby (Assembly 3)";
		else if (tool == 2) actionDesc = "Mazání dlaždic (Assembly 3)";
		else if (tool == 3) actionDesc = "Výplň oblasti (Assembly 3)";
		else if (tool == 4) actionDesc = "Obdélníková výplň (Assembly 3)";

		PushHistoryCommand(actionDesc, m_strokeBeforeSnapshot, afterSnap);
		if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
	}
	m_dragStartCell = wxPoint(-1, -1);
}

// ============================================================================
// Panel Event Bindings
// ============================================================================

void MiniGameAssembly3Editor::BindEvents() {
	if (!m_panel) return;

	m_panel->Btn_BackToRom->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) { ExitEditMode(); });
	if (m_panel->PG_FilesAndProperties) m_panel->PG_FilesAndProperties->Bind(wxEVT_PG_CHANGED, &MiniGameAssembly3Editor::OnEmbeddedPropertyChanged, this);

	// --- Level selection & CRUD ---
	m_panel->ChC_LevelSelect->Bind(wxEVT_CHOICE, [this](wxCommandEvent& e) {
		if (m_isUpdatingUI || !m_canvas) return;
		CancelLinkDrawing();
		int sel = e.GetSelection();
		if (sel != wxNOT_FOUND) {
			m_currentLevel = (int)(intptr_t)m_panel->ChC_LevelSelect->GetClientData(sel);
			if (m_gameType == Mga3GameType::Laser) m_canvas->SetLaserSelectedLevel(m_currentLevel);
			else if (m_gameType == Mga3GameType::Soko) m_canvas->SetSokoSelectedLevel(m_currentLevel);
			else if (m_gameType == Mga3GameType::Worm) m_canvas->SetWormSelectedLevel(m_currentLevel);
			RefreshUI();
			if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
			m_canvas->Refresh(false);
		}
		});

	if (m_panel->Btn_AddLevel) {
		m_panel->Btn_AddLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
			if (!m_canvas) return;
			if (m_gameType == Mga3GameType::Soko) {
				auto& cfg = m_canvas->GetSokoConfigMutable();
				int newId = cfg.levels.empty() ? 1 : (cfg.levels.rbegin()->first + 1);
				SokoLevel nl; nl.id = newId; nl.time = 100000; nl.plrX = 100; nl.plrY = 100; nl.plrDir = 1;
				for (int r = 0; r < 80; ++r) { nl.lines[r] = std::string(100, '0'); nl.ontop[r] = std::string(100, '0'); }
				cfg.levels[newId] = nl;
				cfg.numLevels = (int)cfg.levels.size(); cfg.extraParams["numlevels"] = std::to_string(cfg.numLevels);
				m_currentLevel = newId; m_canvas->SetSokoSelectedLevel(newId);
			}
			else if (m_gameType == Mga3GameType::Laser) {
				auto& cfg = m_canvas->GetLaserConfigMutable();
				int newId = cfg.levels.empty() ? 1 : (cfg.levels.rbegin()->first + 1);
				LaserLevel nl; nl.id = newId; nl.time = 100000; nl.plrX = 100; nl.plrY = 100; nl.plrDir = 1;
				for (int r = 0; r < 80; ++r) { nl.lines[r] = std::string(100, '0'); nl.ontop[r] = std::string(100, '0'); }
				cfg.levels[newId] = nl;
				cfg.numLevels = (int)cfg.levels.size(); cfg.extraParams["numlevels"] = std::to_string(cfg.numLevels);
				m_currentLevel = newId; m_canvas->SetLaserSelectedLevel(newId);
			}
			else if (m_gameType == Mga3GameType::Worm) {
				auto& cfg = m_canvas->GetWormConfigMutable();
				int newId = cfg.levels.empty() ? 1 : (cfg.levels.rbegin()->first + 1);
				WormLevel nl; nl.timeMs = 30000; nl.plrX = 400; nl.plrY = 304; nl.plrDir = 3;
				for (int r = 0; r < 80; ++r) { nl.lines[r] = std::string(100, '0'); nl.ontop[r] = std::string(100, '0'); }
				cfg.levels[newId] = nl;
				cfg.numLevels = (int)cfg.levels.size(); cfg.extraParams["numlevels"] = std::to_string(cfg.numLevels);
				m_currentLevel = newId; m_canvas->SetWormSelectedLevel(newId);
			}
			PopulateLevelChoice(); PopulateEmbeddedPropertyGrid(); RefreshUI(); MarkDirty();
			if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
			m_canvas->Refresh(false);
			});
	}

	if (m_panel->Btn_DuplicateLevel) {
		m_panel->Btn_DuplicateLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
			if (!m_canvas) return;
			if (m_gameType == Mga3GameType::Soko) {
				auto& cfg = m_canvas->GetSokoConfigMutable();
				if (!cfg.levels.count(m_currentLevel)) return;
				int newId = cfg.levels.rbegin()->first + 1;
				cfg.levels[newId] = cfg.levels[m_currentLevel]; cfg.levels[newId].id = newId;
				cfg.numLevels = (int)cfg.levels.size(); cfg.extraParams["numlevels"] = std::to_string(cfg.numLevels);
				m_currentLevel = newId; m_canvas->SetSokoSelectedLevel(newId);
			}
			else if (m_gameType == Mga3GameType::Laser) {
				auto& cfg = m_canvas->GetLaserConfigMutable();
				if (!cfg.levels.count(m_currentLevel)) return;
				int newId = cfg.levels.rbegin()->first + 1;
				cfg.levels[newId] = cfg.levels[m_currentLevel]; cfg.levels[newId].id = newId;
				cfg.numLevels = (int)cfg.levels.size(); cfg.extraParams["numlevels"] = std::to_string(cfg.numLevels);
				m_currentLevel = newId; m_canvas->SetLaserSelectedLevel(newId);
			}
			else if (m_gameType == Mga3GameType::Worm) {
				auto& cfg = m_canvas->GetWormConfigMutable();
				if (!cfg.levels.count(m_currentLevel)) return;
				int newId = cfg.levels.rbegin()->first + 1;
				cfg.levels[newId] = cfg.levels[m_currentLevel];
				cfg.numLevels = (int)cfg.levels.size(); cfg.extraParams["numlevels"] = std::to_string(cfg.numLevels);
				m_currentLevel = newId; m_canvas->SetWormSelectedLevel(newId);
			}
			PopulateLevelChoice(); PopulateEmbeddedPropertyGrid(); RefreshUI(); MarkDirty();
			if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
			m_canvas->Refresh(false);
			});
	}

	if (m_panel->Btn_RemoveLevel) {
		m_panel->Btn_RemoveLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
			if (!m_canvas) return;
			if (m_gameType == Mga3GameType::Soko) {
				auto& cfg = m_canvas->GetSokoConfigMutable();
				if (cfg.levels.size() <= 1) { wxMessageBox(L"Nelze smazat poslední zbývající úroveň!", L"Upozornění", wxOK | wxICON_WARNING); return; }
				if (wxMessageBox(wxString::Format(L"Opravdu chcete odstranit Úroveň %d?", m_currentLevel), L"Smazat úroveň", wxYES_NO | wxICON_WARNING) != wxYES) return;
				cfg.levels.erase(m_currentLevel);
				cfg.numLevels = (int)cfg.levels.size(); cfg.extraParams["numlevels"] = std::to_string(cfg.numLevels);
				m_currentLevel = cfg.levels.begin()->first; m_canvas->SetSokoSelectedLevel(m_currentLevel);
			}
			else if (m_gameType == Mga3GameType::Laser) {
				auto& cfg = m_canvas->GetLaserConfigMutable();
				if (cfg.levels.size() <= 1) { wxMessageBox(L"Nelze smazat poslední zbývající úroveň!", L"Upozornění", wxOK | wxICON_WARNING); return; }
				if (wxMessageBox(wxString::Format(L"Opravdu chcete odstranit Úroveň %d?", m_currentLevel), L"Smazat úroveň", wxYES_NO | wxICON_WARNING) != wxYES) return;
				cfg.levels.erase(m_currentLevel);
				cfg.numLevels = (int)cfg.levels.size(); cfg.extraParams["numlevels"] = std::to_string(cfg.numLevels);
				m_currentLevel = cfg.levels.begin()->first; m_canvas->SetLaserSelectedLevel(m_currentLevel);
			}
			else if (m_gameType == Mga3GameType::Worm) {
				auto& cfg = m_canvas->GetWormConfigMutable();
				if (cfg.levels.size() <= 1) { wxMessageBox(L"Nelze smazat poslední zbývající úroveň!", L"Upozornění", wxOK | wxICON_WARNING); return; }
				if (wxMessageBox(wxString::Format(L"Opravdu chcete odstranit Úroveň %d?", m_currentLevel), L"Smazat úroveň", wxYES_NO | wxICON_WARNING) != wxYES) return;
				cfg.levels.erase(m_currentLevel);
				cfg.numLevels = (int)cfg.levels.size(); cfg.extraParams["numlevels"] = std::to_string(cfg.numLevels);
				m_currentLevel = cfg.levels.begin()->first; m_canvas->SetWormSelectedLevel(m_currentLevel);
			}
			PopulateLevelChoice(); PopulateEmbeddedPropertyGrid(); RefreshUI(); MarkDirty();
			if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
			m_canvas->Refresh(false);
			});
	}

	// --- Music & medals ---
	m_panel->ChC_MusicFile->Bind(wxEVT_CHOICE, [this](wxCommandEvent& e) {
		if (m_isUpdatingUI) return;
		int sel = e.GetSelection();
		SetActiveMusic((sel <= 0) ? "" : m_panel->ChC_MusicFile->GetString(sel).ToStdString());
		PopulateEmbeddedPropertyGrid(); MarkDirty();
		if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
		});

	auto applyMedalChange = [this](int idx, int val) {
		if (m_isUpdatingUI || idx < 0 || idx > 2 || m_medalsAfter[idx] == val) return;
		m_medalsAfter[idx] = val; m_medalsDirty = true; UpdateTitleDirtyState();
		};
	if (m_panel->SpnCtrl_BronzeMedal) {
		m_panel->SpnCtrl_BronzeMedal->Bind(wxEVT_SPINCTRL, [applyMedalChange](wxSpinEvent& e) { applyMedalChange(0, e.GetPosition()); });
		m_panel->SpnCtrl_BronzeMedal->Bind(wxEVT_TEXT, [applyMedalChange](wxCommandEvent& e) { long v = 0; if (e.GetString().ToLong(&v)) applyMedalChange(0, (int)v); });
	}
	if (m_panel->SpnCtrl_SilverMedal) {
		m_panel->SpnCtrl_SilverMedal->Bind(wxEVT_SPINCTRL, [applyMedalChange](wxSpinEvent& e) { applyMedalChange(1, e.GetPosition()); });
		m_panel->SpnCtrl_SilverMedal->Bind(wxEVT_TEXT, [applyMedalChange](wxCommandEvent& e) { long v = 0; if (e.GetString().ToLong(&v)) applyMedalChange(1, (int)v); });
	}
	if (m_panel->SpnCtrl_GoldMedal) {
		m_panel->SpnCtrl_GoldMedal->Bind(wxEVT_SPINCTRL, [applyMedalChange](wxSpinEvent& e) { applyMedalChange(2, e.GetPosition()); });
		m_panel->SpnCtrl_GoldMedal->Bind(wxEVT_TEXT, [applyMedalChange](wxCommandEvent& e) { long v = 0; if (e.GetString().ToLong(&v)) applyMedalChange(2, (int)v); });
	}

	// --- Layer switcher, brush size & visibility toggles ---
	m_panel->ChC_LayerType->Bind(wxEVT_CHOICE, [this](wxCommandEvent& e) {
		if (m_isUpdatingUI) return;
		CancelLinkDrawing();
		m_activeLayer = e.GetSelection();
		if (m_activeLayer == 0 || m_activeLayer == 1) {
			m_lastNormalLayer = m_activeLayer; m_subLinkToolsEnabled = false;
			m_panel->SB_ToolsNotebook->SetSelection(0);
			if (m_canvas->GetMga3ToolMode() >= 6) m_canvas->SetMga3ToolMode(0);
			SetActiveSelectedInspectorItem("none");
		}
		else if (m_activeLayer == 2) {
			m_subLinkToolsEnabled = false; m_panel->SB_ToolsNotebook->SetSelection(1);
			m_canvas->SetMga3ToolMode(6); SetActiveSelectedInspectorItem("player"); PopulateEntitiesUI();
		}
		else if (m_activeLayer == 3) {
			if (m_gameType == Mga3GameType::Worm) {
				m_activeLayer = m_lastNormalLayer;
				m_isUpdatingUI = true; m_panel->ChC_LayerType->SetSelection(m_activeLayer); m_isUpdatingUI = false;
				if (m_statusBar) m_statusBar->SetStatusText(L"Minihra Housenka (Worm) neobsahuje žádné logické vazby.");
				return;
			}
			m_subLinkToolsEnabled = true; m_panel->SB_ToolsNotebook->SetSelection(2);
			m_canvas->SetMga3ToolMode(m_gameType == Mga3GameType::Laser ? 8 : 7);
			PopulateLinksUI();
		}
		if (m_panel->SB_ToolsNotebook) {
			if (wxWindow* curPage = m_panel->SB_ToolsNotebook->GetCurrentPage()) {
				curPage->Layout(); curPage->Fit();
				m_panel->SB_ToolsNotebook->SetMinSize(wxSize(-1, curPage->GetBestSize().y + 8));
			}
		}
		m_panel->Layout(); m_panel->Fit();
		if (m_toolsContainer) { m_toolsContainer->Layout(); m_toolsContainer->FitInside(); }
		PopulateContentBrowser(); RefreshUI(); m_canvas->Refresh(false);
		});

	if (m_panel->ChcB_AutoEdge) {
		m_panel->ChcB_AutoEdge->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent& e) {
			if (!m_canvas) return;
			bool v = e.IsChecked();
			m_canvas->GetSokoModule().enableAutoShadows = v;
			m_canvas->GetLaserModule().enableAutoShadows = v;
			m_canvas->GetWormModule().enableAutoShadows = v;
			m_canvas->Refresh(false);
			});
	}

	auto onBrushSize = [this](wxSpinEvent&) {
		if (m_isUpdatingUI || !m_canvas) return;
		m_canvas->SetMga3BrushSize(m_panel->SpnCtrl_XSizeBrush->GetValue(), m_panel->SpnCtrl_YSizeBrush->GetValue());
		};
	m_panel->SpnCtrl_XSizeBrush->Bind(wxEVT_SPINCTRL, onBrushSize);
	m_panel->SpnCtrl_YSizeBrush->Bind(wxEVT_SPINCTRL, onBrushSize);

	m_panel->ChB_MainLayer->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent& e) {
		if (!m_canvas) return;
		bool v = e.IsChecked();
		if (m_gameType == Mga3GameType::Laser) m_canvas->SetLaserShowGround(v);
		else if (m_gameType == Mga3GameType::Soko) m_canvas->SetSokoShowGround(v);
		else if (m_gameType == Mga3GameType::Worm) m_canvas->SetWormShowGround(v);
		m_canvas->Refresh(false);
		});

	m_panel->ChB_OnTopLayer->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent& e) {
		if (!m_canvas) return;
		bool v = e.IsChecked();
		if (m_gameType == Mga3GameType::Laser) m_canvas->SetLaserShowOntop(v);
		else if (m_gameType == Mga3GameType::Soko) m_canvas->SetSokoShowOntop(v);
		else if (m_gameType == Mga3GameType::Worm) m_canvas->SetWormShowOntop(v);
		m_canvas->Refresh(false);
		});

	m_panel->ChcB_ShowLogic->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent& e) {
		if (!m_canvas) return;
		bool v = e.IsChecked();
		if (m_gameType == Mga3GameType::Laser) { m_canvas->SetLaserShowLogicLaser(v); m_canvas->SetLaserShowLogicMirror(v); }
		else if (m_gameType == Mga3GameType::Soko) m_canvas->SetSokoShowLogic(v);
		m_canvas->Refresh(false);
		});

	m_panel->ChcB_ShowLinks->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent& e) {
		if (!m_canvas) return;
		bool v = e.IsChecked();
		if (m_gameType == Mga3GameType::Laser) m_canvas->SetLaserShowLogicFast(v);
		else if (m_gameType == Mga3GameType::Soko) m_canvas->SetSokoShowLinks(v);
		m_canvas->Refresh(false);
		});

	m_panel->SpnCtrl_TimeLimit->Bind(wxEVT_SPINCTRL, [this](wxSpinEvent& e) {
		if (m_isUpdatingUI || GetActiveLevelTime() == e.GetPosition()) return;
		Mga3LevelSnapshot before = CaptureSnapshot();
		SetActiveLevelTime(e.GetPosition());
		PushHistoryCommand("Změna časového limitu", before, CaptureSnapshot());
		MarkDirty();
		});

	m_panel->SpnCtrl_TimeLimit->Bind(wxEVT_TEXT, [this](wxCommandEvent& e) {
		if (m_isUpdatingUI) return;
		long val = 60000;
		if (e.GetString().ToLong(&val) && val >= 0 && GetActiveLevelTime() != (int)val) { SetActiveLevelTime((int)val); MarkDirty(); }
		});

	m_panel->Btn_DeleteLevel->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
		if (wxMessageBox(L"Opravdu chcete vymazat celou mapu v této úrovni?", L"Smazat mapu", wxYES_NO | wxICON_WARNING) == wxYES) {
			Mga3LevelSnapshot before = CaptureSnapshot();
			if (auto* lines = GetActiveLinesMap()) for (auto& kv : *lines) kv.second = std::string(100, '0');
			if (auto* ontop = GetActiveOntopMap()) for (auto& kv : *ontop) kv.second = std::string(100, '0');
			PushHistoryCommand("Vymazání mapy úrovně", before, CaptureSnapshot());
			MarkDirty();
			if (m_canvas) m_canvas->Refresh(false);
		}
		});

	// --- Player spawn position & orientation ---
	auto onPlayerUpdated = [this]() {
		if (m_isUpdatingUI || !m_canvas) return;
		Mga3LevelSnapshot before = CaptureSnapshot();
		SetActivePlayerInfo(m_panel->SpnCtrl_XPos->GetValue(), m_panel->SpnCtrl_YPos->GetValue(), m_panel->ChC_PlayerOrient->GetSelection());
		SetActiveSelectedInspectorItem("player");
		PushHistoryCommand("Úprava hráče", before, CaptureSnapshot());
		MarkDirty();
		if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
		m_canvas->Refresh(false);
		};
	m_panel->SpnCtrl_XPos->Bind(wxEVT_SPINCTRL, [onPlayerUpdated](wxSpinEvent&) { onPlayerUpdated(); });
	m_panel->SpnCtrl_YPos->Bind(wxEVT_SPINCTRL, [onPlayerUpdated](wxSpinEvent&) { onPlayerUpdated(); });
	m_panel->ChC_PlayerOrient->Bind(wxEVT_CHOICE, [onPlayerUpdated](wxCommandEvent&) { onPlayerUpdated(); });

	// --- Logic links inspector (Layer 3) ---
	if (m_panel->ChC_ActiveEntite) {
		m_panel->ChC_ActiveEntite->Bind(wxEVT_CHOICE, [this](wxCommandEvent& e) {
			if (m_isUpdatingUI || !m_canvas) return;
			CancelLinkDrawing();
			int sel = e.GetSelection();
			if (sel >= 0 && sel < (int)m_activeEntities.size()) {
				m_selectedEntityIdx = sel;
				const auto& ent = m_activeEntities[sel];
				if (ent.triggerRank >= 0) SetActiveSelectedInspectorItem("teleport_" + std::to_string(ent.triggerRank));
				else SetActiveSelectedInspectorItem(wxString::Format("tile_%d_%d", ent.x, ent.y).ToStdString());
				PopulateLinksUI(); m_canvas->Refresh(false);
			}
			});
	}

	if (m_panel->ChC_LinkModes) {
		m_panel->ChC_LinkModes->Bind(wxEVT_CHOICE, [this](wxCommandEvent& e) {
			if (m_isUpdatingUI || !m_canvas) return;
			CancelLinkDrawing();
			int sel = e.GetSelection();
			m_subLinkToolsEnabled = true;
			if (m_gameType == Mga3GameType::Laser) {
				m_linkConnectionMode = std::clamp(sel, 0, 1);
				m_canvas->SetMga3ToolMode(m_linkConnectionMode == 0 ? 8 : 9);
			}
			else {
				m_linkConnectionMode = std::clamp(sel, 0, 2);
				m_canvas->SetMga3ToolMode(7 + m_linkConnectionMode);
			}
			});
	}

	if (m_panel->LstB_LinksPointsList) {
		m_panel->LstB_LinksPointsList->Bind(wxEVT_LISTBOX, [this](wxCommandEvent& e) {
			if (m_isUpdatingUI || !m_canvas) return;
			int sel = e.GetSelection();
			if (sel >= 0 && sel < (int)m_linkListCoords.size()) {
				wxPoint pt = m_linkListCoords[sel];
				int entIdx = FindActiveEntityAt(pt.x, pt.y);
				if (entIdx >= 0 && m_activeEntities[entIdx].triggerRank >= 0) SetActiveSelectedInspectorItem("teleport_" + std::to_string(m_activeEntities[entIdx].triggerRank));
				else SetActiveSelectedInspectorItem(wxString::Format("tile_%d_%d", pt.x, pt.y).ToStdString());
				m_canvas->Refresh(false);
			}
			});
	}

	auto onLinkTargetChanged = [this](wxSpinEvent&) {
		if (m_isUpdatingUI || !m_canvas || m_selectedEntityIdx < 0 || m_selectedEntityIdx >= (int)m_activeEntities.size()) return;
		const auto& selEnt = m_activeEntities[m_selectedEntityIdx];
		if (selEnt.triggerRank < 0) return;

		if (auto* links = GetActiveLinksMap()) {
			Mga3LevelSnapshot before = CaptureSnapshot();
			(*links)[selEnt.triggerRank] = { m_panel->SpnCtrl_TargetX->GetValue(), m_panel->SpnCtrl_TargetY->GetValue() };
			PushHistoryCommand("Změna cíle vazby", before, CaptureSnapshot());
			PopulateLinksUI(); MarkDirty();
			if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
			m_canvas->Refresh(false);
		}
		};
	m_panel->SpnCtrl_TargetX->Bind(wxEVT_SPINCTRL, onLinkTargetChanged);
	m_panel->SpnCtrl_TargetY->Bind(wxEVT_SPINCTRL, onLinkTargetChanged);

	m_panel->Btn_AddLinkOrWay->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
		if (!m_canvas) return;
		m_subLinkToolsEnabled = true;
		PopulateLinksUI();

		if (m_selectedEntityIdx >= 0 && m_selectedEntityIdx < (int)m_activeEntities.size()) {
			const auto& srcEnt = m_activeEntities[m_selectedEntityIdx];
			if (m_gameType == Mga3GameType::Soko && srcEnt.tileId == 132) {
				m_linkConnectionMode = 2;
				if (m_panel->ChC_LinkModes) m_panel->ChC_LinkModes->SetSelection(2);
			}
			else if (m_gameType == Mga3GameType::Laser) {
				if (srcEnt.fx == 10) m_linkConnectionMode = 1;
				else if (srcEnt.fx == 11) m_linkConnectionMode = 0;
				if (m_panel->ChC_LinkModes) m_panel->ChC_LinkModes->SetSelection(m_linkConnectionMode);
			}

			wxString err;
			if (!ValidateLinkSource(srcEnt, err)) { wxMessageBox(err, L"Neplatný zdroj vazby", wxOK | wxICON_WARNING); return; }

			m_activeLayer = 3;
			m_panel->ChC_LayerType->SetSelection(3);
			int targetTool = (m_gameType == Mga3GameType::Laser) ? (m_linkConnectionMode == 0 ? 8 : 9) : (7 + m_linkConnectionMode);
			m_canvas->SetMga3ToolMode(targetTool);

			m_isDrawingLink = true;
			m_linkSourceCell = wxPoint(srcEnt.x, srcEnt.y);
			m_linkSourceTriggerRank = srcEnt.triggerRank;

			m_canvas->GetSokoModule().isDrawingLink = true;
			m_canvas->GetSokoModule().linkPreviewStart = wxPoint(srcEnt.x, srcEnt.y);
			m_canvas->GetSokoModule().linkPreviewEnd = wxPoint(srcEnt.x, srcEnt.y);

			m_canvas->GetLaserModule().isDrawingLink = true;
			m_canvas->GetLaserModule().linkPreviewStart = wxPoint(srcEnt.x, srcEnt.y);
			m_canvas->GetLaserModule().linkPreviewEnd = wxPoint(srcEnt.x, srcEnt.y);

			SetActiveSelectedInspectorItem("teleport_" + std::to_string(srcEnt.triggerRank));
			if (m_statusBar) m_statusBar->SetStatusText(wxString::Format(L"Tažení vazby z %s: Klikněte na cílový blok (nebo přepněte režim klávesou T / A)!", srcEnt.label.c_str()));
			m_canvas->Refresh(false);
			return;
		}
		SetToolMode((m_gameType == Mga3GameType::Laser) ? (m_linkConnectionMode == 0 ? 8 : 9) : (7 + m_linkConnectionMode));
		});

	auto onDeleteLink = [this](wxCommandEvent&) {
		CancelLinkDrawing();
		if (m_selectedEntityIdx < 0 || m_selectedEntityIdx >= (int)m_activeEntities.size()) return;
		const auto& selEnt = m_activeEntities[m_selectedEntityIdx];
		auto* links = GetActiveLinksMap();
		if (!links) return;

		Mga3LevelSnapshot before = CaptureSnapshot();
		bool changed = false;

		if (selEnt.triggerRank >= 0 && links->count(selEnt.triggerRank)) {
			if (m_gameType == Mga3GameType::Laser) (*links)[selEnt.triggerRank] = { 0, 0 };
			else links->erase(selEnt.triggerRank);
			changed = true;
		}
		else {
			for (auto it = links->begin(); it != links->end(); ) {
				if (it->second.first == selEnt.x && it->second.second == selEnt.y) {
					if (m_gameType == Mga3GameType::Laser) { it->second = { 0, 0 }; ++it; }
					else it = links->erase(it);
					changed = true;
				}
				else ++it;
			}
		}

		if (changed) {
			PushHistoryCommand("Smazání vazby ontop_data2", before, CaptureSnapshot());
			PopulateLinksUI(); MarkDirty();
			if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
			if (m_canvas) m_canvas->Refresh(false);
		}
		};
	m_panel->Btn_DeleteLinkOrWay->Bind(wxEVT_BUTTON, onDeleteLink);
	m_panel->Btn_RemovePath->Bind(wxEVT_BUTTON, onDeleteLink);
}

// ============================================================================
// Save & Revert
// ============================================================================

bool MiniGameAssembly3Editor::SilentSave() {
	if (!IsDirty() || !m_projectManager || !m_canvas || m_minigameName.empty()) return true;

	SanitizeCorruptedMapChars();
	auto savedCoordLinks = CaptureCoordinateLinks();
	RebuildSequentialLinksFromCoords(savedCoordLinks);

	bool ok = true;
	if (m_medalsDirty && !SaveMedalsToCdromekIni()) ok = false;

	if (m_isDirty) {
		std::filesystem::path editRoot = m_projectManager->GetCurrentProject().projectRoot / "Edit";
		std::string cdrIssue = m_projectManager->GetCurrentProject().cdrIssue;

		std::string relIniPath;
		if (m_gameType == Mga3GameType::Laser) relIniPath = LaserEncoder::ResolveValidatedRelativePath(m_minigameName, editRoot, cdrIssue);
		else if (m_gameType == Mga3GameType::Soko) relIniPath = SokoEncoder::ResolveValidatedRelativePath(m_minigameName, editRoot, cdrIssue);
		else if (m_gameType == Mga3GameType::Worm) relIniPath = WormEncoder::ResolveValidatedRelativePath(m_minigameName, editRoot, cdrIssue);

		if (relIniPath.empty()) return false;

		std::filesystem::path origPath = m_projectManager->GetOriginalFilePath(relIniPath);
		std::filesystem::path targetEditedPath = m_projectManager->GetEditedFilePath(relIniPath);

		bool encoded = false;
		if (m_gameType == Mga3GameType::Laser) encoded = LaserEncoder::Encode(m_canvas->GetLaserConfig(), origPath, targetEditedPath);
		else if (m_gameType == Mga3GameType::Soko) encoded = SokoEncoder::Encode(m_canvas->GetSokoConfig(), origPath, targetEditedPath);
		else if (m_gameType == Mga3GameType::Worm) encoded = WormEncoder::Encode(m_canvas->GetWormConfig(), origPath, targetEditedPath);

		if (encoded) { m_projectManager->SaveIniModification(relIniPath, "Mga3Edited"); m_isDirty = false; }
		else ok = false;
	}

	if (ok) UpdateTitleDirtyState();
	return ok;
}

bool MiniGameAssembly3Editor::Save() {
	if (!IsDirty()) {
		wxMessageBox(L"Nejsou k dispozici žádné neuložené změny minihry.", L"Info", wxOK | wxICON_INFORMATION);
		return true;
	}
	if (SilentSave()) {
		if (m_statusBar) m_statusBar->SetStatusText(L"Minihra byla úspěšně uložena do složky Edited!");
		wxMessageBox(wxString::Format(L"Soubor %s.ini byl úspěšně uložen do složky Edited!", m_minigameName.c_str()), L"Uloženo", wxOK | wxICON_INFORMATION);
		return true;
	}
	wxMessageBox(L"Chyba při ukládání INI souboru minihry!", L"Chyba", wxOK | wxICON_ERROR);
	return false;
}

void MiniGameAssembly3Editor::RevertChanges() {
	if (!m_projectManager || !m_canvas || m_minigameName.empty()) return;

	if (wxMessageBox(wxString::Format(L"Opravdu chcete obnovit původní %s.ini a zahodit všechny úpravy?", m_minigameName.c_str()),
		L"Obnova", wxYES_NO | wxICON_WARNING) != wxYES) return;

	CancelLinkDrawing();
	std::filesystem::path editRoot = m_projectManager->GetCurrentProject().projectRoot / "Edit";
	std::string cdrIssue = m_projectManager->GetCurrentProject().cdrIssue;

	std::string relIniPath;
	if (m_gameType == Mga3GameType::Laser) relIniPath = LaserEncoder::ResolveValidatedRelativePath(m_minigameName, editRoot, cdrIssue);
	else if (m_gameType == Mga3GameType::Soko) relIniPath = SokoEncoder::ResolveValidatedRelativePath(m_minigameName, editRoot, cdrIssue);
	else if (m_gameType == Mga3GameType::Worm) relIniPath = WormEncoder::ResolveValidatedRelativePath(m_minigameName, editRoot, cdrIssue);

	if (!relIniPath.empty()) {
		m_projectManager->ClearIniModifications(relIniPath);
		std::filesystem::path dstPath = m_projectManager->GetEditedFilePath(relIniPath);
		if (std::filesystem::exists(dstPath)) std::filesystem::remove(dstPath);
	}

	std::string relCdromekPath;
	FindCdromekIniForMga3(m_projectManager, editRoot, cdrIssue, relCdromekPath);
	if (!relCdromekPath.empty()) {
		m_projectManager->ClearIniModifications(relCdromekPath);
		std::filesystem::path editedCdromek = m_projectManager->GetEditedFilePath(relCdromekPath);
		if (std::filesystem::exists(editedCdromek)) std::filesystem::remove(editedCdromek);
	}

	if (m_gameType == Mga3GameType::Laser) m_canvas->GetLaserModule().LoadMinigame(m_minigameName, editRoot);
	else if (m_gameType == Mga3GameType::Soko) m_canvas->GetSokoModule().LoadMinigame(m_minigameName, editRoot);
	else if (m_gameType == Mga3GameType::Worm) m_canvas->GetWormModule().LoadMinigame(m_minigameName, editRoot);

	m_isDirty = false;
	m_medalsDirty = false;
	UpdateTitleDirtyState();

	GlobalHistory::GetInstance().ClearHistory();
	LoadMedalsFromCdromekIni();
	PopulateLevelChoice();
	PopulateMusicChoice();
	PopulateMedalsUI();
	PopulateEmbeddedPropertyGrid();
	RefreshUI();
	if (cb_OnRebuildPropertyGrid) cb_OnRebuildPropertyGrid();
	m_canvas->Refresh(false);
}
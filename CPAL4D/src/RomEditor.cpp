#include "RomEditor.h"
#include "GfxDecoder.h"
#include "SprDecoder.h"
#include <wx/propgrid/advprops.h>
#include <wx/wupdlock.h>
#include "MainAppUI.h"
#include "GlobalHistory.h"
#include "RomEncoder.h"

extern wxString PidGetCharacterName(int type);

// Generic lambda-backed undo/redo command for ROM layer-path reassignments.
class RomEditCommand : public ICommand {
private:
	std::function<void()> m_undo;
	std::function<void()> m_execute;
	std::string m_desc;
public:
	RomEditCommand(std::string desc, std::function<void()> undo, std::function<void()> execute)
		: m_desc(std::move(desc)), m_undo(std::move(undo)), m_execute(std::move(execute)) {}

	void Execute() override { m_execute(); }
	void Undo() override { m_undo(); }
	std::string GetModuleName() const override { return "ROM Editor"; }
	std::string GetDescription() const override { return m_desc; }
};

// Initializes the ROM sidebar tools panel, binds layer-file dropdowns (with safety warning + undo),
// and wires the minigame editor launch button.
RomEditor::RomEditor(RomCanvas* canvas, ProjectManager* pm, wxListCtrl* browser, wxStatusBar* statusBar, wxStaticText* title,
	wxPanel* polySb, wxBoxSizer* polySz, wxPanel* pathSb, wxBoxSizer* pathSz, wxPanel* sprSb, wxBoxSizer* sprSz,
	wxScrolledWindow* toolsContainer)
	: m_canvas(canvas), m_projectManager(pm), m_contentBrowser(browser), m_statusBar(statusBar), m_editorTitle(title),
	m_polySidebar(polySb), m_polySidebarSizer(polySz), m_pathSidebar(pathSb), m_pathSidebarSizer(pathSz), m_sprSidebar(sprSb), m_sprSidebarSizer(sprSz),
	m_toolsContainer(toolsContainer)
{
	if (m_toolsContainer) {
		m_toolsPanel = new P_RomToolsPanel(m_toolsContainer);
		m_toolsPanel->Hide();

		// Warns before reassigning a core room layer file (.ans/.cbx/.flt/.lay/.pth/.spr) and records undo history
		auto onChoiceChanged = [this](wxCommandEvent& e, std::string* targetPathPtr, const std::string& desc) {
			wxChoice* choice = static_cast<wxChoice*>(e.GetEventObject());
			wxString selStr = choice->GetStringSelection();
			std::string newPath = (selStr == "--- Žádný ---") ? "" : selStr.ToStdString();

			std::string normTarget = *targetPathPtr;
			std::replace(normTarget.begin(), normTarget.end(), '\\', '/');
			std::transform(normTarget.begin(), normTarget.end(), normTarget.begin(), ::tolower);

			std::string normNew = newPath;
			std::transform(normNew.begin(), normNew.end(), normNew.begin(), ::tolower);

			if (normTarget == normNew) return;

			int answer = wxMessageBox(
				L"UPOZORNĚNÍ: Změna základních souborů kompozice může (a pravděpodobně bude) "
				L"znamenat pád hry! Engine očekává přesné uspořádání ID entit, navigačních cest a spritů z původních souborů.\n\n"
				L"Chcete tuto změnu opravdu provést a riskovat pád enginu?",
				L"Nebezpečná operace",
				wxYES_NO | wxNO_DEFAULT | wxICON_WARNING
			);

			if (answer != wxYES) {
				PopulateDropdowns();
				return;
			}

			std::replace(newPath.begin(), newPath.end(), '/', '\\');
			std::string oldPath = *targetPathPtr;

			auto execute = [this, targetPathPtr, newPath]() {
				*targetPathPtr = newPath;
				m_isDirty = true;
				UpdateTitleDirtyState();
				PopulateDropdowns();
				};

			auto undo = [this, targetPathPtr, oldPath]() {
				*targetPathPtr = oldPath;
				m_isDirty = true;
				UpdateTitleDirtyState();
				PopulateDropdowns();
				};

			execute();
			GlobalHistory::GetInstance().AddCommand(std::make_shared<RomEditCommand>(desc, undo, execute));
			};

		m_toolsPanel->ChC_ANSFile->Bind(wxEVT_CHOICE, [this, onChoiceChanged](wxCommandEvent& e) { if (!m_isUpdatingUI && m_canvas) onChoiceChanged(e, &m_canvas->GetLayerDataMutable().ansPath, "Změna ANS vrstvy"); });
		m_toolsPanel->ChC_CbxFile->Bind(wxEVT_CHOICE, [this, onChoiceChanged](wxCommandEvent& e) { if (!m_isUpdatingUI && m_canvas) onChoiceChanged(e, &m_canvas->GetLayerDataMutable().cbxPath, "Změna CBX vrstvy"); });
		m_toolsPanel->ChC_FltFile->Bind(wxEVT_CHOICE, [this, onChoiceChanged](wxCommandEvent& e) { if (!m_isUpdatingUI && m_canvas) onChoiceChanged(e, &m_canvas->GetLayerDataMutable().fltPath, "Změna FLT vrstvy"); });
		m_toolsPanel->ChC_LayFile->Bind(wxEVT_CHOICE, [this, onChoiceChanged](wxCommandEvent& e) { if (!m_isUpdatingUI && m_canvas) onChoiceChanged(e, &m_canvas->GetLayerDataMutable().layPath, "Změna LAY vrstvy"); });
		m_toolsPanel->ChC_PthFile->Bind(wxEVT_CHOICE, [this, onChoiceChanged](wxCommandEvent& e) { if (!m_isUpdatingUI && m_canvas) onChoiceChanged(e, &m_canvas->GetLayerDataMutable().pthPath, "Změna PTH vrstvy"); });
		m_toolsPanel->ChC_SprFile->Bind(wxEVT_CHOICE, [this, onChoiceChanged](wxCommandEvent& e) { if (!m_isUpdatingUI && m_canvas) onChoiceChanged(e, &m_canvas->GetLayerDataMutable().sprPath, "Změna SPR vrstvy"); });

		// Launches the dedicated sub-editor for whichever minigame module is currently active on RomCanvas
		if (m_toolsPanel->Btn_MiniGameEdit) {
			m_toolsPanel->Btn_MiniGameEdit->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
				if (!m_canvas) return;

				wxWindowUpdateLocker lockTools(m_toolsContainer);

				// EXE-driven Minigames (Galao, Memorize, Xixit, Kapky, Pisk, KeyKill, Checkers, Atomica)
				if (m_canvas->GetGalaoConfig().isGalao ||
					m_canvas->GetMemorizeConfig().isMemorize ||
					m_canvas->GetXixitConfig().isXixit ||
					m_canvas->GetKapkyConfig().isKapky ||
					m_canvas->GetPiskConfig().isPisk ||
					(m_canvas->GetKeyKillConfig().isKeyKill && !m_canvas->GetKeyKillConfig().isLeftover) ||
					m_canvas->GetCheckersConfig().isCheckers ||
					m_canvas->GetAtomicaConfig().isAtomica) {
					if (cb_OnToggleExeMinigameToolbar) cb_OnToggleExeMinigameToolbar(true);
					GetOrCreateExeMinigameEditor()->EnterEditMode();
				}
				else if (m_canvas->GetPacmanConfig().isCustomBlud) {
					if (cb_OnToggleMga0Toolbar) cb_OnToggleMga0Toolbar(true);
					GetOrCreateMga0Editor()->EnterEditMode();
				}
				else if (m_canvas->GetSpindaConfig().isSpinda || m_canvas->GetPlatfusConfig().isPlatfus) {
					if (cb_OnToggleMga1Toolbar) cb_OnToggleMga1Toolbar(true);
					GetOrCreateMga1Editor()->EnterEditMode();
				}
				else if (m_canvas->GetBomberConfig().isBomber) {
					if (cb_OnToggleMga2Toolbar) cb_OnToggleMga2Toolbar(true);
					GetOrCreateMga2Editor()->EnterEditMode();
				}
				else if (m_canvas->GetLaserConfig().isLaser || m_canvas->GetSokoConfig().isSoko || m_canvas->GetWormConfig().isWorm) {
					if (cb_OnToggleMga3Toolbar) cb_OnToggleMga3Toolbar(true);
					GetOrCreateMga3Editor()->EnterEditMode();
				}
				else if (m_canvas->GetAtomixConfig().isAtomix) {
					if (cb_OnToggleAtomixToolbar) cb_OnToggleAtomixToolbar(true);
					GetOrCreateAtomixEditor()->EnterEditMode();
				}
				else if (m_canvas->GetLocoConfig().isLoco) {
					if (cb_OnToggleLocoToolbar) cb_OnToggleLocoToolbar(true);
					GetOrCreateLocoEditor()->EnterEditMode();
				}
				else if (m_canvas->GetUghConfig().isUgh) {
					if (cb_OnToggleUghToolbar) cb_OnToggleUghToolbar(true);
					GetOrCreateUghEditor()->EnterEditMode();
				}
				else if (m_canvas->GetBoulderConfig().isBoulder) {
					if (cb_OnToggleBoulderToolbar) cb_OnToggleBoulderToolbar(true);
					GetOrCreateBoulderEditor()->EnterEditMode();
				}
				else if (m_canvas->GetArkConfig().isArk) {
					if (cb_OnToggleArkToolbar) cb_OnToggleArkToolbar(true);
					GetOrCreateArkEditor()->EnterEditMode();
				}
				else if (m_canvas->GetQuixyConfig().isQuixy) {
					if (cb_OnToggleQuixyToolbar) cb_OnToggleQuixyToolbar(true);
					GetOrCreateQuixyEditor()->EnterEditMode();
				}
				else if (m_canvas->GetAstroConfig().isAstro) {
					if (cb_OnToggleAstroToolbar) cb_OnToggleAstroToolbar(true);
					GetOrCreateAstroEditor()->EnterEditMode();
				}
				else if (m_canvas->GetXQuestConfig().isXQuest) {
					if (cb_OnToggleXQuestToolbar) cb_OnToggleXQuestToolbar(true);
					GetOrCreateXQuestEditor()->EnterEditMode();
				}
				else if (m_canvas->GetTapperConfig().isTapper) {
					if (cb_OnToggleTapperToolbar) cb_OnToggleTapperToolbar(true);
					GetOrCreateTapperEditor()->EnterEditMode();
				}
				else if (m_canvas->GetFlappyConfig().isFlappy) {
					const auto& fcfg = m_canvas->GetFlappyConfig();
					int curDiff = m_canvas->GetFlappySelectedDifficulty();
					int curLvlIdx = m_canvas->GetFlappySelectedLevelIndex();
					if (fcfg.difficultyLevels.count(curDiff)) {
						const auto& lvls = fcfg.difficultyLevels.at(curDiff);
						if (curLvlIdx >= 0 && curLvlIdx < (int)lvls.size()) {
							std::string levFile = std::to_string(lvls[curLvlIdx]) + ".lev";
							if (cb_RequestOpenLev) cb_RequestOpenLev(levFile);
						}
					}
				}
				else if (m_canvas->GetQuickmaniaConfig().isQuickmania && !m_canvas->GetQuickmaniaConfig().isInter) {
					if (cb_OnToggleQuickmaniaToolbar) cb_OnToggleQuickmaniaToolbar(true);
					GetOrCreateQuickmaniaEditor()->EnterEditMode();
				}
				else if (m_canvas->GetMathConfig().isMath) {
					if (cb_OnToggleMathToolbar) cb_OnToggleMathToolbar(true);
					GetOrCreateMathEditor()->EnterEditMode();
				}
				else if (m_canvas->GetPoemsConfig().isPoems) {
					if (cb_OnTogglePoemsToolbar) cb_OnTogglePoemsToolbar(true);
					GetOrCreatePoemsEditor()->EnterEditMode();
				}
				else if (m_canvas->GetZemepisConfig().isZemepis) {
					if (cb_OnToggleZemepisToolbar) cb_OnToggleZemepisToolbar(true);
					GetOrCreateZemepisEditor()->EnterEditMode();
				}
				else if (m_canvas->GetOmalConfig().isOmal) {
					if (cb_OnToggleOmalToolbar) cb_OnToggleOmalToolbar(true);
					GetOrCreateOmalEditor()->EnterEditMode();
				}
				else if (m_canvas->GetKsichtyConfig().isKsichty && !m_canvas->GetKsichtyConfig().isLeftover) {
					if (cb_OnToggleKsichtyToolbar) cb_OnToggleKsichtyToolbar(true);
					GetOrCreateKsichtyEditor()->EnterEditMode();
				}
				else if (m_canvas->GetPexesoConfig().isPexeso) {
					if (cb_OnTogglePexesoToolbar) cb_OnTogglePexesoToolbar(true);
					GetOrCreatePexesoEditor()->EnterEditMode();
				}
				else if (m_canvas->GetPuzzleConfig().isPuzzle) {
					if (cb_OnTogglePuzzleToolbar) cb_OnTogglePuzzleToolbar(true);
					GetOrCreatePuzzleEditor()->EnterEditMode();
				}
				else if (m_canvas->GetPuzzle2Config().isPuzzle2) {
					if (cb_OnTogglePuzzle2Toolbar) cb_OnTogglePuzzle2Toolbar(true);
					GetOrCreatePuzzle2Editor()->EnterEditMode();
				}
				else if (m_canvas->GetPuzzle3dConfig().isPuzzle3d) {
					if (cb_OnTogglePuzzle3dToolbar) cb_OnTogglePuzzle3dToolbar(true);
					GetOrCreatePuzzle3dEditor()->EnterEditMode();
				}
				else if (m_canvas->GetKrizovkaConfig().isKrizovka) {
					if (cb_OnToggleKrizovkaToolbar) cb_OnToggleKrizovkaToolbar(true);
					GetOrCreateKrizovkaEditor()->EnterEditMode();
				}
				else if (m_canvas->GetEnglishConfig().isEnglish) {
					if (cb_OnToggleEnglishToolbar) cb_OnToggleEnglishToolbar(true);
					GetOrCreateEnglishEditor()->EnterEditMode();
				}
				else if (m_canvas->GetMainMenuConfig().isMainMenu) {
					if (cb_OnToggleMainMenuToolbar) cb_OnToggleMainMenuToolbar(true);
					GetOrCreateMainMenuEditor()->EnterEditMode();
				}
				else if (m_canvas->GetMainMenu2Config().isMainMenu2) {
					if (cb_OnToggleMainMenu2Toolbar) cb_OnToggleMainMenu2Toolbar(true);
					GetOrCreateMainMenu2Editor()->EnterEditMode();
				}
				else if (m_canvas->GetGratulaceConfig().isGratulace) {
					if (cb_OnToggleGratulaceToolbar) cb_OnToggleGratulaceToolbar(true);
					GetOrCreateGratulaceEditor()->EnterEditMode();
				}
				else {
					wxMessageBox(L"Nejprve v tabulce Vlastnosti (Modul minihry -> Načíst variantu INI)!", L"Info", wxOK | wxICON_INFORMATION);
				}
				});
		}
	}
}

// Rebuilds the content browser with centered 128x128 thumbnails for the room's sprites (called when exiting minigame sub-editors).
void RomEditor::RestoreContentBrowserSprites() {
	if (!m_contentBrowser || m_currentFrames.empty() || !m_canvas) return;
	m_contentBrowser->DeleteAllItems();

	wxImageList* browserImages = new wxImageList(128, 128, true);
	for (const auto& img : m_currentFrames) {
		if (!img.IsOk()) {
			wxImage blank(128, 128, true);
			browserImages->Add(wxBitmap(blank));
			continue;
		}
		int origW = img.GetWidth();
		int origH = img.GetHeight();
		float scale = std::min(128.0f / static_cast<float>(origW), 128.0f / static_cast<float>(origH));
		if (scale > 1.0f) scale = 1.0f;

		int newW = std::max(1, static_cast<int>(origW * scale));
		int newH = std::max(1, static_cast<int>(origH * scale));
		wxImage scaledImg = (scale < 1.0f) ? img.Scale(newW, newH, wxIMAGE_QUALITY_HIGH) : img;

		wxImage paddedImg(128, 128, true);
		paddedImg.InitAlpha();
		for (int y = 0; y < 128; ++y) {
			for (int x = 0; x < 128; ++x) paddedImg.SetAlpha(x, y, 0);
		}
		paddedImg.Paste(scaledImg, (128 - newW) / 2, (128 - newH) / 2);
		browserImages->Add(wxBitmap(paddedImg));
	}

	m_contentBrowser->AssignImageList(browserImages, wxIMAGE_LIST_NORMAL);
	int sprCount = m_canvas->GetSpriteCount();
	for (int i = 0; i < sprCount && i < (int)m_currentFrames.size(); ++i) {
		CpalSceneSprite* sp = m_canvas->GetSceneSprite(i);
		wxListItem item;
		item.SetId(i); item.SetImage(i); item.SetData(i);
		item.SetText(wxString::Format("[%s] #%d (Z:%d %s)", sp->gfxName.c_str(), sp->sprId, sp->z, sp->isVisible ? "VID" : "SKR"));
		m_contentBrowser->InsertItem(item);
	}
}

// -----------------------------------------------------------------------------
// Lazy Minigame Sub-Editor Factories
// -----------------------------------------------------------------------------

ExeMinigameEditor* RomEditor::GetOrCreateExeMinigameEditor() {
	if (!m_exeMinigameEditor && m_toolsContainer) {
		m_exeMinigameEditor = new ExeMinigameEditor(m_canvas, m_projectManager, m_contentBrowser, m_statusBar, m_editorTitle, m_toolsContainer);
		m_exeMinigameEditor->cb_OnExitMinigameEdit = [this]() { if (cb_OnToggleExeMinigameToolbar) cb_OnToggleExeMinigameToolbar(false); ShowTools(); RestoreContentBrowserSprites(); if (m_pg) BuildPropertyGrid(m_pg); };
		m_exeMinigameEditor->cb_OnRebuildPropertyGrid = [this]() { if (m_pg) BuildPropertyGrid(m_pg); };
	}
	return m_exeMinigameEditor;
}

MiniGameAssembly0Editor* RomEditor::GetOrCreateMga0Editor() {
	if (!m_mga0Editor && m_toolsContainer) {
		m_mga0Editor = new MiniGameAssembly0Editor(m_canvas, m_projectManager, m_contentBrowser, m_statusBar, m_editorTitle, m_toolsContainer);
		m_mga0Editor->cb_OnExitMinigameEdit = [this]() { if (cb_OnToggleMga0Toolbar) cb_OnToggleMga0Toolbar(false); ShowTools(); RestoreContentBrowserSprites(); if (m_pg) BuildPropertyGrid(m_pg); };
		m_mga0Editor->cb_OnRebuildPropertyGrid = [this]() { if (m_pg) BuildPropertyGrid(m_pg); };
	}
	return m_mga0Editor;
}

MiniGameAssembly1Editor* RomEditor::GetOrCreateMga1Editor() {
	if (!m_mga1Editor && m_toolsContainer) {
		m_mga1Editor = new MiniGameAssembly1Editor(m_canvas, m_projectManager, m_contentBrowser, m_statusBar, m_editorTitle, m_toolsContainer);
		m_mga1Editor->cb_OnExitMinigameEdit = [this]() { if (cb_OnToggleMga1Toolbar) cb_OnToggleMga1Toolbar(false); ShowTools(); RestoreContentBrowserSprites(); if (m_pg) BuildPropertyGrid(m_pg); };
		m_mga1Editor->cb_OnRebuildPropertyGrid = [this]() { if (m_pg) BuildPropertyGrid(m_pg); };
	}
	return m_mga1Editor;
}

MiniGameAssembly2Editor* RomEditor::GetOrCreateMga2Editor() {
	if (!m_mga2Editor && m_toolsContainer) {
		m_mga2Editor = new MiniGameAssembly2Editor(m_canvas, m_projectManager, m_contentBrowser, m_statusBar, m_editorTitle, m_toolsContainer);
		m_mga2Editor->cb_OnExitMinigameEdit = [this]() { if (cb_OnToggleMga2Toolbar) cb_OnToggleMga2Toolbar(false); ShowTools(); RestoreContentBrowserSprites(); if (m_pg) BuildPropertyGrid(m_pg); };
		m_mga2Editor->cb_OnRebuildPropertyGrid = [this]() { if (m_pg) BuildPropertyGrid(m_pg); };
	}
	return m_mga2Editor;
}

MiniGameAssembly3Editor* RomEditor::GetOrCreateMga3Editor() {
	if (!m_mga3Editor && m_toolsContainer) {
		m_mga3Editor = new MiniGameAssembly3Editor(m_canvas, m_projectManager, m_contentBrowser, m_statusBar, m_editorTitle, m_toolsContainer);
		m_mga3Editor->cb_OnExitMinigameEdit = [this]() { if (cb_OnToggleMga3Toolbar) cb_OnToggleMga3Toolbar(false); ShowTools(); RestoreContentBrowserSprites(); if (m_pg) BuildPropertyGrid(m_pg); };
		m_mga3Editor->cb_OnRebuildPropertyGrid = [this]() { if (m_pg) BuildPropertyGrid(m_pg); };
	}
	return m_mga3Editor;
}

AtomixEditor* RomEditor::GetOrCreateAtomixEditor() {
	if (!m_atomixEditor && m_toolsContainer) {
		m_atomixEditor = new AtomixEditor(m_canvas, m_projectManager, m_contentBrowser, m_statusBar, m_editorTitle, m_toolsContainer);
		m_atomixEditor->cb_OnExitMinigameEdit = [this]() { if (cb_OnToggleAtomixToolbar) cb_OnToggleAtomixToolbar(false); ShowTools(); RestoreContentBrowserSprites(); if (m_pg) BuildPropertyGrid(m_pg); };
		m_atomixEditor->cb_OnRebuildPropertyGrid = [this]() { if (m_pg) BuildPropertyGrid(m_pg); };
	}
	return m_atomixEditor;
}

LocoEditor* RomEditor::GetOrCreateLocoEditor() {
	if (!m_locoEditor && m_toolsContainer) {
		m_locoEditor = new LocoEditor(m_canvas, m_projectManager, m_contentBrowser, m_statusBar, m_editorTitle, m_toolsContainer);
		m_locoEditor->cb_OnExitMinigameEdit = [this]() { if (cb_OnToggleLocoToolbar) cb_OnToggleLocoToolbar(false); ShowTools(); RestoreContentBrowserSprites(); if (m_pg) BuildPropertyGrid(m_pg); };
	}
	return m_locoEditor;
}

UghEditor* RomEditor::GetOrCreateUghEditor() {
	if (!m_ughEditor && m_toolsContainer) {
		m_ughEditor = new UghEditor(m_canvas, m_projectManager, m_contentBrowser, m_statusBar, m_editorTitle, m_toolsContainer);
		m_ughEditor->cb_OnExitMinigameEdit = [this]() { if (cb_OnToggleUghToolbar) cb_OnToggleUghToolbar(false); ShowTools(); RestoreContentBrowserSprites(); if (m_pg) BuildPropertyGrid(m_pg); };
		m_ughEditor->cb_OnRebuildPropertyGrid = [this]() { if (m_pg) BuildPropertyGrid(m_pg); };
	}
	return m_ughEditor;
}

BoulderEditor* RomEditor::GetOrCreateBoulderEditor() {
	if (!m_boulderEditor && m_toolsContainer) {
		m_boulderEditor = new BoulderEditor(m_canvas, m_projectManager, m_contentBrowser, m_statusBar, m_editorTitle, m_toolsContainer);
		m_boulderEditor->cb_OnExitMinigameEdit = [this]() { if (cb_OnToggleBoulderToolbar) cb_OnToggleBoulderToolbar(false); ShowTools(); RestoreContentBrowserSprites(); if (m_pg) BuildPropertyGrid(m_pg); };
		m_boulderEditor->cb_OnRebuildPropertyGrid = [this]() { if (m_pg) BuildPropertyGrid(m_pg); };
	}
	return m_boulderEditor;
}

ArkEditor* RomEditor::GetOrCreateArkEditor() {
	if (!m_arkEditor && m_toolsContainer) {
		m_arkEditor = new ArkEditor(m_canvas, m_projectManager, m_contentBrowser, m_statusBar, m_editorTitle, m_toolsContainer);
		m_arkEditor->cb_OnExitMinigameEdit = [this]() { if (cb_OnToggleArkToolbar) cb_OnToggleArkToolbar(false); ShowTools(); RestoreContentBrowserSprites(); if (m_pg) BuildPropertyGrid(m_pg); };
		m_arkEditor->cb_OnRebuildPropertyGrid = [this]() { if (m_pg) BuildPropertyGrid(m_pg); };
	}
	return m_arkEditor;
}

QuixyEditor* RomEditor::GetOrCreateQuixyEditor() {
	if (!m_quixyEditor && m_toolsContainer) {
		m_quixyEditor = new QuixyEditor(m_canvas, m_projectManager, m_contentBrowser, m_statusBar, m_editorTitle, m_toolsContainer);
		m_quixyEditor->cb_OnExitMinigameEdit = [this]() { if (cb_OnToggleQuixyToolbar) cb_OnToggleQuixyToolbar(false); ShowTools(); RestoreContentBrowserSprites(); if (m_pg) BuildPropertyGrid(m_pg); };
		m_quixyEditor->cb_OnRebuildPropertyGrid = [this]() { if (m_pg) BuildPropertyGrid(m_pg); };
	}
	return m_quixyEditor;
}

AstroEditor* RomEditor::GetOrCreateAstroEditor() {
	if (!m_astroEditor && m_toolsContainer) {
		m_astroEditor = new AstroEditor(m_canvas, m_projectManager, m_contentBrowser, m_statusBar, m_editorTitle, m_toolsContainer);
		m_astroEditor->cb_OnExitMinigameEdit = [this]() { if (cb_OnToggleAstroToolbar) cb_OnToggleAstroToolbar(false); ShowTools(); if (m_pg) BuildPropertyGrid(m_pg); };
		m_astroEditor->cb_OnRebuildPropertyGrid = [this]() { if (m_pg) BuildPropertyGrid(m_pg); };
	}
	return m_astroEditor;
}

XQuestEditor* RomEditor::GetOrCreateXQuestEditor() {
	if (!m_xquestEditor && m_toolsContainer) {
		m_xquestEditor = new XQuestEditor(m_canvas, m_projectManager, m_contentBrowser, m_statusBar, m_editorTitle, m_toolsContainer);
		m_xquestEditor->cb_OnExitMinigameEdit = [this]() { if (cb_OnToggleXQuestToolbar) cb_OnToggleXQuestToolbar(false); ShowTools(); if (m_pg) BuildPropertyGrid(m_pg); };
		m_xquestEditor->cb_OnRebuildPropertyGrid = [this]() { if (m_pg) BuildPropertyGrid(m_pg); };
	}
	return m_xquestEditor;
}

TapperEditor* RomEditor::GetOrCreateTapperEditor() {
	if (!m_tapperEditor && m_toolsContainer) {
		m_tapperEditor = new TapperEditor(m_canvas, m_projectManager, m_contentBrowser, m_statusBar, m_editorTitle, m_toolsContainer);
		m_tapperEditor->cb_OnExitMinigameEdit = [this]() { if (cb_OnToggleTapperToolbar) cb_OnToggleTapperToolbar(false); ShowTools(); if (m_pg) BuildPropertyGrid(m_pg); };
		m_tapperEditor->cb_OnRebuildPropertyGrid = [this]() { if (m_pg) BuildPropertyGrid(m_pg); };
	}
	return m_tapperEditor;
}

QuickmaniaEditor* RomEditor::GetOrCreateQuickmaniaEditor() {
	if (!m_quickmaniaEditor && m_toolsContainer) {
		m_quickmaniaEditor = new QuickmaniaEditor(m_canvas, m_projectManager, m_contentBrowser, m_statusBar, m_editorTitle, m_toolsContainer);
		m_quickmaniaEditor->cb_OnExitMinigameEdit = [this]() { if (cb_OnToggleQuickmaniaToolbar) cb_OnToggleQuickmaniaToolbar(false); ShowTools(); if (m_pg) BuildPropertyGrid(m_pg); };
		m_quickmaniaEditor->cb_OnRebuildPropertyGrid = [this]() { if (m_pg) BuildPropertyGrid(m_pg); };
	}
	return m_quickmaniaEditor;
}

MathEditor* RomEditor::GetOrCreateMathEditor() {
	if (!m_mathEditor && m_toolsContainer) {
		m_mathEditor = new MathEditor(m_canvas, m_projectManager, m_statusBar, m_editorTitle, m_toolsContainer);
		m_mathEditor->cb_OnExitMinigameEdit = [this]() { if (cb_OnToggleMathToolbar) cb_OnToggleMathToolbar(false); ShowTools(); if (m_pg) BuildPropertyGrid(m_pg); };
		m_mathEditor->cb_OnRebuildPropertyGrid = [this]() { if (m_pg) BuildPropertyGrid(m_pg); };
	}
	return m_mathEditor;
}

PoemsEditor* RomEditor::GetOrCreatePoemsEditor() {
	if (!m_poemsEditor && m_toolsContainer) {
		m_poemsEditor = new PoemsEditor(m_canvas, m_projectManager, m_statusBar, m_editorTitle, m_toolsContainer);
		m_poemsEditor->cb_OnExitMinigameEdit = [this]() { if (cb_OnTogglePoemsToolbar) cb_OnTogglePoemsToolbar(false); ShowTools(); if (m_pg) BuildPropertyGrid(m_pg); };
		m_poemsEditor->cb_OnRebuildPropertyGrid = [this]() { if (m_pg) BuildPropertyGrid(m_pg); };
	}
	return m_poemsEditor;
}

ZemepisEditor* RomEditor::GetOrCreateZemepisEditor() {
	if (!m_zemepisEditor && m_toolsContainer) {
		m_zemepisEditor = new ZemepisEditor(m_canvas, m_projectManager, m_statusBar, m_editorTitle, m_toolsContainer);
		m_zemepisEditor->cb_OnExitMinigameEdit = [this]() { if (cb_OnToggleZemepisToolbar) cb_OnToggleZemepisToolbar(false); ShowTools(); if (m_pg) BuildPropertyGrid(m_pg); };
		m_zemepisEditor->cb_OnRebuildPropertyGrid = [this]() { if (m_pg) BuildPropertyGrid(m_pg); };
	}
	return m_zemepisEditor;
}

OmalEditor* RomEditor::GetOrCreateOmalEditor() {
	if (!m_omalEditor && m_toolsContainer) {
		m_omalEditor = new OmalEditor(m_canvas, m_projectManager, m_statusBar, m_editorTitle, m_toolsContainer);
		m_omalEditor->cb_OnExitMinigameEdit = [this]() { if (cb_OnToggleOmalToolbar) cb_OnToggleOmalToolbar(false); ShowTools(); if (m_pg) BuildPropertyGrid(m_pg); };
		m_omalEditor->cb_OnRebuildPropertyGrid = [this]() { if (m_pg) BuildPropertyGrid(m_pg); };
	}
	return m_omalEditor;
}

KsichtyEditor* RomEditor::GetOrCreateKsichtyEditor() {
	if (!m_ksichtyEditor && m_toolsContainer) {
		m_ksichtyEditor = new KsichtyEditor(m_canvas, m_projectManager, m_statusBar, m_editorTitle, m_toolsContainer);
		m_ksichtyEditor->cb_OnExitMinigameEdit = [this]() { if (cb_OnToggleKsichtyToolbar) cb_OnToggleKsichtyToolbar(false); ShowTools(); if (m_pg) BuildPropertyGrid(m_pg); };
		m_ksichtyEditor->cb_OnRebuildPropertyGrid = [this]() { if (m_pg) BuildPropertyGrid(m_pg); };
	}
	return m_ksichtyEditor;
}

PexesoEditor* RomEditor::GetOrCreatePexesoEditor() {
	if (!m_pexesoEditor && m_toolsContainer) {
		m_pexesoEditor = new PexesoEditor(m_canvas, m_projectManager, m_statusBar, m_editorTitle, m_toolsContainer);
		m_pexesoEditor->cb_OnExitMinigameEdit = [this]() { if (cb_OnTogglePexesoToolbar) cb_OnTogglePexesoToolbar(false); ShowTools(); if (m_pg) BuildPropertyGrid(m_pg); };
		m_pexesoEditor->cb_OnRebuildPropertyGrid = [this]() { if (m_pg) BuildPropertyGrid(m_pg); };
	}
	return m_pexesoEditor;
}

PuzzleEditor* RomEditor::GetOrCreatePuzzleEditor() {
	if (!m_puzzleEditor && m_toolsContainer) {
		m_puzzleEditor = new PuzzleEditor(m_canvas, m_projectManager, m_statusBar, m_editorTitle, m_toolsContainer);
		m_puzzleEditor->cb_OnExitMinigameEdit = [this]() { if (cb_OnTogglePuzzleToolbar) cb_OnTogglePuzzleToolbar(false); ShowTools(); if (m_pg) BuildPropertyGrid(m_pg); };
		m_puzzleEditor->cb_OnRebuildPropertyGrid = [this]() { if (m_pg) BuildPropertyGrid(m_pg); };
	}
	return m_puzzleEditor;
}

Puzzle2Editor* RomEditor::GetOrCreatePuzzle2Editor() {
	if (!m_puzzle2Editor && m_toolsContainer) {
		m_puzzle2Editor = new Puzzle2Editor(m_canvas, m_projectManager, m_contentBrowser, m_statusBar, m_editorTitle, m_toolsContainer);
		m_puzzle2Editor->cb_OnExitMinigameEdit = [this]() { if (cb_OnTogglePuzzle2Toolbar) cb_OnTogglePuzzle2Toolbar(false); ShowTools(); RestoreContentBrowserSprites(); if (m_pg) BuildPropertyGrid(m_pg); };
		m_puzzle2Editor->cb_OnRebuildPropertyGrid = [this]() { if (m_pg) BuildPropertyGrid(m_pg); };
	}
	return m_puzzle2Editor;
}

Puzzle3dEditor* RomEditor::GetOrCreatePuzzle3dEditor() {
	if (!m_puzzle3dEditor && m_toolsContainer) {
		m_puzzle3dEditor = new Puzzle3dEditor(m_canvas, m_projectManager, m_contentBrowser, m_statusBar, m_editorTitle, m_toolsContainer);
		m_puzzle3dEditor->cb_OnExitMinigameEdit = [this]() { if (cb_OnTogglePuzzle3dToolbar) cb_OnTogglePuzzle3dToolbar(false); ShowTools(); RestoreContentBrowserSprites(); if (m_pg) BuildPropertyGrid(m_pg); };
		m_puzzle3dEditor->cb_OnRebuildPropertyGrid = [this]() { if (m_pg) BuildPropertyGrid(m_pg); };
	}
	return m_puzzle3dEditor;
}

KrizovkaEditor* RomEditor::GetOrCreateKrizovkaEditor() {
	if (!m_krizovkaEditor && m_toolsContainer) {
		m_krizovkaEditor = new KrizovkaEditor(m_canvas, m_projectManager, m_contentBrowser, m_statusBar, m_editorTitle, m_toolsContainer);
		m_krizovkaEditor->cb_OnExitMinigameEdit = [this]() { if (cb_OnToggleKrizovkaToolbar) cb_OnToggleKrizovkaToolbar(false); ShowTools(); RestoreContentBrowserSprites(); if (m_pg) BuildPropertyGrid(m_pg); };
		m_krizovkaEditor->cb_OnRebuildPropertyGrid = [this]() { if (m_pg) BuildPropertyGrid(m_pg); };
	}
	return m_krizovkaEditor;
}

EnglishEditor* RomEditor::GetOrCreateEnglishEditor() {
	if (!m_englishEditor && m_toolsContainer) {
		m_englishEditor = new EnglishEditor(m_canvas, m_projectManager, m_contentBrowser, m_statusBar, m_editorTitle, m_toolsContainer);
		m_englishEditor->cb_OnExitMinigameEdit = [this]() { if (cb_OnToggleEnglishToolbar) cb_OnToggleEnglishToolbar(false); ShowTools(); if (m_pg) BuildPropertyGrid(m_pg); };
		m_englishEditor->cb_OnRebuildPropertyGrid = [this]() { if (m_pg) BuildPropertyGrid(m_pg); };
	}
	return m_englishEditor;
}

MainMenuEditor* RomEditor::GetOrCreateMainMenuEditor() {
	if (!m_mainMenuEditor && m_toolsContainer) {
		m_mainMenuEditor = new MainMenuEditor(m_canvas, m_projectManager, m_statusBar, m_editorTitle, m_toolsContainer);
		m_mainMenuEditor->cb_OnExitMinigameEdit = [this]() { if (cb_OnToggleMainMenuToolbar) cb_OnToggleMainMenuToolbar(false); ShowTools(); if (m_pg) BuildPropertyGrid(m_pg); };
		m_mainMenuEditor->cb_OnRebuildPropertyGrid = [this]() { if (m_pg) BuildPropertyGrid(m_pg); };
	}
	return m_mainMenuEditor;
}

MainMenu2Editor* RomEditor::GetOrCreateMainMenu2Editor() {
	if (!m_mainMenu2Editor && m_toolsContainer) {
		m_mainMenu2Editor = new MainMenu2Editor(m_canvas, m_projectManager, m_statusBar, m_editorTitle, m_toolsContainer);
		m_mainMenu2Editor->cb_OnExitMinigameEdit = [this]() { if (cb_OnToggleMainMenu2Toolbar) cb_OnToggleMainMenu2Toolbar(false); ShowTools(); if (m_pg) BuildPropertyGrid(m_pg); };
		m_mainMenu2Editor->cb_OnRebuildPropertyGrid = [this]() { if (m_pg) BuildPropertyGrid(m_pg); };
	}
	return m_mainMenu2Editor;
}

GratulaceEditor* RomEditor::GetOrCreateGratulaceEditor() {
	if (!m_gratulaceEditor && m_toolsContainer) {
		m_gratulaceEditor = new GratulaceEditor(m_canvas, m_projectManager, m_statusBar, m_editorTitle, m_toolsContainer);
		m_gratulaceEditor->cb_OnExitMinigameEdit = [this]() { if (cb_OnToggleGratulaceToolbar) cb_OnToggleGratulaceToolbar(false); ShowTools(); if (m_pg) BuildPropertyGrid(m_pg); };
		m_gratulaceEditor->cb_OnRebuildPropertyGrid = [this]() { if (m_pg) BuildPropertyGrid(m_pg); };
	}
	return m_gratulaceEditor;
}

void RomEditor::UpdateTitleDirtyState() {
	if (!m_editorTitle) return;
	wxString label = m_editorTitle->GetLabel();
	if (m_isDirty || HasUnsavedSprChanges()) {
		if (!label.EndsWith(" *")) m_editorTitle->SetLabel(label + " *");
	}
	else {
		if (label.EndsWith(" *")) m_editorTitle->SetLabel(label.Left(label.Length() - 2));
	}
}

// Scans exported archives and Edited/ to populate the 6 ROM layer dropdowns plus the active .spr's GFX file.
void RomEditor::PopulateDropdowns() {
	if (!m_toolsPanel || !m_canvas) return;
	m_isUpdatingUI = true;

	std::vector<std::string> ans, cbx, flt, lay, pth, spr, gfx;

	auto scanDir = [&](const std::filesystem::path& dir) {
		if (!std::filesystem::exists(dir)) return;
		for (const auto& entry : std::filesystem::recursive_directory_iterator(dir)) {
			if (entry.is_regular_file()) {
				std::string ext = entry.path().extension().string();
				std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);

				std::string rel = std::filesystem::relative(entry.path(), dir).string();
				std::replace(rel.begin(), rel.end(), '\\', '/');

				if (ext == ".ans") ans.push_back(rel);
				else if (ext == ".cbx") cbx.push_back(rel);
				else if (ext == ".flt") flt.push_back(rel);
				else if (ext == ".lay") lay.push_back(rel);
				else if (ext == ".pth") pth.push_back(rel);
				else if (ext == ".spr") spr.push_back(rel);
				else if (ext == ".gfx") gfx.push_back(rel);
			}
		}
		};

	std::filesystem::path editRoot = m_projectManager->GetCurrentProject().projectRoot / "Edit";
	scanDir(editRoot / ("Exported-" + m_projectManager->GetCurrentProject().primaryGameRes));
	scanDir(editRoot / "Exported-speech.res");
	for (const auto& patchName : m_projectManager->GetPatchResFiles()) {
		scanDir(editRoot / ("Exported-" + patchName));
	}
	scanDir(editRoot / "Edited");

	auto fillChoice = [](wxChoice* choice, const std::vector<std::string>& items, std::string current) {
		if (!choice) return;
		choice->Clear();
		choice->Append("--- Žádný ---");
		int sel = 0;

		std::replace(current.begin(), current.end(), '\\', '/');
		std::transform(current.begin(), current.end(), current.begin(), ::tolower);

		for (size_t i = 0; i < items.size(); ++i) {
			choice->Append(items[i]);

			std::string itemLower = items[i];
			std::transform(itemLower.begin(), itemLower.end(), itemLower.begin(), ::tolower);

			if (itemLower == current) sel = (int)(i + 1);
		}
		choice->SetSelection(sel);
		};

	RomScene& scn = m_canvas->GetLayerDataMutable();
	fillChoice(m_toolsPanel->ChC_ANSFile, ans, scn.ansPath);
	fillChoice(m_toolsPanel->ChC_CbxFile, cbx, scn.cbxPath);
	fillChoice(m_toolsPanel->ChC_FltFile, flt, scn.fltPath);
	fillChoice(m_toolsPanel->ChC_LayFile, lay, scn.layPath);
	fillChoice(m_toolsPanel->ChC_PthFile, pth, scn.pthPath);
	fillChoice(m_toolsPanel->ChC_SprFile, spr, scn.sprPath);

	// Detect the primary .gfx referenced by the active .spr file
	std::string currentGfx = "";
	if (!scn.sprPath.empty()) {
		std::filesystem::path realSprPath = ResolveInternalPath(editRoot, scn.sprPath);
		if (!realSprPath.empty()) {
			auto sprites = SprDecoder::GetGfxPaths(realSprPath);
			if (!sprites.empty()) {
				currentGfx = sprites[0].gfxPath;
			}
		}
	}

	auto dedupe = [](std::vector<std::string>& vec) {
		std::map<std::string, std::string> uniq;
		for (const auto& s : vec) {
			std::string k = s;
			std::transform(k.begin(), k.end(), k.begin(), ::tolower);
			uniq[k] = s;
		}
		vec.clear();
		for (const auto& [k, v] : uniq) vec.push_back(v);
		};
	dedupe(ans); dedupe(cbx); dedupe(flt); dedupe(lay); dedupe(pth); dedupe(spr); dedupe(gfx);

	fillChoice(m_toolsPanel->ChC_GfxFile, gfx, currentGfx);
	m_isUpdatingUI = false;
}

void RomEditor::UpdateToolsUI() {
	if (!m_toolsPanel || !m_canvas) return;

	m_isUpdatingUI = true;
	bool isEdit = m_canvas->IsEditMode();
	m_toolsPanel->Enable(isEdit);

	std::string lowerPath = m_relativePath;
	std::transform(lowerPath.begin(), lowerPath.end(), lowerPath.begin(), ::tolower);
	bool isAdv = (lowerPath.find("adv/") != std::string::npos || lowerPath.find("adv\\") != std::string::npos);

	m_toolsPanel->Btn_MiniGameEdit->Enable(isEdit && !isAdv);
	m_isUpdatingUI = false;
}

void RomEditor::ShowTools() {
	if (!m_toolsPanel || !m_toolsContainer) return;
	for (auto node = m_toolsContainer->GetChildren().GetFirst(); node; node = node->GetNext()) {
		if (node->GetData() != m_toolsPanel) node->GetData()->Hide();
	}
	wxSizer* sizer = m_toolsContainer->GetSizer();
	if (!sizer) { sizer = new wxBoxSizer(wxVERTICAL); m_toolsContainer->SetSizer(sizer); }
	sizer->Clear(false);
	sizer->Add(m_toolsPanel, 1, wxEXPAND | wxALL, 0);
	m_toolsPanel->Show();
	UpdateToolsUI();
	m_toolsContainer->Layout();
}

void RomEditor::HideTools() {
	if (m_toolsPanel) m_toolsPanel->Hide();
}

void RomEditor::SyncTabs() {
	if (!m_toolsContainer) return;
	wxWindow* pagePanel = m_toolsContainer->GetParent();
	if (pagePanel) {
		wxBookCtrlBase* notebook = dynamic_cast<wxBookCtrlBase*>(pagePanel->GetParent());
		if (notebook) {
			for (size_t i = 0; i < notebook->GetPageCount(); i++) {
				if (notebook->GetPage(i) == pagePanel) {
					notebook->SetSelection(m_canvas->IsEditMode() ? i : 0);
					break;
				}
			}
		}
	}
}

void RomEditor::OnAction(EditorAction action) {
	if (action == EditorAction::SaveMemory) {
		Save();
	}
	else if (action == EditorAction::ToggleEditMode) {
		if (!m_canvas) return;
		bool isEditing = !m_canvas->IsEditMode();
		m_canvas->SetEditMode(isEditing);

		if (m_statusBar) m_statusBar->SetStatusText(isEditing ? L"Režim úprav ROM AKTIVOVÁN." : L"Režim úprav ROM VYPNUT.");

		UpdateToolsUI();
		SyncTabs();
	}
}

// Frees all lazily allocated minigame sub-editors.
RomEditor::~RomEditor() {
	delete m_exeMinigameEditor; m_exeMinigameEditor = nullptr;
	delete m_mga0Editor;        m_mga0Editor = nullptr;
	delete m_mga1Editor;        m_mga1Editor = nullptr;
	delete m_mga2Editor;        m_mga2Editor = nullptr;
	delete m_mga3Editor;        m_mga3Editor = nullptr;
	delete m_atomixEditor;      m_atomixEditor = nullptr;
	delete m_locoEditor;        m_locoEditor = nullptr;
	delete m_ughEditor;         m_ughEditor = nullptr;
	delete m_boulderEditor;     m_boulderEditor = nullptr;
	delete m_arkEditor;         m_arkEditor = nullptr;
	delete m_quixyEditor;       m_quixyEditor = nullptr;
	delete m_astroEditor;       m_astroEditor = nullptr;
	delete m_xquestEditor;      m_xquestEditor = nullptr;
	delete m_tapperEditor;      m_tapperEditor = nullptr;
	delete m_quickmaniaEditor;  m_quickmaniaEditor = nullptr;
	delete m_mathEditor;        m_mathEditor = nullptr;
	delete m_poemsEditor;       m_poemsEditor = nullptr;
	delete m_zemepisEditor;     m_zemepisEditor = nullptr;
	delete m_omalEditor;        m_omalEditor = nullptr;
	delete m_ksichtyEditor;     m_ksichtyEditor = nullptr;
	delete m_pexesoEditor;      m_pexesoEditor = nullptr;
	delete m_puzzleEditor;      m_puzzleEditor = nullptr;
	delete m_puzzle2Editor;     m_puzzle2Editor = nullptr;
	delete m_puzzle3dEditor;    m_puzzle3dEditor = nullptr;
	delete m_krizovkaEditor;    m_krizovkaEditor = nullptr;
	delete m_englishEditor;     m_englishEditor = nullptr;
	delete m_mainMenuEditor;    m_mainMenuEditor = nullptr;
	delete m_mainMenu2Editor;   m_mainMenu2Editor = nullptr;
	delete m_gratulaceEditor;   m_gratulaceEditor = nullptr;

	m_sprCustomNames.clear();
}

std::filesystem::path RomEditor::ResolveInternalPath(const std::filesystem::path& editRoot, const std::string& internalPath) {
	if (m_projectManager) {
		auto resolved = m_projectManager->ResolveGameFile(internalPath);
		if (!resolved.empty() && std::filesystem::exists(resolved)) return resolved;
	}
	std::string normalized = internalPath;
	std::replace(normalized.begin(), normalized.end(), '\\', '/');
	std::filesystem::path tryDirect = editRoot / normalized;
	return std::filesystem::exists(tryDirect) ? tryDirect : std::filesystem::path();
}

void RomEditor::OnPolyCheckboxToggled(wxCommandEvent& event) {
	int polyId = event.GetId() - 10000;
	if (m_canvas) m_canvas->SetPolygonVisibility(polyId, event.IsChecked());
}

void RomEditor::OnPathCheckboxToggled(wxCommandEvent& event) {
	int pathId = event.GetId() - 20000;
	if (m_canvas) m_canvas->SetPathVisibility(pathId, event.IsChecked());
}

void RomEditor::OnSprCheckboxToggled(wxCommandEvent& event) {
	int sprId = event.GetId() - 30000;
	if (m_canvas) {
		m_canvas->SetSpriteVisibility(sprId, event.IsChecked());
	}
}

// Exits any active minigame sub-editor, clears RomCanvas, and resets sidebars and content browser.
void RomEditor::Clear() {
	if (m_exeMinigameEditor && m_exeMinigameEditor->IsActive()) m_exeMinigameEditor->ExitEditMode();
	if (m_mga0Editor && m_mga0Editor->IsActive()) m_mga0Editor->ExitEditMode();
	if (m_mga1Editor && m_mga1Editor->IsActive()) m_mga1Editor->ExitEditMode();
	if (m_mga2Editor && m_mga2Editor->IsActive()) m_mga2Editor->ExitEditMode();
	if (m_mga3Editor && m_mga3Editor->IsActive()) m_mga3Editor->ExitEditMode();
	if (m_atomixEditor && m_atomixEditor->IsActive()) m_atomixEditor->ExitEditMode();
	if (m_locoEditor && m_locoEditor->IsActive()) m_locoEditor->ExitEditMode();
	if (m_ughEditor && m_ughEditor->IsActive()) m_ughEditor->ExitEditMode();
	if (m_boulderEditor && m_boulderEditor->IsActive()) m_boulderEditor->ExitEditMode();
	if (m_arkEditor && m_arkEditor->IsActive()) m_arkEditor->ExitEditMode();
	if (m_quixyEditor && m_quixyEditor->IsActive()) m_quixyEditor->ExitEditMode();
	if (m_astroEditor && m_astroEditor->IsActive()) m_astroEditor->ExitEditMode();
	if (m_xquestEditor && m_xquestEditor->IsActive()) m_xquestEditor->ExitEditMode();
	if (m_tapperEditor && m_tapperEditor->IsActive()) m_tapperEditor->ExitEditMode();
	if (m_quickmaniaEditor && m_quickmaniaEditor->IsActive()) m_quickmaniaEditor->ExitEditMode();
	if (m_mathEditor && m_mathEditor->IsActive()) m_mathEditor->ExitEditMode();
	if (m_poemsEditor && m_poemsEditor->IsActive()) m_poemsEditor->ExitEditMode();
	if (m_zemepisEditor && m_zemepisEditor->IsActive()) m_zemepisEditor->ExitEditMode();
	if (m_omalEditor && m_omalEditor->IsActive()) m_omalEditor->ExitEditMode();
	if (m_ksichtyEditor && m_ksichtyEditor->IsActive()) m_ksichtyEditor->ExitEditMode();
	if (m_pexesoEditor && m_pexesoEditor->IsActive()) m_pexesoEditor->ExitEditMode();
	if (m_puzzleEditor && m_puzzleEditor->IsActive()) m_puzzleEditor->ExitEditMode();
	if (m_puzzle2Editor && m_puzzle2Editor->IsActive()) m_puzzle2Editor->ExitEditMode();
	if (m_puzzle3dEditor && m_puzzle3dEditor->IsActive()) m_puzzle3dEditor->ExitEditMode();
	if (m_krizovkaEditor && m_krizovkaEditor->IsActive()) m_krizovkaEditor->ExitEditMode();
	if (m_englishEditor && m_englishEditor->IsActive()) m_englishEditor->ExitEditMode();
	if (m_mainMenuEditor && m_mainMenuEditor->IsActive()) m_mainMenuEditor->ExitEditMode();
	if (m_mainMenu2Editor && m_mainMenu2Editor->IsActive()) m_mainMenu2Editor->ExitEditMode();
	if (m_gratulaceEditor && m_gratulaceEditor->IsActive()) m_gratulaceEditor->ExitEditMode();

	if (m_canvas) {
		if (m_canvas->IsEditMode()) OnAction(EditorAction::ToggleEditMode);
		m_canvas->ClearCanvas();
	}
	m_currentFrames.clear();
	m_currentFrameNames.clear();
	if (m_contentBrowser) m_contentBrowser->DeleteAllItems();
	if (m_polySidebarSizer) m_polySidebarSizer->Clear(true);
	if (m_pathSidebarSizer) m_pathSidebarSizer->Clear(true);
	if (m_sprSidebarSizer) m_sprSidebarSizer->Clear(true);

	m_isDirty = false;
	UpdateTitleDirtyState();
}

// Loads a .rom file into RomCanvas, resolves persons.pid styles, populates layer dropdowns,
// builds the visual legend sidebars (CBX, PTH, SPR), and fills the sprite content browser.
void RomEditor::LoadFile(const std::string& relativePath, const std::filesystem::path& editRoot) {
	Clear();
	m_relativePath = relativePath;
	std::filesystem::path fullPath = editRoot / relativePath;
	m_fileName = fullPath.filename().string();
	m_isDirty = false;

	if (m_statusBar) m_statusBar->SetStatusText("Načítání ROM kompozice...");

	bool isRom = m_projectManager->GetCurrentProject().isRomanian;

	if (m_canvas->LoadRomFile(fullPath.string(), editRoot, m_projectManager->GetCurrentProject().cdrIssue, isRom)) {
		if (m_statusBar) m_statusBar->SetStatusText("ROM kompozice načtena.");

		// Load persons.pid speaker colors/fonts and overlay any saved DB modifications
		m_pidMap.clear();
		std::filesystem::path pidPath = m_projectManager->ResolveGameFile("persons.pid");

		if (std::filesystem::exists(pidPath)) {
			PidScene pidScene = PidDecoder::Decode(pidPath);
			for (const auto& pe : pidScene.entries) {
				m_pidMap[pe.characterId] = pe;
			}
			auto pidMods = m_projectManager->GetAllPidModifications("Exported-cdromek.res/persons.pid");
			for (const auto& mod : pidMods) {
				if (m_pidMap.count(mod.characterId)) {
					m_pidMap[mod.characterId].color = wxColour(mod.r, mod.g, mod.b);
					m_pidMap[mod.characterId].fontId = mod.fontId;
				}
			}
		}
		m_canvas->SetPidMap(m_pidMap);

		PopulateDropdowns();

		int savedBg = m_projectManager->GetRomBackground(m_relativePath);
		if (savedBg != -1) {
			m_canvas->SetBackgroundIndex(savedBg);
		}

		// Build visual legend sidebars for CBX polygons, PTH paths, and SPR sprites
		bool isDark = wxSystemSettings::GetAppearance().IsDark();
		wxColour headerFg = isDark ? wxColour(200, 200, 200) : wxSystemSettings::GetColour(wxSYS_COLOUR_WINDOWTEXT);
		wxColour itemFg = isDark ? wxColour(220, 220, 220) : wxSystemSettings::GetColour(wxSYS_COLOUR_WINDOWTEXT);

		m_polySidebarSizer->Clear(true);
		int polyCount = m_canvas->GetPolygonCount();
		if (polyCount > 0) {
			wxStaticText* header = new wxStaticText(m_polySidebar, wxID_ANY, "Seznam kolizí:");
			header->SetForegroundColour(headerFg);
			header->SetFont(wxFont(10, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD));
			m_polySidebarSizer->Add(header, 0, wxALL, 5);

			for (int i = 0; i < polyCount; ++i) {
				CbxPolygon* poly = m_canvas->GetPolygon(i);
				wxBoxSizer* rowSizer = new wxBoxSizer(wxHORIZONTAL);
				wxPanel* colorSquare = new wxPanel(m_polySidebar, wxID_ANY, wxDefaultPosition, wxSize(14, 14), wxBORDER_SIMPLE);
				colorSquare->SetBackgroundColour(poly->color);

				wxStaticText* lbl = new wxStaticText(m_polySidebar, wxID_ANY, wxString::Format("Kolize ID %d (Index %d)", poly->cbxId, poly->id));
				lbl->SetForegroundColour(itemFg);

				rowSizer->Add(colorSquare, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 8);
				rowSizer->Add(lbl, 1, wxALIGN_CENTER_VERTICAL, 0);
				m_polySidebarSizer->Add(rowSizer, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 5);
			}
		}

		m_pathSidebarSizer->Clear(true);
		int pathCount = m_canvas->GetPathCount();
		if (pathCount > 0) {
			wxStaticText* header = new wxStaticText(m_pathSidebar, wxID_ANY, "Navigační cesty:");
			header->SetForegroundColour(headerFg);
			header->SetFont(wxFont(10, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD));
			m_pathSidebarSizer->Add(header, 0, wxALL, 5);

			for (int i = 0; i < pathCount; ++i) {
				PthPath* path = m_canvas->GetPath(i);
				wxBoxSizer* rowSizer = new wxBoxSizer(wxHORIZONTAL);
				wxPanel* colorSquare = new wxPanel(m_pathSidebar, wxID_ANY, wxDefaultPosition, wxSize(14, 14), wxBORDER_SIMPLE);
				colorSquare->SetBackgroundColour(path->color);

				wxStaticText* lbl = new wxStaticText(m_pathSidebar, wxID_ANY, wxString::Format("Nav. cesta - %d", path->id));
				lbl->SetForegroundColour(itemFg);

				rowSizer->Add(colorSquare, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 8);
				rowSizer->Add(lbl, 1, wxALIGN_CENTER_VERTICAL, 0);
				m_pathSidebarSizer->Add(rowSizer, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 5);
			}
		}

		m_sprSidebarSizer->Clear(true);
		int sprCount = m_canvas->GetSpriteCount();
		if (sprCount > 0) {
			wxStaticText* header = new wxStaticText(m_sprSidebar, wxID_ANY, "Aktivní objekty:");
			header->SetForegroundColour(headerFg);
			header->SetFont(wxFont(10, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD));
			m_sprSidebarSizer->Add(header, 0, wxALL, 5);

			for (int i = 0; i < sprCount; ++i) {
				CpalSceneSprite* spr = m_canvas->GetSceneSprite(i);
				wxBoxSizer* rowSizer = new wxBoxSizer(wxHORIZONTAL);
				wxPanel* colorSquare = new wxPanel(m_sprSidebar, wxID_ANY, wxDefaultPosition, wxSize(14, 14), wxBORDER_SIMPLE);
				colorSquare->SetBackgroundColour(wxColour(150, 150, 255));

				wxStaticText* lbl = new wxStaticText(m_sprSidebar, wxID_ANY, spr->label);
				lbl->SetForegroundColour(itemFg);

				rowSizer->Add(colorSquare, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 8);
				rowSizer->Add(lbl, 1, wxALIGN_CENTER_VERTICAL, 0);
				m_sprSidebarSizer->Add(rowSizer, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 5);
			}
		}

		m_polySidebar->Layout();
		m_pathSidebar->Layout();
		m_sprSidebar->Layout();
		m_polySidebar->SetMinSize(m_polySidebarSizer->CalcMin());
		m_pathSidebar->SetMinSize(m_pathSidebarSizer->CalcMin());
		m_sprSidebar->SetMinSize(m_sprSidebarSizer->CalcMin());

		if (wxWindow* container = m_polySidebar->GetParent()) {
			container->Layout();
			container->FitInside();
		}

		// Populate the bottom content browser with centered 128x128 thumbnails for all room sprites
		if (sprCount > 0 && m_contentBrowser) {
			m_currentFrames.clear();
			m_currentFrameNames.clear();
			m_contentBrowser->DeleteAllItems();

			wxImageList* browserImages = new wxImageList(128, 128, true);

			for (int i = 0; i < sprCount; ++i) {
				CpalSceneSprite* sp = m_canvas->GetSceneSprite(i);
				if (!sp->bmp.IsOk()) continue;

				wxImage img = sp->bmp.ConvertToImage();
				if (!img.IsOk()) continue;

				int origW = img.GetWidth();
				int origH = img.GetHeight();
				float scale = std::min(128.0f / static_cast<float>(origW), 128.0f / static_cast<float>(origH));
				if (scale > 1.0f) scale = 1.0f;

				int newW = std::max(1, static_cast<int>(origW * scale));
				int newH = std::max(1, static_cast<int>(origH * scale));
				wxImage scaledImg = (scale < 1.0f) ? img.Scale(newW, newH, wxIMAGE_QUALITY_HIGH) : img;

				wxImage paddedImg(128, 128, true);
				paddedImg.InitAlpha();
				for (int y = 0; y < 128; ++y) {
					for (int x = 0; x < 128; ++x) paddedImg.SetAlpha(x, y, 0);
				}

				int pasteX = (128 - newW) / 2;
				int pasteY = (128 - newH) / 2;
				paddedImg.Paste(scaledImg, pasteX, pasteY);

				browserImages->Add(wxBitmap(paddedImg));
				m_currentFrames.push_back(img);
			}

			m_contentBrowser->AssignImageList(browserImages, wxIMAGE_LIST_NORMAL);

			for (int i = 0; i < sprCount; ++i) {
				CpalSceneSprite* sp = m_canvas->GetSceneSprite(i);

				wxListItem item;
				item.SetId(i);
				item.SetImage(i);
				item.SetData(i);
				item.SetText(wxString::Format("[%s] #%d (Z:%d %s)",
					sp->gfxName.c_str(),
					sp->sprId,
					sp->z,
					sp->isVisible ? "VID" : "SKR"));

				m_contentBrowser->InsertItem(item);
			}

			if (m_statusBar) m_statusBar->SetStatusText(wxString::Format("ROM kompozice načtena: %d objektů v .spr", sprCount));
		}
	}
	else {
		if (m_statusBar) m_statusBar->SetStatusText("Chyba při čtení ROM souboru. Soubor je možná poškozen.");
	}
}

// Rebuilds the PropertyGrid with ROM metadata, detected minigame inspector sections, and visible room layers
// (preserving previous category expansion states across rebuilds).
void RomEditor::BuildPropertyGrid(wxPropertyGrid* pg) {
	if (!m_canvas) return;

	m_isUpdatingPG = true;
	m_pg = pg;

	// Snapshot category expansion states before clearing
	if (pg->GetRoot()) {
		wxPropertyGridIterator it = pg->GetIterator(wxPG_ITERATE_ALL);
		for (; !it.AtEnd(); it++) {
			wxPGProperty* p = *it;
			if (p->IsCategory()) {
				m_pgExpansionStates[p->GetName()] = p->IsExpanded();
			}
		}
	}

	pg->Clear();

	wxPGProperty* catRomBase = pg->Append(new wxPropertyCategory(_("Obecné vlastnosti a Pozadí"), "Cat_ROM_Base"));

	const auto& bgNames = m_canvas->GetAvailableBackgroundNames();
	if (!bgNames.empty()) {
		wxPGChoices bgChoices;
		for (size_t i = 0; i < bgNames.size(); ++i) {
			bgChoices.Add(bgNames[i], i);
		}
		pg->AppendIn(catRomBase, new wxEnumProperty("Vybrat pozadí", "rom_bg_select", bgChoices, m_canvas->GetCurrentBackgroundIndex()));
	}

	const RomScene& layers = m_canvas->GetLayerData();

	pg->AppendIn(catRomBase, new wxIntProperty("Šířka scény (px)", "rom_w", layers.width))->Enable(false);
	pg->AppendIn(catRomBase, new wxIntProperty("Výška scény (px)", "rom_h", layers.height))->Enable(false);

	wxPGProperty* catRomFiles = pg->AppendIn(catRomBase, new wxPropertyCategory(_("Složení ROM (Detekované soubory)"), "Cat_ROM_Files"));

	wxPGProperty* pSprFile = pg->AppendIn(catRomFiles, new wxStringProperty(_("2D Grafika (.spr)"), "Grafika", wxString(layers.sprPath.empty() ? "Nenalezeno" : layers.sprPath)));
	if (pSprFile) pg->SetPropertyReadOnly(pSprFile, true);

	wxPGProperty* pCbxFile = pg->AppendIn(catRomFiles, new wxStringProperty(_("Kolize (.cbx)"), "Kolize", wxString(layers.cbxPath.empty() ? "Nenalezeno" : layers.cbxPath)));
	if (pCbxFile) pg->SetPropertyReadOnly(pCbxFile, true);

	wxPGProperty* pPthFile = pg->AppendIn(catRomFiles, new wxStringProperty(_("Cesty (.pth)"), "Cesty", wxString(layers.pthPath.empty() ? "Nenalezeno" : layers.pthPath)));
	if (pPthFile) pg->SetPropertyReadOnly(pPthFile, true);

	wxPGProperty* pAnsFile = pg->AppendIn(catRomFiles, new wxStringProperty(_("Logika (.ans)"), "Logika", wxString(layers.ansPath.empty() ? "Nenalezeno" : layers.ansPath)));
	if (pAnsFile) pg->SetPropertyReadOnly(pAnsFile, true);

	wxPGProperty* pFltFile = pg->AppendIn(catRomFiles, new wxStringProperty(_("Filtry (.flt)"), "Filtry", wxString(layers.fltPath.empty() ? "Nenalezeno" : layers.fltPath)));
	if (pFltFile) pg->SetPropertyReadOnly(pFltFile, true);

	wxPGProperty* pLayFile = pg->AppendIn(catRomFiles, new wxStringProperty(_("Z-Depth vrstvy (.lay)"), "Z-Depth", wxString(layers.layPath.empty() ? "Nenalezeno" : layers.layPath)));
	if (pLayFile) pg->SetPropertyReadOnly(pLayFile, true);

	// Minigame variant selector & active module inspector
	const auto& variants = m_canvas->GetMazeVariants();

	if (variants.size() > 1) {
		wxPGProperty* catMaze = pg->AppendIn(catRomBase, new wxPropertyCategory(_("Modul minihry:"), "Cat_MAZE_Base"));

		int currentSel = m_canvas->GetSelectedMazeIndex();
		wxPGChoices miniChoices;

		for (size_t i = 0; i < variants.size(); i++) {
			wxString label = variants[i].name;
			if (variants[i].type == MinigameType::Pacman) label += " (Houbař - Pac)";
			else if (variants[i].type == MinigameType::Laser) label += " (LaserMania - Laser)";
			else if (variants[i].type == MinigameType::Bomber) label += " (BomberGirl - Bomber)";
			else if (variants[i].type == MinigameType::Soko) label += " (Skladník - Soko)";
			else if (variants[i].type == MinigameType::Spinda) label += " (Splašenej Pinďa - Spinda)";
			else if (variants[i].type == MinigameType::Platfus) label += " (Plošiny - Platfus)";
			else if (variants[i].type == MinigameType::Worm) label += " (Housenka - Worm)";
			else if (variants[i].type == MinigameType::Atomix) label += " (Atomix - Atx)";
			else if (variants[i].type == MinigameType::Ark) label += " (Arkanoid - Ark)";
			else if (variants[i].type == MinigameType::English) label += " (Angličtina - En)";
			else if (variants[i].type == MinigameType::Galao) label += " (Raketky - Galao)";
			else if (variants[i].type == MinigameType::Flappy) label += " (Flappy - Flappy)";
			else if (variants[i].type == MinigameType::Pexeso) label += " (Pexeso - Pex)";
			else if (variants[i].type == MinigameType::Poems) label += " (Básničky - Peoms)";
			else if (variants[i].type == MinigameType::Puzzle) label += " (Skládačka - Puzzle)";
			else if (variants[i].type == MinigameType::Memo) label += " (Pamatovák - Memo)";
			else if (variants[i].type == MinigameType::Ugh) label += " (Ponorka - Ugh)";
			else if (variants[i].type == MinigameType::Loco) label += " (Vláček - Loco)";
			else if (variants[i].type == MinigameType::Math) label += " (Matematika - Math)";
			else if (variants[i].type == MinigameType::Omal) label += " (Omalovánky - Omal)";
			else if (variants[i].type == MinigameType::Ksichty) label += " (Ksichty - Ksichty)";
			else if (variants[i].type == MinigameType::Quixy) label += " (Kaňky - Quixy)";
			else if (variants[i].type == MinigameType::Kapky) label += " (Kapky - Color)";
			else if (variants[i].type == MinigameType::Astro) label += " (Astro - Astro)";
			else if (variants[i].type == MinigameType::Xixit) label += " (Xixit - Xixit)";
			else if (variants[i].type == MinigameType::Quickmania) label += " (Banditi - Quickmania)";
			else if (variants[i].type == MinigameType::KeyKill) label += " (Písař - KeyKill)";
			else if (variants[i].type == MinigameType::Pisk) label += " (Piškvorky - Pisk)";
			else if (variants[i].type == MinigameType::Zemepis) label += " (Zeměpis - Zem)";
			else if (variants[i].type == MinigameType::XQuest) label += " (Vesmírná cesta - xQuest)";
			else if (variants[i].type == MinigameType::Atomica) label += " (Atomica - Atomica)";
			else if (variants[i].type == MinigameType::Boulder) label += " (Bublanina - Boulder)";
			else if (variants[i].type == MinigameType::Tapper) label += " (Hladovci - Tapper)";
			else if (variants[i].type == MinigameType::Puzzle3D) label += " (3D Puzzle - Puzzle 3d)";
			else if (variants[i].type == MinigameType::Puzzle2) label += " (Puzzle - Puzzle 2)";
			else if (variants[i].type == MinigameType::MainMenu) label += " (Hlavní menu - Main Menu)";
			else if (variants[i].type == MinigameType::MainMenu2) label += " (Hlavní menu - Main Menu 2)";
			else if (variants[i].type == MinigameType::Gratulace) label += " (Gratulace - Gg)";

			if (variants[i].type == MinigameType::Checkers) {
				if (variants[i].name == "dama2") label += " (Malá Dáma - Zjednodušená - Checkers)";
				else label += " (Dáma - Checkers)";
			}

			if (i > 0 && !variants[i].isRegistered) label += " [Nenapojeno]";
			miniChoices.Add(label, i);
		}
		pg->AppendIn(catMaze, new wxEnumProperty("Načíst variantu INI", "maze_sel_mini", miniChoices, currentSel));

		if (currentSel > 0 && currentSel < variants.size() && !variants[currentSel].isRegistered) {
			wxPGProperty* pWarn = pg->AppendIn(catMaze, new wxStringProperty("Upozornění!", "maze_warn", "Není přihlášen v cdromek.ini!"));
			pg->SetPropertyReadOnly(pWarn, true);
			pg->SetPropertyTextColour(pWarn, wxColour(255, 50, 50));
			pg->SetPropertyBackgroundColour(pWarn, wxColour(60, 20, 20));
		}

		// =========================================================================
		// --- A. PACMAN ---
		// =========================================================================
		if (m_canvas->GetPacmanConfig().isCustomBlud) {
			const auto& pcfg = m_canvas->GetPacmanConfig();

			wxPGProperty* catGlobal = pg->AppendIn(catMaze, new wxPropertyCategory("Globální Nastavení Hry"));

			wxPGProperty* pWallX = pg->AppendIn(catGlobal, new wxIntProperty("Šířka buňky (WALLXSZ)", "pac_wallxsz", pcfg.wallXSz));
			if (pWallX) pg->SetPropertyReadOnly(pWallX, true);

			wxPGProperty* pWallY = pg->AppendIn(catGlobal, new wxIntProperty("Výška buňky (WALLYSZ)", "pac_wallysz", pcfg.wallYSz));
			if (pWallY) pg->SetPropertyReadOnly(pWallY, true);

			wxPGProperty* pFall = pg->AppendIn(catGlobal, new wxBoolProperty("Gravitace (fallenable)", "pac_fall", pcfg.fallEnable != 0));
			if (pFall) pg->SetPropertyReadOnly(pFall, true);

			wxPGProperty* pMusic = pg->AppendIn(catGlobal, new wxStringProperty("Hudba (music)", "pac_music", pcfg.music));
			if (pMusic) pg->SetPropertyReadOnly(pMusic, true);

			wxPGProperty* pChgTime = pg->AppendIn(catGlobal, new wxIntProperty("Trvání efektu (ms)", "pac_chgtime", pcfg.creatChgTime));
			if (pChgTime) pg->SetPropertyReadOnly(pChgTime, true);

			wxPGProperty* pAddTime = pg->AppendIn(catGlobal, new wxIntProperty("Spawn potvor (ms)", "pac_addtime", pcfg.creatAddTime));
			if (pAddTime) pg->SetPropertyReadOnly(pAddTime, true);

			if (!pcfg.sounds.empty()) {
				wxPGProperty* catSounds = pg->AppendIn(catMaze, new wxPropertyCategory("Přiřazené Zvuky"));
				for (const auto& kv : pcfg.sounds) {
					wxPGProperty* pSnd = pg->AppendIn(catSounds, new wxStringProperty(kv.first, "pac_snd_" + kv.first, kv.second));
					if (pSnd) pg->SetPropertyReadOnly(pSnd, true);
				}
				pg->Collapse(catSounds);
			}

			if (!pcfg.creatSpeeds.empty()) {
				wxPGProperty* catSpeeds = pg->AppendIn(catMaze, new wxPropertyCategory("Rychlosti Entit"));
				for (const auto& kv : pcfg.creatSpeeds) {
					wxString label = wxString::Format("Potvora Typ %d", kv.first);
					if (kv.first == 13) label = "Hráč (Pacman) Typ 13";
					else if (kv.first == 14) label = "Hráč Berserk Typ 14";

					wxPGProperty* pSpd = pg->AppendIn(catSpeeds, new wxIntProperty(label, "pac_spd_" + std::to_string(kv.first), kv.second));
					if (pSpd) pg->SetPropertyReadOnly(pSpd, true);
				}
				pg->Collapse(catSpeeds);
			}

			wxPGProperty* pShowGround = pg->AppendIn(catMaze, new wxBoolProperty("Zobrazit Podlahu (Ground)", "pac_show_ground", m_canvas->GetPacmanShowGround()));
			if (pShowGround) pg->SetPropertyAttribute(pShowGround, wxPG_BOOL_USE_CHECKBOX, true);

			wxPGProperty* pShowOntop = pg->AppendIn(catMaze, new wxBoolProperty("Zobrazit Objekty (Ontop)", "pac_show_ontop", m_canvas->GetPacmanShowOntop()));
			if (pShowOntop) pg->SetPropertyAttribute(pShowOntop, wxPG_BOOL_USE_CHECKBOX, true);

			pg->AppendIn(catMaze, new wxIntProperty("Ontop Offset X", "pac_ontop_offx", m_canvas->GetPacmanOntopOffsetX()));
			pg->AppendIn(catMaze, new wxIntProperty("Ontop Offset Y", "pac_ontop_offy", m_canvas->GetPacmanOntopOffsetY()));

			wxPGProperty* pMainGfx = pg->AppendIn(catMaze, new wxStringProperty("Ground GFX", "pac_maingfx", pcfg.mainGfx));
			pg->SetPropertyReadOnly(pMainGfx, true);

			wxPGProperty* pOntopGfx = pg->AppendIn(catMaze, new wxStringProperty("Ontop GFX", "pac_ontopgfx", pcfg.ontopGfx));
			pg->SetPropertyReadOnly(pOntopGfx, true);

			if (pcfg.numLevels > 0 && !pcfg.levels.empty()) {
				wxPGChoices lvlChoices;
				for (const auto& pair : pcfg.levels) {
					lvlChoices.Add(wxString::Format("Level %d", pair.first), pair.first);
				}
				pg->AppendIn(catMaze, new wxEnumProperty("Aktivní Level", "pac_sel_level", lvlChoices, m_canvas->GetPacmanSelectedLevel()));
			}

			auto levelIt = pcfg.levels.find(m_canvas->GetPacmanSelectedLevel());
			if (levelIt != pcfg.levels.end()) {
				const PacmanLevel& lvl = levelIt->second;

				wxPGProperty* catMeta = pg->AppendIn(catMaze, new wxPropertyCategory("Parametry Úrovně"));
				pg->AppendIn(catMeta, new wxIntProperty("Čas (ms)", "pac_level_time", m_canvas->GetPacmanTime()));
				pg->AppendIn(catMeta, new wxIntProperty("Max Potvor", "pac_level_maxcreats", m_canvas->GetPacmanMaxCreats()));

				wxPGProperty* catPlayer = pg->AppendIn(catMaze, new wxPropertyCategory("Hráč (Pacman)"));
				pg->AppendIn(catPlayer, new wxIntProperty("Pozice X", "pac_plr_x", m_canvas->GetPacmanPlayerX()));
				pg->AppendIn(catPlayer, new wxIntProperty("Pozice Y", "pac_plr_y", m_canvas->GetPacmanPlayerY()));
				pg->AppendIn(catPlayer, new wxIntProperty("Směr (plr_dir)", "pac_plr_dir", m_canvas->GetPacmanPlayerDir()));
				pg->AppendIn(catPlayer, new wxIntProperty("Snímek Hráče ID", "pac_plr_frame_id", m_canvas->GetPacmanPlayerFrameId()));

				if (!lvl.creatures.empty()) {
					wxPGProperty* catCreats = pg->AppendIn(catMaze, new wxPropertyCategory("Počáteční Nestvůry"));
					for (size_t i = 0; i < lvl.creatures.size(); ++i) {
						std::string pfx = "pac_cr_" + std::to_string(i);
						wxPGProperty* pCr = pg->AppendIn(catCreats, new wxStringProperty(wxString::Format("Potvora #%d", (int)i), pfx, "<Editace>"));
						pg->AppendIn(pCr, new wxIntProperty("Typ (v INI)", pfx + "_type", lvl.creatures[i].type));
						pg->AppendIn(pCr, new wxIntProperty("Pozice X", pfx + "_x", lvl.creatures[i].x));
						pg->AppendIn(pCr, new wxIntProperty("Pozice Y", pfx + "_y", lvl.creatures[i].y));
						pg->Collapse(pCr);
					}
				}
			}
		}

		// =========================================================================
		// --- B. LASER MANIA ---
		// =========================================================================
		else if (m_canvas->GetLaserConfig().isLaser) {
			const auto& lcfg = m_canvas->GetLaserConfig();
			wxPGProperty* catView = pg->AppendIn(catMaze, new wxPropertyCategory("Zobrazení vrstev", "laser_cat_view"));
			wxPGProperty* pShowBg = pg->AppendIn(catView, new wxBoolProperty("Zobrazit Tiled Pozadí", "laser_show_bg", m_canvas->GetLaserShowTiledBg()));
			if (pShowBg) pg->SetPropertyAttribute(pShowBg, wxPG_BOOL_USE_CHECKBOX, true);

			wxPGProperty* pShowGround = pg->AppendIn(catView, new wxBoolProperty("Zobrazit Podlahu (Ground)", "laser_show_ground", m_canvas->GetLaserShowGround()));
			if (pShowGround) pg->SetPropertyAttribute(pShowGround, wxPG_BOOL_USE_CHECKBOX, true);

			wxPGProperty* pShowOntop = pg->AppendIn(catView, new wxBoolProperty("Zobrazit Objekty (Ontop)", "laser_show_ontop", m_canvas->GetLaserShowOntop()));
			if (pShowOntop) pg->SetPropertyAttribute(pShowOntop, wxPG_BOOL_USE_CHECKBOX, true);

			wxPGProperty* pLogLas = pg->AppendIn(catView, new wxBoolProperty("Zobrazit Logiku (Barvy laserů)", "laser_show_log_las", m_canvas->GetLaserShowLogicLaser()));
			if (pLogLas) pg->SetPropertyAttribute(pLogLas, wxPG_BOOL_USE_CHECKBOX, true);

			wxPGProperty* pLogMir = pg->AppendIn(catView, new wxBoolProperty("Zobrazit Logiku (Směry zrcadel)", "laser_show_log_mir", m_canvas->GetLaserShowLogicMirror()));
			if (pLogMir) pg->SetPropertyAttribute(pLogMir, wxPG_BOOL_USE_CHECKBOX, true);

			wxPGProperty* pLogFast = pg->AppendIn(catView, new wxBoolProperty("Zobrazit Vazby (Dveře z INI)", "laser_show_log_fast", m_canvas->GetLaserShowLogicFast()));
			if (pLogFast) pg->SetPropertyAttribute(pLogFast, wxPG_BOOL_USE_CHECKBOX, true);

			wxPGProperty* catAdv = pg->AppendIn(catMaze, new wxPropertyCategory("Rozšířené nastavení z INI", "laser_cat_adv"));

			const auto& extra = m_canvas->GetLaserConfig().extraParams;
			for (const auto& [key, val] : extra) {
				wxPGProperty* pExt = pg->AppendIn(catAdv, new wxStringProperty(key, "laser_ext_" + key, val));
				if (pExt) {
					pg->SetPropertyReadOnly(pExt, true);
					if (val.find(".wav") != std::string::npos || val.find(".gfx") != std::string::npos) {
						pg->SetPropertyTextColour(pExt, wxColour(100, 200, 255));
					}
				}
			}
			pg->Collapse(catAdv);

			wxPGProperty* catTuning = pg->AppendIn(catMaze, new wxPropertyCategory("Randomizační koeficient", "laser_cat_tuning"));
			pg->AppendIn(catTuning, new wxIntProperty("Generátor děr (Násobič)", "laser_rnd_multiplier", m_canvas->GetLaserRndMultiplier()));

			if (lcfg.numLevels > 0 && !lcfg.levels.empty()) {
				wxPGChoices lvlChoices;
				for (const auto& pair : lcfg.levels) lvlChoices.Add(wxString::Format("Level %d", pair.first), pair.first);
				pg->AppendIn(catMaze, new wxEnumProperty("Aktivní Level", "laser_sel_level", lvlChoices, m_canvas->GetLaserSelectedLevel()));
			}

			auto levelIt = lcfg.levels.find(m_canvas->GetLaserSelectedLevel());
			if (levelIt != lcfg.levels.end()) {
				const LaserLevel& lvl = levelIt->second;

				wxPGProperty* catPlayer = pg->AppendIn(catMaze, new wxPropertyCategory("Hráč (Myšpulín)"));
				wxPGProperty* pX = pg->AppendIn(catPlayer, new wxIntProperty("Pozice X", "laser_plr_x", lvl.plrX));
				if (pX) pg->SetPropertyReadOnly(pX, true);
				wxPGProperty* pY = pg->AppendIn(catPlayer, new wxIntProperty("Pozice Y", "laser_plr_y", lvl.plrY));
				if (pY) pg->SetPropertyReadOnly(pY, true);

				if (!lvl.creatures.empty()) {
					wxPGProperty* catCreats = pg->AppendIn(catMaze, new wxPropertyCategory("Potvory"));
					for (size_t i = 0; i < lvl.creatures.size(); ++i) {
						std::string pfx = "laser_cr_" + std::to_string(i);
						wxPGProperty* pCr = pg->AppendIn(catCreats, new wxStringProperty(wxString::Format("Potvora #%d", (int)i), pfx, "<Editace>"));
						pg->AppendIn(pCr, new wxIntProperty("Typ", pfx + "_type", lvl.creatures[i].type));
						pg->AppendIn(pCr, new wxIntProperty("Pozice X", pfx + "_x", lvl.creatures[i].x));
						pg->AppendIn(pCr, new wxIntProperty("Pozice Y", pfx + "_y", lvl.creatures[i].y));
						pg->Collapse(pCr);
					}
				}

				wxPGProperty* catLogic = pg->AppendIn(catMaze, new wxPropertyCategory("Logika na mapě (Info)", "laser_cat_logic"));
				int logicIdx = 0;
				wxString chNames[4] = { "Bílá", "Červená", "Modrá", "Zelená" };

				for (auto const& [y, lineStr] : lvl.ontop) {
					for (int x = 0; x < lineStr.length() && x < 100; ++x) {
						char c = lineStr[x];
						if (c != '0' && c != ' ') {
							int rawId = c - '1';
							if (rawId >= 0 && rawId < sizeof(LaserLogic::ONTOPFX) / sizeof(int)) {
								int fx = LaserLogic::ONTOPFX[rawId];
								int param = LaserLogic::ONTOPPARAM[rawId];

								wxString objName = "";
								wxString colName = (param >= 0 && param < 4) ? chNames[param] : wxString("Neznámá");

								if (fx == 10) objName = wxString::Format("Tlačítko (%s)", param == 0 ? "ON" : "OFF");
								else if (fx == 11) objName = "Cíl (" + colName + ")";
								else if (fx == 13) objName = "Emitor (Bílá)";
								else if (fx == 14) {
									wxString dir = "Neznámý";
									if (param == 12) dir = "Zprava>Dolů";
									else if (param == 6) dir = "Zleva>Dolů";
									else if (param == 9) dir = "Zprava>Nahoru";
									else if (param == 3) dir = "Zleva>Nahoru";
									objName = "Zrcadlo (" + dir + ")";
								}
								else if (fx == 12) {
									wxString type = "Neznámý";
									if (param == 12) type = "Zespodu>Doprava";
									else if (param == 14) type = "T Zespodu>L/P";
									else if (param == 13) type = "T Zespodu>Nahoru/P";
									else if (param == 11) type = "T Shora>L/P";
									else if (param == 15) type = "Kříž";
									else if (param == 9) type = "Shora>Doprava";
									else if (param == 3) type = "Shora>Doleva";
									else if (param == 6) type = "Zleva>Dolů";
									else if (param == 7) type = "T Zespodu>Nahoru/L";
									objName = "Čočka (" + type + ")";
								}
								else if (fx == 15 || fx == 16 || fx == 17) {
									objName = (fx == 17 ? wxString("Dveře (") : wxString("Barvič (")) + colName + ")";
								}

								if (!objName.IsEmpty()) {
									wxPGProperty* pItem = pg->AppendIn(catLogic, new wxStringProperty(wxString::Format("%s", objName), wxString::Format("log_info_%d", logicIdx++), wxString::Format("X: %d, Y: %d", x, y)));
									pg->SetPropertyReadOnly(pItem, true);
								}
							}
						}
					}
				}
				pg->Collapse(catLogic);

				if (!lvl.ontopData2.empty()) {
					wxPGProperty* catDoors = pg->AppendIn(catMaze, new wxPropertyCategory("Interaktivní objekty (ontop_data2)"));
					for (auto const& [idx, pos] : lvl.ontopData2) {
						std::string pfx = wxString::Format("laser_tp_%02d", idx).ToStdString();
						wxPGProperty* pTp = pg->AppendIn(catDoors, new wxStringProperty(wxString::Format("ID: %d", idx), pfx, "<Editace>"));
						pg->AppendIn(pTp, new wxIntProperty("Pozice X", pfx + "_x", pos.first));
						pg->AppendIn(pTp, new wxIntProperty("Pozice Y", pfx + "_y", pos.second));
						pg->Collapse(pTp);
					}
				}
			}
		}

		// =========================================================================
		// --- C. BOMBERGIRL ---
		// =========================================================================
		else if (m_canvas->GetBomberConfig().isBomber) {
			const auto& bcfg = m_canvas->GetBomberConfig();

			wxPGProperty* catView = pg->AppendIn(catMaze, new wxPropertyCategory("Zobrazení vrstev", "bomber_cat_view"));

			wxPGProperty* pShowGround = pg->AppendIn(catView, new wxBoolProperty("Zobrazit Podlahu (Ground)", "bomber_show_ground", m_canvas->GetBomberShowGround()));
			if (pShowGround) pg->SetPropertyAttribute(pShowGround, wxPG_BOOL_USE_CHECKBOX, true);

			wxPGProperty* pShowOntop = pg->AppendIn(catView, new wxBoolProperty("Zobrazit Objekty (Ontop)", "bomber_show_ontop", m_canvas->GetBomberShowOntop()));
			if (pShowOntop) pg->SetPropertyAttribute(pShowOntop, wxPG_BOOL_USE_CHECKBOX, true);

			wxPGProperty* pShowLogic = pg->AppendIn(catView, new wxBoolProperty("Zobrazit Logiku (Stromy/Bomby)", "bomber_show_logic", m_canvas->GetBomberShowLogic()));
			if (pShowLogic) pg->SetPropertyAttribute(pShowLogic, wxPG_BOOL_USE_CHECKBOX, true);

			pg->SetPropertyAttribute(pg->AppendIn(catView, new wxBoolProperty("Zobrazit Vazby (Klíče)", "bomber_show_links", m_canvas->GetBomberShowLinks())), wxPG_BOOL_USE_CHECKBOX, true);

			wxPGProperty* catAdv = pg->AppendIn(catMaze, new wxPropertyCategory("Rozšířené nastavení z INI", "bomber_cat_adv"));
			for (const auto& [key, val] : bcfg.extraParams) {
				wxPGProperty* pExt = pg->AppendIn(catAdv, new wxStringProperty(key, "bomber_ext_" + key, val));
				if (pExt) {
					pg->SetPropertyReadOnly(pExt, true);
					if (val.find(".wav") != std::string::npos || val.find(".gfx") != std::string::npos) {
						pg->SetPropertyTextColour(pExt, wxColour(100, 200, 255));
					}
				}
			}
			pg->Collapse(catAdv);

			if (bcfg.numLevels > 0 && !bcfg.levels.empty()) {
				wxPGChoices lvlChoices;
				for (const auto& pair : bcfg.levels) lvlChoices.Add(wxString::Format("Level %d", pair.first), pair.first);
				pg->AppendIn(catMaze, new wxEnumProperty("Aktivní Level", "bomber_sel_level", lvlChoices, m_canvas->GetBomberSelectedLevel()));
			}

			auto levelIt = bcfg.levels.find(m_canvas->GetBomberSelectedLevel());
			if (levelIt != bcfg.levels.end()) {
				const BomberLevel& lvl = levelIt->second;

				wxPGProperty* catPlayer = pg->AppendIn(catMaze, new wxPropertyCategory("Hráč (BomberGirl)"));
				wxPGProperty* pX = pg->AppendIn(catPlayer, new wxIntProperty("Pozice X", "bomber_plr_x", lvl.plrX));
				if (pX) pg->SetPropertyReadOnly(pX, true);
				wxPGProperty* pY = pg->AppendIn(catPlayer, new wxIntProperty("Pozice Y", "bomber_plr_y", lvl.plrY));
				if (pY) pg->SetPropertyReadOnly(pY, true);

				if (!lvl.creatures.empty()) {
					wxPGProperty* catCreats = pg->AppendIn(catMaze, new wxPropertyCategory("Potvory"));
					for (size_t i = 0; i < lvl.creatures.size(); ++i) {
						std::string pfx = "bomber_cr_" + std::to_string(i);

						wxString crName = "Neznámá Entita";
						if (lvl.creatures[i].type == 5) crName = "Bomber Girl (Hráč)";
						else if (lvl.creatures[i].type == 6) crName = "Robot";
						else if (lvl.creatures[i].type == 7) crName = "Letavec";
						else if (lvl.creatures[i].type == 8) crName = "Pero";
						else if (lvl.creatures[i].type == 9) crName = "Golem 1";
						else if (lvl.creatures[i].type == 10) crName = "Golem 2";
						else if (lvl.creatures[i].type == 11) crName = "Koule";

						wxPGProperty* pCr = pg->AppendIn(catCreats, new wxStringProperty(wxString::Format("[%d] %s", (int)i, crName), pfx, "<Editace>"));
						pg->AppendIn(pCr, new wxIntProperty("Typ", pfx + "_type", lvl.creatures[i].type));
						pg->AppendIn(pCr, new wxIntProperty("Pozice X", pfx + "_x", lvl.creatures[i].x));
						pg->AppendIn(pCr, new wxIntProperty("Pozice Y", pfx + "_y", lvl.creatures[i].y));
						pg->Collapse(pCr);
					}
				}

				if (!lvl.keys.empty()) {
					wxPGProperty* catKeys = pg->AppendIn(catMaze, new wxPropertyCategory("Klíče a Zámky"));
					for (size_t i = 0; i < lvl.keys.size(); ++i) {
						std::string pfx = "bomber_key_" + std::to_string(i);

						wxString keyName = "Neznámý";
						if (lvl.keys[i].type == 0) keyName = "Červený Klíč";
						else if (lvl.keys[i].type == 3) keyName = "Červený Zámek";
						else if (lvl.keys[i].type == 1) keyName = "Fialový Klíč";
						else if (lvl.keys[i].type == 4) keyName = "Fialový Zámek";
						else if (lvl.keys[i].type == 2) keyName = "Žlutý Klíč";
						else if (lvl.keys[i].type == 5) keyName = "Žlutý Zámek";

						wxPGProperty* pKey = pg->AppendIn(catKeys, new wxStringProperty(wxString::Format("[%d] %s", (int)i, keyName), pfx, "<Editace>"));
						pg->AppendIn(pKey, new wxIntProperty("Typ", pfx + "_type", lvl.keys[i].type));
						pg->AppendIn(pKey, new wxIntProperty("Pozice X", pfx + "_x", lvl.keys[i].x));
						pg->AppendIn(pKey, new wxIntProperty("Pozice Y", pfx + "_y", lvl.keys[i].y));
						pg->Collapse(pKey);
					}
				}

				wxPGProperty* catLogicInfo = pg->AppendIn(catMaze, new wxPropertyCategory("Logika na mapě (Info)", "bomber_cat_logic"));
				int logicIdx = 0;
				for (auto const& [y, lineStr] : lvl.ontop) {
					for (int x = 0; x < lineStr.length() && x < 100; ++x) {
						char c = lineStr[x];
						if (c != '0' && c != ' ') {
							int rawId = c - '1';
							if (rawId >= 0 && rawId < bcfg.ontopMap.size()) {
								int tileId = bcfg.ontopMap[rawId];
								wxString objName = wxString("");

								if (tileId == 0) objName = wxString("Strom");
								else if (tileId == 13) objName = wxString("Elektro (cíl)");
								else if (tileId == 12) objName = wxString("Elektro (zničeno)");
								else if (tileId == 19) objName = wxString("Bomba");
								else if (tileId >= 25 && tileId <= 28) objName = wxString("PowerUp");

								if (!objName.IsEmpty()) {
									wxPGProperty* pItem = pg->AppendIn(catLogicInfo, new wxStringProperty(objName, wxString::Format("bmb_info_%d", logicIdx++), wxString::Format("X: %d, Y: %d", x, y)));
									pg->SetPropertyReadOnly(pItem, true);
								}
							}
						}
					}
				}
				pg->Collapse(catLogicInfo);
			}
		}

		// =========================================================================
		// --- D. SOKOBAN ---
		// =========================================================================
		else if (m_canvas->GetSokoConfig().isSoko) {
			const auto& scfg = m_canvas->GetSokoConfig();
			wxPGProperty* catView = pg->AppendIn(catMaze, new wxPropertyCategory("Zobrazení vrstev", "soko_cat_view"));

			pg->SetPropertyAttribute(pg->AppendIn(catView, new wxBoolProperty("Zobrazit Podlahu", "soko_show_ground", m_canvas->GetSokoShowGround())), wxPG_BOOL_USE_CHECKBOX, true);
			pg->SetPropertyAttribute(pg->AppendIn(catView, new wxBoolProperty("Zobrazit Objekty", "soko_show_ontop", m_canvas->GetSokoShowOntop())), wxPG_BOOL_USE_CHECKBOX, true);
			pg->SetPropertyAttribute(pg->AppendIn(catView, new wxBoolProperty("Zobrazit Logiku", "soko_show_logic", m_canvas->GetSokoShowLogic())), wxPG_BOOL_USE_CHECKBOX, true);
			pg->SetPropertyAttribute(pg->AppendIn(catView, new wxBoolProperty("Zobrazit Vazby", "soko_show_links", m_canvas->GetSokoShowLinks())), wxPG_BOOL_USE_CHECKBOX, true);

			wxPGProperty* catAdv = pg->AppendIn(catMaze, new wxPropertyCategory("Rozšířené nastavení z INI", "soko_cat_adv"));
			for (const auto& [key, val] : scfg.extraParams) {
				wxPGProperty* pExt = pg->AppendIn(catAdv, new wxStringProperty(key, "soko_ext_" + key, val));
				pg->SetPropertyReadOnly(pExt, true);
			}
			pg->Collapse(catAdv);

			if (scfg.numLevels > 0 && !scfg.levels.empty()) {
				wxPGChoices lvlChoices;
				for (const auto& pair : scfg.levels) lvlChoices.Add(wxString::Format("Level %d", pair.first), pair.first);
				pg->AppendIn(catMaze, new wxEnumProperty("Aktivní Level", "soko_sel_level", lvlChoices, m_canvas->GetSokoSelectedLevel()));
			}

			auto levelIt = scfg.levels.find(m_canvas->GetSokoSelectedLevel());
			if (levelIt != scfg.levels.end()) {
				const SokoLevel& lvl = levelIt->second;

				wxPGProperty* catPlayer = pg->AppendIn(catMaze, new wxPropertyCategory("Hráč"));
				wxPGProperty* pX = pg->AppendIn(catPlayer, new wxIntProperty("Pozice X", "soko_plr_x", lvl.plrX));
				if (pX) pg->SetPropertyReadOnly(pX, true);

				wxPGProperty* pY = pg->AppendIn(catPlayer, new wxIntProperty("Pozice Y", "soko_plr_y", lvl.plrY));
				if (pY) pg->SetPropertyReadOnly(pY, true);

				if (!lvl.ontopData2.empty()) {
					wxPGProperty* catDoors = pg->AppendIn(catMaze, new wxPropertyCategory("Logická napojení (ontop_data2)"));
					for (auto const& [idx, pos] : lvl.ontopData2) {
						std::string pfx = wxString::Format("soko_tp_%02d", idx).ToStdString();
						wxPGProperty* pTp = pg->AppendIn(catDoors, new wxStringProperty(wxString::Format("ID vazby: %d", idx), pfx, "<Editace>"));
						pg->AppendIn(pTp, new wxIntProperty("Cíl X", pfx + "_x", pos.first));
						pg->AppendIn(pTp, new wxIntProperty("Cíl Y", pfx + "_y", pos.second));
						pg->Collapse(pTp);
					}
				}
			}
		}

		// =========================================================================
		// ---> LOCO (VLÁČEK) PROPERTY GRID <---
		// =========================================================================
		else if (m_canvas->GetLocoConfig().isLoco) {
			const auto& loco = m_canvas->GetLocoConfig();
			wxPGProperty* catLoco = pg->AppendIn(catMaze, new wxPropertyCategory("Modul Lokomotiva (Loco)", "loco_cat_main"));

			wxPGProperty* pMedals = pg->AppendIn(catLoco, new wxStringProperty("Medaile po (Levely)", "loco_medals", loco.medalsAfter));
			if (pMedals) pg->SetPropertyReadOnly(pMedals, true);

			wxPGProperty* pEdit = pg->AppendIn(catLoco, new wxIntProperty("Režim úprav (Edit)", "loco_edit", loco.editMode));
			if (pEdit) pg->SetPropertyReadOnly(pEdit, true);

			wxPGProperty* pNum = pg->AppendIn(catLoco, new wxIntProperty("Počet levelů celkem", "loco_num", loco.numLevels));
			if (pNum) pg->SetPropertyReadOnly(pNum, true);

			if (loco.numLevels > 0) {
				wxPGChoices lvlChoices;
				for (int i = 1; i <= loco.numLevels; i++) {
					lvlChoices.Add(wxString::Format("Level %d", i), i);
				}
				pg->AppendIn(catLoco, new wxEnumProperty("Vybrat aktivní Level", "loco_sel_level", lvlChoices, m_canvas->GetLocoSelectedLevel()));

				auto it = loco.levels.find(m_canvas->GetLocoSelectedLevel());
				if (it != loco.levels.end()) {
					wxPGProperty* pTime = pg->AppendIn(catLoco, new wxIntProperty("Čas na splnění (ms)", "loco_lvl_time", it->second.timeMs));
					if (pTime) pg->SetPropertyReadOnly(pTime, true);
				}

				wxPGProperty* catLocoGrid = pg->AppendIn(catLoco, new wxPropertyCategory(_("Zarovnání mřížky (Tuning)"), "Cat_LOCO_Grid"));
				pg->AppendIn(catLocoGrid, new wxFloatProperty("Offset X", "loco_off_x", m_canvas->GetLocoOffsetX()));
				pg->AppendIn(catLocoGrid, new wxFloatProperty("Offset Y", "loco_off_y", m_canvas->GetLocoOffsetY()));
				pg->AppendIn(catLocoGrid, new wxIntProperty("Velikost buňky (px)", "loco_tile", m_canvas->GetLocoTileSize()));
				pg->AppendIn(catLocoGrid, new wxIntProperty("Posun ID GFX", "loco_id_off", m_canvas->GetLocoIdOffset()));
			}
		}

		// =========================================================================
		// ---> MEMORIZE (PAMATOVÁK) PROPERTY GRID <---
		// =========================================================================
		else if (m_canvas->GetMemorizeConfig().isMemorize) {
			const auto& mcfg = m_canvas->GetMemorizeConfig();
			wxPGProperty* catMemo = pg->AppendIn(catMaze, new wxPropertyCategory("Modul Pamatovák (Memo)", "memo_cat_main"));

			wxPGProperty* pMedals = pg->AppendIn(catMemo, new wxStringProperty("Medaile po (Tahy)", "memo_medals", mcfg.medalsAfter));
			if (pMedals) pg->SetPropertyReadOnly(pMedals, true);

			wxPGProperty* catCards = pg->AppendIn(catMemo, new wxPropertyCategory(_("Rozložení Karet (Mapování ID -> Frame)"), "Cat_MEMO_Cards"));

			for (const auto& pair : mcfg.cardMapping) {
				wxString label = wxString::Format("Karta ID %d (Zobrazí GFX Snímek)", pair.first);
				wxString propName = wxString::Format("memo_card_%d", pair.first);
				pg->AppendIn(catCards, new wxIntProperty(label, propName, pair.second));
			}
		}

		// =========================================================================
		// ---> PUZZLE (SKLÁDAČKA) PROPERTY GRID <---
		// =========================================================================
		else if (m_canvas->GetPuzzleConfig().isPuzzle) {
			const auto& pcfg = m_canvas->GetPuzzleConfig();
			wxPGProperty* catPuzzle = pg->AppendIn(catMaze, new wxPropertyCategory("Modul Skládačka (Puzzle)", "puzzle_cat_main"));

			if (!pcfg.levels.empty()) {
				wxPGChoices lvlChoices;
				for (size_t i = 0; i < pcfg.levels.size(); i++) {
					lvlChoices.Add(pcfg.levels[i].name, (int)i);
				}
				pg->AppendIn(catPuzzle, new wxEnumProperty("Aktivní obrázek", "puzzle_sel_level", lvlChoices, m_canvas->GetPuzzleSelectedLevel()));

				const auto& lvl = pcfg.levels[m_canvas->GetPuzzleSelectedLevel()];

				wxPGProperty* pGfx = pg->AppendIn(catPuzzle, new wxStringProperty("Zdrojový GFX", "puz_gfx", lvl.picgfx));
				if (pGfx) pg->SetPropertyReadOnly(pGfx, true);

				wxPGProperty* pFr = pg->AppendIn(catPuzzle, new wxIntProperty("Index snímku", "puz_fr", lvl.picframe));
				if (pFr) pg->SetPropertyReadOnly(pFr, true);

				wxPGProperty* pVid = pg->AppendIn(catPuzzle, new wxStringProperty("Odměna (Video)", "puz_vid", lvl.video));
				if (pVid) pg->SetPropertyReadOnly(pVid, true);

				wxPGProperty* pBox = pg->AppendIn(catPuzzle, new wxIntProperty("Počet řezů (dílků)", "puz_pcs", (int)lvl.boxes.size()));
				if (pBox) pg->SetPropertyReadOnly(pBox, true);
			}
		}

		// =========================================================================
		// ---> UGH (PONORKA) PROPERTY GRID <---
		// =========================================================================
		else if (m_canvas->GetUghConfig().isUgh) {
			const auto& ucfg = m_canvas->GetUghConfig();
			wxPGProperty* catUgh = pg->AppendIn(catMaze, new wxPropertyCategory("Modul Ponorka (Ugh)", "ugh_cat_main"));

			wxString lblTiles = ucfg.isGuessedTiles ? "Dlaždice (Odhadnuto ze zdroje)" : "Dlaždice (GFX)";
			wxPGProperty* pTiles = pg->AppendIn(catUgh, new wxStringProperty(lblTiles, "ugh_tiles", ucfg.gfxTiles));
			if (pTiles) {
				pg->SetPropertyReadOnly(pTiles, true);
				if (ucfg.isGuessedTiles) pg->SetPropertyTextColour(pTiles, wxColour(255, 140, 0));
			}

			wxString lblBack = ucfg.isGuessedBack ? "Pozadí (Odhadnuto ze zdroje)" : "Pozadí (GFX)";
			wxPGProperty* pBack = pg->AppendIn(catUgh, new wxStringProperty(lblBack, "ugh_back", ucfg.gfxBack));
			if (pBack) {
				pg->SetPropertyReadOnly(pBack, true);
				if (ucfg.isGuessedBack) pg->SetPropertyTextColour(pBack, wxColour(255, 140, 0));
			}

			if (!ucfg.levels.empty()) {
				wxPGChoices lvlChoices;
				for (const auto& pair : ucfg.levels) {
					lvlChoices.Add(wxString::Format("Level %d", pair.first), pair.first);
				}
				pg->AppendIn(catUgh, new wxEnumProperty("Aktivní Level", "ugh_sel_level", lvlChoices, m_canvas->GetUghSelectedLevel()));

				int caveCount = m_canvas->GetUghCaveCount();
				if (caveCount > 0) {
					wxPGProperty* catUghTuning = pg->AppendIn(catUgh, new wxPropertyCategory(_("Korekce Jeskyní (ID 36)"), "Cat_UGH_Tuning"));
					for (int i = 0; i < caveCount; i++) {
						wxPGProperty* catCaveItem = pg->AppendIn(catUghTuning, new wxPropertyCategory(wxString::Format("Jeskyně Index [%d]", i), wxString::Format("Cat_UGH_Cave_%d", i)));
						wxPGProperty* pCx = pg->AppendIn(catCaveItem, new wxFloatProperty("X Posun", wxString::Format("ugh_cave_%d_x", i), m_canvas->GetUghCaveOffsetX(i)));
						if (pCx) pg->SetPropertyReadOnly(pCx, true);
						wxPGProperty* pCy = pg->AppendIn(catCaveItem, new wxFloatProperty("Y Posun", wxString::Format("ugh_cave_%d_y", i), m_canvas->GetUghCaveOffsetY(i)));
						if (pCy) pg->SetPropertyReadOnly(pCy, true);
					}
					pg->Collapse(catUghTuning);
				}

				auto it = ucfg.levels.find(m_canvas->GetUghSelectedLevel());
				if (it != ucfg.levels.end()) {
					wxPGProperty* catUghProps = pg->AppendIn(catUgh, new wxPropertyCategory(_("Obecné Vlastnosti Levelu"), "Cat_UGH_Props"));
					wxPGProperty* catUghPer = pg->AppendIn(catUgh, new wxPropertyCategory(_("Postavy (Pasažéři)"), "Cat_UGH_Per"));
					wxPGProperty* catUghBS = pg->AppendIn(catUgh, new wxPropertyCategory(_("Bubble System (Efekty)"), "Cat_UGH_BS"));

					for (const auto& propPair : it->second.properties) {
						wxString key = propPair.first;
						wxString val = propPair.second;
						wxPGProperty* targetCat = catUghProps;
						if (key.StartsWith("per")) targetCat = catUghPer;
						else if (key.StartsWith("bs")) targetCat = catUghBS;

						wxPGProperty* propItem = pg->AppendIn(targetCat, new wxStringProperty(key, "ugh_prop_" + key, val));
						if (propItem) pg->SetPropertyReadOnly(propItem, true);
					}
				}
			}
		}

		// =========================================================================
		// ---> SPINDA PROPERTY GRID <---
		// =========================================================================
		else if (m_canvas->GetSpindaConfig().isSpinda) {
			const auto& scfg = m_canvas->GetSpindaConfig();

			wxPGProperty* catView = pg->AppendIn(catMaze, new wxPropertyCategory("Zobrazení vrstev", "spinda_cat_view"));
			pg->SetPropertyAttribute(pg->AppendIn(catView, new wxBoolProperty("Zobrazit Pozadí (back2.gfx)", "spinda_show_bg", m_canvas->GetSpindaShowBackground())), wxPG_BOOL_USE_CHECKBOX, true);
			pg->SetPropertyAttribute(pg->AppendIn(catView, new wxBoolProperty("Zobrazit Podlahu", "spinda_show_ground", m_canvas->GetSpindaShowGround())), wxPG_BOOL_USE_CHECKBOX, true);
			pg->SetPropertyAttribute(pg->AppendIn(catView, new wxBoolProperty("Zobrazit Okraje (Auto-Tiling)", "spinda_show_ontop", m_canvas->GetSpindaShowOntop())), wxPG_BOOL_USE_CHECKBOX, true);
			pg->SetPropertyAttribute(pg->AppendIn(catView, new wxBoolProperty("Zobrazit Vazby (Klíče)", "spinda_show_links", m_canvas->GetSpindaShowLinks())), wxPG_BOOL_USE_CHECKBOX, true);
			pg->SetPropertyAttribute(pg->AppendIn(catView, new wxBoolProperty("Zobrazit Cesty (Patrol)", "spinda_show_paths", m_canvas->GetSpindaShowPaths())), wxPG_BOOL_USE_CHECKBOX, true);

			wxPGProperty* catAdv = pg->AppendIn(catMaze, new wxPropertyCategory("Rozšířené nastavení z INI", "spinda_cat_adv"));
			for (const auto& [key, val] : scfg.extraParams) {
				wxPGProperty* pExt = pg->AppendIn(catAdv, new wxStringProperty(key, "spinda_ext_" + key, val));
				if (pExt) pg->SetPropertyReadOnly(pExt, true);
			}
			pg->Collapse(catAdv);

			if (scfg.numLevels > 0 && !scfg.levels.empty()) {
				wxPGChoices lvlChoices;
				for (const auto& pair : scfg.levels) lvlChoices.Add(wxString::Format("Level %d", pair.first), pair.first);
				pg->AppendIn(catMaze, new wxEnumProperty("Aktivní Level", "spinda_sel_level", lvlChoices, m_canvas->GetSpindaSelectedLevel()));
			}

			auto levelIt = scfg.levels.find(m_canvas->GetSpindaSelectedLevel());
			if (levelIt != scfg.levels.end()) {
				const SpindaLevel& lvl = levelIt->second;

				wxPGProperty* catPlayer = pg->AppendIn(catMaze, new wxPropertyCategory("Hráč (Pinďa)"));
				wxPGProperty* pX = pg->AppendIn(catPlayer, new wxIntProperty("Pozice X", "spinda_plr_x", lvl.plrX));
				if (pX) pg->SetPropertyReadOnly(pX, true);
				wxPGProperty* pY = pg->AppendIn(catPlayer, new wxIntProperty("Pozice Y", "spinda_plr_y", lvl.plrY));
				if (pY) pg->SetPropertyReadOnly(pY, true);
				wxPGProperty* pDir = pg->AppendIn(catPlayer, new wxIntProperty("Výchozí směr", "spinda_plr_dir", lvl.plrDir));
				if (pDir) pg->SetPropertyReadOnly(pDir, true);

				if (!lvl.keys.empty()) {
					wxPGProperty* catKeys = pg->AppendIn(catMaze, new wxPropertyCategory("Klíče a Zámky"));
					for (size_t i = 0; i < lvl.keys.size(); ++i) {
						std::string pfx = "spinda_key_" + std::to_string(i);
						wxString keyName = "Neznámý";
						if (lvl.keys[i].type == 0) keyName = "Červený Klíč";
						else if (lvl.keys[i].type == 3) keyName = "Červený Zámek";
						else if (lvl.keys[i].type == 1) keyName = "Fialový Klíč";
						else if (lvl.keys[i].type == 4) keyName = "Fialový Zámek";
						else if (lvl.keys[i].type == 2) keyName = "Žlutý Klíč";
						else if (lvl.keys[i].type == 5) keyName = "Žlutý Zámek";

						wxPGProperty* pKey = pg->AppendIn(catKeys, new wxStringProperty(wxString::Format("[%d] %s", (int)i, keyName), pfx, "<Editace>"));
						pg->AppendIn(pKey, new wxIntProperty("Typ", pfx + "_type", lvl.keys[i].type));
						pg->AppendIn(pKey, new wxIntProperty("Pozice X", pfx + "_x", lvl.keys[i].x));
						pg->AppendIn(pKey, new wxIntProperty("Pozice Y", pfx + "_y", lvl.keys[i].y));
						pg->Collapse(pKey);
					}
				}

				if (!lvl.creatures.empty()) {
					wxPGProperty* catCreats = pg->AppendIn(catMaze, new wxPropertyCategory("Potvory a Cesty"));
					for (size_t i = 0; i < lvl.creatures.size(); ++i) {
						std::string pfx = "spinda_cr_" + std::to_string(i);
						wxString crName = "Neznámá Entita";
						if (lvl.creatures[i].type == 0) crName = "Pavouk";
						else if (lvl.creatures[i].type == 1) crName = "Pinďík";
						else if (lvl.creatures[i].type == 2) crName = "Slizoun";
						else if (lvl.creatures[i].type == 4) crName = "Pinďa (Player)";

						wxPGProperty* pCr = pg->AppendIn(catCreats, new wxStringProperty(wxString::Format("[%d] %s", (int)i, crName), pfx, "<Editace>"));
						pg->AppendIn(pCr, new wxIntProperty("Typ", pfx + "_type", lvl.creatures[i].type));
						pg->AppendIn(pCr, new wxIntProperty("Výchozí X", pfx + "_x", lvl.creatures[i].x));
						pg->AppendIn(pCr, new wxIntProperty("Výchozí Y", pfx + "_y", lvl.creatures[i].y));

						if (!lvl.creatures[i].ways.empty()) {
							wxPGProperty* pWays = pg->AppendIn(pCr, new wxStringProperty("Cesta (NavMesh)", pfx + "_ways", wxString::Format("%d bodů", (int)lvl.creatures[i].ways.size())));
							pg->SetPropertyReadOnly(pWays, true);
							for (size_t w = 0; w < lvl.creatures[i].ways.size(); ++w) {
								wxPGProperty* pWp = pg->AppendIn(pWays, new wxStringProperty(wxString::Format("Bod %d", (int)w), pfx + "_way_" + std::to_string(w), wxString::Format("%d, %d", lvl.creatures[i].ways[w].x, lvl.creatures[i].ways[w].y)));
								pg->SetPropertyReadOnly(pWp, true);
							}
						}
						pg->Collapse(pCr);
					}
				}
			}
		}

		// =========================================================================
		// ---> PLATFUS PROPERTY GRID <---
		// =========================================================================
		else if (m_canvas->GetPlatfusConfig().isPlatfus) {
			const auto& pcfg = m_canvas->GetPlatfusConfig();

			wxPGProperty* catView = pg->AppendIn(catMaze, new wxPropertyCategory("Zobrazení vrstev", "plat_cat_view"));
			pg->SetPropertyAttribute(pg->AppendIn(catView, new wxBoolProperty("Zobrazit Tiled Pozadí", "plat_show_bg", m_canvas->GetPlatfusShowBg())), wxPG_BOOL_USE_CHECKBOX, true);
			pg->SetPropertyAttribute(pg->AppendIn(catView, new wxBoolProperty("Zobrazit Mřížku", "plat_show_grid", m_canvas->GetPlatfusShowGrid())), wxPG_BOOL_USE_CHECKBOX, true);
			pg->SetPropertyAttribute(pg->AppendIn(catView, new wxBoolProperty("Zobrazit Vazby", "plat_show_links", m_canvas->GetPlatfusShowLinks())), wxPG_BOOL_USE_CHECKBOX, true);

			wxPGProperty* catAdv = pg->AppendIn(catMaze, new wxPropertyCategory("Rozšířené nastavení z INI", "plat_cat_adv"));
			for (const auto& [key, val] : pcfg.extraParams) {
				wxPGProperty* pExt = pg->AppendIn(catAdv, new wxStringProperty(key, "plat_ext_" + key, val));
				if (pExt) pg->SetPropertyReadOnly(pExt, true);
			}
			pg->Collapse(catAdv);

			if (pcfg.numLevels > 0 && !pcfg.levels.empty()) {
				wxPGChoices lvlChoices;
				for (const auto& pair : pcfg.levels) lvlChoices.Add(wxString::Format("Level %d", pair.first), pair.first);
				pg->AppendIn(catMaze, new wxEnumProperty("Aktivní Level", "plat_sel_level", lvlChoices, m_canvas->GetPlatfusSelectedLevel()));
			}

			auto levelIt = pcfg.levels.find(m_canvas->GetPlatfusSelectedLevel());
			if (levelIt != pcfg.levels.end()) {
				const PlatfusLevel& lvl = levelIt->second;

				wxPGProperty* catPlayer = pg->AppendIn(catMaze, new wxPropertyCategory("Hráč"));
				wxPGProperty* pX = pg->AppendIn(catPlayer, new wxIntProperty("Pozice X", "plat_plr_x", lvl.plrX));
				if (pX) pg->SetPropertyReadOnly(pX, true);
				wxPGProperty* pY = pg->AppendIn(catPlayer, new wxIntProperty("Pozice Y", "plat_plr_y", lvl.plrY));
				if (pY) pg->SetPropertyReadOnly(pY, true);
				wxPGProperty* pDir = pg->AppendIn(catPlayer, new wxIntProperty("Výchozí směr", "plat_plr_dir", lvl.plrDir));
				if (pDir) pg->SetPropertyReadOnly(pDir, true);

				if (!lvl.keys.empty()) {
					wxPGProperty* catKeys = pg->AppendIn(catMaze, new wxPropertyCategory("Klíče a Zámky"));
					for (size_t i = 0; i < lvl.keys.size(); ++i) {
						std::string pfx = "plat_key_" + std::to_string(i);
						wxString keyName = "Neznámý";
						if (lvl.keys[i].type == 0) keyName = "Červený Klíč";
						else if (lvl.keys[i].type == 3) keyName = "Červený Zámek";
						else if (lvl.keys[i].type == 1) keyName = "Fialový Klíč";
						else if (lvl.keys[i].type == 4) keyName = "Fialový Zámek";
						else if (lvl.keys[i].type == 2) keyName = "Žlutý Klíč";
						else if (lvl.keys[i].type == 5) keyName = "Žlutý Zámek";

						wxPGProperty* pKey = pg->AppendIn(catKeys, new wxStringProperty(wxString::Format("[%d] %s", (int)i, keyName), pfx, "<Editace>"));
						pg->AppendIn(pKey, new wxIntProperty("Typ", pfx + "_type", lvl.keys[i].type));
						pg->AppendIn(pKey, new wxIntProperty("Pozice X", pfx + "_x", lvl.keys[i].x));
						pg->AppendIn(pKey, new wxIntProperty("Pozice Y", pfx + "_y", lvl.keys[i].y));
						pg->Collapse(pKey);
					}
				}

				if (!lvl.creatures.empty()) {
					wxPGProperty* catCreats = pg->AppendIn(catMaze, new wxPropertyCategory("Potvory"));
					for (size_t i = 0; i < lvl.creatures.size(); ++i) {
						std::string pfx = "plat_cr_" + std::to_string(i);

						wxString crName = "Neznámá Entita";
						if (lvl.creatures[i].type == 0) crName = "Pavouk";
						else if (lvl.creatures[i].type == 1) crName = "Pinďík";
						else if (lvl.creatures[i].type == 2) crName = "Slizoun";
						else if (lvl.creatures[i].type == 6) crName = "Robot";
						else if (lvl.creatures[i].type == 8) crName = "Pero";
						else if (lvl.creatures[i].type == 9) crName = "Golem 1";
						else if (lvl.creatures[i].type == 10) crName = "Golem 2";

						wxPGProperty* pCr = pg->AppendIn(catCreats, new wxStringProperty(wxString::Format("[%d] %s", (int)i, crName), pfx, "<Editace>"));
						pg->AppendIn(pCr, new wxIntProperty("Typ", pfx + "_type", lvl.creatures[i].type));
						pg->AppendIn(pCr, new wxIntProperty("Výchozí X", pfx + "_x", lvl.creatures[i].x));
						pg->AppendIn(pCr, new wxIntProperty("Výchozí Y", pfx + "_y", lvl.creatures[i].y));

						if (!lvl.creatures[i].ways.empty()) {
							wxPGProperty* pWays = pg->AppendIn(pCr, new wxStringProperty("Cesta (NavMesh)", pfx + "_ways", wxString::Format("%d bodů", (int)lvl.creatures[i].ways.size())));
							pg->SetPropertyReadOnly(pWays, true);
							for (size_t w = 0; w < lvl.creatures[i].ways.size(); ++w) {
								wxPGProperty* pWp = pg->AppendIn(pWays, new wxStringProperty(wxString::Format("Bod %d", (int)w), pfx + "_way_" + std::to_string(w), wxString::Format("%d, %d", lvl.creatures[i].ways[w].x, lvl.creatures[i].ways[w].y)));
								pg->SetPropertyReadOnly(pWp, true);
							}
						}
						pg->Collapse(pCr);
					}
				}
			}
		}

		// =========================================================================
		// ---> WORM PROPERTY GRID <---
		// =========================================================================
		else if (m_canvas->GetWormConfig().isWorm) {
			const auto& wcfg = m_canvas->GetWormConfig();

			wxPGProperty* catView = pg->AppendIn(catMaze, new wxPropertyCategory("Zobrazení vrstev", "worm_cat_view"));
			pg->SetPropertyAttribute(pg->AppendIn(catView, new wxBoolProperty("Zobrazit Podlahu (Ground)", "worm_show_ground", m_canvas->GetWormShowGround())), wxPG_BOOL_USE_CHECKBOX, true);
			pg->SetPropertyAttribute(pg->AppendIn(catView, new wxBoolProperty("Zobrazit Objekty (Ontop)", "worm_show_ontop", m_canvas->GetWormShowOntop())), wxPG_BOOL_USE_CHECKBOX, true);

			wxPGProperty* catAdv = pg->AppendIn(catMaze, new wxPropertyCategory("Rozšířené nastavení z INI", "worm_cat_adv"));
			for (const auto& [key, val] : wcfg.extraParams) {
				wxPGProperty* pExt = pg->AppendIn(catAdv, new wxStringProperty(key, "worm_ext_" + key, val));
				if (pExt) pg->SetPropertyReadOnly(pExt, true);
			}
			pg->Collapse(catAdv);

			if (wcfg.numLevels > 0 && !wcfg.levels.empty()) {
				wxPGChoices lvlChoices;
				for (const auto& pair : wcfg.levels) lvlChoices.Add(wxString::Format("Level %d", pair.first), pair.first);
				pg->AppendIn(catMaze, new wxEnumProperty("Aktivní Level", "worm_sel_level", lvlChoices, m_canvas->GetWormSelectedLevel()));
			}

			auto levelIt = wcfg.levels.find(m_canvas->GetWormSelectedLevel());
			if (levelIt != wcfg.levels.end()) {
				const WormLevel& lvl = levelIt->second;

				wxPGProperty* catMeta = pg->AppendIn(catMaze, new wxPropertyCategory("Parametry Úrovně"));
				wxPGProperty* pTime = pg->AppendIn(catMeta, new wxIntProperty("Čas na úroveň (ms)", "worm_level_time", lvl.timeMs));
				if (pTime) pg->SetPropertyReadOnly(pTime, true);

				wxPGProperty* catPlayer = pg->AppendIn(catMaze, new wxPropertyCategory("Hráč (Housenka)"));
				wxPGProperty* pX = pg->AppendIn(catPlayer, new wxIntProperty("Pozice X", "worm_plr_x", lvl.plrX));
				if (pX) pg->SetPropertyReadOnly(pX, true);
				wxPGProperty* pY = pg->AppendIn(catPlayer, new wxIntProperty("Pozice Y", "worm_plr_y", lvl.plrY));
				if (pY) pg->SetPropertyReadOnly(pY, true);
				wxPGProperty* pDir = pg->AppendIn(catPlayer, new wxIntProperty("Výchozí směr", "worm_plr_dir", lvl.plrDir));
				if (pDir) pg->SetPropertyReadOnly(pDir, true);
			}
		}

		// =========================================================================
		// ---> ATOMIX PROPERTY GRID <---
		// =========================================================================
		else if (m_canvas->GetAtomixConfig().isAtomix) {
			const auto& acfg = m_canvas->GetAtomixConfig();

			if (acfg.numLevels > 0 && !acfg.levels.empty()) {
				wxPGChoices lvlChoices;
				for (const auto& pair : acfg.levels) lvlChoices.Add(wxString::Format("Level %d", pair.first), pair.first);
				pg->AppendIn(catMaze, new wxEnumProperty("Aktivní Level", "atomix_sel_level", lvlChoices, m_canvas->GetAtomixSelectedLevel()));
			}

			pg->AppendIn(catMaze, new wxBoolProperty("Zobrazit řešení (Vazby)", "atomix_show_bonds", m_canvas->GetAtomixShowBonds()))->SetAttribute(wxPG_BOOL_USE_CHECKBOX, true);

			auto levelIt = acfg.levels.find(m_canvas->GetAtomixSelectedLevel());
			if (levelIt != acfg.levels.end()) {
				const AtomixLevel& lvl = levelIt->second;

				wxPGProperty* pMname = pg->AppendIn(catMaze, new wxStringProperty("Interní jméno (mname)", "atomix_mname", lvl.mname));
				if (pMname) pg->SetPropertyReadOnly(pMname, true);

				if (!lvl.molecules.empty()) {
					wxPGProperty* catMols = pg->AppendIn(catMaze, new wxPropertyCategory("Atomy (Molekuly)"));
					for (size_t i = 0; i < lvl.molecules.size(); ++i) {
						std::string pfx = "atomix_mol_" + std::to_string(i);

						wxPGProperty* pMol = pg->AppendIn(catMols, new wxStringProperty(wxString::Format("Atom [%d] %s", (int)i, lvl.molecules[i].name), pfx, "<Editace>"));
						pg->AppendIn(pMol, new wxIntProperty("Grafika (ID)", pfx + "_type", lvl.molecules[i].type));
						pg->AppendIn(pMol, new wxIntProperty("Pozice X", pfx + "_x", lvl.molecules[i].x));
						pg->AppendIn(pMol, new wxIntProperty("Pozice Y", pfx + "_y", lvl.molecules[i].y));
						pg->Collapse(pMol);
					}
				}
			}
		}

		// =========================================================================
		// ---> ARK PROPERTY GRID <---
		// =========================================================================
		else if (m_canvas->GetArkConfig().isArk) {
			const auto& arcfg = m_canvas->GetArkConfig();

			if (arcfg.numLevels > 0 && !arcfg.levels.empty()) {
				wxPGChoices lvlChoices;
				for (const auto& pair : arcfg.levels) lvlChoices.Add(wxString::Format("Level %d", pair.first), pair.first);
				pg->AppendIn(catMaze, new wxEnumProperty("Aktivní Level", "ark_sel_level", lvlChoices, m_canvas->GetArkSelectedLevel()));
			}

			auto levelIt = arcfg.levels.find(m_canvas->GetArkSelectedLevel());
			if (levelIt != arcfg.levels.end()) {
				const ArkLevel& lvl = levelIt->second;

				wxPGProperty* catLevel = pg->AppendIn(catMaze, new wxPropertyCategory(wxString::Format("Level %d - Mapa cihel", levelIt->first), "ark_cat_lvl_map"));

				wxPGChoices brickChoices;
				brickChoices.Add("--- Prázdno (-1) ---", -1);
				for (int i = 0; i < 10; ++i) {
					brickChoices.Add(wxString::Format("Cihla Typ %d", i), i);
				}
				brickChoices.Add("Nezničitelná (10)", 10);

				int brickCount = 0;
				for (const auto& [y, row] : lvl.lines) {
					for (int x = 0; x < row.size(); ++x) {
						if (row[x] >= 0) {
							brickCount++;
							pg->AppendIn(catLevel, new wxEnumProperty(
								wxString::Format("Pozice [%d, %d]", x, y),
								wxString::Format("ark_brk_%d_%d", x, y),
								brickChoices,
								row[x]
							));
						}
					}
				}
				pg->AppendIn(catLevel, new wxIntProperty("Celkem cihel v levelu", "ark_lvl_total", brickCount))->Enable(false);
				pg->Collapse(catLevel);
			}

			wxPGProperty* catView = pg->AppendIn(catMaze, new wxPropertyCategory("Zobrazení a Mřížka", "ark_cat_view"));
			pg->AppendIn(catView, new wxBoolProperty("Zobrazit Cihly", "ark_show_bricks", m_canvas->GetArkShowBricks()))->SetAttribute("UseCheckbox", true);
			pg->AppendIn(catView, new wxBoolProperty("Zobrazit Mřížku", "ark_show_grid", m_canvas->GetArkShowGrid()))->SetAttribute("UseCheckbox", true);

			wxPGProperty* pGridW = pg->AppendIn(catView, new wxFloatProperty("Šířka buňky (px)", "ark_tile_w", m_canvas->GetArkTileW()));
			pGridW->SetAttribute("SpinCtrl", true); pGridW->SetAttribute("Step", 0.5);

			wxPGProperty* pGridH = pg->AppendIn(catView, new wxFloatProperty("Výška buňky (px)", "ark_tile_h", m_canvas->GetArkTileH()));
			pGridH->SetAttribute("SpinCtrl", true); pGridH->SetAttribute("Step", 0.5);

			wxPGProperty* catAdv = pg->AppendIn(catMaze, new wxPropertyCategory("Nastavení fyziky a hratelnosti", "ark_cat_adv"));

			pg->AppendIn(catAdv, new wxIntProperty("Počáteční životy", "ark_lives", arcfg.startLives))->Enable(false);
			pg->AppendIn(catAdv, new wxFloatProperty("Základní rychlost míčku", "ark_b_spd", arcfg.ballSpeed))->Enable(false);
			pg->AppendIn(catAdv, new wxFloatProperty("Rychlost pálky", "ark_p_spd", arcfg.plMoveSpeed))->Enable(false);
			pg->AppendIn(catAdv, new wxFloatProperty("Rychlost pádu bonusů", "ark_bonus_spd", arcfg.bonusSpeed))->Enable(false);

			wxPGProperty* catPhysics = pg->AppendIn(catAdv, new wxPropertyCategory("Fyzika a Odrazy", "ark_cat_phys"));
			pg->AppendIn(catPhysics, new wxFloatProperty("Max. rychlost míčku", "ark_b_spd_max", arcfg.ballSpeedMax))->Enable(false);
			pg->AppendIn(catPhysics, new wxFloatProperty("Zrychlení za odraz (+)", "ark_b_spd_add", arcfg.ballSpeedAdd))->Enable(false);
			pg->AppendIn(catPhysics, new wxIntProperty("Chaos úhlu (Pálka)", "ark_rnd_angle", arcfg.ballRndAngle))->Enable(false);
			pg->AppendIn(catPhysics, new wxIntProperty("Chaos úhlu (Cihly)", "ark_rnd_angle_big", arcfg.ballRndAngleBig))->Enable(false);

			wxPGProperty* catScore = pg->AppendIn(catAdv, new wxPropertyCategory("Skóre a Drop rate", "ark_cat_score"));
			pg->AppendIn(catScore, new wxIntProperty("Šance na drop bonusu", "ark_bonus_rnd", arcfg.bonusRnd))->Enable(false);
			pg->AppendIn(catScore, new wxIntProperty("Body: Bonus", "ark_pt_bonus", arcfg.ptBonus))->Enable(false);
			pg->AppendIn(catScore, new wxIntProperty("Body: Extra míček", "ark_pt_balls", arcfg.ptBalls))->Enable(false);

			if (!arcfg.extraParams.empty()) {
				wxPGProperty* catExtra = pg->AppendIn(catAdv, new wxPropertyCategory("Nezpracované INI parametry", "ark_cat_extra"));
				for (const auto& [key, val] : arcfg.extraParams) {
					wxPGProperty* pExt = pg->AppendIn(catExtra, new wxStringProperty(key, "ark_ext_" + key, val));
					pg->SetPropertyReadOnly(pExt, true);
				}
			}

			if (!arcfg.bonuses.empty()) {
				wxPGProperty* catBonuses = pg->AppendIn(catMaze, new wxPropertyCategory("Tabulka Bonusů (Info)", "ark_cat_bonuses"));
				for (const auto& [bId, bDef] : arcfg.bonuses) {
					wxString bType = "Neznámý";
					if (bDef.type == 0) bType = "Rozšíření pálky";
					else if (bDef.type == 1) bType = wxString::Format("Rozdělení na %d míčků", bDef.data);
					else if (bDef.type == 2) bType = wxString::Format("Zpomalení (o %d)", bDef.data);
					else if (bDef.type == 3) bType = "Magnetická pálka";
					else if (bDef.type == 4) bType = wxString::Format("Životy (%s%d)", bDef.data > 0 ? "+" : "", bDef.data);
					else if (bDef.type == 5) bType = "Další úroveň";

					wxPGProperty* pB = pg->AppendIn(catBonuses, new wxStringProperty(wxString::Format("Bonus %d", bId), "ark_b_info_" + std::to_string(bId), bType));
					pg->SetPropertyReadOnly(pB, true);
				}
				pg->Collapse(catBonuses);
			}

			pg->Collapse(catAdv);
		}

		// =========================================================================
		// ---> ENGLISH PROPERTY GRID <---
		// =========================================================================
		else if (m_canvas->GetEnglishConfig().isEnglish) {
			const auto& ecfg = m_canvas->GetEnglishConfig();

			wxPGProperty* catEng = pg->AppendIn(catMaze, new wxPropertyCategory("Modul Angličtiny", "eng_cat_main"));
			wxPGProperty* catIniGlob = pg->AppendIn(catEng, new wxPropertyCategory("Globální nastavení (INI)", "eng_cat_glob"));

			pg->AppendIn(catIniGlob, new wxStringProperty("Jméno výuky (Sekce)", "eng_name", ecfg.lessonName))->Enable(false);
			pg->AppendIn(catIniGlob, new wxStringProperty("Jméno zkoušky (Sekce)", "eng_exam_name", ecfg.examName))->Enable(false);
			pg->AppendIn(catIniGlob, new wxStringProperty("Návratová minihra (learn)", "eng_learn_param", ecfg.learnParam))->Enable(false);
			pg->AppendIn(catIniGlob, new wxIntProperty("Typ zkoušení (exam_typ)", "eng_ex_type", ecfg.examType))->Enable(false);

			wxPGProperty* catUiBtn = pg->AppendIn(catIniGlob, new wxPropertyCategory("UI Tlačítka (CBX ID)"));
			pg->AppendIn(catUiBtn, new wxIntProperty("Exit Button", "eng_btn_exit", ecfg.exitCbx))->Enable(false);
			pg->AppendIn(catUiBtn, new wxIntProperty("Exam Button", "eng_btn_exam", ecfg.examCbx))->Enable(false);
			pg->AppendIn(catUiBtn, new wxIntProperty("Titles Button", "eng_btn_titles", ecfg.titlesCbx))->Enable(false);
			pg->AppendIn(catUiBtn, new wxIntProperty("Learn Button", "eng_btn_learn", ecfg.learnCbx))->Enable(false);
			pg->Collapse(catUiBtn);

			wxString medalsStr = "Nenastaveno";
			if (ecfg.medalsAfter.size() >= 3) {
				medalsStr = wxString::Format("%d (Bronz), %d (Stříbro), %d (Zlato)", ecfg.medalsAfter[0], ecfg.medalsAfter[1], ecfg.medalsAfter[2]);
			}
			else if (!ecfg.medalsAfter.empty()) {
				medalsStr = wxString::Format("%d", ecfg.medalsAfter[0]);
			}
			pg->AppendIn(catIniGlob, new wxStringProperty("Medaile (Max chyb)", "eng_medals", medalsStr))->Enable(false);

			if (!ecfg.lessonItems.empty()) {
				wxPGProperty* catLearn = pg->AppendIn(catMaze, new wxPropertyCategory("Slovíčka a Objekty (Výuka)", "eng_cat_learn"));
				for (size_t i = 0; i < ecfg.lessonItems.size(); ++i) {
					const auto& item = ecfg.lessonItems[i];
					wxPGProperty* pItem = pg->AppendIn(catLearn, new wxStringProperty(wxString::Format("Slovíčko #%d (CBX: %d)", (int)i, item.cbxId), wxString::Format("eng_lrn_%d", item.cbxId), "<Detaily>"));
					pg->AppendIn(pItem, new wxIntProperty("Anglický text (ID)", wxString::Format("eng_lrn_%d_e", (int)i), item.eTextId));
					pg->AppendIn(pItem, new wxIntProperty("Český text (ID)", wxString::Format("eng_lrn_%d_c", (int)i), item.cTextId));
					pg->AppendIn(pItem, new wxIntProperty("Animace / 3D Uzel (ANS)", wxString::Format("eng_lrn_%d_a", (int)i), item.ansId));
					pg->Collapse(pItem);
				}
			}

			if (!ecfg.examItems.empty()) {
				wxPGProperty* catExam = pg->AppendIn(catMaze, new wxPropertyCategory("Parametry zkoušení (Exam)", "eng_cat_exam"));
				if (!ecfg.iconGfxData.empty()) {
					wxPGProperty* pGfx = pg->AppendIn(catExam, new wxStringProperty("Ikony (GFX)", "eng_ex_gfx", ecfg.iconGfxData));
					pg->SetPropertyReadOnly(pGfx, true);
					pg->SetPropertyTextColour(pGfx, wxColour(100, 200, 255));
				}

				for (size_t i = 0; i < ecfg.examItems.size(); ++i) {
					const auto& item = ecfg.examItems[i];
					wxPGProperty* pItem = pg->AppendIn(catExam, new wxStringProperty(wxString::Format("Otázka #%d (CBX: %d)", (int)i, item.cbxId), wxString::Format("eng_ex_%d", item.cbxId), "<Detaily>"));
					pg->AppendIn(pItem, new wxIntProperty("Text otázky (ID)", wxString::Format("eng_ex_%d_t", (int)i), item.textId));
					pg->AppendIn(pItem, new wxIntProperty("Správná odpověď (ANS)", wxString::Format("eng_ex_%d_a", (int)i), item.ansId));
					if (item.dsId >= 0) pg->AppendIn(pItem, new wxIntProperty("Drop Sprite (DS)", wxString::Format("eng_ex_%d_d", (int)i), item.dsId));
					if (item.iconFrame >= 0) pg->AppendIn(pItem, new wxIntProperty("Ikona (Frame)", wxString::Format("eng_ex_%d_f", (int)i), item.iconFrame));
					pg->Collapse(pItem);
				}
			}

			if (!ecfg.extraParams.empty()) {
				wxPGProperty* catExtra = pg->AppendIn(catMaze, new wxPropertyCategory("Nezpracované INI parametry", "eng_cat_extra"));
				for (const auto& [key, val] : ecfg.extraParams) {
					wxPGProperty* pExt = pg->AppendIn(catExtra, new wxStringProperty(key, "eng_ext_" + key, val));
					pg->SetPropertyReadOnly(pExt, true);
				}
				pg->Collapse(catExtra);
			}
		}

		// =========================================================================
		// ---> GALAOID PROPERTY GRID <---
		// =========================================================================
		else if (m_canvas->GetGalaoConfig().isGalao) {
			const auto& gcfg = m_canvas->GetGalaoConfig();

			wxPGProperty* catGalao = pg->AppendIn(catMaze, new wxPropertyCategory("Modul Galao", "galao_cat_main"));

			wxPGProperty* pHi = pg->AppendIn(catGalao, new wxIntProperty("High Score", "galao_hiscore", gcfg.hiScore));
			if (pHi) pg->SetPropertyReadOnly(pHi, true);

			wxString medalsStr = "Nenastaveno";
			if (gcfg.medalsAfter.size() >= 3) {
				medalsStr = wxString::Format("%d (Bronz), %d (Stříbro), %d (Zlato)",
					gcfg.medalsAfter[0], gcfg.medalsAfter[1], gcfg.medalsAfter[2]);
			}
			else if (!gcfg.medalsAfter.empty()) {
				medalsStr = wxString::Format("%d", gcfg.medalsAfter[0]);
			}

			wxPGProperty* pMedals = pg->AppendIn(catGalao, new wxStringProperty("Medaile (Skóre k zisku)", "galao_medals", medalsStr));
			if (pMedals) pg->SetPropertyReadOnly(pMedals, true);

			if (!gcfg.screens.empty()) {
				wxPGChoices screenChoices;
				for (size_t i = 0; i < gcfg.screens.size(); ++i) {
					screenChoices.Add(wxString::Format("Index %d (GFX: %d)", (int)i, gcfg.screens[i]), (int)i);
				}

				int currentSel = m_canvas->GetGalaoSelectedScreen();
				if (currentSel >= gcfg.screens.size()) currentSel = 0;

				pg->AppendIn(catGalao, new wxEnumProperty("Aktivní Obrazovka", "galao_sel_screen", screenChoices, currentSel));
			}
		}

		// =========================================================================
		// ---> FLAPPY PROPERTY GRID <---
		// =========================================================================
		else if (m_canvas->GetFlappyConfig().isFlappy) {
			const auto& fcfg = m_canvas->GetFlappyConfig();
			wxPGProperty* catFlappy = pg->AppendIn(catMaze, new wxPropertyCategory("Modul Flappy", "flappy_cat_main"));

			wxPGProperty* catView = pg->AppendIn(catFlappy, new wxPropertyCategory("Zobrazení vrstev", "flappy_cat_view"));
			pg->SetPropertyAttribute(pg->AppendIn(catView, new wxBoolProperty("Zobrazit Logické Zdi (Oranžová)", "flappy_show_walls", m_canvas->GetFlappyShowLogicalWalls())), wxPG_BOOL_USE_CHECKBOX, true);
			pg->SetPropertyAttribute(pg->AppendIn(catView, new wxBoolProperty("Zobrazit Logické Cesty (Zelená)", "flappy_show_paths", m_canvas->GetFlappyShowLogicalPaths())), wxPG_BOOL_USE_CHECKBOX, true);

			wxString medalsStr = "Nenastaveno";
			if (fcfg.medalsAfter.size() >= 3) {
				medalsStr = wxString::Format("%d (Bronz), %d (Stříbro), %d (Zlato)", fcfg.medalsAfter[0], fcfg.medalsAfter[1], fcfg.medalsAfter[2]);
			}
			wxPGProperty* pMedals = pg->AppendIn(catFlappy, new wxStringProperty("Medaile (Chyby)", "flappy_medals", medalsStr));
			if (pMedals) pg->SetPropertyReadOnly(pMedals, true);

			wxPGChoices diffChoices;
			if (fcfg.difficultyLevels.count(0)) diffChoices.Add("Lehká (Easy)", 0);
			if (fcfg.difficultyLevels.count(1)) diffChoices.Add("Střední (Medium)", 1);
			if (fcfg.difficultyLevels.count(2)) diffChoices.Add("Těžká (Hard)", 2);

			int curDiff = m_canvas->GetFlappySelectedDifficulty();
			pg->AppendIn(catFlappy, new wxEnumProperty("Obtížnost", "flappy_sel_diff", diffChoices, curDiff));

			if (fcfg.difficultyLevels.count(curDiff)) {
				const auto& levels = fcfg.difficultyLevels.at(curDiff);
				wxPGChoices lvlChoices;
				for (size_t i = 0; i < levels.size(); ++i) {
					lvlChoices.Add(wxString::Format("Úroveň %d (LEV ID: %d)", (int)i + 1, levels[i]), (int)i);
				}
				int curLvlIdx = m_canvas->GetFlappySelectedLevelIndex();
				pg->AppendIn(catFlappy, new wxEnumProperty("Aktivní Mapa (.lev)", "flappy_sel_level", lvlChoices, curLvlIdx));
			}

			if (!fcfg.extraParams.empty()) {
				wxPGProperty* catExtra = pg->AppendIn(catFlappy, new wxPropertyCategory("Nezpracované INI parametry", "flappy_cat_extra"));
				for (const auto& [key, val] : fcfg.extraParams) {
					wxPGProperty* pExt = pg->AppendIn(catExtra, new wxStringProperty(key, "flappy_ext_" + key, val));
					pg->SetPropertyReadOnly(pExt, true);
				}
				pg->Collapse(catExtra);
			}

			const auto& bgNames = m_canvas->GetFlappyBackgroundNames();
			if (!bgNames.empty()) {
				wxPGChoices bgChoices;
				for (size_t i = 0; i < bgNames.size(); ++i) {
					bgChoices.Add(bgNames[i], i);
				}
				pg->AppendIn(catFlappy, new wxEnumProperty("Vybrat Pozadí (back.gfx)", "flappy_sel_bg", bgChoices, m_canvas->GetFlappySelectedBackground()));
			}
		}

		// =========================================================================
		// ---> PEXESO PROPERTY GRID <---
		// =========================================================================
		else if (m_canvas->GetPexesoConfig().isPexeso) {
			const auto& pcfg = m_canvas->GetPexesoConfig();
			wxPGProperty* catPexeso = pg->AppendIn(catMaze, new wxPropertyCategory("Modul Pexeso", "pexeso_cat_main"));

			if (!pcfg.variants.empty()) {
				wxPGChoices varChoices;
				for (const auto& pair : pcfg.variants) {
					varChoices.Add(pair.first, varChoices.GetCount());
				}
				pg->AppendIn(catPexeso, new wxEnumProperty("Vybraná varianta", "pex_sel_var", varChoices, varChoices.Index(m_canvas->GetPexesoSelectedVariant())));
			}

			auto it = pcfg.variants.find(m_canvas->GetPexesoSelectedVariant());
			if (it != pcfg.variants.end()) {
				const auto& var = it->second;

				pg->AppendIn(catPexeso, new wxStringProperty("Velikost mřížky", "pex_size", var.pexsize == 0 ? "6x6 (Normal)" : "4x4 (Small)"))->Enable(false);
				pg->AppendIn(catPexeso, new wxStringProperty("Zdroj pozadí", "pex_back", var.backGfx))->Enable(false);
				pg->AppendIn(catPexeso, new wxIntProperty("Snímek pozadí", "pex_back_fr", var.backFrame))->Enable(false);
				wxPGProperty* pGfx = pg->AppendIn(catPexeso, new wxStringProperty("Zdroj karet (pex*.gfx)", "pex_gfx", var.cardGfx));
				pg->SetPropertyReadOnly(pGfx, true);

				if (m_canvas->GetPexesoIsMissingCards()) {
					pg->SetPropertyTextColour(pGfx, wxColour(255, 200, 200));
					pg->SetPropertyBackgroundColour(pGfx, wxColour(130, 0, 0));

					if (m_statusBar) {
						m_statusBar->SetStatusText(wxString::Format("CHYBA PEXESA: Soubor '%s' chybí na disku!", var.cardGfx.c_str()));
					}
				}
				pg->AppendIn(catPexeso, new wxIntProperty("Snímek rubu karty", "pex_gfx_back", var.cardBackFrame))->Enable(false);

				wxString medalsStr = "Nenastaveno";
				if (var.medalsAfter.size() >= 3) {
					medalsStr = wxString::Format("%d (Bronz), %d (Stříbro), %d (Zlato)", var.medalsAfter[0], var.medalsAfter[1], var.medalsAfter[2]);
				}
				pg->AppendIn(catPexeso, new wxStringProperty("Medaile (Max chyb)", "pex_medals", medalsStr))->Enable(false);

				wxPGProperty* catArrays = pg->AppendIn(catPexeso, new wxPropertyCategory("Konfigurace párů (Indexy Líců)"));
				wxString oddStr, evenStr;
				for (size_t i = 0; i < var.gfxOdd.size(); i++) oddStr += std::to_string(var.gfxOdd[i]) + (i == var.gfxOdd.size() - 1 ? "" : ", ");
				for (size_t i = 0; i < var.gfxEven.size(); i++) evenStr += std::to_string(var.gfxEven[i]) + (i == var.gfxEven.size() - 1 ? "" : ", ");

				pg->AppendIn(catArrays, new wxStringProperty("Karty 1 (Odd)", "pex_odd", oddStr))->Enable(false);
				pg->AppendIn(catArrays, new wxStringProperty("Karty 2 (Even)", "pex_even", evenStr))->Enable(false);
				pg->Collapse(catArrays);
			}
		}

		// =========================================================================
		// ---> POEMS PROPERTY GRID <---
		// =========================================================================
		else if (m_canvas->GetPoemsConfig().isPoems) {
			const auto& pcfg = m_canvas->GetPoemsConfig();
			wxPGProperty* catPoems = pg->AppendIn(catMaze, new wxPropertyCategory("Modul Básničky", "poems_cat_main"));

			wxString medalsStr = "Nenastaveno";
			if (pcfg.medalsAfter.size() >= 3) {
				medalsStr = wxString::Format("%d (Bronz), %d (Stříbro), %d (Zlato)", pcfg.medalsAfter[0], pcfg.medalsAfter[1], pcfg.medalsAfter[2]);
			}
			pg->AppendIn(catPoems, new wxStringProperty("Medaile (Max chyb)", "poems_medals", medalsStr))->Enable(false);

			wxPGProperty* catTxt = pg->AppendIn(catPoems, new wxPropertyCategory("Datové polest (Z .txf souboru)"));

			if (!pcfg.poemIds.empty()) {
				wxPGChoices poemChoices;
				for (size_t i = 0; i < pcfg.poemIds.size(); ++i) {
					poemChoices.Add(wxString::Format("Básnička %d (ID: %d)", (int)i + 1, pcfg.poemIds[i]), (int)i);
				}
				pg->AppendIn(catPoems, new wxEnumProperty("Vybraná Básnička", "poems_sel_poem", poemChoices, m_canvas->GetPoemsSelectedPoem()));
			}

			wxString wStr;
			for (size_t i = 0; i < pcfg.wordIds.size(); i++) wStr += std::to_string(pcfg.wordIds[i]) + (i == pcfg.wordIds.size() - 1 ? "" : ", ");
			pg->AppendIn(catTxt, new wxStringProperty("ID Slov (words)", "poems_words", wStr))->Enable(false);
			pg->Collapse(catTxt);

			if (!pcfg.extraParams.empty()) {
				wxPGProperty* catExt = pg->AppendIn(catPoems, new wxPropertyCategory("Ostatní INI parametry"));
				for (const auto& [k, v] : pcfg.extraParams) {
					pg->AppendIn(catExt, new wxStringProperty(k, "poems_ext_" + k, v))->Enable(false);
				}
				pg->Collapse(catExt);
			}
		}

		// =========================================================================
		// ---> MATH PROPERTY GRID <---
		// =========================================================================
		else if (m_canvas->GetMathConfig().isMath) {
			const auto& mcfg = m_canvas->GetMathConfig();
			wxPGProperty* catMath = pg->AppendIn(catMaze, new wxPropertyCategory("Modul Matematika", "math_cat_main"));

			if (!mcfg.exercises.empty()) {
				wxPGChoices exChoices;
				for (size_t i = 0; i < mcfg.exercises.size(); ++i) {
					exChoices.Add(wxString::Format("Příklad %d: %s = %d", mcfg.exercises[i].id, mcfg.exercises[i].equation.c_str(), mcfg.exercises[i].answer), (int)i);
				}
				pg->AppendIn(catMath, new wxEnumProperty("Vybraný Příklad", "math_sel_ex", exChoices, m_canvas->GetMathSelectedExercise()));
			}

			wxString medalsStr = "Nenastaveno";
			if (mcfg.medalsAfter.size() >= 3) {
				medalsStr = wxString::Format("%d (Bronz), %d (Stříbro), %d (Zlato)", mcfg.medalsAfter[0], mcfg.medalsAfter[1], mcfg.medalsAfter[2]);
			}

			pg->AppendIn(catMath, new wxStringProperty("Medaile (Max chyb)", "math_medals", medalsStr))->Enable(false);
			if (!mcfg.extraParams.empty()) {
				wxPGProperty* catExt = pg->AppendIn(catMath, new wxPropertyCategory("Ostatní INI parametry"));
				for (const auto& [k, v] : mcfg.extraParams) {
					pg->AppendIn(catExt, new wxStringProperty(k, "math_ext_" + k, v))->Enable(false);
				}
				pg->Collapse(catExt);
			}
		}

		// =========================================================================
		// ---> OMAL PROPERTY GRID <---
		// =========================================================================
		else if (m_canvas->GetOmalConfig().isOmal) {
			const auto& ocfg = m_canvas->GetOmalConfig();
			wxPGProperty* catOmal = pg->AppendIn(catMaze, new wxPropertyCategory("Modul Omalovánky", "omal_cat_main"));

			if (!ocfg.levels.empty()) {
				wxPGChoices lvlChoices;
				for (size_t i = 0; i < ocfg.levels.size(); ++i) {
					lvlChoices.Add(ocfg.levels[i].name, (int)i);
				}
				pg->AppendIn(catOmal, new wxEnumProperty("Aktivní Obrázek", "omal_sel_lvl", lvlChoices, m_canvas->GetOmalSelectedLevel()));

				int curLvl = m_canvas->GetOmalSelectedLevel();
				if (curLvl >= 0 && curLvl < ocfg.levels.size()) {
					const auto& lvl = ocfg.levels[curLvl];

					wxPGProperty* pGfx = pg->AppendIn(catOmal, new wxStringProperty("Zdroj (picgfx)", "omal_gfx", lvl.picgfx));
					pg->SetPropertyReadOnly(pGfx, true);

					wxPGProperty* pFr = pg->AppendIn(catOmal, new wxIntProperty("Snímek (picframe)", "omal_fr", lvl.picframe));
					pg->SetPropertyReadOnly(pFr, true);

					wxPGProperty* pSnd = pg->AppendIn(catOmal, new wxStringProperty("Zvuk (sound)", "omal_snd", lvl.sound));
					pg->SetPropertyReadOnly(pSnd, true);

					wxString colorsStr = "";
					for (size_t i = 0; i < lvl.colors.size(); i++) {
						colorsStr += std::to_string(lvl.colors[i]) + (i == lvl.colors.size() - 1 ? "" : ", ");
					}
					wxPGProperty* pCol = pg->AppendIn(catOmal, new wxStringProperty(wxString::Format("Barvy segmentů (%d)", (int)lvl.colors.size()), "omal_cols", colorsStr));
					pg->SetPropertyReadOnly(pCol, true);
				}
			}

			if (!ocfg.extraParams.empty()) {
				wxPGProperty* catExt = pg->AppendIn(catOmal, new wxPropertyCategory("Ostatní INI parametry"));
				for (const auto& [k, v] : ocfg.extraParams) {
					pg->AppendIn(catExt, new wxStringProperty(k, "omal_ext_" + k, v))->Enable(false);
				}
				pg->Collapse(catExt);
			}
		}

		// =========================================================================
		// ---> XICHTY PROPERTY GRID <---
		// =========================================================================
		else if (m_canvas->GetKsichtyConfig().isKsichty) {
			const auto& xcfg = m_canvas->GetKsichtyConfig();
			wxPGProperty* catKsichty = pg->AppendIn(catMaze, new wxPropertyCategory("Modul Ksichty", "xichty_cat_main"));

			if (xcfg.isLeftover) {
				wxPGProperty* pWarn = pg->AppendIn(catKsichty, new wxStringProperty("Upozornění!", "xichty_warn", "Zbytková data z CDR-14 (Chybí v INI)"));
				pg->SetPropertyReadOnly(pWarn, true);
				pg->SetPropertyTextColour(pWarn, *wxWHITE);
				pg->SetPropertyBackgroundColour(pWarn, wxColour(200, 50, 50));
			}

			std::string gfxNames = "";
			for (const auto& g : xcfg.gfxFiles) {
				if (!gfxNames.empty()) gfxNames += ", ";
				gfxNames += g;
			}
			pg->AppendIn(catKsichty, new wxStringProperty("Grafika (GFX)", "xichty_gfx", gfxNames))->Enable(false);

			wxPGProperty* catParts = pg->AppendIn(catKsichty, new wxPropertyCategory("Stavba obličeje", "xichty_cat_parts"));

			const char* partNames[8] = { "Hlava", "Nos", "Oči", "Ústa", "Uši", "Vlasy", "Vousy", "Brýle" };

			for (int i = 0; i < 8; i++) {
				wxPGChoices choices;
				choices.Add("Žádné (-1)", -1);

				for (int v = 0; v < xcfg.numgfx[i]; v++) {
					choices.Add(wxString::Format("Varianta %d (Frame %d)", v + 1, xcfg.startgfx[i] + v), v);
				}

				pg->AppendIn(catParts, new wxEnumProperty(
					partNames[i],
					wxString::Format("xichty_part_%d", i),
					choices,
					m_canvas->GetKsichtyPart(i)
				));
			}
		}

		// =========================================================================
		// ---> QUIXY PROPERTY GRID <---
		// =========================================================================
		else if (m_canvas->GetQuixyConfig().isQuixy) {
			const auto& qcfg = m_canvas->GetQuixyConfig();
			wxPGProperty* catQuixy = pg->AppendIn(catMaze, new wxPropertyCategory("Modul Quixy (Kaňky)", "quixy_cat_main"));

			pg->AppendIn(catQuixy, new wxIntProperty("Počet Levelů", "quixy_num", qcfg.numLevels))->Enable(false);
			pg->AppendIn(catQuixy, new wxIntProperty("High Score", "quixy_hi", qcfg.hiScore))->Enable(false);

			wxString medalsStr = "Nenastaveno";
			if (qcfg.medalsAfter.size() >= 3) {
				medalsStr = wxString::Format("%d (Bronz), %d (Stříbro), %d (Zlato)", qcfg.medalsAfter[0], qcfg.medalsAfter[1], qcfg.medalsAfter[2]);
			}
			pg->AppendIn(catQuixy, new wxStringProperty("Medaile (Skóre)", "quixy_medals", medalsStr))->Enable(false);

			pg->AppendIn(catQuixy, new wxBoolProperty("Zobrazit Bloky z INI", "quixy_show_blocks", m_canvas->GetQuixyShowBlocks()))->SetAttribute(wxPG_BOOL_USE_CHECKBOX, true);

			wxPGChoices styleChoices;
			styleChoices.Add("Původní hra (Modrá s bílým okrajem)", 0);
			styleChoices.Add("Textura 0 (z textures.gfx)", 1);
			styleChoices.Add("Textura 1 (z textures.gfx)", 2);
			pg->AppendIn(catQuixy, new wxEnumProperty("Styl Bloků", "quixy_block_style", styleChoices, m_canvas->GetQuixyBlockStyle()));

			if (qcfg.numLevels > 0 && !qcfg.levels.empty()) {
				wxPGChoices lvlChoices;
				for (const auto& pair : qcfg.levels) lvlChoices.Add(wxString::Format("Level %d", pair.first), pair.first);
				pg->AppendIn(catQuixy, new wxEnumProperty("Aktivní Level", "quixy_sel_level", lvlChoices, m_canvas->GetQuixySelectedLevel()));
			}

			auto levelIt = qcfg.levels.find(m_canvas->GetQuixySelectedLevel());
			if (levelIt != qcfg.levels.end()) {
				const QuixyLevel& lvl = levelIt->second;

				wxPGProperty* pReq = pg->AppendIn(catQuixy, new wxPropertyCategory("Podmínky výhry"));
				pg->AppendIn(pReq, new wxIntProperty("Požadováno zabrat (tofill)", "qx_tf", lvl.toFill))->Enable(false);
				pg->AppendIn(pReq, new wxIntProperty("Již zabráno (amountfilled)", "qx_af", lvl.amountFilled))->Enable(false);

				wxPGProperty* pC1 = pg->AppendIn(catQuixy, new wxPropertyCategory("Nepřítel 1 (Velká Kaňka)"));
				pg->AppendIn(pC1, new wxIntProperty("Start počet", "qx_c1_st", lvl.creat1Start))->Enable(false);
				pg->AppendIn(pC1, new wxIntProperty("Max počet", "qx_c1_mx", lvl.creat1Max))->Enable(false);
				pg->AppendIn(pC1, new wxIntProperty("Základní rychlost", "qx_c1_sp", lvl.creat1Speed))->Enable(false);
				pg->Collapse(pC1);

				wxPGProperty* pC2 = pg->AppendIn(catQuixy, new wxPropertyCategory("Nepřítel 2 (Jiskry na čáře)"));
				pg->AppendIn(pC2, new wxIntProperty("Start počet", "qx_c2_st", lvl.creat2Start))->Enable(false);
				pg->AppendIn(pC2, new wxIntProperty("Základní rychlost", "qx_c2_sp", lvl.creat2Speed))->Enable(false);
				pg->Collapse(pC2);

				wxPGProperty* pB = pg->AppendIn(catQuixy, new wxPropertyCategory("Startovní/Bezpečné Bloky"));
				pg->AppendIn(pB, new wxIntProperty("Počet bloků", "qx_b_num", (int)lvl.blocks.size()))->Enable(false);
				for (size_t i = 0; i < lvl.blocks.size(); ++i) {
					wxString bLbl = wxString::Format("Blok %d [X:%d Y:%d W:%d H:%d]", (int)i, lvl.blocks[i].x, lvl.blocks[i].y, lvl.blocks[i].w, lvl.blocks[i].h);
					pg->AppendIn(pB, new wxStringProperty(wxString::Format("Bound: %d", lvl.blocks[i].bound), "qx_b_" + std::to_string(i), bLbl))->Enable(false);
				}
			}
		}

		// =========================================================================
		// ---> KAPKY PROPERTY GRID <---
		// =========================================================================
		else if (m_canvas->GetKapkyConfig().isKapky) {
			const auto& kcfg = m_canvas->GetKapkyConfig();
			wxPGProperty* catKapky = pg->AppendIn(catMaze, new wxPropertyCategory("Modul Kapky", "kapky_cat_main"));

			pg->AppendIn(catKapky, new wxIntProperty("High Score", "kapky_hi", kcfg.hiScore))->Enable(false);

			wxString medalsStr = "Nenastaveno";
			if (kcfg.medalsAfter.size() >= 3) {
				medalsStr = wxString::Format("%d (Bronz), %d (Stříbro), %d (Zlato)", kcfg.medalsAfter[0], kcfg.medalsAfter[1], kcfg.medalsAfter[2]);
			}
			pg->AppendIn(catKapky, new wxStringProperty("Medaile (Skóre)", "kapky_medals", medalsStr))->Enable(false);

			pg->AppendIn(catKapky, new wxBoolProperty("Zobrazit Galerii Objektů", "kapky_show_gallery", m_canvas->GetKapkyShowGallery()))->SetAttribute(wxPG_BOOL_USE_CHECKBOX, true);
		}

		// =========================================================================
		// ---> ASTRO PROPERTY GRID <---
		// =========================================================================
		else if (m_canvas->GetAstroConfig().isAstro) {
			const auto& acfg = m_canvas->GetAstroConfig();
			wxPGProperty* catAstro = pg->AppendIn(catMaze, new wxPropertyCategory("Modul Astro", "astro_cat_main"));

			wxPGProperty* catGlob = pg->AppendIn(catAstro, new wxPropertyCategory("Globální Pravidla"));
			pg->AppendIn(catGlob, new wxIntProperty("Počet Levelů", "as_nlvl", acfg.numLevels))->Enable(false);
			pg->AppendIn(catGlob, new wxIntProperty("Počáteční Životy", "as_nlv", acfg.numLives))->Enable(false);
			pg->AppendIn(catGlob, new wxIntProperty("Skóre za Život", "as_scliv", acfg.scAddLive))->Enable(false);

			wxPGProperty* catEn = pg->AppendIn(catAstro, new wxPropertyCategory("Zdraví (Energie) Entit"));
			pg->AppendIn(catEn, new wxIntProperty("Meteor", "as_en_m", acfg.enMeteor))->Enable(false);
			pg->AppendIn(catEn, new wxIntProperty("UFO Střela", "as_en_uf", acfg.enUfoFire))->Enable(false);
			pg->AppendIn(catEn, new wxIntProperty("UFO", "as_en_u", acfg.enUfo))->Enable(false);
			pg->Collapse(catEn);

			wxPGProperty* catSc = pg->AppendIn(catAstro, new wxPropertyCategory("Bodování (Skóre)"));
			pg->AppendIn(catSc, new wxIntProperty("Meteor", "as_sc_m", acfg.scMeteor))->Enable(false);
			pg->AppendIn(catSc, new wxIntProperty("UFO", "as_sc_u", acfg.scUfo))->Enable(false);
			pg->AppendIn(catSc, new wxIntProperty("Multiplikátor Bonusu", "as_sc_b", acfg.scBonus))->Enable(false);
			pg->Collapse(catSc);

			wxString medalsStr = "Nenastaveno";
			if (acfg.medalsAfter.size() >= 3) {
				medalsStr = wxString::Format("%d (Bronz), %d (Stříbro), %d (Zlato)", acfg.medalsAfter[0], acfg.medalsAfter[1], acfg.medalsAfter[2]);
			}
			pg->AppendIn(catAstro, new wxStringProperty("Medaile (Skóre)", "astro_medals", medalsStr))->Enable(false);

			if (acfg.numLevels > 0 && !acfg.levels.empty()) {
				wxPGChoices lvlChoices;
				for (const auto& pair : acfg.levels) lvlChoices.Add(wxString::Format("Level %d", pair.first), pair.first);
				pg->AppendIn(catAstro, new wxEnumProperty("Aktivní Level", "astro_sel_level", lvlChoices, m_canvas->GetAstroSelectedLevel()));
			}

			auto levelIt = acfg.levels.find(m_canvas->GetAstroSelectedLevel());
			if (levelIt != acfg.levels.end()) {
				const AstroLevel& lvl = levelIt->second;

				wxPGProperty* pLvl = pg->AppendIn(catAstro, new wxPropertyCategory("Parametry Levelu"));
				pg->AppendIn(pLvl, new wxIntProperty("Časový Bonus", "as_l_bns", lvl.bonus))->Enable(false);

				wxPGProperty* pMet = pg->AppendIn(pLvl, new wxPropertyCategory("Meteority"));
				pg->AppendIn(pMet, new wxIntProperty("Počáteční počet", "as_l_msn", lvl.metStartNum))->Enable(false);
				pg->AppendIn(pMet, new wxIntProperty("Počáteční velikost", "as_l_mss", lvl.metStartSize))->Enable(false);
				pg->AppendIn(pMet, new wxIntProperty("Konečná velikost", "as_l_mes", lvl.metEndSize))->Enable(false);
				pg->AppendIn(pMet, new wxIntProperty("Štěpení (MaxCrash)", "as_l_mmc", lvl.metMaxCrash))->Enable(false);

				wxPGProperty* pUfo = pg->AppendIn(pLvl, new wxPropertyCategory("UFO (Létající Talíře)"));
				pg->AppendIn(pUfo, new wxIntProperty("Max počet", "as_l_umn", lvl.ufoMaxNum))->Enable(false);
				pg->AppendIn(pUfo, new wxIntProperty("Pravděpodobnost objevení", "as_l_up", lvl.ufoProb))->Enable(false);
				pg->AppendIn(pUfo, new wxIntProperty("Pravděpodobnost Min", "as_l_upm", lvl.ufoProbMin))->Enable(false);
				pg->AppendIn(pUfo, new wxIntProperty("Agrese", "as_l_ua", lvl.ufoAgression))->Enable(false);
				pg->AppendIn(pUfo, new wxIntProperty("Agrese Min", "as_l_uam", lvl.ufoMinAgress))->Enable(false);
			}
		}

		// =========================================================================
		// ---> XIXIT PROPERTY GRID <---
		// =========================================================================
		else if (m_canvas->GetXixitConfig().isXixit) {
			const auto& xcfg = m_canvas->GetXixitConfig();
			wxPGProperty* catXixit = pg->AppendIn(catMaze, new wxPropertyCategory("Modul Xixit", "xixit_cat_main"));

			pg->AppendIn(catXixit, new wxIntProperty("High Score", "xixit_hi", xcfg.hiScore))->Enable(false);

			wxString medalsStr = "Nenastaveno";
			if (xcfg.medalsAfter.size() >= 3) {
				medalsStr = wxString::Format("%d (Bronz), %d (Stříbro), %d (Zlato)", xcfg.medalsAfter[0], xcfg.medalsAfter[1], xcfg.medalsAfter[2]);
			}
			pg->AppendIn(catXixit, new wxStringProperty("Medaile (Skóre)", "xixit_medals", medalsStr))->Enable(false);

			if (!xcfg.extraParams.empty()) {
				wxPGProperty* catExt = pg->AppendIn(catXixit, new wxPropertyCategory("Ostatní INI parametry"));
				for (const auto& [k, v] : xcfg.extraParams) {
					pg->AppendIn(catExt, new wxStringProperty(k, "xixit_ext_" + k, v))->Enable(false);
				}
				pg->Collapse(catExt);
			}
		}

		// =========================================================================
		// ---> QUICKMANIA PROPERTY GRID <---
		// =========================================================================
		else if (m_canvas->GetQuickmaniaConfig().isQuickmania) {
			const auto& qcfg = m_canvas->GetQuickmaniaConfig();
			wxPGProperty* catQm = pg->AppendIn(catMaze, new wxPropertyCategory("Modul Banditi", "qm_cat_main"));

			if (qcfg.isInter) {
				wxPGProperty* pWarn = pg->AppendIn(catQm, new wxStringProperty("Upozornění!", "qm_warn", "Zbytková/Spojovací data (Chybí v INI)"));
				pg->SetPropertyReadOnly(pWarn, true);
				pg->SetPropertyTextColour(pWarn, *wxWHITE);
				pg->SetPropertyBackgroundColour(pWarn, wxColour(200, 50, 50));
			}
			else {
				wxString medalsStr = "Nenastaveno";
				if (qcfg.medalsAfter.size() >= 3) {
					medalsStr = wxString::Format("%d (Bronz), %d (Stříbro), %d (Zlato)", qcfg.medalsAfter[0], qcfg.medalsAfter[1], qcfg.medalsAfter[2]);
				}
				pg->AppendIn(catQm, new wxStringProperty("Medaile (Skóre)", "qm_medals", medalsStr))->Enable(false);

				wxPGProperty* catPoints = pg->AppendIn(catQm, new wxPropertyCategory("Základní Skóre"));
				pg->AppendIn(catPoints, new wxIntProperty("Quick Bonus", "qm_qb", qcfg.points.qbonus))->Enable(false);
				pg->AppendIn(catPoints, new wxIntProperty("Dokončení Levelu", "qm_pl", qcfg.points.level))->Enable(false);
				pg->AppendIn(catPoints, new wxIntProperty("Čas (x Zbytek)", "qm_pt", qcfg.points.time))->Enable(false);
				pg->Collapse(catPoints);

				wxPGProperty* catBonus = pg->AppendIn(catQm, new wxPropertyCategory("Bonusové Předměty"));
				pg->AppendIn(catBonus, new wxIntProperty("Spawn Min Delay", "qm_bsm", qcfg.bonus.showMin))->Enable(false);
				pg->AppendIn(catBonus, new wxIntProperty("Spawn Rnd Delay", "qm_bsr", qcfg.bonus.showRnd))->Enable(false);
				pg->AppendIn(catBonus, new wxIntProperty("Extra Čas", "qm_bet", qcfg.bonus.extratime))->Enable(false);
				pg->Collapse(catBonus);

				if (qcfg.numLevels > 0 && !qcfg.levels.empty()) {
					wxPGChoices lvlChoices;
					for (const auto& pair : qcfg.levels) lvlChoices.Add(wxString::Format("Level %d", pair.first), pair.first);
					pg->AppendIn(catQm, new wxEnumProperty("Aktivní Level", "qm_sel_level", lvlChoices, m_canvas->GetQuickmaniaSelectedLevel()));
				}

				auto levelIt = qcfg.levels.find(m_canvas->GetQuickmaniaSelectedLevel());
				if (levelIt != qcfg.levels.end()) {
					const QuickmaniaLevel& lvl = levelIt->second;
					wxPGProperty* pLvl = pg->AppendIn(catQm, new wxPropertyCategory("Parametry Levelu"));

					pg->AppendIn(pLvl, new wxIntProperty("Max Banditi (Šneci)", "qm_l_ms", lvl.maxSneks))->Enable(false);
					pg->AppendIn(pLvl, new wxIntProperty("Požadováno Zabití", "qm_l_sn", lvl.snails))->Enable(false);
					pg->AppendIn(pLvl, new wxIntProperty("Čas (Sekundy)", "qm_l_ti", lvl.time))->Enable(false);
					pg->AppendIn(pLvl, new wxIntProperty("Spawn Min Delay", "qm_l_sm", lvl.showMin))->Enable(false);
					pg->AppendIn(pLvl, new wxIntProperty("Spawn Rnd Delay", "qm_l_sr", lvl.showRnd))->Enable(false);

					if (!lvl.snekAnis.empty()) {
						wxPGProperty* pTypes = pg->AppendIn(pLvl, new wxPropertyCategory("Typy Nepřátel v Levelu"));
						for (size_t i = 0; i < lvl.snekAnis.size(); ++i) {
							wxString desc = wxString::Format("Typ %d: %s", (int)i + 1, lvl.snekAnis[i]);
							wxString stats = wxString::Format("Váha: %d | Nutno zabít: %d | Skóre: %d",
								(i < lvl.snekWeigh.size() ? lvl.snekWeigh[i] : 0),
								(i < lvl.snekKilled.size() ? lvl.snekKilled[i] : 0),
								(i < lvl.snekPts.size() ? lvl.snekPts[i] : 0));
							pg->AppendIn(pTypes, new wxStringProperty(desc, wxString::Format("qm_e_%d", (int)i), stats))->Enable(false);
						}
					}
				}
			}
		}

		// =========================================================================
		// ---> KEYKILL PROPERTY GRID <---
		// =========================================================================
		else if (m_canvas->GetKeyKillConfig().isKeyKill) {
			const auto& kcfg = m_canvas->GetKeyKillConfig();
			wxPGProperty* catKeyKill = pg->AppendIn(catMaze, new wxPropertyCategory("Modul Písař", "keykill_cat_main"));

			if (kcfg.isLeftover) {
				wxPGProperty* pWarn = pg->AppendIn(catKeyKill, new wxStringProperty("Upozornění!", "keykill_warn", "Zbytková/Nepoužitá verze ROM"));
				pg->SetPropertyReadOnly(pWarn, true);
				pg->SetPropertyTextColour(pWarn, *wxWHITE);
				pg->SetPropertyBackgroundColour(pWarn, wxColour(200, 50, 50));
			}
			else {
				pg->AppendIn(catKeyKill, new wxIntProperty("High Score", "keykill_hi", kcfg.hiScore))->Enable(false);

				if (kcfg.numAnims != -1) {
					pg->AppendIn(catKeyKill, new wxIntProperty("Počet Animací", "keykill_numa", kcfg.numAnims))->Enable(false);
				}

				wxString medalsStr = "Nenastaveno";
				if (kcfg.medalsAfter.size() >= 3) {
					medalsStr = wxString::Format("%d (Bronz), %d (Stříbro), %d (Zlato)", kcfg.medalsAfter[0], kcfg.medalsAfter[1], kcfg.medalsAfter[2]);
				}
				pg->AppendIn(catKeyKill, new wxStringProperty("Medaile (Skóre)", "keykill_medals", medalsStr))->Enable(false);

				if (!kcfg.extraParams.empty()) {
					wxPGProperty* catExt = pg->AppendIn(catKeyKill, new wxPropertyCategory("Ostatní INI parametry"));
					for (const auto& [k, v] : kcfg.extraParams) {
						pg->AppendIn(catExt, new wxStringProperty(k, "keykill_ext_" + k, v))->Enable(false);
					}
					pg->Collapse(catExt);
				}
			}
		}

		// =========================================================================
		// ---> PISK PROPERTY GRID <---
		// =========================================================================
		else if (m_canvas->GetPiskConfig().isPisk) {
			const auto& pcfg = m_canvas->GetPiskConfig();
			wxPGProperty* catPisk = pg->AppendIn(catMaze, new wxPropertyCategory("Modul Piškvorky", "pisk_cat_main"));

			pg->AppendIn(catPisk, new wxIntProperty("High Score", "pisk_hi", pcfg.hiScore))->Enable(false);

			wxString medalsStr = "Nenastaveno";
			if (pcfg.medalsAfter.size() >= 3) {
				medalsStr = wxString::Format("%d (Bronz), %d (Stříbro), %d (Zlato)", pcfg.medalsAfter[0], pcfg.medalsAfter[1], pcfg.medalsAfter[2]);
			}
			pg->AppendIn(catPisk, new wxStringProperty("Medaile (Skóre)", "pisk_medals", medalsStr))->Enable(false);

			// Hardcoded AI weight tables extracted from executable addresses 0x53AE68 and 0x53AE80
			wxPGProperty* catAi = pg->AppendIn(catPisk, new wxPropertyCategory("Logika AI (Hardcoded v EXE)", "pisk_cat_ai"));

			wxPGProperty* pDef = pg->AppendIn(catAi, new wxPropertyCategory("Defenzivní váhy (Obrana)"));
			pg->AppendIn(pDef, new wxIntProperty("Blok: 1 Kámen", "pisk_def_1", 2))->Enable(false);
			pg->AppendIn(pDef, new wxIntProperty("Blok: 2 Kameny", "pisk_def_2", 30))->Enable(false);
			pg->AppendIn(pDef, new wxIntProperty("Blok: 3 Kameny", "pisk_def_3", 100))->Enable(false);
			pg->AppendIn(pDef, new wxIntProperty("Blok: 4 Kameny", "pisk_def_4", 500))->Enable(false);
			pg->AppendIn(pDef, new wxIntProperty("Blok: 5 Kamenů", "pisk_def_5", 10000))->Enable(false);
			pg->Collapse(pDef);

			wxPGProperty* pOff = pg->AppendIn(catAi, new wxPropertyCategory("Ofenzivní váhy (Útok)"));
			pg->AppendIn(pOff, new wxIntProperty("Stavba: 1 Kámen", "pisk_off_1", 1))->Enable(false);
			pg->AppendIn(pOff, new wxIntProperty("Stavba: 2 Kameny", "pisk_off_2", 20))->Enable(false);
			pg->AppendIn(pOff, new wxIntProperty("Stavba: 3 Kameny", "pisk_off_3", 90))->Enable(false);
			pg->AppendIn(pOff, new wxIntProperty("Stavba: 4 Kameny", "pisk_off_4", 400))->Enable(false);
			pg->AppendIn(pOff, new wxIntProperty("Stavba: 5 Kamenů", "pisk_off_5", 8000))->Enable(false);
			pg->Collapse(pOff);

			pg->SetPropertyHelpString(catAi, "Tabulky získány z paměťových adres 0x53ae68 a 0x53ae80 ve spustitelném souboru. AI hraje hyper-defenzivně (Obranné skóre > Útočné skóre).");

			if (!pcfg.extraParams.empty()) {
				wxPGProperty* catExt = pg->AppendIn(catPisk, new wxPropertyCategory("Ostatní INI parametry"));
				for (const auto& [k, v] : pcfg.extraParams) {
					pg->AppendIn(catExt, new wxStringProperty(k, "pisk_ext_" + k, v))->Enable(false);
				}
				pg->Collapse(catExt);
			}
		}

		// =========================================================================
		// ---> CHECKERS PROPERTY GRID <---
		// =========================================================================
		else if (m_canvas->GetCheckersConfig().isCheckers) {
			const auto& ccfg = m_canvas->GetCheckersConfig();
			wxPGProperty* catCheckers = pg->AppendIn(catMaze, new wxPropertyCategory("Modul Dáma", "checkers_cat_main"));

			wxString variantName = (ccfg.name == "dama2" || ccfg.isSmallGame) ? "Malá Dáma - Zjednodušená (dama2)" : "Klasická Dáma (dama)";
			wxPGProperty* pVar = pg->AppendIn(catCheckers, new wxStringProperty("Varianta Hry", "checkers_variant_info", variantName));
			pg->SetPropertyReadOnly(pVar, true);

			pg->AppendIn(catCheckers, new wxBoolProperty("Lze získat medaile", "checkers_getmedals", ccfg.getMedals))->Enable(false);

			if (ccfg.getMedals) {
				wxString medalsStr = "Nenastaveno";
				if (ccfg.medalsAfter.size() >= 3) {
					medalsStr = wxString::Format("%d (Bronz), %d (Stříbro), %d (Zlato)", ccfg.medalsAfter[0], ccfg.medalsAfter[1], ccfg.medalsAfter[2]);
				}
				pg->AppendIn(catCheckers, new wxStringProperty("Medaile (Počty výher)", "checkers_medals", medalsStr))->Enable(false);
			}

			if (!ccfg.extraParams.empty()) {
				wxPGProperty* catExt = pg->AppendIn(catCheckers, new wxPropertyCategory("Ostatní INI parametry"));
				for (const auto& [k, v] : ccfg.extraParams) {
					pg->AppendIn(catExt, new wxStringProperty(k, "checkers_ext_" + k, v))->Enable(false);
				}
				pg->Collapse(catExt);
			}
		}

		// =========================================================================
		// ---> ZEMĚPIS PROPERTY GRID <---
		// =========================================================================
		else if (m_canvas->GetZemepisConfig().isZemepis) {
			const auto& zcfg = m_canvas->GetZemepisConfig();
			wxPGProperty* catZemepis = pg->AppendIn(catMaze, new wxPropertyCategory("Modul Zeměpis", "zemepis_cat_main"));

			wxPGProperty* pGfx = pg->AppendIn(catZemepis, new wxStringProperty("Hlavní GFX (gfxfile)", "zemepis_gfx", zcfg.gfxFile));
			pg->SetPropertyReadOnly(pGfx, true);
			pg->SetPropertyTextColour(pGfx, wxColour(100, 200, 255));

			wxString medalsStr = "Nenastaveno";
			if (zcfg.medals.size() >= 3) {
				medalsStr = wxString::Format("%d (Bronz), %d (Stříbro), %d (Zlato)", zcfg.medals[0], zcfg.medals[1], zcfg.medals[2]);
			}
			pg->AppendIn(catZemepis, new wxStringProperty("Medaile (Chyby)", "zemepis_medals", medalsStr))->Enable(false);

			if (!zcfg.geoPartNames.empty()) {
				wxPGChoices geoChoices;
				for (const auto& g : zcfg.geoPartNames) geoChoices.Add(g);

				int currentIndex = geoChoices.Index(m_canvas->GetZemepisSelectedGeoPart());
				if (currentIndex == wxNOT_FOUND) currentIndex = 0;

				pg->AppendIn(catZemepis, new wxEnumProperty("Aktivní Mapa", "zemepis_sel_geo", geoChoices, currentIndex));
			}

			std::string activeGeo = m_canvas->GetZemepisSelectedGeoPart();
			if (zcfg.geoPartsData.count(activeGeo)) {
				const auto& activeData = zcfg.geoPartsData.at(activeGeo);
				wxPGProperty* catGeoData = pg->AppendIn(catZemepis, new wxPropertyCategory(wxString::Format("Data mapy: %s", activeGeo)));

				pg->AppendIn(catGeoData, new wxIntProperty("Cílový GFX Frame", "zem_gfxfrejm", activeData.gfxFrame))->Enable(false);
				pg->AppendIn(catGeoData, new wxIntProperty("Počet bodů (num)", "zem_num", activeData.numPoints))->Enable(false);

				if (!activeData.dataPoints.empty()) {
					wxPGProperty* pPoints = pg->AppendIn(catGeoData, new wxPropertyCategory("Souřadnice bodů (dataX)"));
					for (const auto& [id, arr] : activeData.dataPoints) {
						wxString arrStr = "";
						for (size_t i = 0; i < arr.size(); ++i) {
							arrStr += std::to_string(arr[i]);
							if (i < arr.size() - 1) arrStr += ", ";
						}
						wxPGProperty* pPt = pg->AppendIn(pPoints, new wxStringProperty(wxString::Format("Data %d", id), wxString::Format("zem_pt_%d", id), arrStr));
						pg->SetPropertyReadOnly(pPt, true);
					}
					pg->Collapse(pPoints);
				}
			}

			if (!zcfg.extraParams.empty()) {
				wxPGProperty* catExt = pg->AppendIn(catZemepis, new wxPropertyCategory("Ostatní INI parametry"));
				for (const auto& [k, v] : zcfg.extraParams) {
					wxPGProperty* pExt = pg->AppendIn(catExt, new wxStringProperty(k, "zemepis_ext_" + k, v));
					pg->SetPropertyReadOnly(pExt, true);
				}
				pg->Collapse(catExt);
			}
		}
		// =========================================================================
		// ---> XQUEST PROPERTY GRID <---
		// =========================================================================
		else if (m_canvas->GetXQuestConfig().isXQuest) {
			const auto& xcfg = m_canvas->GetXQuestConfig();
			wxPGProperty* catXQ = pg->AppendIn(catMaze, new wxPropertyCategory("Modul xQuest", "xquest_cat_main"));

			wxString medalsStr = "Nenastaveno";
			if (xcfg.medals.size() >= 3) {
				medalsStr = wxString::Format("%d (Bronz), %d (Stříbro), %d (Zlato)", xcfg.medals[0], xcfg.medals[1], xcfg.medals[2]);
			}
			pg->AppendIn(catXQ, new wxStringProperty("Medaile (Skóre)", "xq_medals", medalsStr))->Enable(false);
			pg->AppendIn(catXQ, new wxStringProperty("Zdrojový Level INI", "xq_levelini", xcfg.levelIniPath))->Enable(false);

			pg->AppendIn(catXQ, new wxIntProperty("Počet Levelů", "xq_numlevels", xcfg.numLevels))->Enable(false);
			pg->AppendIn(catXQ, new wxIntProperty("Startovní Životy", "xq_lives", xcfg.startLives))->Enable(false);
			pg->AppendIn(catXQ, new wxIntProperty("Startovní Bomby", "xq_smarts", xcfg.startSmarts))->Enable(false);

			if (!xcfg.levels.empty()) {
				wxPGChoices lvlChoices;
				for (const auto& [id, lvl] : xcfg.levels) lvlChoices.Add(wxString::Format("Level %d", id), id);

				int currLvl = m_canvas->GetXQuestSelectedLevel();
				pg->AppendIn(catXQ, new wxEnumProperty("Aktivní Level", "xq_sel_level", lvlChoices, currLvl));

				if (xcfg.levels.count(currLvl)) {
					const auto& activeLvl = xcfg.levels.at(currLvl);
					wxPGProperty* catLvlData = pg->AppendIn(catXQ, new wxPropertyCategory(wxString::Format("Data Levelu %d", currLvl)));

					pg->AppendIn(catLvlData, new wxIntProperty("Počet unikátních nepřátel", "xq_lvl_num_en", activeLvl.numEnemies))->Enable(false);
					pg->AppendIn(catLvlData, new wxIntProperty("Drahokamy", "xq_lvl_gems", activeLvl.gems))->Enable(false);
					pg->AppendIn(catLvlData, new wxIntProperty("Miny", "xq_lvl_mines", activeLvl.mines))->Enable(false);
					pg->AppendIn(catLvlData, new wxIntProperty("Čas", "xq_lvl_time", activeLvl.time))->Enable(false);

					wxString enStr = "";
					for (size_t i = 0; i < activeLvl.enemies.size(); ++i) {
						enStr += std::to_string(activeLvl.enemies[i]);
						if (i < activeLvl.enemies.size() - 1) enStr += ", ";
					}
					pg->AppendIn(catLvlData, new wxStringProperty("ID Nepřátel", "xq_lvl_enemies", enStr))->Enable(false);
				}
			}

			if (!xcfg.gdhFiles.empty()) {
				wxPGProperty* catGfx = pg->AppendIn(catXQ, new wxPropertyCategory("Grafické soubory"));
				for (size_t i = 0; i < xcfg.gdhFiles.size(); ++i) {
					pg->AppendIn(catGfx, new wxStringProperty(wxString::Format("Soubor %d", (int)i), wxString::Format("xq_gfx_%d", (int)i), xcfg.gdhFiles[i]))->Enable(false);
				}
				pg->Collapse(catGfx);
			}

			if (!xcfg.generalParams.empty()) {
				wxPGProperty* catExt = pg->AppendIn(catXQ, new wxPropertyCategory("Další INI parametry"));
				for (const auto& [k, v] : xcfg.generalParams) {
					wxPGProperty* pExt = pg->AppendIn(catExt, new wxStringProperty(k, "xq_ext_" + k, v));
					pg->SetPropertyReadOnly(pExt, true);
				}
				pg->Collapse(catExt);
			}
			}
			// =========================================================================
			// ---> ATOMICA PROPERTY GRID <---
			// =========================================================================
		else if (m_canvas->GetAtomicaConfig().isAtomica) {
				const auto& acfg = m_canvas->GetAtomicaConfig();
				wxPGProperty* catAtomica = pg->AppendIn(catMaze, new wxPropertyCategory("Modul Atomica", "atomica_cat_main"));

				wxString medalsStr = "Nenastaveno";
				if (acfg.medals.size() >= 3) {
					medalsStr = wxString::Format("%d (Bronz), %d (Stříbro), %d (Zlato)", acfg.medals[0], acfg.medals[1], acfg.medals[2]);
				}
				pg->AppendIn(catAtomica, new wxStringProperty("Medaile (Skóre)", "atomica_medals", medalsStr))->Enable(false);

				if (!acfg.extraParams.empty()) {
					wxPGProperty* catExt = pg->AppendIn(catAtomica, new wxPropertyCategory("Ostatní INI parametry"));
					for (const auto& [k, v] : acfg.extraParams) {
						wxPGProperty* pExt = pg->AppendIn(catExt, new wxStringProperty(k, "atomica_ext_" + k, v));
						pg->SetPropertyReadOnly(pExt, true);
					}
					pg->Collapse(catExt);
				}
				}
				// =========================================================================
				// ---> BOULDER PROPERTY GRID <---
				// =========================================================================
		else if (m_canvas->GetBoulderConfig().isBoulder) {
					const auto& bcfg = m_canvas->GetBoulderConfig();
					wxPGProperty* catBoulder = pg->AppendIn(catMaze, new wxPropertyCategory("Modul Bublanina (Boulder)", "boulder_cat_main"));

					pg->AppendIn(catBoulder, new wxStringProperty("Zdrojový Level INI", "bld_levelini", bcfg.levelIniPath))->Enable(false);
					pg->AppendIn(catBoulder, new wxIntProperty("Počet Levelů", "bld_numlevels", bcfg.numLevels))->Enable(false);

					if (!bcfg.levels.empty()) {
						wxPGChoices lvlChoices;
						for (const auto& [id, lvl] : bcfg.levels) lvlChoices.Add(wxString::Format("Level %d", id), id);

						int currLvl = m_canvas->GetBoulderSelectedLevel();
						pg->AppendIn(catBoulder, new wxEnumProperty("Aktivní Level", "bld_sel_level", lvlChoices, currLvl));

						if (bcfg.levels.count(currLvl)) {
							const auto& activeLvl = bcfg.levels.at(currLvl);
							wxPGProperty* catLvlData = pg->AppendIn(catBoulder, new wxPropertyCategory(wxString::Format("Data Levelu %d", currLvl)));

							pg->AppendIn(catLvlData, new wxIntProperty("Pozadí (GFX Frame)", "bld_lvl_bg", activeLvl.customBackGfx));
							pg->AppendIn(catLvlData, new wxIntProperty("Diamanty (Cíl)", "bld_lvl_diamonds", activeLvl.numDiamonds))->Enable(false);
							pg->AppendIn(catLvlData, new wxIntProperty("Čas (ms)", "bld_lvl_time", activeLvl.time))->Enable(false);

							wxString heroStr = "Nenastaveno";
							if (activeLvl.heroPos.size() >= 2) {
								heroStr = wxString::Format("X: %d, Y: %d", activeLvl.heroPos[0], activeLvl.heroPos[1]);
							}
							pg->AppendIn(catLvlData, new wxStringProperty("Start hrdiny", "bld_lvl_hero", heroStr))->Enable(false);

							wxPGProperty* catLines = pg->AppendIn(catLvlData, new wxPropertyCategory("Surová mapa (LineXX)"));
							for (int i = 0; i < 24; i++) {
								if (activeLvl.lines.count(i)) {
									wxString lineStr = "";
									const auto& l = activeLvl.lines.at(i);
									for (size_t x = 0; x < l.size(); x++) {
										lineStr += std::to_string(l[x]);
										if (x < l.size() - 1) lineStr += ",";
									}
									pg->AppendIn(catLines, new wxStringProperty(wxString::Format("Line %02d", i), wxString::Format("bld_line_%d", i), lineStr))->Enable(false);
								}
							}
							pg->Collapse(catLines);
						}
					}

					if (!bcfg.extraParams.empty()) {
						wxPGProperty* catExt = pg->AppendIn(catBoulder, new wxPropertyCategory("Další INI parametry"));
						for (const auto& [k, v] : bcfg.extraParams) {
							wxPGProperty* pExt = pg->AppendIn(catExt, new wxStringProperty(k, "bld_ext_" + k, v));
							pg->SetPropertyReadOnly(pExt, true);
						}
						pg->Collapse(catExt);
					}
					}
					// =========================================================================
					// ---> TAPPER PROPERTY GRID <---
					// =========================================================================
		else if (m_canvas->GetTapperConfig().isTapper) {
						const auto& tcfg = m_canvas->GetTapperConfig();
						wxPGProperty* catTapper = pg->AppendIn(catMaze, new wxPropertyCategory("Modul Hladíci (Tapper)", "tapper_cat_main"));

						wxString medalsStr = "Nenastaveno";
						if (tcfg.medals.size() >= 3) {
							medalsStr = wxString::Format("%d (Bronz), %d (Stříbro), %d (Zlato)", tcfg.medals[0], tcfg.medals[1], tcfg.medals[2]);
						}
						pg->AppendIn(catTapper, new wxStringProperty("Medaile (Skóre)", "tap_medals", medalsStr))->Enable(false);
						pg->AppendIn(catTapper, new wxStringProperty("Zdrojový Level INI", "tap_levelini", tcfg.levelIniPath))->Enable(false);
						pg->AppendIn(catTapper, new wxIntProperty("Počet Levelů", "tap_numlevels", tcfg.numLevels))->Enable(false);

						if (!tcfg.levels.empty()) {
							wxPGChoices lvlChoices;
							for (const auto& [id, lvl] : tcfg.levels) lvlChoices.Add(wxString::Format("Level %d", id), id);

							int currLvl = m_canvas->GetTapperSelectedLevel();
							pg->AppendIn(catTapper, new wxEnumProperty("Aktivní Level", "tap_sel_level", lvlChoices, currLvl));

							if (tcfg.levels.count(currLvl)) {
								const auto& activeLvl = tcfg.levels.at(currLvl);
								wxPGProperty* catLvlData = pg->AppendIn(catTapper, new wxPropertyCategory(wxString::Format("Data Levelu %d", currLvl)));

								pg->AppendIn(catLvlData, new wxStringProperty("Soubor pozadí", "tap_lvl_bg", activeLvl.backGfx))->Enable(false);

								auto arrToStr = [](const std::vector<int>& arr) {
									wxString s = "";
									for (size_t i = 0; i < arr.size(); ++i) {
										s += std::to_string(arr[i]);
										if (i < arr.size() - 1) s += ", ";
									}
									return s;
									};

								pg->AppendIn(catLvlData, new wxStringProperty("Stoly (tl_tables)", "tap_lvl_tbl", arrToStr(activeLvl.tables)))->Enable(false);
								pg->AppendIn(catLvlData, new wxIntProperty("Počet typů NPC", "tap_lvl_npcnum", activeLvl.npcsTypesNum))->Enable(false);
								pg->AppendIn(catLvlData, new wxStringProperty("Typy NPC", "tap_lvl_npctyp", arrToStr(activeLvl.npcsTypes)))->Enable(false);
								pg->AppendIn(catLvlData, new wxStringProperty("Max NPC", "tap_lvl_npcmax", arrToStr(activeLvl.npcsMax)))->Enable(false);
								pg->AppendIn(catLvlData, new wxStringProperty("Čekání", "tap_lvl_npcwait", arrToStr(activeLvl.npcsWait)))->Enable(false);
								pg->AppendIn(catLvlData, new wxStringProperty("Čekání RND", "tap_lvl_npcwaitrnd", arrToStr(activeLvl.npcsWaitRnd)))->Enable(false);
							}
						}

						if (!tcfg.npcs.empty()) {
							wxPGProperty* catNpcs = pg->AppendIn(catTapper, new wxPropertyCategory("Definice NPC"));
							for (const auto& [id, npc] : tcfg.npcs) {
								wxPGProperty* pNpc = pg->AppendIn(catNpcs, new wxStringProperty(wxString::Format("NPC %d", id), wxString::Format("tap_npc_%d", id), npc.gfxFile));
								pg->SetPropertyReadOnly(pNpc, true);
							}
							pg->Collapse(catNpcs);
						}
						}
						// =========================================================================
						// ---> PUZZLE 3D PROPERTY GRID <---
						// =========================================================================
		else if (m_canvas->GetPuzzle3dConfig().isPuzzle3d) {
							const auto& pcfg = m_canvas->GetPuzzle3dConfig();
							wxPGProperty* catP3D = pg->AppendIn(catMaze, new wxPropertyCategory("Modul 3D Puzzle", "p3d_cat_main"));

							if (!pcfg.screenOrder.empty()) {
								wxPGChoices scrChoices;
								int scrIdx = 0;
								for (const auto& scrId : pcfg.screenOrder) {
									scrChoices.Add(wxString(scrId), scrIdx++);
								}

								wxString currScr = m_canvas->GetPuzzle3dSelectedScreen();
								pg->AppendIn(catP3D, new wxEnumProperty("Aktivní Hádanka", "p3d_sel_scr", scrChoices))->SetValue(currScr);

								if (pcfg.screens.count(currScr.ToStdString())) {
									const auto& activeScr = pcfg.screens.at(currScr.ToStdString());
									wxPGProperty* catScrData = pg->AppendIn(catP3D, new wxPropertyCategory("Data Hádanky"));

									pg->AppendIn(catScrData, new wxStringProperty("Grafický soubor", "p3d_gfx", activeScr.gfxFile))->Enable(false);
									pg->AppendIn(catScrData, new wxStringProperty("Animace (Výhra)", "p3d_video", activeScr.video))->Enable(false);

									wxPGChoices camChoices;
									camChoices.Add("Přední (0°)", 0);
									camChoices.Add("Pravý bok (90°)", 1);
									camChoices.Add("Zadní (180°)", 2);
									camChoices.Add("Levý bok (270°)", 3);
									pg->AppendIn(catScrData, new wxEnumProperty("Úhel pohledu (Kamera)", "p3d_view_rot", camChoices, m_canvas->GetPuzzle3dViewRotation()));

									wxString seqStr = "";
									for (size_t i = 0; i < activeScr.sequence.size(); ++i) {
										seqStr += std::to_string(activeScr.sequence[i]);
										if (i < activeScr.sequence.size() - 1) seqStr += ", ";
									}
									pg->AppendIn(catScrData, new wxStringProperty("Výchozí Sekvence", "p3d_seq", seqStr))->Enable(false);
								}
							}
							}
							// =========================================================================
							// ---> PUZZLE 2 PROPERTY GRID <---
							// =========================================================================
		else if (m_canvas->GetPuzzle2Config().isPuzzle2) {
								const auto& p2cfg = m_canvas->GetPuzzle2Config();
								wxPGProperty* catP2 = pg->AppendIn(catMaze, new wxPropertyCategory("Modul Puzzle 2", "p2_cat_main"));

								if (!p2cfg.screenOrder.empty()) {
									wxPGChoices scrChoices;
									int scrIdx = 0;
									for (const auto& scrId : p2cfg.screenOrder) {
										scrChoices.Add(wxString(scrId), scrIdx++);
									}

									wxString currScr = m_canvas->GetPuzzle2SelectedScreen();
									pg->AppendIn(catP2, new wxEnumProperty("Aktivní Skládačka", "p2_sel_scr", scrChoices))->SetValue(currScr);

									if (p2cfg.screens.count(currScr.ToStdString())) {
										const auto& activeScr = p2cfg.screens.at(currScr.ToStdString());
										wxPGProperty* catScrData = pg->AppendIn(catP2, new wxPropertyCategory("Data Skládačky"));

										pg->AppendIn(catScrData, new wxStringProperty("Cesta k pod-levelu", "p2_screen", activeScr.screenPath))->Enable(false);
										pg->AppendIn(catScrData, new wxIntProperty("První GFX ID", "p2_gfxfirst", activeScr.gfxFirst))->Enable(false);
										pg->AppendIn(catScrData, new wxIntProperty("Počet GFX", "p2_gfxnum", activeScr.gfxNum))->Enable(false);
										pg->AppendIn(catScrData, new wxStringProperty("Animace (Výhra)", "p2_video", activeScr.video))->Enable(false);

										pg->AppendIn(catP2, new wxBoolProperty("Zobrazit souřadnice (Debug)", "p2_show_debug", m_canvas->GetPuzzle2ShowDebug()))->SetAttribute(wxPG_BOOL_USE_CHECKBOX, true);

										int pieceCount = m_canvas->GetPuzzle2PieceCount();
										if (pieceCount > 0) {
											wxPGProperty* catPieces = pg->AppendIn(catP2, new wxPropertyCategory(wxString::Format("Seznam dílků (%d)", pieceCount), "p2_cat_pieces"));
											for (int i = 0; i < pieceCount; ++i) {
												pg->AppendIn(catPieces, new wxBoolProperty(wxString::Format("Dílek %d", i), wxString::Format("p2_piece_%d", i), m_canvas->GetPuzzle2PieceVisible(i)))->SetAttribute(wxPG_BOOL_USE_CHECKBOX, true);
											}
											pg->Collapse(catPieces);
										}
									}
								}
								}
								// =========================================================================
								// ---> MAIN MENU PROPERTY GRID <---
								// =========================================================================
		else if (m_canvas->GetMainMenuConfig().isMainMenu) {
									const auto& mcfg = m_canvas->GetMainMenuConfig();
									wxPGProperty* catMenu = pg->AppendIn(catMaze, new wxPropertyCategory("Modul Main Menu", "mainmenu_cat_main"));

									if (!mcfg.icons.empty()) {
										wxPGProperty* catIcons = pg->AppendIn(catMenu, new wxPropertyCategory(wxString::Format("Ikony na obrazovce (%d)", (int)mcfg.icons.size())));
										for (const auto& [id, icon] : mcfg.icons) {
											wxPGProperty* pIcon = pg->AppendIn(catIcons, new wxStringProperty(wxString::Format("Ikona %d (Oblast: %s)", id, icon.area), wxString::Format("menu_icon_%d", id), "<Detaily>"));
											pg->AppendIn(pIcon, new wxIntProperty("Snímek GFX (icons.gfx)", wxString::Format("mi_%d_gfx", id), icon.gfxFrame))->Enable(false);
											pg->AppendIn(pIcon, new wxIntProperty("Akce (Typ Hry)", wxString::Format("mi_%d_typ", id), icon.type))->Enable(false);
											pg->AppendIn(pIcon, new wxStringProperty("Cílová Oblast", wxString::Format("mi_%d_area", id), icon.area))->Enable(false);
											pg->AppendIn(pIcon, new wxIntProperty("Text ID (.txf)", wxString::Format("mi_%d_txt", id), icon.textId))->Enable(false);
											pg->AppendIn(pIcon, new wxStringProperty("Pozice na mřížce", wxString::Format("mi_%d_pos", id), wxString::Format("X: %d00, Y: %d00", icon.xPos, icon.yPos)))->Enable(false);
											pg->Collapse(pIcon);
										}
									}

									if (!mcfg.extraParams.empty()) {
										wxPGProperty* catExt = pg->AppendIn(catMenu, new wxPropertyCategory("Ostatní INI parametry"));
										for (const auto& [k, v] : mcfg.extraParams) {
											pg->AppendIn(catExt, new wxStringProperty(k, "menu_ext_" + k, v))->Enable(false);
										}
										pg->Collapse(catExt);
									}
									}
									// =========================================================================
									// ---> MAIN MENU 2 PROPERTY GRID <---
									// =========================================================================
		else if (m_canvas->GetMainMenu2Config().isMainMenu2) {
										const auto& m2cfg = m_canvas->GetMainMenu2Config();
										wxPGProperty* catMenu = pg->AppendIn(catMaze, new wxPropertyCategory("Modul Main Menu 2 (Místnosti)", "mainmenu2_cat_main"));

										int currentScr = m_canvas->GetMainMenu2SelectedScreen();

										wxPGChoices scrChoices;
										scrChoices.Add("0 - Hlavní Hub (Výběr místnosti)", 0);
										scrChoices.Add("1 - Kniha (kn)", 1);
										scrChoices.Add("2 - Kuchyň (ku)", 2);
										scrChoices.Add("3 - Laboratoř (la)", 3);
										scrChoices.Add("4 - Skříň (sk)", 4);
										pg->AppendIn(catMenu, new wxEnumProperty("Aktivní Obrazovka", "m2_sel_screen", scrChoices, currentScr));

										for (const auto& [grpKey, grp] : m2cfg.groups) {
											if (grp.icons.empty()) continue;

											if (currentScr == 1 && grpKey != "kn") continue;
											if (currentScr == 2 && grpKey != "ku") continue;
											if (currentScr == 3 && grpKey != "la") continue;
											if (currentScr == 4 && grpKey != "sk") continue;

											wxPGProperty* catGrp = pg->AppendIn(catMenu, new wxPropertyCategory(wxString::Format("%s (%d ikon)", grp.displayName.c_str(), (int)grp.icons.size())));

											for (const auto& [id, icon] : grp.icons) {
												wxString gKey = wxString(grpKey);
												wxString aKey = wxString(icon.area);

												wxPGProperty* pIcon = pg->AppendIn(catGrp, new wxStringProperty(wxString::Format("Ikona %d (Oblast: %s)", id, aKey.c_str()), wxString::Format("m2_%s_%d", gKey.c_str(), id), "<Detaily>"));
												pg->AppendIn(pIcon, new wxIntProperty("Snímek GFX (icons.gfx)", wxString::Format("m2_%s_%d_gfx", gKey.c_str(), id), icon.gfxFrame))->Enable(false);
												pg->AppendIn(pIcon, new wxIntProperty("Akce (Typ Hry)", wxString::Format("m2_%s_%d_typ", gKey.c_str(), id), icon.type))->Enable(false);
												pg->AppendIn(pIcon, new wxStringProperty("Cílová Oblast", wxString::Format("m2_%s_%d_area", gKey.c_str(), id), aKey))->Enable(false);
												pg->AppendIn(pIcon, new wxIntProperty("Název ID (.txf)", wxString::Format("m2_%s_%d_tit", gKey.c_str(), id), icon.titleId))->Enable(false);
												pg->AppendIn(pIcon, new wxIntProperty("Text ID (.txf)", wxString::Format("m2_%s_%d_txt", gKey.c_str(), id), icon.textId))->Enable(false);
												pg->Collapse(pIcon);
											}
										}

										if (!m2cfg.extraParams.empty()) {
											wxPGProperty* catExt = pg->AppendIn(catMenu, new wxPropertyCategory("Ostatní INI parametry"));
											for (const auto& [k, v] : m2cfg.extraParams) {
												pg->AppendIn(catExt, new wxStringProperty(k, "menu2_ext_" + k, v))->Enable(false);
											}
											pg->Collapse(catExt);
										}
										}
										// =========================================================================
										// ---> GRATULACE PROPERTY GRID <---
										// =========================================================================
		else if (m_canvas->GetGratulaceConfig().isGratulace) {
											const auto& gcfg = m_canvas->GetGratulaceConfig();
											wxPGProperty* catGrat = pg->AppendIn(catMaze, new wxPropertyCategory("Modul Gratulace (Síň Slávy)", "grat_cat_main"));

											if (!gcfg.cols.empty()) {
												wxPGProperty* catCols = pg->AppendIn(catGrat, new wxPropertyCategory(wxString::Format("Oceněné oblasti (%d)", (int)gcfg.cols.size())));
												for (const auto& [id, col] : gcfg.cols) {
													wxString areaStr = wxString(col.area.c_str());
													wxPGProperty* pCol = pg->AppendIn(catCols, new wxStringProperty(wxString::Format("Sloupec %d (Oblast: %s)", id, areaStr.c_str()), wxString::Format("grat_col_%d", id), "<Detaily>"));
													pg->AppendIn(pCol, new wxIntProperty("Snímek GFX (icons.gfx)", wxString::Format("grat_col_%d_gfx", id), col.gfxFrame))->Enable(false);
													pg->AppendIn(pCol, new wxIntProperty("Typ Hodnocení (typ)", wxString::Format("grat_col_%d_typ", id), col.typ))->Enable(false);
													pg->AppendIn(pCol, new wxStringProperty("Cílová Oblast (area)", wxString::Format("grat_col_%d_area", id), areaStr))->Enable(false);
													pg->Collapse(pCol);
												}
											}

											if (!gcfg.extraParams.empty()) {
												wxPGProperty* catExt = pg->AppendIn(catGrat, new wxPropertyCategory("Ostatní INI parametry"));
												for (const auto& [k, v] : gcfg.extraParams) {
													pg->AppendIn(catExt, new wxStringProperty(k, "grat_ext_" + k, v))->Enable(false);
												}
												pg->Collapse(catExt);
											}
											}
											// =========================================================================
											// ---> KŘÍŽOVKA PROPERTY GRID <---
											// =========================================================================
		else if (m_canvas->GetKrizovkaConfig().isKrizovka) {
												const auto& kcfg = m_canvas->GetKrizovkaConfig();
												wxPGProperty* catKriz = pg->AppendIn(catMaze, new wxPropertyCategory("Modul Křížovka", "kriz_cat_main"));

												wxString medalsStr = "Nenastaveno";
												if (kcfg.medalsAfter.size() >= 3) {
													medalsStr = wxString::Format("%d (Bronz), %d (Stříbro), %d (Zlato)", kcfg.medalsAfter[0], kcfg.medalsAfter[1], kcfg.medalsAfter[2]);
												}
												pg->AppendIn(catKriz, new wxStringProperty("Medaile (Chyby)", "kriz_medals", medalsStr))->Enable(false);

												if (!kcfg.levelNames.empty()) {
													wxPGChoices lvlChoices;
													for (size_t i = 0; i < kcfg.levelNames.size(); ++i) {
														lvlChoices.Add(kcfg.levelNames[i], (int)i);
													}

													wxString currLvl = m_canvas->GetKrizovkaSelectedLevel();
													pg->AppendIn(catKriz, new wxEnumProperty("Aktivní Křížovka", "kriz_sel_lvl", lvlChoices))->SetValue(currLvl);

													if (kcfg.levels.count(currLvl.ToStdString())) {
														const auto& lvl = kcfg.levels.at(currLvl.ToStdString());

														wxPGProperty* pGfx = pg->AppendIn(catKriz, new wxStringProperty("Zdroj Ikon", "kriz_gfx", lvl.iconGfx));
														pg->SetPropertyReadOnly(pGfx, true);
														pg->SetPropertyTextColour(pGfx, wxColour(100, 200, 255));

														wxPGProperty* catWords = pg->AppendIn(catKriz, new wxPropertyCategory(wxString::Format("Slova křížovky (%d)", (int)lvl.texts.size())));

														size_t count = lvl.texts.size();
														for (size_t i = 0; i < count; ++i) {
															int textId = i < lvl.texts.size() ? lvl.texts[i] : -1;
															int iconIdx = i < lvl.icons.size() ? lvl.icons[i] : -1;
															int placeVal = i < lvl.places.size() ? lvl.places[i] : -1;

															wxPGProperty* pWord = pg->AppendIn(catWords, new wxStringProperty(wxString::Format("Slovo %d", (int)i), wxString::Format("kriz_w_%d", (int)i), "<Detaily>"));
															pg->AppendIn(pWord, new wxIntProperty("Text ID (.txf)", wxString::Format("kriz_w_%d_t", (int)i), textId))->Enable(false);
															pg->AppendIn(pWord, new wxIntProperty("Ikona (Frame)", wxString::Format("kriz_w_%d_i", (int)i), iconIdx))->Enable(false);
															pg->AppendIn(pWord, new wxIntProperty("Pozice průsečíku", wxString::Format("kriz_w_%d_p", (int)i), placeVal))->Enable(false);
															pg->Collapse(pWord);
														}
													}
												}

												if (!kcfg.extraParams.empty()) {
													wxPGProperty* catExt = pg->AppendIn(catKriz, new wxPropertyCategory("Ostatní INI parametry"));
													for (const auto& [k, v] : kcfg.extraParams) {
														pg->AppendIn(catExt, new wxStringProperty(k, "kriz_ext_" + k, v))->Enable(false);
													}
													pg->Collapse(catExt);
												}
												}
												m_isUpdatingPG = false;
	}

	// =========================================================================
	// ---> WHITE TEST BACKGROUND <---
	// =========================================================================
	wxPGProperty* catRomTest = pg->AppendIn(catRomBase, new wxPropertyCategory(_("Testovací zobrazení"), "Cat_ROM_Test"));
	wxPGProperty* pBgW = pg->AppendIn(catRomTest, new wxBoolProperty("Bílé testovací pozadí", "rom_bg_white", m_canvas->IsWhiteBackground()));
	if (pBgW) pg->SetPropertyAttribute(pBgW, wxPG_BOOL_USE_CHECKBOX, true);

	// Standard room layers (SPR, CBX, PTH, ANS, FLT, LAY)
	if (m_canvas->GetLayerVisibility(2)) {
		int sprCount = m_canvas->GetSpriteCount();
		if (sprCount > 0) {
			wxPGProperty* catSprMain = pg->Append(new wxPropertyCategory(_("2D Grafika (.spr)"), "Cat_SPR_Main"));
			for (int i = 0; i < sprCount; ++i) {
				CpalSceneSprite* spr = m_canvas->GetSceneSprite(i);
				wxString catName = wxString::Format("Sprite #%d (ID: %d) - %s", spr->id, spr->sprId, spr->label.c_str());
				wxPGProperty* catSprItem = pg->AppendIn(catSprMain, new wxPropertyCategory(catName, wxString::Format("rom_spr_cat_%d", spr->id)));

				pg->AppendIn(catSprItem, new wxIntProperty("ID Spritu", wxString::Format("rom_spr_%d_trueid", spr->id), spr->sprId))->ChangeFlag(wxPG_PROP_READONLY, true);
				pg->AppendIn(catSprItem, new wxStringProperty("GFX Soubor", wxString::Format("rom_spr_%d_gfx", spr->id), spr->gfxName))->ChangeFlag(wxPG_PROP_READONLY, true);
				pg->AppendIn(catSprItem, new wxIntProperty("Snímek (Frame)", wxString::Format("rom_spr_%d_fr", spr->id), spr->frameIndex))->ChangeFlag(wxPG_PROP_READONLY, true);
				pg->AppendIn(catSprItem, new wxIntProperty("X pozice", wxString::Format("rom_spr_%d_x", spr->id), spr->pos.x))->ChangeFlag(wxPG_PROP_READONLY, true);
				pg->AppendIn(catSprItem, new wxIntProperty("Y pozice", wxString::Format("rom_spr_%d_y", spr->id), spr->pos.y))->ChangeFlag(wxPG_PROP_READONLY, true);
				pg->AppendIn(catSprItem, new wxIntProperty("Z-Order (Hloubka)", wxString::Format("rom_spr_%d_z", spr->id), spr->z))->ChangeFlag(wxPG_PROP_READONLY, true);

				wxPGProperty* pVis = pg->AppendIn(catSprItem, new wxBoolProperty("Viditelnost", wxString::Format("rom_spr_%d_vis", spr->id), spr->isVisible));
				if (pVis) pg->SetPropertyAttribute(pVis, wxPG_BOOL_USE_CHECKBOX, true);
				pg->Collapse(catSprItem);
			}
		}
	}

	if (m_canvas->GetLayerVisibility(3)) {
		int cbxCount = m_canvas->GetPolygonCount();
		if (cbxCount > 0) {
			wxPGProperty* catCbxMain = pg->Append(new wxPropertyCategory(_("Kolize (.cbx)"), "Cat_CBX_Main"));
			for (int i = 0; i < cbxCount; ++i) {
				CbxPolygon* poly = m_canvas->GetPolygon(i);
				wxPGProperty* catCbxItem = pg->AppendIn(catCbxMain, new wxPropertyCategory(wxString::Format("Kolize #%d [ID: %d]", poly->id, poly->cbxId), wxString::Format("rom_cbx_cat_%d", poly->id)));

				pg->AppendIn(catCbxItem, new wxIntProperty("CBX ID", wxString::Format("rom_cbx_%d_trueid", poly->id), poly->cbxId))->ChangeFlag(wxPG_PROP_READONLY, true);
				pg->AppendIn(catCbxItem, new wxIntProperty("Flag", wxString::Format("rom_cbx_%d_flag", poly->id), poly->flag))->ChangeFlag(wxPG_PROP_READONLY, true);
				pg->AppendIn(catCbxItem, new wxIntProperty("Počet bodů", wxString::Format("rom_cbx_%d_pts", poly->id), (int)poly->points.size()))->ChangeFlag(wxPG_PROP_READONLY, true);

				wxPGProperty* pVis = pg->AppendIn(catCbxItem, new wxBoolProperty("Viditelnost", wxString::Format("rom_cbx_%d_vis", poly->id), poly->isVisible));
				if (pVis) pg->SetPropertyAttribute(pVis, wxPG_BOOL_USE_CHECKBOX, true);
				pg->Collapse(catCbxItem);
			}
		}
	}

	if (m_canvas->GetLayerVisibility(4)) {
		int pthCount = m_canvas->GetPathCount();
		if (pthCount > 0) {
			wxPGProperty* catPthMain = pg->Append(new wxPropertyCategory(_("Navigační cesty (.pth)"), "Cat_PTH_Main"));
			for (int i = 0; i < pthCount; ++i) {
				PthPath* path = m_canvas->GetPath(i);
				wxPGProperty* catPthItem = pg->AppendIn(catPthMain, new wxPropertyCategory(wxString::Format("Cesta [%d]", path->id), wxString::Format("rom_pth_cat_%d", path->id)));

				int totalNodes = 0;
				for (const auto& contour : path->contours) totalNodes += (int)contour.size();

				pg->AppendIn(catPthItem, new wxIntProperty("Počet kontur", wxString::Format("rom_pth_%d_cnt", path->id), (int)path->contours.size()))->ChangeFlag(wxPG_PROP_READONLY, true);
				pg->AppendIn(catPthItem, new wxIntProperty("Počet uzlů celkem", wxString::Format("rom_pth_%d_pts", path->id), totalNodes))->ChangeFlag(wxPG_PROP_READONLY, true);

				wxPGProperty* pVis = pg->AppendIn(catPthItem, new wxBoolProperty("Viditelnost", wxString::Format("rom_pth_%d_vis", path->id), path->isVisible));
				if (pVis) pg->SetPropertyAttribute(pVis, wxPG_BOOL_USE_CHECKBOX, true);
				pg->Collapse(catPthItem);
			}
		}
	}

	if (m_canvas->GetLayerVisibility(5)) {
		const AnsScene& currentAns = m_canvas->GetAnsScene();
		if (!currentAns.objects.empty()) {
			wxPGProperty* catAnsMain = pg->Append(new wxPropertyCategory(wxString::Format(_("Logika scény (.ans v%s)"), currentAns.version.c_str()), "Cat_ANS_Main"));

			for (size_t i = 0; i < currentAns.objects.size(); ++i) {
				const auto& obj = currentAns.objects[i];

				wxString charName = (obj.personId >= 0) ? PidGetCharacterName(obj.personId) : wxString(L"Vlastní (-1)");
				wxString catName = wxString::Format(L"Kanál [%d] (ID: %d — %s)", (int)i, obj.channelId, charName.c_str());
				wxPGProperty* catAnsItem = pg->AppendIn(catAnsMain, new wxPropertyCategory(catName, wxString::Format("rom_ans_cat_%d", (int)i)));

				pg->AppendIn(catAnsItem, new wxIntProperty("Kanál (Channel ID)", wxString::Format("rom_ans_%d_ch", (int)i), obj.channelId))->ChangeFlag(wxPG_PROP_READONLY, true);
				pg->AppendIn(catAnsItem, new wxIntProperty("X pozice", wxString::Format("rom_ans_%d_x", (int)i), obj.x))->ChangeFlag(wxPG_PROP_READONLY, true);
				pg->AppendIn(catAnsItem, new wxIntProperty("Y pozice", wxString::Format("rom_ans_%d_y", (int)i), obj.y))->ChangeFlag(wxPG_PROP_READONLY, true);

				pg->AppendIn(catAnsItem, new wxStringProperty("Postava (PID)", wxString::Format("rom_ans_%d_pname", (int)i), charName))->ChangeFlag(wxPG_PROP_READONLY, true);
				pg->AppendIn(catAnsItem, new wxIntProperty("ID Postavy", wxString::Format("rom_ans_%d_per", (int)i), obj.personId))->ChangeFlag(wxPG_PROP_READONLY, true);

				if (obj.personId >= 0 && m_pidMap.count(obj.personId)) {
					const PidEntry& pe = m_pidMap[obj.personId];
					wxString pidColStr = wxString::Format("RGB(%d, %d, %d) | Font ID: %d", pe.color.Red(), pe.color.Green(), pe.color.Blue(), pe.fontId);
					pg->AppendIn(catAnsItem, new wxStringProperty(L"Styl z persons.pid", wxString::Format("rom_ans_%d_pidcol", (int)i), pidColStr))->ChangeFlag(wxPG_PROP_READONLY, true);
				}

				wxPGProperty* pDef = pg->AppendIn(catAnsItem, new wxBoolProperty("Výchozí (IsDefault)", wxString::Format("rom_ans_%d_def", (int)i), obj.isDefault != 0));
				pg->SetPropertyAttribute(pDef, wxPG_BOOL_USE_CHECKBOX, true);
				pDef->ChangeFlag(wxPG_PROP_READONLY, true);

				wxPGProperty* pVis = pg->AppendIn(catAnsItem, new wxBoolProperty("Viditelnost", wxString::Format("rom_ans_%d_vis", (int)i), obj.isVisible != 0));
				if (pVis) pg->SetPropertyAttribute(pVis, wxPG_BOOL_USE_CHECKBOX, true);
				pg->Collapse(catAnsItem);
			}
		}
	}

	if (m_canvas->GetLayerVisibility(6)) {
		int fltCount = m_canvas->GetFilterCount();
		if (fltCount > 0) {
			wxPGProperty* catFltMain = pg->Append(new wxPropertyCategory(_("Barevné filtry (.flt)"), "Cat_FLT_Main"));
			for (int i = 0; i < fltCount; ++i) {
				FltPolygon* flt = m_canvas->GetFilter(i);
				wxPGProperty* catFltItem = pg->AppendIn(catFltMain, new wxPropertyCategory(wxString::Format("Filtr #%d [ID: %d]", flt->id, flt->filterId), wxString::Format("rom_flt_cat_%d", flt->id)));

				pg->AppendIn(catFltItem, new wxIntProperty("Filter ID", wxString::Format("rom_flt_%d_fid", flt->id), flt->filterId))->ChangeFlag(wxPG_PROP_READONLY, true);
				pg->AppendIn(catFltItem, new wxIntProperty("Typ", wxString::Format("rom_flt_%d_typ", flt->id), flt->type))->ChangeFlag(wxPG_PROP_READONLY, true);
				pg->AppendIn(catFltItem, new wxIntProperty("Blend Mode", wxString::Format("rom_flt_%d_blend", flt->id), flt->blendMode))->ChangeFlag(wxPG_PROP_READONLY, true);

				wxString rgbStr = wxString::Format("RGBA(%d, %d, %d, %d)", flt->color.Red(), flt->color.Green(), flt->color.Blue(), flt->color.Alpha());
				pg->AppendIn(catFltItem, new wxStringProperty("Hlavní Barva", wxString::Format("rom_flt_%d_color", flt->id), rgbStr))->ChangeFlag(wxPG_PROP_READONLY, true);

				if (flt->isGradient) {
					wxString edgeStr = wxString::Format("RGBA(%d, %d, %d, %d)", flt->colorEdge.Red(), flt->colorEdge.Green(), flt->colorEdge.Blue(), flt->colorEdge.Alpha());
					pg->AppendIn(catFltItem, new wxStringProperty("Barva Přechodu", wxString::Format("rom_flt_%d_edge", flt->id), edgeStr))->ChangeFlag(wxPG_PROP_READONLY, true);
				}

				pg->AppendIn(catFltItem, new wxIntProperty("Počet bodů", wxString::Format("rom_flt_%d_pts", flt->id), (int)flt->points.size()))->ChangeFlag(wxPG_PROP_READONLY, true);

				wxPGProperty* pVis = pg->AppendIn(catFltItem, new wxBoolProperty("Viditelnost", wxString::Format("rom_flt_%d_vis", flt->id), flt->isVisible));
				if (pVis) pg->SetPropertyAttribute(pVis, wxPG_BOOL_USE_CHECKBOX, true);
				pg->Collapse(catFltItem);
			}
		}
	}

	if (m_canvas->GetLayerVisibility(1)) {
		const LayScene& layScene = m_canvas->GetLayScene();
		if (!layScene.layers.empty()) {
			wxPGProperty* catLayMain = pg->Append(new wxPropertyCategory(_("Z-Depth Překryvné vrstvy (.lay)"), "Cat_LAY_Main"));

			pg->AppendIn(catLayMain, new wxIntProperty(L"Test Kamery X (Posun)", "lay_test_cam_x", m_canvas->GetTestCamX()));
			pg->AppendIn(catLayMain, new wxIntProperty(L"Test Kamery Y (Posun)", "lay_test_cam_y", m_canvas->GetTestCamY()));

			for (size_t i = 0; i < layScene.layers.size(); ++i) {
				const auto& layer = layScene.layers[i];
				wxPGProperty* catLayItem = pg->AppendIn(catLayMain, new wxPropertyCategory(wxString::Format("Vrstva #%d (ID: %d)", (int)i, layer.layerId), wxString::Format("rom_lay_cat_%d", (int)i)));

				pg->AppendIn(catLayItem, new wxIntProperty("ID Vrstvy (layerId)", wxString::Format("rom_lay_%d_id", (int)i), layer.layerId))->ChangeFlag(wxPG_PROP_READONLY, true);
				pg->AppendIn(catLayItem, new wxFloatProperty("Měřítko X (scaleX)", wxString::Format("rom_lay_%d_sx", (int)i), layer.scaleX))->ChangeFlag(wxPG_PROP_READONLY, true);
				pg->AppendIn(catLayItem, new wxFloatProperty("Měřítko Y (scaleY)", wxString::Format("rom_lay_%d_sy", (int)i), layer.scaleY))->ChangeFlag(wxPG_PROP_READONLY, true);
				pg->AppendIn(catLayItem, new wxIntProperty("Prahový Sprite (thresholdId)", wxString::Format("rom_lay_%d_thr", (int)i), layer.thresholdId))->ChangeFlag(wxPG_PROP_READONLY, true);

				wxString matchedSpritesStr;
				int matchCount = 0;
				for (int s = 0; s < m_canvas->GetSpriteCount(); ++s) {
					CpalSceneSprite* sp = m_canvas->GetSceneSprite(s);
					if (m_canvas->FindExactLayerIndex(sp->z) == static_cast<int>(i)) {
						if (!matchedSpritesStr.empty()) matchedSpritesStr += L", ";
						matchedSpritesStr += wxString::Format(L"#%d (Z=%d)", sp->sprId, sp->z);
						matchCount++;
					}
				}
				if (matchedSpritesStr.empty()) matchedSpritesStr = L"Žádné sprity v této Z hladině";
				pg->AppendIn(catLayItem, new wxStringProperty(L"Ovládané .spr objekty", wxString::Format("rom_lay_sprs_%d", (int)i), matchedSpritesStr))->ChangeFlag(wxPG_PROP_READONLY, true);

				pg->Collapse(catLayItem);
			}

			wxPGProperty* catSprs = pg->AppendIn(catLayMain, new wxPropertyCategory(
				wxString::Format(L"Přehled Z-Orderu (%d .spr objektů)", m_canvas->GetSpriteCount()),
				"Cat_Rom_Lay_Sprs"
			));

			for (int j = m_canvas->GetSpriteCount() - 1; j >= 0; --j) {
				CpalSceneSprite* sp = m_canvas->GetSceneSprite(j);
				int matchIdx = m_canvas->FindExactLayerIndex(sp->z);

				wxString layInfo = (matchIdx >= 0)
					? wxString::Format(L"Vrstva [%d] (Z <= %d | Scale: %.2f, %.2f)",
						matchIdx,
						layScene.layers[matchIdx].thresholdId,
						layScene.layers[matchIdx].scaleX,
						layScene.layers[matchIdx].scaleY)
					: wxString(L"Žádná vrstva (Pevné 1:1)");

				wxString propLabel = wxString::Format(
					L"SPR #%d — Z-Order: %d %s",
					sp->sprId,
					sp->z,
					(sp->isVisible ? L"(Viditelný)" : L"(Skrytý)")
				);

				pg->AppendIn(catSprs, new wxStringProperty(
					propLabel,
					wxString::Format("rom_lay_spr_info_%d", j),
					layInfo
				))->ChangeFlag(wxPG_PROP_READONLY, true);
			}
			pg->Collapse(catSprs);
		}
	}

	// Restore category expansion states saved before the rebuild
	if (pg->GetRoot()) {
		wxPropertyGridIterator it = pg->GetIterator(wxPG_ITERATE_ALL);
		for (; !it.AtEnd(); it++) {
			wxPGProperty* p = *it;
			if (p->IsCategory()) {
				auto stateIt = m_pgExpansionStates.find(p->GetName());
				if (stateIt != m_pgExpansionStates.end()) {
					if (stateIt->second) pg->Expand(p);
					else pg->Collapse(p);
				}
			}
		}
	}

	m_isUpdatingPG = false;
}

// Routes PropertyGrid edits to RomCanvas, the active minigame module, or standard room layers.
void RomEditor::OnPropertyChanged(wxPropertyGridEvent& event) {
	if (m_isUpdatingPG) return;
	wxPGProperty* property = event.GetProperty();
	if (!property || !m_canvas) return;
	wxString name = property->GetName();
	wxPropertyGrid* pg = property->GetGrid();

	if (name == "lay_test_cam_x") {
		m_canvas->SetTestCamOffset(property->GetValue().GetInteger(), m_canvas->GetTestCamY());
		return;
	}
	if (name == "lay_test_cam_y") {
		m_canvas->SetTestCamOffset(m_canvas->GetTestCamX(), property->GetValue().GetInteger());
		return;
	}

	if (name == "rom_bg_select") {
		int bgIndex = property->GetValue().GetInteger();
		m_canvas->SetBackgroundIndex(bgIndex);
	}
	else if (name == "rom_bg_white") {
		m_canvas->SetWhiteBackground(property->GetValue().GetBool());
	}
	else if (name == "loco_sel_level") {
		m_canvas->SetLocoSelectedLevel(property->GetValue().GetInteger());
		BuildPropertyGrid(pg);
	}
	else if (name == "puzzle_sel_level") {
		m_canvas->SetPuzzleSelectedLevel(property->GetValue().GetInteger());
		BuildPropertyGrid(pg);
	}
	else if (name == "ugh_sel_level") {
		m_canvas->SetUghSelectedLevel(property->GetValue().GetInteger());
		BuildPropertyGrid(pg);
	}
	else if (name == "maze_sel_mini") {
		m_canvas->SetSelectedMazeIndex(property->GetValue().GetInteger());
		m_canvas->SetPacmanSelectedInspectorItem("none");
		m_canvas->SetLaserSelectedInspectorItem("none");
		m_canvas->SetBomberSelectedInspectorItem("none");
		m_canvas->SetSokoSelectedInspectorItem("none");
		m_canvas->SetSpindaSelectedInspectorItem("none");
		m_canvas->SetPlatfusSelectedInspectorItem("none");
		m_canvas->SetWormSelectedInspectorItem("none");
		m_canvas->SetAtomixSelectedInspectorItem("none");
		m_canvas->SetArkSelectedInspectorItem("none");
		m_canvas->SetEnglishSelectedInspectorItem("none");
		m_canvas->SetGalaoSelectedInspectorItem("none");
		m_canvas->SetFlappySelectedInspectorItem("none");
		m_canvas->SetPexesoSelectedInspectorItem("none");
		m_canvas->SetPoemsSelectedInspectorItem("none");
		m_canvas->SetMemoSelectedInspectorItem("none");
		m_canvas->SetMathSelectedInspectorItem("none");
		m_canvas->SetOmalSelectedInspectorItem("none");
		m_canvas->SetKsichtySelectedInspectorItem("none");
		m_canvas->SetQuixySelectedInspectorItem("none");
		m_canvas->SetKapkySelectedInspectorItem("none");
		m_canvas->SetAstroSelectedInspectorItem("none");
		m_canvas->SetXixitSelectedInspectorItem("none");
		m_canvas->SetQuickmaniaSelectedInspectorItem("none");
		m_canvas->SetKeyKillSelectedInspectorItem("none");
		m_canvas->SetPiskSelectedInspectorItem("none");
		m_canvas->SetCheckersSelectedInspectorItem("none");
		m_canvas->SetZemepisSelectedInspectorItem("none");
		m_canvas->SetXQuestSelectedInspectorItem("none");
		m_canvas->SetAtomicaSelectedInspectorItem("none");
		m_canvas->SetBoulderSelectedInspectorItem("none");
		m_canvas->SetTapperSelectedInspectorItem("none");
		m_canvas->SetPuzzle3dSelectedInspectorItem("none");
		m_canvas->SetPuzzle2SelectedInspectorItem("none");
		m_canvas->SetMainMenuSelectedInspectorItem("none");
		m_canvas->SetMainMenu2SelectedInspectorItem("none");
		m_canvas->SetGratulaceSelectedInspectorItem("none");
		m_canvas->SetKrizovkaSelectedInspectorItem("none");

		if (m_exeMinigameEditor && m_exeMinigameEditor->IsActive()) {
			m_exeMinigameEditor->ReloadActiveGame();
		}

		BuildPropertyGrid(pg);
	}
	else if (name == "pac_sel_level") {
		m_canvas->SetPacmanSelectedLevel(property->GetValue().GetInteger());
		m_canvas->SetPacmanSelectedInspectorItem("none");
		BuildPropertyGrid(pg);
	}
	else if (name == "pac_show_ground") {
		m_canvas->SetPacmanShowGround(property->GetValue().GetBool());
	}
	else if (name == "pac_show_ontop") {
		m_canvas->SetPacmanShowOntop(property->GetValue().GetBool());
	}
	else if (name == "pac_ontop_offx") {
		m_canvas->SetPacmanOntopOffsetX(property->GetValue().GetInteger());
	}
	else if (name == "pac_ontop_offy") {
		m_canvas->SetPacmanOntopOffsetY(property->GetValue().GetInteger());
	}
	else if (name == "pac_level_time") {
		m_canvas->SetPacmanTime(property->GetValue().GetInteger());
	}
	else if (name == "pac_level_maxcreats") {
		m_canvas->SetPacmanMaxCreats(property->GetValue().GetInteger());
	}
	else if (name == "pac_plr_x") {
		m_canvas->SetPacmanPlayerX(property->GetValue().GetInteger());
	}
	else if (name == "pac_plr_y") {
		m_canvas->SetPacmanPlayerY(property->GetValue().GetInteger());
	}
	else if (name == "pac_plr_dir") {
		m_canvas->SetPacmanPlayerDir(property->GetValue().GetInteger());
	}
	else if (name == "pac_plr_frame_id") {
		m_canvas->SetPacmanPlayerFrameId(property->GetValue().GetInteger());
	}
	else if (name.StartsWith("pac_cr_")) {
		wxString nStr;
		for (size_t i = 0; i < name.length(); i++) {
			if (name[i] >= '0' && name[i] <= '9') nStr += name[i];
			else if (!nStr.IsEmpty()) break;
		}

		long idx = -1;
		if (nStr.ToLong(&idx) && idx >= 0) {
			const auto& lvl = m_canvas->GetPacmanConfig().levels.at(m_canvas->GetPacmanSelectedLevel());
			if (idx >= 0 && idx < lvl.creatures.size()) {
				if (name.EndsWith("_type")) {
					int newType = property->GetValue().GetInteger();
					m_canvas->SetPacmanCreatureType((int)idx, newType);
					if (m_statusBar) m_statusBar->SetStatusText(wxString::Format("Potvora %ld změněna na typ %d", idx, newType));
				}
				else if (name.EndsWith("_x")) {
					int newX = property->GetValue().GetInteger();
					m_canvas->SetPacmanCreaturePos((int)idx, newX, lvl.creatures[idx].y);
					if (m_statusBar) m_statusBar->SetStatusText(wxString::Format("Potvora %ld přesunuta na X: %d", idx, newX));
				}
				else if (name.EndsWith("_y")) {
					int newY = property->GetValue().GetInteger();
					m_canvas->SetPacmanCreaturePos((int)idx, lvl.creatures[idx].x, newY);
					if (m_statusBar) m_statusBar->SetStatusText(wxString::Format("Potvora %ld přesunuta na Y: %d", idx, newY));
				}
			}
		}
		else {
			if (m_statusBar) m_statusBar->SetStatusText(wxString::Format("Chyba parsování z: %s", name));
		}
	}
	else if (name.StartsWith("pac_tp_")) {
		wxString nStr;
		for (size_t i = 0; i < name.length(); i++) {
			if (name[i] >= '0' && name[i] <= '9') nStr += name[i];
			else if (!nStr.IsEmpty()) break;
		}

		long idx = -1;
		if (nStr.ToLong(&idx) && idx >= 0) {
			const auto& lvl = m_canvas->GetPacmanConfig().levels.at(m_canvas->GetPacmanSelectedLevel());
			if (lvl.ontopData2.count((int)idx)) {
				int oldX = lvl.ontopData2.at((int)idx).first;
				int oldY = lvl.ontopData2.at((int)idx).second;

				if (name.EndsWith("_x")) {
					oldX = property->GetValue().GetInteger();
					if (m_statusBar) m_statusBar->SetStatusText(wxString::Format("Cíl teleportu T%ld: X = %d", idx, oldX));
				}
				else if (name.EndsWith("_y")) {
					oldY = property->GetValue().GetInteger();
					if (m_statusBar) m_statusBar->SetStatusText(wxString::Format("Cíl teleportu T%ld: Y = %d", idx, oldY));
				}

				m_canvas->SetPacmanTeleportPos((int)idx, oldX, oldY);
			}
		}
	}
	else if (name == "loco_off_x") { m_canvas->SetLocoOffsetX(property->GetValue().GetDouble()); }
	else if (name == "loco_off_y") { m_canvas->SetLocoOffsetY(property->GetValue().GetDouble()); }
	else if (name == "loco_tile") { m_canvas->SetLocoTileSize(property->GetValue().GetInteger()); }
	else if (name == "loco_id_off") { m_canvas->SetLocoIdOffset(property->GetValue().GetInteger()); }

	// ---> LASER MANIA <---
	else if (name == "laser_sel_level") {
		m_canvas->SetLaserSelectedLevel(property->GetValue().GetInteger());
		m_canvas->SetLaserSelectedInspectorItem("none");
		BuildPropertyGrid(pg);
	}
	else if (name == "laser_show_bg") m_canvas->SetLaserShowTiledBg(property->GetValue().GetBool());
	else if (name == "laser_show_ground") { m_canvas->SetLaserShowGround(property->GetValue().GetBool()); }
	else if (name == "laser_show_ontop") { m_canvas->SetLaserShowOntop(property->GetValue().GetBool()); }
	else if (name == "laser_show_log_las") { m_canvas->SetLaserShowLogicLaser(property->GetValue().GetBool()); }
	else if (name == "laser_show_log_mir") { m_canvas->SetLaserShowLogicMirror(property->GetValue().GetBool()); }
	else if (name == "laser_show_log_fast") { m_canvas->SetLaserShowLogicFast(property->GetValue().GetBool()); }
	else if (name == "laser_rnd_multiplier") { m_canvas->SetLaserRndMultiplier(property->GetValue().GetInteger()); }
	else if (name.StartsWith("laser_cr_")) {
		wxString nStr;
		for (size_t i = 0; i < name.length(); i++) {
			if (name[i] >= '0' && name[i] <= '9') nStr += name[i];
			else if (!nStr.IsEmpty()) break;
		}
		long idx = -1;
		if (nStr.ToLong(&idx) && idx >= 0) {
			const auto& lvl = m_canvas->GetLaserConfig().levels.at(m_canvas->GetLaserSelectedLevel());
			if (idx >= 0 && idx < lvl.creatures.size()) {
				if (name.EndsWith("_type")) {
					int newType = property->GetValue().GetInteger();
					m_canvas->SetLaserCreatureType((int)idx, newType);
					if (m_statusBar) m_statusBar->SetStatusText(wxString::Format("Laser Entita %ld typ změněn na: %d", idx, newType));
				}
				else if (name.EndsWith("_x")) { m_canvas->SetLaserCreaturePos((int)idx, property->GetValue().GetInteger(), lvl.creatures[idx].y); }
				else if (name.EndsWith("_y")) { m_canvas->SetLaserCreaturePos((int)idx, lvl.creatures[idx].x, property->GetValue().GetInteger()); }
			}
		}
	}
	else if (name.StartsWith("laser_tp_")) {
		wxString nStr;
		for (size_t i = 0; i < name.length(); i++) {
			if (name[i] >= '0' && name[i] <= '9') nStr += name[i];
			else if (!nStr.IsEmpty()) break;
		}
		long idx = -1;
		if (nStr.ToLong(&idx) && idx >= 0) {
			const auto& lvl = m_canvas->GetLaserConfig().levels.at(m_canvas->GetLaserSelectedLevel());
			if (lvl.ontopData2.count((int)idx)) {
				int oldX = lvl.ontopData2.at((int)idx).first;
				int oldY = lvl.ontopData2.at((int)idx).second;

				if (name.EndsWith("_x")) oldX = property->GetValue().GetInteger();
				if (name.EndsWith("_y")) oldY = property->GetValue().GetInteger();

				m_canvas->SetLaserTeleportPos((int)idx, oldX, oldY);
				if (m_statusBar) m_statusBar->SetStatusText(wxString::Format("Laser Dveře %ld posunuty", idx));
			}
		}
	}

	// ---> BOMBERGIRL <---
	else if (name == "bomber_sel_level") {
		m_canvas->SetBomberSelectedLevel(property->GetValue().GetInteger());
		m_canvas->SetBomberSelectedInspectorItem("none");
		BuildPropertyGrid(pg);
	}
	else if (name == "bomber_show_ground") m_canvas->SetBomberShowGround(property->GetValue().GetBool());
	else if (name == "bomber_show_ontop") m_canvas->SetBomberShowOntop(property->GetValue().GetBool());
	else if (name == "bomber_show_logic") m_canvas->SetBomberShowLogic(property->GetValue().GetBool());
	else if (name == "bomber_show_links") m_canvas->SetBomberShowLinks(property->GetValue().GetBool());
	else if (name.StartsWith("bomber_cr_")) {
		wxString nStr;
		for (size_t i = 0; i < name.length(); i++) {
			if (name[i] >= '0' && name[i] <= '9') nStr += name[i];
			else if (!nStr.IsEmpty()) break;
		}
		long idx = -1;
		if (nStr.ToLong(&idx) && idx >= 0) {
			const auto& lvl = m_canvas->GetBomberConfig().levels.at(m_canvas->GetBomberSelectedLevel());
			if (idx >= 0 && idx < lvl.creatures.size()) {
				if (name.EndsWith("_type")) {
					int newType = property->GetValue().GetInteger();
					m_canvas->SetBomberCreatureType((int)idx, newType);
				}
				else if (name.EndsWith("_x")) {
					m_canvas->SetBomberCreaturePos((int)idx, property->GetValue().GetInteger(), lvl.creatures[idx].y);
				}
				else if (name.EndsWith("_y")) {
					m_canvas->SetBomberCreaturePos((int)idx, lvl.creatures[idx].x, property->GetValue().GetInteger());
				}
			}
		}
	}
	else if (name.StartsWith("bomber_key_")) {
		wxString nStr;
		for (size_t i = 0; i < name.length(); i++) {
			if (name[i] >= '0' && name[i] <= '9') nStr += name[i];
			else if (!nStr.IsEmpty()) break;
		}
		long idx = -1;
		if (nStr.ToLong(&idx) && idx >= 0) {
			const auto& lvl = m_canvas->GetBomberConfig().levels.at(m_canvas->GetBomberSelectedLevel());
			if (idx >= 0 && idx < lvl.keys.size()) {
				if (name.EndsWith("_type")) {
					m_canvas->SetBomberKeyType((int)idx, property->GetValue().GetInteger());
				}
				else if (name.EndsWith("_x")) {
					m_canvas->SetBomberKeyPos((int)idx, property->GetValue().GetInteger(), lvl.keys[idx].y);
				}
				else if (name.EndsWith("_y")) {
					m_canvas->SetBomberKeyPos((int)idx, lvl.keys[idx].x, property->GetValue().GetInteger());
				}
			}
		}
	}

	// ---> SOKOBAN <---
	else if (name == "soko_sel_level") {
		m_canvas->SetSokoSelectedLevel(property->GetValue().GetInteger());
		m_canvas->SetSokoSelectedInspectorItem("none");
		BuildPropertyGrid(pg);
	}
	else if (name == "soko_show_ground") m_canvas->SetSokoShowGround(property->GetValue().GetBool());
	else if (name == "soko_show_ontop") m_canvas->SetSokoShowOntop(property->GetValue().GetBool());
	else if (name == "soko_show_logic") m_canvas->SetSokoShowLogic(property->GetValue().GetBool());
	else if (name == "soko_show_links") m_canvas->SetSokoShowLinks(property->GetValue().GetBool());
	else if (name.StartsWith("soko_tp_")) {
		wxString nStr;
		for (size_t i = 0; i < name.length(); i++) {
			if (name[i] >= '0' && name[i] <= '9') nStr += name[i];
			else if (!nStr.IsEmpty()) break;
		}
		long idx = -1;
		if (nStr.ToLong(&idx) && idx >= 0) {
			const auto& lvl = m_canvas->GetSokoConfig().levels.at(m_canvas->GetSokoSelectedLevel());
			if (lvl.ontopData2.count((int)idx)) {
				int oldX = lvl.ontopData2.at((int)idx).first;
				int oldY = lvl.ontopData2.at((int)idx).second;
				if (name.EndsWith("_x")) oldX = property->GetValue().GetInteger();
				if (name.EndsWith("_y")) oldY = property->GetValue().GetInteger();
				m_canvas->SetSokoTeleportPos((int)idx, oldX, oldY);
			}
		}
	}

	// =========================================================================
	// ---> SPINDA PROPERTY CHANGES <---
	// =========================================================================
	else if (name == "spinda_sel_level") {
		m_canvas->SetSpindaSelectedLevel(property->GetValue().GetInteger());
		m_canvas->SetSpindaSelectedInspectorItem("none");
		BuildPropertyGrid(pg);
		m_canvas->Refresh();
	}
	else if (name == "spinda_show_ground") {
		m_canvas->SetSpindaShowGround(property->GetValue().GetBool());
		m_canvas->Refresh();
	}
	else if (name == "spinda_show_ontop") {
		m_canvas->SetSpindaShowOntop(property->GetValue().GetBool());
		m_canvas->Refresh();
	}
	else if (name == "spinda_show_links") {
		m_canvas->SetSpindaShowLinks(property->GetValue().GetBool());
		m_canvas->Refresh();
	}
	else if (name == "spinda_show_paths") {
		m_canvas->SetSpindaShowPaths(property->GetValue().GetBool());
		m_canvas->Refresh();
	}
	else if (name == "spinda_show_bg") {
		m_canvas->SetSpindaShowBackground(property->GetValue().GetBool());
		m_canvas->Refresh();
	}
	else if (name.StartsWith("spinda_cr_")) {
		wxString nStr;
		for (size_t i = 0; i < name.length(); i++) {
			if (name[i] >= '0' && name[i] <= '9') nStr += name[i];
			else if (!nStr.IsEmpty()) break;
		}
		long idx = -1;
		if (nStr.ToLong(&idx) && idx >= 0) {
			const auto& lvl = m_canvas->GetSpindaConfig().levels.at(m_canvas->GetSpindaSelectedLevel());
			if (idx >= 0 && idx < lvl.creatures.size()) {
				if (name.EndsWith("_type")) {
					m_canvas->SetSpindaCreatureType((int)idx, property->GetValue().GetInteger());
				}
				else if (name.EndsWith("_x")) {
					m_canvas->SetSpindaCreaturePos((int)idx, property->GetValue().GetInteger(), lvl.creatures[idx].y);
				}
				else if (name.EndsWith("_y")) {
					m_canvas->SetSpindaCreaturePos((int)idx, lvl.creatures[idx].x, property->GetValue().GetInteger());
				}
				m_canvas->Refresh();
			}
		}
	}
	else if (name.StartsWith("spinda_key_")) {
		wxString nStr;
		for (size_t i = 0; i < name.length(); i++) {
			if (name[i] >= '0' && name[i] <= '9') nStr += name[i];
			else if (!nStr.IsEmpty()) break;
		}
		long idx = -1;
		if (nStr.ToLong(&idx) && idx >= 0) {
			const auto& lvl = m_canvas->GetSpindaConfig().levels.at(m_canvas->GetSpindaSelectedLevel());
			if (idx >= 0 && idx < lvl.keys.size()) {
				if (name.EndsWith("_type")) {
					m_canvas->SetSpindaKeyType((int)idx, property->GetValue().GetInteger());
				}
				else if (name.EndsWith("_x")) {
					m_canvas->SetSpindaKeyPos((int)idx, property->GetValue().GetInteger(), lvl.keys[idx].y);
				}
				else if (name.EndsWith("_y")) {
					m_canvas->SetSpindaKeyPos((int)idx, lvl.keys[idx].x, property->GetValue().GetInteger());
				}
				m_canvas->Refresh();
			}
		}
	}

	// =========================================================================
	// ---> PLATFORM PROPERTY CHANGES <---
	// =========================================================================
	else if (name == "plat_sel_level") {
		m_canvas->SetPlatfusSelectedLevel(property->GetValue().GetInteger());
		m_canvas->SetPlatfusSelectedInspectorItem("none");
		BuildPropertyGrid(pg);
		m_canvas->Refresh();
	}
	else if (name == "plat_show_grid") {
		m_canvas->SetPlatfusShowGrid(property->GetValue().GetBool());
		m_canvas->Refresh();
	}
	else if (name == "plat_show_links") {
		m_canvas->SetPlatfusShowLinks(property->GetValue().GetBool());
		m_canvas->Refresh();
	}
	else if (name.StartsWith("plat_cr_")) {
		wxString nStr;
		for (size_t i = 0; i < name.length(); i++) {
			if (name[i] >= '0' && name[i] <= '9') nStr += name[i];
			else if (!nStr.IsEmpty()) break;
		}
		long idx = -1;
		if (nStr.ToLong(&idx) && idx >= 0) {
			const auto& lvl = m_canvas->GetPlatfusConfig().levels.at(m_canvas->GetPlatfusSelectedLevel());
			if (idx >= 0 && idx < lvl.creatures.size()) {
				if (name.EndsWith("_type")) {
					m_canvas->SetPlatfusCreatureType((int)idx, property->GetValue().GetInteger());
				}
				else if (name.EndsWith("_x")) {
					m_canvas->SetPlatfusCreaturePos((int)idx, property->GetValue().GetInteger(), lvl.creatures[idx].y);
				}
				else if (name.EndsWith("_y")) {
					m_canvas->SetPlatfusCreaturePos((int)idx, lvl.creatures[idx].x, property->GetValue().GetInteger());
				}
				m_canvas->Refresh();
			}
		}
	}
	else if (name.StartsWith("plat_key_")) {
		wxString nStr;
		for (size_t i = 0; i < name.length(); i++) {
			if (name[i] >= '0' && name[i] <= '9') nStr += name[i];
			else if (!nStr.IsEmpty()) break;
		}
		long idx = -1;
		if (nStr.ToLong(&idx) && idx >= 0) {
			const auto& lvl = m_canvas->GetPlatfusConfig().levels.at(m_canvas->GetPlatfusSelectedLevel());
			if (idx >= 0 && idx < lvl.keys.size()) {
				if (name.EndsWith("_type")) {
					m_canvas->SetPlatfusKeyType((int)idx, property->GetValue().GetInteger());
				}
				else if (name.EndsWith("_x")) {
					m_canvas->SetPlatfusKeyPos((int)idx, property->GetValue().GetInteger(), lvl.keys[idx].y);
				}
				else if (name.EndsWith("_y")) {
					m_canvas->SetPlatfusKeyPos((int)idx, lvl.keys[idx].x, property->GetValue().GetInteger());
				}
				m_canvas->Refresh();
			}
		}
	}
	else if (name == "plat_show_bg") {
		m_canvas->SetPlatfusShowBg(property->GetValue().GetBool());
		m_canvas->Refresh();
	}

	// ---> WORM PROPERTY CHANGES <---
	else if (name == "worm_sel_level") {
		m_canvas->SetWormSelectedLevel(property->GetValue().GetInteger());
		m_canvas->SetWormSelectedInspectorItem("none");
		BuildPropertyGrid(pg);
		m_canvas->Refresh();
	}
	else if (name == "worm_show_ground") {
		m_canvas->SetWormShowGround(property->GetValue().GetBool());
		m_canvas->Refresh();
	}
	else if (name == "worm_show_ontop") {
		m_canvas->SetWormShowOntop(property->GetValue().GetBool());
		m_canvas->Refresh();
	}

	// ---> ATOMIX PROPERTY CHANGES <---
	else if (name == "atomix_sel_level") {
		m_canvas->SetAtomixSelectedLevel(property->GetValue().GetInteger());
		m_canvas->SetAtomixSelectedInspectorItem("none");
		BuildPropertyGrid(pg);
		m_canvas->Refresh();
	}
	else if (name == "atomix_show_bonds") {
		m_canvas->SetAtomixShowBonds(property->GetValue().GetBool());
		m_canvas->Refresh();
	}

	// ---> ARK PROPERTY CHANGES <---
	else if (name == "ark_sel_level") {
		m_canvas->SetArkSelectedLevel(property->GetValue().GetInteger());
		BuildPropertyGrid(pg);
		m_canvas->Refresh();
	}
	else if (name == "ark_show_bricks") { m_canvas->SetArkShowBricks(property->GetValue().GetBool()); m_canvas->Refresh(); }
	else if (name == "ark_show_grid") { m_canvas->SetArkShowGrid(property->GetValue().GetBool()); m_canvas->Refresh(); }
	else if (name == "ark_tile_w") { m_canvas->SetArkTileW(property->GetValue().GetDouble()); m_canvas->Refresh(); }
	else if (name == "ark_tile_h") { m_canvas->SetArkTileH(property->GetValue().GetDouble()); m_canvas->Refresh(); }
	else if (name.StartsWith("ark_brk_")) {
		wxString rest = name.Mid(8);
		long x = -1, y = -1;
		if (rest.BeforeFirst('_').ToLong(&x) && rest.AfterFirst('_').ToLong(&y)) {
			m_canvas->SetArkBrickType((int)x, (int)y, property->GetValue().GetInteger());
		}
	}

	// ---> GALAO PROPERTY CHANGES <---
	else if (name == "galao_sel_screen") {
		m_canvas->SetGalaoSelectedScreen(property->GetValue().GetInteger());
		m_canvas->Refresh();
	}

	// ---> FLAPPY PROPERTY CHANGES <---
	else if (name == "flappy_sel_diff") {
		m_canvas->SetFlappyLevel(property->GetValue().GetInteger(), 0);
		BuildPropertyGrid(pg);
	}
	else if (name == "flappy_sel_level") {
		m_canvas->SetFlappyLevel(m_canvas->GetFlappySelectedDifficulty(), property->GetValue().GetInteger());
	}
	else if (name == "flappy_show_walls") {
		m_canvas->SetFlappyShowLogicalWalls(property->GetValue().GetBool());
		m_canvas->Refresh();
	}
	else if (name == "flappy_show_paths") {
		m_canvas->SetFlappyShowLogicalPaths(property->GetValue().GetBool());
		m_canvas->Refresh();
	}
	else if (name == "flappy_sel_bg") {
		m_canvas->SetFlappySelectedBackground(property->GetValue().GetInteger());
		m_canvas->Refresh();
	}

	// ---> PEXESO PROPERTY CHANGES <---
	else if (name == "pex_sel_var") {
		wxString varName = property->GetValueAsString();
		m_canvas->SetPexesoSelectedVariant(varName.ToStdString());
		BuildPropertyGrid(pg);
	}
	else if (name == "poems_sel_poem") {
		m_canvas->SetPoemsSelectedPoem(property->GetValue().GetInteger());
	}

	// ---> MATH PROPERTY CHANGES <---
	else if (name == "math_sel_ex") {
		m_canvas->SetMathSelectedExercise(property->GetValue().GetInteger());
	}

	// ---> OMAL PROPERTY CHANGES <---
	else if (name == "omal_sel_lvl") {
		m_canvas->SetOmalSelectedLevel(property->GetValue().GetInteger());
		BuildPropertyGrid(pg);
	}

	// ---> XICHTY PROPERTY CHANGES <---
	else if (name.StartsWith("xichty_part_")) {
		long partIndex;
		name.AfterLast('_').ToLong(&partIndex);
		m_canvas->SetKsichtyPart(partIndex, property->GetValue().GetInteger());
	}

	// ---> QUIXY PROPERTY CHANGES <---
	else if (name == "quixy_sel_level") {
		m_canvas->SetQuixySelectedLevel(property->GetValue().GetInteger());
		BuildPropertyGrid(pg);
	}
	else if (name == "quixy_show_blocks") {
		m_canvas->SetQuixyShowBlocks(property->GetValue().GetBool());
	}
	else if (name == "quixy_block_style") {
		m_canvas->SetQuixyBlockStyle(property->GetValue().GetInteger());
	}

	// ---> KAPKY PROPERTY CHANGES <---
	else if (name == "kapky_show_gallery") {
		m_canvas->SetKapkyShowGallery(property->GetValue().GetBool());
	}

	// ---> ASTRO PROPERTY CHANGES <---
	else if (name == "astro_sel_level") {
		m_canvas->SetAstroSelectedLevel(property->GetValue().GetInteger());
		BuildPropertyGrid(pg);
	}

	// ---> QUICKMANIA PROPERTY CHANGES <---
	else if (name == "qm_sel_level") {
		m_canvas->SetQuickmaniaSelectedLevel(property->GetValue().GetInteger());
		BuildPropertyGrid(pg);
	}

	// ---> ZEMĚPIS PROPERTY CHANGES <---
	else if (name == "zemepis_sel_geo") {
		int selIndex = property->GetValue().GetInteger();
		if (m_canvas) {
			const auto& zcfg = m_canvas->GetZemepisConfig();
			if (selIndex >= 0 && selIndex < zcfg.geoPartNames.size()) {
				m_canvas->SetZemepisSelectedGeoPart(zcfg.geoPartNames[selIndex]);
				BuildPropertyGrid(pg);
			}
		}
	}

	// ---> XQUEST PROPERTY CHANGES <---
	else if (name == "xq_sel_level") {
		int selId = property->GetValue().GetInteger();
		if (m_canvas) {
			m_canvas->SetXQuestSelectedLevel(selId);
			BuildPropertyGrid(pg);
		}
	}

	// ---> BOULDER PROPERTY CHANGES <---
	else if (name == "bld_sel_level") {
		int selId = property->GetValue().GetInteger();
		if (m_canvas) {
			m_canvas->SetBoulderSelectedLevel(selId);
			BuildPropertyGrid(pg);
		}
	}
	else if (name == "bld_lvl_bg") {
		int bgFrame = property->GetValue().GetInteger();
		if (m_canvas) m_canvas->SetBoulderCustomBackGfx(bgFrame);
	}

	// ---> TAPPER PROPERTY CHANGES <---
	else if (name == "tap_sel_level") {
		int selId = property->GetValue().GetInteger();
		if (m_canvas) {
			m_canvas->SetTapperSelectedLevel(selId);
			BuildPropertyGrid(pg);
		}
	}

	// ---> PUZZLE 3D PROPERTY CHANGES <---
	else if (name == "p3d_sel_scr") {
		wxString selScr = property->GetValueAsString();
		if (m_canvas) {
			m_canvas->SetPuzzle3dSelectedScreen(selScr.ToStdString());
			BuildPropertyGrid(pg);
		}
	}
	else if (name == "p3d_seq") {
		wxString seqStr = property->GetValueAsString();
		std::vector<int> newSeq;
		wxStringTokenizer tokenizer(seqStr, ",");
		while (tokenizer.HasMoreTokens()) {
			long val;
			if (tokenizer.GetNextToken().Trim(true).Trim(false).ToLong(&val)) {
				newSeq.push_back((int)val);
			}
			else {
				newSeq.push_back(-1);
			}
		}
		if (m_canvas) {
			m_canvas->SetPuzzle3dSequence(newSeq);
		}
	}
	else if (name == "p3d_view_rot") {
		if (m_canvas) m_canvas->SetPuzzle3dViewRotation(property->GetValue().GetInteger());
	}

	// ---> PUZZLE 2 PROPERTY CHANGES <---
	else if (name == "p2_sel_scr") {
		wxString selScr = property->GetValueAsString();
		if (m_canvas) {
			m_canvas->SetPuzzle2SelectedScreen(selScr.ToStdString());
			BuildPropertyGrid(pg);
		}
	}
	else if (name == "p2_show_debug") {
		if (m_canvas) m_canvas->SetPuzzle2ShowDebug(property->GetValue().GetBool());
	}
	else if (name.StartsWith("p2_piece_")) {
		long idx;
		if (name.Mid(9).ToLong(&idx) && m_canvas) {
			m_canvas->SetPuzzle2PieceVisible((int)idx, property->GetValue().GetBool());
		}
	}

	// ---> MAIN MENU PROPERTY CHANGES <---
	else if (name.StartsWith("menu_icon_") || name.StartsWith("mi_")) {
		long idx;
		wxString rest = name.StartsWith("menu_icon_") ? name.Mid(10) : name.Mid(3).BeforeFirst('_');
		if (rest.ToLong(&idx)) {
			m_canvas->SetMainMenuSelectedInspectorItem("icon_" + std::to_string(idx));
		}
	}

	// ---> MAIN MENU 2 PROPERTY CHANGES <---
	else if (name == "m2_sel_screen") {
		if (m_canvas) {
			m_canvas->SetMainMenu2SelectedScreen(property->GetValue().GetInteger());
			BuildPropertyGrid(pg);
		}
	}
	else if (name.StartsWith("m2_")) {
		wxString rest = name.Mid(3);
		wxString prefix = rest.BeforeFirst('_');
		wxString idStr = rest.AfterFirst('_').BeforeFirst('_');

		long idx;
		if (idStr.ToLong(&idx)) {
			m_canvas->SetMainMenu2SelectedInspectorItem(prefix.ToStdString() + "_" + std::to_string(idx));
		}
	}

	// ---> GRATULACE PROPERTY CHANGES <---
	else if (name.StartsWith("grat_col_")) {
		wxString idStr = name.Mid(9).BeforeFirst('_');
		long idx;
		if (idStr.ToLong(&idx)) {
			m_canvas->SetGratulaceSelectedInspectorItem("col_" + std::to_string(idx));
		}
	}

	// ---> KŘÍŽOVKA PROPERTY CHANGES <---
	else if (name == "kriz_sel_lvl") {
		wxString selLvl = property->GetValueAsString();
		if (m_canvas) {
			m_canvas->SetKrizovkaSelectedLevel(selLvl.ToStdString());
			if (m_krizovkaEditor && m_krizovkaEditor->IsActive()) {
				m_krizovkaEditor->OnExternalLevelChanged();
			}
			BuildPropertyGrid(pg);
		}
	}

	// Standard room layers (SPR, CBX, PTH, FLT, ANS)
	else if (name.StartsWith("rom_spr_")) {
		long objId;
		wxString idStr = name.Mid(8).BeforeFirst('_');
		if (idStr.ToLong(&objId)) {
			if (name.EndsWith("_vis")) {
				m_canvas->SetSpriteVisibility((int)objId, property->GetValue().GetBool());
				wxWindow* cbWindow = wxWindow::FindWindowById(30000 + (int)objId);
				if (cbWindow && cbWindow->IsKindOf(wxCLASSINFO(wxCheckBox))) {
					((wxCheckBox*)cbWindow)->SetValue(property->GetValue().GetBool());
				}
			}
			else if (name.EndsWith("_name")) {
				std::string newName = property->GetValueAsString().ToStdString();
				std::string oldName = m_sprCustomNames.count((int)objId) ? m_sprCustomNames[(int)objId] : "";

				auto execute = [this, objId, newName]() {
					m_sprCustomNames[(int)objId] = newName;
					UpdateTitleDirtyState();
					};
				auto undo = [this, objId, oldName]() {
					if (oldName.empty()) m_sprCustomNames.erase((int)objId);
					else m_sprCustomNames[(int)objId] = oldName;
					UpdateTitleDirtyState();
					if (m_pg) BuildPropertyGrid(m_pg);
					};

				execute();
				GlobalHistory::GetInstance().AddCommand(std::make_shared<RomEditCommand>("Změna názvu spritu", undo, execute));
			}
		}
	}
	else if (name.StartsWith("rom_cbx_")) {
		long objId;
		wxString idStr = name.Mid(8).BeforeFirst('_');
		if (idStr.ToLong(&objId) && name.EndsWith("_vis")) {
			m_canvas->SetPolygonVisibility((int)objId, property->GetValue().GetBool());
		}
	}
	else if (name.StartsWith("rom_pth_")) {
		long objId;
		wxString idStr = name.Mid(8).BeforeFirst('_');
		if (idStr.ToLong(&objId) && name.EndsWith("_vis")) {
			m_canvas->SetPathVisibility((int)objId, property->GetValue().GetBool());
		}
	}
	else if (name.StartsWith("rom_flt_")) {
		long objId;
		wxString idStr = name.Mid(8).BeforeFirst('_');
		if (idStr.ToLong(&objId) && name.EndsWith("_vis")) {
			m_canvas->SetFilterVisibility((int)objId, property->GetValue().GetBool());
		}
	}
	else if (name.StartsWith("rom_ans_")) {
		long objId;
		wxString idStr = name.Mid(8).BeforeFirst('_');

		if (idStr.ToLong(&objId)) {
			wxPGProperty* pX = pg->GetProperty(wxString::Format("rom_ans_%ld_x", objId));
			wxPGProperty* pY = pg->GetProperty(wxString::Format("rom_ans_%ld_y", objId));
			wxPGProperty* pVis = pg->GetProperty(wxString::Format("rom_ans_%ld_vis", objId));

			if (pX && pY && pVis) {
				m_canvas->UpdateSceneSprite((int)objId, pX->GetValue().GetInteger(), pY->GetValue().GetInteger(), pVis->GetValue().GetBool());
			}
		}
	}
}

// Highlights the corresponding minigame entity or object on RomCanvas when a PropertyGrid row is selected.
void RomEditor::OnPropertySelected(wxPropertyGridEvent& event) {
	if (!m_canvas) return;
	wxPGProperty* property = event.GetProperty();

	if (!property) {
		m_canvas->SetPacmanSelectedInspectorItem("none");
		m_canvas->SetLaserSelectedInspectorItem("none");
		m_canvas->SetBomberSelectedInspectorItem("none");
		m_canvas->SetSokoSelectedInspectorItem("none");
		m_canvas->SetSpindaSelectedInspectorItem("none");
		m_canvas->SetPlatfusSelectedInspectorItem("none");
		m_canvas->SetWormSelectedInspectorItem("none");
		m_canvas->SetAtomixSelectedInspectorItem("none");
		m_canvas->SetArkSelectedInspectorItem("none");
		m_canvas->SetEnglishSelectedInspectorItem("none");
		m_canvas->SetGalaoSelectedInspectorItem("none");
		m_canvas->SetFlappySelectedInspectorItem("none");
		m_canvas->SetPexesoSelectedInspectorItem("none");
		m_canvas->SetPoemsSelectedInspectorItem("none");
		m_canvas->SetMemoSelectedInspectorItem("none");
		m_canvas->SetMathSelectedInspectorItem("none");
		m_canvas->SetOmalSelectedInspectorItem("none");
		m_canvas->SetKsichtySelectedInspectorItem("none");
		m_canvas->SetQuixySelectedInspectorItem("none");
		m_canvas->SetKapkySelectedInspectorItem("none");
		m_canvas->SetAstroSelectedInspectorItem("none");
		m_canvas->SetXixitSelectedInspectorItem("none");
		m_canvas->SetQuickmaniaSelectedInspectorItem("none");
		m_canvas->SetKeyKillSelectedInspectorItem("none");
		m_canvas->SetPiskSelectedInspectorItem("none");
		m_canvas->SetCheckersSelectedInspectorItem("none");
		m_canvas->SetZemepisSelectedInspectorItem("none");
		m_canvas->SetXQuestSelectedInspectorItem("none");
		m_canvas->SetAtomicaSelectedInspectorItem("none");
		m_canvas->SetBoulderSelectedInspectorItem("none");
		m_canvas->SetTapperSelectedInspectorItem("none");
		m_canvas->SetPuzzle3dSelectedInspectorItem("none");
		m_canvas->SetPuzzle2SelectedInspectorItem("none");
		m_canvas->SetMainMenuSelectedInspectorItem("none");
		m_canvas->SetMainMenu2SelectedInspectorItem("none");
		m_canvas->SetGratulaceSelectedInspectorItem("none");
		m_canvas->SetKrizovkaSelectedInspectorItem("none");
		m_canvas->Refresh();
		return;
	}

	wxString name = property->GetName();

	auto extractId = [](const wxString& str) -> long {
		wxString n;
		for (size_t i = 0; i < str.length(); i++) {
			if (str[i] >= '0' && str[i] <= '9') n += str[i];
			else if (!n.IsEmpty()) break;
		}
		long val = -1;
		n.ToLong(&val);
		return val;
		};

	// Memo
	if (name.StartsWith("memo_card_")) {
		long idx = extractId(name);
		if (idx >= 0) m_canvas->SetMemoSelectedInspectorItem("card_" + std::to_string(idx));
		else m_canvas->SetMemoSelectedInspectorItem("none");
	}
	// PACMAN
	else if (name.StartsWith("pac_plr_")) {
		m_canvas->SetPacmanSelectedInspectorItem("player");
	}
	else if (name.StartsWith("pac_cr_")) {
		long idx = extractId(name);
		if (idx >= 0) m_canvas->SetPacmanSelectedInspectorItem("creature_" + std::to_string(idx));
		else m_canvas->SetPacmanSelectedInspectorItem("none");
	}
	else if (name.StartsWith("pac_tp_")) {
		long idx = extractId(name);
		if (idx >= 0) m_canvas->SetPacmanSelectedInspectorItem("teleport_" + std::to_string(idx));
		else m_canvas->SetPacmanSelectedInspectorItem("none");
	}
	// LASER MANIA
	else if (name.StartsWith("laser_plr_")) {
		m_canvas->SetLaserSelectedInspectorItem("player");
	}
	else if (name.StartsWith("laser_cr_")) {
		long idx = extractId(name);
		if (idx >= 0) m_canvas->SetLaserSelectedInspectorItem("creature_" + std::to_string(idx));
		else m_canvas->SetLaserSelectedInspectorItem("none");
	}
	else if (name.StartsWith("laser_tp_")) {
		long idx = extractId(name);
		if (idx >= 0) m_canvas->SetLaserSelectedInspectorItem("teleport_" + std::to_string(idx));
		else m_canvas->SetLaserSelectedInspectorItem("none");
	}
	// BOMBERGIRL
	else if (name.StartsWith("bomber_plr_")) m_canvas->SetBomberSelectedInspectorItem("player");
	else if (name.StartsWith("bomber_cr_")) {
		long idx = extractId(name);
		if (idx >= 0) m_canvas->SetBomberSelectedInspectorItem("creature_" + std::to_string(idx));
		else m_canvas->SetBomberSelectedInspectorItem("none");
	}
	else if (name.StartsWith("bomber_key_")) {
		long idx = extractId(name);
		if (idx >= 0) m_canvas->SetBomberSelectedInspectorItem("key_" + std::to_string(idx));
		else m_canvas->SetBomberSelectedInspectorItem("none");
	}
	// Sokoban
	else if (name.StartsWith("soko_tp_")) {
		long idx = extractId(name);
		if (idx >= 0) m_canvas->SetSokoSelectedInspectorItem("teleport_" + std::to_string(idx));
		else m_canvas->SetSokoSelectedInspectorItem("none");
	}
	// SPINDA
	else if (name.StartsWith("spinda_plr_")) {
		m_canvas->SetSpindaSelectedInspectorItem("player");
	}
	else if (name.StartsWith("spinda_cr_")) {
		long idx = extractId(name);
		if (idx >= 0) m_canvas->SetSpindaSelectedInspectorItem("creature_" + std::to_string(idx));
		else m_canvas->SetSpindaSelectedInspectorItem("none");
	}
	else if (name.StartsWith("spinda_key_")) {
		long idx = extractId(name);
		if (idx >= 0) m_canvas->SetSpindaSelectedInspectorItem("key_" + std::to_string(idx));
		else m_canvas->SetSpindaSelectedInspectorItem("none");
	}
	// PLATFUS
	else if (name.StartsWith("plat_plr_")) {
		m_canvas->SetPlatfusSelectedInspectorItem("player");
	}
	else if (name.StartsWith("plat_cr_")) {
		long idx = extractId(name);
		if (idx >= 0) m_canvas->SetPlatfusSelectedInspectorItem("creature_" + std::to_string(idx));
		else m_canvas->SetPlatfusSelectedInspectorItem("none");
	}
	else if (name.StartsWith("plat_key_")) {
		long idx = extractId(name);
		if (idx >= 0) m_canvas->SetPlatfusSelectedInspectorItem("key_" + std::to_string(idx));
		else m_canvas->SetPlatfusSelectedInspectorItem("none");
	}
	// WORM
	else if (name.StartsWith("worm_plr_")) {
		m_canvas->SetWormSelectedInspectorItem("player");
	}
	// ATOMIX
	else if (name.StartsWith("atomix_mol_")) {
		long idx = extractId(name);
		if (idx >= 0) m_canvas->SetAtomixSelectedInspectorItem("mol_" + std::to_string(idx));
		else m_canvas->SetAtomixSelectedInspectorItem("none");
	}
	// ARK
	else if (name.StartsWith("ark_brk_")) {
		wxString rest = name.Mid(8);
		long x = -1, y = -1;
		if (rest.BeforeFirst('_').ToLong(&x) && rest.AfterFirst('_').ToLong(&y)) {
			m_canvas->SetArkSelectedInspectorItem("brick_" + std::to_string(x) + "_" + std::to_string(y));
		}
	}
	// ENGLISH
	else if (name.StartsWith("eng_lrn_") || name.StartsWith("eng_ex_")) {
		wxString rest = name.StartsWith("eng_lrn_") ? name.Mid(8) : name.Mid(7);
		long cbxId = -1;
		if (rest.ToLong(&cbxId)) {
			m_canvas->SetEnglishSelectedInspectorItem("cbx_" + std::to_string(cbxId));
		}
	}
	// KSICHTY
	else if (name.StartsWith("xichty_part_")) {
		long catIndex;
		name.Mid(12).ToLong(&catIndex);
		m_canvas->SetKsichtyPart((int)catIndex, property->GetValue().GetInteger());
	}
	// QUIXY
	else if (name.StartsWith("qx_b_")) {
		long idx;
		wxString rest = name.Mid(5);
		if (rest.ToLong(&idx)) {
			m_canvas->SetQuixySelectedInspectorItem("qx_b_" + std::to_string(idx));
		}
	}
	// KŘÍŽOVKA
	else if (name.StartsWith("kriz_w_")) {
		wxString idStr = name.Mid(7).BeforeFirst('_');
		long idx;
		if (idStr.ToLong(&idx)) {
			m_canvas->SetKrizovkaSelectedInspectorItem("kr_" + std::to_string(idx));
		}
	}
	else {
		m_canvas->SetPacmanSelectedInspectorItem("none");
		m_canvas->SetLaserSelectedInspectorItem("none");
		m_canvas->SetBomberSelectedInspectorItem("none");
		m_canvas->SetSokoSelectedInspectorItem("none");
		m_canvas->SetSpindaSelectedInspectorItem("none");
		m_canvas->SetPlatfusSelectedInspectorItem("none");
		m_canvas->SetWormSelectedInspectorItem("none");
		m_canvas->SetAtomixSelectedInspectorItem("none");
		m_canvas->SetArkSelectedInspectorItem("none");
		m_canvas->SetEnglishSelectedInspectorItem("none");
		m_canvas->SetGalaoSelectedInspectorItem("none");
		m_canvas->SetFlappySelectedInspectorItem("none");
		m_canvas->SetPexesoSelectedInspectorItem("none");
		m_canvas->SetPoemsSelectedInspectorItem("none");
		m_canvas->SetMemoSelectedInspectorItem("none");
		m_canvas->SetMathSelectedInspectorItem("none");
		m_canvas->SetOmalSelectedInspectorItem("none");
		m_canvas->SetKsichtySelectedInspectorItem("none");
		m_canvas->SetQuixySelectedInspectorItem("none");
		m_canvas->SetKapkySelectedInspectorItem("none");
		m_canvas->SetAstroSelectedInspectorItem("none");
		m_canvas->SetXixitSelectedInspectorItem("none");
		m_canvas->SetQuickmaniaSelectedInspectorItem("none");
		m_canvas->SetKeyKillSelectedInspectorItem("none");
		m_canvas->SetPiskSelectedInspectorItem("none");
		m_canvas->SetCheckersSelectedInspectorItem("none");
		m_canvas->SetZemepisSelectedInspectorItem("none");
		m_canvas->SetXQuestSelectedInspectorItem("none");
		m_canvas->SetAtomicaSelectedInspectorItem("none");
		m_canvas->SetBoulderSelectedInspectorItem("none");
		m_canvas->SetTapperSelectedInspectorItem("none");
		m_canvas->SetPuzzle3dSelectedInspectorItem("none");
		m_canvas->SetPuzzle2SelectedInspectorItem("none");
		m_canvas->SetMainMenuSelectedInspectorItem("none");
		m_canvas->SetMainMenu2SelectedInspectorItem("none");
		m_canvas->SetGratulaceSelectedInspectorItem("none");
		m_canvas->SetKrizovkaSelectedInspectorItem("none");
	}

	m_canvas->Refresh();
}

// Forwards content browser thumbnail clicks to whichever minigame sub-editor is currently active.
void RomEditor::OnListItemSelected(long itemIndex) {
	// EXE-driven minigames editor
	if (m_exeMinigameEditor && m_exeMinigameEditor->IsActive()) {
		m_exeMinigameEditor->OnContentBrowserItemSelected(itemIndex);
		return;
	}

	// Assembly 0 editor
	if (m_mga0Editor && m_mga0Editor->IsActive()) {
		m_mga0Editor->OnContentBrowserItemSelected(itemIndex);
		return;
	}

	// Assembly 1 editor
	if (m_mga1Editor && m_mga1Editor->IsActive()) {
		m_mga1Editor->OnContentBrowserItemSelected(itemIndex);
		return;
	}

	// Assembly 2 editor
	if (m_mga2Editor && m_mga2Editor->IsActive()) {
		m_mga2Editor->OnContentBrowserItemSelected(itemIndex);
		return;
	}

	// Assembly 3 editor
	if (m_mga3Editor && m_mga3Editor->IsActive()) {
		m_mga3Editor->OnContentBrowserItemSelected(itemIndex);
		return;
	}

	// Atomix editor
	if (m_atomixEditor && m_atomixEditor->IsActive()) {
		m_atomixEditor->OnContentBrowserItemSelected(itemIndex);
		return;
	}

	// Loco editor
	if (m_locoEditor && m_locoEditor->IsActive()) {
		m_locoEditor->OnContentBrowserItemSelected(itemIndex);
		return;
	}

	// Ugh editor
	if (m_ughEditor && m_ughEditor->IsActive()) {
		m_ughEditor->OnContentBrowserItemSelected(itemIndex);
		return;
	}

	// Boulder editor
	if (m_boulderEditor && m_boulderEditor->IsActive()) {
		m_boulderEditor->OnContentBrowserItemSelected(itemIndex);
		return;
	}

	// Ark editor
	if (m_arkEditor && m_arkEditor->IsActive()) {
		m_arkEditor->OnContentBrowserItemSelected(itemIndex);
		return;
	}

	// Quixy editor
	if (m_quixyEditor && m_quixyEditor->IsActive()) {
		m_quixyEditor->OnContentBrowserItemSelected(itemIndex);
		return;
	}

	// Puzzle 2 editor
	if (m_puzzle2Editor && m_puzzle2Editor->IsActive()) {
		m_puzzle2Editor->OnContentBrowserItemSelected(itemIndex);
		return;
	}

	// Puzzle 3D editor
	if (m_puzzle3dEditor && m_puzzle3dEditor->IsActive()) {
		m_puzzle3dEditor->OnContentBrowserItemSelected(itemIndex);
		return;
	}

	// Krizovka editor
	if (m_krizovkaEditor && m_krizovkaEditor->IsActive()) {
		m_krizovkaEditor->OnContentBrowserItemSelected(itemIndex);
		return;
	}
}

void RomEditor::SaveSprChanges(const std::string& sprFile) {
	for (const auto& pair : m_sprCustomNames) {
		m_projectManager->SaveSpriteName(sprFile, pair.first, pair.second);
	}
	m_sprCustomNames.clear();
}

// Silently saves all dirty minigame sub-editors, the .rom binary file (if modified), and custom sprite names.
bool RomEditor::SilentSave() {
	if (!IsDirty()) return true;

	bool success = true;

	// Exe driven games editor
	if (m_exeMinigameEditor && m_exeMinigameEditor->IsDirty()) {
		if (!m_exeMinigameEditor->SilentSave()) success = false;
	}

	// Assembly 0 editor
	if (m_mga0Editor && m_mga0Editor->IsDirty()) {
		if (!m_mga0Editor->SilentSave()) success = false;
	}

	// Assembly 1 editor
	if (m_mga1Editor && m_mga1Editor->IsDirty()) {
		if (!m_mga1Editor->SilentSave()) success = false;
	}

	// Assembly 2 editor
	if (m_mga2Editor && m_mga2Editor->IsDirty()) {
		if (!m_mga2Editor->SilentSave()) success = false;
	}

	// Assembly 3 editor
	if (m_mga3Editor && m_mga3Editor->IsDirty()) {
		if (!m_mga3Editor->SilentSave()) success = false;
	}

	// Atomix editor
	if (m_atomixEditor && m_atomixEditor->IsDirty()) {
		if (!m_atomixEditor->SilentSave()) success = false;
	}

	// Loco editor
	if (m_locoEditor && m_locoEditor->IsDirty()) {
		if (!m_locoEditor->SilentSave()) success = false;
	}

	// Ugh editor
	if (m_ughEditor && m_ughEditor->IsDirty()) {
		if (!m_ughEditor->SilentSave()) success = false;
	}

	// Boulder editor
	if (m_boulderEditor && m_boulderEditor->IsDirty()) {
		if (!m_boulderEditor->SilentSave()) success = false;
	}

	// Ark editor
	if (m_arkEditor && m_arkEditor->IsDirty()) {
		if (!m_arkEditor->SilentSave()) success = false;
	}

	// Quixy editor
	if (m_quixyEditor && m_quixyEditor->IsDirty()) {
		if (!m_quixyEditor->SilentSave()) success = false;
	}

	// Astro editor
	if (m_astroEditor && m_astroEditor->IsDirty()) {
		if (!m_astroEditor->SilentSave()) success = false;
	}

	// xQuest editor
	if (m_xquestEditor && m_xquestEditor->IsDirty()) {
		if (!m_xquestEditor->SilentSave()) success = false;
	}

	// Tapper editor
	if (m_tapperEditor && m_tapperEditor->IsDirty()) {
		if (!m_tapperEditor->SilentSave()) success = false;
	}

	// Quickmania editor
	if (m_quickmaniaEditor && m_quickmaniaEditor->IsDirty()) {
		if (!m_quickmaniaEditor->SilentSave()) success = false;
	}

	// Math editor
	if (m_mathEditor && m_mathEditor->IsDirty()) {
		if (!m_mathEditor->SilentSave()) success = false;
	}

	// Poems editor
	if (m_poemsEditor && m_poemsEditor->IsDirty()) {
		if (!m_poemsEditor->SilentSave()) success = false;
	}

	// Zemepis editor
	if (m_zemepisEditor && m_zemepisEditor->IsDirty()) {
		if (!m_zemepisEditor->SilentSave()) success = false;
	}

	// Omal editor
	if (m_omalEditor && m_omalEditor->IsDirty()) {
		if (!m_omalEditor->SilentSave()) success = false;
	}

	// Ksichty editor
	if (m_ksichtyEditor && m_ksichtyEditor->IsDirty()) {
		if (!m_ksichtyEditor->SilentSave()) success = false;
	}

	// Pexeso editor
	if (m_pexesoEditor && m_pexesoEditor->IsDirty()) {
		if (!m_pexesoEditor->SilentSave()) success = false;
	}

	// Puzzle editor
	if (m_puzzleEditor && m_puzzleEditor->IsDirty()) {
		if (!m_puzzleEditor->SilentSave()) success = false;
	}

	// Puzzle2 editor
	if (m_puzzle2Editor && m_puzzle2Editor->IsDirty()) {
		if (!m_puzzle2Editor->SilentSave()) success = false;
	}

	// Puzzle3d editor
	if (m_puzzle3dEditor && m_puzzle3dEditor->IsDirty()) {
		if (!m_puzzle3dEditor->SilentSave()) success = false;
	}

	// Krizovka editor
	if (m_krizovkaEditor && m_krizovkaEditor->IsDirty()) {
		if (!m_krizovkaEditor->SilentSave()) success = false;
	}

	// English editor
	if (m_englishEditor && m_englishEditor->IsDirty()) {
		if (!m_englishEditor->SilentSave()) success = false;
	}

	// MainMenu editor
	if (m_mainMenuEditor && m_mainMenuEditor->IsDirty()) {
		if (!m_mainMenuEditor->SilentSave()) success = false;
	}

	// MainMenu2 editor
	if (m_mainMenu2Editor && m_mainMenu2Editor->IsDirty()) {
		if (!m_mainMenu2Editor->SilentSave()) success = false;
	}

	// Gratulace editor
	if (m_gratulaceEditor && m_gratulaceEditor->IsDirty()) {
		if (!m_gratulaceEditor->SilentSave()) success = false;
	}

	if (m_isDirty) {
		std::filesystem::path savePath = m_projectManager->GetEditedFilePath(m_relativePath);
		if (RomEncoder::Encode(m_canvas->GetLayerData(), savePath)) {
			m_projectManager->SaveRomModification(m_relativePath, "1");
			m_isDirty = false;
		}
		else {
			success = false;
		}
	}

	if (HasUnsavedSprChanges()) {
		SaveSprChanges(m_relativePath);
	}

	if (success && m_editorTitle) {
		wxString title = m_editorTitle->GetLabel();
		if (title.EndsWith(" *")) m_editorTitle->SetLabel(title.Left(title.Length() - 2));
	}

	return success;
}

// Delegates Save() to the active minigame sub-editor, or saves the .rom file with user confirmation.
bool RomEditor::Save() {
	// Exe driven games editor
	if (m_exeMinigameEditor && m_exeMinigameEditor->IsActive()) {
		return m_exeMinigameEditor->Save();
	}

	// Assembly 0 editor
	if (m_mga0Editor && m_mga0Editor->IsActive()) {
		return m_mga0Editor->Save();
	}

	// Assembly 1 editor
	if (m_mga1Editor && m_mga1Editor->IsActive()) {
		return m_mga1Editor->Save();
	}

	// Assembly 2 editor
	if (m_mga2Editor && m_mga2Editor->IsActive()) {
		return m_mga2Editor->Save();
	}

	// Assembly 3 editor
	if (m_mga3Editor && m_mga3Editor->IsActive()) {
		return m_mga3Editor->Save();
	}

	// Atomix editor
	if (m_atomixEditor && m_atomixEditor->IsActive()) {
		return m_atomixEditor->Save();
	}

	// Loco editor
	if (m_locoEditor && m_locoEditor->IsActive()) {
		return m_locoEditor->Save();
	}

	// Ugh editor
	if (m_ughEditor && m_ughEditor->IsActive()) {
		return m_ughEditor->Save();
	}

	// Boulder editor
	if (m_boulderEditor && m_boulderEditor->IsActive()) {
		return m_boulderEditor->Save();
	}

	// Ark editor
	if (m_arkEditor && m_arkEditor->IsActive()) {
		return m_arkEditor->Save();
	}

	// Quixy editor
	if (m_quixyEditor && m_quixyEditor->IsActive()) {
		return m_quixyEditor->Save();
	}

	// Astro editor
	if (m_astroEditor && m_astroEditor->IsActive()) {
		return m_astroEditor->Save();
	}

	// xQuest editor
	if (m_xquestEditor && m_xquestEditor->IsActive()) {
		return m_xquestEditor->Save();
	}

	// Tapper editor
	if (m_tapperEditor && m_tapperEditor->IsActive()) {
		return m_tapperEditor->Save();
	}

	// Quickmania editor
	if (m_quickmaniaEditor && m_quickmaniaEditor->IsActive()) {
		return m_quickmaniaEditor->Save();
	}

	// Math editor
	if (m_mathEditor && m_mathEditor->IsActive()) {
		return m_mathEditor->Save();
	}

	// Poems editor
	if (m_poemsEditor && m_poemsEditor->IsActive()) {
		return m_poemsEditor->Save();
	}

	// Zemepis editor
	if (m_zemepisEditor && m_zemepisEditor->IsActive()) {
		return m_zemepisEditor->Save();
	}

	// Omal editor
	if (m_omalEditor && m_omalEditor->IsActive()) {
		return m_omalEditor->Save();
	}

	// Ksichty editor
	if (m_ksichtyEditor && m_ksichtyEditor->IsActive()) {
		return m_ksichtyEditor->Save();
	}

	// Pexeso editor
	if (m_pexesoEditor && m_pexesoEditor->IsActive()) {
		return m_pexesoEditor->Save();
	}

	// Puzzle editor
	if (m_puzzleEditor && m_puzzleEditor->IsActive()) {
		return m_puzzleEditor->Save();
	}

	// Puzzle2 editor
	if (m_puzzle2Editor && m_puzzle2Editor->IsActive()) {
		return m_puzzle2Editor->Save();
	}

	// Puzzle3d editor
	if (m_puzzle3dEditor && m_puzzle3dEditor->IsActive()) {
		return m_puzzle3dEditor->Save();
	}

	// Krizovka editor
	if (m_krizovkaEditor && m_krizovkaEditor->IsActive()) {
		return m_krizovkaEditor->Save();
	}

	// English editor
	if (m_englishEditor && m_englishEditor->IsActive()) {
		return m_englishEditor->Save();
	}

	// MainMenu editor
	if (m_mainMenuEditor && m_mainMenuEditor->IsActive()) {
		return m_mainMenuEditor->Save();
	}

	// MainMenu2 editor
	if (m_mainMenu2Editor && m_mainMenu2Editor->IsActive()) {
		return m_mainMenu2Editor->Save();
	}

	// Gratulace editor
	if (m_gratulaceEditor && m_gratulaceEditor->IsActive()) {
		return m_gratulaceEditor->Save();
	}

	if (!IsDirty()) {
		wxMessageBox(L"Nejsou k dispozici žádné neuložené změny.", L"Info", wxOK | wxICON_INFORMATION);
		return true;
	}

	if (SilentSave()) {
		if (m_statusBar) m_statusBar->SetStatusText(L"ROM soubor byl úspěšně uložen do složky Edited.");
		wxMessageBox(L"Změny v ROM byly úspěšně uloženy!", L"Uloženo", wxOK | wxICON_INFORMATION);
		return true;
	}

	wxMessageBox(L"Chyba při zápisu souboru .rom!", L"Chyba uložení", wxOK | wxICON_ERROR);
	return false;
}

// Exits Edit Mode, deletes the Edited .rom file and DB record, clears undo history, and reloads the original file.
void RomEditor::RevertChanges() {
	if (m_relativePath.empty() || !m_projectManager) return;
	int answer = wxMessageBox(
		L"Opravdu chcete obnovit původní ROM kompozici a zahodit všechny úpravy?",
		L"Obnova", wxYES_NO | wxICON_WARNING
	);
	if (answer == wxYES) {
		if (m_canvas && m_canvas->IsEditMode()) {
			OnAction(EditorAction::ToggleEditMode);
		}

		m_projectManager->ClearRomModifications(m_relativePath);
		std::filesystem::path editedPath = m_projectManager->GetEditedFilePath(m_relativePath);
		if (std::filesystem::exists(editedPath)) std::filesystem::remove(editedPath);

		GlobalHistory::GetInstance().ClearHistory();
		LoadFile(m_relativePath, m_projectManager->GetCurrentProject().projectRoot / "Edit");

		if (m_pg) {
			m_pg->Clear();
			BuildPropertyGrid(m_pg);
		}

		wxMessageBox(L"Soubor byl úspěšně obnoven a záznam v DB smazán.", L"Obnoveno", wxOK | wxICON_INFORMATION);
	}
}
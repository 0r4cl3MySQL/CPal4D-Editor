#pragma once

#include "MiniGameAssembly3ToolsPage.h"
#include "RomCanvas.h"
#include "ProjectManager.h"
#include <wx/listctrl.h>
#include <wx/statusbr.h>
#include <filesystem>
#include <functional>
#include <vector>
#include <map>
#include <array>

/// Identifies which Assembly 3 game engine variant is currently active.
enum class Mga3GameType {
	None,
	Laser,
	Soko,
	Worm
};

/// Single palette entry displayed in the Assembly 3 Content Browser.
struct Mga3PaletteItem {
	int layer;       // 0 = Ground (lineXX), 1 = Ontop (ontopXX), 2 = Entity
	char iniChar;    // Character written to INI
	int gfxFrame;    // Frame index in mainGfx / ontopGfx / creatureGfx
	wxString label;
};

/// Active ontop entity discovered on the current level grid (e.g. target, button, AND gate, door).
struct Mga3ActiveEntityItem {
	int x = 0;
	int y = 0;
	char ontopChar = '0';
	int tileId = -1;
	int fx = -1;
	int triggerRank = -1; // >= 0 if this entity owns an ontop_data2_X link slot
	wxString label;
};

/// Undo/redo snapshot of a single Assembly 3 level's grid, links, player spawn, and timer.
struct Mga3LevelSnapshot {
	std::map<int, std::string> lines;
	std::map<int, std::string> ontop;
	std::map<int, std::pair<int, int>> links;
	int plrX = 0;
	int plrY = 0;
	int plrDir = 3;
	int timeMs = 60000;
};

/// Interactive editor controller for Assembly 3 minigames (Laser, Soko, and Worm: tiles, entities, and logic links).
class MiniGameAssembly3Editor {
public:
	MiniGameAssembly3Editor(RomCanvas* canvas, ProjectManager* pm, wxListCtrl* browser,
		wxStatusBar* statusBar, wxStaticText* title, wxScrolledWindow* toolsContainer);
	~MiniGameAssembly3Editor();

	/// Activates the Assembly 3 tools panel and detects the active game variant.
	void EnterEditMode();
	/// Deactivates the editor and restores standard ROM preview controls.
	void ExitEditMode();
	bool IsActive() const { return m_isActive; }
	bool IsDirty() const { return m_isDirty || m_medalsDirty; }

	/// Saves modified Laser/Soko/Worm INI data and medals with user feedback.
	bool Save();
	/// Saves modified Laser/Soko/Worm INI data and medals without confirmation dialogs.
	bool SilentSave();
	/// Discards all edits and reloads the original level file.
	void RevertChanges();

	/// Updates the active tile or ontop brush when an item is clicked in the Content Browser.
	void OnContentBrowserItemSelected(long itemIndex);

	/// Sets the active toolbar mode (0=Select, 1=Brush, 2=Erase, 3=Fill, 4=Rect, 5=Eyedropper,
	/// 6=PlaceEntity, 7=LinkObjects, 8=LinkEntity, 9=LinkAnds).
	void SetToolMode(int mode);
	void SelectTool(int mode) { SetToolMode(mode); }
	/// Toggles interactive logic link authoring mode (L).
	void ToggleLinkObjectsTool();
	/// Toggles sub-link modes for entity (T) or AND-gate (A) connections.
	void ToggleSubLinkMode(int subMode);
	bool AreSubLinkToolsEnabled() const { return m_subLinkToolsEnabled; }

	void ToggleGrid();
	void ToggleSnap();

	std::function<void()> cb_OnExitMinigameEdit;
	std::function<void()> cb_OnRebuildPropertyGrid;

private:
	RomCanvas* m_canvas = nullptr;
	ProjectManager* m_projectManager = nullptr;
	wxListCtrl* m_contentBrowser = nullptr;
	wxStatusBar* m_statusBar = nullptr;
	wxStaticText* m_editorTitle = nullptr;
	wxScrolledWindow* m_toolsContainer = nullptr;
	P_MiniGameAssembly3Panel* m_panel = nullptr;

	bool m_isActive = false;
	bool m_isDirty = false;
	bool m_medalsDirty = false;
	bool m_isUpdatingUI = false;
	bool m_isDraggingPlayer = false;

	std::array<int, 3> m_medalsAfter = { 5, 10, 15 };
	std::map<wxString, bool> m_pgExpandStates;

	Mga3GameType m_gameType = Mga3GameType::None;
	std::string m_minigameName;
	int m_currentLevel = 1;
	int m_activeLayer = 0; // 0=Ground, 1=Ontop, 2=Entities, 3=Links
	int m_lastPopulatedBrowserLayer = -1;
	int m_lastNormalLayer = 0;
	int m_lastNormalTool = 1;
	char m_selectedGroundChar = '1';
	char m_selectedOntopChar = '1';

	// Active entities and link-authoring state
	std::vector<Mga3ActiveEntityItem> m_activeEntities;
	int m_selectedEntityIdx = 0;
	int m_linkConnectionMode = 0; // Soko: 0=Target->Door/Laser, 1=Target->AND, 2=AND->Door/Laser | Laser: 0=Target->Door, 1=Button->Mirror
	bool m_subLinkToolsEnabled = false;
	std::vector<wxPoint> m_linkListCoords;

	bool m_isDrawingLink = false;
	wxPoint m_linkSourceCell = wxPoint(-1, -1);
	int m_linkSourceTriggerRank = -1;

	wxPoint m_dragStartCell = wxPoint(-1, -1);
	Mga3LevelSnapshot m_strokeBeforeSnapshot;
	bool m_hasStrokeSnapshot = false;

	std::vector<Mga3PaletteItem> m_paletteItems;

	void BindEvents();
	void DetectActiveGame();
	void SanitizeCorruptedMapChars();
	void RefreshUI();
	void PopulateLevelChoice();
	void PopulateMusicChoice();
	void LoadMedalsFromCdromekIni();
	bool SaveMedalsToCdromekIni();
	void PopulateMedalsUI();
	void PopulateEmbeddedPropertyGrid();
	void OnEmbeddedPropertyChanged(wxPropertyGridEvent& event);
	void PopulateContentBrowser();
	void SyncContentBrowserSelection();
	void PopulateEntitiesUI();
	void PopulateLinksUI();
	void RefreshLinkPointsListBox();
	void MarkDirty();
	void UpdateTitleDirtyState();
	void CancelLinkDrawing();
	void SetActiveSelectedInspectorItem(const std::string& item);

	bool IsValidSokoFloor(int gX, int gY);
	bool IsValidSokoWall(int gX, int gY);
	bool IsAndBlockChar(char ontopChar) const;
	bool CanPlaceSokoOntopAt(char ontopChar, int gX, int gY, wxString* outReason = nullptr);
	int FindActiveEntityAt(int gX, int gY) const;
	bool ValidateLinkSource(const Mga3ActiveEntityItem& src, wxString& outErr) const;
	bool ValidateLinkDestination(const Mga3ActiveEntityItem& src, int dstX, int dstY, wxString& outErr);

	Mga3LevelSnapshot CaptureSnapshot();
	void RestoreSnapshot(const Mga3LevelSnapshot& snap);
	void PushHistoryCommand(const std::string& description, const Mga3LevelSnapshot& beforeSnap, const Mga3LevelSnapshot& afterSnap);

	std::map<int, std::string>* GetActiveLinesMap();
	std::map<int, std::string>* GetActiveOntopMap();
	std::map<int, std::pair<int, int>>* GetActiveLinksMap();
	std::map<std::string, std::string>* GetActiveExtraParamsMap();
	std::string GetActiveMusic() const;
	void SetActiveMusic(const std::string& musicPath);
	int GetActiveLevelTime() const;
	void SetActiveLevelTime(int timeMs);
	void GetActivePlayerInfo(int& x, int& y, int& dir) const;
	void SetActivePlayerInfo(int x, int y, int dir);

	void OnCanvasAction(int gX, int gY, float worldX, float worldY, bool isRightClick, bool isDrag);
	void OnCanvasMouseUp(int gX, int gY, float worldX, float worldY);

	char GetCellChar(int layer, int gX, int gY);
	void SetCellChar(int layer, int gX, int gY, char ch);
	void PaintBrushAt(int gX, int gY, bool erase);
	void PaintRectAt(int x1, int y1, int x2, int y2);
	void FloodFillAt(int layer, int startX, int startY, char replacementChar);
	void ApplyAutoEdgesAround(int cx, int cy, int w, int h);
	void RecomputeWallShadowsAndLights();

	bool IsTriggerOntopChar(char ontopChar) const;
	std::map<std::pair<int, int>, std::pair<int, int>> CaptureCoordinateLinks();
	void RebuildSequentialLinksFromCoords(const std::map<std::pair<int, int>, std::pair<int, int>>& coordLinks);
};

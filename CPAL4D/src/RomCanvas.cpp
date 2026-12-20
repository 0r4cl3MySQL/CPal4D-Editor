#include "RomCanvas.h"
#include "GfxDecoder.h"
#include "SprDecoder.h"
#include <wx/dcclient.h>
#include <wx/dcbuffer.h>
#include <wx/graphics.h>
#include <fstream>
#include <algorithm>
#include <iomanip>
#include <cmath>
#include "MinigameUtils.h"

extern wxString PidGetCharacterName(int type);

// Initializes the ROM composite viewport and binds paint, camera, and mouse handlers.
RomCanvas::RomCanvas(wxWindow* parent)
	: wxPanel(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxFULL_REPAINT_ON_RESIZE) {
	SetBackgroundStyle(wxBG_STYLE_PAINT);
	Bind(wxEVT_PAINT, &RomCanvas::OnPaint, this);
	Bind(wxEVT_SIZE, &RomCanvas::OnSize, this);
	Bind(wxEVT_MOUSEWHEEL, &RomCanvas::OnMouseWheel, this);
	Bind(wxEVT_MOTION, &RomCanvas::OnMouseDrag, this);
	Bind(wxEVT_LEFT_DOWN, &RomCanvas::OnMouseLeftDown, this);
	Bind(wxEVT_LEFT_UP, &RomCanvas::OnMouseLeftUp, this);
	Bind(wxEVT_RIGHT_DOWN, &RomCanvas::OnMouseRightDown, this);
	Bind(wxEVT_RIGHT_UP, &RomCanvas::OnMouseRightUp, this);
}

RomCanvas::~RomCanvas() {}

// Resets all room sub-layer scenes, sprite/GFX caches, camera state, and every embedded minigame module.
void RomCanvas::ClearCanvas() {
	if (!m_isLoaded && m_sceneSprites.empty() && m_cbxScene.polygons.empty()) return;
	m_romScene = RomScene(); m_ansScene = AnsScene(); m_layScene = LayScene(); m_cbxScene = CbxScene(); m_pthScene = PthScene(); m_fltScene = FltScene(); m_txfScene = TxfScene();
	m_sceneSprites.clear(); m_decodedGfx.clear(); m_pidMap.clear();
	m_availableBackgrounds.clear(); m_availableBackgroundNames.clear(); m_currentBackgroundIndex = -1;
	m_customBackground = wxNullBitmap; m_useWhiteBackground = false;
	m_zoom = 1.0f; m_camX = 0; m_camY = 0; m_roomWidth = 800; m_roomHeight = 600;
	m_isLoaded = false; m_needsAutoFit = false;
	m_cameraTestEnabled = false; m_testCamX = 0; m_testCamY = 0; m_isDraggingTestCam = false;

	// Reset all minigame modules
	m_loco = LocoModule(); m_puzzle = PuzzleModule(); m_memo = MemoModule(); m_ugh = UghModule(); m_pac = PacmanModule();
	m_laser = LaserModule(); m_bomber = BomberModule(); m_soko = SokoModule(); m_spinda = SpindaModule(); m_platfus = PlatfusModule();
	m_worm = WormModule(); m_atomix = AtomixModule(); m_ark = ArkModule(); m_english = EnglishModule(); m_galao = GalaoModule(); m_flappy = FlappyModule();
	m_pexeso = PexesoModule(); m_poems = PoemsModule(); m_math = MathModule(); m_omal = OmalModule(); m_ksichty = KsichtyModule();  m_quixy = QuixyModule();
	m_kapky = KapkyModule(); m_astro = AstroModule(); m_xixit = XixitModule(); m_quickmania = QuickmaniaModule(); m_keykill = KeyKillModule();
	m_pisk = PiskModule(); m_checkers = CheckersModule(); m_zemepis = ZemepisModule(); m_xquest = XQuestModule(); m_atomica = AtomicaModule();
	m_boulder = BoulderModule(); m_tapper = TapperModule(); m_puzzle3d = Puzzle3dModule(); m_puzzle2 = Puzzle2Module();
	m_mainMenu = MainMenuModule(); m_mainMenu2 = MainMenu2Module(); m_gratulace = GratulaceModule(); m_krizovka = KrizovkaModule();

	if (!IsBeingDeleted()) Refresh();
}

// Returns the LAY layer index whose thresholdId equals spriteZ exactly, or -1 if none matches.
int RomCanvas::FindExactLayerIndex(int spriteZ) const {
	for (size_t i = 0; i < m_layScene.layers.size(); ++i) {
		if (m_layScene.layers[i].thresholdId == spriteZ) {
			return static_cast<int>(i);
		}
	}
	return -1;
}

void RomCanvas::SetCustomBackground(const wxBitmap& bmp) { m_customBackground = bmp; m_needsAutoFit = true; AutoFit(); Refresh(); }
void RomCanvas::SetWhiteBackground(bool enable) { m_useWhiteBackground = enable; Refresh(); }
void RomCanvas::SetBackgroundIndex(int index) {
	if (index >= 0 && index < m_availableBackgrounds.size())
	{
		m_currentBackgroundIndex = index; m_roomWidth = m_availableBackgrounds[index].GetWidth();
		m_roomHeight = m_availableBackgrounds[index].GetHeight(); Refresh();
	}
}

// Fits and centers the active room (or custom/UGH backdrop) within the viewport.
void RomCanvas::AutoFit() {
	if (!m_isLoaded) return;
	wxSize size = GetClientSize();
	if (size.GetWidth() < 100 || size.GetHeight() < 100) return;
	m_needsAutoFit = false;

	float targetW = (float)m_roomWidth, targetH = (float)m_roomHeight;
	if (m_customBackground.IsOk()) { targetW = (float)m_customBackground.GetWidth(); targetH = (float)m_customBackground.GetHeight(); }
	if (m_ugh.config.isUgh && m_ugh.backBmp.IsOk()) { targetW = (float)m_ugh.backBmp.GetWidth(); targetH = (float)m_ugh.backBmp.GetHeight(); }

	float zoomX = (float)size.GetWidth() / targetW;
	float zoomY = (float)size.GetHeight() / targetH;
	m_zoom = std::min(zoomX, zoomY) * 0.95f;
	if (m_zoom < 0.1f) m_zoom = 0.1f;
	if (m_zoom > 5.0f) m_zoom = 5.0f;
	m_camX = ((float)size.GetWidth() / m_zoom - targetW) / 2.0f;
	m_camY = ((float)size.GetHeight() / m_zoom - targetH) / 2.0f;
	Refresh();
}

// Centers the viewport on (worldX, worldY) at targetZoom.
void RomCanvas::FocusOnPoint(float worldX, float worldY, float targetZoom) {
	wxSize size = GetClientSize();
	if (size.GetWidth() < 50 || size.GetHeight() < 50) return;
	if (targetZoom > 0.0f) {
		m_zoom = std::clamp(targetZoom, 0.1f, 5.0f);
	}
	m_camX = (size.GetWidth() / (2.0f * m_zoom)) - worldX;
	m_camY = (size.GetHeight() / (2.0f * m_zoom)) - worldY;
	Refresh(false);
}

// Centers the camera on the active minigame's player spawn coordinates, falling back to AutoFit.
void RomCanvas::FocusOnActiveMinigamePlayer() {
	if (m_spinda.config.isSpinda && m_spinda.config.levels.count(m_spinda.selectedLevel)) {
		const auto& lvl = m_spinda.config.levels.at(m_spinda.selectedLevel);
		FocusOnPoint((float)lvl.plrX, (float)lvl.plrY, 1.0f);
		return;
	}
	if (m_platfus.config.isPlatfus && m_platfus.config.levels.count(m_platfus.selectedLevel)) {
		const auto& lvl = m_platfus.config.levels.at(m_platfus.selectedLevel);
		FocusOnPoint((float)lvl.plrX, (float)lvl.plrY, 1.0f);
		return;
	}
	if (m_bomber.config.isBomber && m_bomber.config.levels.count(m_bomber.selectedLevel)) {
		const auto& lvl = m_bomber.config.levels.at(m_bomber.selectedLevel);
		FocusOnPoint((float)lvl.plrX, (float)lvl.plrY, 1.0f);
		return;
	}
	if (m_laser.config.isLaser && m_laser.config.levels.count(m_laser.selectedLevel)) {
		const auto& lvl = m_laser.config.levels.at(m_laser.selectedLevel);
		FocusOnPoint((float)lvl.plrX, (float)lvl.plrY, 1.0f);
		return;
	}
	if (m_soko.config.isSoko && m_soko.config.levels.count(m_soko.selectedLevel)) {
		const auto& lvl = m_soko.config.levels.at(m_soko.selectedLevel);
		FocusOnPoint((float)lvl.plrX, (float)lvl.plrY, 1.0f);
		return;
	}
	if (m_pac.config.isCustomBlud && m_pac.config.levels.count(m_pac.selectedLevel)) {
		const auto& lvl = m_pac.config.levels.at(m_pac.selectedLevel);
		FocusOnPoint((float)lvl.plrX, (float)lvl.plrY, 1.0f);
		return;
	}
	AutoFit();
}

std::filesystem::path RomCanvas::ResolvePath(const std::string& internalPath) { return ResolveRomAssetPath(internalPath, m_editRoot); }

// Decodes a .rom file and all referenced sub-layers (SPR, LAY, CBX, PTH, ANS, FLT, texts.txf),
// then scans and auto-selects any matching minigame variant for non-adventure rooms.
bool RomCanvas::LoadRomFile(const std::string& filepath, const std::filesystem::path& editRoot, const std::string& cdrIssue, bool isRomanian) {
	ClearCanvas();
	m_editRoot = editRoot;

	std::string lowerPath = filepath;
	std::transform(lowerPath.begin(), lowerPath.end(), lowerPath.begin(), ::tolower);

	// Restore all layer visibility toggles when opening an adventure room under adv/
	if (lowerPath.find("\\adv\\") != std::string::npos || lowerPath.find("/adv/") != std::string::npos) {
		m_showBck = true;
		m_showLay = true;
		m_showSpr = true;
		m_showCbx = true;
		m_showPth = true;
		m_showAns = true;
		m_showFlt = true;
	}

	m_romScene = RomDecoder::Decode(filepath);
	m_cdrIssue = cdrIssue;

	m_zoom = 1.0f;
	LoadSpriteGraphics();
	m_cbxScene = CbxDecoder::Decode(ResolvePath(m_romScene.cbxPath));
	m_pthScene = PthDecoder::Decode(ResolvePath(m_romScene.pthPath));
	ParseFilters();

	// Load global texts.txf for minigame/English string lookups
	m_txfScene = TxfScene();
	std::filesystem::path txfPath = ResolvePath("texts.txf");
	if (std::filesystem::exists(txfPath)) {
		m_txfScene = TxfDecoder::Decode(txfPath.string(), isRomanian);
	}

	std::string romStemName = std::filesystem::path(filepath).stem().string();
	std::transform(romStemName.begin(), romStemName.end(), romStemName.begin(), ::tolower);

	// Probe whether this ROM hosts an English lesson or a known minigame
	EnglishConfig checkEng = EnglishDecoder::Decode(romStemName, editRoot);

	bool isKnownHost = (romStemName == "blud" || romStemName == "atomix" || romStemName == "ark" || romStemName == "galao" ||
		romStemName == "flappy" || romStemName.find("pexeso") != std::string::npos || romStemName.find("poems") == 0 ||
		romStemName.find("puzzle") == 0 || romStemName.find("skladacka") == 0 ||
		romStemName.find("ugh") == 0 || romStemName.find("loco") == 0 ||
		romStemName.find("mem") == 0 || romStemName.find("math") == 0 || romStemName.find("omal") == 0 ||
		romStemName.find("xichty") == 0 || romStemName.find("ksichty") == 0 || romStemName.find("quixy") == 0 || romStemName.find("kapky") == 0 ||
		romStemName.find("astro") == 0 || romStemName.find("xixit") == 0 || romStemName.find("banditi") == 0 || romStemName.find("banditti") == 0 ||
		romStemName.find("quickmania") == 0 || romStemName == "inter" || (romStemName.size() >= 2 && romStemName[0] == 'q' && isdigit(romStemName[1])) ||
		romStemName.find("pisar") == 0 || romStemName.find("keykill") == 0 || romStemName.find("pisk") == 0 || romStemName.find("dama") == 0 ||
		romStemName.find("checkers") == 0 || romStemName.find("zemepis") == 0 || romStemName.find("xquest") == 0 || romStemName.find("atomica") == 0 ||
		romStemName.find("boulder") == 0 || romStemName.find("tapper") == 0 || romStemName.find("puzzle_3d") == 0 || romStemName.find("puzzle3d") == 0 ||
		romStemName.find("puzzle2") == 0 || romStemName.find("mainmenu") == 0 || romStemName.find("mainmenu2") == 0 || romStemName.find("gratulace") == 0 ||
		romStemName.find("krizovka") == 0);

	bool isAdv = (lowerPath.find("\\adv\\") != std::string::npos || lowerPath.find("/adv/") != std::string::npos ||
		lowerPath.find("adv\\") == 0 || lowerPath.find("adv/") == 0);

	bool isPuzzle2Subfolder = (lowerPath.find("\\puzzle2\\") != std::string::npos || lowerPath.find("/puzzle2/") != std::string::npos)
		&& romStemName != "puzzle2" && romStemName != "puzzle_2";

	bool isPuzzle3dFolder = (lowerPath.find("\\puzzle3d\\") != std::string::npos || lowerPath.find("/puzzle3d/") != std::string::npos ||
		lowerPath.find("\\puzzle_3d\\") != std::string::npos || lowerPath.find("/puzzle_3d/") != std::string::npos);
	if (isPuzzle3dFolder) {
		isKnownHost = true;
		romStemName = "puzzle_3d";
	}

	if (isPuzzle2Subfolder) {
		m_minigameVariants.clear();
		m_minigameVariants.push_back({ "--- Podúroveň Puzzle 2 (Otevři hlavní puzzle2.rom) ---", true, MinigameType::None });
		SetSelectedMazeIndex(0);
		return true;
	}

	if (!isAdv && (isKnownHost || checkEng.isEnglish)) {
		ScanMazeVariants(editRoot, cdrIssue, romStemName);

		// Auto-select the matching variant for standalone minigame ROMs (blud stays on default)
		if (romStemName != "blud" && m_minigameVariants.size() >= 2) {
			int targetIndex = 1;
			for (size_t i = 1; i < m_minigameVariants.size(); ++i) {
				if (m_minigameVariants[i].name == romStemName) { targetIndex = (int)i; break; }
				if (targetIndex == 1 && m_minigameVariants[i].name.find(romStemName) == 0) targetIndex = (int)i;
			}
			SetSelectedMazeIndex(targetIndex);
		}
		else {
			SetSelectedMazeIndex(0);
		}
	}
	else {
		m_minigameVariants.clear();
		m_minigameVariants.push_back({ "--- Výchozí " + romStemName + ".rom (Bez INI) ---", true, MinigameType::None });
		SetSelectedMazeIndex(0);
	}

	m_isLoaded = true;
	m_needsAutoFit = true;
	AutoFit();
	return true;
}

void RomCanvas::SetMemorizeFrame(int spriteId, int newFrame) {
	if (!m_memo.config.isMemorize) return;
	m_memo.config.cardMapping[spriteId] = newFrame;
	for (auto& spr : m_sceneSprites) {
		if (spr.id == spriteId) {
			spr.frameIndex = newFrame;
			if (m_decodedGfx.count(spr.gfxName) && newFrame >= 0 && newFrame < m_decodedGfx[spr.gfxName].size()) {
				spr.bmp = m_decodedGfx[spr.gfxName][newFrame];
			}
			break;
		}
	}
	Refresh();
}

void RomCanvas::ParseFilters() {
	m_fltScene = FltDecoder::Decode(ResolvePath(m_romScene.fltPath));
}

void RomCanvas::SetPolygonVisibility(int id, bool visible) { for (auto& poly : m_cbxScene.polygons) { if (poly.id == id) { poly.isVisible = visible; Refresh(); return; } } }
void RomCanvas::SetPathVisibility(int id, bool visible) { for (auto& path : m_pthScene.paths) { if (path.id == id) { path.isVisible = visible; Refresh(); return; } } }
void RomCanvas::SetSpriteVisibility(int id, bool visible) { for (auto& spr : m_sceneSprites) { if (spr.id == id) { spr.isVisible = visible; Refresh(); return; } } }
void RomCanvas::SetFilterVisibility(int id, bool visible) { for (auto& flt : m_fltScene.polygons) { if (flt.id == id) { flt.isVisible = visible; Refresh(); return; } } }

void RomCanvas::ToggleLayer(int layerId, bool isVisible) {
	switch (layerId) {
	case 0: m_showBck = isVisible; break; case 1: m_showLay = isVisible; break; case 2: m_showSpr = isVisible; break;
	case 3: m_showCbx = isVisible; break; case 4: m_showPth = isVisible; break; case 5: m_showAns = isVisible; break; case 6: m_showFlt = isVisible; break;
	} Refresh();
}

bool RomCanvas::GetLayerVisibility(int layerId) const {
	switch (layerId) {
	case 0: return m_showBck; case 1: return m_showLay; case 2: return m_showSpr;
	case 3: return m_showCbx; case 4: return m_showPth; case 5: return m_showAns; case 6: return m_showFlt;
	} return false;
}

// Decodes referenced ANS, LAY, and SPR/GFX assets, detects room backgrounds, and populates m_sceneSprites.
void RomCanvas::LoadSpriteGraphics() {
	m_sceneSprites.clear(); m_availableBackgrounds.clear(); m_availableBackgroundNames.clear(); m_currentBackgroundIndex = -1; m_decodedGfx.clear();
	m_ansScene = AnsScene(); m_layScene = LayScene();

	if (m_romScene.width > 0 && m_romScene.height > 0) {
		m_roomWidth = m_romScene.width;
		m_roomHeight = m_romScene.height;
	}

	auto realAns = ResolvePath(m_romScene.ansPath); if (std::filesystem::exists(realAns)) m_ansScene = AnsDecoder::Decode(realAns);
	auto realLay = ResolvePath(m_romScene.layPath); if (std::filesystem::exists(realLay)) m_layScene = LayDecoder::Decode(realLay);
	auto realSpr = ResolvePath(m_romScene.sprPath); if (!std::filesystem::exists(realSpr)) return;

	auto sprites = SprDecoder::GetGfxPaths(realSpr);
	int currentId = 0;

	std::map<std::string, std::vector<wxImage>> decodedImages;

	for (size_t i = 0; i < sprites.size(); i++) {
		const auto& sprDef = sprites[i];
		auto realGfx = ResolvePath(sprDef.gfxPath);
		if (std::filesystem::exists(realGfx)) {
			std::string filename = realGfx.filename().string();
			std::transform(filename.begin(), filename.end(), filename.begin(), ::tolower);

			if (m_decodedGfx.find(filename) == m_decodedGfx.end()) {
				auto frames = GfxDecoder::DecodeInRAM(realGfx.string());
				decodedImages[filename] = frames;
				std::vector<wxBitmap> bmps;
				for (const auto& f : frames) {
					bmps.push_back(f.IsOk() ? wxBitmap(f) : wxNullBitmap);
				}
				m_decodedGfx[filename] = bmps;
			}

			const auto& frames = decodedImages[filename];
			if (sprDef.frameIndex >= 0 && sprDef.frameIndex < (int)frames.size()) {
				const wxImage& checkFrame = frames[sprDef.frameIndex];

				int exactLayIdx = FindExactLayerIndex(sprDef.z);
				bool hasNonZeroParallax = (exactLayIdx >= 0 && exactLayIdx < static_cast<int>(m_layScene.layers.size())) &&
					(std::abs(m_layScene.layers[exactLayIdx].scaleX) > 0.0001f || std::abs(m_layScene.layers[exactLayIdx].scaleY) > 0.0001f);

				bool isBg = (!hasNonZeroParallax && checkFrame.IsOk() && checkFrame.GetWidth() >= 640 && checkFrame.GetHeight() >= 480 && sprDef.x == 0 && sprDef.y == 0);
				if (isBg) {
					m_availableBackgrounds.push_back(m_decodedGfx[filename][sprDef.frameIndex]);
					m_availableBackgroundNames.push_back(filename + " [Fr " + std::to_string(sprDef.frameIndex) + "] (ID " + std::to_string(sprDef.id) + ")");
					if (m_currentBackgroundIndex == -1) {
						m_currentBackgroundIndex = (int)m_availableBackgrounds.size() - 1;
						m_roomWidth = checkFrame.GetWidth();
						m_roomHeight = checkFrame.GetHeight();
					}
				}

				int finalFrameIndex = sprDef.frameIndex;
				if (m_memo.config.isMemorize && m_memo.config.cardMapping.count(currentId)) {
					finalFrameIndex = m_memo.config.cardMapping[currentId];
					if (finalFrameIndex < 0 || finalFrameIndex >= (int)frames.size()) finalFrameIndex = 0;
				}

				const wxImage& activeImg = frames[finalFrameIndex];
				int offX = activeImg.HasOption("OffsetX") ? activeImg.GetOptionInt("OffsetX") : 0;
				int offY = activeImg.HasOption("OffsetY") ? activeImg.GetOptionInt("OffsetY") : 0;

				CpalSceneSprite sceneSpr;
				sceneSpr.id = currentId++;
				sceneSpr.sprId = sprDef.id;
				sceneSpr.bmp = m_decodedGfx[filename][finalFrameIndex];
				sceneSpr.pivotX = sprDef.x;
				sceneSpr.pivotY = sprDef.y;
				sceneSpr.pos = wxPoint(sprDef.x, sprDef.y);
				sceneSpr.drawPos = wxPoint(sprDef.x + offX, sprDef.y + offY);
				sceneSpr.z = sprDef.z;
				sceneSpr.isVisible = (sprDef.vis != 0) || hasNonZeroParallax;
				sceneSpr.isBackground = isBg;
				sceneSpr.label = wxString::Format("[%d] %s [Fr %d]", sprDef.id, filename.c_str(), finalFrameIndex).ToStdString();
				sceneSpr.gfxName = filename;
				sceneSpr.frameIndex = finalFrameIndex;
				sceneSpr.originalFrameIndex = sprDef.frameIndex;
				m_sceneSprites.push_back(sceneSpr);
			}
		}
	}
}

void RomCanvas::UpdateSceneSprite(int id, int newX, int newY, bool isVisible) {
	for (auto& spr : m_sceneSprites) { if (spr.id == id) { spr.pos = wxPoint(newX, newY); spr.isVisible = isVisible; Refresh(); break; } }
}

// Zooms toward/away from the mouse cursor while keeping the world point under the cursor fixed.
void RomCanvas::OnMouseWheel(wxMouseEvent& event) {
	float oldZoom = m_zoom;
	m_zoom *= (event.GetWheelRotation() > 0) ? 1.1f : 0.9f;
	if (m_zoom < 0.1f) m_zoom = 0.1f; if (m_zoom > 5.0f) m_zoom = 5.0f;
	float worldX = (event.GetX() / oldZoom) - m_camX, worldY = (event.GetY() / oldZoom) - m_camY;
	m_camX = (event.GetX() / m_zoom) - worldX; m_camY = (event.GetY() / m_zoom) - worldY; Refresh();
}

// Handles middle-button camera panning, active minigame drag/hover routing, and LAY parallax camera testing.
void RomCanvas::OnMouseDrag(wxMouseEvent& event) {
	m_mouseScreenX = event.GetX();
	m_mouseScreenY = event.GetY();

	if (event.MiddleIsDown()) {
		if (m_lastMouseX != 0 && m_lastMouseY != 0) {
			m_camX += static_cast<float>(event.GetX() - m_lastMouseX) / m_zoom;
			m_camY += static_cast<float>(event.GetY() - m_lastMouseY) / m_zoom;
			Refresh(false);
		}
		m_lastMouseX = event.GetX();
		m_lastMouseY = event.GetY();
		return;
	}

	if (m_isMga0EditMode && m_pac.config.isCustomBlud) {
		float worldX = (event.GetX() / m_zoom) - m_camX;
		float worldY = (event.GetY() / m_zoom) - m_camY;
		int tileW = (m_pac.config.wallXSz > 0) ? m_pac.config.wallXSz : 40;
		int tileH = (m_pac.config.wallYSz > 0) ? m_pac.config.wallYSz : 40;
		int gX = (int)std::floor(worldX / (float)tileW);
		int gY = (int)std::floor(worldY / (float)tileH);

		bool cellChanged = (m_mga0HoverCell.x != gX || m_mga0HoverCell.y != gY);
		m_mga0HoverCell = wxPoint(gX, gY);

		if (event.LeftIsDown() && m_isDraggingMga0) {
			if (cellChanged || m_mga0ToolMode == 6) {
				if (cb_OnMga0CanvasAction) cb_OnMga0CanvasAction(gX, gY, worldX, worldY, false, true);
				Refresh(false);
			}
		}
		else if (cellChanged) {
			Refresh(false);
		}
		m_lastMouseX = event.GetX();
		m_lastMouseY = event.GetY();
		return;
	}

	if (m_isMga1EditMode && (m_spinda.config.isSpinda || m_platfus.config.isPlatfus)) {
		float worldX = (event.GetX() / m_zoom) - m_camX;
		float worldY = (event.GetY() / m_zoom) - m_camY;
		int gX = (int)std::floor(worldX / 30.0f);
		int gY = (int)std::floor(worldY / 30.0f);

		bool cellChanged = (m_mga1HoverCell.x != gX || m_mga1HoverCell.y != gY);
		m_mga1HoverCell = wxPoint(gX, gY);

		if (event.LeftIsDown() && m_isDraggingMga1) {
			if (cellChanged || m_mga1ToolMode == 0 || m_mga1ToolMode == 6) {
				if (cb_OnMga1CanvasAction) cb_OnMga1CanvasAction(gX, gY, worldX, worldY, false, true);
				Refresh(false);
			}
		}
		else if (cellChanged) {
			Refresh(false);
		}
		m_lastMouseX = event.GetX();
		m_lastMouseY = event.GetY();
		return;
	}

	if (m_isMga2EditMode && m_bomber.config.isBomber) {
		float worldX = (event.GetX() / m_zoom) - m_camX;
		float worldY = (event.GetY() / m_zoom) - m_camY;
		int tileW = (m_bomber.config.wallXSz > 0) ? m_bomber.config.wallXSz : 40;
		int tileH = (m_bomber.config.wallYSz > 0) ? m_bomber.config.wallYSz : 40;
		int gX = (int)std::floor(worldX / tileW);
		int gY = (int)std::floor(worldY / tileH);

		bool cellChanged = (m_mga2HoverCell.x != gX || m_mga2HoverCell.y != gY);
		m_mga2HoverCell = wxPoint(gX, gY);

		if (event.LeftIsDown() && m_isDraggingMga2) {
			if (cellChanged || m_mga2ToolMode == 6) {
				if (cb_OnMga2CanvasAction) {
					cb_OnMga2CanvasAction(gX, gY, worldX, worldY, false, true);
				}
				Refresh(false);
			}
		}
		else if (cellChanged) {
			Refresh(false);
		}

		m_lastMouseX = event.GetX();
		m_lastMouseY = event.GetY();
		return;
	}

	if (m_isMga3EditMode && (m_laser.config.isLaser || m_soko.config.isSoko || m_worm.config.isWorm)) {
		float worldX = (event.GetX() / m_zoom) - m_camX;
		float worldY = (event.GetY() / m_zoom) - m_camY;
		int tileW, tileH, cols, rows;
		GetActiveMga3GridInfo(tileW, tileH, cols, rows);
		int gX = (int)std::floor(worldX / tileW);
		int gY = (int)std::floor(worldY / tileH);

		bool cellChanged = (m_mga3HoverCell.x != gX || m_mga3HoverCell.y != gY);
		m_mga3HoverCell = wxPoint(gX, gY);
		if (m_soko.isDrawingLink)  m_soko.linkPreviewEnd = m_mga3HoverCell;
		if (m_laser.isDrawingLink) m_laser.linkPreviewEnd = m_mga3HoverCell;

		if (event.LeftIsDown() && m_isDraggingMga3) {
			if (cellChanged || m_mga3ToolMode == 6) {
				if (cb_OnMga3CanvasAction) {
					cb_OnMga3CanvasAction(gX, gY, worldX, worldY, false, true);
				}
				Refresh(false);
			}
		}
		else if (cellChanged) {
			Refresh(false);
		}

		m_lastMouseX = event.GetX();
		m_lastMouseY = event.GetY();
		return;
	}

	if (m_isAtomixEditMode && m_atomix.config.isAtomix) {
		float worldX = (event.GetX() / m_zoom) - m_camX;
		float worldY = (event.GetY() / m_zoom) - m_camY;
		int gX = (int)std::floor(worldX / 25.0f);
		int gY = (int)std::floor(worldY / 25.0f);

		bool cellChanged = (m_atomixHoverCell.x != gX || m_atomixHoverCell.y != gY);
		m_atomixHoverCell = wxPoint(gX, gY);

		if (event.LeftIsDown() && m_isDraggingAtomix) {
			if (cellChanged || m_atomixToolMode == 6) {
				if (cb_OnAtomixCanvasAction) cb_OnAtomixCanvasAction(gX, gY, worldX, worldY, false, true);
				Refresh(false);
			}
		}
		else if (cellChanged) {
			Refresh(false);
		}
		m_lastMouseX = event.GetX();
		m_lastMouseY = event.GetY();
		return;
	}

	if (m_isLocoEditMode && m_loco.config.isLoco) {
		float worldX = (event.GetX() / m_zoom) - m_camX;
		float worldY = (event.GetY() / m_zoom) - m_camY;
		float tSz = (float)std::max(1, m_loco.tileSize);
		int gX = (int)std::floor((worldX - m_loco.offsetX) / tSz);
		int gY = (int)std::floor((worldY - m_loco.offsetY) / tSz);

		bool cellChanged = (m_locoHoverCell.x != gX || m_locoHoverCell.y != gY);
		m_locoHoverCell = wxPoint(gX, gY);

		if (event.LeftIsDown() && m_isDraggingLoco) {
			if (cellChanged) {
				if (cb_OnLocoCanvasAction) cb_OnLocoCanvasAction(gX, gY, worldX, worldY, false, true);
				Refresh(false);
			}
		}
		else if (cellChanged) {
			Refresh(false);
		}
		m_lastMouseX = event.GetX();
		m_lastMouseY = event.GetY();
		return;
	}

	if (m_isUghEditMode && m_ugh.config.isUgh) {
		float worldX = (event.GetX() / m_zoom) - m_camX, worldY = (event.GetY() / m_zoom) - m_camY;
		int gX = (int)std::floor(worldX / 40.0f), gY = (int)std::floor(worldY / 40.0f);
		bool cellChanged = (m_ughHoverCell.x != gX || m_ughHoverCell.y != gY);
		m_ughHoverCell = wxPoint(gX, gY);
		if (event.LeftIsDown() && m_isDraggingUgh && (cellChanged || m_ughToolMode == 6 || m_isDrawingUghBubble)) {
			if (cb_OnUghCanvasAction) cb_OnUghCanvasAction(gX, gY, worldX, worldY, false, true);
			Refresh(false);
		}
		else if (cellChanged && m_ughToolMode != 6) Refresh(false);
		m_lastMouseX = event.GetX(); m_lastMouseY = event.GetY(); return;
	}

	if (m_isBoulderEditMode && m_boulder.config.isBoulder) {
		float worldX = (event.GetX() / m_zoom) - m_camX, worldY = (event.GetY() / m_zoom) - m_camY;
		int gX = (int)std::floor(worldX / 32.5f), gY = (int)std::floor(worldY / 32.5f);
		bool cellChanged = (m_boulderHoverCell.x != gX || m_boulderHoverCell.y != gY);
		m_boulderHoverCell = wxPoint(gX, gY);
		if (event.LeftIsDown() && m_isDraggingBoulder && (cellChanged || m_boulderToolMode == 6)) {
			if (cb_OnBoulderCanvasAction) cb_OnBoulderCanvasAction(gX, gY, worldX, worldY, false, true);
			Refresh(false);
		}
		else if (cellChanged) Refresh(false);
		m_lastMouseX = event.GetX(); m_lastMouseY = event.GetY(); return;
	}

	if (m_isArkEditMode && m_ark.config.isArk) {
		float worldX = (event.GetX() / m_zoom) - m_camX, worldY = (event.GetY() / m_zoom) - m_camY;
		int gX = (int)std::floor(worldX / m_ark.tileW), gY = (int)std::floor(worldY / m_ark.tileH);
		bool cellChanged = (m_arkHoverCell.x != gX || m_arkHoverCell.y != gY);
		m_arkHoverCell = wxPoint(gX, gY);
		if (event.LeftIsDown() && m_isDraggingArk && cellChanged) {
			if (cb_OnArkCanvasAction) cb_OnArkCanvasAction(gX, gY, worldX, worldY, false, true);
			Refresh(false);
		}
		else if (cellChanged) Refresh(false);
		m_lastMouseX = event.GetX(); m_lastMouseY = event.GetY(); return;
	}

	if (m_isQuixyEditMode && m_quixy.config.isQuixy) {
		float worldX = (event.GetX() / m_zoom) - m_camX, worldY = (event.GetY() / m_zoom) - m_camY;
		if (event.LeftIsDown() && m_isDraggingQuixy) {
			if (cb_OnQuixyCanvasAction) cb_OnQuixyCanvasAction(worldX, worldY, false, true);
			Refresh(false);
		}
		m_lastMouseX = event.GetX(); m_lastMouseY = event.GetY(); return;
	}

	if (m_isZemepisEditMode && m_zemepis.config.isZemepis) {
		float worldX = (event.GetX() / m_zoom) - m_camX, worldY = (event.GetY() / m_zoom) - m_camY;
		if (event.LeftIsDown() && m_isDraggingZemepis) {
			if (cb_OnZemepisCanvasAction) cb_OnZemepisCanvasAction(worldX, worldY, false, true);
			Refresh(false);
		}
		m_lastMouseX = event.GetX(); m_lastMouseY = event.GetY(); return;
	}

	if (m_isOmalEditMode && m_omal.config.isOmal) {
		float worldX = (event.GetX() / m_zoom) - m_camX, worldY = (event.GetY() / m_zoom) - m_camY;
		if (event.LeftIsDown() && m_isDraggingOmal) {
			if (cb_OnOmalCanvasAction) cb_OnOmalCanvasAction(worldX, worldY, false, true);
		}
		m_lastMouseX = event.GetX(); m_lastMouseY = event.GetY(); return;
	}

	if (m_isPuzzleEditMode && m_puzzle.config.isPuzzle) {
		float worldX = (event.GetX() / m_zoom) - m_camX, worldY = (event.GetY() / m_zoom) - m_camY;
		if (event.LeftIsDown() && m_isDraggingPuzzle) {
			if (cb_OnPuzzleCanvasAction) cb_OnPuzzleCanvasAction(worldX, worldY, false, true);
		}
		else if (m_puzzle.showRulers) {
			Refresh(false);
		}
		m_lastMouseX = event.GetX(); m_lastMouseY = event.GetY(); return;
	}

	if (m_isPuzzle2EditMode && m_puzzle2.config.isPuzzle2) {
		float worldX = (event.GetX() / m_zoom) - m_camX, worldY = (event.GetY() / m_zoom) - m_camY;
		if (event.LeftIsDown() && m_isDraggingPuzzle2) {
			if (cb_OnPuzzle2CanvasAction) cb_OnPuzzle2CanvasAction(worldX, worldY, false, true);
		}
		else {
			if (cb_OnPuzzle2CanvasHover) cb_OnPuzzle2CanvasHover(worldX, worldY);
			if (m_puzzle2.showRulers) Refresh(false);
		}
		m_lastMouseX = event.GetX(); m_lastMouseY = event.GetY(); return;
	}

	if (m_isPuzzle3dEditMode && m_puzzle3d.config.isPuzzle3d) {
		float worldX = (event.GetX() / m_zoom) - m_camX;
		float worldY = (event.GetY() / m_zoom) - m_camY;
		int hov = m_puzzle3d.HitTestSlot(worldX, worldY);
		bool changed = (m_puzzle3d.hoveredSlotIndex != hov);
		m_puzzle3d.hoveredSlotIndex = hov;
		if (changed || m_puzzle3d.showRulers) Refresh(false);
		m_lastMouseX = event.GetX(); m_lastMouseY = event.GetY(); return;
	}

	if (m_isMainMenuEditMode && m_mainMenu.config.isMainMenu) {
		float worldX = (event.GetX() / m_zoom) - m_camX;
		float worldY = (event.GetY() / m_zoom) - m_camY;
		if (event.LeftIsDown() && m_isDraggingMainMenu) {
			if (cb_OnMainMenuCanvasAction) cb_OnMainMenuCanvasAction(worldX, worldY, false, true);
			Refresh(false);
		}
		else {
			if (cb_OnMainMenuCanvasHover) cb_OnMainMenuCanvasHover(worldX, worldY);
		}
		m_lastMouseX = event.GetX();
		m_lastMouseY = event.GetY();
		return;
	}

	if (event.LeftIsDown() && m_isDraggingTestCam && m_cameraTestEnabled) {
		int dx = static_cast<int>(std::round(static_cast<float>(event.GetX() - m_lastMouseX) / m_zoom));
		int dy = event.ShiftDown()
			? static_cast<int>(std::round(static_cast<float>(event.GetY() - m_lastMouseY) / m_zoom))
			: 0;
		SetTestCamOffset(m_testCamX + dx, m_testCamY + dy);
	}

	m_lastMouseX = event.GetX();
	m_lastMouseY = event.GetY();
}

// Returns tile dimensions and grid bounds for the active Assembly 3 minigame (Laser, Soko, or Worm).
void RomCanvas::GetActiveMga3GridInfo(int& tileW, int& tileH, int& cols, int& rows) const {
	tileW = 40; tileH = 40; cols = 100; rows = 80;
	if (m_laser.config.isLaser) {
		tileW = m_laser.config.wallXSz; tileH = m_laser.config.wallYSz;
		auto it = m_laser.config.levels.find(m_laser.selectedLevel);
		if (it != m_laser.config.levels.end() && !it->second.lines.empty()) {
			rows = it->second.lines.rbegin()->first + 1;
			cols = (int)it->second.lines.begin()->second.length();
		}
	}
	else if (m_soko.config.isSoko) {
		tileW = m_soko.config.wallXSz; tileH = m_soko.config.wallYSz;
		auto it = m_soko.config.levels.find(m_soko.selectedLevel);
		if (it != m_soko.config.levels.end() && !it->second.lines.empty()) {
			rows = it->second.lines.rbegin()->first + 1;
			cols = (int)it->second.lines.begin()->second.length();
		}
	}
	else if (m_worm.config.isWorm) {
		tileW = (m_worm.config.wallXSz > 0) ? m_worm.config.wallXSz : 32;
		tileH = (m_worm.config.wallYSz > 0) ? m_worm.config.wallYSz : 32;
		// Worm has no scrolling; playfield always fills 800x600 (25x19 tiles of 32x32 px)
		cols = 25;
		rows = 19;
	}
	if (tileW <= 0) tileW = 40;
	if (tileH <= 0) tileH = 40;
}

// Finalizes active mouse drags and forwards mouse-up events to the active minigame sub-editor.
void RomCanvas::OnMouseLeftUp(wxMouseEvent& event) {
	m_isDraggingTestCam = false;

	if (m_isMga0EditMode && m_isDraggingMga0) {
		m_isDraggingMga0 = false;
		float worldX = (event.GetX() / m_zoom) - m_camX;
		float worldY = (event.GetY() / m_zoom) - m_camY;
		int tileW = (m_pac.config.wallXSz > 0) ? m_pac.config.wallXSz : 40;
		int tileH = (m_pac.config.wallYSz > 0) ? m_pac.config.wallYSz : 40;
		int gX = (int)std::floor(worldX / (float)tileW);
		int gY = (int)std::floor(worldY / (float)tileH);

		if (cb_OnMga0CanvasMouseUp) cb_OnMga0CanvasMouseUp(gX, gY, worldX, worldY);
		m_mga0RectStart = wxPoint(-1, -1);
		Refresh(false);
		return;
	}

	if (m_isMga1EditMode && m_isDraggingMga1) {
		m_isDraggingMga1 = false;
		float worldX = (event.GetX() / m_zoom) - m_camX;
		float worldY = (event.GetY() / m_zoom) - m_camY;
		int gX = (int)std::floor(worldX / 30.0f);
		int gY = (int)std::floor(worldY / 30.0f);
		if (cb_OnMga1CanvasMouseUp) cb_OnMga1CanvasMouseUp(gX, gY, worldX, worldY);
		m_mga1RectStart = wxPoint(-1, -1);
		Refresh(false);
		return;
	}

	if (m_isMga2EditMode && m_isDraggingMga2) {
		m_isDraggingMga2 = false;
		float worldX = (event.GetX() / m_zoom) - m_camX;
		float worldY = (event.GetY() / m_zoom) - m_camY;
		int tileW = (m_bomber.config.wallXSz > 0) ? m_bomber.config.wallXSz : 40;
		int tileH = (m_bomber.config.wallYSz > 0) ? m_bomber.config.wallYSz : 40;
		int gX = (int)std::floor(worldX / tileW);
		int gY = (int)std::floor(worldY / tileH);
		if (cb_OnMga2CanvasMouseUp) {
			cb_OnMga2CanvasMouseUp(gX, gY, worldX, worldY);
		}
		m_mga2RectStart = wxPoint(-1, -1);
		Refresh(false);
		return;
	}

	if (m_isMga3EditMode && m_isDraggingMga3) {
		m_isDraggingMga3 = false;
		float worldX = (event.GetX() / m_zoom) - m_camX;
		float worldY = (event.GetY() / m_zoom) - m_camY;
		int tileW, tileH, cols, rows;
		GetActiveMga3GridInfo(tileW, tileH, cols, rows);
		int gX = (int)std::floor(worldX / tileW);
		int gY = (int)std::floor(worldY / tileH);
		if (cb_OnMga3CanvasMouseUp) {
			cb_OnMga3CanvasMouseUp(gX, gY, worldX, worldY);
		}
		m_mga3RectStart = wxPoint(-1, -1);
		Refresh(false);
		return;
	}

	if (m_isAtomixEditMode && m_isDraggingAtomix) {
		m_isDraggingAtomix = false;
		float worldX = (event.GetX() / m_zoom) - m_camX;
		float worldY = (event.GetY() / m_zoom) - m_camY;
		int gX = (int)std::floor(worldX / 25.0f);
		int gY = (int)std::floor(worldY / 25.0f);
		if (cb_OnAtomixCanvasMouseUp) cb_OnAtomixCanvasMouseUp(gX, gY, worldX, worldY);
		m_atomixRectStart = wxPoint(-1, -1);
		Refresh(false);
		return;
	}

	if (m_isLocoEditMode && m_isDraggingLoco) {
		m_isDraggingLoco = false;
		float worldX = (event.GetX() / m_zoom) - m_camX;
		float worldY = (event.GetY() / m_zoom) - m_camY;
		float tSz = (float)std::max(1, m_loco.tileSize);
		int gX = (int)std::floor((worldX - m_loco.offsetX) / tSz);
		int gY = (int)std::floor((worldY - m_loco.offsetY) / tSz);
		if (cb_OnLocoCanvasMouseUp) cb_OnLocoCanvasMouseUp(gX, gY, worldX, worldY);
		m_locoRectStart = wxPoint(-1, -1);
		Refresh(false);
		return;
	}

	if (m_isUghEditMode && m_isDraggingUgh) {
		m_isDraggingUgh = false;
		float worldX = (event.GetX() / m_zoom) - m_camX, worldY = (event.GetY() / m_zoom) - m_camY;
		if (cb_OnUghCanvasMouseUp) cb_OnUghCanvasMouseUp((int)std::floor(worldX / 40.0f), (int)std::floor(worldY / 40.0f), worldX, worldY);
		m_ughRectStart = wxPoint(-1, -1); Refresh(false); return;
	}

	if (m_isBoulderEditMode && m_isDraggingBoulder) {
		m_isDraggingBoulder = false;
		float worldX = (event.GetX() / m_zoom) - m_camX, worldY = (event.GetY() / m_zoom) - m_camY;
		if (cb_OnBoulderCanvasMouseUp) cb_OnBoulderCanvasMouseUp((int)std::floor(worldX / 32.5f), (int)std::floor(worldY / 32.5f), worldX, worldY);
		m_boulderRectStart = wxPoint(-1, -1); Refresh(false); return;
	}

	if (m_isArkEditMode && m_isDraggingArk) {
		m_isDraggingArk = false;
		float worldX = (event.GetX() / m_zoom) - m_camX, worldY = (event.GetY() / m_zoom) - m_camY;
		if (cb_OnArkCanvasMouseUp) cb_OnArkCanvasMouseUp((int)std::floor(worldX / m_ark.tileW), (int)std::floor(worldY / m_ark.tileH), worldX, worldY);
		m_arkRectStart = wxPoint(-1, -1); Refresh(false); return;
	}

	if (m_isQuixyEditMode && m_isDraggingQuixy) {
		m_isDraggingQuixy = false;
		float worldX = (event.GetX() / m_zoom) - m_camX, worldY = (event.GetY() / m_zoom) - m_camY;
		if (cb_OnQuixyCanvasMouseUp) cb_OnQuixyCanvasMouseUp(worldX, worldY);
		Refresh(false); return;
	}

	if (m_isZemepisEditMode && m_isDraggingZemepis) {
		m_isDraggingZemepis = false;
		float worldX = (event.GetX() / m_zoom) - m_camX, worldY = (event.GetY() / m_zoom) - m_camY;
		if (cb_OnZemepisCanvasMouseUp) cb_OnZemepisCanvasMouseUp(worldX, worldY);
		Refresh(false); return;
	}

	if (m_isOmalEditMode && m_isDraggingOmal) {
		m_isDraggingOmal = false;
		return;
	}

	if (m_isPuzzleEditMode && m_isDraggingPuzzle) {
		m_isDraggingPuzzle = false;
		float worldX = (event.GetX() / m_zoom) - m_camX, worldY = (event.GetY() / m_zoom) - m_camY;
		if (cb_OnPuzzleCanvasMouseUp) cb_OnPuzzleCanvasMouseUp(worldX, worldY);
		return;
	}

	if (m_isPuzzle2EditMode && m_isDraggingPuzzle2) {
		m_isDraggingPuzzle2 = false;
		float worldX = (event.GetX() / m_zoom) - m_camX, worldY = (event.GetY() / m_zoom) - m_camY;
		if (cb_OnPuzzle2CanvasMouseUp) cb_OnPuzzle2CanvasMouseUp(worldX, worldY);
		return;
	}

	if (m_isMainMenuEditMode && m_isDraggingMainMenu) {
		m_isDraggingMainMenu = false;
		float worldX = (event.GetX() / m_zoom) - m_camX;
		float worldY = (event.GetY() / m_zoom) - m_camY;
		if (cb_OnMainMenuCanvasMouseUp) cb_OnMainMenuCanvasMouseUp(worldX, worldY);
		Refresh(false);
		return;
	}

	event.Skip();
}

// Routes left-clicks to the active minigame sub-editor, starts LAY camera test dragging,
// or clears the active inspector selection when clicking on the canvas in view mode.
void RomCanvas::OnMouseLeftDown(wxMouseEvent& event) {
	this->SetFocus();
	m_lastMouseX = event.GetX();
	m_lastMouseY = event.GetY();

	float worldX = (event.GetX() / m_zoom) - m_camX;
	float worldY = (event.GetY() / m_zoom) - m_camY;

	// MGA0
	if (m_isMga0EditMode && m_pac.config.isCustomBlud) {
		int tileW = (m_pac.config.wallXSz > 0) ? m_pac.config.wallXSz : 40;
		int tileH = (m_pac.config.wallYSz > 0) ? m_pac.config.wallYSz : 40;
		int gX = (int)std::floor(worldX / (float)tileW);
		int gY = (int)std::floor(worldY / (float)tileH);

		m_mga0RectStart = wxPoint(gX, gY);
		m_mga0HoverCell = wxPoint(gX, gY);
		m_isDraggingMga0 = true;

		if (cb_OnMga0CanvasAction) cb_OnMga0CanvasAction(gX, gY, worldX, worldY, false, false);
		Refresh(false);
		return;
	}

	// MGA1
	if (m_isMga1EditMode && (m_spinda.config.isSpinda || m_platfus.config.isPlatfus)) {
		int gX = (int)std::floor(worldX / 30.0f);
		int gY = (int)std::floor(worldY / 30.0f);
		m_mga1RectStart = wxPoint(gX, gY);
		m_mga1HoverCell = wxPoint(gX, gY);
		m_isDraggingMga1 = true;
		if (cb_OnMga1CanvasAction) cb_OnMga1CanvasAction(gX, gY, worldX, worldY, false, false);
		Refresh(false);
		return;
	}

	// MGA2
	if (m_isMga2EditMode && m_bomber.config.isBomber) {
		int tileW = (m_bomber.config.wallXSz > 0) ? m_bomber.config.wallXSz : 40;
		int tileH = (m_bomber.config.wallYSz > 0) ? m_bomber.config.wallYSz : 40;
		int gX = (int)std::floor(worldX / tileW);
		int gY = (int)std::floor(worldY / tileH);

		m_mga2RectStart = wxPoint(gX, gY);
		m_mga2HoverCell = wxPoint(gX, gY);
		m_isDraggingMga2 = true;

		if (cb_OnMga2CanvasAction) {
			cb_OnMga2CanvasAction(gX, gY, worldX, worldY, false, false);
		}
		Refresh(false);
		return;
	}

	// MGA3
	if (m_isMga3EditMode && (m_laser.config.isLaser || m_soko.config.isSoko || m_worm.config.isWorm)) {
		int tileW, tileH, cols, rows;
		GetActiveMga3GridInfo(tileW, tileH, cols, rows);
		int gX = (int)std::floor(worldX / tileW);
		int gY = (int)std::floor(worldY / tileH);

		m_mga3RectStart = wxPoint(gX, gY);
		m_mga3HoverCell = wxPoint(gX, gY);
		m_isDraggingMga3 = true;

		if (cb_OnMga3CanvasAction) {
			cb_OnMga3CanvasAction(gX, gY, worldX, worldY, false, false);
		}
		Refresh(false);
		return;
	}

	// Atomix
	if (m_isAtomixEditMode && m_atomix.config.isAtomix) {
		int gX = (int)std::floor(worldX / 25.0f);
		int gY = (int)std::floor(worldY / 25.0f);
		m_atomixRectStart = wxPoint(gX, gY);
		m_atomixHoverCell = wxPoint(gX, gY);
		m_isDraggingAtomix = true;
		if (cb_OnAtomixCanvasAction) cb_OnAtomixCanvasAction(gX, gY, worldX, worldY, false, false);
		Refresh(false);
		return;
	}

	// Loco
	if (m_isLocoEditMode && m_loco.config.isLoco) {
		float tSz = (float)std::max(1, m_loco.tileSize);
		int gX = (int)std::floor((worldX - m_loco.offsetX) / tSz);
		int gY = (int)std::floor((worldY - m_loco.offsetY) / tSz);
		m_locoRectStart = wxPoint(gX, gY);
		m_locoHoverCell = wxPoint(gX, gY);
		m_isDraggingLoco = true;
		if (cb_OnLocoCanvasAction) cb_OnLocoCanvasAction(gX, gY, worldX, worldY, false, false);
		Refresh(false);
		return;
	}

	// UGH
	if (m_isUghEditMode && m_ugh.config.isUgh) {
		int gX = (int)std::floor(worldX / 40.0f), gY = (int)std::floor(worldY / 40.0f);
		m_ughRectStart = wxPoint(gX, gY); m_ughHoverCell = wxPoint(gX, gY); m_isDraggingUgh = true;
		if (cb_OnUghCanvasAction) cb_OnUghCanvasAction(gX, gY, worldX, worldY, false, false);
		Refresh(false); return;
	}

	// Boulder
	if (m_isBoulderEditMode && m_boulder.config.isBoulder) {
		int gX = (int)std::floor(worldX / 32.5f), gY = (int)std::floor(worldY / 32.5f);
		m_boulderRectStart = wxPoint(gX, gY); m_boulderHoverCell = wxPoint(gX, gY); m_isDraggingBoulder = true;
		if (cb_OnBoulderCanvasAction) cb_OnBoulderCanvasAction(gX, gY, worldX, worldY, false, false);
		Refresh(false); return;
	}

	// Ark
	if (m_isArkEditMode && m_ark.config.isArk) {
		int gX = (int)std::floor(worldX / m_ark.tileW), gY = (int)std::floor(worldY / m_ark.tileH);
		m_arkRectStart = wxPoint(gX, gY); m_arkHoverCell = wxPoint(gX, gY); m_isDraggingArk = true;
		if (cb_OnArkCanvasAction) cb_OnArkCanvasAction(gX, gY, worldX, worldY, false, false);
		Refresh(false); return;
	}

	// Quixy
	if (m_isQuixyEditMode && m_quixy.config.isQuixy) {
		m_isDraggingQuixy = true;
		if (cb_OnQuixyCanvasAction) cb_OnQuixyCanvasAction(worldX, worldY, false, false);
		Refresh(false); return;
	}

	// Zemepis
	if (m_isZemepisEditMode && m_zemepis.config.isZemepis) {
		m_isDraggingZemepis = true;
		if (cb_OnZemepisCanvasAction) cb_OnZemepisCanvasAction(worldX, worldY, false, false);
		Refresh(false); return;
	}

	// Omal
	if (m_isOmalEditMode && m_omal.config.isOmal) {
		m_isDraggingOmal = true;
		if (cb_OnOmalCanvasAction) cb_OnOmalCanvasAction(worldX, worldY, false, false);
		return;
	}

	// Pexeso
	if (m_isPexesoEditMode && m_pexeso.config.isPexeso) {
		if (cb_OnPexesoCanvasAction) cb_OnPexesoCanvasAction(worldX, worldY, false);
		return;
	}

	// Puzzle
	if (m_isPuzzleEditMode && m_puzzle.config.isPuzzle) {
		m_isDraggingPuzzle = true;
		if (cb_OnPuzzleCanvasAction) cb_OnPuzzleCanvasAction(worldX, worldY, false, false);
		return;
	}

	// Puzzle 2
	if (m_isPuzzle2EditMode && m_puzzle2.config.isPuzzle2) {
		m_isDraggingPuzzle2 = true;
		if (cb_OnPuzzle2CanvasAction) cb_OnPuzzle2CanvasAction(worldX, worldY, false, false);
		return;
	}

	// Puzzle 3D
	if (m_isPuzzle3dEditMode && m_puzzle3d.config.isPuzzle3d) {
		if (cb_OnPuzzle3dCanvasAction) cb_OnPuzzle3dCanvasAction(worldX, worldY, false);
		return;
	}

	// Krizovka
	if (m_isKrizovkaEditMode && m_krizovka.config.isKrizovka) {
		if (cb_OnKrizovkaCanvasAction) cb_OnKrizovkaCanvasAction(worldX, worldY, false);
		return;
	}

	// English
	if (m_isEnglishEditMode && m_english.config.isEnglish) {
		if (cb_OnEnglishCanvasAction) cb_OnEnglishCanvasAction(worldX, worldY, false);
		return;
	}

	// MainMenu
	if (m_isMainMenuEditMode && m_mainMenu.config.isMainMenu) {
		m_isDraggingMainMenu = true;
		if (cb_OnMainMenuCanvasAction) cb_OnMainMenuCanvasAction(worldX, worldY, false, false);
		Refresh(false);
		return;
	}

	// MainMenu2
	if (m_isMainMenu2EditMode && m_mainMenu2.config.isMainMenu2) {
		if (cb_OnMainMenu2CanvasAction) cb_OnMainMenu2CanvasAction(worldX, worldY, false);
		return;
	}

	// Gratulace
	if (m_isGratulaceEditMode && m_gratulace.config.isGratulace) {
		if (cb_OnGratulaceCanvasAction) cb_OnGratulaceCanvasAction(worldX, worldY, false);
		return;
	}

	// Camera test
	if (m_cameraTestEnabled) {
		m_isDraggingTestCam = true;
		return;
	}

	// Clear active inspector highlight on canvas click in view mode
	// Pacman
	if (m_pac.config.isCustomBlud && m_pac.selectedInspectorItem != "none") {
		SetPacmanSelectedInspectorItem("none");
	}

	// Laser
	if (m_laser.config.isLaser) {
		if (m_laser.selectedInspectorItem != "none") {
			SetLaserSelectedInspectorItem("none");
		}
		int tileSize = (m_laser.config.wallXSz > 0) ? m_laser.config.wallXSz : 40;
		int gX = (int)(worldX / tileSize);
		int gY = (int)(worldY / tileSize);
	}

	// Bomber
	if (m_bomber.config.isBomber && m_bomber.selectedInspectorItem != "none") {
		SetBomberSelectedInspectorItem("none");
	}

	// Soko
	if (m_soko.config.isSoko && m_soko.selectedInspectorItem != "none") {
		SetSokoSelectedInspectorItem("none");
	}

	// Spinda
	if (m_spinda.config.isSpinda && m_spinda.selectedInspectorItem != "none") {
		SetSpindaSelectedInspectorItem("none");
	}

	// Platfus
	if (m_platfus.config.isPlatfus && m_platfus.selectedInspectorItem != "none") {
		SetPlatfusSelectedInspectorItem("none");
	}

	// Worm
	if (m_worm.config.isWorm && m_worm.selectedInspectorItem != "none") {
		SetWormSelectedInspectorItem("none");
	}

	// Atomix
	if (m_atomix.config.isAtomix && m_atomix.selectedInspectorItem != "none") {
		SetAtomixSelectedInspectorItem("none");
	}

	// Ark
	if (m_ark.config.isArk && m_ark.selectedInspectorItem != "none") {
		SetArkSelectedInspectorItem("none");
	}

	// English
	if (m_english.config.isEnglish && m_english.selectedInspectorItem != "none") {
		SetEnglishSelectedInspectorItem("none");
	}

	// Galao
	if (m_galao.config.isGalao && m_galao.selectedInspectorItem != "none") {
		SetGalaoSelectedInspectorItem("none");
	}

	// Flappy
	if (m_flappy.config.isFlappy && m_flappy.selectedInspectorItem != "none") {
		SetFlappySelectedInspectorItem("none");
	}

	// Pexeso
	if (m_pexeso.config.isPexeso && m_pexeso.selectedInspectorItem != "none") {
		SetPexesoSelectedInspectorItem("none");
	}

	// Poems
	if (m_poems.config.isPoems && m_poems.selectedInspectorItem != "none") {
		SetPoemsSelectedInspectorItem("none");
	}

	// Math
	if (m_math.config.isMath && m_math.selectedInspectorItem != "none") {
		SetMathSelectedInspectorItem("none");
	}

	// Omal
	if (m_omal.config.isOmal && m_omal.selectedInspectorItem != "none") {
		SetOmalSelectedInspectorItem("none");
	}

	// Ksichty
	if (m_ksichty.config.isKsichty && m_ksichty.selectedInspectorItem != "none") {
		SetKsichtySelectedInspectorItem("none");
	}

	// Quixy
	if (m_quixy.config.isQuixy && m_quixy.selectedInspectorItem != "none") {
		SetQuixySelectedInspectorItem("none");
	}

	// Kapky
	if (m_kapky.config.isKapky && m_kapky.selectedInspectorItem != "none") {
		SetKapkySelectedInspectorItem("none");
	}

	// Astro
	if (m_astro.config.isAstro && m_astro.selectedInspectorItem != "none") {
		SetAstroSelectedInspectorItem("none");
	}

	// Xixit
	if (m_xixit.config.isXixit && m_xixit.selectedInspectorItem != "none") {
		SetXixitSelectedInspectorItem("none");
	}

	// Quickmania
	if (m_quickmania.config.isQuickmania && m_quickmania.selectedInspectorItem != "none") {
		SetQuickmaniaSelectedInspectorItem("none");
	}

	// KeyKill
	if (m_keykill.config.isKeyKill && m_keykill.selectedInspectorItem != "none") {
		SetKeyKillSelectedInspectorItem("none");
	}

	// Pisk
	if (m_pisk.config.isPisk && m_pisk.selectedInspectorItem != "none") {
		SetPiskSelectedInspectorItem("none");
	}

	// Checkers
	if (m_checkers.config.isCheckers && m_checkers.selectedInspectorItem != "none") {
		SetCheckersSelectedInspectorItem("none");
	}

	// Zemepis
	if (m_zemepis.config.isZemepis && m_zemepis.selectedInspectorItem != "none") {
		SetZemepisSelectedInspectorItem("none");
	}

	// xQuest
	if (m_xquest.config.isXQuest && m_xquest.selectedInspectorItem != "none") {
		SetXQuestSelectedInspectorItem("none");
	}

	// Atomica
	if (m_atomica.config.isAtomica && m_atomica.selectedInspectorItem != "none") {
		SetAtomicaSelectedInspectorItem("none");
	}

	// Boulder
	if (m_boulder.config.isBoulder && m_boulder.selectedInspectorItem != "none") {
		SetBoulderSelectedInspectorItem("none");
	}

	// Tapper
	if (m_tapper.config.isTapper && m_tapper.selectedInspectorItem != "none") {
		SetTapperSelectedInspectorItem("none");
	}

	// Puzzle 3D
	if (m_puzzle3d.config.isPuzzle3d && m_puzzle3d.selectedInspectorItem != "none") {
		SetPuzzle3dSelectedInspectorItem("none");
	}

	// Puzzle 2
	if (m_puzzle2.config.isPuzzle2 && m_puzzle2.selectedInspectorItem != "none") {
		SetPuzzle2SelectedInspectorItem("none");
	}

	// MainMenu
	if (m_mainMenu.config.isMainMenu && m_mainMenu.selectedInspectorItem != "none") {
		SetMainMenuSelectedInspectorItem("none");
	}

	// MainMenu 2
	if (m_mainMenu2.config.isMainMenu2 && m_mainMenu2.selectedInspectorItem != "none") {
		SetMainMenu2SelectedInspectorItem("none");
	}

	// Gratulace
	if (m_gratulace.config.isGratulace && m_gratulace.selectedInspectorItem != "none") {
		SetGratulaceSelectedInspectorItem("none");
	}

	// Krizovka
	if (m_krizovka.config.isKrizovka && m_krizovka.selectedInspectorItem != "none") {
		SetKrizovkaSelectedInspectorItem("none");
	}

	Refresh();
	event.Skip();
}

void RomCanvas::OnMouseRightDown(wxMouseEvent& event) {
	this->SetFocus();
	m_lastMouseX = event.GetX();
	m_lastMouseY = event.GetY();
	m_rightDownPos = event.GetPosition();
	event.Skip();
}

// Dispatches short right-clicks (< 5px drag distance) as deselect/context actions to the active minigame sub-editor.
void RomCanvas::OnMouseRightUp(wxMouseEvent& event) {
	// MGA0
	if (m_isMga0EditMode && m_pac.config.isCustomBlud) {
		wxPoint upPos = event.GetPosition();
		if (std::hypot(upPos.x - m_rightDownPos.x, upPos.y - m_rightDownPos.y) < 5.0) {
			float worldX = (event.GetX() / m_zoom) - m_camX;
			float worldY = (event.GetY() / m_zoom) - m_camY;
			int tileW = (m_pac.config.wallXSz > 0) ? m_pac.config.wallXSz : 40;
			int tileH = (m_pac.config.wallYSz > 0) ? m_pac.config.wallYSz : 40;
			int gX = (int)std::floor(worldX / (float)tileW);
			int gY = (int)std::floor(worldY / (float)tileH);

			if (cb_OnMga0CanvasAction) cb_OnMga0CanvasAction(gX, gY, worldX, worldY, true, false);
			Refresh(false);
		}
	}

	// MGA1
	if (m_isMga1EditMode && (m_spinda.config.isSpinda || m_platfus.config.isPlatfus)) {
		wxPoint upPos = event.GetPosition();
		if (std::hypot(upPos.x - m_rightDownPos.x, upPos.y - m_rightDownPos.y) < 5.0) {
			float worldX = (event.GetX() / m_zoom) - m_camX;
			float worldY = (event.GetY() / m_zoom) - m_camY;
			int gX = (int)std::floor(worldX / 30.0f);
			int gY = (int)std::floor(worldY / 30.0f);
			if (cb_OnMga1CanvasAction) cb_OnMga1CanvasAction(gX, gY, worldX, worldY, true, false);
			Refresh(false);
		}
	}

	// MGA2
	if (m_isMga2EditMode && m_bomber.config.isBomber) {
		wxPoint upPos = event.GetPosition();
		if (std::hypot(upPos.x - m_rightDownPos.x, upPos.y - m_rightDownPos.y) < 5.0) {
			float worldX = (event.GetX() / m_zoom) - m_camX;
			float worldY = (event.GetY() / m_zoom) - m_camY;
			int tileW = (m_bomber.config.wallXSz > 0) ? m_bomber.config.wallXSz : 40;
			int tileH = (m_bomber.config.wallYSz > 0) ? m_bomber.config.wallYSz : 40;
			int gX = (int)std::floor(worldX / tileW);
			int gY = (int)std::floor(worldY / tileH);

			if (cb_OnMga2CanvasAction) {
				cb_OnMga2CanvasAction(gX, gY, worldX, worldY, true, false);
			}
			Refresh(false);
		}
	}

	// MGA3
	if (m_isMga3EditMode && (m_laser.config.isLaser || m_soko.config.isSoko || m_worm.config.isWorm)) {
		wxPoint upPos = event.GetPosition();
		if (std::hypot(upPos.x - m_rightDownPos.x, upPos.y - m_rightDownPos.y) < 5.0) {
			float worldX = (event.GetX() / m_zoom) - m_camX;
			float worldY = (event.GetY() / m_zoom) - m_camY;
			int tileW, tileH, cols, rows;
			GetActiveMga3GridInfo(tileW, tileH, cols, rows);
			int gX = (int)std::floor(worldX / tileW);
			int gY = (int)std::floor(worldY / tileH);

			if (cb_OnMga3CanvasAction) {
				cb_OnMga3CanvasAction(gX, gY, worldX, worldY, true, false);
			}
			Refresh(false);
		}
	}

	// Atomix
	if (m_isAtomixEditMode && m_atomix.config.isAtomix) {
		wxPoint upPos = event.GetPosition();
		if (std::hypot(upPos.x - m_rightDownPos.x, upPos.y - m_rightDownPos.y) < 5.0) {
			float worldX = (event.GetX() / m_zoom) - m_camX;
			float worldY = (event.GetY() / m_zoom) - m_camY;
			int gX = (int)std::floor(worldX / 25.0f);
			int gY = (int)std::floor(worldY / 25.0f);
			if (cb_OnAtomixCanvasAction) cb_OnAtomixCanvasAction(gX, gY, worldX, worldY, true, false);
			Refresh(false);
		}
	}

	// Loco
	if (m_isLocoEditMode && m_loco.config.isLoco) {
		wxPoint upPos = event.GetPosition();
		if (std::hypot(upPos.x - m_rightDownPos.x, upPos.y - m_rightDownPos.y) < 5.0) {
			float worldX = (event.GetX() / m_zoom) - m_camX;
			float worldY = (event.GetY() / m_zoom) - m_camY;
			float tSz = (float)std::max(1, m_loco.tileSize);
			int gX = (int)std::floor((worldX - m_loco.offsetX) / tSz);
			int gY = (int)std::floor((worldY - m_loco.offsetY) / tSz);
			if (cb_OnLocoCanvasAction) cb_OnLocoCanvasAction(gX, gY, worldX, worldY, true, false);
			Refresh(false);
		}
	}

	// UGH
	if (m_isUghEditMode && m_ugh.config.isUgh) {
		wxPoint upPos = event.GetPosition();
		if (std::hypot(upPos.x - m_rightDownPos.x, upPos.y - m_rightDownPos.y) < 5.0) {
			float worldX = (event.GetX() / m_zoom) - m_camX, worldY = (event.GetY() / m_zoom) - m_camY;
			if (cb_OnUghCanvasAction) cb_OnUghCanvasAction((int)std::floor(worldX / 40.0f), (int)std::floor(worldY / 40.0f), worldX, worldY, true, false);
			Refresh(false);
		}
	}

	// Boulder
	if (m_isBoulderEditMode && m_boulder.config.isBoulder) {
		wxPoint upPos = event.GetPosition();
		if (std::hypot(upPos.x - m_rightDownPos.x, upPos.y - m_rightDownPos.y) < 5.0) {
			float worldX = (event.GetX() / m_zoom) - m_camX, worldY = (event.GetY() / m_zoom) - m_camY;
			if (cb_OnBoulderCanvasAction) cb_OnBoulderCanvasAction((int)std::floor(worldX / 32.5f), (int)std::floor(worldY / 32.5f), worldX, worldY, true, false);
			Refresh(false);
		}
	}

	// Ark
	if (m_isArkEditMode && m_ark.config.isArk) {
		wxPoint upPos = event.GetPosition();
		if (std::hypot(upPos.x - m_rightDownPos.x, upPos.y - m_rightDownPos.y) < 5.0) {
			float worldX = (event.GetX() / m_zoom) - m_camX, worldY = (event.GetY() / m_zoom) - m_camY;
			if (cb_OnArkCanvasAction) cb_OnArkCanvasAction((int)std::floor(worldX / m_ark.tileW), (int)std::floor(worldY / m_ark.tileH), worldX, worldY, true, false);
			Refresh(false);
		}
	}

	// Quixy
	if (m_isQuixyEditMode && m_quixy.config.isQuixy) {
		wxPoint upPos = event.GetPosition();
		if (std::hypot(upPos.x - m_rightDownPos.x, upPos.y - m_rightDownPos.y) < 5.0) {
			float worldX = (event.GetX() / m_zoom) - m_camX, worldY = (event.GetY() / m_zoom) - m_camY;
			if (cb_OnQuixyCanvasAction) cb_OnQuixyCanvasAction(worldX, worldY, true, false);
			Refresh(false);
		}
	}

	// Zemepis
	if (m_isZemepisEditMode && m_zemepis.config.isZemepis) {
		wxPoint upPos = event.GetPosition();
		if (std::hypot(upPos.x - m_rightDownPos.x, upPos.y - m_rightDownPos.y) < 5.0) {
			float worldX = (event.GetX() / m_zoom) - m_camX, worldY = (event.GetY() / m_zoom) - m_camY;
			if (cb_OnZemepisCanvasAction) cb_OnZemepisCanvasAction(worldX, worldY, true, false);
			Refresh(false);
		}
	}

	// Omal
	if (m_isOmalEditMode && m_omal.config.isOmal) {
		wxPoint upPos = event.GetPosition();
		if (std::hypot(upPos.x - m_rightDownPos.x, upPos.y - m_rightDownPos.y) < 5.0) {
			float worldX = (event.GetX() / m_zoom) - m_camX, worldY = (event.GetY() / m_zoom) - m_camY;
			if (cb_OnOmalCanvasAction) cb_OnOmalCanvasAction(worldX, worldY, true, false);
		}
	}

	// Pexeso
	if (m_isPexesoEditMode && m_pexeso.config.isPexeso) {
		wxPoint upPos = event.GetPosition();
		if (std::hypot(upPos.x - m_rightDownPos.x, upPos.y - m_rightDownPos.y) < 5.0) {
			float worldX = (event.GetX() / m_zoom) - m_camX, worldY = (event.GetY() / m_zoom) - m_camY;
			if (cb_OnPexesoCanvasAction) cb_OnPexesoCanvasAction(worldX, worldY, true);
		}
	}

	// Puzzle
	if (m_isPuzzleEditMode && m_puzzle.config.isPuzzle) {
		wxPoint upPos = event.GetPosition();
		if (std::hypot(upPos.x - m_rightDownPos.x, upPos.y - m_rightDownPos.y) < 5.0) {
			float worldX = (event.GetX() / m_zoom) - m_camX, worldY = (event.GetY() / m_zoom) - m_camY;
			if (cb_OnPuzzleCanvasAction) cb_OnPuzzleCanvasAction(worldX, worldY, true, false);
		}
	}

	// Puzzle 2
	if (m_isPuzzle2EditMode && m_puzzle2.config.isPuzzle2) {
		wxPoint upPos = event.GetPosition();
		if (std::hypot(upPos.x - m_rightDownPos.x, upPos.y - m_rightDownPos.y) < 5.0) {
			float worldX = (event.GetX() / m_zoom) - m_camX, worldY = (event.GetY() / m_zoom) - m_camY;
			if (cb_OnPuzzle2CanvasAction) cb_OnPuzzle2CanvasAction(worldX, worldY, true, false);
		}
	}

	// Puzzle 3D
	if (m_isPuzzle3dEditMode && m_puzzle3d.config.isPuzzle3d) {
		wxPoint upPos = event.GetPosition();
		if (std::hypot(upPos.x - m_rightDownPos.x, upPos.y - m_rightDownPos.y) < 5.0) {
			float worldX = (event.GetX() / m_zoom) - m_camX, worldY = (event.GetY() / m_zoom) - m_camY;
			if (cb_OnPuzzle3dCanvasAction) cb_OnPuzzle3dCanvasAction(worldX, worldY, true);
		}
	}

	// Krizovka
	if (m_isKrizovkaEditMode && m_krizovka.config.isKrizovka) {
		wxPoint upPos = event.GetPosition();
		if (std::hypot(upPos.x - m_rightDownPos.x, upPos.y - m_rightDownPos.y) < 5.0) {
			float worldX = (event.GetX() / m_zoom) - m_camX, worldY = (event.GetY() / m_zoom) - m_camY;
			if (cb_OnKrizovkaCanvasAction) cb_OnKrizovkaCanvasAction(worldX, worldY, true);
		}
	}

	// English
	if (m_isEnglishEditMode && m_english.config.isEnglish) {
		wxPoint upPos = event.GetPosition();
		if (std::hypot(upPos.x - m_rightDownPos.x, upPos.y - m_rightDownPos.y) < 5.0) {
			float worldX = (event.GetX() / m_zoom) - m_camX, worldY = (event.GetY() / m_zoom) - m_camY;
			if (cb_OnEnglishCanvasAction) cb_OnEnglishCanvasAction(worldX, worldY, true);
		}
	}

	// MainMenu
	if (m_isMainMenuEditMode && m_mainMenu.config.isMainMenu) {
		wxPoint upPos = event.GetPosition();
		if (std::hypot(upPos.x - m_rightDownPos.x, upPos.y - m_rightDownPos.y) < 5.0) {
			float worldX = (event.GetX() / m_zoom) - m_camX;
			float worldY = (event.GetY() / m_zoom) - m_camY;
			if (cb_OnMainMenuCanvasAction) cb_OnMainMenuCanvasAction(worldX, worldY, true, false);
			Refresh(false);
		}
	}

	// MainMenu2
	if (m_isMainMenu2EditMode && m_mainMenu2.config.isMainMenu2) {
		wxPoint upPos = event.GetPosition();
		if (std::hypot(upPos.x - m_rightDownPos.x, upPos.y - m_rightDownPos.y) < 5.0) {
			float worldX = (event.GetX() / m_zoom) - m_camX;
			float worldY = (event.GetY() / m_zoom) - m_camY;
			if (cb_OnMainMenu2CanvasAction) cb_OnMainMenu2CanvasAction(worldX, worldY, true);
		}
	}

	// Gratulace
	if (m_isGratulaceEditMode && m_gratulace.config.isGratulace) {
		wxPoint upPos = event.GetPosition();
		if (std::hypot(upPos.x - m_rightDownPos.x, upPos.y - m_rightDownPos.y) < 5.0) {
			float worldX = (event.GetX() / m_zoom) - m_camX;
			float worldY = (event.GetY() / m_zoom) - m_camY;
			if (cb_OnGratulaceCanvasAction) cb_OnGratulaceCanvasAction(worldX, worldY, true);
		}
	}

	event.Skip();
}

void RomCanvas::OnSize(wxSizeEvent& event) { if (m_needsAutoFit) AutoFit(); Refresh(); event.Skip(); }

// Renders a CBX polygon with angularly sorted vertices, vertex dots, and non-overlapping ID labels.
void RomCanvas::DrawCleanPolygon(wxGraphicsContext* gc, std::vector<wxPoint2DDouble> pts, const wxColour& color, int id, std::vector<wxPoint2DDouble>& drawnLabels) {
	if (pts.size() < 3) return;
	double cx = 0, cy = 0; for (const auto& p : pts) { cx += p.m_x; cy += p.m_y; } cx /= pts.size(); cy /= pts.size();
	std::sort(pts.begin(), pts.end(), [cx, cy](const wxPoint2DDouble& a, const wxPoint2DDouble& b) { return std::atan2(a.m_y - cy, a.m_x - cx) < std::atan2(b.m_y - cy, b.m_x - cx); });
	gc->SetPen(wxPen(wxColour(color.Red(), color.Green(), color.Blue(), 255), 3)); gc->SetBrush(wxBrush(wxColour(color.Red(), color.Green(), color.Blue(), 40)));
	wxGraphicsPath path = gc->CreatePath(); path.MoveToPoint(pts[0]);
	for (size_t p = 1; p < pts.size(); ++p) path.AddLineToPoint(pts[p]);
	path.CloseSubpath(); gc->FillPath(path); gc->StrokePath(path);
	gc->SetBrush(wxBrush(wxColour(255, 255, 255, 200))); gc->SetPen(*wxTRANSPARENT_PEN);
	for (size_t i = 0; i < pts.size(); ++i) {
		gc->DrawEllipse(pts[i].m_x - 3, pts[i].m_y - 3, 6, 6);
		int overlap = 0; for (const auto& dl : drawnLabels) { if (std::abs(dl.m_x - pts[i].m_x) < 15.0 && std::abs(dl.m_y - pts[i].m_y) < 15.0) overlap++; } drawnLabels.push_back(pts[i]);
		gc->SetFont(wxFont(9, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), wxColour(200, 200, 200));
		gc->DrawText(std::to_string(i), pts[i].m_x + 5, pts[i].m_y + 5 + (overlap * 12));
	}
	int centerOverlap = 0; for (const auto& dl : drawnLabels) if (std::abs(dl.m_x - cx) < 15.0 && std::abs(dl.m_y - cy) < 15.0) centerOverlap++; drawnLabels.push_back(wxPoint2DDouble(cx, cy));
	gc->SetFont(wxFont(12, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), wxColour(255, 255, 255));
	gc->DrawText(wxString::Format("[%d]", id), cx - 10, cy - 10 + (centerOverlap * 14));
}

// Main composite paint routine (Direct2D GPU-accelerated when available):
// renders backdrop, active minigame module + edit overlays, room sprites (with LAY parallax),
// FLT filters, CBX polygons, PTH paths, LAY depth lines, ANS dialogue anchors, rulers, and HUD.
void RomCanvas::OnPaint(wxPaintEvent& event) {
	wxPaintDC dc(this); wxSize size = GetClientSize();
	bool isDark = wxSystemSettings::GetAppearance().IsDark();
	dc.SetBrush(wxBrush(isDark ? wxColour(30, 30, 30) : wxColour(242, 244, 248))); dc.SetPen(*wxTRANSPARENT_PEN); dc.DrawRectangle(0, 0, size.GetWidth(), size.GetHeight());
	if (!m_isLoaded) { dc.SetTextForeground(isDark ? wxColour(150, 150, 150) : wxColour(100, 105, 115)); wxString msg = L"Zvolte .rom soubor k zobrazení kompozice"; wxSize textSize = dc.GetTextExtent(msg); dc.DrawText(msg, (size.GetWidth() - textSize.GetWidth()) / 2, (size.GetHeight() - textSize.GetHeight()) / 2); return; }

	// Prefer Direct2D GPU renderer on Windows, falling back to default wxGraphicsContext
	wxGraphicsContext* gc = nullptr;
#ifdef __WXMSW__
#if wxUSE_GRAPHICS_DIRECT2D
	wxGraphicsRenderer* d2dRenderer = wxGraphicsRenderer::GetDirect2DRenderer();
	if (d2dRenderer) {
		gc = d2dRenderer->CreateContext(dc);
	}
#endif
#endif
	if (!gc) {
		gc = wxGraphicsContext::Create(dc);
	}
	if (!gc) return;

	gc->Scale(m_zoom, m_zoom); gc->Translate(m_camX, m_camY);

	// 1. Room or minigame background
	if (m_showBck) {
		if (m_pac.config.isCustomBlud) m_pac.DrawBackground(gc, m_roomWidth, m_roomHeight, m_useWhiteBackground);
		else if (m_laser.config.isLaser) m_laser.DrawBackground(gc, m_roomWidth, m_roomHeight, m_useWhiteBackground);
		else if (m_mainMenu2.config.isMainMenu2) m_mainMenu2.DrawBackground(gc);
		else if (m_gratulace.config.isGratulace && !m_useWhiteBackground && !m_customBackground.IsOk()) {
			if (m_currentBackgroundIndex >= 0 && m_currentBackgroundIndex < (int)m_availableBackgrounds.size()) {
				const auto& bg = m_availableBackgrounds[m_currentBackgroundIndex];
				gc->DrawBitmap(bg, 0, 0, bg.GetWidth(), bg.GetHeight());
			}
			else if (m_gratulace.HasBackground()) {
				m_gratulace.DrawBackground(gc);
			}
			else {
				bool drewSprBg = false;
				for (const auto& spr : m_sceneSprites) {
					if (spr.bmp.IsOk() && spr.bmp.GetWidth() >= 640 && spr.bmp.GetHeight() >= 480) {
						gc->DrawBitmap(spr.bmp, 0, 0, spr.bmp.GetWidth(), spr.bmp.GetHeight());
						drewSprBg = true;
						break;
					}
				}
				if (!drewSprBg) {
					gc->SetBrush(wxBrush(wxColour(0, 0, 0)));
					gc->SetPen(*wxTRANSPARENT_PEN);
					gc->DrawRectangle(0, 0, m_roomWidth, m_roomHeight);
				}
			}
		}
		else if (m_bomber.config.isBomber || m_soko.config.isSoko || m_spinda.config.isSpinda || m_platfus.config.isPlatfus || m_worm.config.isWorm || m_galao.config.isGalao || m_flappy.config.isFlappy) {
			if (m_useWhiteBackground) {
				gc->SetBrush(wxBrush(wxColour(255, 255, 255)));
				gc->SetPen(*wxTRANSPARENT_PEN);
				gc->DrawRectangle(0, 0, m_roomWidth, m_roomHeight);
			}
		}
		else if (m_ugh.config.isUgh && m_ugh.backBmp.IsOk()) gc->DrawBitmap(m_ugh.backBmp, 0, 0, m_ugh.backBmp.GetWidth(), m_ugh.backBmp.GetHeight());
		else if (m_useWhiteBackground) { gc->SetBrush(wxBrush(wxColour(255, 255, 255))); gc->SetPen(*wxTRANSPARENT_PEN); gc->DrawRectangle(0, 0, m_roomWidth, m_roomHeight); }
		else if (m_customBackground.IsOk()) gc->DrawBitmap(m_customBackground, 0, 0, m_customBackground.GetWidth(), m_customBackground.GetHeight());
		else if (m_currentBackgroundIndex >= 0 && m_currentBackgroundIndex < (int)m_availableBackgrounds.size()) gc->DrawBitmap(m_availableBackgrounds[m_currentBackgroundIndex], 0, 0, m_availableBackgrounds[m_currentBackgroundIndex].GetWidth(), m_availableBackgrounds[m_currentBackgroundIndex].GetHeight());
		else { gc->SetBrush(wxBrush(wxColour(0, 0, 0))); gc->SetPen(*wxTRANSPARENT_PEN); gc->DrawRectangle(0, 0, m_roomWidth, m_roomHeight); }
	}

	// 2. Active minigame modules & edit-mode overlays (grids, brush cursors, selection boxes)
	if (m_ugh.config.isUgh) {
		m_ugh.Draw(gc);
		if (m_isUghEditMode) {
			const int tileW = 40, tileH = 40, cols = 20, rows = 15;
			if (m_ughSelectedCell.x >= 0 && m_ughSelectedCell.y >= 0 && m_ughSelectedCell.x < cols && m_ughSelectedCell.y < rows) {
				gc->SetPen(wxPen(wxColour(255, 230, 0, 255), 3)); gc->SetBrush(wxBrush(wxColour(255, 230, 0, 40)));
				gc->DrawRectangle(m_ughSelectedCell.x * tileW, m_ughSelectedCell.y * tileH, tileW, tileH);
			}
			if (m_ughToolMode != 6 && m_ughHoverCell.x >= 0 && m_ughHoverCell.y >= 0 && m_ughHoverCell.x < cols && m_ughHoverCell.y < rows) {
				int bw = (m_ughToolMode == 1 || m_ughToolMode == 2) ? m_ughBrushW : 1;
				int bh = (m_ughToolMode == 1 || m_ughToolMode == 2) ? m_ughBrushH : 1;
				gc->SetPen(wxPen(wxColour(0, 220, 255, 220), 2)); gc->SetBrush(wxBrush(wxColour(0, 220, 255, 45)));
				gc->DrawRectangle(m_ughHoverCell.x * tileW, m_ughHoverCell.y * tileH, bw * tileW, bh * tileH);
			}
			if (m_isDraggingUgh && m_ughToolMode == 4 && m_ughRectStart.x >= 0) {
				int x1 = std::max(0, std::min(m_ughRectStart.x, m_ughHoverCell.x)), y1 = std::max(0, std::min(m_ughRectStart.y, m_ughHoverCell.y));
				int x2 = std::min(cols - 1, std::max(m_ughRectStart.x, m_ughHoverCell.x)), y2 = std::min(rows - 1, std::max(m_ughRectStart.y, m_ughHoverCell.y));
				gc->SetPen(wxPen(wxColour(255, 215, 0, 240), 2, wxPENSTYLE_SHORT_DASH)); gc->SetBrush(wxBrush(wxColour(255, 215, 0, 60)));
				gc->DrawRectangle(x1 * tileW, y1 * tileH, (x2 - x1 + 1) * tileW, (y2 - y1 + 1) * tileH);
			}
			if (m_isDrawingUghBubble) {
				double x1 = std::min(m_ughBubbleDrawStart.m_x, m_ughBubbleDrawEnd.m_x);
				double y1 = std::min(m_ughBubbleDrawStart.m_y, m_ughBubbleDrawEnd.m_y);
				double w = std::abs(m_ughBubbleDrawEnd.m_x - m_ughBubbleDrawStart.m_x);
				double h = std::abs(m_ughBubbleDrawEnd.m_y - m_ughBubbleDrawStart.m_y);
				gc->SetPen(wxPen(wxColour(0, 255, 255, 255), 2, wxPENSTYLE_SHORT_DASH));
				gc->SetBrush(wxBrush(wxColour(0, 220, 255, 65)));
				gc->DrawRectangle(x1, y1, w, h);
				gc->SetFont(wxFont(8, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), wxColour(0, 255, 255));
				gc->DrawText(wxString::Format("%dx%d", (int)std::round(w), (int)std::round(h)), x1 + 4, y1 + 4);
			}
		}
	}

	if (m_pac.config.isCustomBlud) {
		m_pac.Draw(gc);
		if (m_isMga0EditMode) {
			int tileW = (m_pac.config.wallXSz > 0) ? m_pac.config.wallXSz : 40;
			int tileH = (m_pac.config.wallYSz > 0) ? m_pac.config.wallYSz : 40;
			const int cols = 100, rows = 80;

			if (m_mga0ShowGrid && m_zoom >= 0.25f) {
				int startCol = std::max(0, (int)std::floor(-m_camX / tileW) - 1);
				int endCol = std::min(cols, (int)std::ceil((size.GetWidth() / m_zoom - m_camX) / tileW) + 1);
				int startRow = std::max(0, (int)std::floor(-m_camY / tileH) - 1);
				int endRow = std::min(rows, (int)std::ceil((size.GetHeight() / m_zoom - m_camY) / tileH) + 1);

				gc->SetPen(wxPen(wxColour(255, 255, 255, 35), 1, wxPENSTYLE_SOLID));
				wxGraphicsPath gridPath = gc->CreatePath();
				for (int x = startCol; x <= endCol; ++x) {
					gridPath.MoveToPoint(x * tileW, startRow * tileH);
					gridPath.AddLineToPoint(x * tileW, endRow * tileH);
				}
				for (int y = startRow; y <= endRow; ++y) {
					gridPath.MoveToPoint(startCol * tileW, y * tileH);
					gridPath.AddLineToPoint(endCol * tileW, y * tileH);
				}
				gc->StrokePath(gridPath);
			}

			if (m_mga0SelectedCell.x >= 0 && m_mga0SelectedCell.y >= 0 &&
				m_mga0SelectedCell.x < cols && m_mga0SelectedCell.y < rows) {
				gc->SetPen(wxPen(wxColour(255, 230, 0, 255), 3, wxPENSTYLE_SOLID));
				gc->SetBrush(wxBrush(wxColour(255, 230, 0, 40)));
				gc->DrawRectangle(m_mga0SelectedCell.x * tileW, m_mga0SelectedCell.y * tileH, tileW, tileH);
			}

			if (m_mga0HoverCell.x >= 0 && m_mga0HoverCell.y >= 0 &&
				m_mga0HoverCell.x < cols && m_mga0HoverCell.y < rows) {
				int bw = (m_mga0ToolMode == 1 || m_mga0ToolMode == 2) ? m_mga0BrushW : 1;
				int bh = (m_mga0ToolMode == 1 || m_mga0ToolMode == 2) ? m_mga0BrushH : 1;
				gc->SetPen(wxPen(wxColour(0, 220, 255, 220), 2));
				gc->SetBrush(wxBrush(wxColour(0, 220, 255, 45)));
				gc->DrawRectangle(m_mga0HoverCell.x * tileW, m_mga0HoverCell.y * tileH, bw * tileW, bh * tileH);
			}

			if (m_isDraggingMga0 && m_mga0ToolMode == 4 && m_mga0RectStart.x >= 0) {
				int x1 = std::max(0, std::min(m_mga0RectStart.x, m_mga0HoverCell.x));
				int y1 = std::max(0, std::min(m_mga0RectStart.y, m_mga0HoverCell.y));
				int x2 = std::min(cols - 1, std::max(m_mga0RectStart.x, m_mga0HoverCell.x));
				int y2 = std::min(rows - 1, std::max(m_mga0RectStart.y, m_mga0HoverCell.y));
				gc->SetPen(wxPen(wxColour(255, 215, 0, 240), 2, wxPENSTYLE_SHORT_DASH));
				gc->SetBrush(wxBrush(wxColour(255, 215, 0, 60)));
				gc->DrawRectangle(x1 * tileW, y1 * tileH, (x2 - x1 + 1) * tileW, (y2 - y1 + 1) * tileH);
			}
		}
	}

	if (m_laser.config.isLaser) m_laser.Draw(gc);
	if (m_bomber.config.isBomber) {
		m_bomber.Draw(gc, m_camX, m_camY, m_zoom, size.GetWidth(), size.GetHeight());

		if (m_isMga2EditMode) {
			int tileW = (m_bomber.config.wallXSz > 0) ? m_bomber.config.wallXSz : 40;
			int tileH = (m_bomber.config.wallYSz > 0) ? m_bomber.config.wallYSz : 40;
			int cols = 100, rows = 80;
			auto it = m_bomber.config.levels.find(m_bomber.selectedLevel);
			if (it != m_bomber.config.levels.end() && !it->second.lines.empty()) {
				rows = it->second.lines.rbegin()->first + 1;
				cols = (int)it->second.lines.begin()->second.length();
			}

			// Viewport-culled solid grid batch
			int startCol = std::max(0, (int)std::floor(-m_camX / tileW) - 1);
			int endCol = std::min(cols, (int)std::ceil((size.GetWidth() / m_zoom - m_camX) / tileW) + 1);
			int startRow = std::max(0, (int)std::floor(-m_camY / tileH) - 1);
			int endRow = std::min(rows, (int)std::ceil((size.GetHeight() / m_zoom - m_camY) / tileH) + 1);

			if (m_mga2ShowGrid && m_zoom >= 0.25f) {
				gc->SetPen(wxPen(wxColour(255, 255, 255, 30), 1, wxPENSTYLE_SOLID));
				wxGraphicsPath gridPath = gc->CreatePath();
				for (int x = startCol; x <= endCol; ++x) {
					gridPath.MoveToPoint(x * tileW, startRow * tileH);
					gridPath.AddLineToPoint(x * tileW, endRow * tileH);
				}
				for (int y = startRow; y <= endRow; ++y) {
					gridPath.MoveToPoint(startCol * tileW, y * tileH);
					gridPath.AddLineToPoint(endCol * tileW, y * tileH);
				}
				gc->StrokePath(gridPath);
			}

			if (m_mga2HoverCell.x >= 0 && m_mga2HoverCell.y >= 0 && m_mga2HoverCell.x < cols && m_mga2HoverCell.y < rows) {
				int bw = (m_mga2ToolMode == 1 || m_mga2ToolMode == 2) ? m_mga2BrushW : 1;
				int bh = (m_mga2ToolMode == 1 || m_mga2ToolMode == 2) ? m_mga2BrushH : 1;
				gc->SetPen(wxPen(wxColour(0, 220, 255, 220), 2));
				gc->SetBrush(wxBrush(wxColour(0, 220, 255, 45)));
				gc->DrawRectangle(m_mga2HoverCell.x * tileW, m_mga2HoverCell.y * tileH, bw * tileW, bh * tileH);
			}

			if (m_isDraggingMga2 && m_mga2ToolMode == 4 && m_mga2RectStart.x >= 0) {
				int x1 = std::min(m_mga2RectStart.x, m_mga2HoverCell.x);
				int y1 = std::min(m_mga2RectStart.y, m_mga2HoverCell.y);
				int x2 = std::max(m_mga2RectStart.x, m_mga2HoverCell.x);
				int y2 = std::max(m_mga2RectStart.y, m_mga2HoverCell.y);
				gc->SetPen(wxPen(wxColour(255, 215, 0, 240), 2, wxPENSTYLE_SHORT_DASH));
				gc->SetBrush(wxBrush(wxColour(255, 215, 0, 60)));
				gc->DrawRectangle(x1 * tileW, y1 * tileH, (x2 - x1 + 1) * tileW, (y2 - y1 + 1) * tileH);
			}
		}
	}
	if (m_soko.config.isSoko) m_soko.Draw(gc);
	if (m_spinda.config.isSpinda) m_spinda.Draw(gc);

	if (m_puzzle.config.isPuzzle) {
		m_puzzle.Draw(gc);
		if (m_isPuzzleEditMode && m_puzzlePreviewMode == 1) {
			gc->SetPen(wxPen(wxColour(0, 255, 255, 255), 3, wxPENSTYLE_SHORT_DASH));
			gc->StrokeLine(m_puzzlePrevStart.m_x, m_puzzlePrevStart.m_y, m_puzzlePrevEnd.m_x, m_puzzlePrevEnd.m_y);
		}
		else if (m_isPuzzleEditMode && m_puzzlePreviewMode == 2) {
			double x1 = std::min(m_puzzlePrevStart.m_x, m_puzzlePrevEnd.m_x);
			double y1 = std::min(m_puzzlePrevStart.m_y, m_puzzlePrevEnd.m_y);
			double w = std::abs(m_puzzlePrevEnd.m_x - m_puzzlePrevStart.m_x);
			double h = std::abs(m_puzzlePrevEnd.m_y - m_puzzlePrevStart.m_y);
			gc->SetPen(wxPen(wxColour(255, 215, 0, 255), 2, wxPENSTYLE_SHORT_DASH));
			gc->SetBrush(wxBrush(wxColour(255, 215, 0, 55)));
			gc->DrawRectangle(x1, y1, w, h);
		}
	}

	if (m_loco.config.isLoco) {
		m_loco.Draw(gc, m_decodedGfx);
		if (m_isLocoEditMode) {
			const int cols = 12, rows = 10;
			float offX = m_loco.offsetX, offY = m_loco.offsetY;
			int tileW = std::max(1, m_loco.tileSize), tileH = tileW;

			if (m_locoSelectedCell.x >= 0 && m_locoSelectedCell.y >= 0 &&
				m_locoSelectedCell.x < cols && m_locoSelectedCell.y < rows) {
				gc->SetPen(wxPen(wxColour(255, 230, 0, 255), 3, wxPENSTYLE_SOLID));
				gc->SetBrush(wxBrush(wxColour(255, 230, 0, 40)));
				gc->DrawRectangle(offX + m_locoSelectedCell.x * tileW, offY + m_locoSelectedCell.y * tileH, tileW, tileH);
			}
			if (m_locoHoverCell.x >= 0 && m_locoHoverCell.y >= 0 &&
				m_locoHoverCell.x < cols && m_locoHoverCell.y < rows) {
				int bw = (m_locoToolMode == 1 || m_locoToolMode == 2) ? m_locoBrushW : 1;
				int bh = (m_locoToolMode == 1 || m_locoToolMode == 2) ? m_locoBrushH : 1;
				gc->SetPen(wxPen(wxColour(0, 220, 255, 220), 2));
				gc->SetBrush(wxBrush(wxColour(0, 220, 255, 45)));
				gc->DrawRectangle(offX + m_locoHoverCell.x * tileW, offY + m_locoHoverCell.y * tileH, bw * tileW, bh * tileH);
			}
			if (m_isDraggingLoco && m_locoToolMode == 4 && m_locoRectStart.x >= 0) {
				int x1 = std::max(0, std::min(m_locoRectStart.x, m_locoHoverCell.x));
				int y1 = std::max(0, std::min(m_locoRectStart.y, m_locoHoverCell.y));
				int x2 = std::min(cols - 1, std::max(m_locoRectStart.x, m_locoHoverCell.x));
				int y2 = std::min(rows - 1, std::max(m_locoRectStart.y, m_locoHoverCell.y));
				gc->SetPen(wxPen(wxColour(255, 215, 0, 240), 2, wxPENSTYLE_SHORT_DASH));
				gc->SetBrush(wxBrush(wxColour(255, 215, 0, 60)));
				gc->DrawRectangle(offX + x1 * tileW, offY + y1 * tileH, (x2 - x1 + 1) * tileW, (y2 - y1 + 1) * tileH);
			}
		}
	}

	if (m_platfus.config.isPlatfus) m_platfus.Draw(gc);

	if (m_isMga1EditMode && (m_spinda.config.isSpinda || m_platfus.config.isPlatfus)) {
		const int tileW = 30, tileH = 30, cols = 100, rows = 80;
		int startCol = std::max(0, (int)std::floor(-m_camX / tileW) - 1);
		int endCol = std::min(cols, (int)std::ceil((size.GetWidth() / m_zoom - m_camX) / tileW) + 1);
		int startRow = std::max(0, (int)std::floor(-m_camY / tileH) - 1);
		int endRow = std::min(rows, (int)std::ceil((size.GetHeight() / m_zoom - m_camY) / tileH) + 1);

		if (m_mga1ShowGrid && m_zoom >= 0.25f) {
			gc->SetPen(wxPen(wxColour(255, 255, 255, 30), 1, wxPENSTYLE_SOLID));
			wxGraphicsPath gridPath = gc->CreatePath();
			for (int x = startCol; x <= endCol; ++x) {
				gridPath.MoveToPoint(x * tileW, startRow * tileH);
				gridPath.AddLineToPoint(x * tileW, endRow * tileH);
			}
			for (int y = startRow; y <= endRow; ++y) {
				gridPath.MoveToPoint(startCol * tileW, y * tileH);
				gridPath.AddLineToPoint(endCol * tileW, y * tileH);
			}
			gc->StrokePath(gridPath);
		}

		if (m_mga1SelectedCell.x >= 0 && m_mga1SelectedCell.y >= 0 &&
			m_mga1SelectedCell.x < cols && m_mga1SelectedCell.y < rows) {
			gc->SetPen(wxPen(wxColour(255, 230, 0, 255), 3, wxPENSTYLE_SOLID));
			gc->SetBrush(wxBrush(wxColour(255, 230, 0, 40)));
			gc->DrawRectangle(m_mga1SelectedCell.x * tileW, m_mga1SelectedCell.y * tileH, tileW, tileH);
		}

		// Render numbered creature patrol waypoints
		auto drawWaypointsOverlay = [&](const auto& creatures, const std::string& selectedItem) {
			gc->SetFont(wxFont(9, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), wxColour(255, 255, 255));
			for (size_t i = 0; i < creatures.size(); ++i) {
				const auto& cr = creatures[i];
				if (cr.ways.empty()) continue;
				bool isSelCr = (selectedItem == "creature_" + std::to_string(i));
				wxColour lineCol = isSelCr ? wxColour(255, 230, 0, 240) : wxColour(0, 220, 255, 190);

				gc->SetPen(wxPen(lineCol, isSelCr ? 3 : 2, wxPENSTYLE_SHORT_DASH));
				gc->StrokeLine(cr.x, cr.y, cr.ways[0].x, cr.ways[0].y);
				for (size_t w = 0; w + 1 < cr.ways.size(); ++w) {
					gc->StrokeLine(cr.ways[w].x, cr.ways[w].y, cr.ways[w + 1].x, cr.ways[w + 1].y);
				}

				for (size_t w = 0; w < cr.ways.size(); ++w) {
					double wx = cr.ways[w].x;
					double wy = cr.ways[w].y;
					gc->SetPen(wxPen(wxColour(0, 0, 0, 220), 2));
					gc->SetBrush(wxBrush(isSelCr ? wxColour(255, 215, 0, 255) : wxColour(0, 200, 255, 230)));
					gc->DrawEllipse(wx - 6, wy - 6, 12, 12);

					wxString numStr = wxString::Format("%zu", w);
					double tw = 0, th = 0;
					gc->GetTextExtent(numStr, &tw, &th);
					gc->SetBrush(wxBrush(wxColour(0, 0, 0, 180)));
					gc->SetPen(*wxTRANSPARENT_PEN);
					gc->DrawRoundedRectangle(wx + 7, wy - th / 2 - 2, tw + 6, th + 4, 3);
					gc->DrawText(numStr, wx + 10, wy - th / 2);
				}
			}
			};

		if (m_spinda.config.isSpinda && m_spinda.showPaths && m_spinda.config.levels.count(m_spinda.selectedLevel)) {
			drawWaypointsOverlay(m_spinda.config.levels.at(m_spinda.selectedLevel).creatures, m_spinda.selectedInspectorItem);
		}
		else if (m_platfus.config.isPlatfus && m_platfus.showLinks && m_platfus.config.levels.count(m_platfus.selectedLevel)) {
			drawWaypointsOverlay(m_platfus.config.levels.at(m_platfus.selectedLevel).creatures, m_platfus.selectedInspectorItem);
		}

		if (m_mga1HoverCell.x >= 0 && m_mga1HoverCell.y >= 0 && m_mga1HoverCell.x < cols && m_mga1HoverCell.y < rows) {
			int bw = (m_mga1ToolMode == 1 || m_mga1ToolMode == 2) ? m_mga1BrushW : 1;
			int bh = (m_mga1ToolMode == 1 || m_mga1ToolMode == 2) ? m_mga1BrushH : 1;
			gc->SetPen(wxPen(wxColour(0, 220, 255, 220), 2));
			gc->SetBrush(wxBrush(wxColour(0, 220, 255, 45)));
			gc->DrawRectangle(m_mga1HoverCell.x * tileW, m_mga1HoverCell.y * tileH, bw * tileW, bh * tileH);
		}

		if (m_isDraggingMga1 && m_mga1ToolMode == 4 && m_mga1RectStart.x >= 0) {
			int x1 = std::min(m_mga1RectStart.x, m_mga1HoverCell.x);
			int y1 = std::min(m_mga1RectStart.y, m_mga1HoverCell.y);
			int x2 = std::max(m_mga1RectStart.x, m_mga1HoverCell.x);
			int y2 = std::max(m_mga1RectStart.y, m_mga1HoverCell.y);
			gc->SetPen(wxPen(wxColour(255, 215, 0, 240), 2, wxPENSTYLE_SHORT_DASH));
			gc->SetBrush(wxBrush(wxColour(255, 215, 0, 60)));
			gc->DrawRectangle(x1 * tileW, y1 * tileH, (x2 - x1 + 1) * tileW, (y2 - y1 + 1) * tileH);
		}
	}

	if (m_worm.config.isWorm) m_worm.Draw(gc);

	if (m_isMga3EditMode && (m_laser.config.isLaser || m_soko.config.isSoko || m_worm.config.isWorm)) {
		int tileW, tileH, cols, rows;
		GetActiveMga3GridInfo(tileW, tileH, cols, rows);

		int startCol = std::max(0, (int)std::floor(-m_camX / tileW) - 1);
		int endCol = std::min(cols, (int)std::ceil((size.GetWidth() / m_zoom - m_camX) / tileW) + 1);
		int startRow = std::max(0, (int)std::floor(-m_camY / tileH) - 1);
		int endRow = std::min(rows, (int)std::ceil((size.GetHeight() / m_zoom - m_camY) / tileH) + 1);

		if (m_mga3ShowGrid && m_zoom >= 0.25f) {
			gc->SetPen(wxPen(wxColour(255, 255, 255, 30), 1, wxPENSTYLE_SOLID));
			wxGraphicsPath gridPath = gc->CreatePath();
			for (int x = startCol; x <= endCol; ++x) {
				gridPath.MoveToPoint(x * tileW, startRow * tileH);
				gridPath.AddLineToPoint(x * tileW, endRow * tileH);
			}
			for (int y = startRow; y <= endRow; ++y) {
				gridPath.MoveToPoint(startCol * tileW, y * tileH);
				gridPath.AddLineToPoint(endCol * tileW, y * tileH);
			}
			gc->StrokePath(gridPath);
		}

		if (m_mga3HoverCell.x >= 0 && m_mga3HoverCell.y >= 0 && m_mga3HoverCell.x < cols && m_mga3HoverCell.y < rows) {
			int bw = (m_mga3ToolMode == 1 || m_mga3ToolMode == 2) ? m_mga3BrushW : 1;
			int bh = (m_mga3ToolMode == 1 || m_mga3ToolMode == 2) ? m_mga3BrushH : 1;
			gc->SetPen(wxPen(wxColour(0, 220, 255, 220), 2));
			gc->SetBrush(wxBrush(wxColour(0, 220, 255, 45)));
			gc->DrawRectangle(m_mga3HoverCell.x * tileW, m_mga3HoverCell.y * tileH, bw * tileW, bh * tileH);
		}

		if (m_isDraggingMga3 && m_mga3ToolMode == 4 && m_mga3RectStart.x >= 0) {
			int x1 = std::min(m_mga3RectStart.x, m_mga3HoverCell.x);
			int y1 = std::min(m_mga3RectStart.y, m_mga3HoverCell.y);
			int x2 = std::max(m_mga3RectStart.x, m_mga3HoverCell.x);
			int y2 = std::max(m_mga3RectStart.y, m_mga3HoverCell.y);
			gc->SetPen(wxPen(wxColour(255, 215, 0, 240), 2, wxPENSTYLE_SHORT_DASH));
			gc->SetBrush(wxBrush(wxColour(255, 215, 0, 60)));
			gc->DrawRectangle(x1 * tileW, y1 * tileH, (x2 - x1 + 1) * tileW, (y2 - y1 + 1) * tileH);
		}
	}

	if (m_atomix.config.isAtomix) {
		m_atomix.Draw(gc);
		if (m_isAtomixEditMode) {
			const int tileW = 25, tileH = 25, cols = 32, rows = 24;
			if (m_atomixSelectedCell.x >= 0 && m_atomixSelectedCell.y >= 0 &&
				m_atomixSelectedCell.x < cols && m_atomixSelectedCell.y < rows) {
				gc->SetPen(wxPen(wxColour(255, 230, 0, 255), 3, wxPENSTYLE_SOLID));
				gc->SetBrush(wxBrush(wxColour(255, 230, 0, 40)));
				gc->DrawRectangle(m_atomixSelectedCell.x * tileW, m_atomixSelectedCell.y * tileH, tileW, tileH);
			}
			if (m_atomixHoverCell.x >= 0 && m_atomixHoverCell.y >= 0 &&
				m_atomixHoverCell.x < cols && m_atomixHoverCell.y < rows) {
				int bw = (m_atomixToolMode == 1 || m_atomixToolMode == 2) ? m_atomixBrushW : 1;
				int bh = (m_atomixToolMode == 1 || m_atomixToolMode == 2) ? m_atomixBrushH : 1;
				gc->SetPen(wxPen(wxColour(0, 220, 255, 220), 2));
				gc->SetBrush(wxBrush(wxColour(0, 220, 255, 45)));
				gc->DrawRectangle(m_atomixHoverCell.x * tileW, m_atomixHoverCell.y * tileH, bw * tileW, bh * tileH);
			}
			if (m_isDraggingAtomix && m_atomixToolMode == 4 && m_atomixRectStart.x >= 0) {
				int x1 = std::min(m_atomixRectStart.x, m_atomixHoverCell.x);
				int y1 = std::min(m_atomixRectStart.y, m_atomixHoverCell.y);
				int x2 = std::max(m_atomixRectStart.x, m_atomixHoverCell.x);
				int y2 = std::max(m_atomixRectStart.y, m_atomixHoverCell.y);
				gc->SetPen(wxPen(wxColour(255, 215, 0, 240), 2, wxPENSTYLE_SHORT_DASH));
				gc->SetBrush(wxBrush(wxColour(255, 215, 0, 60)));
				gc->DrawRectangle(x1 * tileW, y1 * tileH, (x2 - x1 + 1) * tileW, (y2 - y1 + 1) * tileH);
			}
		}
	}

	if (m_ark.config.isArk) {
		m_ark.Draw(gc);
		if (m_isArkEditMode) {
			const float tw = m_ark.tileW, th = m_ark.tileH;
			const int cols = 31, rows = 40;
			if (m_arkSelectedCell.x >= 0 && m_arkSelectedCell.y >= 0 && m_arkSelectedCell.x < cols && m_arkSelectedCell.y < rows) {
				gc->SetPen(wxPen(wxColour(255, 230, 0, 255), 3)); gc->SetBrush(wxBrush(wxColour(255, 230, 0, 40)));
				gc->DrawRectangle(m_arkSelectedCell.x * tw, m_arkSelectedCell.y * th, tw * 2.0f, th * 2.0f);
			}
			if (m_arkHoverCell.x >= 0 && m_arkHoverCell.y >= 0 && m_arkHoverCell.x < cols && m_arkHoverCell.y < rows) {
				int bw = (m_arkToolMode == 1 || m_arkToolMode == 2) ? m_arkBrushW : 1;
				int bh = (m_arkToolMode == 1 || m_arkToolMode == 2) ? m_arkBrushH : 1;
				gc->SetPen(wxPen(wxColour(0, 220, 255, 220), 2)); gc->SetBrush(wxBrush(wxColour(0, 220, 255, 45)));
				gc->DrawRectangle(m_arkHoverCell.x * tw, m_arkHoverCell.y * th, bw * tw * 2.0f, bh * th * 2.0f);
			}
			if (m_isDraggingArk && m_arkToolMode == 4 && m_arkRectStart.x >= 0) {
				int x1 = std::max(0, std::min(m_arkRectStart.x, m_arkHoverCell.x)), y1 = std::max(0, std::min(m_arkRectStart.y, m_arkHoverCell.y));
				int x2 = std::min(cols - 1, std::max(m_arkRectStart.x, m_arkHoverCell.x)), y2 = std::min(rows - 1, std::max(m_arkRectStart.y, m_arkHoverCell.y));
				gc->SetPen(wxPen(wxColour(255, 215, 0, 240), 2, wxPENSTYLE_SHORT_DASH)); gc->SetBrush(wxBrush(wxColour(255, 215, 0, 60)));
				gc->DrawRectangle(x1 * tw, y1 * th, (x2 - x1 + 1) * tw, (y2 - y1 + 1) * th);
			}
		}
	}
	if (m_galao.config.isGalao) m_galao.Draw(gc);
	if (m_flappy.config.isFlappy) m_flappy.Draw(gc, m_decodedGfx);
	if (m_pexeso.config.isPexeso) m_pexeso.Draw(gc);
	if (m_poems.config.isPoems) m_poems.Draw(gc, m_txfScene);
	if (m_math.config.isMath) m_math.Draw(gc);

	if (m_omal.config.isOmal) {
		m_omal.Draw(gc);
		if (m_isOmalEditMode && m_omalSelectedSegment >= 1 && m_omalSelectedSegment < static_cast<int>(m_omal.coloredLayers.size())) {
			const auto& lay = m_omal.coloredLayers[m_omalSelectedSegment];
			if (lay.bitmap.IsOk()) {
				double sx = 18.0 + lay.offsetX;
				double sy = 89.0 + lay.offsetY;
				double sw = lay.bitmap.GetWidth();
				double sh = lay.bitmap.GetHeight();
				gc->SetPen(wxPen(wxColour(255, 230, 0, 255), 3, wxPENSTYLE_SHORT_DASH));
				gc->SetBrush(wxBrush(wxColour(255, 230, 0, 45)));
				gc->DrawRectangle(sx, sy, sw, sh);

				gc->SetFont(wxFont(9, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), wxColour(255, 230, 0));
				gc->DrawText(wxString::Format("#%d", m_omalSelectedSegment), sx + 4, sy + 4);
			}
		}
	}

	if (m_ksichty.config.isKsichty) m_ksichty.Draw(gc);

	if (m_quixy.config.isQuixy) {
		m_quixy.Draw(gc);
		if (m_isQuixyEditMode) {
			if (m_quixyShowGrid) {
				gc->SetPen(wxPen(wxColour(255, 255, 255, 30), 1, wxPENSTYLE_SOLID));
				wxGraphicsPath gridPath = gc->CreatePath();
				for (int x = 0; x <= 800; x += 25) { gridPath.MoveToPoint(x, 0); gridPath.AddLineToPoint(x, 600); }
				for (int y = 0; y <= 600; y += 25) { gridPath.MoveToPoint(0, y); gridPath.AddLineToPoint(800, y); }
				gc->StrokePath(gridPath);
			}
			if (m_isDrawingQuixyBlock) {
				double x1 = std::min(m_quixyDrawStart.m_x, m_quixyDrawEnd.m_x);
				double y1 = std::min(m_quixyDrawStart.m_y, m_quixyDrawEnd.m_y);
				double w = std::abs(m_quixyDrawEnd.m_x - m_quixyDrawStart.m_x);
				double h = std::abs(m_quixyDrawEnd.m_y - m_quixyDrawStart.m_y);
				gc->SetPen(wxPen(wxColour(0, 255, 255, 255), 2, wxPENSTYLE_SHORT_DASH));
				gc->SetBrush(wxBrush(wxColour(0, 220, 255, 65)));
				gc->DrawRectangle(x1, y1, w, h);
				gc->SetFont(wxFont(8, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), wxColour(0, 255, 255));
				gc->DrawText(wxString::Format("%dx%d", (int)std::round(w), (int)std::round(h)), x1 + 4, y1 + 4);
			}
		}
	}

	if (m_kapky.config.isKapky) m_kapky.Draw(gc);
	if (m_astro.config.isAstro) m_astro.Draw(gc);
	if (m_xixit.config.isXixit) m_xixit.Draw(gc);
	if (m_quickmania.config.isQuickmania) m_quickmania.Draw(gc);
	if (m_keykill.config.isKeyKill) m_keykill.Draw(gc);
	if (m_pisk.config.isPisk) m_pisk.Draw(gc);
	if (m_checkers.config.isCheckers) m_checkers.Draw(gc);

	if (m_zemepis.config.isZemepis) {
		m_zemepis.Draw(gc);
		if (m_isZemepisEditMode) {
			if (m_zemepisShowGrid) {
				gc->SetPen(wxPen(wxColour(255, 255, 255, 30), 1, wxPENSTYLE_SOLID));
				wxGraphicsPath gridPath = gc->CreatePath();
				for (int x = 0; x <= 800; x += 20) { gridPath.MoveToPoint(x, 0); gridPath.AddLineToPoint(x, 600); }
				for (int y = 0; y <= 600; y += 20) { gridPath.MoveToPoint(0, y); gridPath.AddLineToPoint(800, y); }
				gc->StrokePath(gridPath);
			}
			if (m_zemepisSelectedPoint >= 0 && m_zemepis.config.geoPartsData.count(m_zemepis.selectedGeoPart)) {
				const auto& pts = m_zemepis.config.geoPartsData.at(m_zemepis.selectedGeoPart).dataPoints;
				auto it = pts.find(m_zemepisSelectedPoint);
				if (it != pts.end() && it->second.size() >= 3) {
					gc->SetPen(wxPen(wxColour(255, 230, 0, 255), 3));
					gc->SetBrush(wxBrush(wxColour(255, 230, 0, 70)));
					gc->DrawRectangle(it->second[1] - 8, it->second[2] - 8, 16, 16);
				}
			}
		}
	}

	if (m_xquest.config.isXQuest) m_xquest.Draw(gc);
	if (m_atomica.config.isAtomica) m_atomica.Draw(gc);

	if (m_boulder.config.isBoulder) {
		m_boulder.Draw(gc);
		if (m_isBoulderEditMode) {
			const double tileSize = 32.5;
			const int cols = 32, rows = 24;
			if (m_boulderSelectedCell.x >= 0 && m_boulderSelectedCell.y >= 0 && m_boulderSelectedCell.x < cols && m_boulderSelectedCell.y < rows) {
				gc->SetPen(wxPen(wxColour(255, 230, 0, 255), 3)); gc->SetBrush(wxBrush(wxColour(255, 230, 0, 40)));
				gc->DrawRectangle(m_boulderSelectedCell.x * tileSize, m_boulderSelectedCell.y * tileSize, tileSize, tileSize);
			}
			if (m_boulderHoverCell.x >= 0 && m_boulderHoverCell.y >= 0 && m_boulderHoverCell.x < cols && m_boulderHoverCell.y < rows) {
				int bw = (m_boulderToolMode == 1 || m_boulderToolMode == 2) ? m_boulderBrushW : 1;
				int bh = (m_boulderToolMode == 1 || m_boulderToolMode == 2) ? m_boulderBrushH : 1;
				gc->SetPen(wxPen(wxColour(0, 220, 255, 220), 2)); gc->SetBrush(wxBrush(wxColour(0, 220, 255, 45)));
				gc->DrawRectangle(m_boulderHoverCell.x * tileSize, m_boulderHoverCell.y * tileSize, bw * tileSize, bh * tileSize);
			}
			if (m_isDraggingBoulder && m_boulderToolMode == 4 && m_boulderRectStart.x >= 0) {
				int x1 = std::max(0, std::min(m_boulderRectStart.x, m_boulderHoverCell.x)), y1 = std::max(0, std::min(m_boulderRectStart.y, m_boulderHoverCell.y));
				int x2 = std::min(cols - 1, std::max(m_boulderRectStart.x, m_boulderHoverCell.x)), y2 = std::min(rows - 1, std::max(m_boulderRectStart.y, m_boulderHoverCell.y));
				gc->SetPen(wxPen(wxColour(255, 215, 0, 240), 2, wxPENSTYLE_SHORT_DASH)); gc->SetBrush(wxBrush(wxColour(255, 215, 0, 60)));
				gc->DrawRectangle(x1 * tileSize, y1 * tileSize, (x2 - x1 + 1) * tileSize, (y2 - y1 + 1) * tileSize);
			}
		}
	}

	if (m_tapper.config.isTapper) m_tapper.Draw(gc);
	if (m_puzzle3d.config.isPuzzle3d) m_puzzle3d.Draw(gc);
	if (m_puzzle2.config.isPuzzle2) m_puzzle2.Draw(gc);

	if (m_mainMenu.config.isMainMenu) m_mainMenu.Draw(gc, m_txfScene);
	if (m_isMainMenuEditMode && m_mainMenu.config.isMainMenu && cb_OnMainMenuDrawOverlay) {
		cb_OnMainMenuDrawOverlay(gc);
	}

	if (m_mainMenu2.config.isMainMenu2) {
		std::vector<wxBitmap> bgBmps;
		if (m_decodedGfx.count("mainmenu2")) bgBmps = m_decodedGfx["mainmenu2"];
		m_mainMenu2.Draw(gc, m_txfScene, m_cbxScene);
	}
	if (m_gratulace.config.isGratulace) m_gratulace.Draw(gc);
	if (m_krizovka.config.isKrizovka) m_krizovka.Draw(gc, m_txfScene);

	// 3. Standard room layers (SPR with LAY parallax, FLT, CBX, PTH, LAY depth lines, ANS dialogue anchors)
	if (!m_pac.config.isCustomBlud && !m_laser.config.isLaser) {
		if (m_showSpr) {
			auto sortedSprites = m_sceneSprites;
			std::stable_sort(sortedSprites.begin(), sortedSprites.end(), [](const CpalSceneSprite& a, const CpalSceneSprite& b) {
				return a.z > b.z;
				});

			for (const auto& spr : sortedSprites) {
				if (!spr.bmp.IsOk() || spr.isBackground) continue;
				if (!spr.isVisible) continue;

				int offX = 0, offY = 0;
				int exactLayIdx = FindExactLayerIndex(spr.z);

				if (exactLayIdx >= 0 && exactLayIdx < static_cast<int>(m_layScene.layers.size())) {
					if (!m_layScene.layers[exactLayIdx].isVisible) continue;

					offX = static_cast<int>(std::trunc(static_cast<float>(m_testCamX) * m_layScene.layers[exactLayIdx].scaleX));
					offY = static_cast<int>(std::trunc(static_cast<float>(m_testCamY) * m_layScene.layers[exactLayIdx].scaleY));
				}

				int dx = spr.drawPos.x + offX;
				int dy = spr.drawPos.y + offY;

				gc->DrawBitmap(spr.bmp, dx, dy, spr.bmp.GetWidth(), spr.bmp.GetHeight());

				if (!m_cameraTestEnabled) {
					if (m_memo.config.isMemorize && m_memo.selectedInspectorItem == "card_" + std::to_string(spr.id)) {
						gc->SetPen(wxPen(wxColour(255, 255, 0, 255), 4, wxPENSTYLE_SOLID));
						gc->SetBrush(*wxTRANSPARENT_BRUSH);
						gc->DrawRectangle(dx - 2, dy - 2, spr.bmp.GetWidth() + 4, spr.bmp.GetHeight() + 4);
					}
					else {
						int px = spr.pos.x + offX;
						int py = spr.pos.y + offY;

						gc->SetPen(wxPen(wxColour(50, 255, 50, 200), 2, wxPENSTYLE_DOT_DASH));
						gc->SetBrush(*wxTRANSPARENT_BRUSH);
						gc->DrawRectangle(dx, dy, spr.bmp.GetWidth(), spr.bmp.GetHeight());

						// Sprite pivot dot
						gc->SetPen(wxPen(wxColour(255, 50, 50, 255), 1, wxPENSTYLE_SOLID));
						gc->SetBrush(wxBrush(wxColour(255, 50, 50, 255)));
						gc->DrawEllipse(px - 3, py - 3, 6, 6);

						// Sprite ID badge
						wxString idText = wxString::Format("[%d]", spr.sprId);
						gc->SetFont(wxFont(10, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), wxColour(255, 255, 255));
						double textW, textH;
						gc->GetTextExtent(idText, &textW, &textH);

						gc->SetBrush(wxBrush(wxColour(0, 0, 0, 180)));
						gc->SetPen(*wxTRANSPARENT_PEN);
						gc->DrawRectangle(px + 5, py + 5, textW + 6, textH + 4);
						gc->DrawText(idText, px + 8, py + 7);
					}
				}
			}
		}

		// Simulated 800x600 camera test viewport frame
		if (m_cameraTestEnabled || m_testCamX != 0 || m_testCamY != 0) {
			gc->SetPen(wxPen(wxColour(0, 210, 255, 220), 2, wxPENSTYLE_SHORT_DASH));
			gc->SetBrush(*wxTRANSPARENT_BRUSH);
			gc->DrawRectangle(m_testCamX, m_testCamY, 800, 600);
		}

		// Hide logic overlays while testing parallax camera scrolling
		if (!m_cameraTestEnabled) {
			if (m_showFlt) {
				for (const auto& flt : m_fltScene.polygons) {
					if (!flt.isVisible || flt.points.size() < 3) continue;
					wxGraphicsPath path = gc->CreatePath();
					path.MoveToPoint(flt.points[0]);
					double cx = 0, cy = 0;
					for (size_t p = 0; p < flt.points.size(); ++p) {
						if (p > 0) path.AddLineToPoint(flt.points[p]);
						cx += flt.points[p].m_x;
						cy += flt.points[p].m_y;
					}
					path.CloseSubpath();
					cx /= flt.points.size();
					cy /= flt.points.size();

					int alpha1 = flt.color.Alpha() == 0 ? 140 : flt.color.Alpha();
					wxColour c1(flt.color.Red(), flt.color.Green(), flt.color.Blue(), alpha1);

					if (flt.isGradient) {
						double maxR = 0;
						for (const auto& pt : flt.points) {
							double r = std::sqrt((pt.m_x - cx) * (pt.m_x - cx) + (pt.m_y - cy) * (pt.m_y - cy));
							if (r > maxR) maxR = r;
						}
						int alpha2 = flt.colorEdge.Alpha() == 0 ? 140 : flt.colorEdge.Alpha();
						wxColour c2(flt.colorEdge.Red(), flt.colorEdge.Green(), flt.colorEdge.Blue(), alpha2);
						gc->SetBrush(gc->CreateRadialGradientBrush(cx, cy, cx, cy, maxR, c1, c2));
					}
					else {
						gc->SetBrush(wxBrush(c1));
					}

					gc->SetPen(wxPen(wxColour(flt.color.Red(), flt.color.Green(), flt.color.Blue(), 255), 3, wxPENSTYLE_DOT));
					gc->FillPath(path);
					gc->StrokePath(path);

					if (flt.isGradient) {
						gc->SetPen(wxPen(wxColour(255, 255, 255, 180), 2, wxPENSTYLE_SOLID));
						gc->StrokeLine(cx - 10, cy, cx + 10, cy);
						gc->StrokeLine(cx, cy - 10, cx, cy + 10);
					}

					gc->SetBrush(wxBrush(wxColour(255, 255, 255, 200)));
					gc->SetPen(*wxTRANSPARENT_PEN);
					for (size_t p = 0; p < flt.points.size(); ++p) {
						gc->DrawEllipse(flt.points[p].m_x - 3, flt.points[p].m_y - 3, 6, 6);
						gc->SetFont(wxFont(9, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), wxColour(220, 220, 220));
						gc->DrawText(std::to_string(p), flt.points[p].m_x + 6, flt.points[p].m_y + 6);
					}

					gc->SetFont(wxFont(9, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), wxColour(255, 255, 255));
					wxString label = wxString::Format("FLT #%d [ID %d] (RGB: %d,%d,%d)", flt.id, flt.filterId, flt.color.Red(), flt.color.Green(), flt.color.Blue());
					double textW, textH;
					gc->GetTextExtent(label, &textW, &textH);
					gc->SetBrush(wxBrush(wxColour(0, 0, 0, 160)));
					gc->SetPen(*wxTRANSPARENT_PEN);
					gc->DrawRectangle(cx - (textW / 2) - 3, cy - (textH / 2) - 2, textW + 6, textH + 4);
					gc->DrawText(label, cx - (textW / 2), cy - (textH / 2));
				}
			}
			std::vector<wxPoint2DDouble> drawnLabels;

			if (m_showCbx) {
				for (const auto& poly : m_cbxScene.polygons) {
					if (poly.isVisible) DrawCleanPolygon(gc, poly.points, poly.color, poly.cbxId, drawnLabels);
				}

				// Highlight selected English lesson/exam/UI CBX polygon with decoded TXF tooltip
				if (m_english.selectedInspectorItem.find("cbx_") == 0) {
					long targetUiId = -1;
					wxString(m_english.selectedInspectorItem).Mid(4).ToLong(&targetUiId);

					for (const auto& poly : m_cbxScene.polygons) {
						if (poly.cbxId == targetUiId && poly.isVisible) {
							wxGraphicsPath hlPath = gc->CreatePath();
							hlPath.MoveToPoint(poly.points[0]);
							for (size_t p = 1; p < poly.points.size(); ++p) hlPath.AddLineToPoint(poly.points[p]);
							hlPath.CloseSubpath();

							gc->SetPen(wxPen(wxColour(0, 0, 0, 120), 6, wxPENSTYLE_LONG_DASH));
							gc->SetBrush(*wxTRANSPARENT_BRUSH);
							gc->StrokePath(hlPath);

							wxString infoTxt = wxString::Format("CBX ID: %d", poly.cbxId);
							bool isUiButton = false;

							if (m_english.config.isEnglish) {
								if (poly.cbxId == m_english.config.exitCbx) { infoTxt = wxString::Format("UI BUTTON: EXIT (ID: %d)", poly.cbxId); isUiButton = true; }
								else if (poly.cbxId == m_english.config.examCbx) { infoTxt = wxString::Format("UI BUTTON: EXAM (ID: %d)", poly.cbxId); isUiButton = true; }
								else if (poly.cbxId == m_english.config.titlesCbx) { infoTxt = wxString::Format("UI BUTTON: TITLES (ID: %d)", poly.cbxId); isUiButton = true; }
								else if (poly.cbxId == m_english.config.learnCbx) { infoTxt = wxString::Format("UI BUTTON: LEARN (ID: %d)", poly.cbxId); isUiButton = true; }
								else {
									int eText = -1, cText = -1, ansId = -1;
									for (const auto& item : m_english.config.lessonItems) {
										if (item.cbxId == poly.cbxId) { eText = item.eTextId; cText = item.cTextId; ansId = item.ansId; break; }
									}
									if (eText == -1) {
										for (const auto& item : m_english.config.examItems) {
											if (item.cbxId == poly.cbxId) { eText = item.textId; ansId = item.ansId; break; }
										}
									}

									if (eText != -1) {
										auto getTxfString = [&](int id) -> wxString {
											for (const auto& entry : m_txfScene.entries) {
												if (entry.id == id) {
													if (m_txfScene.isV42) {
														wxString s = wxString::FromUTF8(entry.rawText.c_str());
														s.Replace("\n", " "); s.Replace("\r", ""); return s;
													}
													else {
														wxCSConv conv1250(wxFONTENCODING_CP1250);
														wxString s(entry.rawText.c_str(), conv1250);
														if (s.IsEmpty()) s = wxString::From8BitData(entry.rawText.c_str());
														s.Replace("\n", " "); s.Replace("\r", ""); return s;
													}
												}
											}
											return "[Nenalezeno]";
											};

										wxString engStr = wxString::Format("ENG [%d]: %s", eText, getTxfString(eText).c_str());
										infoTxt = engStr + wxString::Format("\nANS: %d\nTRUE ID: %d", ansId, poly.cbxId);

										if (cText != -1) {
											wxString czeStr = wxString::Format("CZE [%d]: %s", cText, getTxfString(cText).c_str());
											infoTxt = engStr + "\n" + czeStr + wxString::Format("\nANS: %d\nTRUE ID: %d", ansId, poly.cbxId);
										}
									}
								}
							}

							double cx = 0, cy = 0;
							for (const auto& pt : poly.points) { cx += pt.m_x; cy += pt.m_y; }
							cx /= poly.points.size(); cy /= poly.points.size();

							gc->SetFont(wxFont(11, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), *wxWHITE);
							double tW, tH;
							gc->GetTextExtent(infoTxt, &tW, &tH);

							gc->SetPen(wxPen(*wxWHITE, 1, wxPENSTYLE_SOLID));
							if (isUiButton) gc->SetBrush(wxBrush(wxColour(180, 0, 0, 220)));
							else gc->SetBrush(wxBrush(wxColour(0, 0, 0, 220)));

							gc->DrawRectangle(cx + 10, cy + 10, tW + 10, tH + 10);
							gc->DrawText(infoTxt, cx + 15, cy + 15);
							break;
						}
					}
				}
			}

			if (m_showPth) {
				for (const auto& path : m_pthScene.paths) {
					if (!path.isVisible || path.contours.empty()) continue;

					gc->SetPen(wxPen(wxColour(path.color.Red(), path.color.Green(), path.color.Blue(), 255), 3, wxPENSTYLE_LONG_DASH));
					gc->SetBrush(wxBrush(wxColour(path.color.Red(), path.color.Green(), path.color.Blue(), 60)));

					wxGraphicsPath gpath = gc->CreatePath();

					for (const auto& contour : path.contours) {
						if (contour.size() > 2) {
							gpath.MoveToPoint(contour[0]);
							for (size_t p = 1; p < contour.size(); ++p) {
								gpath.AddLineToPoint(contour[p]);
							}
							gpath.CloseSubpath();
						}
						else if (contour.size() == 2) {
							gc->SetPen(wxPen(wxColour(path.color.Red(), path.color.Green(), path.color.Blue(), 255), 5, wxPENSTYLE_LONG_DASH));
							gc->StrokeLine(contour[0].m_x, contour[0].m_y, contour[1].m_x, contour[1].m_y);
						}
					}

					gc->FillPath(gpath, wxODDEVEN_RULE);
					gc->StrokePath(gpath);

					gc->SetBrush(wxBrush(path.color));
					gc->SetPen(*wxTRANSPARENT_PEN);

					int contourIdx = 0;
					for (const auto& contour : path.contours) {
						for (size_t i = 0; i < contour.size(); ++i) {
							gc->DrawRectangle(contour[i].m_x - 5, contour[i].m_y - 5, 10, 10);
							int overlap = 0;
							for (const auto& dl : drawnLabels) {
								if (std::abs(dl.m_x - contour[i].m_x) < 15.0 && std::abs(dl.m_y - contour[i].m_y) < 15.0) overlap++;
							}
							drawnLabels.push_back(contour[i]);
							gc->SetFont(wxFont(9, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), wxColour(255, 255, 255));
							gc->DrawText(wxString::Format("P%d.%d-%d", path.id, contourIdx, (int)i), contour[i].m_x + 6, contour[i].m_y + 6 + (overlap * 12));
						}
						contourIdx++;
					}
				}
			}

			// LAY Z-depth threshold lines
			if (m_showLay && !m_layScene.layers.empty()) {
				for (size_t i = 0; i < m_layScene.layers.size(); ++i) {
					const auto& lay = m_layScene.layers[i];
					int lineY = 100 + (int)i * 60;
					for (const auto& spr : m_sceneSprites) {
						if (spr.sprId == lay.thresholdId) {
							lineY = spr.pos.y;
							break;
						}
					}
					gc->SetPen(wxPen(wxColour(0, 220, 255, 200), 2, wxPENSTYLE_SHORT_DASH));
					gc->StrokeLine(0, lineY, m_roomWidth, lineY);

					wxString layTxt = wxString::Format("LAY #%d (ID: %d | Scale: %.2f, %.2f | ThrID: %d)", (int)i, lay.layerId, lay.scaleX, lay.scaleY, lay.thresholdId);
					gc->SetFont(wxFont(9, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), wxColour(0, 220, 255));
					double tw, th;
					gc->GetTextExtent(layTxt, &tw, &th);
					gc->SetBrush(wxBrush(wxColour(0, 0, 0, 170)));
					gc->SetPen(*wxTRANSPARENT_PEN);
					gc->DrawRectangle(10, lineY - th - 4, tw + 8, th + 4);
					gc->DrawText(layTxt, 14, lineY - th - 2);
				}
			}

			// ANS dialogue anchor markers
			if (m_showAns && !m_ansScene.objects.empty()) {
				for (size_t i = 0; i < m_ansScene.objects.size(); ++i) {
					const auto& obj = m_ansScene.objects[i];
					if (obj.isVisible == 0) continue;

					bool isDef = (obj.isDefault != 0);
					wxString charName = (obj.personId >= 0) ? PidGetCharacterName(obj.personId) : wxString(L"Vlastní (-1)");
					wxString label = wxString::Format(L"[%d] %s", obj.channelId, charName.c_str());
					wxString coordStr = wxString::Format("X: %d | Y: %d", obj.x, obj.y);

					// Resolve speaker color from persons.pid, falling back to legacyTextColor / white
					wxColour textColor;
					if (obj.personId >= 0 && m_pidMap.count(obj.personId)) {
						textColor = m_pidMap[obj.personId].color;
					}
					else {
						textColor = wxColour((obj.legacyTextColor >> 16) & 0xFF, (obj.legacyTextColor >> 8) & 0xFF, obj.legacyTextColor & 0xFF);
						if (textColor.Red() == 0 && textColor.Green() == 0 && textColor.Blue() == 0) {
							textColor = wxColour(255, 255, 255);
						}
					}

					double boxW = 190.0;
					double boxH = 38.0;
					double boxX = obj.x - boxW / 2.0;
					double boxY = obj.y - boxH / 2.0;

					gc->SetBrush(wxBrush(wxColour(15, 15, 15, 210)));
					gc->SetPen(wxPen(textColor, isDef ? 2 : 1, isDef ? wxPENSTYLE_SOLID : wxPENSTYLE_SHORT_DASH));
					gc->DrawRoundedRectangle(boxX, boxY, boxW, boxH, 5);

					gc->SetPen(wxPen(wxColour(255, 60, 60, 220), 1));
					gc->StrokeLine(obj.x - 8, obj.y, obj.x + 8, obj.y);
					gc->StrokeLine(obj.x, obj.y - 8, obj.x, obj.y + 8);

					gc->SetFont(wxFont(9, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), textColor);
					gc->DrawText(label, boxX + 8, boxY + 4);

					gc->SetFont(wxFont(8, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_NORMAL), wxColour(190, 190, 190));
					gc->DrawText(coordStr, boxX + 8, boxY + 21);
				}
			}
		}
	}

	if (m_mainMenu.config.isMainMenu) m_mainMenu.Draw(gc, m_txfScene);
	if (m_mainMenu2.config.isMainMenu2) {
		std::vector<wxBitmap> bgBmps;
		if (m_decodedGfx.count("mainmenu2")) bgBmps = m_decodedGfx["mainmenu2"];
		m_mainMenu2.Draw(gc, m_txfScene, m_cbxScene);
	}
	delete gc;

	// 4. Screen-space Puzzle rulers and bottom shortcut HUD
	if ((m_isPuzzleEditMode && m_puzzle.config.isPuzzle && m_puzzle.showRulers) ||
		(m_isPuzzle2EditMode && m_puzzle2.config.isPuzzle2 && m_puzzle2.showRulers) ||
		(m_isPuzzle3dEditMode && m_puzzle3d.config.isPuzzle3d && m_puzzle3d.showRulers)) {
		DrawPuzzleRulers(dc, size);
	}
	dc.SetTextForeground(isDark ? *wxWHITE : wxColour(30, 35, 45)); dc.SetFont(wxFont(9, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_NORMAL)); dc.DrawText(L"Kolečko myši: Lupa | Prostřední tlačítko: Posun kamery | Pravé tlačítko: Zrušit výběr", 10, GetClientSize().GetHeight() - 25);
}

// Activates the selected minigame variant (index 0 restores the default unmodified .rom view)
// and configures room dimensions and layer visibility accordingly.
void RomCanvas::SetSelectedMazeIndex(int index) {
	m_selectedMazeIndex = index;

	// Clear all minigame modules to prevent overlap
	m_pac.config = PacmanConfig(); m_pac.mainGfxBmps.clear(); m_pac.ontopGfxBmps.clear(); m_pac.backBmp = wxNullBitmap;
	m_laser.config = LaserConfig(); m_laser.mainGfxBmps.clear(); m_laser.ontopGfxBmps.clear(); m_laser.beamGfxBmps.clear(); m_laser.backBmps.clear(); m_laser.backBmp = wxNullBitmap;
	m_bomber.config = BomberConfig(); m_bomber.mainGfxBmps.clear(); m_bomber.ontopGfxBmps.clear(); m_bomber.creatureGfxBmps.clear(); m_bomber.keyGfxBmps.clear();
	m_soko.config = SokoConfig(); m_soko.mainGfxBmps.clear(); m_soko.ontopGfxBmps.clear(); m_soko.beamGfxBmps.clear(); m_soko.keyGfxBmps.clear(); m_soko.creatureGfxBmps.clear();
	m_spinda.config = SpindaConfig(); m_spinda.mainGfxBmps.clear(); m_spinda.creatureGfxBmps.clear();
	m_platfus.config = PlatfusConfig(); m_platfus.mainGfxBmps.clear();
	m_worm.config = WormConfig(); m_worm.mainGfxBmps.clear(); m_worm.ontopGfxBmps.clear(); m_worm.heroGfxBmps.clear();
	m_atomix.config = AtomixConfig(); m_atomix.gfxBmps.clear();
	m_ark.config = ArkConfig(); m_ark.gfxFiles.clear();
	m_english.config = EnglishConfig();
	m_galao.config = GalaoConfig();
	m_flappy.config = FlappyConfig();
	m_pexeso.config = PexesoConfig();
	m_poems.config = PoemsConfig();
	m_puzzle.config = PuzzleConfig();
	m_ugh.config = UghConfig(); m_ugh.tileBmps.clear(); m_ugh.backBmp = wxNullBitmap;
	m_loco.config = LocoConfig();
	m_memo.config = MemorizeConfig();
	m_math.config = MathConfig();
	m_omal.config = OmalConfig();
	m_ksichty.config = KsichtyConfig();
	m_quixy.config = QuixyConfig();
	m_astro.config = AstroConfig();
	m_xixit.config = XixitConfig();
	m_quickmania.config = QuickmaniaConfig();
	m_pisk.config = PiskConfig();
	m_checkers.config = CheckersConfig();
	m_zemepis.config = ZemepisConfig();
	m_xquest.config = XQuestConfig();
	m_atomica.config = AtomicaConfig();
	m_boulder.config = BoulderConfig();
	m_tapper.config = TapperConfig();
	m_puzzle3d.config = Puzzle3dConfig();
	m_puzzle2.config = Puzzle2Config();
	m_mainMenu.config = MainMenuConfig();
	m_mainMenu2.config = MainMenu2Config();
	m_gratulace.config = GratulaceConfig();
	m_krizovka.config = KrizovkaConfig();

	// Restore default room layer visibility and dimensions
	m_showBck = true;
	m_showSpr = true;
	m_showFlt = true;
	m_showCbx = true;
	m_showPth = true;
	m_showLay = true;
	m_showAns = true;

	if (m_currentBackgroundIndex >= 0 && m_currentBackgroundIndex < (int)m_availableBackgrounds.size()) {
		m_roomWidth = m_availableBackgrounds[m_currentBackgroundIndex].GetWidth();
		m_roomHeight = m_availableBackgrounds[m_currentBackgroundIndex].GetHeight();
	}
	else if (m_romScene.width > 0 && m_romScene.height > 0) {
		m_roomWidth = m_romScene.width;
		m_roomHeight = m_romScene.height;
	}

	for (auto& spr : m_sceneSprites) {
		spr.frameIndex = spr.originalFrameIndex;
		if (m_decodedGfx.count(spr.gfxName) && spr.frameIndex >= 0 && spr.frameIndex < m_decodedGfx[spr.gfxName].size()) {
			spr.bmp = m_decodedGfx[spr.gfxName][spr.frameIndex];
		}
	}

	// Load the selected minigame module
	if (index > 0 && index < m_minigameVariants.size()) {
		const auto& var = m_minigameVariants[index];
		if (var.type == MinigameType::Pacman) {
			m_pac.LoadMinigame(var.name, m_editRoot);
			m_showSpr = false; m_showCbx = false; m_showPth = false; m_showAns = false; m_showFlt = false; m_showLay = false;
			if (!m_pac.config.levels.empty()) {
				const auto& firstLvl = m_pac.config.levels.begin()->second;
				int rows = firstLvl.lines.empty() ? 20 : (firstLvl.lines.rbegin()->first + 1);
				int cols = firstLvl.lines.empty() ? 20 : (int)firstLvl.lines.begin()->second.length();
				int tSz = std::max(1, m_pac.config.wallXSz);
				m_roomWidth = std::max(800, cols * tSz);
				m_roomHeight = std::max(600, rows * tSz);
			}
		}
		else if (var.type == MinigameType::Laser) {
			m_laser.LoadMinigame(var.name, m_editRoot);
			m_showSpr = false; m_showCbx = false; m_showPth = false; m_showAns = false; m_showLay = false;
			m_roomWidth = 1600; m_roomHeight = 1200;
		}
		else if (var.type == MinigameType::Bomber) {
			m_bomber.LoadMinigame(var.name, m_editRoot);
			m_showSpr = false; m_showCbx = false; m_showPth = false; m_showAns = false; m_showLay = false;
			if (!m_bomber.config.levels.empty()) {
				const auto& firstLvl = m_bomber.config.levels.begin()->second;
				int rows = firstLvl.lines.empty() ? 20 : (firstLvl.lines.rbegin()->first + 1);
				int cols = firstLvl.lines.empty() ? 20 : (int)firstLvl.lines.begin()->second.length();
				m_roomWidth = std::max(800, cols * m_bomber.config.wallXSz);
				m_roomHeight = std::max(600, rows * m_bomber.config.wallYSz);
			}
		}
		else if (var.type == MinigameType::Soko) {
			m_soko.LoadMinigame(var.name, m_editRoot);
			m_showSpr = false; m_showCbx = false; m_showPth = false; m_showAns = false; m_showFlt = false; m_showLay = false;
			m_roomWidth = 1600; m_roomHeight = 1200;
		}
		else if (var.type == MinigameType::Spinda) {
			m_spinda.LoadMinigame(var.name, m_editRoot);
			m_showSpr = false; m_showCbx = false; m_showPth = false; m_showAns = false; m_showFlt = false; m_showLay = false;
			m_roomWidth = 3000; m_roomHeight = 2400;
		}
		else if (var.type == MinigameType::Platfus) {
			m_platfus.LoadMinigame(var.name, m_editRoot);
			m_showSpr = false; m_showCbx = false; m_showPth = false; m_showAns = false; m_showFlt = false; m_showLay = false;
			m_roomWidth = 3000; m_roomHeight = 2400;
		}
		else if (var.type == MinigameType::Worm) {
			m_worm.LoadMinigame(var.name, m_editRoot);
			m_showSpr = false; m_showCbx = false; m_showPth = false; m_showAns = false; m_showFlt = false; m_showLay = false;
			m_roomWidth = 800; m_roomHeight = 600;
		}
		else if (var.type == MinigameType::Atomix) {
			m_atomix.LoadMinigame(var.name, m_editRoot);
			m_showSpr = false; m_showCbx = false; m_showPth = false; m_showAns = false; m_showFlt = false; m_showLay = false;
			m_roomWidth = 800; m_roomHeight = 600;
		}
		else if (var.type == MinigameType::Ark) {
			m_ark.LoadMinigame(var.name, m_editRoot);
			m_showSpr = false; m_showCbx = false; m_showPth = false; m_showAns = false; m_showFlt = false; m_showLay = false;
		}
		else if (var.type == MinigameType::English) {
			m_english.LoadMinigame(var.name, m_editRoot);
			m_showSpr = false;
		}
		else if (var.type == MinigameType::Galao) {
			m_galao.LoadMinigame(var.name, m_editRoot);
			m_showSpr = false; m_showCbx = false; m_showPth = false; m_showAns = false; m_showFlt = false; m_showLay = false;
		}
		else if (var.type == MinigameType::Flappy) {
			m_flappy.LoadMinigame(var.name, m_editRoot);
			m_showSpr = false;
		}
		else if (var.type == MinigameType::Pexeso) {
			m_pexeso.LoadMinigame(var.name, m_editRoot);
			m_showSpr = false;
			m_showCbx = false;
		}
		else if (var.type == MinigameType::Poems) {
			m_poems.LoadMinigame(var.name, m_editRoot);
			m_showSpr = false;
			m_showCbx = false;
		}
		else if (var.type == MinigameType::Puzzle) {
			m_puzzle.LoadMinigame(var.name, m_editRoot, m_cdrIssue);
			m_showBck = false;
			m_showSpr = false;
			m_showCbx = false;
			if (m_puzzle.bitmap.IsOk()) {
				m_roomWidth = m_puzzle.bitmap.GetWidth();
				m_roomHeight = m_puzzle.bitmap.GetHeight();
			}
			else {
				m_roomWidth = 600;
				m_roomHeight = 450;
			}
			m_needsAutoFit = true;
			AutoFit();
		}
		else if (var.type == MinigameType::Ugh) {
			m_ugh.LoadMinigame(var.name, m_editRoot, m_cdrIssue);
			m_showSpr = false; m_showCbx = false; m_showPth = false; m_showAns = false; m_showFlt = false; m_showLay = false;
			if (m_ugh.backBmp.IsOk()) {
				m_roomWidth = m_ugh.backBmp.GetWidth();
				m_roomHeight = m_ugh.backBmp.GetHeight();
			}
		}
		else if (var.type == MinigameType::Loco) {
			m_loco.LoadMinigame(var.name, m_editRoot, m_cdrIssue);
			m_showSpr = false; m_showCbx = false; m_showPth = false; m_showAns = false; m_showFlt = false; m_showLay = false;
			m_roomWidth = 800; m_roomHeight = 600;
		}
		else if (var.type == MinigameType::Memo) {
			m_memo.LoadMinigame(var.name, m_editRoot, m_cdrIssue);

			// Load the card GFX sheet specified in the Memorize INI and remap sprite frames
			std::string activeCardGfx = "";
			if (!m_memo.config.cardGfx.empty()) {
				std::filesystem::path realGfx = ResolveRomAssetPath(m_memo.config.cardGfx, m_editRoot);
				if (std::filesystem::exists(realGfx)) {
					activeCardGfx = realGfx.filename().string();
					std::transform(activeCardGfx.begin(), activeCardGfx.end(), activeCardGfx.begin(), ::tolower);
					if (m_decodedGfx.find(activeCardGfx) == m_decodedGfx.end()) {
						auto frames = GfxDecoder::DecodeInRAM(realGfx.string());
						std::vector<wxBitmap> bmps;
						for (const auto& f : frames) bmps.push_back(f.IsOk() ? wxBitmap(f) : wxNullBitmap);
						m_decodedGfx[activeCardGfx] = bmps;
					}
				}
			}

			for (auto& spr : m_sceneSprites) {
				if (m_memo.config.cardMapping.count(spr.id)) {
					int newFrame = m_memo.config.cardMapping[spr.id];
					spr.frameIndex = newFrame;
					std::string targetGfx = (!activeCardGfx.empty() && m_decodedGfx.count(activeCardGfx)) ? activeCardGfx : spr.gfxName;
					if (m_decodedGfx.count(targetGfx) && newFrame >= 0 && newFrame < m_decodedGfx[targetGfx].size()) {
						spr.bmp = m_decodedGfx[targetGfx][newFrame];
					}
				}
			}
		}
		else if (var.type == MinigameType::Math) {
			m_math.LoadMinigame(var.name, m_editRoot, m_cdrIssue);
			m_showSpr = false;
			m_showCbx = false;
		}
		else if (var.type == MinigameType::Omal) {
			m_omal.LoadMinigame(var.name, m_editRoot, m_cdrIssue);
			m_showSpr = false;
			m_showCbx = false;
		}
		else if (var.type == MinigameType::Ksichty) {
			m_ksichty.LoadMinigame(var.name, m_editRoot, m_cdrIssue);
			m_showSpr = false;
			m_showCbx = false;
		}
		else if (var.type == MinigameType::Quixy) {
			m_quixy.LoadMinigame(var.name, m_editRoot, m_cdrIssue, &m_txfScene);
			m_showSpr = false; m_showCbx = false; m_showPth = false; m_showAns = false; m_showFlt = false; m_showLay = false;
			m_roomWidth = 800; m_roomHeight = 600;
		}
		else if (var.type == MinigameType::Kapky) {
			m_kapky.LoadMinigame(var.name, m_editRoot, m_cdrIssue);
			m_showSpr = false; m_showCbx = false; m_showPth = false; m_showAns = false; m_showFlt = false; m_showLay = false;
		}
		else if (var.type == MinigameType::Astro) {
			m_astro.LoadMinigame(var.name, m_editRoot, m_cdrIssue);
			m_showSpr = false; m_showCbx = false; m_showPth = false; m_showAns = false; m_showFlt = false; m_showLay = false;
			m_roomWidth = 800; m_roomHeight = 600;
		}
		else if (var.type == MinigameType::Xixit) {
			m_xixit.LoadMinigame(var.name, m_editRoot, m_cdrIssue);
			m_showSpr = false; m_showCbx = false; m_showPth = false; m_showAns = false; m_showFlt = false; m_showLay = false;
		}
		else if (var.type == MinigameType::Quickmania) {
			m_quickmania.LoadMinigame(var.name, m_editRoot, m_cdrIssue);
		}
		else if (var.type == MinigameType::KeyKill) {
			m_keykill.LoadMinigame(var.name, m_editRoot, m_cdrIssue);
			m_showCbx = false; m_showPth = false; m_showAns = false; m_showFlt = false; m_showLay = false;
		}
		else if (var.type == MinigameType::Pisk) {
			m_pisk.LoadMinigame(var.name, m_editRoot, m_cdrIssue);
			m_showSpr = false; m_showCbx = false; m_showPth = false; m_showAns = false; m_showFlt = false; m_showLay = false;
		}
		else if (var.type == MinigameType::Checkers) {
			m_checkers.LoadMinigame(var.name, m_editRoot, m_cdrIssue);
			m_showSpr = false; m_showCbx = false; m_showPth = false; m_showAns = false; m_showFlt = false; m_showLay = false;
		}
		else if (var.type == MinigameType::Zemepis) {
			m_zemepis.LoadMinigame(var.name, m_editRoot, m_cdrIssue);
			m_showSpr = false;
		}
		else if (var.type == MinigameType::XQuest) {
			m_xquest.LoadMinigame(var.name, m_editRoot, m_cdrIssue);
			m_showCbx = false; m_showPth = false; m_showAns = false; m_showFlt = false; m_showLay = false;
			m_roomWidth = 1200; m_roomHeight = 1100;
		}
		else if (var.type == MinigameType::Atomica) {
			m_atomica.LoadMinigame(var.name, m_editRoot, m_cdrIssue);
			m_showSpr = false; m_showCbx = false; m_showPth = false; m_showAns = false; m_showFlt = false; m_showLay = false;
		}
		else if (var.type == MinigameType::Boulder) {
			m_boulder.LoadMinigame(var.name, m_editRoot, m_cdrIssue);
			m_showSpr = false; m_showCbx = false; m_showPth = false; m_showAns = false; m_showFlt = false; m_showLay = false;
			m_roomWidth = 1040; m_roomHeight = 780;
		}
		else if (var.type == MinigameType::Tapper) {
			m_tapper.LoadMinigame(var.name, m_editRoot, m_cdrIssue);
			m_showSpr = false; m_showCbx = false; m_showPth = false; m_showAns = false; m_showFlt = false; m_showLay = false;
			m_roomWidth = 1040; m_roomHeight = 780;
		}
		else if (var.type == MinigameType::Puzzle3D) {
			m_puzzle3d.LoadMinigame(var.name, m_editRoot, m_cdrIssue);
			m_showCbx = false;
			m_showSpr = false;
		}
		else if (var.type == MinigameType::Puzzle2) {
			m_puzzle2.LoadMinigame(var.name, m_editRoot, m_cdrIssue);
			m_showBck = false;
			m_showSpr = false;
			m_showCbx = false;
			m_roomWidth = m_puzzle2.puzzleWidth;
			m_roomHeight = m_puzzle2.puzzleHeight;
			m_needsAutoFit = true;
			AutoFit();
		}
		else if (var.type == MinigameType::MainMenu) {
			m_mainMenu.LoadMinigame(var.name, m_editRoot, m_cdrIssue);
			m_showSpr = false;
			m_showCbx = false;
		}
		else if (var.type == MinigameType::MainMenu2) {
			m_mainMenu2.LoadMinigame(var.name, m_editRoot, m_cdrIssue);
			m_showSpr = false;
		}
		else if (var.type == MinigameType::Gratulace) {
			m_gratulace.LoadMinigame(var.name, m_editRoot, m_cdrIssue);
			m_showSpr = false;
			m_showCbx = false;
			m_showLay = false;
		}
		else if (var.type == MinigameType::Krizovka) {
			m_krizovka.LoadMinigame(var.name, m_editRoot, m_cdrIssue);
			m_showSpr = false;
			m_showCbx = false;
		}
	}
	Refresh();
}

// Scans cdromek.ini and exported .ini files to discover all registered and unregistered minigame variants for romName.
void RomCanvas::ScanMazeVariants(const std::filesystem::path& editRoot, const std::string& cdrIssue, const std::string& romName) {
	m_minigameVariants.clear();
	m_minigameVariants.push_back({ "--- Výchozí " + romName + ".rom (Bez INI) ---", true, MinigameType::None });

	std::vector<std::string> registeredAreas;
	std::string expectedName = cdrIssue.empty() ? "cdromek.ini" : "cdromek_" + cdrIssue + ".ini";
	std::filesystem::path cdromekPath = ResolveRomAssetPath(expectedName, editRoot);
	if (!std::filesystem::exists(cdromekPath)) cdromekPath = ResolveRomAssetPath("cdromek.ini", editRoot);

	if (std::filesystem::exists(cdromekPath)) {
		std::ifstream file(cdromekPath);
		std::string line, currentSection = "";
		std::map<std::string, std::string> laTypes, laAreas, sectionToLevelIni;
		std::vector<std::string> allSections;
		std::vector<std::string> editSections;

		while (std::getline(file, line)) {
			size_t first = line.find_first_not_of(" \t\r\n\v");
			if (first == std::string::npos) continue;
			line = line.substr(first, (line.find_last_not_of(" \t\r\n\v") - first + 1));
			if (line.empty() || line.find("//") == 0 || line.find(";") == 0) continue;

			if (line.front() == '[' && line.back() == ']') {
				currentSection = line.substr(1, line.size() - 2);
				std::transform(currentSection.begin(), currentSection.end(), currentSection.begin(), ::tolower);
				allSections.push_back(currentSection);
			}
			else {
				size_t eq = line.find('=');
				if (eq != std::string::npos) {
					std::string key = line.substr(0, eq); std::string val = line.substr(eq + 1);
					std::transform(key.begin(), key.end(), key.begin(), ::tolower);
					if (key.find("_typ") != std::string::npos) laTypes[key.substr(0, key.find("_typ"))] = val;
					else if (key.find("_area") != std::string::npos) laAreas[key.substr(0, key.find("_area"))] = val;
					else if (key == "levelini") sectionToLevelIni[currentSection] = std::filesystem::path(val).stem().string();
					else if (key == "edit" && val != "0") editSections.push_back(currentSection);
				}
			}
		}

		// 1. Collect registered areas from _typ=19 entries, explicit levelini= paths, and fallback sections
		for (const auto& pair : laTypes) {
			if (pair.second == "19" && laAreas.count(pair.first)) {
				std::string areaName = laAreas[pair.first];
				std::transform(areaName.begin(), areaName.end(), areaName.begin(), ::tolower);
				if (std::find(registeredAreas.begin(), registeredAreas.end(), areaName) == registeredAreas.end()) {
					registeredAreas.push_back(areaName);
				}
				bool foundExplicitLevelIni = false;
				for (const auto& secPair : sectionToLevelIni) {
					if (secPair.first == areaName || secPair.first.find(areaName + "_") == 0) {
						foundExplicitLevelIni = true;
						if (std::find(registeredAreas.begin(), registeredAreas.end(), secPair.second) == registeredAreas.end()) {
							registeredAreas.push_back(secPair.second);
						}
					}
				}
				// Sections without levelini= (e.g. [platfus] in CDR-18) fall back to blud/blud.ini
				if (!foundExplicitLevelIni) {
					if (std::find(registeredAreas.begin(), registeredAreas.end(), "blud") == registeredAreas.end()) {
						registeredAreas.push_back("blud");
					}
				}
			}
		}

		for (const auto& secPair : sectionToLevelIni) {
			if (std::find(registeredAreas.begin(), registeredAreas.end(), secPair.second) == registeredAreas.end()) {
				registeredAreas.push_back(secPair.second);
			}
		}

		for (const auto& sec : allSections) {
			if (sec.find("atomix") != std::string::npos || sec.find("worm") != std::string::npos || sec.find("platfus") != std::string::npos) {
				if (std::find(registeredAreas.begin(), registeredAreas.end(), sec) == registeredAreas.end()) {
					registeredAreas.push_back(sec);
				}
				if (sec == "platfus" && !sectionToLevelIni.count("platfus")) {
					if (std::find(registeredAreas.begin(), registeredAreas.end(), "blud") == registeredAreas.end()) {
						registeredAreas.push_back("blud");
					}
				}
				if (sec.find("atomix") != std::string::npos) {
					if (std::find(registeredAreas.begin(), registeredAreas.end(), "atomix") == registeredAreas.end()) {
						registeredAreas.push_back("atomix");
					}
				}
			}
		}

		// 2. Inject standalone & INI-section-driven minigame variants
		if (romName == "galao" || romName == "galaoid") {
			for (const auto& sec : allSections) {
				if (sec.find("galao") == 0) {
					bool alreadyAdded = false;
					for (const auto& v : m_minigameVariants) {
						if (v.name == sec && v.type == MinigameType::Galao) alreadyAdded = true;
					}
					if (!alreadyAdded) {
						m_minigameVariants.push_back({ sec, true, MinigameType::Galao });
					}
				}
			}
		}

		FlappyConfig checkFlappy = FlappyDecoder::Decode(romName, editRoot);
		if (checkFlappy.isFlappy) {
			bool alreadyAdded = false;
			for (const auto& v : m_minigameVariants) {
				if (v.name == romName && v.type == MinigameType::Flappy) alreadyAdded = true;
			}
			if (!alreadyAdded) m_minigameVariants.push_back({ romName, true, MinigameType::Flappy });
		}

		PexesoConfig checkPex = PexesoDecoder::Decode(romName, editRoot);
		if (checkPex.isPexeso) {
			bool alreadyAdded = false;
			for (const auto& v : m_minigameVariants) {
				if (v.name == romName && v.type == MinigameType::Pexeso) alreadyAdded = true;
			}
			if (!alreadyAdded) m_minigameVariants.push_back({ romName, true, MinigameType::Pexeso });
		}

		PoemsConfig checkPoems = PoemsDecoder::Decode(romName, editRoot);
		if (checkPoems.isPoems) {
			bool alreadyAdded = false;
			for (const auto& v : m_minigameVariants) {
				if (v.name == romName && v.type == MinigameType::Poems) alreadyAdded = true;
			}
			if (!alreadyAdded) m_minigameVariants.push_back({ romName, true, MinigameType::Poems });
		}

		if (romName.find("puzzle3d") == std::string::npos &&
			romName.find("puzzle_3d") == std::string::npos &&
			romName.find("puzzle2") == std::string::npos) {

			PuzzleConfig checkPuzzle = PuzzleDecoder::Decode(editRoot / romName, editRoot, cdrIssue);
			if (checkPuzzle.isPuzzle) {
				bool alreadyAdded = false;
				for (const auto& v : m_minigameVariants) {
					if (v.name == romName && v.type == MinigameType::Puzzle) alreadyAdded = true;
				}
				if (!alreadyAdded) m_minigameVariants.push_back({ romName, true, MinigameType::Puzzle });
			}
		}

		auto isDevEditSection = [&](const std::string& s) {
			if (s.find("_ed") != std::string::npos || s.find("edit") != std::string::npos) return true;
			return std::find(editSections.begin(), editSections.end(), s) != editSections.end();
			};

		if (romName.find("ugh") == 0) {
			for (const auto& sec : allSections) {
				if (sec.find("ugh") == 0 && !isDevEditSection(sec)) {
					UghConfig checkUgh = UghDecoder::Decode(editRoot / sec, editRoot, cdrIssue);
					if (checkUgh.isUgh) {
						bool alreadyAdded = false;
						for (const auto& v : m_minigameVariants) {
							if (v.name == sec && v.type == MinigameType::Ugh) alreadyAdded = true;
						}
						if (!alreadyAdded) m_minigameVariants.push_back({ sec, true, MinigameType::Ugh });
					}
				}
			}
		}

		if (romName.find("loco") == 0) {
			for (const auto& sec : allSections) {
				if (sec.find("loco") == 0 && !isDevEditSection(sec)) {
					LocoConfig checkLoco = LocoDecoder::Decode(editRoot / sec, editRoot, cdrIssue);
					if (checkLoco.isLoco) {
						bool alreadyAdded = false;
						for (const auto& v : m_minigameVariants) {
							if (v.name == sec && v.type == MinigameType::Loco) alreadyAdded = true;
						}
						if (!alreadyAdded) m_minigameVariants.push_back({ sec, true, MinigameType::Loco });
					}
				}
			}
		}

		if (romName.find("mem") == 0) {
			for (const auto& sec : allSections) {
				if (sec.find("mem") == 0) {
					MemorizeConfig checkMemo = MemorizeDecoder::Decode(editRoot / sec, editRoot, cdrIssue);
					if (checkMemo.isMemorize) {
						bool alreadyAdded = false;
						for (const auto& v : m_minigameVariants) {
							if (v.name == sec && v.type == MinigameType::Memo) alreadyAdded = true;
						}
						if (!alreadyAdded) m_minigameVariants.push_back({ sec, true, MinigameType::Memo });
					}
				}
			}
		}

		MathConfig checkMath = MathDecoder::Decode(editRoot / romName, editRoot, cdrIssue);
		if (checkMath.isMath) {
			bool alreadyAdded = false;
			for (const auto& v : m_minigameVariants) {
				if (v.name == romName && v.type == MinigameType::Math) alreadyAdded = true;
			}
			if (!alreadyAdded) m_minigameVariants.push_back({ romName, true, MinigameType::Math });
		}

		OmalConfig checkOmal = OmalDecoder::Decode(editRoot / romName, editRoot, cdrIssue);
		if (checkOmal.isOmal) {
			bool alreadyAdded = false;
			for (const auto& v : m_minigameVariants) {
				if (v.name == romName && v.type == MinigameType::Omal) alreadyAdded = true;
			}
			if (!alreadyAdded) m_minigameVariants.push_back({ romName, true, MinigameType::Omal });
		}

		KsichtyConfig checkKsichty = KsichtyDecoder::Decode(editRoot / romName, editRoot, cdrIssue);
		if (checkKsichty.isKsichty) {
			bool alreadyAdded = false;
			for (const auto& v : m_minigameVariants) {
				if (v.name == romName && v.type == MinigameType::Ksichty) alreadyAdded = true;
			}
			if (!alreadyAdded) m_minigameVariants.push_back({ romName, true, MinigameType::Ksichty });
		}

		QuixyConfig checkQuixy = QuixyDecoder::Decode(editRoot / romName, editRoot, cdrIssue);
		if (checkQuixy.isQuixy) {
			bool alreadyAdded = false;
			for (const auto& v : m_minigameVariants) {
				if (v.name == romName && v.type == MinigameType::Quixy) alreadyAdded = true;
			}
			if (!alreadyAdded) m_minigameVariants.push_back({ romName, true, MinigameType::Quixy });
		}

		KapkyConfig checkKapky = KapkyDecoder::Decode(editRoot / romName, editRoot, cdrIssue);
		if (checkKapky.isKapky) {
			bool alreadyAdded = false;
			for (const auto& v : m_minigameVariants) {
				if (v.name == romName && v.type == MinigameType::Kapky) alreadyAdded = true;
			}
			if (!alreadyAdded) m_minigameVariants.push_back({ romName, true, MinigameType::Kapky });
		}

		AstroConfig checkAstro = AstroDecoder::Decode(editRoot / romName, editRoot, cdrIssue);
		if (checkAstro.isAstro) {
			bool alreadyAdded = false;
			for (const auto& v : m_minigameVariants) {
				if (v.name == romName && v.type == MinigameType::Astro) alreadyAdded = true;
			}
			if (!alreadyAdded) m_minigameVariants.push_back({ romName, true, MinigameType::Astro });
		}

		XixitConfig checkXixit = XixitDecoder::Decode(editRoot / romName, editRoot, cdrIssue);
		if (checkXixit.isXixit) {
			bool alreadyAdded = false;
			for (const auto& v : m_minigameVariants) {
				if (v.name == romName && v.type == MinigameType::Xixit) alreadyAdded = true;
			}
			if (!alreadyAdded) m_minigameVariants.push_back({ romName, true, MinigameType::Xixit });
		}

		QuickmaniaConfig checkQm = QuickmaniaDecoder::Decode(editRoot / romName, editRoot, cdrIssue);
		if (checkQm.isQuickmania) {
			bool alreadyAdded = false;
			for (const auto& v : m_minigameVariants) {
				if (v.name == romName && v.type == MinigameType::Quickmania) alreadyAdded = true;
			}
			if (!alreadyAdded) m_minigameVariants.push_back({ romName, true, MinigameType::Quickmania });
		}

		KeyKillConfig checkKeyKill = KeyKillDecoder::Decode(editRoot / romName, editRoot, cdrIssue);
		if (checkKeyKill.isKeyKill) {
			bool alreadyAdded = false;
			for (const auto& v : m_minigameVariants) {
				if (v.name == romName && v.type == MinigameType::KeyKill) alreadyAdded = true;
			}
			if (!alreadyAdded) m_minigameVariants.push_back({ romName, true, MinigameType::KeyKill });
		}

		PiskConfig checkPisk = PiskDecoder::Decode(editRoot / romName, editRoot, cdrIssue);
		if (checkPisk.isPisk) {
			bool alreadyAdded = false;
			for (const auto& v : m_minigameVariants) {
				if (v.name == romName && v.type == MinigameType::Pisk) alreadyAdded = true;
			}
			if (!alreadyAdded) m_minigameVariants.push_back({ romName, true, MinigameType::Pisk });
		}

		CheckersConfig checkDama = CheckersDecoder::Decode(editRoot / romName, editRoot, cdrIssue);
		if (checkDama.isCheckers) {
			m_minigameVariants.erase(
				std::remove_if(m_minigameVariants.begin(), m_minigameVariants.end(),
					[](const MinigameVariant& v) { return v.name == "checkers"; }),
				m_minigameVariants.end()
			);

			bool foundDama1 = false, foundDama2 = false;
			for (const auto& v : m_minigameVariants) {
				if (v.name == "dama") foundDama1 = true;
				if (v.name == "dama2") foundDama2 = true;
			}
			if (!foundDama1) m_minigameVariants.push_back({ "dama", true, MinigameType::Checkers });
			if (!foundDama2) m_minigameVariants.push_back({ "dama2", true, MinigameType::Checkers });
		}

		if (romName.find("zemepis") == 0) {
			for (const auto& sec : allSections) {
				if (sec.find("zemepis") == 0) {
					bool alreadyAdded = false;
					for (const auto& v : m_minigameVariants) {
						if (v.name == sec && v.type == MinigameType::Zemepis) alreadyAdded = true;
					}
					if (!alreadyAdded) m_minigameVariants.push_back({ sec, true, MinigameType::Zemepis });
				}
			}
		}

		if (romName.find("xquest") == 0) {
			m_minigameVariants.erase(
				std::remove_if(m_minigameVariants.begin(), m_minigameVariants.end(),
					[](const MinigameVariant& v) { return v.name == "xquest" && v.type == MinigameType::None; }),
				m_minigameVariants.end()
			);

			for (const auto& sec : allSections) {
				if (sec.find("xquest") == 0) {
					bool alreadyAdded = false;
					for (const auto& v : m_minigameVariants) {
						if (v.name == sec && v.type == MinigameType::XQuest) alreadyAdded = true;
					}
					if (!alreadyAdded) m_minigameVariants.push_back({ sec, true, MinigameType::XQuest });
				}
			}
		}

		if (romName.find("atomica") == 0) {
			m_minigameVariants.erase(
				std::remove_if(m_minigameVariants.begin(), m_minigameVariants.end(),
					[](const MinigameVariant& v) { return v.name == "atomica" && v.type == MinigameType::None; }),
				m_minigameVariants.end()
			);

			for (const auto& sec : allSections) {
				if (sec.find("atomica") == 0) {
					bool alreadyAdded = false;
					for (const auto& v : m_minigameVariants) {
						if (v.name == sec && v.type == MinigameType::Atomica) alreadyAdded = true;
					}
					if (!alreadyAdded) m_minigameVariants.push_back({ sec, true, MinigameType::Atomica });
				}
			}
		}

		if (romName.find("boulder") == 0) {
			m_minigameVariants.erase(
				std::remove_if(m_minigameVariants.begin(), m_minigameVariants.end(),
					[](const MinigameVariant& v) { return v.name == "boulder" && v.type == MinigameType::None; }),
				m_minigameVariants.end()
			);

			for (const auto& sec : allSections) {
				if (sec.find("boulder") == 0) {
					bool alreadyAdded = false;
					for (const auto& v : m_minigameVariants) {
						if (v.name == sec && v.type == MinigameType::Boulder) alreadyAdded = true;
					}
					if (!alreadyAdded) m_minigameVariants.push_back({ sec, true, MinigameType::Boulder });
				}
			}
		}

		if (romName.find("tapper") == 0) {
			m_minigameVariants.erase(
				std::remove_if(m_minigameVariants.begin(), m_minigameVariants.end(),
					[](const MinigameVariant& v) { return v.name == "tapper" && v.type == MinigameType::None; }),
				m_minigameVariants.end()
			);

			for (const auto& sec : allSections) {
				if (sec.find("tapper") == 0) {
					bool alreadyAdded = false;
					for (const auto& v : m_minigameVariants) {
						if (v.name == sec && v.type == MinigameType::Tapper) alreadyAdded = true;
					}
					if (!alreadyAdded) m_minigameVariants.push_back({ sec, true, MinigameType::Tapper });
				}
			}
		}

		if (romName.find("puzzle_3d") == 0 || romName.find("puzzle3d") == 0) {
			m_minigameVariants.erase(
				std::remove_if(m_minigameVariants.begin(), m_minigameVariants.end(),
					[](const MinigameVariant& v) { return (v.name == "puzzle_3d" || v.name == "puzzle3d") && v.type == MinigameType::None; }),
				m_minigameVariants.end()
			);

			for (const auto& sec : allSections) {
				if (sec.find("puzzle_3d") == 0 || sec.find("puzzle3d") == 0) {
					bool alreadyAdded = false;
					for (const auto& v : m_minigameVariants) {
						if (v.name == sec && v.type == MinigameType::Puzzle3D) alreadyAdded = true;
					}
					if (!alreadyAdded) m_minigameVariants.push_back({ sec, true, MinigameType::Puzzle3D });
				}
			}
		}

		if (romName == "puzzle2" || romName == "puzzle_2") {
			m_minigameVariants.erase(
				std::remove_if(m_minigameVariants.begin(), m_minigameVariants.end(),
					[](const MinigameVariant& v) { return (v.name == "puzzle_2" || v.name == "puzzle2") && v.type == MinigameType::None; }),
				m_minigameVariants.end()
			);

			for (const auto& sec : allSections) {
				if (sec == "puzzle_2" || sec == "puzzle2") {
					bool alreadyAdded = false;
					for (const auto& v : m_minigameVariants) {
						if (v.name == sec && v.type == MinigameType::Puzzle2) alreadyAdded = true;
					}
					if (!alreadyAdded) m_minigameVariants.push_back({ sec, true, MinigameType::Puzzle2 });
				}
			}
		}

		if (romName == "mainmenu") {
			m_minigameVariants.erase(
				std::remove_if(m_minigameVariants.begin(), m_minigameVariants.end(),
					[](const MinigameVariant& v) { return v.name == "mainmenu" && v.type == MinigameType::None; }),
				m_minigameVariants.end()
			);

			for (const auto& sec : allSections) {
				if (sec == "mainmenu") {
					bool alreadyAdded = false;
					for (const auto& v : m_minigameVariants) {
						if (v.name == sec && v.type == MinigameType::MainMenu) alreadyAdded = true;
					}
					if (!alreadyAdded) m_minigameVariants.push_back({ sec, true, MinigameType::MainMenu });
				}
			}
		}

		if (romName == "mainmenu2") {
			m_minigameVariants.erase(
				std::remove_if(m_minigameVariants.begin(), m_minigameVariants.end(),
					[](const MinigameVariant& v) { return v.name == "mainmenu2" && v.type == MinigameType::None; }),
				m_minigameVariants.end()
			);

			for (const auto& sec : allSections) {
				if (sec == "mainmenu") {
					bool alreadyAdded = false;
					for (const auto& v : m_minigameVariants) {
						if (v.name == "mainmenu2" && v.type == MinigameType::MainMenu2) alreadyAdded = true;
					}
					// Section in INI is [mainmenu], but the module expects folder/file stem "mainmenu2"
					if (!alreadyAdded) m_minigameVariants.push_back({ "mainmenu2", true, MinigameType::MainMenu2 });
				}
			}
		}

		if (romName == "gratulace") {
			m_minigameVariants.erase(
				std::remove_if(m_minigameVariants.begin(), m_minigameVariants.end(),
					[](const MinigameVariant& v) { return v.name == "gratulace" && v.type == MinigameType::None; }),
				m_minigameVariants.end()
			);

			for (const auto& sec : allSections) {
				if (sec == "gratulace") {
					bool alreadyAdded = false;
					for (const auto& v : m_minigameVariants) {
						if (v.name == sec && v.type == MinigameType::Gratulace) alreadyAdded = true;
					}
					if (!alreadyAdded) m_minigameVariants.push_back({ sec, true, MinigameType::Gratulace });
				}
			}
		}

		if (romName == "krizovka") {
			m_minigameVariants.erase(
				std::remove_if(m_minigameVariants.begin(), m_minigameVariants.end(),
					[](const MinigameVariant& v) { return v.name == "krizovka" && v.type == MinigameType::None; }),
				m_minigameVariants.end()
			);

			bool alreadyAdded = false;
			for (const auto& v : m_minigameVariants) {
				if (v.name == "krizovka" && v.type == MinigameType::Krizovka) alreadyAdded = true;
			}
			if (!alreadyAdded) m_minigameVariants.push_back({ "krizovka", true, MinigameType::Krizovka });
		}
	}

	// 3. Scan exported .ini files for maze/grid minigames (blud host vs. standalone ROMs)
	std::filesystem::path searchDir = editRoot / "Exported-cdromek.res";
	if (std::filesystem::exists(searchDir)) {
		for (const auto& entry : std::filesystem::recursive_directory_iterator(searchDir)) {
			if (entry.is_regular_file() && entry.path().extension() == ".ini") {
				std::string iniName = entry.path().stem().string();
				std::transform(iniName.begin(), iniName.end(), iniName.begin(), ::tolower);
				if (iniName.find("cdromek") != std::string::npos) continue;

				std::string parentDir = entry.path().parent_path().filename().string();
				std::transform(parentDir.begin(), parentDir.end(), parentDir.begin(), ::tolower);

				bool allowed = false;
				std::vector<std::string> standaloneRoms = { "atomix", "ark", "galao", "flappy", "pexeso",
						"mpexeso", "poems", "puzzle", "skladacka", "ugh", "loco", "mem", "math", "omal", "ksichty", "ksichty",
						"quixy", "kapky", "astro", "xixit", "banditti", "quickmania", "inter", "q1", "q2",
						"q3", "q4", "q5", "q6", "q7", "q8", "q9", "pisar", "keykill", "dama", "dama2", "checkers",
						"zemepis", "xquest", "atomica", "boulder", "tapper", "puzzle3d", "puzzle2", "mainmenu", "mainmenu2" };

				if (romName == "blud") {
					allowed = true;
					for (const auto& standalone : standaloneRoms) {
						if (parentDir == standalone || iniName.find(standalone) != std::string::npos) {
							allowed = false;
							break;
						}
					}
				}
				else {
					if (parentDir == romName || iniName.find(romName) != std::string::npos) {
						allowed = true;
					}
				}

				if (!allowed) continue;
				if (parentDir == "ugh" || iniName.find("ugh") == 0 || parentDir == "loco" || iniName.find("loco") == 0) continue;
				if (romName == "atomix" && iniName.find("ed_") == 0) continue;

				std::ifstream iniFile(entry.path());
				std::stringstream buffer; buffer << iniFile.rdbuf();
				std::string contentLower = buffer.str();
				std::transform(contentLower.begin(), contentLower.end(), contentLower.begin(), ::tolower);

				bool isMinigame = (contentLower.find("plrcrtype") != std::string::npos) ||
					(contentLower.find("plr_pos") != std::string::npos) ||
					(iniName.find("platfus") != std::string::npos) ||
					(iniName.find("atomix") != std::string::npos) ||
					(iniName.find("ark") != std::string::npos) ||
					(contentLower.find("numatoms") != std::string::npos) ||
					(iniName == "blud");

				if (isMinigame) {
					bool isReg = std::find(registeredAreas.begin(), registeredAreas.end(), iniName) != registeredAreas.end();
					MinigameType type = MinigameType::Pacman;

					if (contentLower.find("assemblytype=3") != std::string::npos) {
						if (iniName.find("soko") != std::string::npos) type = MinigameType::Soko;
						else if (iniName.find("worm") != std::string::npos) type = MinigameType::Worm;
						else type = MinigameType::Laser;
					}
					else if (contentLower.find("assemblytype=2") != std::string::npos) {
						type = MinigameType::Bomber;
					}
					else if (contentLower.find("assemblytype=1") != std::string::npos ||
						iniName == "blud2" || iniName.find("spinda") != std::string::npos) {
						type = MinigameType::Spinda;
					}
					else if (iniName.find("platfus") != std::string::npos ||
						contentLower.find("blud.gfx") != std::string::npos ||
						(iniName == "blud" && contentLower.find("fallenable") != std::string::npos)) {
						type = MinigameType::Platfus;
						if (iniName.find("platfus") != std::string::npos) isReg = true;
					}
					else if (iniName.find("atomix") != std::string::npos) {
						type = MinigameType::Atomix;
					}
					else if (iniName.find("ark") != std::string::npos) {
						type = MinigameType::Ark;
					}

					bool alreadyAdded = false;
					for (const auto& v : m_minigameVariants) if (v.name == iniName) alreadyAdded = true;
					if (!alreadyAdded) m_minigameVariants.push_back({ iniName, isReg, type });
				}
			}
		}
	}

	// 4. English minigame has no standalone .ini; probe directly by romName
	EnglishConfig checkEng = EnglishDecoder::Decode(romName, editRoot);
	if (checkEng.isEnglish) {
		bool alreadyAdded = false;
		for (const auto& v : m_minigameVariants) {
			if (v.name == romName && v.type == MinigameType::English) alreadyAdded = true;
		}
		if (!alreadyAdded) {
			m_minigameVariants.push_back({ romName, true, MinigameType::English });
		}
	}
}

// Switches MainMenu2 screen and toggles hub-only CBX polygons (IDs 3..8).
void RomCanvas::SetMainMenu2SelectedScreen(int index) {
	m_mainMenu2.selectedScreenIndex = index;
	bool isHub = (index == 0);

	for (auto& poly : m_cbxScene.polygons) {
		if (poly.cbxId >= 3 && poly.cbxId <= 8) {
			poly.isVisible = isHub;
		}
	}

	Refresh();
}

// Renders top and left pixel rulers with cyan cursor indicators for Puzzle / Puzzle2 / Puzzle3D edit modes.
void RomCanvas::DrawPuzzleRulers(wxDC& dc, const wxSize& size) {
	constexpr int R = 24;

	const int steps[] = { 1, 2, 5, 10, 20, 25, 50, 100, 200, 500, 1000, 2000 };
	int majorStep = 100;
	for (int s : steps) {
		if (s * m_zoom >= 55.0f) {
			majorStep = s;
			break;
		}
	}
	int minorStep = std::max(1, majorStep / 5);

	bool isDark = wxSystemSettings::GetAppearance().IsDark();
	wxColour rulerBg = isDark ? wxColour(38, 38, 42) : wxColour(235, 237, 240);
	wxColour rulerBorder = isDark ? wxColour(70, 70, 75) : wxColour(195, 200, 208);
	wxColour rulerText = isDark ? wxColour(200, 200, 205) : wxColour(55, 60, 68);
	wxColour tickMajor = isDark ? wxColour(170, 170, 175) : wxColour(110, 115, 125);
	wxColour tickMinor = isDark ? wxColour(95, 95, 100) : wxColour(175, 180, 188);

	dc.SetBrush(wxBrush(rulerBg));
	dc.SetPen(*wxTRANSPARENT_PEN);
	dc.DrawRectangle(0, 0, size.GetWidth(), R);
	dc.DrawRectangle(0, 0, R, size.GetHeight());

	dc.SetPen(wxPen(rulerBorder, 1));
	dc.DrawLine(R, R, size.GetWidth(), R);
	dc.DrawLine(R, R, R, size.GetHeight());

	dc.SetFont(wxFont(8, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_NORMAL));
	dc.SetTextForeground(rulerText);

	int startWorldX = static_cast<int>(std::floor((static_cast<float>(R) / m_zoom) - m_camX));
	int endWorldX = static_cast<int>(std::ceil((static_cast<float>(size.GetWidth()) / m_zoom) - m_camX));
	int firstTickX = (startWorldX / minorStep) * minorStep;

	for (int wx = firstTickX; wx <= endWorldX; wx += minorStep) {
		int sx = static_cast<int>(std::round((static_cast<float>(wx) + m_camX) * m_zoom));
		if (sx < R || sx >= size.GetWidth()) continue;

		bool isMajor = (wx % majorStep == 0);
		dc.SetPen(wxPen(isMajor ? tickMajor : tickMinor, 1));
		dc.DrawLine(sx, isMajor ? 4 : (R - 6), sx, R);

		if (isMajor) {
			dc.DrawText(wxString::Format("%d", wx), sx + 3, 2);
		}
	}

	int startWorldY = static_cast<int>(std::floor((static_cast<float>(R) / m_zoom) - m_camY));
	int endWorldY = static_cast<int>(std::ceil((static_cast<float>(size.GetHeight()) / m_zoom) - m_camY));
	int firstTickY = (startWorldY / minorStep) * minorStep;

	for (int wy = firstTickY; wy <= endWorldY; wy += minorStep) {
		int sy = static_cast<int>(std::round((static_cast<float>(wy) + m_camY) * m_zoom));
		if (sy < R || sy >= size.GetHeight()) continue;

		bool isMajor = (wy % majorStep == 0);
		dc.SetPen(wxPen(isMajor ? tickMajor : tickMinor, 1));
		dc.DrawLine(isMajor ? 4 : (R - 6), sy, R, sy);

		if (isMajor) {
			dc.DrawText(wxString::Format("%d", wy), 2, sy + 2);
		}
	}

	if (m_mouseScreenX >= R && m_mouseScreenY >= R) {
		dc.SetPen(wxPen(isDark ? wxColour(0, 210, 255) : wxColour(0, 130, 215), 1));
		dc.DrawLine(m_mouseScreenX, 0, m_mouseScreenX, R);
		dc.DrawLine(0, m_mouseScreenY, R, m_mouseScreenY);
	}

	dc.SetBrush(wxBrush(isDark ? wxColour(48, 48, 54) : wxColour(225, 228, 234)));
	dc.SetPen(wxPen(rulerBorder, 1));
	dc.DrawRectangle(0, 0, R + 1, R + 1);
	dc.SetTextForeground(isDark ? wxColour(140, 140, 145) : wxColour(90, 95, 105));
	dc.DrawText("px", 5, 5);
}

// Ray-casting hit test against visible CBX polygons; returns the matching cbxId or -1.
int RomCanvas::HitTestCbxPolygon(float worldX, float worldY) const {
	for (const auto& poly : m_cbxScene.polygons) {
		if (!poly.isVisible || poly.points.size() < 3) continue;
		bool inside = false;
		size_t n = poly.points.size();
		for (size_t i = 0, j = n - 1; i < n; j = i++) {
			double xi = poly.points[i].m_x, yi = poly.points[i].m_y;
			double xj = poly.points[j].m_x, yj = poly.points[j].m_y;
			bool intersect = ((yi > worldY) != (yj > worldY)) &&
				(worldX < (xj - xi) * (worldY - yi) / ((yj - yi) != 0.0 ? (yj - yi) : 1e-9) + xi);
			if (intersect) inside = !inside;
		}
		if (inside) return poly.cbxId;
	}
	return -1;
}
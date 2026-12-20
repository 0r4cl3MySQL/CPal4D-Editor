#pragma once

// System includes
#include <wx/wx.h>
#include <string>
#include <vector>
#include <filesystem>
#include <map>

// Core engine decoders
#include "AnsDecoder.h"
#include "LayDecoder.h"
#include "CbxDecoder.h"
#include "PthDecoder.h"
#include "FltDecoder.h"
#include "RomDecoder.h"
#include "TxfDecoder.h"
#include "PidDecoder.h"

// Minigame preview & editor modules
#include "MiniLoco.h"
#include "MiniPuzzle.h"
#include "MiniMemo.h"
#include "MiniUgh.h"
#include "MiniPacman.h"
#include "MiniLaser.h"
#include "MiniBomber.h"
#include "MiniSoko.h"
#include "MiniSpinda.h"
#include "MiniPlatfus.h"
#include "MiniWorm.h"
#include "MiniAtomix.h"
#include "MiniArk.h"
#include "MiniEnglish.h"
#include "MiniGalao.h"
#include "MiniFlappy.h"
#include "MiniPexeso.h"
#include "MiniPoems.h"
#include "MiniMath.h"
#include "MiniOmal.h"
#include "MiniKsichty.h"
#include "MiniQuixy.h"
#include "MiniKapky.h"
#include "MiniAstro.h"
#include "MiniXixit.h"
#include "MiniQuickMania.h"
#include "MiniKeyKill.h"
#include "MiniPisk.h"
#include "MiniCheckers.h"
#include "MiniZemepis.h"
#include "MiniXQuest.h"
#include "MiniAtomica.h"
#include "MiniBoulder.h"
#include "MiniTapper.h"
#include "MiniPuzzle3d.h"
#include "MiniPuzzle2.h"
#include "MiniMainMenu.h"
#include "MiniMainMenu2.h"
#include "MiniGratulace.h"
#include "MiniKrizovka.h"

/// Identifies the active minigame or special UI module detected for the loaded .rom room.
enum class MinigameType {
    None, Pacman, Laser, Bomber, Soko,
    Spinda, Platfus, Worm, Atomix, Ark, English, Galao,
    Flappy, Pexeso, Poems, Puzzle, Memo, Math, Omal, Ksichty,
    Quixy, Kapky, Astro, Xixit, Quickmania, KeyKill, Pisk, Checkers,
    Zemepis, XQuest, Atomica, Boulder, Tapper, Puzzle3D, Puzzle2,
    MainMenu, MainMenu2, Gratulace, Krizovka, Ugh, Loco
};

/// Describes a detected minigame variant/config available for the current room.
struct MinigameVariant {
    std::string name;
    bool isRegistered;
    MinigameType type;
};

/// Decoded sprite instance composited in the room scene preview.
struct CpalSceneSprite {
    int id;          // Index in m_sceneSprites
    int sprId;       // Original sprite ID from .spr (def.id)
    wxBitmap bmp;
    wxPoint pos;     // Logical pivot position (pivotX, pivotY)
    wxPoint drawPos; // Actual screen-space draw position (pos - GfxOffset)
    int pivotX;
    int pivotY;
    int z;           // Z-order depth from .spr
    bool isVisible;
    bool isBackground = false;
    std::string label;
    std::string gfxName;
    int frameIndex;
    int originalFrameIndex;
};

/// Composite room & minigame viewport: renders all 6 .rom sub-layers (SPR, LAY, CBX, PTH, ANS, FLT)
/// and hosts interactive rendering and input routing for all supported CPal2D minigame editors.
class RomCanvas : public wxPanel {
private:
    // Decoded room sub-layer scenes
    RomScene m_romScene;
    AnsScene m_ansScene;
    LayScene m_layScene;
    CbxScene m_cbxScene;
    PthScene m_pthScene;
    FltScene m_fltScene;
    TxfScene m_txfScene;

    // Sprite instances, GFX frame cache, and speaker PID lookup
    std::vector<CpalSceneSprite> m_sceneSprites;
    std::map<std::string, std::vector<wxBitmap>> m_decodedGfx;
    std::map<int, PidEntry> m_pidMap;

    // Room background selection state
    std::vector<wxBitmap> m_availableBackgrounds;
    std::vector<std::string> m_availableBackgroundNames;
    int m_currentBackgroundIndex = -1;
    wxBitmap m_customBackground;
    bool m_useWhiteBackground = false;

    bool m_isLoaded = false;
    std::filesystem::path m_editRoot;
    std::string m_cdrIssue;

    // Viewport camera zoom/pan state
    float m_zoom = 1.0f;
    float m_camX = 0;
    float m_camY = 0;
    bool m_needsAutoFit = false;

    // Simulated LAY parallax camera test state
    bool m_cameraTestEnabled = false;
    int m_testCamX = 0;
    int m_testCamY = 0;
    bool m_isDraggingTestCam = false;
    int m_lastMouseX = 0;
    int m_lastMouseY = 0;

    int m_mouseScreenX = -1;
    int m_mouseScreenY = -1;
    void DrawPuzzleRulers(wxDC& dc, const wxSize& size);

    int m_roomWidth = 800;
    int m_roomHeight = 600;

    // Per-layer visibility toggles
    bool m_showBck = true, m_showLay = true, m_showSpr = true, m_showCbx = true, m_showPth = true, m_showAns = true, m_showFlt = true;

    // Embedded minigame modules
    LocoModule m_loco;
    PuzzleModule m_puzzle;
    MemoModule m_memo;
    UghModule m_ugh;
    PacmanModule m_pac;
    LaserModule m_laser;
    BomberModule m_bomber;
    SokoModule m_soko;
    SpindaModule m_spinda;
    PlatfusModule m_platfus;
    WormModule m_worm;
    AtomixModule m_atomix;
    ArkModule m_ark;
    EnglishModule m_english;
    GalaoModule m_galao;
    FlappyModule m_flappy;
    PexesoModule m_pexeso;
    PoemsModule m_poems;
    MathModule m_math;
    OmalModule m_omal;
    KsichtyModule m_ksichty;
    QuixyModule m_quixy;
    KapkyModule m_kapky;
    AstroModule m_astro;
    XixitModule m_xixit;
    QuickmaniaModule m_quickmania;
    KeyKillModule m_keykill;
    PiskModule m_pisk;
    CheckersModule m_checkers;
    ZemepisModule m_zemepis;
    XQuestModule m_xquest;
    AtomicaModule m_atomica;
    BoulderModule m_boulder;
    TapperModule m_tapper;
    Puzzle3dModule m_puzzle3d;
    Puzzle2Module m_puzzle2;
    MainMenuModule m_mainMenu;
    MainMenu2Module m_mainMenu2;
    GratulaceModule m_gratulace;
    KrizovkaModule m_krizovka;

    std::filesystem::path ResolvePath(const std::string& internalPath);
    void LoadSpriteGraphics();
    void ParseFilters();
    void DrawCleanPolygon(wxGraphicsContext* gc, std::vector<wxPoint2DDouble> pts, const wxColour& color, int id, std::vector<wxPoint2DDouble>& drawnLabels);

    // Detected minigame variants for the loaded room
    std::vector<MinigameVariant> m_minigameVariants;
    int m_selectedMazeIndex = 0;
    void ScanMazeVariants(const std::filesystem::path& editRoot, const std::string& cdrIssue, const std::string& romName);

public:
    /// Initializes the ROM viewport and binds paint, camera, and mouse handlers.
    RomCanvas(wxWindow* parent);
    ~RomCanvas();

    /// Decodes a .rom file, loads all referenced sub-layers and any matching minigame module, and fits the camera.
    bool LoadRomFile(const std::string& filepath, const std::filesystem::path& editRoot, const std::string& cdrIssue, bool isRomanian = false);
    /// Clears all room sub-layers, sprite caches, minigame state, and camera offsets.
    void ClearCanvas();
    /// Fits and centers the room dimensions within the viewport.
    void AutoFit();

    /// Returns the LAY layer index whose thresholdId matches spriteZ exactly, or -1.
    int FindExactLayerIndex(int spriteZ) const;

    /// Background override and test-backdrop controls.
    void SetCustomBackground(const wxBitmap& bmp);
    void SetWhiteBackground(bool enable);
    bool IsWhiteBackground() const { return m_useWhiteBackground; }
    const std::vector<std::string>& GetAvailableBackgroundNames() const { return m_availableBackgroundNames; }
    int GetCurrentBackgroundIndex() const { return m_currentBackgroundIndex; }
    void SetBackgroundIndex(int index);

    const RomScene& GetLayerData() const { return m_romScene; }
    RomScene& GetLayerDataMutable() { return m_romScene; }

    void SetPidMap(const std::map<int, PidEntry>& map) { m_pidMap = map; Refresh(); }

    const AnsScene& GetAnsScene() const { return m_ansScene; }
    const LayScene& GetLayScene() const { return m_layScene; }

    int GetSpriteCount() const { return (int)m_sceneSprites.size(); }
    CpalSceneSprite* GetSceneSprite(int index) { return &m_sceneSprites[index]; }
    void UpdateSceneSprite(int id, int newX, int newY, bool isVisible);

    int GetPolygonCount() const { return (int)m_cbxScene.polygons.size(); }
    CbxPolygon* GetPolygon(int index) { return &m_cbxScene.polygons[index]; }

    int GetPathCount() const { return (int)m_pthScene.paths.size(); }
    PthPath* GetPath(int index) { return &m_pthScene.paths[index]; }

    const FltScene& GetFltScene() const { return m_fltScene; }
    int GetFilterCount() const { return (int)m_fltScene.polygons.size(); }
    FltPolygon* GetFilter(int index) { return &m_fltScene.polygons[index]; }

    /// Per-object and per-layer visibility toggles.
    void SetPolygonVisibility(int id, bool visible);
    void SetPathVisibility(int id, bool visible);
    void SetSpriteVisibility(int id, bool visible);
    void SetFilterVisibility(int id, bool visible);
    void ToggleLayer(int layerId, bool isVisible);
    bool GetLayerVisibility(int layerId) const;

    // -------------------------------------------------------------------------
    // Minigame Module Accessors & Interactive Edit-Mode Hooks
    // -------------------------------------------------------------------------

    // Loco
    const LocoConfig& GetLocoConfig() const { return m_loco.config; }
    LocoConfig& GetLocoConfigMutable() { return m_loco.config; }
    int GetLocoSelectedLevel() const { return m_loco.selectedLevel; }
    void SetLocoSelectedLevel(int level) { m_loco.selectedLevel = level; Refresh(); }
    float GetLocoOffsetX() const { return m_loco.offsetX; }
    void SetLocoOffsetX(float val) { m_loco.offsetX = val; Refresh(); }
    float GetLocoOffsetY() const { return m_loco.offsetY; }
    void SetLocoOffsetY(float val) { m_loco.offsetY = val; Refresh(); }
    int GetLocoTileSize() const { return m_loco.tileSize; }
    void SetLocoTileSize(int val) { m_loco.tileSize = val; Refresh(); }
    int GetLocoIdOffset() const { return m_loco.idOffset; }
    void SetLocoIdOffset(int val) { m_loco.idOffset = val; Refresh(); }
    bool GetLocoShowGround() const { return m_loco.showGround; }
    void SetLocoShowGround(bool show) { m_loco.showGround = show; Refresh(false); }
    bool GetLocoShowGrid() const { return m_loco.showGrid; }
    void SetLocoShowGrid(bool show) { m_loco.showGrid = show; Refresh(false); }

    const std::vector<wxBitmap>& GetLocoBmps() const {
        static const std::vector<wxBitmap> emptyBmps;
        for (const auto& pair : m_decodedGfx) {
            if (pair.first.find("loco") != std::string::npos) return pair.second;
        }
        return m_decodedGfx.empty() ? emptyBmps : m_decodedGfx.begin()->second;
    }

    bool m_isLocoEditMode = false;
    bool m_isDraggingLoco = false;
    bool m_locoSnapToGrid = true;
    int m_locoToolMode = 0;
    int m_locoBrushW = 1;
    int m_locoBrushH = 1;
    wxPoint m_locoHoverCell = wxPoint(-1, -1);
    wxPoint m_locoRectStart = wxPoint(-1, -1);
    wxPoint m_locoSelectedCell = wxPoint(-1, -1);

    std::function<void(int gX, int gY, float worldX, float worldY, bool isRightClick, bool isDrag)> cb_OnLocoCanvasAction;
    std::function<void(int gX, int gY, float worldX, float worldY)> cb_OnLocoCanvasMouseUp;

    void SetLocoEditMode(bool enable) { m_isLocoEditMode = enable; Refresh(false); }
    bool IsLocoEditMode() const { return m_isLocoEditMode; }
    void SetLocoToolMode(int mode) { m_locoToolMode = mode; Refresh(false); }
    int GetLocoToolMode() const { return m_locoToolMode; }
    void SetLocoBrushSize(int w, int h) { m_locoBrushW = std::max(1, w); m_locoBrushH = std::max(1, h); Refresh(false); }
    void SetLocoSnapToGrid(bool snap) { m_locoSnapToGrid = snap; Refresh(false); }
    bool IsLocoSnapEnabled() const { return m_locoSnapToGrid; }
    wxPoint GetLocoRectStart() const { return m_locoRectStart; }
    void SetLocoSelectedCell(const wxPoint& pt) { m_locoSelectedCell = pt; Refresh(false); }
    wxPoint GetLocoSelectedCell() const { return m_locoSelectedCell; }

    // Puzzle
    const PuzzleConfig& GetPuzzleConfig() const { return m_puzzle.config; }
    int GetPuzzleSelectedLevel() const { return m_puzzle.selectedLevel; }
    void SetPuzzleSelectedLevel(int levelIndex) { m_puzzle.SetLevel(levelIndex, m_editRoot); Refresh(); }

    PuzzleConfig& GetPuzzleConfigMutable() { return m_puzzle.config; }
    void SetPuzzleSelectedBox(int idx) { m_puzzle.selectedBoxIndex = idx; Refresh(false); }
    int HitTestPuzzleBox(float wx, float wy) const { return m_puzzle.HitTestBox(wx, wy); }
    void GetPuzzleOffsets(float& ox, float& oy) const { ox = m_puzzle.offsetX; oy = m_puzzle.offsetY; }
    void GetPuzzleImageSize(int& w, int& h) const {
        w = m_puzzle.bitmap.IsOk() ? m_puzzle.bitmap.GetWidth() : 600;
        h = m_puzzle.bitmap.IsOk() ? m_puzzle.bitmap.GetHeight() : 450;
    }
    void SetPuzzleShowGrid(bool show) { m_puzzle.showGrid = show; Refresh(false); }
    bool GetPuzzleShowGrid() const { return m_puzzle.showGrid; }

    void SetPuzzleShowRulers(bool show) { m_puzzle.showRulers = show; Refresh(false); }
    bool GetPuzzleShowRulers() const { return m_puzzle.showRulers; }

    bool m_isPuzzleEditMode = false;
    bool m_isDraggingPuzzle = false;
    bool m_puzzleSnapToGrid = false;
    int m_puzzleToolMode = 0;    // 0 = Select, 1 = Cut, 2 = Rect
    int m_puzzlePreviewMode = 0; // 0 = None, 1 = CutLine, 2 = Rect
    wxPoint2DDouble m_puzzlePrevStart = wxPoint2DDouble(0, 0);
    wxPoint2DDouble m_puzzlePrevEnd = wxPoint2DDouble(0, 0);

    std::function<void(float worldX, float worldY, bool isRightClick, bool isDrag)> cb_OnPuzzleCanvasAction;
    std::function<void(float worldX, float worldY)> cb_OnPuzzleCanvasMouseUp;

    void SetPuzzleEditMode(bool enable) { m_isPuzzleEditMode = enable; Refresh(false); }
    bool IsPuzzleEditMode() const { return m_isPuzzleEditMode; }
    void SetPuzzleToolMode(int mode) { m_puzzleToolMode = mode; Refresh(false); }
    int GetPuzzleToolMode() const { return m_puzzleToolMode; }
    void SetPuzzleSnapToGrid(bool snap) { m_puzzleSnapToGrid = snap; Refresh(false); }
    bool IsPuzzleSnapEnabled() const { return m_puzzleSnapToGrid; }
    void SetPuzzlePreview(int mode, float x1 = 0, float y1 = 0, float x2 = 0, float y2 = 0) {
        m_puzzlePreviewMode = mode;
        m_puzzlePrevStart = wxPoint2DDouble(x1, y1);
        m_puzzlePrevEnd = wxPoint2DDouble(x2, y2);
        Refresh(false);
    }

    // Memorize
    const MemorizeConfig& GetMemorizeConfig() const { return m_memo.config; }
    void SetMemorizeFrame(int spriteId, int frameIndex);
    void SetMemoSelectedInspectorItem(const std::string& item) { m_memo.selectedInspectorItem = item; Refresh(); }

    // UGH
    const UghConfig& GetUghConfig() const { return m_ugh.config; }
    int GetUghSelectedLevel() const { return m_ugh.selectedLevel; }
    void SetUghSelectedLevel(int level) { m_ugh.selectedLevel = level; Refresh(); }
    int GetUghCaveCount() const { return m_ugh.GetCaveCount(); }
    float GetUghCaveOffsetX(int caveIndex) const { return 0.0f; }
    float GetUghCaveOffsetY(int caveIndex) const { return -22.0f; }

    UghConfig& GetUghConfigMutable() { return m_ugh.config; }
    const std::vector<wxBitmap>& GetUghTileBmps() const { return m_ugh.tileBmps; }
    void ReloadUghThemeGfx(const std::filesystem::path& editRoot) { m_ugh.ReloadThemeGfx(editRoot); Refresh(false); }
    bool GetUghShowGrid() const { return m_ugh.showGrid; }
    void SetUghShowGrid(bool show) { m_ugh.showGrid = show; Refresh(false); }

    bool GetUghShowRocks() const { return m_ugh.showRocks; }
    void SetUghShowRocks(bool show) { m_ugh.showRocks = show; Refresh(false); }

    bool m_isUghEditMode = false;
    bool m_isDraggingUgh = false;
    bool m_ughSnapToGrid = true;
    int m_ughToolMode = 0;
    int m_ughBrushW = 1, m_ughBrushH = 1;
    wxPoint m_ughHoverCell = wxPoint(-1, -1);
    wxPoint m_ughRectStart = wxPoint(-1, -1);
    wxPoint m_ughSelectedCell = wxPoint(-1, -1);

    std::function<void(int gX, int gY, float worldX, float worldY, bool isRightClick, bool isDrag)> cb_OnUghCanvasAction;
    std::function<void(int gX, int gY, float worldX, float worldY)> cb_OnUghCanvasMouseUp;

    void SetUghEditMode(bool enable) { m_isUghEditMode = enable; Refresh(false); }
    bool IsUghEditMode() const { return m_isUghEditMode; }
    void SetUghToolMode(int mode) { m_ughToolMode = mode; Refresh(false); }
    int GetUghToolMode() const { return m_ughToolMode; }
    void SetUghBrushSize(int w, int h) { m_ughBrushW = std::max(1, w); m_ughBrushH = std::max(1, h); Refresh(false); }
    void SetUghSnapToGrid(bool snap) { m_ughSnapToGrid = snap; Refresh(false); }
    bool IsUghSnapEnabled() const { return m_ughSnapToGrid; }
    wxPoint GetUghRectStart() const { return m_ughRectStart; }
    void SetUghSelectedCell(const wxPoint& pt) { m_ughSelectedCell = pt; Refresh(false); }
    wxPoint GetUghSelectedCell() const { return m_ughSelectedCell; }

    void SetUghSelectedBubble(int idx) { m_ugh.selectedBubbleIndex = idx; Refresh(false); }

    bool m_isDrawingUghBubble = false;
    wxPoint2DDouble m_ughBubbleDrawStart = wxPoint2DDouble(0, 0);
    wxPoint2DDouble m_ughBubbleDrawEnd = wxPoint2DDouble(0, 0);

    void SetUghBubblePreview(bool active, float x1 = 0, float y1 = 0, float x2 = 0, float y2 = 0) {
        m_isDrawingUghBubble = active;
        m_ughBubbleDrawStart = wxPoint2DDouble(x1, y1);
        m_ughBubbleDrawEnd = wxPoint2DDouble(x2, y2);
        Refresh(false);
    }

    // Pacman
    const PacmanConfig& GetPacmanConfig() const { return m_pac.config; }
    int GetPacmanSelectedLevel() const { return m_pac.selectedLevel; }
    void SetPacmanSelectedLevel(int level) { m_pac.selectedLevel = level; Refresh(); }
    bool GetPacmanShowGround() const { return m_pac.showGround; }
    void SetPacmanShowGround(bool val) { m_pac.showGround = val; Refresh(); }
    bool GetPacmanShowOntop() const { return m_pac.showOntop; }
    void SetPacmanShowOntop(bool val) { m_pac.showOntop = val; Refresh(); }
    int GetPacmanOntopOffsetX() const { return m_pac.ontopOffsetX; }
    void SetPacmanOntopOffsetX(int val) { m_pac.ontopOffsetX = val; Refresh(); }
    int GetPacmanOntopOffsetY() const { return m_pac.ontopOffsetY; }
    void SetPacmanOntopOffsetY(int val) { m_pac.ontopOffsetY = val; Refresh(); }
    int GetPacmanPlayerFrameId() const { return m_pac.playerFrameId; }
    void SetPacmanPlayerFrameId(int val) { m_pac.playerFrameId = val; Refresh(); }
    void SetPacmanSelectedInspectorItem(const std::string& item) { m_pac.selectedInspectorItem = item; Refresh(); }

    int GetPacmanTime() const { auto it = m_pac.config.levels.find(m_pac.selectedLevel); return (it != m_pac.config.levels.end()) ? it->second.time : 0; }
    void SetPacmanTime(int val) { if (auto it = m_pac.config.levels.find(m_pac.selectedLevel); it != m_pac.config.levels.end()) { it->second.time = val; Refresh(); } }
    int GetPacmanMaxCreats() const { auto it = m_pac.config.levels.find(m_pac.selectedLevel); return (it != m_pac.config.levels.end()) ? it->second.maxCreats : 0; }
    void SetPacmanMaxCreats(int val) { if (auto it = m_pac.config.levels.find(m_pac.selectedLevel); it != m_pac.config.levels.end()) { it->second.maxCreats = val; Refresh(); } }
    int GetPacmanPlayerX() const { auto it = m_pac.config.levels.find(m_pac.selectedLevel); return (it != m_pac.config.levels.end()) ? it->second.plrX : 0; }
    void SetPacmanPlayerX(int val) { if (auto it = m_pac.config.levels.find(m_pac.selectedLevel); it != m_pac.config.levels.end()) { it->second.plrX = val; Refresh(); } }
    int GetPacmanPlayerY() const { auto it = m_pac.config.levels.find(m_pac.selectedLevel); return (it != m_pac.config.levels.end()) ? it->second.plrY : 0; }
    void SetPacmanPlayerY(int val) { if (auto it = m_pac.config.levels.find(m_pac.selectedLevel); it != m_pac.config.levels.end()) { it->second.plrY = val; Refresh(); } }
    int GetPacmanPlayerDir() const { auto it = m_pac.config.levels.find(m_pac.selectedLevel); return (it != m_pac.config.levels.end()) ? it->second.plrDir : 0; }
    void SetPacmanPlayerDir(int val) { if (auto it = m_pac.config.levels.find(m_pac.selectedLevel); it != m_pac.config.levels.end()) { it->second.plrDir = val; Refresh(); } }

    void SetPacmanCreaturePos(int idx, int x, int y) { if (auto it = m_pac.config.levels.find(m_pac.selectedLevel); it != m_pac.config.levels.end()) { if (idx >= 0 && idx < it->second.creatures.size()) { it->second.creatures[idx].x = x; it->second.creatures[idx].y = y; Refresh(); } } }
    void SetPacmanCreatureType(int idx, int type) { if (auto it = m_pac.config.levels.find(m_pac.selectedLevel); it != m_pac.config.levels.end()) { if (idx >= 0 && idx < it->second.creatures.size()) { it->second.creatures[idx].type = type; Refresh(); } } }
    void SetPacmanTeleportPos(int idx, int x, int y) { if (auto it = m_pac.config.levels.find(m_pac.selectedLevel); it != m_pac.config.levels.end()) { it->second.ontopData2[idx] = { x, y }; Refresh(); } }

    PacmanConfig& GetPacmanConfigMutable() { return m_pac.config; }
    const std::vector<wxBitmap>& GetPacmanMainBmps() const { return m_pac.mainGfxBmps; }
    const std::vector<wxBitmap>& GetPacmanOntopBmps() const { return m_pac.ontopGfxBmps; }
    const std::vector<wxBitmap>& GetPacmanCreatureBmps() const { return m_pac.creatureGfxBmps; }

    bool GetPacmanShowAutoEdges() const { return m_pac.showAutoEdges; }
    void SetPacmanShowAutoEdges(bool val) { m_pac.showAutoEdges = val; Refresh(false); }
    bool GetPacmanShowLogic() const { return m_pac.showLogic; }
    void SetPacmanShowLogic(bool val) { m_pac.showLogic = val; Refresh(false); }
    bool GetPacmanShowLinks() const { return m_pac.showLinks; }
    void SetPacmanShowLinks(bool val) { m_pac.showLinks = val; Refresh(false); }

    // Laser Mania
    const LaserConfig& GetLaserConfig() const { return m_laser.config; }
    LaserConfig& GetLaserConfigMutable() { return m_laser.config; }
    LaserModule& GetLaserModule() { return m_laser; }
    int GetLaserSelectedLevel() const { return m_laser.selectedLevel; }
    void SetLaserSelectedLevel(int level) { m_laser.selectedLevel = level; Refresh(); }

    bool GetLaserShowGround() const { return m_laser.showGround; }
    void SetLaserShowGround(bool val) { m_laser.showGround = val; Refresh(); }
    bool GetLaserShowOntop() const { return m_laser.showOntop; }
    void SetLaserShowOntop(bool val) { m_laser.showOntop = val; Refresh(); }
    bool GetLaserShowTiledBg() const { return m_laser.showTiledBackground; }
    void SetLaserShowTiledBg(bool val) { m_laser.showTiledBackground = val; Refresh(); }

    int GetLaserRndMultiplier() const { return m_laser.rndMultiplier; }
    void SetLaserRndMultiplier(int val) { m_laser.rndMultiplier = val; Refresh(); }

    bool GetLaserShowLogicLaser() const { return m_laser.showLogicLaser; }
    void SetLaserShowLogicLaser(bool val) { m_laser.showLogicLaser = val; Refresh(); }

    bool GetLaserShowLogicMirror() const { return m_laser.showLogicMirror; }
    void SetLaserShowLogicMirror(bool val) { m_laser.showLogicMirror = val; Refresh(); }

    bool GetLaserShowLogicFast() const { return m_laser.showLogicFast; }
    void SetLaserShowLogicFast(bool val) { m_laser.showLogicFast = val; Refresh(); }

    void SetLaserSelectedInspectorItem(const std::string& item) { m_laser.selectedInspectorItem = item; Refresh(); }

    void SetLaserCreaturePos(int idx, int x, int y) { if (auto it = m_laser.config.levels.find(m_laser.selectedLevel); it != m_laser.config.levels.end()) { if (idx >= 0 && idx < it->second.creatures.size()) { it->second.creatures[idx].x = x; it->second.creatures[idx].y = y; Refresh(); } } }
    void SetLaserCreatureType(int idx, int type) { if (auto it = m_laser.config.levels.find(m_laser.selectedLevel); it != m_laser.config.levels.end()) { if (idx >= 0 && idx < it->second.creatures.size()) { it->second.creatures[idx].type = type; Refresh(); } } }

    /// Relocates a Laser Mania teleport/door marker and moves its corresponding ASCII tile in the INI ontop grid.
    void SetLaserTeleportPos(int idx, int x, int y) {
        if (auto it = m_laser.config.levels.find(m_laser.selectedLevel); it != m_laser.config.levels.end()) {
            auto& ontop2 = it->second.ontopData2;
            if (ontop2.count(idx)) {
                int oldX = ontop2[idx].first;
                int oldY = ontop2[idx].second;

                if (it->second.ontop.count(oldY) && oldX < it->second.ontop[oldY].length()) {
                    char doorChar = it->second.ontop[oldY][oldX];
                    it->second.ontop[oldY][oldX] = '0';

                    if (!it->second.ontop.count(y)) it->second.ontop[y] = std::string(100, '0');
                    if (x >= it->second.ontop[y].length()) it->second.ontop[y].resize(x + 1, '0');
                    it->second.ontop[y][x] = doorChar;
                }
                ontop2[idx] = { x, y };
            }
            Refresh();
        }
    }

    const std::vector<wxBitmap>& GetLaserMainBmps() const { return m_laser.mainGfxBmps; }
    const std::vector<wxBitmap>& GetLaserOntopBmps() const { return m_laser.ontopGfxBmps; }
    const std::vector<wxBitmap>& GetLaserKeyBmps() const { return m_laser.creatureGfxBmps; }

    // Bomber Girl
    const BomberConfig& GetBomberConfig() const { return m_bomber.config; }
    BomberConfig& GetBomberConfigMutable() { return m_bomber.config; }
    BomberModule& GetBomberModule() { return m_bomber; }
    int GetBomberSelectedLevel() const { return m_bomber.selectedLevel; }
    void SetBomberSelectedLevel(int level) { m_bomber.selectedLevel = level; Refresh(); }

    bool GetBomberShowGround() const { return m_bomber.showGround; }
    void SetBomberShowGround(bool val) { m_bomber.showGround = val; Refresh(); }
    bool GetBomberShowOntop() const { return m_bomber.showOntop; }
    void SetBomberShowOntop(bool val) { m_bomber.showOntop = val; Refresh(); }
    bool GetBomberShowLogic() const { return m_bomber.showLogic; }
    void SetBomberShowLogic(bool val) { m_bomber.showLogic = val; Refresh(); }

    bool GetBomberShowLinks() const { return m_bomber.showLinks; }
    void SetBomberShowLinks(bool val) { m_bomber.showLinks = val; Refresh(); }

    void SetBomberSelectedInspectorItem(const std::string& item) { m_bomber.selectedInspectorItem = item; Refresh(); }
    void SetBomberCreaturePos(int idx, int x, int y) {
        if (auto it = m_bomber.config.levels.find(m_bomber.selectedLevel); it != m_bomber.config.levels.end()) {
            if (idx >= 0 && idx < it->second.creatures.size()) {
                it->second.creatures[idx].x = x; it->second.creatures[idx].y = y; Refresh();
            }
        }
    }
    void SetBomberCreatureType(int idx, int type) {
        if (auto it = m_bomber.config.levels.find(m_bomber.selectedLevel); it != m_bomber.config.levels.end()) {
            if (idx >= 0 && idx < it->second.creatures.size()) {
                it->second.creatures[idx].type = type; Refresh();
            }
        }
    }

    void SetBomberKeyPos(int idx, int x, int y) {
        if (auto it = m_bomber.config.levels.find(m_bomber.selectedLevel); it != m_bomber.config.levels.end()) {
            if (idx >= 0 && idx < it->second.keys.size()) {
                it->second.keys[idx].x = x; it->second.keys[idx].y = y; Refresh();
            }
        }
    }
    void SetBomberKeyType(int idx, int type) {
        if (auto it = m_bomber.config.levels.find(m_bomber.selectedLevel); it != m_bomber.config.levels.end()) {
            if (idx >= 0 && idx < it->second.keys.size()) {
                it->second.keys[idx].type = type; Refresh();
            }
        }
    }

    // Sokoban
    const SokoConfig& GetSokoConfig() const { return m_soko.config; }
    SokoConfig& GetSokoConfigMutable() { return m_soko.config; }
    SokoModule& GetSokoModule() { return m_soko; }
    int GetSokoSelectedLevel() const { return m_soko.selectedLevel; }
    void SetSokoSelectedLevel(int level) { m_soko.selectedLevel = level; Refresh(); }

    bool GetSokoShowGround() const { return m_soko.showGround; }
    void SetSokoShowGround(bool val) { m_soko.showGround = val; Refresh(); }
    bool GetSokoShowOntop() const { return m_soko.showOntop; }
    void SetSokoShowOntop(bool val) { m_soko.showOntop = val; Refresh(); }
    bool GetSokoShowLogic() const { return m_soko.showLogic; }
    void SetSokoShowLogic(bool val) { m_soko.showLogic = val; Refresh(); }
    bool GetSokoShowLinks() const { return m_soko.showLinks; }
    void SetSokoShowLinks(bool val) { m_soko.showLinks = val; Refresh(); }

    void SetSokoSelectedInspectorItem(const std::string& item) { m_soko.selectedInspectorItem = item; Refresh(); }
    void SetSokoTeleportPos(int idx, int x, int y) {
        if (auto it = m_soko.config.levels.find(m_soko.selectedLevel); it != m_soko.config.levels.end()) {
            it->second.ontopData2[idx] = { x, y }; Refresh();
        }
    }

    const std::vector<wxBitmap>& GetSokoMainBmps() const { return m_soko.mainGfxBmps; }
    const std::vector<wxBitmap>& GetSokoOntopBmps() const { return m_soko.ontopGfxBmps; }
    const std::vector<wxBitmap>& GetSokoKeyBmps() const { return m_soko.keyGfxBmps; }

    // Spinda
    const SpindaConfig& GetSpindaConfig() const { return m_spinda.config; }
    int GetSpindaSelectedLevel() const { return m_spinda.selectedLevel; }
    void SetSpindaSelectedLevel(int lvl) { m_spinda.selectedLevel = lvl; }
    void SetSpindaSelectedInspectorItem(const std::string& item) { m_spinda.selectedInspectorItem = item; }
    bool GetSpindaShowGround() const { return m_spinda.showGround; }
    void SetSpindaShowGround(bool show) { m_spinda.showGround = show; }
    bool GetSpindaShowOntop() const { return m_spinda.showOntop; }
    void SetSpindaShowOntop(bool show) { m_spinda.showOntop = show; }

    bool GetSpindaShowLinks() const { return m_spinda.showLinks; }
    void SetSpindaShowLinks(bool show) { m_spinda.showLinks = show; }
    bool GetSpindaShowPaths() const { return m_spinda.showPaths; }
    void SetSpindaShowPaths(bool show) { m_spinda.showPaths = show; }

    bool GetSpindaShowBackground() const { return m_spinda.showBackground; }
    void SetSpindaShowBackground(bool show) { m_spinda.showBackground = show; }

    void SetSpindaCreatureType(int index, int type) { m_spinda.SetCreatureType(index, type); Refresh(); }
    void SetSpindaCreaturePos(int index, int x, int y) { m_spinda.SetCreaturePos(index, x, y); Refresh(); }
    void SetSpindaKeyType(int index, int type) { m_spinda.SetKeyType(index, type); Refresh(); }
    void SetSpindaKeyPos(int index, int x, int y) { m_spinda.SetKeyPos(index, x, y); Refresh(); }

    SpindaConfig& GetSpindaConfigMutable() { return m_spinda.config; }
    const std::vector<wxBitmap>& GetSpindaMainBmps() const { return m_spinda.mainGfxBmps; }
    const std::vector<wxBitmap>& GetSpindaCreatureBmps() const { return m_spinda.creatureGfxBmps; }

    // Platfus
    const PlatfusConfig& GetPlatfusConfig() const { return m_platfus.config; }
    int GetPlatfusSelectedLevel() const { return m_platfus.selectedLevel; }
    void SetPlatfusSelectedLevel(int l) { m_platfus.selectedLevel = l; }

    bool GetPlatfusShowGrid() const { return m_platfus.showGrid; }
    void SetPlatfusShowGrid(bool show) { m_platfus.showGrid = show; }
    bool GetPlatfusShowLinks() const { return m_platfus.showLinks; }
    void SetPlatfusShowLinks(bool show) { m_platfus.showLinks = show; }

    void SetPlatfusSelectedInspectorItem(const std::string& item) { m_platfus.selectedInspectorItem = item; }

    void SetPlatfusKeyType(int idx, int val) { m_platfus.config.levels[m_platfus.selectedLevel].keys[idx].type = val; }
    void SetPlatfusKeyPos(int idx, int x, int y) {
        m_platfus.config.levels[m_platfus.selectedLevel].keys[idx].x = x;
        m_platfus.config.levels[m_platfus.selectedLevel].keys[idx].y = y;
    }
    void SetPlatfusCreatureType(int idx, int val) { m_platfus.config.levels[m_platfus.selectedLevel].creatures[idx].type = val; }
    void SetPlatfusCreaturePos(int idx, int x, int y) {
        m_platfus.config.levels[m_platfus.selectedLevel].creatures[idx].x = x;
        m_platfus.config.levels[m_platfus.selectedLevel].creatures[idx].y = y;
    }

    bool GetPlatfusShowBg() const { return m_platfus.showBg; }
    void SetPlatfusShowBg(bool show) { m_platfus.showBg = show; }
    bool GetPlatfusShowShadows() const { return m_platfus.showShadows; }
    void SetPlatfusShowShadows(bool show) { m_platfus.showShadows = show; Refresh(false); }

    PlatfusConfig& GetPlatfusConfigMutable() { return m_platfus.config; }
    const std::vector<wxBitmap>& GetPlatfusMainBmps() const { return m_platfus.mainGfxBmps; }
    const std::vector<wxBitmap>& GetPlatfusCreatureBmps() const { return m_platfus.creatureGfxBmps; }
    const std::vector<wxBitmap>& GetPlatfusCreature3Bmps() const { return m_platfus.creature3GfxBmps; }

    // Worm
    const WormConfig& GetWormConfig() const { return m_worm.config; }
    WormConfig& GetWormConfigMutable() { return m_worm.config; }
    WormModule& GetWormModule() { return m_worm; }
    int GetWormSelectedLevel() const { return m_worm.selectedLevel; }
    void SetWormSelectedLevel(int level) { m_worm.selectedLevel = level; }

    bool GetWormShowGround() const { return m_worm.showGround; }
    void SetWormShowGround(bool show) { m_worm.showGround = show; }

    bool GetWormShowOntop() const { return m_worm.showOntop; }
    void SetWormShowOntop(bool show) { m_worm.showOntop = show; }

    void SetWormSelectedInspectorItem(const std::string& item) { m_worm.selectedInspectorItem = item; }

    const std::vector<wxBitmap>& GetWormMainBmps() const { return m_worm.mainGfxBmps; }
    const std::vector<wxBitmap>& GetWormOntopBmps() const { return m_worm.ontopGfxBmps; }
    const std::vector<wxBitmap>& GetWormKeyBmps() const { return m_worm.heroGfxBmps; }

    // Atomix
    const AtomixConfig& GetAtomixConfig() const { return m_atomix.config; }
    AtomixConfig& GetAtomixConfigMutable() { return m_atomix.config; }
    const std::vector<wxBitmap>& GetAtomixBmps() const { return m_atomix.gfxBmps; }
    int GetAtomixSelectedLevel() const { return m_atomix.selectedLevel; }
    void SetAtomixSelectedLevel(int level) { m_atomix.selectedLevel = level; }
    void SetAtomixSelectedInspectorItem(const std::string& item) { m_atomix.selectedInspectorItem = item; }

    bool GetAtomixShowGround() const { return m_atomix.showGround; }
    void SetAtomixShowGround(bool show) { m_atomix.showGround = show; }
    bool GetAtomixShowMolecules() const { return m_atomix.showMolecules; }
    void SetAtomixShowMolecules(bool show) { m_atomix.showMolecules = show; }
    bool GetAtomixShowBonds() const { return m_atomix.showSolutionBonds; }
    void SetAtomixShowBonds(bool show) { m_atomix.showSolutionBonds = show; }

    const TxfScene& GetTxfScene() const { return m_txfScene; }
    TxfScene& GetTxfSceneMutable() { return m_txfScene; }

    bool m_isAtomixEditMode = false;
    bool m_isDraggingAtomix = false;
    bool m_atomixShowGrid = true;
    bool m_atomixSnapToGrid = true;
    int m_atomixToolMode = 0;
    int m_atomixBrushW = 1;
    int m_atomixBrushH = 1;
    wxPoint m_atomixHoverCell = wxPoint(-1, -1);
    wxPoint m_atomixRectStart = wxPoint(-1, -1);
    wxPoint m_atomixSelectedCell = wxPoint(-1, -1);

    std::function<void(int gX, int gY, float worldX, float worldY, bool isRightClick, bool isDrag)> cb_OnAtomixCanvasAction;
    std::function<void(int gX, int gY, float worldX, float worldY)> cb_OnAtomixCanvasMouseUp;

    void SetAtomixEditMode(bool enable) { m_isAtomixEditMode = enable; Refresh(false); }
    bool IsAtomixEditMode() const { return m_isAtomixEditMode; }
    void SetAtomixToolMode(int mode) { m_atomixToolMode = mode; Refresh(false); }
    int GetAtomixToolMode() const { return m_atomixToolMode; }
    void SetAtomixBrushSize(int w, int h) { m_atomixBrushW = std::max(1, w); m_atomixBrushH = std::max(1, h); Refresh(false); }
    void SetAtomixShowGrid(bool show) { m_atomixShowGrid = show; Refresh(false); }
    bool IsAtomixGridShown() const { return m_atomixShowGrid; }
    void SetAtomixSnapToGrid(bool snap) { m_atomixSnapToGrid = snap; Refresh(false); }
    bool IsAtomixSnapEnabled() const { return m_atomixSnapToGrid; }
    wxPoint GetAtomixRectStart() const { return m_atomixRectStart; }
    void SetAtomixSelectedCell(const wxPoint& pt) { m_atomixSelectedCell = pt; Refresh(false); }
    wxPoint GetAtomixSelectedCell() const { return m_atomixSelectedCell; }

    bool GetAtomixShowAutoShadows() const { return m_atomix.showAutoShadows; }
    void SetAtomixShowAutoShadows(bool show) { m_atomix.showAutoShadows = show; }

    // Arkanoid (Ark)
    const ArkConfig& GetArkConfig() const { return m_ark.config; }
    int GetArkSelectedLevel() const { return m_ark.selectedLevel; }
    void SetArkSelectedLevel(int level) { m_ark.selectedLevel = level; }

    bool GetArkShowGrid() const { return m_ark.showGrid; }
    void SetArkShowGrid(bool show) { m_ark.showGrid = show; Refresh(false); }
    bool GetArkShowBricks() const { return m_ark.showBricks; }
    void SetArkShowBricks(bool show) { m_ark.showBricks = show; Refresh(false); }

    float GetArkTileW() const { return m_ark.tileW; }
    void SetArkTileW(float val) { m_ark.tileW = val; Refresh(false); }
    float GetArkTileH() const { return m_ark.tileH; }
    void SetArkTileH(float val) { m_ark.tileH = val; Refresh(false); }

    void SetArkSelectedInspectorItem(const std::string& item) { m_ark.selectedInspectorItem = item; Refresh(); }

    void SetArkBrickType(int x, int y, int type) {
        if (auto it = m_ark.config.levels.find(m_ark.selectedLevel); it != m_ark.config.levels.end()) {
            if (it->second.lines.count(y) && x >= 0 && x < it->second.lines[y].size()) {
                it->second.lines[y][x] = type;
                Refresh();
            }
        }
    }

    ArkConfig& GetArkConfigMutable() { return m_ark.config; }
    const std::vector<std::vector<wxBitmap>>& GetArkGfxFiles() const { return m_ark.gfxFiles; }

    void ReloadArkGfx(const std::filesystem::path& editRoot) { m_ark.ReloadGfx(editRoot); Refresh(false); }

    bool m_isArkEditMode = false;
    bool m_isDraggingArk = false;
    bool m_arkSnapToGrid = true;
    int m_arkToolMode = 0;
    int m_arkBrushW = 1, m_arkBrushH = 1;
    wxPoint m_arkHoverCell = wxPoint(-1, -1);
    wxPoint m_arkRectStart = wxPoint(-1, -1);
    wxPoint m_arkSelectedCell = wxPoint(-1, -1);

    std::function<void(int gX, int gY, float worldX, float worldY, bool isRightClick, bool isDrag)> cb_OnArkCanvasAction;
    std::function<void(int gX, int gY, float worldX, float worldY)> cb_OnArkCanvasMouseUp;

    void SetArkEditMode(bool enable) { m_isArkEditMode = enable; Refresh(false); }
    bool IsArkEditMode() const { return m_isArkEditMode; }
    void SetArkToolMode(int mode) { m_arkToolMode = mode; Refresh(false); }
    int GetArkToolMode() const { return m_arkToolMode; }
    void SetArkBrushSize(int w, int h) { m_arkBrushW = std::max(1, w); m_arkBrushH = std::max(1, h); Refresh(false); }
    void SetArkSnapToGrid(bool snap) { m_arkSnapToGrid = snap; Refresh(false); }
    bool IsArkSnapEnabled() const { return m_arkSnapToGrid; }
    wxPoint GetArkRectStart() const { return m_arkRectStart; }
    void SetArkSelectedCell(const wxPoint& pt) { m_arkSelectedCell = pt; Refresh(false); }
    wxPoint GetArkSelectedCell() const { return m_arkSelectedCell; }

    // English
    const EnglishConfig& GetEnglishConfig() const { return m_english.config; }
    void SetEnglishSelectedInspectorItem(const std::string& item) { m_english.selectedInspectorItem = item; Refresh(); }
    std::string GetEnglishSelectedInspectorItem() const { return m_english.selectedInspectorItem; }

    EnglishConfig& GetEnglishConfigMutable() { return m_english.config; }
    int HitTestCbxPolygon(float worldX, float worldY) const;

    bool m_isEnglishEditMode = false;
    int m_englishToolMode = 0;
    std::function<void(float worldX, float worldY, bool isRightClick)> cb_OnEnglishCanvasAction;

    void SetEnglishEditMode(bool enable) { m_isEnglishEditMode = enable; Refresh(false); }
    bool IsEnglishEditMode() const { return m_isEnglishEditMode; }
    void SetEnglishToolMode(int mode) { m_englishToolMode = mode; Refresh(false); }
    int GetEnglishToolMode() const { return m_englishToolMode; }

    // Galao
    const GalaoConfig& GetGalaoConfig() const { return m_galao.config; }
    const std::vector<wxBitmap>& GetGalaoBgFrames() const { return m_galao.bgFrames; }
    void SetGalaoSelectedInspectorItem(const std::string& item) { m_galao.selectedInspectorItem = item; Refresh(); }

    int GetGalaoSelectedScreen() const { return m_galao.selectedScreen; }
    void SetGalaoSelectedScreen(int index) { m_galao.selectedScreen = index; m_galao.previewFrame = -1; Refresh(); }
    void SetGalaoPreviewFrame(int frameIdx) { m_galao.previewFrame = frameIdx; Refresh(false); }

    // Flappy
    const FlappyConfig& GetFlappyConfig() const { return m_flappy.config; }

    bool GetFlappyShowLogicalWalls() const { return m_flappy.showLogicalWalls; }
    void SetFlappyShowLogicalWalls(bool show) { m_flappy.showLogicalWalls = show; Refresh(); }

    bool GetFlappyShowLogicalPaths() const { return m_flappy.showLogicalPaths; }
    void SetFlappyShowLogicalPaths(bool show) { m_flappy.showLogicalPaths = show; Refresh(); }

    int GetFlappySelectedDifficulty() const { return m_flappy.selectedDifficulty; }
    int GetFlappySelectedLevelIndex() const { return m_flappy.selectedLevelIndex; }

    void SetFlappyLevel(int diff, int index) {
        m_flappy.SetLevel(diff, index, m_editRoot);
        Refresh();
    }

    int GetFlappySelectedBackground() const { return m_flappy.selectedBackground; }
    void SetFlappySelectedBackground(int idx) { m_flappy.selectedBackground = idx; Refresh(); }
    const std::vector<std::string>& GetFlappyBackgroundNames() const { return m_flappy.m_bgNames; }

    void SetFlappySelectedInspectorItem(const std::string& item) { m_flappy.selectedInspectorItem = item; Refresh(); }

    // Pexeso
    const PexesoConfig& GetPexesoConfig() const { return m_pexeso.config; }
    std::string GetPexesoSelectedVariant() const { return m_pexeso.selectedVariant; }
    void SetPexesoSelectedVariant(const std::string& var) { m_pexeso.SetVariant(var, m_editRoot); Refresh(); }

    void SetPexesoSelectedInspectorItem(const std::string& item) { m_pexeso.selectedInspectorItem = item; Refresh(); }

    bool GetPexesoIsMissingCards() const { return m_pexeso.m_cardBmps.empty(); }

    PexesoConfig& GetPexesoConfigMutable() { return m_pexeso.config; }
    const std::vector<wxBitmap>& GetPexesoCardBmps() const { return m_pexeso.m_cardBmps; }
    void SetPexesoSelectedPair(int idx) { m_pexeso.selectedPairIndex = idx; Refresh(false); }
    void SetPexesoShowBacks(bool show) { m_pexeso.showBacks = show; Refresh(false); }
    bool GetPexesoShowBacks() const { return m_pexeso.showBacks; }

    bool m_isPexesoEditMode = false;
    void SetPexesoEditMode(bool enable) { m_isPexesoEditMode = enable; Refresh(false); }
    bool IsPexesoEditMode() const { return m_isPexesoEditMode; }

    int m_pexesoToolMode = 0; // 0 = Select
    void SetPexesoToolMode(int mode) { m_pexesoToolMode = mode; Refresh(false); }
    int GetPexesoToolMode() const { return m_pexesoToolMode; }
    int HitTestPexesoPair(float worldX, float worldY) const { return m_pexeso.HitTestPair(worldX, worldY); }
    std::function<void(float worldX, float worldY, bool isRightClick)> cb_OnPexesoCanvasAction;

    // Poems
    const PoemsConfig& GetPoemsConfig() const { return m_poems.config; }
    void SetPoemsSelectedInspectorItem(const std::string& item) { m_poems.selectedInspectorItem = item; Refresh(); }

    int GetPoemsSelectedPoem() const { return m_poems.selectedPoemIndex; }
    void SetPoemsSelectedPoem(int index) { m_poems.selectedPoemIndex = index; Refresh(); }

    PoemsConfig& GetPoemsConfigMutable() { return m_poems.config; }
    bool m_isPoemsEditMode = false;
    void SetPoemsEditMode(bool enable) { m_isPoemsEditMode = enable; Refresh(false); }
    bool IsPoemsEditMode() const { return m_isPoemsEditMode; }

    // Math
    const MathConfig& GetMathConfig() const { return m_math.config; }
    void SetMathSelectedExercise(int index) { m_math.selectedExerciseIndex = index; Refresh(); }
    int GetMathSelectedExercise() const { return m_math.selectedExerciseIndex; }
    void SetMathSelectedInspectorItem(const std::string& item) { m_math.selectedInspectorItem = item; Refresh(); }

    void SetOmalSelectedInspectorItem(const std::string& item) { m_omal.selectedInspectorItem = item; Refresh(); }

    bool m_isMathEditMode = false;

    MathConfig& GetMathConfigMutable() { return m_math.config; }
    void SetMathEditMode(bool enable) { m_isMathEditMode = enable; Refresh(false); }
    bool IsMathEditMode() const { return m_isMathEditMode; }

    // Omal (Coloring Book)
    const OmalConfig& GetOmalConfig() const { return m_omal.config; }
    void SetOmalSelectedLevel(int index) { m_omal.SetLevel(index, m_editRoot); Refresh(); }
    int GetOmalSelectedLevel() const { return m_omal.selectedLevelIndex; }

    OmalConfig& GetOmalConfigMutable() { return m_omal.config; }
    size_t GetOmalSegmentCount() const { return m_omal.coloredLayers.size(); }
    int HitTestOmalSegment(float worldX, float worldY) const { return m_omal.HitTestSegment(worldX, worldY); }
    void RecolorOmalSegment(int segIdx, int colorId) { m_omal.RecolorSegment(segIdx, colorId); Refresh(false); }

    bool m_isOmalEditMode = false;
    bool m_isDraggingOmal = false;
    int m_omalToolMode = 0; // 0 = Paint, 1 = Eyedropper
    int m_omalSelectedSegment = -1;

    std::function<void(float worldX, float worldY, bool isRightClick, bool isDrag)> cb_OnOmalCanvasAction;

    void SetOmalEditMode(bool enable) { m_isOmalEditMode = enable; Refresh(false); }
    bool IsOmalEditMode() const { return m_isOmalEditMode; }
    void SetOmalToolMode(int mode) { m_omalToolMode = mode; Refresh(false); }
    int GetOmalToolMode() const { return m_omalToolMode; }
    void SetOmalSelectedSegment(int seg) { m_omalSelectedSegment = seg; Refresh(false); }
    int GetOmalSelectedSegment() const { return m_omalSelectedSegment; }

    // Ksichty (Face Maker)
    const KsichtyConfig& GetKsichtyConfig() const { return m_ksichty.config; }
    int GetKsichtyPart(int category) const { return (category >= 0 && category < 8) ? m_ksichty.selectedParts[category] : -1; }
    void SetKsichtyPart(int category, int val) { if (category >= 0 && category < 8) { m_ksichty.selectedParts[category] = val; Refresh(false); } }

    void SetKsichtySelectedInspectorItem(const std::string& item) { m_ksichty.selectedInspectorItem = item; Refresh(); }

    int GetKsichtyCurrentIssue() const { return m_ksichty.currentIssue; }

    KsichtyConfig& GetKsichtyConfigMutable() { return m_ksichty.config; }

    wxBitmap GetKsichtyPartBitmap(int cat, int partIdx) const {
        if (cat < 0 || cat >= 8 || partIdx < 0 || partIdx >= static_cast<int>(m_ksichty.config.numgfx[cat])) return wxNullBitmap;
        int absFrame = m_ksichty.config.startgfx[cat] + partIdx;
        const auto& bank = (cat == 0) ? m_ksichty.mainFrames : m_ksichty.partsFrames;
        if (absFrame >= 0 && absFrame < static_cast<int>(bank.size())) return bank[absFrame].bitmap;
        return wxNullBitmap;
    }

    bool m_isKsichtyEditMode = false;
    void SetKsichtyEditMode(bool enable) { m_isKsichtyEditMode = enable; Refresh(false); }
    bool IsKsichtyEditMode() const { return m_isKsichtyEditMode; }

    // Quixy
    const QuixyConfig& GetQuixyConfig() const { return m_quixy.config; }
    int GetQuixySelectedLevel() const { return m_quixy.selectedLevelIndex; }
    void SetQuixySelectedLevel(int index) { m_quixy.selectedLevelIndex = index; Refresh(); }
    bool GetQuixyShowBlocks() const { return m_quixy.showBlocks; }
    void SetQuixyShowBlocks(bool show) { m_quixy.showBlocks = show; Refresh(); }

    void SetQuixySelectedInspectorItem(const std::string& item) { m_quixy.selectedInspectorItem = item; Refresh(); }

    int GetQuixyBlockStyle() const { return m_quixy.blockRenderStyle; }
    void SetQuixyBlockStyle(int style) { m_quixy.blockRenderStyle = style; Refresh(); }

    QuixyConfig& GetQuixyConfigMutable() { return m_quixy.config; }
    const std::vector<wxBitmap>& GetQuixyBacksGfx() const { return m_quixy.backsGfx; }

    bool m_isQuixyEditMode = false;
    bool m_isDraggingQuixy = false;
    bool m_quixyShowGrid = true;
    bool m_quixySnapToGrid = true;
    int m_quixyToolMode = 0; // 0 = Select/Move, 1 = DrawBlock
    int m_quixySelectedBlock = -1;
    wxPoint2DDouble m_quixyDrawStart = wxPoint2DDouble(0, 0);
    wxPoint2DDouble m_quixyDrawEnd = wxPoint2DDouble(0, 0);
    bool m_isDrawingQuixyBlock = false;

    std::function<void(float worldX, float worldY, bool isRightClick, bool isDrag)> cb_OnQuixyCanvasAction;
    std::function<void(float worldX, float worldY)> cb_OnQuixyCanvasMouseUp;

    void SetQuixyEditMode(bool enable) { m_isQuixyEditMode = enable; Refresh(false); }
    bool IsQuixyEditMode() const { return m_isQuixyEditMode; }
    void SetQuixyToolMode(int mode) { m_quixyToolMode = mode; Refresh(false); }
    int GetQuixyToolMode() const { return m_quixyToolMode; }
    void SetQuixyShowGrid(bool show) { m_quixyShowGrid = show; Refresh(false); }
    bool GetQuixyShowGrid() const { return m_quixyShowGrid; }
    void SetQuixySnapToGrid(bool snap) { m_quixySnapToGrid = snap; Refresh(false); }
    bool IsQuixySnapEnabled() const { return m_quixySnapToGrid; }
    void SetQuixySelectedBlock(int idx) { m_quixySelectedBlock = idx; m_quixy.selectedInspectorItem = (idx >= 0) ? ("qx_b_" + std::to_string(idx)) : "none"; Refresh(false); }
    int GetQuixySelectedBlock() const { return m_quixySelectedBlock; }
    void SetQuixyBlockPreview(bool active, float x1 = 0, float y1 = 0, float x2 = 0, float y2 = 0) {
        m_isDrawingQuixyBlock = active;
        m_quixyDrawStart = wxPoint2DDouble(x1, y1);
        m_quixyDrawEnd = wxPoint2DDouble(x2, y2);
        Refresh(false);
    }

    bool GetQuixyShowBackground() const { return m_quixy.showBackground; }
    void SetQuixyShowBackground(bool show) { m_quixy.showBackground = show; Refresh(false); }

    /// Computes the Quixy playfield bounding box from the active backs.gfx frame (falling back to 550x550).
    void GetQuixyPlayArea(int& minX, int& minY, int& maxX, int& maxY) const {
        minX = (int)m_quixy.bgOffsetX;
        minY = (int)m_quixy.bgOffsetY;
        int w = 550, h = 550;
        if (m_quixy.config.levels.count(m_quixy.selectedLevelIndex)) {
            int backIdx = m_quixy.config.levels.at(m_quixy.selectedLevelIndex).back;
            if (backIdx >= 0 && backIdx < (int)m_quixy.backsGfx.size() && m_quixy.backsGfx[backIdx].IsOk()) {
                w = m_quixy.backsGfx[backIdx].GetWidth();
                h = m_quixy.backsGfx[backIdx].GetHeight();
            }
        }
        maxX = minX + w;
        maxY = minY + h;
    }

    // Kapky
    const KapkyConfig& GetKapkyConfig() const { return m_kapky.config; }
    bool GetKapkyShowGallery() const { return m_kapky.showObjectGallery; }
    void SetKapkyShowGallery(bool show) { m_kapky.showObjectGallery = show; Refresh(); }

    void SetKapkySelectedInspectorItem(const std::string& item) { m_kapky.selectedInspectorItem = item; Refresh(); }

    // Astro
    const AstroConfig& GetAstroConfig() const { return m_astro.config; }
    int GetAstroSelectedLevel() const { return m_astro.selectedLevelIndex; }
    void SetAstroSelectedLevel(int index) { m_astro.selectedLevelIndex = index; Refresh(); }

    void SetAstroSelectedInspectorItem(const std::string& item) { m_astro.selectedInspectorItem = item; Refresh(); }

    AstroConfig& GetAstroConfigMutable() { return m_astro.config; }
    bool m_isAstroEditMode = false;
    void SetAstroEditMode(bool enable) { m_isAstroEditMode = enable; Refresh(false); }
    bool IsAstroEditMode() const { return m_isAstroEditMode; }

    // Xixit
    const XixitConfig& GetXixitConfig() const { return m_xixit.config; }
    void SetXixitSelectedInspectorItem(const std::string& item) { m_xixit.selectedInspectorItem = item; Refresh(); }

    // Quickmania
    const QuickmaniaConfig& GetQuickmaniaConfig() const { return m_quickmania.config; }
    int GetQuickmaniaSelectedLevel() const { return m_quickmania.selectedLevelIndex; }
    void SetQuickmaniaSelectedLevel(int index) { m_quickmania.selectedLevelIndex = index; Refresh(); }
    void SetQuickmaniaSelectedInspectorItem(const std::string& item) { m_quickmania.selectedInspectorItem = item; Refresh(); }

    QuickmaniaConfig& GetQuickmaniaConfigMutable() { return m_quickmania.config; }
    bool m_isQuickmaniaEditMode = false;
    void SetQuickmaniaEditMode(bool enable) { m_isQuickmaniaEditMode = enable; Refresh(false); }
    bool IsQuickmaniaEditMode() const { return m_isQuickmaniaEditMode; }

    // KeyKill
    const KeyKillConfig& GetKeyKillConfig() const { return m_keykill.config; }
    void SetKeyKillSelectedInspectorItem(const std::string& item) { m_keykill.selectedInspectorItem = item; Refresh(); }

    // Pisk (Tic-Tac-Toe)
    const PiskConfig& GetPiskConfig() const { return m_pisk.config; }
    void SetPiskSelectedInspectorItem(const std::string& item) { m_pisk.selectedInspectorItem = item; Refresh(); }

    // Checkers
    const CheckersConfig& GetCheckersConfig() const { return m_checkers.config; }
    void SetCheckersSelectedInspectorItem(const std::string& item) { m_checkers.selectedInspectorItem = item; Refresh(); }

    // Zemepis (Geography)
    const ZemepisConfig& GetZemepisConfig() const { return m_zemepis.config; }

    std::string GetZemepisSelectedGeoPart() const { return m_zemepis.selectedGeoPart; }
    void SetZemepisSelectedGeoPart(const std::string& geo) { m_zemepis.selectedGeoPart = geo; Refresh(); }

    void SetZemepisSelectedInspectorItem(const std::string& item) { m_zemepis.selectedInspectorItem = item; Refresh(); }

    ZemepisConfig& GetZemepisConfigMutable() { return m_zemepis.config; }
    const std::map<int, std::string>& GetZemepisMapTexts() const { return m_zemepis.m_mapTexts; }
    std::map<int, std::string>& GetZemepisMapTextsMutable() { return m_zemepis.m_mapTexts; }
    bool IsZemepisTxfV42() const { return m_zemepis.m_isTxfV42; }

    bool m_isZemepisEditMode = false;
    bool m_isDraggingZemepis = false;
    bool m_zemepisShowGrid = false;
    bool m_zemepisSnapToGrid = false;
    int m_zemepisToolMode = 0; // 0 = Select/Move, 1 = AddPoint
    int m_zemepisSelectedPoint = -1;

    std::function<void(float worldX, float worldY, bool isRightClick, bool isDrag)> cb_OnZemepisCanvasAction;
    std::function<void(float worldX, float worldY)> cb_OnZemepisCanvasMouseUp;

    void SetZemepisEditMode(bool enable) { m_isZemepisEditMode = enable; Refresh(false); }
    bool IsZemepisEditMode() const { return m_isZemepisEditMode; }
    void SetZemepisToolMode(int mode) { m_zemepisToolMode = mode; Refresh(false); }
    int GetZemepisToolMode() const { return m_zemepisToolMode; }
    void SetZemepisShowGrid(bool show) { m_zemepisShowGrid = show; Refresh(false); }
    bool GetZemepisShowGrid() const { return m_zemepisShowGrid; }
    void SetZemepisSnapToGrid(bool snap) { m_zemepisSnapToGrid = snap; Refresh(false); }
    bool IsZemepisSnapEnabled() const { return m_zemepisSnapToGrid; }
    void SetZemepisSelectedPoint(int key) { m_zemepisSelectedPoint = key; Refresh(false); }
    int GetZemepisSelectedPoint() const { return m_zemepisSelectedPoint; }

    // xQuest
    const XQuestConfig& GetXQuestConfig() const { return m_xquest.config; }
    int GetXQuestSelectedLevel() const { return m_xquest.selectedLevel; }
    void SetXQuestSelectedLevel(int lvl) { m_xquest.selectedLevel = lvl; Refresh(); }
    void SetXQuestSelectedInspectorItem(const std::string& item) { m_xquest.selectedInspectorItem = item; Refresh(); }

    XQuestConfig& GetXQuestConfigMutable() { return m_xquest.config; }
    bool m_isXQuestEditMode = false;
    void SetXQuestEditMode(bool enable) { m_isXQuestEditMode = enable; Refresh(false); }
    bool IsXQuestEditMode() const { return m_isXQuestEditMode; }

    // Atomica
    const AtomicaConfig& GetAtomicaConfig() const { return m_atomica.config; }
    void SetAtomicaSelectedInspectorItem(const std::string& item) { m_atomica.selectedInspectorItem = item; Refresh(); }

    // Boulder
    const BoulderConfig& GetBoulderConfig() const { return m_boulder.config; }
    int GetBoulderSelectedLevel() const { return m_boulder.selectedLevel; }
    void SetBoulderSelectedLevel(int lvl) { m_boulder.selectedLevel = lvl; Refresh(); }
    void SetBoulderSelectedInspectorItem(const std::string& item) { m_boulder.selectedInspectorItem = item; Refresh(); }

    void SetBoulderCustomBackGfx(int frame) {
        if (m_boulder.config.levels.count(m_boulder.selectedLevel)) {
            m_boulder.config.levels.at(m_boulder.selectedLevel).customBackGfx = frame;
            Refresh();
        }
    }

    BoulderConfig& GetBoulderConfigMutable() { return m_boulder.config; }
    const std::vector<wxBitmap>& GetBoulderTileBmps() const { return m_boulder.m_boulderGfx; }
    bool GetBoulderShowGrid() const { return m_boulder.showGrid; }
    void SetBoulderShowGrid(bool show) { m_boulder.showGrid = show; Refresh(false); }
    bool GetBoulderShowBackground() const { return m_boulder.showBackground; }
    void SetBoulderShowBackground(bool show) { m_boulder.showBackground = show; Refresh(false); }
    bool GetBoulderShowTiles() const { return m_boulder.showTiles; }
    void SetBoulderShowTiles(bool show) { m_boulder.showTiles = show; Refresh(false); }

    bool m_isBoulderEditMode = false;
    bool m_isDraggingBoulder = false;
    bool m_boulderSnapToGrid = true;
    int m_boulderToolMode = 0;
    int m_boulderBrushW = 1, m_boulderBrushH = 1;
    wxPoint m_boulderHoverCell = wxPoint(-1, -1);
    wxPoint m_boulderRectStart = wxPoint(-1, -1);
    wxPoint m_boulderSelectedCell = wxPoint(-1, -1);

    std::function<void(int gX, int gY, float worldX, float worldY, bool isRightClick, bool isDrag)> cb_OnBoulderCanvasAction;
    std::function<void(int gX, int gY, float worldX, float worldY)> cb_OnBoulderCanvasMouseUp;

    void SetBoulderEditMode(bool enable) { m_isBoulderEditMode = enable; Refresh(false); }
    bool IsBoulderEditMode() const { return m_isBoulderEditMode; }
    void SetBoulderToolMode(int mode) { m_boulderToolMode = mode; Refresh(false); }
    int GetBoulderToolMode() const { return m_boulderToolMode; }
    void SetBoulderBrushSize(int w, int h) { m_boulderBrushW = std::max(1, w); m_boulderBrushH = std::max(1, h); Refresh(false); }
    void SetBoulderSnapToGrid(bool snap) { m_boulderSnapToGrid = snap; Refresh(false); }
    bool IsBoulderSnapEnabled() const { return m_boulderSnapToGrid; }
    wxPoint GetBoulderRectStart() const { return m_boulderRectStart; }
    void SetBoulderSelectedCell(const wxPoint& pt) { m_boulderSelectedCell = pt; Refresh(false); }
    wxPoint GetBoulderSelectedCell() const { return m_boulderSelectedCell; }

    // Tapper
    const TapperConfig& GetTapperConfig() const { return m_tapper.config; }
    int GetTapperSelectedLevel() const { return m_tapper.selectedLevel; }
    void SetTapperSelectedLevel(int lvl) { m_tapper.selectedLevel = lvl; Refresh(); }

    void SetTapperSelectedInspectorItem(const std::string& item) { m_tapper.selectedInspectorItem = item; Refresh(); }

    TapperConfig& GetTapperConfigMutable() { return m_tapper.config; }
    void EnsureTapperBgLoaded(const std::string& bgPath) { m_tapper.EnsureBackgroundLoaded(bgPath, m_editRoot); Refresh(false); }
    bool m_isTapperEditMode = false;
    void SetTapperEditMode(bool enable) { m_isTapperEditMode = enable; Refresh(false); }
    bool IsTapperEditMode() const { return m_isTapperEditMode; }

    // Puzzle 3D
    const Puzzle3dConfig& GetPuzzle3dConfig() const { return m_puzzle3d.config; }
    std::string GetPuzzle3dSelectedScreen() const { return m_puzzle3d.selectedScreen; }
    void SetPuzzle3dSelectedScreen(const std::string& scr) { m_puzzle3d.SetScreen(scr, m_editRoot); Refresh(); }

    int GetPuzzle3dViewRotation() const { return m_puzzle3d.viewRotation; }
    void SetPuzzle3dViewRotation(int r) { m_puzzle3d.viewRotation = r; Refresh(); }

    void SetPuzzle3dSelectedInspectorItem(const std::string& item) { m_puzzle3d.selectedInspectorItem = item; Refresh(); }
    void SetPuzzle3dSequence(const std::vector<int>& seq) { m_puzzle3d.SetSequence(seq); Refresh(); }

    Puzzle3dConfig& GetPuzzle3dConfigMutable() { return m_puzzle3d.config; }
    void SetPuzzle3dSelectedSlot(int idx) { m_puzzle3d.selectedSlotIndex = idx; Refresh(false); }
    int HitTestPuzzle3dSlot(float wx, float wy) const { return m_puzzle3d.HitTestSlot(wx, wy); }
    void SetPuzzle3dShowLabels(bool show) { m_puzzle3d.showSlotLabels = show; Refresh(false); }
    bool GetPuzzle3dShowLabels() const { return m_puzzle3d.showSlotLabels; }
    void SetPuzzle3dShowRulers(bool show) { m_puzzle3d.showRulers = show; Refresh(false); }
    bool GetPuzzle3dShowRulers() const { return m_puzzle3d.showRulers; }
    void SetPuzzle3dShowGhostGrid(bool show) { m_puzzle3d.showGhostGrid = show; Refresh(false); }
    bool GetPuzzle3dShowGhostGrid() const { return m_puzzle3d.showGhostGrid; }
    void SetPuzzle3dSwapFirstSlot(int idx) { m_puzzle3d.swapFirstSlot = idx; Refresh(false); }
    void SetPuzzle3dFloorFilter(int f) { m_puzzle3d.floorFilter = f; Refresh(false); }
    int GetPuzzle3dFloorFilter() const { return m_puzzle3d.floorFilter; }
    const std::vector<wxImage>& GetPuzzle3dGfxImages() const { return m_puzzle3d.m_puzzleGfxImages; }

    bool m_isPuzzle3dEditMode = false;
    int m_puzzle3dToolMode = 0; // 0 = Select
    std::function<void(float worldX, float worldY, bool isRightClick)> cb_OnPuzzle3dCanvasAction;

    void SetPuzzle3dEditMode(bool enable) { m_isPuzzle3dEditMode = enable; Refresh(false); }
    bool IsPuzzle3dEditMode() const { return m_isPuzzle3dEditMode; }
    void SetPuzzle3dToolMode(int mode) { m_puzzle3dToolMode = mode; Refresh(false); }
    int GetPuzzle3dToolMode() const { return m_puzzle3dToolMode; }

    void SetPuzzle3dHoveredSlot(int idx) { if (m_puzzle3d.hoveredSlotIndex != idx) { m_puzzle3d.hoveredSlotIndex = idx; Refresh(false); } }

    // Puzzle 2
    const Puzzle2Config& GetPuzzle2Config() const { return m_puzzle2.config; }
    std::string GetPuzzle2SelectedScreen() const { return m_puzzle2.selectedScreen; }

    void SetPuzzle2SelectedScreen(const std::string& scr) {
        m_puzzle2.SetScreen(scr, m_editRoot);
        m_roomWidth = m_puzzle2.puzzleWidth;
        m_roomHeight = m_puzzle2.puzzleHeight;
        AutoFit();
        Refresh();
    }

    void SetPuzzle2SelectedInspectorItem(const std::string& item) { m_puzzle2.selectedInspectorItem = item; Refresh(); }

    bool GetPuzzle2ShowDebug() const { return m_puzzle2.m_showDebugText; }
    void SetPuzzle2ShowDebug(bool show) { m_puzzle2.m_showDebugText = show; Refresh(); }

    int GetPuzzle2PieceCount() const { return (int)m_puzzle2.m_activeSlice.size(); }

    bool GetPuzzle2PieceVisible(int index) const {
        if (index >= 0 && index < m_puzzle2.m_pieceVisible.size()) return m_puzzle2.m_pieceVisible[index];
        return false;
    }

    void SetPuzzle2PieceVisible(int index, bool visible) {
        if (index >= 0 && index < m_puzzle2.m_pieceVisible.size()) {
            m_puzzle2.m_pieceVisible[index] = visible;
            Refresh();
        }
    }

    Puzzle2Config& GetPuzzle2ConfigMutable() { return m_puzzle2.config; }
    const std::vector<LoadedSprFrame>& GetPuzzle2SprFrames() const { return m_puzzle2.m_sprFrames; }
    std::vector<LoadedSprFrame>& GetPuzzle2SprFramesMutable() { return m_puzzle2.m_sprFrames; }
    const std::vector<wxImage>& GetPuzzle2GfxImages() const { return m_puzzle2.m_gfxImages; }
    const std::vector<wxBitmap>& GetPuzzle2GfxBitmaps() const { return m_puzzle2.m_gfxBitmaps; }
    std::string GetPuzzle2CurrentSprRelPath() const { return m_puzzle2.currentSprRelPath; }
    std::string GetPuzzle2CurrentGfxRelPath() const { return m_puzzle2.currentGfxRelPath; }

    void GetPuzzle2Origin(int& ox, int& oy) const { ox = m_puzzle2.puzzleOriginX; oy = m_puzzle2.puzzleOriginY; }

    void SyncPuzzle2ActiveSlice() { m_puzzle2.SyncActiveSlice(); Refresh(false); }
    void SetPuzzle2SelectedPiece(int idx) { m_puzzle2.selectedPieceIndex = idx; Refresh(false); }
    int HitTestPuzzle2Piece(float wx, float wy) const { return m_puzzle2.HitTestPiece(wx, wy); }
    void SetPuzzle2ShowGrid(bool show) { m_puzzle2.showGrid = show; Refresh(false); }
    bool GetPuzzle2ShowGrid() const { return m_puzzle2.showGrid; }
    void SetPuzzle2ShowRulers(bool show) { m_puzzle2.showRulers = show; Refresh(false); }
    bool GetPuzzle2ShowRulers() const { return m_puzzle2.showRulers; }
    void SetPuzzle2AddPreview(bool show, const wxBitmap& bmp = wxNullBitmap, int ox = 0, int oy = 0) {
        m_puzzle2.showAddPreview = show;
        m_puzzle2.addPreviewBmp = bmp;
        m_puzzle2.addPreviewOffX = ox;
        m_puzzle2.addPreviewOffY = oy;
        Refresh(false);
    }
    void UpdatePuzzle2AddPreviewPos(float wx, float wy) {
        m_puzzle2.addPreviewWorldX = wx;
        m_puzzle2.addPreviewWorldY = wy;
        Refresh(false);
    }

    bool m_isPuzzle2EditMode = false;
    bool m_isDraggingPuzzle2 = false;
    bool m_puzzle2SnapToGrid = false;
    int m_puzzle2ToolMode = 0; // 0 = Select, 1 = AddSpr, 2 = Offset

    std::function<void(float worldX, float worldY, bool isRightClick, bool isDrag)> cb_OnPuzzle2CanvasAction;
    std::function<void(float worldX, float worldY)> cb_OnPuzzle2CanvasMouseUp;
    std::function<void(float worldX, float worldY)> cb_OnPuzzle2CanvasHover;

    void SetPuzzle2EditMode(bool enable) { m_isPuzzle2EditMode = enable; Refresh(false); }
    bool IsPuzzle2EditMode() const { return m_isPuzzle2EditMode; }
    void SetPuzzle2ToolMode(int mode) { m_puzzle2ToolMode = mode; Refresh(false); }
    int GetPuzzle2ToolMode() const { return m_puzzle2ToolMode; }
    void SetPuzzle2SnapToGrid(bool snap) { m_puzzle2SnapToGrid = snap; Refresh(false); }
    bool IsPuzzle2SnapEnabled() const { return m_puzzle2SnapToGrid; }

    // MainMenu
    const MainMenuConfig& GetMainMenuConfig() const { return m_mainMenu.config; }
    MainMenuConfig& GetMainMenuConfigMutable() { return m_mainMenu.config; }
    std::vector<wxBitmap>& GetMainMenuIconsGfxMutable() { return m_mainMenu.m_iconsGfx; }
    void SetMainMenuSelectedInspectorItem(const std::string& item) { m_mainMenu.selectedInspectorItem = item; Refresh(false); }

    bool m_isMainMenuEditMode = false;
    bool m_isDraggingMainMenu = false;
    bool m_mainMenuShowGrid = true;
    bool m_mainMenuSnapToGrid = true;
    int m_mainMenuToolMode = 0; // 0 = Select/Move, 1 = Scale (Free Transform)
    int m_mainMenuSelectedId = -1;

    std::function<void(float worldX, float worldY, bool isRightClick, bool isDrag)> cb_OnMainMenuCanvasAction;
    std::function<void(float worldX, float worldY)> cb_OnMainMenuCanvasMouseUp;

    void SetMainMenuEditMode(bool enable) { m_isMainMenuEditMode = enable; Refresh(false); }
    bool IsMainMenuEditMode() const { return m_isMainMenuEditMode; }
    void SetMainMenuToolMode(int mode) { m_mainMenuToolMode = mode; Refresh(false); }
    int GetMainMenuToolMode() const { return m_mainMenuToolMode; }
    void SetMainMenuShowGrid(bool show) { m_mainMenuShowGrid = show; Refresh(false); }
    bool GetMainMenuShowGrid() const { return m_mainMenuShowGrid; }
    void SetMainMenuSnapToGrid(bool snap) { m_mainMenuSnapToGrid = snap; Refresh(false); }
    bool IsMainMenuSnapEnabled() const { return m_mainMenuSnapToGrid; }
    void SetMainMenuSelectedId(int id) {
        m_mainMenuSelectedId = id;
        m_mainMenu.selectedInspectorItem = (id >= 0) ? ("icon_" + std::to_string(id)) : "none";
        Refresh(false);
    }
    int GetMainMenuSelectedId() const { return m_mainMenuSelectedId; }

    float GetZoom() const { return m_zoom; }

    std::function<void(float worldX, float worldY)> cb_OnMainMenuCanvasHover;
    std::function<void(wxGraphicsContext* gc)> cb_OnMainMenuDrawOverlay;

    // MainMenu2
    const MainMenu2Config& GetMainMenu2Config() const { return m_mainMenu2.config; }
    MainMenu2Config& GetMainMenu2ConfigMutable() { return m_mainMenu2.config; }
    std::vector<wxBitmap>& GetMainMenu2IconsGfxMutable() { return m_mainMenu2.m_iconsGfx; }
    void SetMainMenu2SelectedInspectorItem(const std::string& item) { m_mainMenu2.selectedInspectorItem = item; Refresh(false); }
    int GetMainMenu2SelectedScreen() const { return m_mainMenu2.selectedScreenIndex; }
    void SetMainMenu2SelectedScreen(int index);

    bool m_isMainMenu2EditMode = false;
    int m_mainMenu2ToolMode = 0; // 0 = Select, 2 = Add
    std::function<void(float worldX, float worldY, bool isRightClick)> cb_OnMainMenu2CanvasAction;

    void SetMainMenu2EditMode(bool enable) { m_isMainMenu2EditMode = enable; Refresh(false); }
    bool IsMainMenu2EditMode() const { return m_isMainMenu2EditMode; }
    void SetMainMenu2ToolMode(int mode) { m_mainMenu2ToolMode = mode; Refresh(false); }
    int GetMainMenu2ToolMode() const { return m_mainMenu2ToolMode; }

    int HitTestMainMenu2Row(float worldX, float worldY) const { return m_mainMenu2.HitTestRow(worldX, worldY); }

    // Gratulace
    const GratulaceConfig& GetGratulaceConfig() const { return m_gratulace.config; }
    GratulaceConfig& GetGratulaceConfigMutable() { return m_gratulace.config; }
    std::vector<wxBitmap>& GetGratulaceIconsGfxMutable() { return m_gratulace.m_iconsGfx; }
    void SetGratulaceSelectedInspectorItem(const std::string& item) { m_gratulace.selectedInspectorItem = item; Refresh(false); }

    bool m_isGratulaceEditMode = false;
    int m_gratulaceToolMode = 0; // 0 = Select, 2 = Add
    std::function<void(float worldX, float worldY, bool isRightClick)> cb_OnGratulaceCanvasAction;

    void SetGratulaceEditMode(bool enable) { m_isGratulaceEditMode = enable; Refresh(false); }
    bool IsGratulaceEditMode() const { return m_isGratulaceEditMode; }
    void SetGratulaceToolMode(int mode) { m_gratulaceToolMode = mode; Refresh(false); }
    int GetGratulaceToolMode() const { return m_gratulaceToolMode; }

    // Krizovka (Crossword)
    const KrizovkaConfig& GetKrizovkaConfig() const { return m_krizovka.config; }
    std::string GetKrizovkaSelectedLevel() const { return m_krizovka.selectedLevel; }
    void SetKrizovkaSelectedLevel(const std::string& lvl) { m_krizovka.selectedLevel = lvl; m_krizovka.LoadLevelGfx(m_editRoot); Refresh(); }
    void SetKrizovkaSelectedInspectorItem(const std::string& item) { m_krizovka.selectedInspectorItem = item; Refresh(); }

    KrizovkaConfig& GetKrizovkaConfigMutable() { return m_krizovka.config; }
    const std::vector<wxImage>& GetKrizovkaIconImages() const { return m_krizovka.m_iconImages; }
    void SetKrizovkaSelectedWord(int idx) { m_krizovka.selectedWordIndex = idx; Refresh(false); }
    int HitTestKrizovkaWord(float wx, float wy) const { return m_krizovka.HitTestWord(wx, wy, m_txfScene); }

    bool m_isKrizovkaEditMode = false;
    int m_krizovkaToolMode = 0;
    std::function<void(float worldX, float worldY, bool isRightClick)> cb_OnKrizovkaCanvasAction;

    void SetKrizovkaEditMode(bool enable) { m_isKrizovkaEditMode = enable; Refresh(false); }
    bool IsKrizovkaEditMode() const { return m_isKrizovkaEditMode; }
    void SetKrizovkaToolMode(int mode) { m_krizovkaToolMode = mode; Refresh(false); }
    int GetKrizovkaToolMode() const { return m_krizovkaToolMode; }

    // Detected minigame variant selection
    const std::vector<MinigameVariant>& GetMazeVariants() const { return m_minigameVariants; }
    int GetSelectedMazeIndex() const { return m_selectedMazeIndex; }
    void SetSelectedMazeIndex(int index);

    bool IsEditMode() const { return m_isEditMode; }
    void SetEditMode(bool enable) { m_isEditMode = enable; Refresh(false); }

    // Simulated LAY parallax camera test controls
    bool IsCameraTestEnabled() const { return m_cameraTestEnabled; }
    void SetCameraTestEnabled(bool enable) { m_cameraTestEnabled = enable; if (!enable) { m_testCamX = 0; m_testCamY = 0; } Refresh(false); }
    int GetTestCamX() const { return m_testCamX; }
    int GetTestCamY() const { return m_testCamY; }
    void SetTestCamOffset(int camX, int camY) { m_testCamX = camX; m_testCamY = camY; Refresh(false); }

    // EXE-driven minigames edit mode
    bool m_isExeMinigameEditMode = false;
    void SetExeMinigameEditMode(bool enable) { m_isExeMinigameEditMode = enable; Refresh(false); }
    bool IsExeMinigameEditMode() const { return m_isExeMinigameEditMode; }

    // Assembly 0 Edit Mode (Pacman)
    bool m_isMga0EditMode = false;
    bool m_isDraggingMga0 = false;
    bool m_mga0ShowGrid = true;
    bool m_mga0SnapToGrid = true;
    int m_mga0ToolMode = 0; // 0=Select, 1=Brush, 2=Erase, 3=Fill, 4=Rect, 5=Eyedropper, 6=PlaceEnt, 7=LinkTp
    int m_mga0BrushW = 1;
    int m_mga0BrushH = 1;
    wxPoint m_mga0HoverCell = wxPoint(-1, -1);
    wxPoint m_mga0RectStart = wxPoint(-1, -1);
    wxPoint m_mga0SelectedCell = wxPoint(-1, -1);

    std::function<void(int gX, int gY, float worldX, float worldY, bool isRightClick, bool isDrag)> cb_OnMga0CanvasAction;
    std::function<void(int gX, int gY, float worldX, float worldY)> cb_OnMga0CanvasMouseUp;

    void SetMga0EditMode(bool enable) { m_isMga0EditMode = enable; Refresh(false); }
    bool IsMga0EditMode() const { return m_isMga0EditMode; }
    void SetMga0ToolMode(int mode) { m_mga0ToolMode = mode; Refresh(false); }
    int GetMga0ToolMode() const { return m_mga0ToolMode; }
    void SetMga0BrushSize(int w, int h) { m_mga0BrushW = std::max(1, w); m_mga0BrushH = std::max(1, h); Refresh(false); }
    void SetMga0ShowGrid(bool show) { m_mga0ShowGrid = show; Refresh(false); }
    bool IsMga0GridShown() const { return m_mga0ShowGrid; }
    void SetMga0SnapToGrid(bool snap) { m_mga0SnapToGrid = snap; Refresh(false); }
    bool IsMga0SnapEnabled() const { return m_mga0SnapToGrid; }
    wxPoint GetMga0RectStart() const { return m_mga0RectStart; }
    void SetMga0SelectedCell(const wxPoint& pt) { m_mga0SelectedCell = pt; Refresh(false); }
    wxPoint GetMga0SelectedCell() const { return m_mga0SelectedCell; }

    // Assembly 1 Edit Mode (Spinda, Platfus)
    bool m_isMga1EditMode = false;
    bool m_isDraggingMga1 = false;
    bool m_mga1ShowGrid = true;
    bool m_mga1SnapToGrid = true;
    int m_mga1ToolMode = 0;
    int m_mga1BrushW = 1;
    int m_mga1BrushH = 1;
    wxPoint m_mga1HoverCell = wxPoint(-1, -1);
    wxPoint m_mga1RectStart = wxPoint(-1, -1);

    std::function<void(int gX, int gY, float worldX, float worldY, bool isRightClick, bool isDrag)> cb_OnMga1CanvasAction;
    std::function<void(int gX, int gY, float worldX, float worldY)> cb_OnMga1CanvasMouseUp;

    void SetMga1EditMode(bool enable) { m_isMga1EditMode = enable; Refresh(false); }
    bool IsMga1EditMode() const { return m_isMga1EditMode; }
    void SetMga1ToolMode(int mode) { m_mga1ToolMode = mode; Refresh(false); }
    int GetMga1ToolMode() const { return m_mga1ToolMode; }
    void SetMga1BrushSize(int w, int h) { m_mga1BrushW = std::max(1, w); m_mga1BrushH = std::max(1, h); Refresh(false); }
    void SetMga1ShowGrid(bool show) { m_mga1ShowGrid = show; Refresh(false); }
    bool IsMga1GridShown() const { return m_mga1ShowGrid; }
    void SetMga1SnapToGrid(bool snap) { m_mga1SnapToGrid = snap; Refresh(false); }
    bool IsMga1SnapEnabled() const { return m_mga1SnapToGrid; }
    wxPoint GetMga1RectStart() const { return m_mga1RectStart; }

    wxPoint m_mga1SelectedCell = wxPoint(-1, -1);
    void SetMga1SelectedCell(const wxPoint& pt) { m_mga1SelectedCell = pt; Refresh(false); }
    wxPoint GetMga1SelectedCell() const { return m_mga1SelectedCell; }

    // Assembly 2 Edit Mode (BomberGirl)
    bool IsMga2EditMode() const { return m_isMga2EditMode; }
    void SetMga2EditMode(bool enable) { m_isMga2EditMode = enable; Refresh(false); }

    int GetMga2ToolMode() const { return m_mga2ToolMode; }
    void SetMga2ToolMode(int mode) { m_mga2ToolMode = mode; Refresh(false); }

    bool IsMga2GridShown() const { return m_mga2ShowGrid; }
    void SetMga2ShowGrid(bool show) { m_mga2ShowGrid = show; Refresh(false); }

    bool IsMga2SnapEnabled() const { return m_mga2SnapToGrid; }
    void SetMga2SnapToGrid(bool snap) { m_mga2SnapToGrid = snap; Refresh(false); }

    bool IsMga2DimInactiveLayer() const { return m_mga2DimInactive; }
    void SetMga2DimInactiveLayer(bool dim) { m_mga2DimInactive = dim; Refresh(false); }

    int GetMga2ActiveLayer() const { return m_mga2ActiveLayer; }
    void SetMga2ActiveLayer(int layer) { m_mga2ActiveLayer = layer; Refresh(false); }

    std::function<void(int gridX, int gridY, float worldX, float worldY, bool isRightClick, bool isDrag)> cb_OnMga2CanvasAction;
    std::function<void(int gridX, int gridY, float worldX, float worldY)> cb_OnMga2CanvasMouseUp;

    void SetMga2BrushSize(int w, int h) { m_mga2BrushW = std::max(1, w); m_mga2BrushH = std::max(1, h); Refresh(false); }
    int GetMga2BrushW() const { return m_mga2BrushW; }
    int GetMga2BrushH() const { return m_mga2BrushH; }

    // Assembly 3 Edit Mode (Laser, Soko, Worm)
    bool m_isMga3EditMode = false;
    bool m_isDraggingMga3 = false;
    bool m_mga3ShowGrid = true;
    bool m_mga3SnapToGrid = true;
    int m_mga3ToolMode = 0; // 0=Select, 1=Brush, 2=Erase, 3=Fill, 4=Rect, 5=Eyedropper, 6=PlaceEnt, 7=DrawPath, 8=Link
    int m_mga3BrushW = 1;
    int m_mga3BrushH = 1;
    wxPoint m_mga3HoverCell = wxPoint(-1, -1);
    wxPoint m_mga3RectStart = wxPoint(-1, -1);

    std::function<void(int gX, int gY, float worldX, float worldY, bool isRightClick, bool isDrag)> cb_OnMga3CanvasAction;
    std::function<void(int gX, int gY, float worldX, float worldY)> cb_OnMga3CanvasMouseUp;

    void SetMga3EditMode(bool enable) { m_isMga3EditMode = enable; Refresh(false); }
    bool IsMga3EditMode() const { return m_isMga3EditMode; }
    void SetMga3ToolMode(int mode) { m_mga3ToolMode = mode; Refresh(false); }
    int GetMga3ToolMode() const { return m_mga3ToolMode; }
    void SetMga3BrushSize(int w, int h) { m_mga3BrushW = std::max(1, w); m_mga3BrushH = std::max(1, h); Refresh(false); }
    void SetMga3ShowGrid(bool show) { m_mga3ShowGrid = show; Refresh(false); }
    bool GetMga3ShowGrid() const { return m_mga3ShowGrid; }
    bool IsMga3GridShown() const { return m_mga3ShowGrid; }
    void SetMga3SnapToGrid(bool snap) { m_mga3SnapToGrid = snap; Refresh(false); }
    bool IsMga3SnapEnabled() const { return m_mga3SnapToGrid; }
    void GetActiveMga3GridInfo(int& tileW, int& tileH, int& cols, int& rows) const;

    const std::string& GetCurrentCdrIssue() const { return m_cdrIssue; }

    /// Centers the viewport on (worldX, worldY) or on the active minigame's player spawn.
    void FocusOnPoint(float worldX, float worldY, float targetZoom = 1.0f);
    void FocusOnActiveMinigamePlayer();

private:
    void OnPaint(wxPaintEvent& event);
    void OnSize(wxSizeEvent& event);
    void OnMouseWheel(wxMouseEvent& event);
    void OnMouseDrag(wxMouseEvent& event);
    void OnMouseLeftDown(wxMouseEvent& event);
    void OnMouseLeftUp(wxMouseEvent& event);
    void OnMouseRightDown(wxMouseEvent& event);
    void OnMouseRightUp(wxMouseEvent& event);

    // Assembly 2 (BomberGirl) internal edit state
    bool m_isMga2EditMode = false;
    int m_mga2ToolMode = 0;    // 0=Select, 1=Brush, 2=Erase, 3=Fill, 4=Rect, 5=Eyedropper, 6=PlaceEnt, 7=DrawPath, 8=Link
    bool m_mga2ShowGrid = true;
    bool m_mga2SnapToGrid = true;
    bool m_mga2DimInactive = false;
    int m_mga2ActiveLayer = 0; // 0=lineXX, 1=ontopXX, 2=Entities
    bool m_isDraggingMga2 = false;
    wxPoint m_mga2RectStart = wxPoint(-1, -1);
    wxPoint m_mga2HoverCell = wxPoint(-1, -1);

    wxPoint m_rightDownPos = wxPoint(-1, -1);

    int m_mga2BrushW = 1;
    int m_mga2BrushH = 1;

    bool m_isEditMode = false;
};
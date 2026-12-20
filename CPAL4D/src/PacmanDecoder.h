#pragma once
#include <string>
#include <filesystem>
#include <vector>
#include <map>

/// Single enemy/creature spawn definition in a Pacman level.
struct PacmanCreature {
    int type = 0;
    int x = 0;
    int y = 0;
    int numWays = 0;
};

/// Single Pacman level layout including ground/ontop grids, player spawn, teleport links, and creatures.
struct PacmanLevel {
    int id = 0;
    std::map<int, std::string> lines;
    std::map<int, std::string> ontop;

    int time = 0;
    int maxCreats = 0;
    int numKeys = 0;
    int numCreats = 0;
    int plrX = 0;
    int plrY = 0;
    int plrDir = 0;

    std::map<int, std::pair<int, int>> ontopData2;
    std::vector<PacmanCreature> creatures;
};

/// Full Pacman minigame configuration decoded from INI.
struct PacmanConfig {
    bool isCustomBlud = false;
    int numLevels = 0;
    int startLevel = 0;

    int fallEnable = 0;
    int cursorEnable = 0;
    std::string music;
    int creatChgTime = 0;
    int creatAddTime = 0;

    // Tile dimensions in pixels
    int wallXSz = 40;
    int wallYSz = 40;

    std::string mainGfx;
    std::string ontopGfx;
    std::string backGfx;
    std::string beamGfx;
    std::string keyGfx;

    // Ontop object lookup tables
    std::vector<int> ontopMap;
    std::vector<int> ontopLoop;
    std::vector<int> ontopWalk;
    std::vector<int> ontopFx;

    // Base GFX frame ranges for terrain and interactive elements
    int gfxIn0 = 0, gfxIns = 0;
    int gfxWall0 = 0, gfxWalls = 0;
    int gfxFloat0 = -1, gfxFloats = 0;
    int gfxExit0 = -1, gfxExits = 0;
    int gfxKey0 = 0, gfxKeys = 0;
    int gfxLock0 = 0, gfxLocks = 0;

    int plrcrType = 0;
    int plrAlwaysMoving = 0;

    // Audio clips and per-creature movement speeds
    std::map<std::string, std::string> sounds;
    std::map<int, int> creatSpeeds;

    std::map<std::string, std::string> extraParams;

    std::map<int, PacmanLevel> levels;
};

/// Parser for Pacman minigame INI configuration files.
class PacmanDecoder {
public:
    /// Decodes Pacman GFX paths, ontop lookup tables, creature speeds, and levels from the project workspace.
    static PacmanConfig Decode(const std::string& minigameName, const std::filesystem::path& editRoot);
};

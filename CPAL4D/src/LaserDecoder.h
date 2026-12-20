#pragma once
#include <string>
#include <filesystem>
#include <vector>
#include <map>

/// Single enemy/creature spawn definition in a Laser level.
struct LaserCreature {
    int type = 0;
    int x = 0;
    int y = 0;
    int numWays = 0;
};

/// Single Laser level layout including ground/ontop grids, player spawn, logic links, and creatures.
struct LaserLevel {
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
    std::vector<LaserCreature> creatures;
};

/// Full Laser minigame configuration decoded from INI.
struct LaserConfig {
    bool isLaser = false;
    int numLevels = 0;
    int startLevel = 0;

    int fallEnable = 0;
    int cursorEnable = 0;
    std::string music;

    int wallXSz = 40;
    int wallYSz = 40;

    std::string mainGfx;
    std::string ontopGfx;
    std::string backGfx;
    std::string beamGfx;
    std::string keyGfx;

    std::map<std::string, std::string> extraParams; // Preserves auxiliary INI keys (cps_*, GFX*, etc.)

    std::vector<int> ontopMap;
    std::vector<int> ontopLoop;
    std::vector<int> ontopWalk;
    std::vector<int> ontopFx;
    std::vector<int> ontopEdit;

    int gfxIn0 = 0, gfxIns = 0;
    int gfxWall0 = 0, gfxWalls = 0;
    int gfxLight0 = 0;
    int gfxFloat0 = -1, gfxFloats = 0;
    int gfxExit0 = -1, gfxExits = 0;
    int gfxKey0 = 0, gfxKeys = 0;
    int gfxLock0 = 0, gfxLocks = 0;
    int gfxRnd = 0;
    std::vector<int> gfxRndValues;

    int plrcrType = 0;
    int assemblyType = 0;

    std::map<std::string, std::string> sounds;
    std::map<int, int> creatSpeeds;

    std::map<int, LaserLevel> levels;
};

/// Parser for Laser minigame INI configuration files.
class LaserDecoder {
public:
    /// Decodes Laser GFX paths, ontop lookup tables, audio/speed maps, and levels from the project workspace.
    static LaserConfig Decode(const std::string& minigameName, const std::filesystem::path& editRoot);
};

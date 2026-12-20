#pragma once
#include <string>
#include <map>
#include <vector>
#include <filesystem>

/// Single patrol waypoint coordinate for a Spinda creature.
struct SpindaWaypoint {
    int x = 0;
    int y = 0;
};

/// Single enemy/creature spawn definition with its patrol waypoint list.
struct SpindaCreature {
    int type = 0;
    int x = 0;
    int y = 0;
    std::vector<SpindaWaypoint> ways;
};

/// Single key or lock placement in a Spinda level.
struct SpindaKey {
    int type = 0;
    int x = 0;
    int y = 0;
};

/// Single Spinda level layout including ground/ontop grids, player spawn, creatures, and keys.
struct SpindaLevel {
    int id = 0;
    int timeMs = 0;
    int plrX = 0;
    int plrY = 0;
    int plrDir = 3;

    std::map<int, std::string> lines;
    std::map<int, std::string> ontop;
    std::vector<SpindaCreature> creatures;
    std::vector<SpindaKey> keys;
};

/// Full Spinda minigame configuration decoded from INI.
struct SpindaConfig {
    bool isSpinda = false;
    std::string resolvedIniRelPath; // e.g. "blud/spinda_2.ini" or "blud/blud2.ini"
    std::string cdromekSectionName; // e.g. "spinda_2" or "blud"
    bool paramsFromCdromekIni = false;

    int numLevels = 0;
    int startLevel = 0;

    std::string mainGfx = "blud\\blud2.gfx";
    std::string backGfx = "blud\\back2.gfx";
    std::string keyGfx = "blud\\blud2.gfx";

    int wallXSz = 30;
    int wallYSz = 30;
    int plrCrType = 4;

    // Base GFX frame ranges for terrain, exits, keys, and locks
    int gfxIn0 = 3;
    int gfxIns = 13;
    int gfxWall0 = 16;
    int gfxWalls = 12;
    int gfxExit0 = 28;
    int gfxExits = 10;
    int gfxKey0 = 38;
    int gfxKeys = 3;
    int gfxLock0 = 41;
    int gfxLocks = 3;

    int fallEnable = 1;
    int cursorEnable = 0;

    std::map<int, SpindaLevel> levels;
    std::map<std::string, std::string> extraParams;
};

/// Parser for Spinda minigame INI configuration files.
class SpindaDecoder {
public:
    /// Decodes Spinda GFX ranges, level grids, keys, and creature patrol paths from the project workspace.
    static SpindaConfig Decode(const std::string& minigameName, const std::filesystem::path& editRoot);
};

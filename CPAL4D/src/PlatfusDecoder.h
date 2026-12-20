#pragma once
#include <string>
#include <map>
#include <vector>
#include <filesystem>

/// Single key or lock placement in a Platfus level.
struct PlatfusKey {
    int type = 0;
    int x = 0;
    int y = 0;
};

/// Single patrol waypoint coordinate for a Platfus creature.
struct PlatfusWaypoint {
    int x = 0;
    int y = 0;
};

/// Single enemy/creature spawn definition with its patrol waypoint list.
struct PlatfusCreature {
    int type = 0;
    int x = 0;
    int y = 0;
    std::vector<PlatfusWaypoint> ways;
};

/// Single Platfus level layout including terrain grid, keys, creatures, and player spawn.
struct PlatfusLevel {
    int id = 0;
    int timeMs = 0;
    std::map<int, std::string> lines;
    std::vector<PlatfusKey> keys;
    std::vector<PlatfusCreature> creatures;
    int plrX = -1;
    int plrY = -1;
    int plrDir = 0;
};

/// Full Platfus minigame configuration decoded from INI.
struct PlatfusConfig {
    bool isPlatfus = false;
    bool paramsFromCdromekIni = false;
    std::string cdromekSectionName = "platfus";
    std::string resolvedIniRelPath = "blud/blud.ini";

    std::string mainGfx = "blud/blud.gfx";
    std::string backGfx = "blud/back.gfx";
    int numLevels = 0;
    int startLevel = 0;
    int fallEnable = 0;
    int cursorEnable = 1;

    int wallXSz = 30;
    int wallYSz = 30;
    int plrCrType = 1;

    // Base frame indices in blud/blud.gfx
    int gfxIn0 = 6;      // Ground (6) + pipes & arrows (7..18)
    int gfxIns = 13;
    int gfxWall0 = 19;   // Walls, blocks & bends (19..34)
    int gfxWalls = 16;
    int gfxExit0 = 35;   // Arrows & start/finish blocks (35..51)
    int gfxExits = 17;
    int gfxKey0 = 52;    // Red, purple, yellow keys (52..54)
    int gfxKeys = 3;
    int gfxLock0 = 55;   // Keyholes (55..57)
    int gfxLocks = 3;

    std::map<int, PlatfusLevel> levels;
    std::map<std::string, std::string> extraParams;
};

/// Parser for Platfus minigame INI configuration files.
class PlatfusDecoder {
public:
    /// Decodes Platfus GFX ranges, level grids, keys, and creature patrol paths from the project workspace.
    static PlatfusConfig Decode(const std::string& minigameName, const std::filesystem::path& editRoot);

private:
    /// Trims leading and trailing whitespace from an INI token.
    static std::string TrimStr(const std::string& s);
};

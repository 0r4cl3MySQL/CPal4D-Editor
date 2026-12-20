#pragma once
#include <string>
#include <vector>
#include <map>
#include <filesystem>

/// Single enemy/creature spawn definition in a Bomber level.
struct BomberCreature {
    int type = 0;
    int x = 0;
    int y = 0;
    int numways = 0;
};

/// Single key or lock placement in a Bomber level.
struct BomberKey {
    int type = 0;
    int x = 0;
    int y = 0;
};

/// Single Bomber level layout including ground/ontop grids, player spawn, creatures, and keys.
struct BomberLevel {
    int id = 0;
    int time = 0;
    int numcreats = 0;
    int numkeys = 0;
    int plrX = 0, plrY = 0;
    int plrDir = 3;
    std::map<int, std::string> lines;
    std::map<int, std::string> ontop;
    std::vector<BomberCreature> creatures;
    std::vector<BomberKey> keys;
};

/// Full Bomber minigame configuration decoded from INI.
struct BomberConfig {
    bool isBomber = false;
    int numLevels = 0;
    int startLevel = 0;
    std::string mainGfx, ontopGfx, fireGfx, keyGfx;
    int plrCrType = 5;
    int wallXSz = 40, wallYSz = 40;

    int gfxExit0 = 10;

    std::vector<int> ontopMap;
    std::vector<int> ontopFx;
    std::vector<int> ontopWalk;
    std::map<int, int> creatSpeeds;

    std::map<int, BomberLevel> levels;
    std::map<std::string, std::string> extraParams;
};

/// Parser for Bomber minigame INI configuration files.
class BomberDecoder {
public:
    /// Decodes Bomber GFX paths, ontop lookup tables, creature speeds, and levels from the project workspace.
    static BomberConfig Decode(const std::string& minigameName, const std::filesystem::path& editRoot);
};

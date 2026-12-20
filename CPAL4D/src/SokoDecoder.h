#pragma once
#include <string>
#include <vector>
#include <map>
#include <filesystem>

/// Single enemy/creature spawn definition in a Soko level.
struct SokoCreature {
    int type = 0;
    int x = 0;
    int y = 0;
};

/// Single Soko level layout including ground/ontop grids, player spawn, creatures, and logic links.
struct SokoLevel {
    int id = 0;
    int time = 0;
    int plrX = 0, plrY = 0;
    int plrDir = 3;
    std::map<int, std::string> lines;
    std::map<int, std::string> ontop;
    std::vector<SokoCreature> creatures;
    std::map<int, std::pair<int, int>> ontopData2;
};

/// Full Soko (Sokoban/laser) minigame configuration decoded from INI.
struct SokoConfig {
    bool isSoko = false;
    int numLevels = 0;
    int startLevel = 0;
    std::string mainGfx, ontopGfx, backGfx, beamGfx, keyGfx;
    int plrCrType = 12;
    int wallXSz = 40, wallYSz = 40;

    // Base GFX frame offsets for mapping ASCII map characters to tile indices
    int gfxIn0 = 6;
    int gfxWall0 = 28;
    int gfxWall1 = 37;

    std::vector<int> ontopMap;
    std::vector<int> ontopFx;

    std::map<int, SokoLevel> levels;
    std::map<std::string, std::string> extraParams;
};

/// Parser for Soko minigame INI configuration files.
class SokoDecoder {
public:
    /// Decodes Soko GFX paths, ontop lookup tables, and levels from the project workspace.
    static SokoConfig Decode(const std::string& minigameName, const std::filesystem::path& editRoot);
};

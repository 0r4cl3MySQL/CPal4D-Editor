#pragma once
#include <string>
#include <vector>
#include <map>
#include <filesystem>
#include <wx/gdicmn.h>

/// Single enemy/creature spawn definition with its patrol waypoints in a Worm level.
struct WormCreature {
    int type = 0;
    int x = 0;
    int y = 0;
    std::vector<wxPoint> ways;
};

/// Single key or lock placement in a Worm level.
struct WormKey {
    int type = 0;
    int x = 0;
    int y = 0;
};

/// Single Worm level layout including ground/ontop grids, player spawn, creatures, and keys.
struct WormLevel {
    int plrX = 0;
    int plrY = 0;
    int plrDir = 0;
    int timeMs = 0;

    std::map<int, std::string> lines;
    std::map<int, std::string> ontop;

    std::vector<WormCreature> creatures;
    std::vector<WormKey> keys;
};

/// Full Worm minigame configuration decoded from INI.
struct WormConfig {
    bool isWorm = false;
    int numLevels = 0;
    int startLevel = 0;
    int wallXSz = 32; // Default tile size for Worm
    int wallYSz = 32;

    int gfxIn0 = 6;
    int gfxWall0 = 29;
    std::vector<int> gfxOntop0;

    std::map<int, WormLevel> levels;
    std::map<std::string, std::string> extraParams;
};

/// Parser for Worm minigame INI configuration files.
class WormDecoder {
public:
    /// Decodes Worm tile offsets, ontop tables, and level layouts from the project workspace.
    static WormConfig Decode(const std::string& minigameName, const std::filesystem::path& editRoot);
};

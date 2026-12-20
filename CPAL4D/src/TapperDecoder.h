#pragma once
#include <string>
#include <vector>
#include <map>
#include <filesystem>

/// Single customer/NPC type definition in Tapper (sprite sheet, RGB tint, and movement speed).
struct TapperNpcDef {
    int id = -1;
    std::string gfxFile;
    std::vector<int> tint;
    int speed = 0;
};

/// Single Tapper pub level definition including background GFX, bar table layout, and NPC wave parameters.
struct TapperLevelDef {
    int id = -1;
    std::string backGfx;
    std::vector<int> tables;
    int npcsTypesNum = 0;
    std::vector<int> npcsTypes;
    std::vector<int> npcsMax;
    std::vector<int> npcsWait;
    std::vector<int> npcsWaitRnd;
};

/// Full Tapper minigame configuration decoded from INI.
struct TapperConfig {
    bool isTapper = false;
    std::string name;

    std::vector<int> medals;
    std::string levelIniPath;

    int numLevels = 0;
    int startLevel = 1;
    int numNpcs = 0;

    std::map<int, TapperNpcDef> npcs;
    std::map<int, TapperLevelDef> levels;
    std::map<std::string, std::string> extraParams;
};

/// Parser for Tapper minigame INI configuration files.
class TapperDecoder {
public:
    /// Decodes Tapper NPC definitions, pub levels, and medal thresholds from the project workspace.
    static TapperConfig Decode(const std::filesystem::path& romFile, const std::filesystem::path& editRoot, const std::string& cdrIssue);
};

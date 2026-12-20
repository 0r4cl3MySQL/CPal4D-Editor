#pragma once
#include <string>
#include <vector>
#include <map>
#include <filesystem>

/// Single Boulder cave level definition including diamond quota, timer, hero spawn, and tile grid.
struct BoulderLevelDef {
    int id = -1;
    int numDiamonds = 0;
    int time = 0;
    int customBackGfx = 0;
    std::vector<int> heroPos;
    std::map<int, std::vector<int>> lines;
};

/// Full Boulder minigame configuration decoded from INI.
struct BoulderConfig {
    bool isBoulder = false;
    std::string name;

    std::string levelIniPath;
    bool isEditMode = false;

    int numLevels = 0;
    int startLevel = 1;

    std::map<int, BoulderLevelDef> levels;
    std::map<std::string, std::string> extraParams;
};

/// Parser for Boulder minigame INI configuration files.
class BoulderDecoder {
public:
    /// Decodes Boulder level definitions and parameters from the project workspace.
    static BoulderConfig Decode(const std::filesystem::path& romFile, const std::filesystem::path& editRoot, const std::string& cdrIssue);
};

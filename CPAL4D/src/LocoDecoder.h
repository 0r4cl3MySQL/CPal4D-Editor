#pragma once

#include <string>
#include <filesystem>
#include <vector>
#include <map>

/// Single Loco track puzzle level with a 10x12 tile grid and time limit.
struct LocoLevel
{
    int id = 0;
    int timeMs = 10000;
    std::vector<std::string> lines;
    int grid[10][12] = {};

    LocoLevel() {
        for (int r = 0; r < 10; ++r) {
            for (int c = 0; c < 12; ++c) {
                grid[r][c] = 8; // 08 = Default empty tile in Loco
            }
        }
    }
};

/// Full Loco minigame configuration decoded from INI.
struct LocoConfig
{
    bool isLoco = false;
    std::string sectionName = "loco";
    std::string levelIniPath;
    std::string medalsAfter = "5,10,15";
    int editMode = 0;
    int numLevels = 0;
    int startLevel = 1;
    std::map<std::string, std::string> extraParams;
    std::map<int, LocoLevel> levels;
};

/// Parser for Loco minigame INI configuration files.
class LocoDecoder
{
public:
    /// Decodes Loco level grids, medal thresholds, and parameters from the project workspace.
    static LocoConfig Decode(
        const std::filesystem::path& romFile,
        const std::filesystem::path& editRoot,
        const std::string& cdrIssue
    );
};

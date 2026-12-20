#pragma once
#include <string>
#include <vector>
#include <map>
#include <filesystem>

/// Bonus spawn timing, animation list, weights, and score values for Quickmania.
struct QuickmaniaBonus {
    int showMin = 0;
    int showRnd = 0;
    int extratime = 0;
    std::vector<std::string> anims;
    std::vector<int> weigh;
    std::vector<int> pts;
};

/// Global scoring parameters for Quickmania.
struct QuickmaniaPoints {
    int qbonus = 0;
    int level = 0;
    int time = 0;
};

/// Single Quickmania level definition controlling snail/enemy spawn rates, timers, and animations.
struct QuickmaniaLevel {
    int showMin = 0;
    int showRnd = 0;
    int maxSneks = 0;
    int time = 0;
    int snails = 0;

    std::vector<std::string> snekAnis;
    std::vector<std::string> snekDeaths;
    std::vector<int> snekWeigh;
    std::vector<int> snekKilled;
    std::vector<int> snekPts;
};

/// Full Quickmania minigame configuration decoded from INI.
struct QuickmaniaConfig {
    bool isQuickmania = false;
    bool isInter = false;
    std::string name;
    std::string levelIniPath;

    int numLevels = 0;
    std::vector<int> medalsAfter;
    int hiScore = 0;

    QuickmaniaBonus bonus;
    QuickmaniaPoints points;
    std::map<int, QuickmaniaLevel> levels;
    std::map<std::string, std::string> extraParams;
};

/// Parser for Quickmania minigame INI configuration files.
class QuickmaniaDecoder {
public:
    /// Decodes Quickmania global parameters, bonus/point tables, and levels from the project workspace.
    static QuickmaniaConfig Decode(const std::filesystem::path& romFile, const std::filesystem::path& editRoot, const std::string& cdrIssue);
};

#pragma once
#include <string>
#include <map>
#include <vector>
#include <filesystem>

/// Configuration data decoded from a Flappy minigame INI file.
struct FlappyConfig {
    bool isFlappy = false;
    std::vector<int> medalsAfter;
    std::map<int, std::vector<int>> difficultyLevels; // 0 = Easy, 1 = Medium, 2 = Hard
    std::map<std::string, std::string> extraParams;
};

/// Parser for Flappy minigame INI configuration files.
class FlappyDecoder {
public:
    /// Decodes Flappy medal thresholds and difficulty-tiered level lists from the project workspace.
    static FlappyConfig Decode(const std::string& minigameName, const std::filesystem::path& editRoot);
};

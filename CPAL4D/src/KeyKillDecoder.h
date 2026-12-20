#pragma once
#include <string>
#include <vector>
#include <map>
#include <filesystem>

/// Configuration data decoded from a KeyKill minigame INI file.
struct KeyKillConfig {
    bool isKeyKill = false;
    bool isLeftover = false;
    std::string name;

    int hiScore = 0;
    int numAnims = -1;
    std::vector<int> medalsAfter;
    std::map<std::string, std::string> extraParams;
};

/// Parser for KeyKill minigame INI configuration files.
class KeyKillDecoder {
public:
    /// Decodes KeyKill animation counts, medal thresholds, and parameters from the project workspace.
    static KeyKillConfig Decode(const std::filesystem::path& romFile, const std::filesystem::path& editRoot, const std::string& cdrIssue);
};

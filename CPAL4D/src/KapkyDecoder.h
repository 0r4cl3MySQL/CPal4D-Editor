#pragma once
#include <string>
#include <vector>
#include <map>
#include <filesystem>

/// Configuration data decoded from a Kapky minigame INI file.
struct KapkyConfig {
    bool isKapky = false;
    std::string name;
    std::vector<int> medalsAfter;
    int hiScore = 0;
};

/// Parser for Kapky minigame INI configuration files.
class KapkyDecoder {
public:
    /// Decodes Kapky medal thresholds and high-score defaults from the project workspace.
    static KapkyConfig Decode(const std::filesystem::path& romFile, const std::filesystem::path& editRoot, const std::string& cdrIssue);
};

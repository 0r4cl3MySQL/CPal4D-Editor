#pragma once
#include <string>
#include <vector>
#include <map>
#include <filesystem>

/// Configuration data decoded from a Pisk (Piškvorky) minigame INI file.
struct PiskConfig {
    bool isPisk = false;
    std::string name;

    int hiScore = 0;
    std::vector<int> medalsAfter;
    std::map<std::string, std::string> extraParams;
};

/// Parser for Pisk minigame INI configuration files.
class PiskDecoder {
public:
    /// Decodes Pisk high-score defaults, medal thresholds, and parameters from the project workspace.
    static PiskConfig Decode(const std::filesystem::path& romFile, const std::filesystem::path& editRoot, const std::string& cdrIssue);
};

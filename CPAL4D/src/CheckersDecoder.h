#pragma once
#include <string>
#include <vector>
#include <map>
#include <filesystem>

/// Configuration data decoded from a Checkers minigame INI file.
struct CheckersConfig {
    bool isCheckers = false;
    std::string name;

    bool isSmallGame = false;
    bool getMedals = false;
    std::vector<int> medalsAfter;
    std::map<std::string, std::string> extraParams;
};

/// Parser for Checkers minigame INI configuration files.
class CheckersDecoder {
public:
    /// Decodes Checkers gameplay flags and medal thresholds from the project workspace.
    static CheckersConfig Decode(const std::filesystem::path& romFile, const std::filesystem::path& editRoot, const std::string& cdrIssue);
};

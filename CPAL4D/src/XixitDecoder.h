#pragma once
#include <string>
#include <vector>
#include <map>
#include <filesystem>

/// Configuration data decoded from a Xixit minigame INI file.
struct XixitConfig {
    bool isXixit = false;
    std::string name;

    int hiScore = 0;
    std::vector<int> medalsAfter;
    std::map<std::string, std::string> extraParams;
};

/// Parser for Xixit minigame INI configuration files.
class XixitDecoder {
public:
    /// Decodes Xixit high-score defaults, medal thresholds, and parameters from the project workspace.
    static XixitConfig Decode(const std::filesystem::path& romFile, const std::filesystem::path& editRoot, const std::string& cdrIssue);
};

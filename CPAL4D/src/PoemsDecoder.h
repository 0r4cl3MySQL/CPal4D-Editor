#pragma once
#include <string>
#include <vector>
#include <filesystem>
#include <map>

/// Configuration data decoded from a Poems minigame INI file.
struct PoemsConfig {
    bool isPoems = false;
    std::filesystem::path masterIniPath;
    std::string sectionName = "poems";
    std::vector<int> medalsAfter;
    std::vector<int> poemIds;
    std::vector<int> wordIds;
    std::map<std::string, std::string> extraParams;
};

/// Parser for Poems minigame INI configuration files.
class PoemsDecoder {
public:
    /// Decodes poem TXF IDs, word-bank TXF IDs, and medal thresholds from the project workspace.
    static PoemsConfig Decode(const std::string& romName, const std::filesystem::path& editRoot);
};

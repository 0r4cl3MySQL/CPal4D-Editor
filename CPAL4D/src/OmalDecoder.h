#pragma once
#include <string>
#include <vector>
#include <filesystem>
#include <map>

/// Single coloring page definition in Omal, including GFX sheet, audio, and per-segment palette IDs.
struct OmalLevel {
    std::string name;
    std::string picgfx;
    int picframe = 0;
    std::string sound;
    std::vector<int> colors; // Assigned palette color IDs for each colorable segment
};

/// Full Omal (coloring book) minigame configuration decoded from INI.
struct OmalConfig {
    bool isOmal = false;
    std::filesystem::path masterIniPath;
    std::string sectionName = "omal";
    std::vector<OmalLevel> levels;
    std::map<std::string, std::string> extraParams;
};

/// Parser for Omal minigame INI configuration files.
class OmalDecoder {
public:
    /// Decodes Omal coloring pages, segment color assignments, and parameters from the project workspace.
    static OmalConfig Decode(
        const std::filesystem::path& romFile,
        const std::filesystem::path& editRoot,
        const std::string& cdrIssue
    );
};

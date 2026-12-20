#pragma once
#include <string>
#include <vector>
#include <filesystem>
#include <map>

/// Configuration data decoded from a Ksichty (face creator) minigame INI file.
struct KsichtyConfig {
    bool isKsichty = false;
    bool isLeftover = false;
    std::string name;
    std::filesystem::path masterIniPath;
    bool hasGfxFname = false;
    bool hasDefSprites = false;
    std::vector<std::string> gfxFiles;

    std::vector<int> medalsafter;
    std::vector<int> startgfx;
    std::vector<int> numgfx;
    std::vector<int> defsprites;

    std::map<std::string, std::string> extraParams;
};

/// Parser for Ksichty minigame INI configuration files.
class KsichtyDecoder {
public:
    /// Decodes Ksichty GFX banks, part ranges, and default sprite indices from the project workspace.
    static KsichtyConfig Decode(
        const std::filesystem::path& romFile,
        const std::filesystem::path& editRoot,
        const std::string& cdrIssue
    );
};

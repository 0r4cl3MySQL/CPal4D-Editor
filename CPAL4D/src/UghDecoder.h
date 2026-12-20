#pragma once

#include <string>
#include <filesystem>
#include <vector>
#include <map>

/// Single Ugh cave level definition including its ASCII tile grid and key-value properties.
struct UghLevel
{
    int id = 0;
    std::vector<std::string> lines;
    std::map<std::string, std::string> properties; // Level-specific metadata (e.g. plr_pos, bs_*, per*)
};

/// Full Ugh minigame configuration decoded from INI.
struct UghConfig
{
    bool isUgh = false;
    int numLevels = 0;
    int startLevel = 0;

    std::string gfxTiles;
    std::string gfxBack;

    // Flags indicating that GFX paths were inferred heuristically rather than declared in INI
    bool isGuessedTiles = false;
    bool isGuessedBack = false;

    std::map<int, UghLevel> levels;
};

/// Parser for Ugh minigame INI configuration files.
class UghDecoder
{
public:
    /// Decodes Ugh level grids, theme GFX references, and per-level properties from the project workspace.
    static UghConfig Decode(
        const std::filesystem::path& romFile,
        const std::filesystem::path& editRoot,
        const std::string& cdrIssue
    );
};

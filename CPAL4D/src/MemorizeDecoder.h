#pragma once

#include <string>
#include <filesystem>
#include <map>

/// Full Memorize minigame configuration decoded from INI.
struct MemorizeConfig
{
    bool isMemorize = false;
    std::string medalsAfter;
    std::string cardGfx;
    std::map<int, int> cardMapping; // Source card ID -> matching target card ID
};

/// Parser for Memorize minigame INI configuration files.
class MemorizeDecoder
{
public:
    /// Decodes Memorize progression settings, card GFX path, and card pair mappings from the project workspace.
    static MemorizeConfig Decode(
        const std::filesystem::path& romFile,
        const std::filesystem::path& editRoot,
        const std::string& cdrIssue
    );
};

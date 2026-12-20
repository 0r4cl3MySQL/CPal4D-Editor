#pragma once
#include <string>
#include <map>
#include <filesystem>

/// Single minigame scoreboard column entry on the Gratulace screen.
struct GratulaceCol {
    int id = -1;
    int gfxFrame = 0;
    int typ = -1;
    std::string area;
};

/// Full Gratulace (congratulation screen) configuration decoded from INI.
struct GratulaceConfig {
    bool isGratulace = false;
    std::map<int, GratulaceCol> cols;
    std::map<std::string, std::string> extraParams;
};

/// Parser for Gratulace INI configuration files.
class GratulaceDecoder {
public:
    /// Decodes Gratulace scoreboard column definitions and parameters from the project workspace.
    static GratulaceConfig Decode(const std::filesystem::path& romPath, const std::filesystem::path& editRoot, const std::string& cdrIssue);
};

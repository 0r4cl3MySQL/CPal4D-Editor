#pragma once
#include <string>
#include <vector>
#include <map>
#include <filesystem>

/// Single jigsaw puzzle screen definition in Puzzle2.
struct Puzzle2ScreenDef {
    std::string id;
    std::string screenPath; // Base asset path without extension (e.g. "puzzle2\19\19")
    int gfxFirst = 0;
    int gfxNum = 0;
    std::string video;
};

/// Full Puzzle2 minigame configuration containing all ordered puzzle screens.
struct Puzzle2Config {
    bool isPuzzle2 = false;
    std::string name;
    std::filesystem::path masterIniPath;

    std::vector<std::string> screenOrder;
    std::map<std::string, Puzzle2ScreenDef> screens;
};

/// Parser for Puzzle2 minigame INI configuration files.
class Puzzle2Decoder {
public:
    /// Decodes Puzzle2 screen definitions, piece ranges, and reward videos from the project workspace.
    static Puzzle2Config Decode(const std::filesystem::path& romFile, const std::filesystem::path& editRoot, const std::string& cdrIssue);
};

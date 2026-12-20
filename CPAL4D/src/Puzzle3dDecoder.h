#pragma once
#include <string>
#include <vector>
#include <map>
#include <filesystem>

/// Single 3x3x3 isometric cube puzzle screen definition in Puzzle3D.
struct Puzzle3dScreenDef {
    std::string id;
    std::string gfxFile;
    std::string video;
    std::vector<int> sequence; // 27-element piece sequence (3x3x3 grid), -1 = empty slot
};

/// Full Puzzle3D minigame configuration containing all ordered cube screens.
struct Puzzle3dConfig {
    bool isPuzzle3d = false;
    std::string name;
    std::filesystem::path masterIniPath;

    std::vector<std::string> screenOrder;
    std::map<std::string, Puzzle3dScreenDef> screens;
};

/// Parser for Puzzle3D minigame INI configuration files.
class Puzzle3dDecoder {
public:
    /// Decodes Puzzle3D screen definitions, GFX paths, and 27-slot piece sequences from the project workspace.
    static Puzzle3dConfig Decode(const std::filesystem::path& romFile, const std::filesystem::path& editRoot, const std::string& cdrIssue);
};

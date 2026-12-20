#pragma once

#include <string>
#include <filesystem>
#include <vector>
#include <map>

/// Rectangular target placement region for a single piece in a 2D Puzzle level.
struct PuzzleBox
{
    int x1 = 0;
    int y1 = 0;
    int x2 = 0;
    int y2 = 0;
};

/// Single Puzzle level definition including source GFX, reward video, and piece target boxes.
struct PuzzleLevel
{
    std::string name;
    std::string picgfx;
    int picframe = 0;
    std::string video;
    std::vector<PuzzleBox> boxes;
};

/// Full Puzzle minigame configuration decoded from INI.
struct PuzzleConfig
{
    bool isPuzzle = false;
    std::filesystem::path masterIniPath;
    std::string sectionName = "puzzle";
    std::vector<PuzzleLevel> levels;
};

/// Parser for 2D Puzzle minigame INI configuration files.
class PuzzleDecoder
{
public:
    /// Decodes Puzzle level definitions, image references, and placement boxes from the project workspace.
    static PuzzleConfig Decode(
        const std::filesystem::path& romFile,
        const std::filesystem::path& editRoot,
        const std::string& cdrIssue
    );
};

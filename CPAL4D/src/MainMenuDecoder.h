#pragma once
#include <string>
#include <vector>
#include <map>
#include <filesystem>

/// Single selectable icon entry in the MainMenu grid.
struct MainMenuIcon {
    int id = -1;
    int gfxFrame = 0;
    int xPos = 0;
    int yPos = 0;
    int textId = -1;
    int type = -1;
    std::string area;
};

/// Full MainMenu configuration decoded from INI.
struct MainMenuConfig {
    bool isMainMenu = false;
    int gridMult = 100; // Dynamic grid spacing multiplier in pixels
    std::map<int, MainMenuIcon> icons;
    std::map<std::string, std::string> extraParams;
};

/// Parser for MainMenu INI configuration files.
class MainMenuDecoder {
public:
    /// Decodes MainMenu icon definitions, grid spacing, and parameters from the project workspace.
    static MainMenuConfig Decode(const std::filesystem::path& romPath, const std::filesystem::path& editRoot, const std::string& cdrIssue);
};

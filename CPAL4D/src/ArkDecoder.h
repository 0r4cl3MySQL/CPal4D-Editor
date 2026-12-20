#pragma once
#include <string>
#include <vector>
#include <map>
#include <filesystem>

/// Falling bonus/power-up definition parsed from an Arkanoid/Ark INI file.
struct ArkBonus {
    int fileNr;
    int frame0;
    int frames;
    int rnd;
    int type;
    int data;
};

/// Brick type definition (sprite sheet, dimensions in grid cells, behavior, and score).
struct ArkBrick {
    int fileNr;
    int frame0;
    int frames;
    int xsz;
    int ysz;
    int type;
    int data;
    int score;
};

/// Single Ark level brick layout.
struct ArkLevel {
    std::map<int, std::vector<int>> lines; // Row Y -> list of brick IDs (-1 for empty cell)
};

/// Full Arkanoid/Ark minigame configuration including physics, GFX sheets, bricks, bonuses, and levels.
struct ArkConfig {
    bool isArk = false;
    int numLevels = 0;
    int startLives = 3;

    // Gameplay speeds and physics parameters
    float ballSpeed = 4.0f;
    float ballSpeedMax = 8.0f;
    float ballSpeedAdd = 0.001f;
    float plMoveSpeed = 10.0f;
    float bonusSpeed = 2.0f;

    int bonusRnd = 250;
    int ballRndAngle = 40;
    int ballRndAngleBig = 20;
    int ptBonus = 100;
    int ptBalls = 200;

    std::vector<std::string> gdhFiles;

    std::map<int, ArkBonus> bonuses;
    std::map<int, ArkBrick> bricks;
    std::map<int, ArkLevel> levels;

    std::map<std::string, std::string> extraParams;
};

/// Parser for Arkanoid/Ark minigame INI configuration files.
class ArkDecoder {
public:
    /// Decodes Ark physics, brick/bonus tables, GFX list, and levels from the project workspace.
    static ArkConfig Decode(const std::string& minigameName, const std::filesystem::path& editRoot);
};

#pragma once
#include <string>
#include <vector>
#include <map>
#include <filesystem>

/// Single rectangular obstacle block placed on a Quixy level.
struct QuixyBlock {
    int x = 0, y = 0, w = 0, h = 0;
    int bound = 0;
};

/// Single Quixy level definition including fill target, enemy speeds/spawns, TXF title ID, and blocks.
struct QuixyLevel {
    int amountFilled = 0;
    int toFill = 0;
    int bonus = 0;
    int back = 0;

    int creat1Start = 0, creat1Max = 0, creat1NewDelay = 0;
    int creat1Speed = 0, creat1SpeedAdd = 0, creat1MaxSpeed = 0;
    int creat1SpdFreq = 0, creat1ResizeDelay = 0;

    int creat2Start = 0, creat2Max = 0, creat2NewDelay = 0, creat2Speed = 0;

    int bonusStart = 0, bonusMax = 0, bonusNewDelay = 0;

    int textId = 0;
    std::vector<QuixyBlock> blocks;
};

/// Full Quixy minigame configuration decoded from INI.
struct QuixyConfig {
    bool isQuixy = false;
    std::string name;

    int numLevels = 0;
    int startLevel = 1;
    int hiScore = 0;
    std::vector<int> medalsAfter;
    std::string customBacksPath;

    std::map<int, QuixyLevel> levels;
    std::map<std::string, std::string> extraParams;
};

/// Parser for Quixy minigame INI configuration files.
class QuixyDecoder {
public:
    /// Decodes Quixy global settings, medal thresholds, and level block layouts from the project workspace.
    static QuixyConfig Decode(const std::filesystem::path& romFile, const std::filesystem::path& editRoot, const std::string& cdrIssue);
};

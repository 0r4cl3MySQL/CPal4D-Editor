#pragma once
#include <string>
#include <vector>
#include <map>
#include <filesystem>

/// Single Astro level parameters controlling meteor waves and UFO spawning/aggression.
struct AstroLevel {
    int bonus = 0;

    int metStartNum = 0;
    int metStartSize = 0;
    int metEndSize = 0;
    int metMaxCrash = 0;

    int ufoMaxNum = 0;
    int ufoProbMin = 0;
    int ufoProb = 0;
    int ufoMinAgress = 0;
    int ufoAgression = 0;
};

/// Full Astro minigame configuration including lives, energy/damage values, scoring, and levels.
struct AstroConfig {
    bool isAstro = false;
    std::string name;

    // Global gameplay settings
    int numLevels = 0;
    int startLevel = 0;
    int numLives = 0;

    // Energy / damage values
    int enMeteor = 0;
    int enUfoFire = 0;
    int enUfo = 0;

    // Scoring values
    int scMeteor = 0;
    int scUfo = 0;
    int scAddLive = 0;
    int scBonus = 0;

    std::vector<int> medalsAfter;
    std::map<int, AstroLevel> levels;
    std::map<std::string, std::string> extraParams;
};

/// Parser for Astro minigame INI configuration files.
class AstroDecoder {
public:
    /// Decodes Astro global parameters, medal thresholds, and wave levels from the project workspace.
    static AstroConfig Decode(const std::filesystem::path& romFile, const std::filesystem::path& editRoot, const std::string& cdrIssue);
};

#pragma once
#include <string>
#include <vector>
#include <filesystem>
#include <map>

/// Single math exercise entry parsed from INI (e.g. ex1=3-2,1).
struct MathExercise {
    int id;
    std::string equation;
    int answer;
};

/// Full Math minigame configuration decoded from INI.
struct MathConfig {
    bool isMath = false;
    std::filesystem::path masterIniPath;
    std::string sectionName;
    std::vector<int> medalsAfter;
    std::vector<MathExercise> exercises;
    std::map<std::string, std::string> extraParams;
};

/// Parser for Math minigame INI configuration files.
class MathDecoder {
public:
    /// Decodes Math exercises, medal thresholds, and parameters from the project workspace.
    static MathConfig Decode(
        const std::filesystem::path& romFile,
        const std::filesystem::path& editRoot,
        const std::string& cdrIssue
    );
};

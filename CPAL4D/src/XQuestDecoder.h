#pragma once
#include <string>
#include <vector>
#include <map>
#include <filesystem>

/// Single game object/enemy definition in XQuest (movement speed, GFX slice, collision, and score).
struct XQuestObjectDef {
    int id = -1;
    float speed = 0.0f;
    int aniSpeed = 0;
    std::vector<int> gfx; // [gdh, gfx_first, gfx_num, gfx_dir_left, gfx_dir_num]
    std::vector<int> collision;
    int score = 0;
    std::map<std::string, std::string> extraParams;
};

/// Single XQuest level definition specifying enemy roster, gem/mine counts, and time limit.
struct XQuestLevelDef {
    int id = -1;
    int numEnemies = 0;
    std::vector<int> enemies;
    int gems = 0;
    int mines = 0;
    int time = 0;
};

/// Full XQuest minigame configuration decoded from INI.
struct XQuestConfig {
    bool isXQuest = false;
    std::string name;

    std::vector<int> medals;
    std::string levelIniPath;

    int startLevel = 0;
    int numLevels = 0;
    int startLives = 0;
    int startSmarts = 0;
    std::vector<std::string> gdhFiles;
    int numObjects = 0;

    std::map<int, XQuestObjectDef> objects;
    std::map<int, XQuestLevelDef> levels;
    std::map<std::string, std::string> generalParams;
};

/// Parser for XQuest minigame INI configuration files.
class XQuestDecoder {
public:
    /// Decodes XQuest global settings, object definitions, and levels from the project workspace.
    static XQuestConfig Decode(const std::filesystem::path& romFile, const std::filesystem::path& editRoot, const std::string& cdrIssue);
};

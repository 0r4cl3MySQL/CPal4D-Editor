#include "XQuestDecoder.h"
#include <fstream>
#include <algorithm>
#include <sstream>

static std::string TrimString(const std::string& str) {
    size_t first = str.find_first_not_of(" \t\r\n\v");
    if (std::string::npos == first) return "";
    size_t last = str.find_last_not_of(" \t\r\n\v");
    return str.substr(first, (last - first + 1));
}

static std::vector<int> ParseIntList(const std::string& line) {
    std::vector<int> res;
    std::stringstream ss(line);
    std::string item;
    while (std::getline(ss, item, ',')) {
        try { res.push_back(std::stoi(TrimString(item))); }
        catch (...) { res.push_back(0); }
    }
    return res;
}

static std::vector<std::string> ParseStrList(const std::string& line) {
    std::vector<std::string> res;
    std::stringstream ss(line);
    std::string item;
    while (std::getline(ss, item, ',')) {
        res.push_back(TrimString(item));
    }
    return res;
}

static std::map<std::string, std::map<std::string, std::string>> ParseIni(const std::filesystem::path& path) {
    std::map<std::string, std::map<std::string, std::string>> iniData;
    std::ifstream file(path);
    if (!file.is_open()) return iniData;

    std::string line, currentSection;
    while (std::getline(file, line)) {
        size_t commentPos = line.find(";"); // xQuest uses ';' for comments
        if (commentPos != std::string::npos) line = line.substr(0, commentPos);
        line = TrimString(line);
        if (line.empty() || line[0] == '/') continue;

        if (line.front() == '[' && line.back() == ']') {
            currentSection = line.substr(1, line.size() - 2);
            std::transform(currentSection.begin(), currentSection.end(), currentSection.begin(), ::tolower);
        }
        else {
            size_t eqPos = line.find('=');
            if (eqPos != std::string::npos) {
                std::string key = TrimString(line.substr(0, eqPos));
                std::string val = TrimString(line.substr(eqPos + 1));
                std::transform(key.begin(), key.end(), key.begin(), ::tolower);
                // Preserve duplicate g_score_gem key as g_score_gem_2
                if (key == "g_score_gem" && iniData[currentSection].count("g_score_gem")) {
                    iniData[currentSection]["g_score_gem_2"] = val;
                }
                else {
                    iniData[currentSection][key] = val;
                }
            }
        }
    }
    return iniData;
}

// Parses xQuest master INI medals and its level INI ([general] object definitions and [0]..[N] level waves).
XQuestConfig XQuestDecoder::Decode(const std::filesystem::path& romFile, const std::filesystem::path& editRoot, const std::string& cdrIssue) {
    XQuestConfig config;
    std::string romName = romFile.stem().string();
    std::transform(romName.begin(), romName.end(), romName.begin(), ::tolower);

    if (romName.find("xquest") != 0) return config;
    config.isXQuest = true;
    config.name = romName;

    // 1. Parse master INI
    std::string expectedName = cdrIssue.empty() ? "cdromek.ini" : "cdromek_" + cdrIssue + ".ini";
    std::filesystem::path masterPaths[] = {
        editRoot / "Edited" / expectedName,
        editRoot / "Edited" / "cdromek.ini",
        editRoot / expectedName,
        editRoot / "Exported-cdromek.res" / expectedName,
        editRoot / "cdromek.ini",
        editRoot / "Exported-cdromek.res" / "cdromek.ini"
    };

    std::string targetLevelIni = "xquest\\xquest.ini";

    for (const auto& p : masterPaths) {
        if (std::filesystem::exists(p)) {
            auto masterData = ParseIni(p);
            if (masterData.count(config.name)) {
                auto& sec = masterData[config.name];
                if (sec.count("medalsafter")) config.medals = ParseIntList(sec["medalsafter"]);
                else if (sec.count("med")) config.medals = ParseIntList(sec["med"]);
                if (sec.count("levelini")) {
                    targetLevelIni = sec["levelini"];
                    std::replace(targetLevelIni.begin(), targetLevelIni.end(), '\\', '/');
                }
                break;
            }
        }
    }
    config.levelIniPath = targetLevelIni;

    // 2. Parse level INI
    std::filesystem::path xqPaths[] = {
        editRoot / "Edited" / targetLevelIni,
        editRoot / targetLevelIni,
        editRoot / "Exported-cdromek.res" / targetLevelIni
    };

    for (const auto& p : xqPaths) {
        if (std::filesystem::exists(p)) {
            auto iniData = ParseIni(p);

            if (iniData.count("general")) {
                const auto& genSec = iniData["general"];

                if (genSec.count("g_startlevel")) config.startLevel = std::stoi(genSec.at("g_startlevel"));
                if (genSec.count("g_numlevels")) config.numLevels = std::stoi(genSec.at("g_numlevels"));
                if (genSec.count("g_startlives")) config.startLives = std::stoi(genSec.at("g_startlives"));
                if (genSec.count("g_startsmarts")) config.startSmarts = std::stoi(genSec.at("g_startsmarts"));
                if (genSec.count("g_numobjects")) config.numObjects = std::stoi(genSec.at("g_numobjects"));
                if (genSec.count("g_gdh_files")) config.gdhFiles = ParseStrList(genSec.at("g_gdh_files"));

                for (const auto& [k, v] : genSec) {
                    if (k.find("g_") == 0 && k.find("_object_") != std::string::npos) {
                        int objId = -1;
                        try { objId = std::stoi(k.substr(2, 2)); }
                        catch (...) { continue; }

                        if (objId >= 0) {
                            std::string prop = k.substr(k.find("_object_") + 8);
                            // Fix original typo in xquest.ini where player shotspeedcoef was keyed as g_08
                            if (objId == 8 && prop == "shotspeedcoef" &&
                                (!config.objects.count(0) || !config.objects[0].extraParams.count("shotspeedcoef"))) {
                                objId = 0;
                            }

                            if (config.objects.find(objId) == config.objects.end()) config.objects[objId].id = objId;
                            XQuestObjectDef& obj = config.objects[objId];

                            if (prop == "speed") obj.speed = std::stof(v);
                            else if (prop == "anispeed") obj.aniSpeed = std::stoi(v);
                            else if (prop == "gfx") obj.gfx = ParseIntList(v);
                            else if (prop == "collision") obj.collision = ParseIntList(v);
                            else if (prop == "score") obj.score = std::stoi(v);
                            else obj.extraParams[prop] = v;
                        }
                    }
                    else if (k.find("_object_") == std::string::npos) {
                        config.generalParams[k] = v;
                    }
                }
            }

            for (int i = 0; i <= config.numLevels; ++i) {
                std::string lvlSec = std::to_string(i);
                if (iniData.count(lvlSec)) {
                    const auto& sec = iniData[lvlSec];
                    XQuestLevelDef lvl;
                    lvl.id = i;
                    if (sec.count("l_num_enemies")) lvl.numEnemies = std::stoi(sec.at("l_num_enemies"));
                    if (sec.count("l_enemies")) lvl.enemies = ParseIntList(sec.at("l_enemies"));
                    if (sec.count("l_gems")) lvl.gems = std::stoi(sec.at("l_gems"));
                    if (sec.count("l_mines")) lvl.mines = std::stoi(sec.at("l_mines"));
                    if (sec.count("l_time")) lvl.time = std::stoi(sec.at("l_time"));
                    config.levels[i] = lvl;
                }
            }
            break;
        }
    }

    return config;
}
#include "ArkDecoder.h"
#include <fstream>
#include <sstream>
#include <algorithm>

static std::vector<std::string> SplitArkString(const std::string& s, char delim) {
    std::vector<std::string> res;
    std::stringstream ss(s);
    std::string item;
    while (std::getline(ss, item, delim)) {
        res.push_back(item);
    }
    return res;
}

// Resolves the Ark variant INI path via cdromek.ini and decodes physics, GFX sheets,
// brick/bonus definitions, and numbered brick-grid levels.
ArkConfig ArkDecoder::Decode(const std::string& minigameName, const std::filesystem::path& editRoot) {
    ArkConfig cfg;

    std::filesystem::path cdromekPath = editRoot / "Exported-cdromek.res" / "cdromek.ini";
    std::string levelIniRel = "ark/" + minigameName + ".ini";

    // Look up an explicit levelini override in cdromek.ini matching the variant or section name
    if (std::filesystem::exists(cdromekPath)) {
        std::ifstream cdr(cdromekPath);
        std::string line, currentSection;
        while (std::getline(cdr, line)) {
            size_t first = line.find_first_not_of(" \t\r\n");
            if (first == std::string::npos || line[first] == ';') continue;
            line = line.substr(first);

            if (line.front() == '[' && line.back() == ']') {
                currentSection = line.substr(1, line.size() - 2);
                std::transform(currentSection.begin(), currentSection.end(), currentSection.begin(), ::tolower);
            }
            else {
                size_t eq = line.find('=');
                if (eq != std::string::npos) {
                    std::string key = line.substr(0, eq);
                    std::transform(key.begin(), key.end(), key.begin(), ::tolower);

                    if (key == "levelini") {
                        std::string val = line.substr(eq + 1);
                        val.erase(val.find_last_not_of(" \t\r\n") + 1);

                        std::string stem = std::filesystem::path(val).stem().string();
                        std::transform(stem.begin(), stem.end(), stem.begin(), ::tolower);

                        std::string mgLower = minigameName;
                        std::transform(mgLower.begin(), mgLower.end(), mgLower.begin(), ::tolower);

                        if (stem == mgLower || currentSection == mgLower) {
                            levelIniRel = val;
                        }
                    }
                }
            }
        }
    }

    std::filesystem::path iniPath = editRoot / "Edited" / levelIniRel;
    if (!std::filesystem::exists(iniPath)) iniPath = editRoot / "Exported-cdromek.res" / levelIniRel;
    if (!std::filesystem::exists(iniPath)) iniPath = editRoot / levelIniRel;
    if (!std::filesystem::exists(iniPath)) return cfg;

    cfg.isArk = true;
    std::ifstream file(iniPath);
    std::string line, currentSection;

    while (std::getline(file, line)) {
        size_t first = line.find_first_not_of(" \t\r\n");
        if (first == std::string::npos || line[first] == ';') continue;
        line = line.substr(first, line.find_last_not_of(" \t\r\n") - first + 1);

        size_t commentPos = line.find(';');
        if (commentPos != std::string::npos) {
            line = line.substr(0, commentPos);
            line = line.substr(0, line.find_last_not_of(" \t") + 1);
        }

        if (line.front() == '[' && line.back() == ']') {
            currentSection = line.substr(1, line.size() - 2);
            std::transform(currentSection.begin(), currentSection.end(), currentSection.begin(), ::tolower);
        }
        else {
            size_t eq = line.find('=');
            if (eq == std::string::npos) continue;
            std::string key = line.substr(0, eq);
            std::string val = line.substr(eq + 1);
            std::string keyLower = key;
            std::transform(keyLower.begin(), keyLower.end(), keyLower.begin(), ::tolower);

            if (currentSection == "general") {
                if (keyLower == "numlevels") cfg.numLevels = std::stoi(val);
                else if (keyLower == "startlives") cfg.startLives = std::stoi(val);
                else if (keyLower == "ballspeed") cfg.ballSpeed = std::stof(val);
                else if (keyLower == "ballspeedmax") cfg.ballSpeedMax = std::stof(val);
                else if (keyLower == "ballspeedadd") cfg.ballSpeedAdd = std::stof(val);
                else if (keyLower == "plmovespeed") cfg.plMoveSpeed = std::stof(val);
                else if (keyLower == "bonusspeed") cfg.bonusSpeed = std::stof(val);
                else if (keyLower == "bonus_rnd") cfg.bonusRnd = std::stoi(val);
                else if (keyLower == "ballrndangle") cfg.ballRndAngle = std::stoi(val);
                else if (keyLower == "ballrndangle_big") cfg.ballRndAngleBig = std::stoi(val);
                else if (keyLower == "pt_bonus") cfg.ptBonus = std::stoi(val);
                else if (keyLower == "pt_balls") cfg.ptBalls = std::stoi(val);
                else if (keyLower == "gdh_files") {
                    cfg.gdhFiles = SplitArkString(val, ',');
                }
                else if (keyLower.find("bonus") == 0) {
                    int bId = std::stoi(keyLower.substr(5));
                    auto parts = SplitArkString(val, ',');
                    if (parts.size() >= 6) {
                        cfg.bonuses[bId] = { std::stoi(parts[0]), std::stoi(parts[1]), std::stoi(parts[2]), std::stoi(parts[3]), std::stoi(parts[4]), std::stoi(parts[5]) };
                    }
                }
                else if (keyLower.find("brick") == 0) {
                    int brId = std::stoi(keyLower.substr(5));
                    auto parts = SplitArkString(val, ',');
                    if (parts.size() >= 8) {
                        cfg.bricks[brId] = { std::stoi(parts[0]), std::stoi(parts[1]), std::stoi(parts[2]), std::stoi(parts[3]), std::stoi(parts[4]), std::stoi(parts[5]), std::stoi(parts[6]), std::stoi(parts[7]) };
                    }
                }
                else {
                    cfg.extraParams[key] = val;
                }
            }
            else {
                // Numbered level section [0], [1], ...
                int levelId = -1;
                try { levelId = std::stoi(currentSection); }
                catch (...) { continue; }

                if (keyLower.find("line") == 0) {
                    int lineY = std::stoi(keyLower.substr(4));
                    auto parts = SplitArkString(val, ',');
                    std::vector<int> row;
                    for (const auto& p : parts) {
                        try { row.push_back(std::stoi(p)); }
                        catch (...) { row.push_back(-1); }
                    }
                    cfg.levels[levelId].lines[lineY] = row;
                }
            }
        }
    }
    return cfg;
}

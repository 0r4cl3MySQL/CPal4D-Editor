#include "QuixyDecoder.h"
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

static std::map<std::string, std::map<std::string, std::string>> ParseIni(const std::filesystem::path& path) {
    std::map<std::string, std::map<std::string, std::string>> iniData;
    std::ifstream file(path);
    if (!file.is_open()) return iniData;

    std::string line, currentSection;
    while (std::getline(file, line)) {
        size_t commentPos = line.find("//");
        if (commentPos != std::string::npos) line = line.substr(0, commentPos);
        line = TrimString(line);
        if (line.empty() || line[0] == ';') continue;

        if (line.front() == '[' && line.back() == ']') {
            currentSection = line.substr(1, line.size() - 2);
            std::transform(currentSection.begin(), currentSection.end(), currentSection.begin(), ::tolower);
        }
        else {
            size_t eqPos = line.find('=');
            if (eqPos != std::string::npos) {
                std::string key = TrimString(line.substr(0, eqPos));
                std::string val = TrimString(line.substr(eqPos + 1));
                if (!val.empty() && val.front() == '"') val.erase(0, 1);
                if (!val.empty() && val.back() == '"') val.pop_back();
                std::transform(key.begin(), key.end(), key.begin(), ::tolower);
                iniData[currentSection][key] = val;
            }
        }
    }
    return iniData;
}

// Parses Quixy (Kaňky) master INI medals/hiscore and its level INI (blocks, enemies, bonuses, fill targets).
QuixyConfig QuixyDecoder::Decode(const std::filesystem::path& romFile, const std::filesystem::path& editRoot, const std::string& cdrIssue) {
    QuixyConfig config;
    std::string romName = romFile.stem().string();
    std::transform(romName.begin(), romName.end(), romName.begin(), ::tolower);

    if (romName != "quixy") return config;

    config.isQuixy = true;
    config.name = romName;

    // 1. Parse master INI for medals and high-score
    std::string expectedName = cdrIssue.empty() ? "cdromek.ini" : "cdromek_" + cdrIssue + ".ini";
    std::filesystem::path masterPaths[] = {
        editRoot / "Edited" / expectedName,
        editRoot / "Edited" / "cdromek.ini",
        editRoot / expectedName,
        editRoot / "Exported-cdromek.res" / expectedName,
        editRoot / "cdromek.ini",
        editRoot / "Exported-cdromek.res" / "cdromek.ini"
    };

    for (const auto& p : masterPaths) {
        if (std::filesystem::exists(p)) {
            auto masterData = ParseIni(p);
            std::string targetSection;

            for (const auto& pair : masterData) {
                if (pair.first.find("quixy") == 0) {
                    targetSection = pair.first;
                    break;
                }
            }

            if (!targetSection.empty()) {
                if (masterData[targetSection].count("medalsafter")) config.medalsAfter = ParseIntList(masterData[targetSection]["medalsafter"]);
                if (masterData[targetSection].count("hiscore")) config.hiScore = std::stoi(masterData[targetSection]["hiscore"]);
                break;
            }
        }
    }

    // 2. Locate quixy*.ini (Edited/ takes priority)
    std::filesystem::path specificIniPath;
    std::vector<std::filesystem::path> searchDirs = {
        editRoot / "Edited" / "quixy",
        editRoot / "quixy",
        editRoot / "Exported-cdromek.res" / "quixy",
        romFile.parent_path()
    };

    for (const auto& dir : searchDirs) {
        if (std::filesystem::exists(dir) && std::filesystem::is_directory(dir)) {
            for (const auto& entry : std::filesystem::directory_iterator(dir)) {
                if (entry.is_regular_file()) {
                    std::string fname = entry.path().filename().string();
                    std::transform(fname.begin(), fname.end(), fname.begin(), ::tolower);
                    if (fname.find("quixy") == 0 && entry.path().extension() == ".ini") {
                        specificIniPath = entry.path();
                        break;
                    }
                }
            }
        }
        if (!specificIniPath.empty()) break;
    }

    if (specificIniPath.empty()) return config;

    auto qData = ParseIni(specificIniPath);
    if (qData.empty()) return config;

    // 3. Parse [general]
    if (qData.count("general")) {
        auto& g = qData["general"];
        if (g.count("numlevels")) config.numLevels = std::stoi(g["numlevels"]);
        if (g.count("startlevel")) config.startLevel = std::stoi(g["startlevel"]);
        if (g.count("backs")) config.customBacksPath = g["backs"];
    }

    // 4. Parse numeric level sections
    int maxSearch = std::max(config.startLevel + config.numLevels + 2, 20);
    for (int i = 0; i <= maxSearch; ++i) {
        std::string sec = std::to_string(i);
        if (qData.count(sec)) {
            auto& s = qData[sec];
            QuixyLevel lvl;

            auto getInt = [&](const std::string& k, int def = 0) { return s.count(k) ? std::stoi(s[k]) : def; };

            lvl.amountFilled = getInt("amountfilled", 0);
            lvl.toFill = getInt("tofill", 0);
            lvl.bonus = getInt("bonus", 0);
            lvl.back = getInt("back", 0);

            lvl.creat1Start = getInt("creat1start", 0);
            lvl.creat1Max = getInt("creat1max", 0);
            lvl.creat1NewDelay = getInt("creat1newdelay", 0);
            lvl.creat1Speed = getInt("creat1speed", 0);
            lvl.creat1SpeedAdd = getInt("creat1speedadd", 0);
            lvl.creat1MaxSpeed = getInt("creat1maxspeed", 0);
            lvl.creat1SpdFreq = getInt("creat1spdfreq", 0);
            lvl.creat1ResizeDelay = getInt("creat1resizedelay", 0);

            lvl.creat2Start = getInt("creat2start", 0);
            lvl.creat2Max = getInt("creat2max", 0);
            lvl.creat2NewDelay = getInt("creat2newdelay", 0);
            lvl.creat2Speed = getInt("creat2speed", 0);

            lvl.bonusStart = getInt("bonusstart", 0);
            lvl.bonusMax = getInt("bonusmax", 0);
            lvl.bonusNewDelay = getInt("bonusnewdelay", 0);

            lvl.textId = getInt("textid", -1);

            int numBlocks = getInt("numofblocks", 0);
            for (int b = 0; b < numBlocks; ++b) {
                QuixyBlock block;
                std::string boxKey = "block" + std::to_string(b) + "box";
                std::string boundKey = "block" + std::to_string(b) + "bound";

                if (s.count(boxKey)) {
                    std::vector<int> coords = ParseIntList(s[boxKey]);
                    if (coords.size() >= 4) {
                        block.x = coords[0];
                        block.y = coords[1];
                        block.w = coords[2] - coords[0];
                        block.h = coords[3] - coords[1];
                    }
                }
                block.bound = getInt(boundKey, 0);
                lvl.blocks.push_back(block);
            }

            config.levels[i] = lvl;
        }
    }

    return config;
}
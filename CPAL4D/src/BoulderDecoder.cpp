#include "BoulderDecoder.h"
#include <fstream>
#include <algorithm>
#include <sstream>
#include <iomanip>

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
        catch (...) { res.push_back(-1); }
    }
    return res;
}

static std::map<std::string, std::map<std::string, std::string>> ParseIni(const std::filesystem::path& path) {
    std::map<std::string, std::map<std::string, std::string>> iniData;
    std::ifstream file(path);
    if (!file.is_open()) return iniData;

    std::string line, currentSection;
    while (std::getline(file, line)) {
        size_t commentPos = line.find(";");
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
                iniData[currentSection][key] = val;
            }
        }
    }
    return iniData;
}

// Resolves the Boulder level INI from the master cdromek.ini and decodes all 32x24 cave levels.
BoulderConfig BoulderDecoder::Decode(const std::filesystem::path& romFile, const std::filesystem::path& editRoot, const std::string& cdrIssue) {
    BoulderConfig config;
    std::string romName = romFile.stem().string();
    std::transform(romName.begin(), romName.end(), romName.begin(), ::tolower);

    if (romName.find("boulder") != 0) return config;
    config.isBoulder = true;
    config.name = romName;

    // 1. Resolve levelini and edit flags from the master INI
    std::string expectedName = cdrIssue.empty() ? "cdromek.ini" : "cdromek_" + cdrIssue + ".ini";
    std::filesystem::path masterPaths[] = {
        editRoot / expectedName,
        editRoot / "Exported-cdromek.res" / expectedName,
        editRoot / "cdromek.ini",
        editRoot / "Exported-cdromek.res" / "cdromek.ini"
    };

    std::string targetLevelIni = "boulder\\boulder.ini";

    for (const auto& p : masterPaths) {
        if (std::filesystem::exists(p)) {
            auto masterData = ParseIni(p);

            if (masterData.count(config.name)) {
                auto& sec = masterData[config.name];
                if (sec.count("levelini")) {
                    targetLevelIni = sec["levelini"];
                    std::replace(targetLevelIni.begin(), targetLevelIni.end(), '\\', '/');
                }
                if (sec.count("edit")) config.isEditMode = (std::stoi(sec["edit"]) != 0);

                for (const auto& [k, v] : sec) {
                    if (k != "levelini" && k != "edit") config.extraParams[k] = v;
                }
                break;
            }
        }
    }
    config.levelIniPath = targetLevelIni;

    // 2. Parse [general] and numbered level sections [1]..[numLevels]
    std::filesystem::path bPaths[] = {
        editRoot / "Edited" / targetLevelIni,
        editRoot / targetLevelIni,
        editRoot / "Exported-cdromek.res" / targetLevelIni
    };

    for (const auto& p : bPaths) {
        if (std::filesystem::exists(p)) {
            auto iniData = ParseIni(p);

            if (iniData.count("general")) {
                const auto& genSec = iniData["general"];
                if (genSec.count("numlevels")) config.numLevels = std::stoi(genSec.at("numlevels"));
                if (genSec.count("startlevel")) config.startLevel = std::stoi(genSec.at("startlevel"));
            }

            for (int i = 1; i <= config.numLevels; ++i) {
                std::string lvlSec = std::to_string(i);
                if (iniData.count(lvlSec)) {
                    const auto& sec = iniData[lvlSec];
                    BoulderLevelDef lvl;
                    lvl.id = i;

                    // Background theme cycles every 5 levels
                    lvl.customBackGfx = (i - 1) / 5;
                    if (lvl.customBackGfx < 0) lvl.customBackGfx = 0;

                    if (sec.count("numdiamonds")) lvl.numDiamonds = std::stoi(sec.at("numdiamonds"));
                    if (sec.count("time")) lvl.time = std::stoi(sec.at("time"));
                    if (sec.count("hero")) lvl.heroPos = ParseIntList(sec.at("hero"));

                    for (int lineIdx = 0; lineIdx < 24; ++lineIdx) {
                        std::stringstream ss;
                        ss << "line" << std::setw(2) << std::setfill('0') << lineIdx;
                        std::string lineKey = ss.str();

                        if (sec.count(lineKey)) {
                            lvl.lines[lineIdx] = ParseIntList(sec.at(lineKey));
                        }
                    }
                    config.levels[i] = lvl;
                }
            }
            break;
        }
    }
    return config;
}

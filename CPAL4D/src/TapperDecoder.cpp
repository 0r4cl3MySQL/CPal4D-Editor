#include "TapperDecoder.h"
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
        size_t commentPos = line.find(";");
        if (commentPos == std::string::npos) commentPos = line.find("//");
        if (commentPos != std::string::npos) line = line.substr(0, commentPos);
        line = TrimString(line);
        if (line.empty()) continue;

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

// Parses Tapper (Hladovci) master INI medals and its level INI ([general], [npc_N], and [1]..[N] table/spawn rules).
TapperConfig TapperDecoder::Decode(const std::filesystem::path& romFile, const std::filesystem::path& editRoot, const std::string& cdrIssue) {
    TapperConfig config;
    std::string romName = romFile.stem().string();
    std::transform(romName.begin(), romName.end(), romName.begin(), ::tolower);

    if (romName.find("tapper") != 0) return config;
    config.isTapper = true;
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

    std::string targetLevelIni = "tapper\\tapper.ini";

    for (const auto& p : masterPaths) {
        if (std::filesystem::exists(p)) {
            auto masterData = ParseIni(p);

            if (masterData.count(config.name)) {
                auto& sec = masterData[config.name];
                if (sec.count("levelini")) {
                    targetLevelIni = sec["levelini"];
                    std::replace(targetLevelIni.begin(), targetLevelIni.end(), '\\', '/');
                }
                if (sec.count("medalsafter")) config.medals = ParseIntList(sec["medalsafter"]);
                else if (sec.count("med")) config.medals = ParseIntList(sec["med"]);
                break;
            }
        }
    }
    config.levelIniPath = targetLevelIni;

    // 2. Parse level INI
    std::filesystem::path tPaths[] = {
        editRoot / "Edited" / targetLevelIni,
        editRoot / targetLevelIni,
        editRoot / "Exported-cdromek.res" / targetLevelIni
    };

    for (const auto& p : tPaths) {
        if (std::filesystem::exists(p)) {
            auto iniData = ParseIni(p);

            if (iniData.count("general")) {
                const auto& genSec = iniData["general"];
                if (genSec.count("numlevels")) config.numLevels = std::stoi(genSec.at("numlevels"));
                if (genSec.count("startlevel")) config.startLevel = std::stoi(genSec.at("startlevel"));
                if (genSec.count("numnpcs")) config.numNpcs = std::stoi(genSec.at("numnpcs"));
            }

            for (int i = 1; i <= config.numNpcs; ++i) {
                std::string npcSecName = "npc_" + std::to_string(i);
                if (iniData.count(npcSecName)) {
                    const auto& sec = iniData[npcSecName];
                    TapperNpcDef npc;
                    npc.id = i;
                    if (sec.count("npc_gfx")) {
                        npc.gfxFile = sec.at("npc_gfx");
                        std::replace(npc.gfxFile.begin(), npc.gfxFile.end(), '\\', '/');
                    }
                    if (sec.count("npc_tint")) npc.tint = ParseIntList(sec.at("npc_tint"));
                    if (sec.count("npc_speed")) npc.speed = std::stoi(sec.at("npc_speed"));
                    config.npcs[i] = npc;
                }
            }

            for (int i = 1; i <= config.numLevels; ++i) {
                std::string lvlSec = std::to_string(i);
                if (iniData.count(lvlSec)) {
                    const auto& sec = iniData[lvlSec];
                    TapperLevelDef lvl;
                    lvl.id = i;

                    if (sec.count("tl_back")) {
                        lvl.backGfx = sec.at("tl_back");
                        std::replace(lvl.backGfx.begin(), lvl.backGfx.end(), '\\', '/');
                    }
                    if (sec.count("tl_tables")) lvl.tables = ParseIntList(sec.at("tl_tables"));
                    if (sec.count("tl_npcs_types_num")) lvl.npcsTypesNum = std::stoi(sec.at("tl_npcs_types_num"));
                    if (sec.count("tl_npcs_types")) lvl.npcsTypes = ParseIntList(sec.at("tl_npcs_types"));
                    if (sec.count("tl_npcs_max")) lvl.npcsMax = ParseIntList(sec.at("tl_npcs_max"));
                    if (sec.count("tl_npcs_wait")) lvl.npcsWait = ParseIntList(sec.at("tl_npcs_wait"));
                    if (sec.count("tl_npcs_wait_rnd")) lvl.npcsWaitRnd = ParseIntList(sec.at("tl_npcs_wait_rnd"));

                    config.levels[i] = lvl;
                }
            }
            break;
        }
    }
    return config;
}
#include "BomberDecoder.h"
#include "MinigameUtils.h"
#include <fstream>
#include <sstream>
#include <algorithm>

static std::string TrimStr(const std::string& s) {
    size_t start = s.find_first_not_of(" \t\r\n\v");
    if (start == std::string::npos) return "";
    size_t end = s.find_last_not_of(" \t\r\n\v");
    return s.substr(start, end - start + 1);
}

static std::map<std::string, std::map<std::string, std::string>> ParseBomberIni(const std::filesystem::path& path) {
    std::map<std::string, std::map<std::string, std::string>> data;
    std::ifstream file(path);
    if (!file.is_open()) return data;
    std::string line, currentSection;
    while (std::getline(file, line)) {
        line = TrimStr(line);
        if (line.empty() || line[0] == ';' || line[0] == '#') continue;
        if (line.front() == '[' && line.back() == ']') {
            currentSection = line.substr(1, line.size() - 2);
            std::transform(currentSection.begin(), currentSection.end(), currentSection.begin(), ::tolower);
        }
        else {
            size_t eqPos = line.find('=');
            if (eqPos != std::string::npos) {
                std::string key = TrimStr(line.substr(0, eqPos));
                std::string val = line.substr(eqPos + 1);

                size_t commentPos = val.find_first_of(";#");
                if (commentPos != std::string::npos) {
                    val = val.substr(0, commentPos);
                }
                val = TrimStr(val);

                std::transform(key.begin(), key.end(), key.begin(), ::tolower);
                data[currentSection][key] = val;
            }
        }
    }
    return data;
}

// Decodes a Bomber INI file (preferring Edited/ overrides), extracting GFX paths,
// ontop lookup tables, creature speeds, and all numbered level sections.
BomberConfig BomberDecoder::Decode(const std::string& minigameName, const std::filesystem::path& editRoot) {
    BomberConfig config;
    std::string iniName = minigameName + ".ini";

    std::filesystem::path targetIni = ResolveRomAssetPath("blud/" + iniName, editRoot);
    if (!std::filesystem::exists(targetIni)) {
        targetIni = ResolveRomAssetPath(iniName, editRoot);
    }

    if (targetIni.empty() || !std::filesystem::exists(targetIni)) return config;

    auto data = ParseBomberIni(targetIni);
    if (data.empty() || !data.count("general")) return config;

    config.isBomber = true;
    auto& gen = data["general"];

    for (const auto& pair : gen) {
        std::string k = pair.first;
        if (k != "gfxontops" && k != "gfxontop0" && k != "ontoploop" && k != "ontopwalk" && k != "ontopfx") {
            config.extraParams[k] = pair.second;
        }
    }

    if (gen.count("numlevels")) config.numLevels = std::stoi(gen["numlevels"]);
    if (gen.count("startlevel")) config.startLevel = std::stoi(gen["startlevel"]);

    if (gen.count("maingfx")) config.mainGfx = gen["maingfx"];
    if (gen.count("ontopgfx")) config.ontopGfx = gen["ontopgfx"];
    if (gen.count("firegfx")) config.fireGfx = gen["firegfx"];
    if (gen.count("keygfx")) config.keyGfx = gen["keygfx"];

    try {
        if (gen.count("wallxsz")) config.wallXSz = std::stoi(gen["wallxsz"]);
        if (gen.count("wallysz")) config.wallYSz = std::stoi(gen["wallysz"]);
        if (gen.count("plrcrtype")) config.plrCrType = std::stoi(gen["plrcrtype"]);
        if (gen.count("gfxexit0")) config.gfxExit0 = std::stoi(gen["gfxexit0"]);
    }
    catch (...) {}

    auto parseArray = [](const std::string& str, std::vector<int>& outArr) {
        std::stringstream ss(str); std::string item;
        while (std::getline(ss, item, ',')) {
            try { outArr.push_back(std::stoi(TrimStr(item))); }
            catch (...) { outArr.push_back(0); }
        }
        };

    if (gen.count("gfxontop0")) parseArray(gen["gfxontop0"], config.ontopMap);
    if (gen.count("ontopfx")) parseArray(gen["ontopfx"], config.ontopFx);
    if (gen.count("ontopwalk")) parseArray(gen["ontopwalk"], config.ontopWalk);

    for (const auto& pair : gen) {
        if (pair.first.find("creat") == 0 && pair.first.find("_speed") != std::string::npos) {
            try {
                std::string numStr = pair.first.substr(5);
                numStr = numStr.substr(0, numStr.find("_"));
                config.creatSpeeds[std::stoi(numStr)] = std::stoi(pair.second);
            }
            catch (...) {}
        }
    }

    for (const auto& pair : data) {
        if (pair.first == "general" || pair.first.find("bomber") != std::string::npos) continue;

        int levelId = -1;
        try { levelId = std::stoi(pair.first); }
        catch (...) { continue; }

        BomberLevel lvl;
        lvl.id = levelId;
        auto& secData = pair.second;

        if (secData.count("time")) lvl.time = std::stoi(secData.at("time"));
        if (secData.count("numcreats")) lvl.numcreats = std::stoi(secData.at("numcreats"));
        if (secData.count("numkeys")) lvl.numkeys = std::stoi(secData.at("numkeys"));
        if (secData.count("plr_dir")) lvl.plrDir = std::stoi(secData.at("plr_dir"));

        if (secData.count("plr_pos")) {
            std::stringstream ss(secData.at("plr_pos"));
            std::string xs, ys;
            if (std::getline(ss, xs, ',') && std::getline(ss, ys)) {
                try { lvl.plrX = std::stoi(TrimStr(xs)); lvl.plrY = std::stoi(TrimStr(ys)); }
                catch (...) {}
            }
        }

        for (const auto& propPair : secData) {
            std::string key = propPair.first;
            std::string val = propPair.second;

            try {
                if (key.find("line") == 0) lvl.lines[std::stoi(key.substr(4))] = val;
                else if (key.find("ontop") == 0) lvl.ontop[std::stoi(key.substr(5))] = val;
            }
            catch (...) {}
        }

        for (int c = 0; c < lvl.numcreats; ++c) {
            char crPrefix[32]; sprintf(crPrefix, "cr%02d_", c);
            std::string typeKey = std::string(crPrefix) + "type";
            std::string posKey = std::string(crPrefix) + "pos";
            if (secData.count(typeKey) && secData.count(posKey)) {
                BomberCreature creat;
                creat.type = std::stoi(secData.at(typeKey));
                std::stringstream ss(secData.at(posKey));
                std::string xs, ys;
                if (std::getline(ss, xs, ',') && std::getline(ss, ys)) {
                    creat.x = std::stoi(TrimStr(xs)); creat.y = std::stoi(TrimStr(ys));
                    lvl.creatures.push_back(creat);
                }
            }
        }

        for (int k = 0; k < lvl.numkeys; ++k) {
            char keyPrefix[32]; sprintf(keyPrefix, "key%02d_", k);
            std::string typeKey = std::string(keyPrefix) + "type";
            std::string posKey = std::string(keyPrefix) + "pos";

            if (secData.count(typeKey) && secData.count(posKey)) {
                BomberKey bkey;
                bkey.type = std::stoi(secData.at(typeKey));
                std::stringstream ss(secData.at(posKey));
                std::string xs, ys;
                if (std::getline(ss, xs, ',') && std::getline(ss, ys)) {
                    bkey.x = std::stoi(TrimStr(xs));
                    bkey.y = std::stoi(TrimStr(ys));
                    lvl.keys.push_back(bkey);
                }
            }
        }

        config.levels[levelId] = lvl;
    }
    return config;
}

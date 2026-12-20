#include "PacmanDecoder.h"
#include "MinigameUtils.h"
#include <fstream>
#include <algorithm>
#include <sstream>

static std::string TrimStr(const std::string& str) {
    size_t first = str.find_first_not_of(" \t\r\n\v");
    if (std::string::npos == first) return "";
    size_t last = str.find_last_not_of(" \t\r\n\v");
    return str.substr(first, (last - first + 1));
}

static std::map<std::string, std::map<std::string, std::string>> ParsePacIni(const std::filesystem::path& path) {
    std::map<std::string, std::map<std::string, std::string>> iniData;
    std::ifstream file(path);
    if (!file.is_open()) return iniData;

    std::string line, currentSection;
    while (std::getline(file, line)) {
        size_t commentPos = line.find("//");
        if (commentPos != std::string::npos) line = line.substr(0, commentPos);
        commentPos = line.find(';');
        if (commentPos != std::string::npos) line = line.substr(0, commentPos);

        line = TrimStr(line);
        if (line.empty()) continue;

        if (line.front() == '[' && line.back() == ']') {
            currentSection = line.substr(1, line.size() - 2);
            std::transform(currentSection.begin(), currentSection.end(), currentSection.begin(), ::tolower);
        }
        else {
            size_t eqPos = line.find('=');
            if (eqPos != std::string::npos) {
                std::string key = TrimStr(line.substr(0, eqPos));
                std::string val = TrimStr(line.substr(eqPos + 1));
                std::transform(key.begin(), key.end(), key.begin(), ::tolower);
                iniData[currentSection][key] = val;
            }
        }
    }
    return iniData;
}

// Decodes a Pacman / Houbař (MiniGameAssembly0) INI, including [general] GFX/sound tables, levels, creatures, and teleports.
PacmanConfig PacmanDecoder::Decode(const std::string& minigameName, const std::filesystem::path& editRoot) {
    PacmanConfig config;
    std::string iniName = minigameName + ".ini";
    std::transform(iniName.begin(), iniName.end(), iniName.begin(), ::tolower);

    std::filesystem::path targetIni = ResolveRomAssetPath("blud/" + iniName, editRoot);
    if (targetIni.empty() || !std::filesystem::exists(targetIni)) {
        targetIni = ResolveRomAssetPath(iniName, editRoot);
    }
    if (targetIni.empty() || !std::filesystem::exists(targetIni)) {
        std::filesystem::path searchDir = editRoot / "Exported-cdromek.res";
        if (std::filesystem::exists(searchDir)) {
            for (const auto& entry : std::filesystem::recursive_directory_iterator(searchDir)) {
                if (entry.is_regular_file()) {
                    std::string entryName = entry.path().filename().string();
                    std::transform(entryName.begin(), entryName.end(), entryName.begin(), ::tolower);
                    if (entryName == iniName) { targetIni = entry.path(); break; }
                }
            }
        }
    }
    if (targetIni.empty() || !std::filesystem::exists(targetIni)) return config;

    auto data = ParsePacIni(targetIni);
    if (data.empty() || !data.count("general")) return config;

    config.isCustomBlud = true;
    auto& gen = data["general"];

    if (gen.count("numlevels")) config.numLevels = std::stoi(gen["numlevels"]);
    if (gen.count("startlevel")) config.startLevel = std::stoi(gen["startlevel"]);
    if (gen.count("fallenable")) config.fallEnable = std::stoi(gen["fallenable"]);
    if (gen.count("cursorenable")) config.cursorEnable = std::stoi(gen["cursorenable"]);
    if (gen.count("music")) config.music = gen["music"];
    if (gen.count("creatchgtime")) config.creatChgTime = std::stoi(gen["creatchgtime"]);
    if (gen.count("creataddtime")) config.creatAddTime = std::stoi(gen["creataddtime"]);

    if (gen.count("maingfx")) config.mainGfx = gen["maingfx"];
    if (gen.count("ontopgfx")) config.ontopGfx = gen["ontopgfx"];
    if (gen.count("backgfx")) config.backGfx = gen["backgfx"];
    if (gen.count("beamgfx")) config.beamGfx = gen["beamgfx"];
    if (gen.count("keygfx")) config.keyGfx = gen["keygfx"];

    try {
        if (gen.count("gfxin0")) config.gfxIn0 = std::stoi(gen["gfxin0"]);
        if (gen.count("gfxins")) config.gfxIns = std::stoi(gen["gfxins"]);
        if (gen.count("gfxwall0")) config.gfxWall0 = std::stoi(gen["gfxwall0"]);
        if (gen.count("gfxwalls")) config.gfxWalls = std::stoi(gen["gfxwalls"]);
        if (gen.count("gfxfloat0")) config.gfxFloat0 = std::stoi(gen["gfxfloat0"]);
        if (gen.count("gfxfloats")) config.gfxFloats = std::stoi(gen["gfxfloats"]);
        if (gen.count("gfxexit0")) config.gfxExit0 = std::stoi(gen["gfxexit0"]);
        if (gen.count("gfxexits")) config.gfxExits = std::stoi(gen["gfxexits"]);
        if (gen.count("gfxkey0")) config.gfxKey0 = std::stoi(gen["gfxkey0"]);
        if (gen.count("gfxkeys")) config.gfxKeys = std::stoi(gen["gfxkeys"]);
        if (gen.count("gfxlock0")) config.gfxLock0 = std::stoi(gen["gfxlock0"]);
        if (gen.count("gfxlocks")) config.gfxLocks = std::stoi(gen["gfxlocks"]);
        if (gen.count("wallxsz")) config.wallXSz = std::stoi(gen["wallxsz"]);
        if (gen.count("wallysz")) config.wallYSz = std::stoi(gen["wallysz"]);
        if (gen.count("plrcrtype")) config.plrcrType = std::stoi(gen["plrcrtype"]);
        if (gen.count("plr_alwaysmoving")) config.plrAlwaysMoving = std::stoi(gen["plr_alwaysmoving"]);
    }
    catch (...) {}

    auto parseArray = [](const std::string& str, std::vector<int>& outArr) {
        std::stringstream ss(str);
        std::string item;
        while (std::getline(ss, item, ',')) {
            try { outArr.push_back(std::stoi(TrimStr(item))); }
            catch (...) { outArr.push_back(0); }
        }
        };

    if (gen.count("gfxontop0")) parseArray(gen["gfxontop0"], config.ontopMap);
    if (gen.count("ontoploop")) parseArray(gen["ontoploop"], config.ontopLoop);
    if (gen.count("ontopwalk")) parseArray(gen["ontopwalk"], config.ontopWalk);
    if (gen.count("ontopfx")) parseArray(gen["ontopfx"], config.ontopFx);

    for (const auto& pair : gen) {
        if (pair.first.find("cps_") == 0) {
            config.sounds[pair.first] = pair.second;
        }
        else if (pair.first.find("creat") == 0 && pair.first.find("_speed") != std::string::npos) {
            try {
                std::string numStr = pair.first.substr(5);
                numStr = numStr.substr(0, numStr.find("_"));
                config.creatSpeeds[std::stoi(numStr)] = std::stoi(pair.second);
            }
            catch (...) {}
        }
    }

    for (const auto& pair : data) {
        if (pair.first == "general") continue;
        std::string secName = pair.first;
        if (secName.find("level") == 0) secName = secName.substr(5);

        int levelId = -1;
        try { levelId = std::stoi(secName); }
        catch (...) { continue; }
        if (levelId == -1) continue;

        PacmanLevel lvl;
        lvl.id = levelId;
        auto& secData = pair.second;

        if (secData.count("time")) lvl.time = std::stoi(secData.at("time"));
        if (secData.count("maxcreats")) lvl.maxCreats = std::stoi(secData.at("maxcreats"));
        if (secData.count("numkeys")) lvl.numKeys = std::stoi(secData.at("numkeys"));
        if (secData.count("numcreats")) lvl.numCreats = std::stoi(secData.at("numcreats"));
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
                if (key.find("line") == 0) {
                    lvl.lines[std::stoi(key.substr(4))] = val;
                }
                else if (key.find("ontop") == 0 && key.find("ontop_data2_") == std::string::npos) {
                    lvl.ontop[std::stoi(key.substr(5))] = val;
                }
                else if (key.find("ontop_data2_") == 0) {
                    int idx = std::stoi(key.substr(12));
                    std::stringstream ss(val);
                    std::string xs, ys;
                    if (std::getline(ss, xs, ',') && std::getline(ss, ys)) {
                        lvl.ontopData2[idx] = { std::stoi(TrimStr(xs)), std::stoi(TrimStr(ys)) };
                    }
                }
            }
            catch (...) {}
        }

        for (int c = 0; c < lvl.numCreats; ++c) {
            char crPrefix[32];
            sprintf(crPrefix, "cr%02d_", c);
            std::string typeKey = std::string(crPrefix) + "type";
            std::string posKey = std::string(crPrefix) + "pos";
            std::string waysKey = std::string(crPrefix) + "numways";

            if (secData.count(typeKey) && secData.count(posKey)) {
                PacmanCreature creat;
                creat.type = std::stoi(secData.at(typeKey));
                if (secData.count(waysKey)) creat.numWays = std::stoi(secData.at(waysKey));

                std::stringstream ss(secData.at(posKey));
                std::string xs, ys;
                if (std::getline(ss, xs, ',') && std::getline(ss, ys)) {
                    creat.x = std::stoi(TrimStr(xs));
                    creat.y = std::stoi(TrimStr(ys));
                    lvl.creatures.push_back(creat);
                }
            }
        }
        config.levels[levelId] = lvl;
    }
    return config;
}
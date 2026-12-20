#include "SokoDecoder.h"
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

static std::map<std::string, std::map<std::string, std::string>> ParseSokoIni(const std::filesystem::path& path) {
    std::map<std::string, std::map<std::string, std::string>> data;
    std::ifstream file(path);
    if (!file.is_open()) return data;
    std::string line, currentSection;
    while (std::getline(file, line)) {
        std::string trimmed = TrimStr(line);
        if (trimmed.empty() || trimmed[0] == ';' || trimmed[0] == '#') continue;

        if (trimmed.front() == '[' && trimmed.back() == ']') {
            currentSection = trimmed.substr(1, trimmed.size() - 2);
            std::transform(currentSection.begin(), currentSection.end(), currentSection.begin(), ::tolower);
        }
        else {
            size_t eqPos = line.find('=');
            if (eqPos != std::string::npos) {
                std::string key = TrimStr(line.substr(0, eqPos));
                std::string val = line.substr(eqPos + 1);
                std::transform(key.begin(), key.end(), key.begin(), ::tolower);

                // Preserve ';' inside map rows (';' is a valid ASCII tile character)
                bool isMapRow = (key.find("line") == 0 || (key.find("ontop") == 0 && key.find("ontop_data2_") == std::string::npos && currentSection != "general"));
                if (!isMapRow) {
                    size_t commentPos = val.find(';');
                    if (commentPos != std::string::npos) {
                        val = val.substr(0, commentPos);
                    }
                }

                val = TrimStr(val);
                data[currentSection][key] = val;
            }
        }
    }
    return data;
}

// Decodes a Sokoban (AssemblyType=3) level INI, including [general] GFX tables, level grids, and ontop_data2 links.
SokoConfig SokoDecoder::Decode(const std::string& minigameName, const std::filesystem::path& editRoot) {
    SokoConfig config;
    std::string iniName = minigameName + ".ini";

    std::filesystem::path targetIni = ResolveRomAssetPath("blud/" + iniName, editRoot);
    if (!std::filesystem::exists(targetIni)) {
        targetIni = ResolveRomAssetPath(iniName, editRoot);
    }
    if (targetIni.empty() || !std::filesystem::exists(targetIni)) return config;

    auto data = ParseSokoIni(targetIni);
    if (data.empty() || !data.count("general")) return config;

    config.isSoko = true;
    auto& gen = data["general"];

    for (const auto& pair : gen) {
        std::string k = pair.first;
        if (k != "gfxontop0" && k != "gfxontops" && k != "ontoploop" && k != "ontopwalk" &&
            k != "ontopfx" && k != "ontopparam" && k != "ontopparam2" &&
            k != "ontopdestroy" && k != "ontopedit" && k != "ontopinv" && k != "ontoplayer") {
            config.extraParams[k] = pair.second;
        }
    }

    if (gen.count("numlevels")) config.numLevels = std::stoi(gen["numlevels"]);
    if (gen.count("startlevel")) config.startLevel = std::stoi(gen["startlevel"]);
    if (gen.count("maingfx")) config.mainGfx = gen["maingfx"];
    if (gen.count("ontopgfx")) config.ontopGfx = gen["ontopgfx"];
    if (gen.count("backgfx")) config.backGfx = gen["backgfx"];
    if (gen.count("beamgfx")) config.beamGfx = gen["beamgfx"];
    if (gen.count("keygfx")) config.keyGfx = gen["keygfx"];

    try {
        if (gen.count("wallxsz")) config.wallXSz = std::stoi(gen["wallxsz"]);
        if (gen.count("wallysz")) config.wallYSz = std::stoi(gen["wallysz"]);
        if (gen.count("plrcrtype")) config.plrCrType = std::stoi(gen["plrcrtype"]);
        if (gen.count("gfxin0")) config.gfxIn0 = std::stoi(gen["gfxin0"]);
        if (gen.count("gfxwall0")) config.gfxWall0 = std::stoi(gen["gfxwall0"]);
        if (gen.count("gfxwall1")) config.gfxWall1 = std::stoi(gen["gfxwall1"]);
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
    if (gen.count("ontopfx")) parseArray(gen["ontopfx"], config.ontopFx);

    for (const auto& pair : data) {
        if (pair.first == "general" || pair.first.find("sokoban") != std::string::npos) continue;

        int levelId = -1;
        try { levelId = std::stoi(pair.first); }
        catch (...) { continue; }

        SokoLevel lvl;
        lvl.id = levelId;
        auto& secData = pair.second;

        if (secData.count("time")) lvl.time = std::stoi(secData.at("time"));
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
                else if (key.find("ontop_data2_") == 0) {
                    int idx = std::stoi(key.substr(12));
                    std::stringstream ss(val);
                    std::string xs, ys;
                    if (std::getline(ss, xs, ',') && std::getline(ss, ys)) {
                        lvl.ontopData2[idx] = { std::stoi(TrimStr(xs)), std::stoi(TrimStr(ys)) };
                    }
                }
                else if (key.find("ontop") == 0) {
                    lvl.ontop[std::stoi(key.substr(5))] = val;
                }
            }
            catch (...) {}
        }
        config.levels[levelId] = lvl;
    }
    return config;
}
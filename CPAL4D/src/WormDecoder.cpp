#include "WormDecoder.h"
#include "MinigameUtils.h"
#include <fstream>
#include <sstream>
#include <algorithm>

// Decodes Worm / Housenka (AssemblyType=3) configuration, level grids, keys, creatures, and waypoints.
WormConfig WormDecoder::Decode(const std::string& minigameName, const std::filesystem::path& editRoot) {
    WormConfig config;
    std::filesystem::path iniPath = ResolveRomAssetPath("cdromek.ini", editRoot);
    if (!std::filesystem::exists(iniPath)) iniPath = editRoot / "Exported-cdromek.res" / "cdromek.ini";

    auto trim = [](std::string& s) {
        size_t start = s.find_first_not_of(" \t\r\n");
        if (start == std::string::npos) { s = ""; return; }
        s = s.substr(start, s.find_last_not_of(" \t\r\n") - start + 1);
        };

    std::map<std::string, std::map<std::string, std::string>> iniData;
    std::string line, currentSection;

    // 1. Parse master cdromek.ini to locate the levelini path
    if (std::filesystem::exists(iniPath)) {
        std::ifstream file(iniPath);
        while (std::getline(file, line)) {
            trim(line);
            if (line.empty() || line[0] == ';') continue;

            if (line.front() == '[' && line.back() == ']') {
                currentSection = line.substr(1, line.size() - 2);
                std::transform(currentSection.begin(), currentSection.end(), currentSection.begin(), ::tolower);
            }
            else {
                auto pos = line.find('=');
                if (pos != std::string::npos) {
                    std::string key = line.substr(0, pos);
                    std::string val = line.substr(pos + 1);
                    trim(key); trim(val);
                    std::transform(key.begin(), key.end(), key.begin(), ::tolower);
                    iniData[currentSection][key] = val;
                }
            }
        }
    }

    std::string targetSection;
    std::string searchName = minigameName;
    std::transform(searchName.begin(), searchName.end(), searchName.begin(), ::tolower);

    if (iniData.count(searchName)) targetSection = searchName;
    else if (iniData.count("worm")) targetSection = "worm";

    // 2. Resolve worm.ini (Edited/ preferred)
    std::string wormIniRel = "blud/" + minigameName + ".ini";
    if (!targetSection.empty() && iniData[targetSection].count("levelini")) {
        wormIniRel = iniData[targetSection]["levelini"];
    }
    for (char& c : wormIniRel) if (c == '\\') c = '/';

    std::filesystem::path wPath = ResolveRomAssetPath(wormIniRel, editRoot);
    if (!std::filesystem::exists(wPath)) wPath = editRoot / "Exported-cdromek.res" / wormIniRel;
    if (!std::filesystem::exists(wPath)) wPath = editRoot / wormIniRel;

    if (!std::filesystem::exists(wPath)) return config;

    config.isWorm = true;
    std::ifstream wFile(wPath);
    iniData.clear();
    currentSection.clear();

    // 3. Parse worm.ini
    while (std::getline(wFile, line)) {
        trim(line);
        if (line.empty() || line[0] == ';') continue;
        if (line.front() == '[' && line.back() == ']') {
            currentSection = line.substr(1, line.size() - 2);
            std::transform(currentSection.begin(), currentSection.end(), currentSection.begin(), ::tolower);
        }
        else {
            auto pos = line.find('=');
            if (pos != std::string::npos) {
                std::string key = line.substr(0, pos);
                std::string val = line.substr(pos + 1);

                auto commentPos = val.find(';');
                if (commentPos != std::string::npos) {
                    val = val.substr(0, commentPos);
                }
                trim(key); trim(val);
                std::transform(key.begin(), key.end(), key.begin(), ::tolower);
                iniData[currentSection][key] = val;
            }
        }
    }

    // 4. Extract [general] and level sections
    if (iniData.count("general")) {
        const auto& gen = iniData["general"];
        if (gen.count("numlevels")) config.numLevels = std::stoi(gen.at("numlevels"));
        if (gen.count("startlevel")) config.startLevel = std::stoi(gen.at("startlevel"));
        if (gen.count("wallxsz")) config.wallXSz = std::stoi(gen.at("wallxsz"));
        if (gen.count("wallysz")) config.wallYSz = std::stoi(gen.at("wallysz"));
        if (gen.count("gfxin0")) config.gfxIn0 = std::stoi(gen.at("gfxin0"));
        if (gen.count("gfxwall0")) config.gfxWall0 = std::stoi(gen.at("gfxwall0"));
        if (gen.count("gfxontop0")) {
            std::stringstream ss(gen.at("gfxontop0"));
            std::string token;
            while (std::getline(ss, token, ',')) {
                trim(token);
                if (!token.empty()) config.gfxOntop0.push_back(std::stoi(token));
            }
        }

        std::vector<std::string> ignoredKeys = {
            "numlevels", "startlevel", "wallxsz", "wallysz",
            "gfxin0", "gfxwall0", "gfxontop0", "gfxontops",
            "ontoploop", "ontopwalk", "ontopfx", "ontopparam",
            "ontopparam2", "ontopdestroy", "ontopedit", "ontoplayer", "ontopinv"
        };

        for (const auto& [k, v] : gen) {
            if (std::find(ignoredKeys.begin(), ignoredKeys.end(), k) == ignoredKeys.end()) {
                config.extraParams[k] = v;
            }
        }
    }

    for (int i = 0; i <= config.numLevels; ++i) {
        std::string sec = std::to_string(i);
        if (!iniData.count(sec)) continue;

        WormLevel lvl;
        const auto& lData = iniData[sec];

        if (lData.count("plr_pos")) {
            std::stringstream ss(lData.at("plr_pos"));
            std::string token;
            if (std::getline(ss, token, ',')) lvl.plrX = std::stoi(token);
            if (std::getline(ss, token, ',')) lvl.plrY = std::stoi(token);
        }
        if (lData.count("plr_dir")) lvl.plrDir = std::stoi(lData.at("plr_dir"));
        if (lData.count("time")) lvl.timeMs = std::stoi(lData.at("time"));

        for (const auto& [k, v] : lData) {
            if (k.substr(0, 4) == "line") {
                lvl.lines[std::stoi(k.substr(4))] = v;
            }
            else if (k.substr(0, 5) == "ontop" && k.find("_") == std::string::npos) {
                lvl.ontop[std::stoi(k.substr(5))] = v;
            }
        }

        int numKeys = lData.count("numkeys") ? std::stoi(lData.at("numkeys")) : 0;
        for (int k = 0; k < numKeys; ++k) {
            std::string pfx = std::string("key") + (k < 10 ? "0" : "") + std::to_string(k);
            if (lData.count(pfx + "_type") && lData.count(pfx + "_pos")) {
                WormKey wkey;
                wkey.type = std::stoi(lData.at(pfx + "_type"));
                std::stringstream ss(lData.at(pfx + "_pos"));
                std::string t;
                if (std::getline(ss, t, ',')) wkey.x = std::stoi(t);
                if (std::getline(ss, t, ',')) wkey.y = std::stoi(t);
                lvl.keys.push_back(wkey);
            }
        }

        int numCreats = lData.count("numcreats") ? std::stoi(lData.at("numcreats")) : 0;
        for (int c = 0; c < numCreats; ++c) {
            std::string pfx = std::string("cr") + (c < 10 ? "0" : "") + std::to_string(c);
            if (lData.count(pfx + "_type") && lData.count(pfx + "_pos")) {
                WormCreature cr;
                cr.type = std::stoi(lData.at(pfx + "_type"));
                std::stringstream ss(lData.at(pfx + "_pos"));
                std::string t;
                if (std::getline(ss, t, ',')) cr.x = std::stoi(t);
                if (std::getline(ss, t, ',')) cr.y = std::stoi(t);

                if (lData.count(pfx + "_numways")) {
                    int nWays = std::stoi(lData.at(pfx + "_numways"));
                    for (int w = 0; w < nWays; ++w) {
                        std::string wKey = pfx + "_way" + (w < 10 ? "0" : "") + std::to_string(w);
                        if (lData.count(wKey)) {
                            std::stringstream wss(lData.at(wKey));
                            wxPoint wp;
                            if (std::getline(wss, t, ',')) wp.x = std::stoi(t);
                            if (std::getline(wss, t, ',')) wp.y = std::stoi(t);
                            cr.ways.push_back(wp);
                        }
                    }
                }
                lvl.creatures.push_back(cr);
            }
        }

        config.levels[i] = lvl;
    }

    return config;
}
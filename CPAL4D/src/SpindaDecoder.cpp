#include "SpindaDecoder.h"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cctype>

static void ToLowerSafe(std::string& s) {
    std::transform(s.begin(), s.end(), s.begin(),
        [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
}

static std::string TrimStr(const std::string& s) {
    size_t start = s.find_first_not_of(" \t\r\n\v");
    if (start == std::string::npos) return "";
    size_t end = s.find_last_not_of(" \t\r\n\v");
    return s.substr(start, end - start + 1);
}

static std::string StripComment(const std::string& val) {
    size_t semi = val.find(';');
    if (semi != std::string::npos) return TrimStr(val.substr(0, semi));
    return val;
}

static std::map<std::string, std::map<std::string, std::string>> ParseSpindaIni(const std::filesystem::path& path, bool stripInlineComments = false) {
    std::map<std::string, std::map<std::string, std::string>> data;
    std::ifstream file(path);
    if (!file.is_open()) return data;
    std::string line, currentSection;
    while (std::getline(file, line)) {
        line = TrimStr(line);
        if (line.empty() || line[0] == ';' || line[0] == '#') continue;
        if (line.front() == '[' && line.back() == ']') {
            currentSection = TrimStr(line.substr(1, line.size() - 2));
            ToLowerSafe(currentSection);
        }
        else {
            size_t eqPos = line.find('=');
            if (eqPos != std::string::npos) {
                std::string key = TrimStr(line.substr(0, eqPos));
                std::string val = TrimStr(line.substr(eqPos + 1));
                ToLowerSafe(key);
                // Preserve ';' inside map rows (';' is a valid ASCII tile character)
                if (stripInlineComments || (key.find("line") != 0 && key.find("ontop") != 0)) {
                    val = StripComment(val);
                }
                data[currentSection][key] = val;
            }
        }
    }
    return data;
}

static std::filesystem::path FindAssetFilePreferEdited(const std::string& relPath, const std::filesystem::path& editRoot) {
    std::string norm = relPath;
    for (char& c : norm) if (c == '\\') c = '/';
    while (!norm.empty() && norm[0] == '/') norm.erase(0, 1);

    std::filesystem::path pEdited1 = editRoot / "Edited" / "Exported-cdromek.res" / norm;
    if (std::filesystem::exists(pEdited1)) return pEdited1;

    std::filesystem::path pEdited2 = editRoot / "Edited" / norm;
    if (std::filesystem::exists(pEdited2)) return pEdited2;

    std::filesystem::path pOrig = editRoot / "Exported-cdromek.res" / norm;
    if (std::filesystem::exists(pOrig)) return pOrig;

    std::filesystem::path pDirect = editRoot / norm;
    if (std::filesystem::exists(pDirect)) return pDirect;

    return {};
}

// Decodes Splašenej Pinďa (MiniGameAssembly1) configuration, 100x80 level grids, keys, creatures, and waypoints.
SpindaConfig SpindaDecoder::Decode(const std::string& minigameName, const std::filesystem::path& editRoot) {
    SpindaConfig config;

    std::string lowerName = minigameName;
    ToLowerSafe(lowerName);

    // 1. Scan master cdromek.ini for [spinda*] / [blud] defaults and levelini path
    std::filesystem::path cdromekPath = FindAssetFilePreferEdited("cdromek.ini", editRoot);
    std::map<std::string, std::string> cdromekSecParams;
    std::string levelIniFromCdromek;

    if (!cdromekPath.empty() && std::filesystem::exists(cdromekPath)) {
        auto cdData = ParseSpindaIni(cdromekPath, true);

        if (cdData.count(lowerName)) {
            config.cdromekSectionName = lowerName;
            cdromekSecParams = cdData[lowerName];
            if (cdromekSecParams.count("levelini")) {
                levelIniFromCdromek = cdromekSecParams["levelini"];
            }
        }
        else {
            for (const auto& [sec, kv] : cdData) {
                if (sec.find("_ed") != std::string::npos) continue;
                if (kv.count("levelini")) {
                    std::string lv = kv.at("levelini");
                    std::replace(lv.begin(), lv.end(), '\\', '/');
                    std::string stem = std::filesystem::path(lv).stem().string();
                    ToLowerSafe(stem);
                    if (stem == lowerName) {
                        config.cdromekSectionName = sec;
                        cdromekSecParams = kv;
                        levelIniFromCdromek = kv.at("levelini");
                        break;
                    }
                }
            }
            if (cdromekSecParams.empty() && cdData.count("blud")) {
                std::string lv = cdData["blud"].count("levelini") ? cdData["blud"]["levelini"] : "";
                std::string lvLower = lv;
                ToLowerSafe(lvLower);
                if (lvLower.find("blud2.ini") != std::string::npos || lowerName == "blud" || lowerName == "blud2") {
                    config.cdromekSectionName = "blud";
                    cdromekSecParams = cdData["blud"];
                    levelIniFromCdromek = lv;
                }
            }
        }
    }

    // 2. Resolve target level INI (Edited/ preferred)
    std::filesystem::path targetIni;
    if (!levelIniFromCdromek.empty()) {
        std::string norm = levelIniFromCdromek;
        std::replace(norm.begin(), norm.end(), '\\', '/');
        config.resolvedIniRelPath = norm;
        targetIni = FindAssetFilePreferEdited(norm, editRoot);
    }

    if (targetIni.empty()) {
        std::string tryRel = "blud/" + lowerName + ".ini";
        targetIni = FindAssetFilePreferEdited(tryRel, editRoot);
        if (!targetIni.empty()) config.resolvedIniRelPath = tryRel;
    }

    if (targetIni.empty()) {
        targetIni = FindAssetFilePreferEdited("blud/blud2.ini", editRoot);
        if (!targetIni.empty()) config.resolvedIniRelPath = "blud/blud2.ini";
    }

    if (targetIni.empty()) return config;

    auto data = ParseSpindaIni(targetIni, false);
    if (data.empty() || !data.count("general")) return config;

    config.isSpinda = true;

    // 3. Merge master INI defaults with [general] overrides
    for (const auto& [k, v] : cdromekSecParams) {
        if (k != "medalsafter" && k != "edit") {
            config.extraParams[k] = v;
        }
    }

    auto& gen = data["general"];
    if (!gen.count("maingfx") && cdromekSecParams.count("maingfx")) {
        config.paramsFromCdromekIni = true;
    }
    for (const auto& pair : gen) {
        config.extraParams[pair.first] = pair.second;
    }

    auto& ep = config.extraParams;
    try {
        if (ep.count("numlevels")) config.numLevels = std::stoi(ep["numlevels"]);
        if (ep.count("startlevel")) config.startLevel = std::stoi(ep["startlevel"]);
        if (ep.count("maingfx")) config.mainGfx = ep["maingfx"];
        if (ep.count("backgfx")) config.backGfx = ep["backgfx"];
        if (ep.count("keygfx")) config.keyGfx = ep["keygfx"];
        else config.keyGfx = config.mainGfx;

        if (ep.count("wallxsz")) config.wallXSz = std::stoi(ep["wallxsz"]);
        if (ep.count("wallysz")) config.wallYSz = std::stoi(ep["wallysz"]);
        if (ep.count("plrcrtype")) config.plrCrType = std::stoi(ep["plrcrtype"]);
        if (ep.count("gfxin0")) config.gfxIn0 = std::stoi(ep["gfxin0"]);
        if (ep.count("gfxins")) config.gfxIns = std::stoi(ep["gfxins"]);
        if (ep.count("gfxwall0")) config.gfxWall0 = std::stoi(ep["gfxwall0"]);
        if (ep.count("gfxwalls")) config.gfxWalls = std::stoi(ep["gfxwalls"]);
        if (ep.count("gfxexit0")) config.gfxExit0 = std::stoi(ep["gfxexit0"]);
        if (ep.count("gfxexits")) config.gfxExits = std::stoi(ep["gfxexits"]);
        if (ep.count("gfxkey0")) config.gfxKey0 = std::stoi(ep["gfxkey0"]);
        if (ep.count("gfxkeys")) config.gfxKeys = std::stoi(ep["gfxkeys"]);
        if (ep.count("gfxlock0")) config.gfxLock0 = std::stoi(ep["gfxlock0"]);
        if (ep.count("gfxlocks")) config.gfxLocks = std::stoi(ep["gfxlocks"]);
        if (ep.count("fallenable")) config.fallEnable = std::stoi(ep["fallenable"]);
        if (ep.count("cursorenable")) config.cursorEnable = std::stoi(ep["cursorenable"]);
    }
    catch (...) {}

    // 4. Parse numeric level sections [1]..[N]
    for (const auto& pair : data) {
        if (pair.first == "general") continue;

        int levelId = -1;
        try { levelId = std::stoi(pair.first); }
        catch (...) { continue; }

        SpindaLevel lvl;
        lvl.id = levelId;
        auto& secData = pair.second;

        try {
            if (secData.count("time")) lvl.timeMs = std::stoi(secData.at("time"));
            if (secData.count("plr_dir")) lvl.plrDir = std::stoi(secData.at("plr_dir"));
        }
        catch (...) {}

        if (secData.count("plr_pos")) {
            std::stringstream ss(secData.at("plr_pos"));
            std::string xs, ys;
            if (std::getline(ss, xs, ',') && std::getline(ss, ys)) {
                try { lvl.plrX = std::stoi(TrimStr(xs)); lvl.plrY = std::stoi(TrimStr(ys)); }
                catch (...) {}
            }
        }

        int numCreats = 0;
        try { if (secData.count("numcreats")) numCreats = std::stoi(secData.at("numcreats")); }
        catch (...) {}

        for (int i = 0; i < numCreats; ++i) {
            SpindaCreature cr;
            char buf[16];
            snprintf(buf, sizeof(buf), "cr%02d", i);
            std::string pfx = buf;

            try { if (secData.count(pfx + "_type")) cr.type = std::stoi(secData.at(pfx + "_type")); }
            catch (...) {}

            if (secData.count(pfx + "_pos")) {
                std::stringstream css(secData.at(pfx + "_pos"));
                std::string cx, cy;
                if (std::getline(css, cx, ',') && std::getline(css, cy)) {
                    try { cr.x = std::stoi(TrimStr(cx)); cr.y = std::stoi(TrimStr(cy)); }
                    catch (...) {}
                }
            }

            int numways = 0;
            try { if (secData.count(pfx + "_numways")) numways = std::stoi(secData.at(pfx + "_numways")); }
            catch (...) {}

            for (int w = 0; w < numways; ++w) {
                char wbuf[32];
                snprintf(wbuf, sizeof(wbuf), "%s_way%02d", pfx.c_str(), w);
                if (secData.count(wbuf)) {
                    std::stringstream wss(secData.at(wbuf));
                    std::string wx, wy;
                    if (std::getline(wss, wx, ',') && std::getline(wss, wy)) {
                        try {
                            SpindaWaypoint wp;
                            wp.x = std::stoi(TrimStr(wx));
                            wp.y = std::stoi(TrimStr(wy));
                            cr.ways.push_back(wp);
                        }
                        catch (...) {}
                    }
                }
            }
            lvl.creatures.push_back(cr);
        }

        int numKeys = 0;
        try { if (secData.count("numkeys")) numKeys = std::stoi(secData.at("numkeys")); }
        catch (...) {}

        for (int i = 0; i < numKeys; ++i) {
            SpindaKey k;
            char buf[16];
            snprintf(buf, sizeof(buf), "key%02d", i);
            std::string pfx = buf;

            try { if (secData.count(pfx + "_type")) k.type = std::stoi(secData.at(pfx + "_type")); }
            catch (...) {}

            if (secData.count(pfx + "_pos")) {
                std::stringstream kss(secData.at(pfx + "_pos"));
                std::string kx, ky;
                if (std::getline(kss, kx, ',') && std::getline(kss, ky)) {
                    try { k.x = std::stoi(TrimStr(kx)); k.y = std::stoi(TrimStr(ky)); }
                    catch (...) {}
                }
            }
            lvl.keys.push_back(k);
        }

        for (const auto& propPair : secData) {
            const std::string& key = propPair.first;
            const std::string& val = propPair.second;
            try {
                if (key.find("line") == 0 && key.size() > 4) lvl.lines[std::stoi(key.substr(4))] = val;
                else if (key.find("ontop") == 0 && key.size() > 5) lvl.ontop[std::stoi(key.substr(5))] = val;
            }
            catch (...) {}
        }
        config.levels[levelId] = lvl;
    }
    return config;
}
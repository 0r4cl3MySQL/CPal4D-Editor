#include "PlatfusDecoder.h"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cctype>

static void ToLowerSafe(std::string& s) {
    std::transform(s.begin(), s.end(), s.begin(),
        [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
}

static std::string StripCommentPlatfus(const std::string& val) {
    size_t semi = val.find(';');
    if (semi != std::string::npos) {
        std::string sub = val.substr(0, semi);
        size_t s = sub.find_first_not_of(" \t\r\n");
        if (s == std::string::npos) return "";
        size_t e = sub.find_last_not_of(" \t\r\n");
        return sub.substr(s, e - s + 1);
    }
    return val;
}

static std::filesystem::path FindPlatfusFilePreferEdited(const std::string& relPath, const std::filesystem::path& editRoot) {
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

std::string PlatfusDecoder::TrimStr(const std::string& s) {
    size_t start = s.find_first_not_of(" \t\r\n\v");
    if (start == std::string::npos) return "";
    size_t end = s.find_last_not_of(" \t\r\n\v");
    return s.substr(start, end - start + 1);
}

// Decodes Platfus / Splašenej Pinďa (MiniGameAssembly1) configuration, 100x80 level grids, keys, creatures, and waypoints.
PlatfusConfig PlatfusDecoder::Decode(const std::string& minigameName, const std::filesystem::path& editRoot) {
    PlatfusConfig config;
    config.mainGfx = "blud/blud.gfx";
    config.backGfx = "blud/back.gfx";

    std::string lowerMinigame = minigameName;
    ToLowerSafe(lowerMinigame);

    // 1. Scan master cdromek.ini for [platfus] / [minigameName] overrides and levelini path
    std::string levelIniFromCdromek;
    std::filesystem::path cdromekPath = FindPlatfusFilePreferEdited("cdromek.ini", editRoot);
    std::ifstream cdFile(cdromekPath);
    if (cdFile.is_open()) {
        std::string line, curSec;
        std::map<std::string, std::map<std::string, std::string>> cdData;

        while (std::getline(cdFile, line)) {
            line = TrimStr(line);
            if (line.empty() || line[0] == ';' || line[0] == '#') continue;
            if (line.size() >= 2 && line[0] == '/' && line[1] == '/') continue;

            if (line.front() == '[' && line.back() == ']') {
                curSec = TrimStr(line.substr(1, line.size() - 2));
                ToLowerSafe(curSec);
            }
            else if (!curSec.empty()) {
                size_t eq = line.find('=');
                if (eq != std::string::npos) {
                    std::string k = TrimStr(line.substr(0, eq));
                    std::string v = StripCommentPlatfus(TrimStr(line.substr(eq + 1)));
                    ToLowerSafe(k);
                    cdData[curSec][k] = v;
                }
            }
        }

        std::string matchSec;
        if (cdData.count(lowerMinigame)) matchSec = lowerMinigame;
        else if (cdData.count("platfus")) matchSec = "platfus";

        if (!matchSec.empty()) {
            config.cdromekSectionName = matchSec;
            for (const auto& [k, v] : cdData[matchSec]) {
                if (k == "levelini") {
                    levelIniFromCdromek = v;
                    for (char& c : levelIniFromCdromek) if (c == '\\') c = '/';
                }
                if (k != "medalsafter" && k != "edit") {
                    config.extraParams[k] = v;
                    config.paramsFromCdromekIni = true;
                }
            }
        }
    }

    // 2. Resolve target level INI (Edited/ preferred)
    std::filesystem::path fullPath;
    std::string tryDirectRel = "blud/" + lowerMinigame + ".ini";
    fullPath = FindPlatfusFilePreferEdited(tryDirectRel, editRoot);
    if (!fullPath.empty() && std::filesystem::exists(fullPath)) {
        config.resolvedIniRelPath = tryDirectRel;
    }

    if ((fullPath.empty() || !std::filesystem::exists(fullPath)) && !levelIniFromCdromek.empty()) {
        fullPath = FindPlatfusFilePreferEdited(levelIniFromCdromek, editRoot);
        if (!fullPath.empty() && std::filesystem::exists(fullPath)) {
            config.resolvedIniRelPath = levelIniFromCdromek;
        }
    }

    if (fullPath.empty() || !std::filesystem::exists(fullPath)) {
        fullPath = FindPlatfusFilePreferEdited("blud/blud.ini", editRoot);
        if (!fullPath.empty() && std::filesystem::exists(fullPath)) {
            config.resolvedIniRelPath = "blud/blud.ini";
        }
    }

    if (fullPath.empty() || !std::filesystem::exists(fullPath)) return config;

    std::ifstream iniFile(fullPath);
    if (!iniFile.is_open()) return config;

    config.isPlatfus = true;

    std::string currentSection, line;
    std::map<std::string, std::map<std::string, std::string>> iniData;

    while (std::getline(iniFile, line)) {
        line = TrimStr(line);
        if (line.empty() || line[0] == ';' || line[0] == '#') continue;

        if (line[0] == '[') {
            size_t endBracket = line.find(']');
            if (endBracket != std::string::npos) {
                currentSection = TrimStr(line.substr(1, endBracket - 1));
                ToLowerSafe(currentSection);
            }
        }
        else {
            size_t eqPos = line.find('=');
            if (eqPos != std::string::npos) {
                std::string key = TrimStr(line.substr(0, eqPos));
                std::string val = TrimStr(line.substr(eqPos + 1));
                ToLowerSafe(key);
                // Preserve ';' inside map rows (';' is a valid tile character)
                if (key.find("line") != 0 && key.find("ontop") != 0) {
                    val = StripCommentPlatfus(val);
                }
                iniData[currentSection][key] = val;
            }
        }
    }

    // 3. Parse [general]
    if (iniData.count("general")) {
        const auto& gen = iniData["general"];
        try {
            if (gen.count("numlevels")) config.numLevels = std::stoi(gen.at("numlevels"));
            if (gen.count("startlevel")) config.startLevel = std::stoi(gen.at("startlevel"));
            if (gen.count("fallenable")) config.fallEnable = std::stoi(gen.at("fallenable"));
            if (gen.count("cursorenable")) config.cursorEnable = std::stoi(gen.at("cursorenable"));
        }
        catch (...) {}
        for (const auto& [k, v] : gen) config.extraParams[k] = v;
    }

    auto& ep = config.extraParams;
    try {
        if (ep.count("maingfx")) config.mainGfx = ep["maingfx"];
        if (ep.count("backgfx")) config.backGfx = ep["backgfx"];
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
    }
    catch (...) {}

    // 4. Parse numeric level sections [1]..[N]
    for (const auto& [secName, secData] : iniData) {
        if (secName == "general") continue;
        int lvlIdx = -1;
        try { lvlIdx = std::stoi(secName); }
        catch (...) { continue; }
        if (lvlIdx <= 0) continue;

        PlatfusLevel lvl;
        lvl.id = lvlIdx;

        for (int i = 0; i < 80; ++i) {
            char buf[16];
            snprintf(buf, sizeof(buf), "line%02d", i);
            if (secData.count(buf)) lvl.lines[i] = secData.at(buf);
        }

        if (secData.count("time")) {
            try { lvl.timeMs = std::stoi(secData.at("time")); }
            catch (...) { lvl.timeMs = 0; }
        }

        if (secData.count("plr_pos")) {
            std::stringstream ss(secData.at("plr_pos"));
            std::string px, py;
            if (std::getline(ss, px, ',') && std::getline(ss, py)) {
                try { lvl.plrX = std::stoi(TrimStr(px)); lvl.plrY = std::stoi(TrimStr(py)); }
                catch (...) {}
            }
        }

        if (secData.count("plr_dir")) {
            try { lvl.plrDir = std::stoi(secData.at("plr_dir")); }
            catch (...) { lvl.plrDir = 0; }
        }

        int numKeys = 0;
        try { if (secData.count("numkeys")) numKeys = std::stoi(secData.at("numkeys")); }
        catch (...) {}

        // Scan beyond numKeys in case extra keyXX entries exist (e.g., platfus2.ini [6])
        int maxKeysToScan = std::max(numKeys, 20);
        for (int i = 0; i < maxKeysToScan; ++i) {
            char buf[16];
            snprintf(buf, sizeof(buf), "key%02d", i);
            std::string pfx = buf;

            if (i >= numKeys && !secData.count(pfx + "_pos") && !secData.count(pfx + "_type")) continue;

            PlatfusKey key;
            try { if (secData.count(pfx + "_type")) key.type = std::stoi(secData.at(pfx + "_type")); }
            catch (...) {}

            if (secData.count(pfx + "_pos")) {
                std::stringstream kss(secData.at(pfx + "_pos"));
                std::string kx, ky;
                if (std::getline(kss, kx, ',') && std::getline(kss, ky)) {
                    try { key.x = std::stoi(TrimStr(kx)); key.y = std::stoi(TrimStr(ky)); }
                    catch (...) {}
                }
            }
            lvl.keys.push_back(key);
        }

        int numCreats = 0;
        try { if (secData.count("numcreats")) numCreats = std::stoi(secData.at("numcreats")); }
        catch (...) {}

        int maxCreatsToScan = std::max(numCreats, 20);
        for (int i = 0; i < maxCreatsToScan; ++i) {
            char buf[16];
            snprintf(buf, sizeof(buf), "cr%02d", i);
            std::string pfx = buf;

            if (i >= numCreats && !secData.count(pfx + "_pos") && !secData.count(pfx + "_type")) continue;

            PlatfusCreature cr;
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

            for (int w = 0; w < std::max(numways, 20); ++w) {
                char wbuf[32];
                snprintf(wbuf, sizeof(wbuf), "%s_way%02d", pfx.c_str(), w);
                if (w >= numways && !secData.count(wbuf)) continue;
                if (secData.count(wbuf)) {
                    std::stringstream wss(secData.at(wbuf));
                    std::string wx, wy;
                    if (std::getline(wss, wx, ',') && std::getline(wss, wy)) {
                        try {
                            PlatfusWaypoint wp;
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

        config.levels[lvlIdx] = lvl;
    }

    if (config.numLevels < (int)config.levels.size()) {
        config.numLevels = (int)config.levels.size();
    }

    return config;
}
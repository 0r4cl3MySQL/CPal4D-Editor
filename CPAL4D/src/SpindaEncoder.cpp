#include "SpindaEncoder.h"
#include <fstream>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <cctype>

// Resolves the relative path to the Spinda level INI inside Exported-cdromek.res.
std::string SpindaEncoder::ResolveValidatedRelativePath(
    const std::string& minigameName,
    const std::filesystem::path& editRoot,
    const std::string& cdrIssue)
{
    (void)cdrIssue;
    SpindaConfig cfg = SpindaDecoder::Decode(minigameName, editRoot);
    if (!cfg.resolvedIniRelPath.empty()) {
        std::string norm = cfg.resolvedIniRelPath;
        std::replace(norm.begin(), norm.end(), '\\', '/');
        while (!norm.empty() && norm[0] == '/') norm.erase(0, 1);
        return "Exported-cdromek.res/" + norm;
    }

    std::string lower = minigameName;
    std::transform(lower.begin(), lower.end(), lower.begin(),
        [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    std::filesystem::path p1 = editRoot / "Exported-cdromek.res" / "blud" / (lower + ".ini");
    if (std::filesystem::exists(p1)) {
        return "Exported-cdromek.res/blud/" + lower + ".ini";
    }
    return "Exported-cdromek.res/blud/blud2.ini";
}

// Serializes the Spinda [general] header and all 100x80 level grids, keys, creatures, and closed waypoint loops.
bool SpindaEncoder::Encode(
    const SpindaConfig& config,
    const std::filesystem::path& origPath,
    const std::filesystem::path& targetEditedPath)
{
    std::error_code ec;
    if (targetEditedPath.has_parent_path()) {
        std::filesystem::create_directories(targetEditedPath.parent_path(), ec);
    }

    bool writeFullGeneral = !config.paramsFromCdromekIni;
    if (std::filesystem::exists(origPath)) {
        std::ifstream in(origPath);
        std::string line;
        while (std::getline(in, line)) {
            if (line.find("maingfx=") != std::string::npos || line.find("MAINGFX=") != std::string::npos) {
                writeFullGeneral = true;
                break;
            }
        }
    }

    std::ofstream out(targetEditedPath, std::ios::binary | std::ios::trunc);
    if (!out.is_open()) return false;

    // 1. [general]
    out << "[general]\r\n";
    out << "numlevels=" << config.levels.size() << "\r\n";
    out << "startlevel=" << config.startLevel << "\r\n";
    out << "fallenable=" << config.fallEnable << "\r\n";
    out << "cursorenable=" << config.cursorEnable << "\r\n";

    if (writeFullGeneral) {
        out << "\r\n";
        static const std::vector<std::string> orderedGeneralKeys = {
            "backgfx", "maingfx", "keygfx", "back_ds", "levelini", "assemblytype",
            "plrcrtype", "gfxin0", "gfxins", "gfxwall0", "gfxfloat0", "gfxfloats",
            "gfxexit0", "gfxexits", "gfxwalls", "gfxkey0", "gfxkeys", "gfxlock0", "gfxlocks",
            "creat0_speed", "creat0_turnspeed", "creat1_speed", "creat1_turnspeed",
            "creat2_speed", "creat2_turnspeed", "creat4_speed", "creat4_turnspeed",
            "music", "exittype"
        };

        std::map<std::string, bool> written;
        written["numlevels"] = true;
        written["startlevel"] = true;
        written["fallenable"] = true;
        written["cursorenable"] = true;

        for (const auto& k : orderedGeneralKeys) {
            if (config.extraParams.count(k)) {
                out << k << "=" << config.extraParams.at(k) << "\r\n";
                written[k] = true;
            }
        }
        for (const auto& [k, v] : config.extraParams) {
            if (!written[k]) out << k << "=" << v << "\r\n";
        }
    }
    out << "\r\n";

    // 2. Levels [1]..[N] (ontopXX is omitted because the engine computes auto-edges at runtime)
    for (const auto& [lvlId, lvl] : config.levels) {
        out << "[" << lvlId << "]\r\n";

        for (int r = 0; r < 80; ++r) {
            std::string rowStr(100, '0');
            if (lvl.lines.count(r)) {
                rowStr = lvl.lines.at(r);
                if (rowStr.size() < 100) rowStr.resize(100, '0');
                else if (rowStr.size() > 100) rowStr.resize(100);
            }
            char buf[32];
            snprintf(buf, sizeof(buf), "line%02d=", r);
            out << buf << rowStr << "\r\n";
        }

        if (lvl.timeMs > 0) out << "time=" << lvl.timeMs << "\r\n";

        out << "numkeys=" << lvl.keys.size() << "\r\n";
        out << "numcreats=" << lvl.creatures.size() << "\r\n";
        out << "plr_pos=" << lvl.plrX << "," << lvl.plrY << "\r\n";
        out << "plr_dir=" << lvl.plrDir << "\r\n";

        for (size_t i = 0; i < lvl.keys.size(); ++i) {
            char kbuf[32];
            snprintf(kbuf, sizeof(kbuf), "key%02zu", i);
            out << kbuf << "_type=" << lvl.keys[i].type << "\r\n";
            out << kbuf << "_pos=" << lvl.keys[i].x << "," << lvl.keys[i].y << "\r\n";
        }

        for (size_t i = 0; i < lvl.creatures.size(); ++i) {
            const auto& cr = lvl.creatures[i];
            char cbuf[32];
            snprintf(cbuf, sizeof(cbuf), "cr%02zu", i);
            out << cbuf << "_type=" << cr.type << "\r\n";
            out << cbuf << "_pos=" << cr.x << "," << cr.y << "\r\n";

            // Sanitize waypoints: way00 must not duplicate cr_pos, and the final waypoint closes the loop back to cr_pos
            std::vector<SpindaWaypoint> cleanWays;
            for (const auto& wp : cr.ways) {
                if (cleanWays.empty() && wp.x == cr.x && wp.y == cr.y) continue;
                cleanWays.push_back(wp);
            }
            if (!cleanWays.empty() && (cleanWays.back().x != cr.x || cleanWays.back().y != cr.y)) {
                cleanWays.push_back({ cr.x, cr.y });
            }

            out << cbuf << "_numways=" << cleanWays.size() << "\r\n";
            for (size_t w = 0; w < cleanWays.size(); ++w) {
                char wbuf[64];
                snprintf(wbuf, sizeof(wbuf), "%s_way%02zu=", cbuf, w);
                out << wbuf << cleanWays[w].x << "," << cleanWays[w].y << "\r\n";
            }
        }
        out << "\r\n";
    }

    out.close();
    return true;
}
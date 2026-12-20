#include "XQuestEncoder.h"
#include <fstream>
#include <iomanip>
#include <sstream>
#include <algorithm>

static std::string JoinIntList(const std::vector<int>& vec) {
    std::ostringstream ss;
    for (size_t i = 0; i < vec.size(); ++i) {
        if (i > 0) ss << ",";
        ss << vec[i];
    }
    return ss.str();
}

static std::string JoinStrList(const std::vector<std::string>& vec) {
    std::ostringstream ss;
    for (size_t i = 0; i < vec.size(); ++i) {
        if (i > 0) ss << ",";
        ss << vec[i];
    }
    return ss.str();
}

static std::string FormatFloatClean(float val) {
    std::ostringstream ss;
    ss << val;
    return ss.str();
}

// Resolves the relative path to xQuest's level INI inside Exported-cdromek.res.
std::string XQuestEncoder::ResolveValidatedRelativePath(
    const XQuestConfig& cfg,
    const std::filesystem::path& editRoot)
{
    std::string rel = cfg.levelIniPath;
    if (rel.empty()) rel = "xquest/xquest.ini";
    std::replace(rel.begin(), rel.end(), '\\', '/');
    if (rel.find("Exported-cdromek.res/") == 0) return rel;
    return "Exported-cdromek.res/" + rel;
}

// Serializes xQuest [general] settings, object definitions (g_XX_object_*), and [0]..[N] level waves with CRLF.
bool XQuestEncoder::Encode(const XQuestConfig& cfg, const std::filesystem::path& outPath) {
    try {
        if (outPath.has_parent_path()) {
            std::filesystem::create_directories(outPath.parent_path());
        }
    }
    catch (...) { return false; }

    std::ofstream out(outPath, std::ios::binary | std::ios::trunc);
    if (!out.is_open()) return false;

    out << "[general]\r\n";
    out << "g_startlevel=" << cfg.startLevel << "\r\n";
    out << "g_numlevels=" << cfg.levels.size() << "\r\n";
    out << "g_startlives=" << cfg.startLives << "\r\n";
    out << "g_startsmarts=" << cfg.startSmarts << "\r\n";
    if (!cfg.gdhFiles.empty()) {
        out << "g_gdh_files=" << JoinStrList(cfg.gdhFiles) << "\r\n";
    }
    out << "g_numobjects=" << cfg.objects.size() << "\r\n\r\n";

    for (const auto& [k, v] : cfg.generalParams) {
        if (k == "g_startlevel" || k == "g_numlevels" || k == "g_startlives" ||
            k == "g_startsmarts" || k == "g_gdh_files" || k == "g_numobjects") continue;
        if (k == "g_score_gem_2") {
            out << "g_score_gem=" << v << "\r\n";
            continue;
        }
        out << k << "=" << v << "\r\n";
    }
    out << "\r\n";

    for (const auto& [objId, obj] : cfg.objects) {
        std::ostringstream pfx;
        pfx << "g_" << std::setw(2) << std::setfill('0') << objId << "_object_";
        std::string p = pfx.str();

        out << p << "speed=" << FormatFloatClean(obj.speed) << "\r\n";
        out << p << "anispeed=" << obj.aniSpeed << "\r\n";
        if (!obj.gfx.empty()) out << p << "gfx=" << JoinIntList(obj.gfx) << "\r\n";
        if (!obj.collision.empty()) out << p << "collision=" << JoinIntList(obj.collision) << "\r\n";
        if (obj.score != 0) out << p << "score=" << obj.score << "\r\n";
        for (const auto& [ek, ev] : obj.extraParams) {
            out << p << ek << "=" << ev << "\r\n";
        }
        out << "\r\n";
    }

    for (const auto& [lvlId, lvl] : cfg.levels) {
        out << "[" << lvlId << "]\r\n";
        out << "l_num_enemies=" << lvl.numEnemies << "\r\n";
        out << "l_enemies=" << JoinIntList(lvl.enemies) << "\r\n";
        out << "l_gems=" << lvl.gems << "\r\n";
        out << "l_mines=" << lvl.mines << "\r\n";
        out << "l_time=" << lvl.time << "\r\n\r\n";
    }

    out.close();
    return true;
}
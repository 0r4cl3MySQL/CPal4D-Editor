#include "QuickmaniaEncoder.h"
#include <fstream>
#include <sstream>
#include <algorithm>

static std::string JoinIntCsvQm(const std::vector<int>& vec) {
    std::ostringstream ss;
    for (size_t i = 0; i < vec.size(); ++i) {
        if (i > 0) ss << ",";
        ss << vec[i];
    }
    return ss.str();
}

static std::string JoinStrCsvQm(const std::vector<std::string>& vec) {
    std::ostringstream ss;
    for (size_t i = 0; i < vec.size(); ++i) {
        if (i > 0) ss << ",";
        ss << vec[i];
    }
    return ss.str();
}

// Resolves the relative path to Quickmania's level INI inside Exported-cdromek.res.
std::string QuickmaniaEncoder::ResolveValidatedRelativePath(
    const QuickmaniaConfig& cfg,
    const std::filesystem::path& editRoot)
{
    std::string rel = cfg.levelIniPath;
    if (rel.empty()) rel = "banditti/quickmania.ini";
    std::replace(rel.begin(), rel.end(), '\\', '/');
    if (rel.find("Exported-cdromek.res/") == 0) return rel;
    return "Exported-cdromek.res/" + rel;
}

// Serializes [global], [bonus], [points], and all [levelN] sections to outPath with CRLF line endings.
bool QuickmaniaEncoder::Encode(const QuickmaniaConfig& cfg, const std::filesystem::path& outPath) {
    try {
        if (outPath.has_parent_path()) {
            std::filesystem::create_directories(outPath.parent_path());
        }
    }
    catch (...) { return false; }

    std::ofstream out(outPath, std::ios::binary | std::ios::trunc);
    if (!out.is_open()) return false;

    out << "[global]\r\n";
    out << "levels=" << cfg.levels.size() << "\r\n\r\n";

    out << "[bonus]\r\n";
    out << "showmin=" << cfg.bonus.showMin << "\r\n";
    out << "showrnd=" << cfg.bonus.showRnd << "\r\n";
    out << "anims=" << JoinStrCsvQm(cfg.bonus.anims) << "\r\n";
    out << "weigh=" << JoinIntCsvQm(cfg.bonus.weigh) << "\r\n";
    out << "pts=" << JoinIntCsvQm(cfg.bonus.pts) << "\r\n";
    out << "extratime=" << cfg.bonus.extratime << "\r\n\r\n";

    out << "[points]\r\n";
    out << "qbonus=" << cfg.points.qbonus << "\r\n";
    out << "level=" << cfg.points.level << "\r\n";
    out << "time=" << cfg.points.time << "\r\n\r\n";

    for (const auto& [lvlId, lvl] : cfg.levels) {
        out << "[level" << lvlId << "]\r\n";
        out << "showmin=" << lvl.showMin << "\r\n";
        out << "showrnd=" << lvl.showRnd << "\r\n";
        out << "snekanis=" << JoinStrCsvQm(lvl.snekAnis) << "\r\n";
        out << "snekdeaths=" << JoinStrCsvQm(lvl.snekDeaths) << "\r\n";
        out << "snekweigh=" << JoinIntCsvQm(lvl.snekWeigh) << "\r\n";
        out << "snekkilled=" << JoinIntCsvQm(lvl.snekKilled) << "\r\n";
        out << "snekpts=" << JoinIntCsvQm(lvl.snekPts) << "\r\n";
        out << "maxsneks=" << lvl.maxSneks << "\r\n";
        out << "time=" << lvl.time << "\r\n";
        out << "snails=" << lvl.snails << "\r\n\r\n";
    }

    out.close();
    return true;
}
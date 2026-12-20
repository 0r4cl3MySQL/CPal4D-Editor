#include "TapperEncoder.h"
#include <fstream>
#include <sstream>
#include <algorithm>

static std::string JoinIntCsvTap(const std::vector<int>& vec) {
    std::ostringstream ss;
    for (size_t i = 0; i < vec.size(); ++i) {
        if (i > 0) ss << ",";
        ss << vec[i];
    }
    return ss.str();
}

static std::string ToBackslashesTap(std::string s) {
    std::replace(s.begin(), s.end(), '/', '\\');
    return s;
}

// Resolves the relative path to Tapper's level INI inside Exported-cdromek.res.
std::string TapperEncoder::ResolveValidatedRelativePath(
    const TapperConfig& cfg,
    const std::filesystem::path& editRoot)
{
    std::string rel = cfg.levelIniPath;
    if (rel.empty()) rel = "tapper/tapper.ini";
    std::replace(rel.begin(), rel.end(), '\\', '/');
    if (rel.find("Exported-cdromek.res/") == 0) return rel;
    return "Exported-cdromek.res/" + rel;
}

// Serializes Tapper [general], [npc_N], and [1]..[N] level sections to outPath with CRLF line endings.
bool TapperEncoder::Encode(const TapperConfig& cfg, const std::filesystem::path& outPath) {
    try {
        if (outPath.has_parent_path()) {
            std::filesystem::create_directories(outPath.parent_path());
        }
    }
    catch (...) { return false; }

    std::ofstream out(outPath, std::ios::binary | std::ios::trunc);
    if (!out.is_open()) return false;

    out << "[general]\r\n";
    out << "numlevels=" << cfg.levels.size() << "\r\n";
    out << "startlevel=" << cfg.startLevel << "\r\n";
    out << "numnpcs=" << cfg.npcs.size() << "\r\n";
    for (const auto& [k, v] : cfg.extraParams) {
        out << k << "=" << v << "\r\n";
    }
    out << "\r\n";

    for (const auto& [npcId, npc] : cfg.npcs) {
        out << "[npc_" << npcId << "]\r\n";
        out << "npc_gfx=" << ToBackslashesTap(npc.gfxFile) << "\r\n";
        out << "npc_tint=" << JoinIntCsvTap(npc.tint) << "\r\n";
        out << "npc_speed=" << npc.speed << "\r\n\r\n";
    }

    for (const auto& [lvlId, lvl] : cfg.levels) {
        out << "[" << lvlId << "]\r\n";
        out << "tl_back=" << ToBackslashesTap(lvl.backGfx) << "\r\n";
        out << "tl_tables=" << JoinIntCsvTap(lvl.tables) << "\r\n";
        out << "tl_npcs_types_num=" << lvl.npcsTypesNum << "\r\n";
        out << "tl_npcs_types=" << JoinIntCsvTap(lvl.npcsTypes) << "\r\n";
        out << "tl_npcs_max=" << JoinIntCsvTap(lvl.npcsMax) << "\r\n";
        out << "tl_npcs_wait=" << JoinIntCsvTap(lvl.npcsWait) << "\r\n";
        out << "tl_npcs_wait_rnd=" << JoinIntCsvTap(lvl.npcsWaitRnd) << "\r\n\r\n";
    }

    out.close();
    return true;
}
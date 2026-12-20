#include "AstroEncoder.h"
#include <fstream>
#include <algorithm>

// Finds the existing astro*.ini filename in the workspace and returns its archive-relative path.
std::string AstroEncoder::ResolveValidatedRelativePath(
    const std::string& minigameName,
    const std::filesystem::path& editRoot)
{
    std::vector<std::filesystem::path> searchDirs = {
        editRoot / "Edited" / "astro",
        editRoot / "Exported-cdromek.res" / "astro",
        editRoot / "astro"
    };

    for (const auto& dir : searchDirs) {
        if (std::filesystem::exists(dir) && std::filesystem::is_directory(dir)) {
            for (const auto& entry : std::filesystem::directory_iterator(dir)) {
                if (!entry.is_regular_file()) continue;
                std::string fname = entry.path().filename().string();
                std::string fnameLow = fname;
                std::transform(fnameLow.begin(), fnameLow.end(), fnameLow.begin(), ::tolower);
                if (fnameLow.find("astro") == 0 && entry.path().extension() == ".ini") {
                    return "Exported-cdromek.res/astro/" + fname;
                }
            }
        }
    }

    std::string fallback = minigameName.empty() ? "astro" : minigameName;
    return "Exported-cdromek.res/astro/" + fallback + ".ini";
}

// Serializes Astro [general] settings and numbered wave sections with CRLF line endings.
bool AstroEncoder::Encode(const AstroConfig& cfg, const std::filesystem::path& outPath) {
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
    out << "numlives=" << cfg.numLives << "\r\n\r\n";

    out << "en_meteor=" << cfg.enMeteor << "\r\n";
    out << "en_ufofire=" << cfg.enUfoFire << "\r\n";
    out << "en_ufo=" << cfg.enUfo << "\r\n\r\n";

    out << "sc_meteor=" << cfg.scMeteor << "\r\n";
    out << "sc_ufo=" << cfg.scUfo << "\r\n";
    out << "sc_addlive=" << cfg.scAddLive << "\r\n";
    out << "sc_bonus=" << cfg.scBonus << "\r\n";

    for (const auto& [k, v] : cfg.extraParams) {
        out << k << "=" << v << "\r\n";
    }
    out << "\r\n";

    for (const auto& [lvlId, lvl] : cfg.levels) {
        out << "[" << lvlId << "]\r\n";
        out << "bonus=" << lvl.bonus << "\r\n";
        out << "met_startnum=" << lvl.metStartNum << "\r\n";
        out << "met_startsize=" << lvl.metStartSize << "\r\n";
        out << "met_endsize=" << lvl.metEndSize << "\r\n";
        out << "met_maxcrash=" << lvl.metMaxCrash << "\r\n";
        out << "ufo_maxnum=" << lvl.ufoMaxNum << "\r\n";
        out << "ufo_probmin=" << lvl.ufoProbMin << "\r\n";
        out << "ufo_prob=" << lvl.ufoProb << "\r\n";
        out << "ufo_minagress=" << lvl.ufoMinAgress << "\r\n";
        out << "ufo_agression=" << lvl.ufoAgression << "\r\n\r\n";
    }

    out.close();
    return true;
}

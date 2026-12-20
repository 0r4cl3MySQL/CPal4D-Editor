#include "BoulderEncoder.h"
#include <fstream>
#include <sstream>
#include <iomanip>
#include <algorithm>

static std::string TrimBld(const std::string& s) {
    size_t f = s.find_first_not_of(" \t\r\n");
    if (f == std::string::npos) return "";
    size_t l = s.find_last_not_of(" \t\r\n");
    return s.substr(f, l - f + 1);
}

// Resolves the relative path to Boulder's level INI by reading the 'levelini' key from the master cdromek INI.
std::string BoulderEncoder::ResolveValidatedRelativePath(
    const std::string& minigameName,
    const std::filesystem::path& editRoot,
    const std::string& cdrIssue)
{
    std::string targetSec = minigameName;
    std::transform(targetSec.begin(), targetSec.end(), targetSec.begin(), ::tolower);
    if (targetSec.empty()) targetSec = "boulder";

    std::string expectedMaster = cdrIssue.empty() ? "cdromek.ini" : "cdromek_" + cdrIssue + ".ini";
    std::filesystem::path masterCandidates[] = {
        editRoot / "Edited" / expectedMaster,
        editRoot / "Exported-cdromek.res" / expectedMaster,
        editRoot / "Edited" / "cdromek.ini",
        editRoot / "Exported-cdromek.res" / "cdromek.ini"
    };

    std::string levelIni = "boulder/boulder.ini";
    for (const auto& p : masterCandidates) {
        if (!std::filesystem::exists(p)) continue;
        std::ifstream in(p);
        std::string line, curSec;
        while (std::getline(in, line)) {
            line = TrimBld(line);
            if (line.empty() || line[0] == ';' || line.find("//") == 0) continue;
            if (line.front() == '[' && line.back() == ']') {
                curSec = line.substr(1, line.size() - 2);
                std::transform(curSec.begin(), curSec.end(), curSec.begin(), ::tolower);
            }
            else if (curSec == targetSec) {
                size_t eq = line.find('=');
                if (eq != std::string::npos) {
                    std::string k = TrimBld(line.substr(0, eq));
                    std::transform(k.begin(), k.end(), k.begin(), ::tolower);
                    if (k == "levelini") {
                        levelIni = TrimBld(line.substr(eq + 1));
                        std::replace(levelIni.begin(), levelIni.end(), '\\', '/');
                        break;
                    }
                }
            }
        }
        break;
    }

    return "Exported-cdromek.res/" + levelIni;
}

// Serializes the Boulder [general] header and all 32x24 level grids, diamond counts, timers, and hero positions.
bool BoulderEncoder::Encode(const BoulderConfig& cfg, const std::filesystem::path& outPath) {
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
    out << "startlevel=" << (cfg.startLevel > 0 ? cfg.startLevel : 1) << "\r\n\r\n";

    for (const auto& [lvlId, lvl] : cfg.levels) {
        out << "[" << lvlId << "]\r\n";
        for (int y = 0; y < 24; ++y) {
            std::ostringstream key;
            key << "line" << std::setw(2) << std::setfill('0') << y << "=";
            out << key.str();

            const std::vector<int>* rowPtr = lvl.lines.count(y) ? &lvl.lines.at(y) : nullptr;
            for (int x = 0; x < 32; ++x) {
                int val = (rowPtr && x < (int)rowPtr->size()) ? (*rowPtr)[x] : -1;
                out << val;
                if (x < 31) out << ",";
            }
            out << "\r\n";
        }
        out << "numdiamonds=" << lvl.numDiamonds << "\r\n";
        out << "time=" << lvl.time << "\r\n";
        int hx = (lvl.heroPos.size() >= 1) ? lvl.heroPos[0] : 1;
        int hy = (lvl.heroPos.size() >= 2) ? lvl.heroPos[1] : 1;
        int hd = (lvl.heroPos.size() >= 3) ? lvl.heroPos[2] : 0;
        out << "hero=" << hx << "," << hy << "," << hd << "\r\n\r\n";
    }

    out.close();
    return true;
}
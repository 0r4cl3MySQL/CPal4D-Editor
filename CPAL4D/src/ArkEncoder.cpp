#include "ArkEncoder.h"
#include <fstream>
#include <sstream>
#include <iomanip>
#include <algorithm>

static std::string TrimArk(const std::string& s) {
    size_t f = s.find_first_not_of(" \t\r\n");
    if (f == std::string::npos) return "";
    size_t l = s.find_last_not_of(" \t\r\n");
    return s.substr(f, l - f + 1);
}

// Resolves the archive-relative INI path for the given Ark variant by checking master cdromek.ini.
std::string ArkEncoder::ResolveValidatedRelativePath(
    const std::string& minigameName,
    const std::filesystem::path& editRoot,
    const std::string& cdrIssue)
{
    std::string targetSec = minigameName;
    std::transform(targetSec.begin(), targetSec.end(), targetSec.begin(), ::tolower);
    if (targetSec.empty()) targetSec = "ark";

    std::string expectedMaster = cdrIssue.empty() ? "cdromek.ini" : "cdromek_" + cdrIssue + ".ini";
    std::filesystem::path masterCandidates[] = {
        editRoot / "Edited" / expectedMaster,
        editRoot / "Exported-cdromek.res" / expectedMaster,
        editRoot / "Edited" / "cdromek.ini",
        editRoot / "Exported-cdromek.res" / "cdromek.ini"
    };

    std::string levelIni = "ark/" + targetSec + ".ini";
    for (const auto& p : masterCandidates) {
        if (!std::filesystem::exists(p)) continue;
        std::ifstream in(p);
        std::string line, curSec;
        while (std::getline(in, line)) {
            line = TrimArk(line);
            if (line.empty() || line[0] == ';' || line.find("//") == 0) continue;
            if (line.front() == '[' && line.back() == ']') {
                curSec = line.substr(1, line.size() - 2);
                std::transform(curSec.begin(), curSec.end(), curSec.begin(), ::tolower);
            }
            else if (curSec == targetSec) {
                size_t eq = line.find('=');
                if (eq != std::string::npos) {
                    std::string k = TrimArk(line.substr(0, eq));
                    std::transform(k.begin(), k.end(), k.begin(), ::tolower);
                    if (k == "levelini") {
                        levelIni = TrimArk(line.substr(eq + 1));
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

// Serializes [general] parameters, brick/bonus tables, and 40x31 level grids with CRLF line endings.
bool ArkEncoder::Encode(const ArkConfig& cfg, const std::filesystem::path& outPath) {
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
    out << "STARTLIVES=" << cfg.startLives << "\r\n";
    out << "BALLSPEED=" << cfg.ballSpeed << "\r\n";
    out << "BALLSPEEDMAX=" << cfg.ballSpeedMax << "\r\n";
    out << "BALLSPEEDADD=" << cfg.ballSpeedAdd << "\r\n";
    out << "PLMOVESPEED=" << cfg.plMoveSpeed << "\r\n";
    out << "BONUSSPEED=" << cfg.bonusSpeed << "\r\n";
    out << "bonus_rnd=" << cfg.bonusRnd << "\r\n";
    out << "BALLRNDANGLE=" << cfg.ballRndAngle << "\r\n";
    out << "BALLRNDANGLE_BIG=" << cfg.ballRndAngleBig << "\r\n";

    if (!cfg.gdhFiles.empty()) {
        out << "gdh_files=";
        for (size_t i = 0; i < cfg.gdhFiles.size(); ++i) {
            out << cfg.gdhFiles[i];
            if (i + 1 < cfg.gdhFiles.size()) out << ",";
        }
        out << "\r\n";
    }

    for (const auto& [bId, b] : cfg.bonuses) {
        out << "bonus" << bId << "="
            << b.fileNr << "," << b.frame0 << "," << b.frames << ","
            << b.rnd << "," << b.type << "," << b.data << "\r\n";
    }
    out << "PT_BONUS=" << cfg.ptBonus << "\r\n";
    out << "PT_BALLS=" << cfg.ptBalls << "\r\n";

    for (const auto& [brId, br] : cfg.bricks) {
        out << "brick" << brId << "="
            << br.fileNr << "," << br.frame0 << "," << br.frames << ","
            << br.xsz << "," << br.ysz << "," << br.type << ","
            << br.data << "," << br.score << "\r\n";
    }

    for (const auto& [k, v] : cfg.extraParams) {
        out << k << "=" << v << "\r\n";
    }
    out << "\r\n";

    // Levels [0]..[N-1]: 40 rows (line00..line39) x 31 columns
    for (const auto& [lvlId, lvl] : cfg.levels) {
        out << "[" << lvlId << "]\r\n";
        for (int y = 0; y < 40; ++y) {
            std::ostringstream key;
            key << "line" << std::setw(2) << std::setfill('0') << y << "=";
            out << key.str();

            const std::vector<int>* rowPtr = lvl.lines.count(y) ? &lvl.lines.at(y) : nullptr;
            for (int x = 0; x < 31; ++x) {
                int val = (rowPtr && x < (int)rowPtr->size()) ? (*rowPtr)[x] : -1;
                if (val < 0) {
                    out << "-1";
                }
                else {
                    std::ostringstream cell;
                    cell << std::setw(2) << std::setfill('0') << val;
                    out << cell.str();
                }
                if (x < 30) out << ",";
            }
            out << "\r\n";
        }
        out << "\r\n";
    }

    out.close();
    return true;
}

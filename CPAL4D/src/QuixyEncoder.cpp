#include "QuixyEncoder.h"
#include <fstream>
#include <algorithm>

// Resolves the relative path to Quixy's level INI inside Exported-cdromek.res/quixy/.
std::string QuixyEncoder::ResolveValidatedRelativePath(
    const std::string& minigameName,
    const std::filesystem::path& editRoot)
{
    std::vector<std::filesystem::path> searchDirs = {
        editRoot / "Edited" / "quixy",
        editRoot / "Exported-cdromek.res" / "quixy",
        editRoot / "quixy"
    };

    for (const auto& dir : searchDirs) {
        if (std::filesystem::exists(dir) && std::filesystem::is_directory(dir)) {
            for (const auto& entry : std::filesystem::directory_iterator(dir)) {
                if (!entry.is_regular_file()) continue;
                std::string fname = entry.path().filename().string();
                std::string fnameLow = fname;
                std::transform(fnameLow.begin(), fnameLow.end(), fnameLow.begin(), ::tolower);
                if (fnameLow.find("quixy") == 0 && entry.path().extension() == ".ini") {
                    return "Exported-cdromek.res/quixy/" + fname;
                }
            }
        }
    }

    std::string fallback = minigameName.empty() ? "quixy" : minigameName;
    return "Exported-cdromek.res/quixy/" + fallback + ".ini";
}

// Serializes Quixy [general] and all level sections (enemy parameters, bonuses, obstacle blocks, and textid) with CRLF.
bool QuixyEncoder::Encode(const QuixyConfig& cfg, const std::filesystem::path& outPath) {
    try {
        if (outPath.has_parent_path()) {
            std::filesystem::create_directories(outPath.parent_path());
        }
    }
    catch (...) { return false; }

    std::ofstream out(outPath, std::ios::binary | std::ios::trunc);
    if (!out.is_open()) return false;

    out << "[general]\r\n";
    out << "NUMLEVELS=" << cfg.levels.size() << "\r\n";
    out << "STARTLEVEL=" << cfg.startLevel << "\r\n";
    if (!cfg.customBacksPath.empty()) {
        out << "backs=" << cfg.customBacksPath << "\r\n";
    }
    for (const auto& [k, v] : cfg.extraParams) {
        out << k << "=" << v << "\r\n";
    }
    out << "\r\n";

    for (const auto& [lvlId, lvl] : cfg.levels) {
        out << "[" << lvlId << "]\r\n";
        if (lvl.amountFilled > 0) {
            out << "amountfilled=" << lvl.amountFilled << "\r\n";
        }
        out << "tofill=" << lvl.toFill << "\r\n";
        out << "bonus=" << lvl.bonus << "\r\n";
        out << "back=" << lvl.back << "\r\n";
        out << "\r\n";

        out << "creat1start=" << lvl.creat1Start << "\r\n";
        out << "creat1max=" << lvl.creat1Max << "\r\n";
        out << "creat1newdelay=" << lvl.creat1NewDelay << "\r\n";
        out << "creat1speed=" << lvl.creat1Speed << "\r\n";
        out << "creat1speedadd=" << lvl.creat1SpeedAdd << "\r\n";
        out << "creat1maxspeed=" << lvl.creat1MaxSpeed << "\r\n";
        out << "creat1spdfreq=" << lvl.creat1SpdFreq << "\r\n";
        out << "creat1resizedelay=" << lvl.creat1ResizeDelay << "\r\n";
        out << "\r\n";

        out << "creat2start=" << lvl.creat2Start << "\r\n";
        out << "creat2max=" << lvl.creat2Max << "\r\n";
        out << "creat2newdelay=" << lvl.creat2NewDelay << "\r\n";
        out << "creat2speed=" << lvl.creat2Speed << "\r\n";
        out << "\r\n";

        out << "bonusstart=" << lvl.bonusStart << "\r\n";
        out << "bonusmax=" << lvl.bonusMax << "\r\n";
        out << "bonusnewdelay=" << lvl.bonusNewDelay << "\r\n";
        out << "\r\n";

        out << "numofblocks=" << lvl.blocks.size() << "\r\n";
        for (size_t b = 0; b < lvl.blocks.size(); ++b) {
            const auto& blk = lvl.blocks[b];
            out << "block" << b << "box="
                << blk.x << "," << blk.y << ","
                << (blk.x + blk.w) << "," << (blk.y + blk.h) << "\r\n";
            out << "block" << b << "bound=" << blk.bound << "\r\n";
        }

        if (lvl.textId >= 0) {
            out << "textid=" << lvl.textId << "\r\n";
        }
        out << "\r\n";
    }

    out.close();
    return true;
}
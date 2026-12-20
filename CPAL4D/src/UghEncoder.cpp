#include "UghEncoder.h"
#include <fstream>
#include <sstream>
#include <iomanip>
#include <algorithm>

static std::string TrimUgh(const std::string& s) {
    size_t f = s.find_first_not_of(" \t\r\n");
    if (f == std::string::npos) return "";
    return s.substr(f, s.find_last_not_of(" \t\r\n") - f + 1);
}

// Resolves the relative path to UGH's level INI by reading 'levelini' from the master cdromek INI.
std::string UghEncoder::ResolveValidatedRelativePath(
    const std::string& minigameName,
    const std::filesystem::path& editRoot,
    const std::string& cdrIssue)
{
    std::string targetSec = minigameName;
    std::transform(targetSec.begin(), targetSec.end(), targetSec.begin(), ::tolower);

    std::string cdrName = cdrIssue.empty() ? "cdromek.ini" : ("cdromek_" + cdrIssue + ".ini");
    std::filesystem::path cdrPath = editRoot / "Edited" / cdrName;
    if (!std::filesystem::exists(cdrPath)) cdrPath = editRoot / "Exported-cdromek.res" / cdrName;
    if (!std::filesystem::exists(cdrPath)) cdrPath = editRoot / "Exported-cdromek.res" / "cdromek.ini";

    if (std::filesystem::exists(cdrPath)) {
        std::ifstream in(cdrPath);
        std::string line, curSec;
        while (std::getline(in, line)) {
            line = TrimUgh(line);
            if (line.empty() || line[0] == ';' || line.find("//") == 0) continue;
            if (line.front() == '[' && line.back() == ']') {
                curSec = line.substr(1, line.size() - 2);
                std::transform(curSec.begin(), curSec.end(), curSec.begin(), ::tolower);
            }
            else if (curSec == targetSec) {
                size_t eq = line.find('=');
                if (eq != std::string::npos) {
                    std::string k = TrimUgh(line.substr(0, eq));
                    std::string v = TrimUgh(line.substr(eq + 1));
                    std::transform(k.begin(), k.end(), k.begin(), ::tolower);
                    if (k == "levelini" && !v.empty()) {
                        std::replace(v.begin(), v.end(), '\\', '/');
                        return "Exported-cdromek.res/" + v;
                    }
                }
            }
        }
    }

    return "Exported-cdromek.res/ugh/" + targetSec + ".ini";
}

// Serializes the UGH [general] header and all numbered cave levels (lines and properties) with CRLF line endings.
bool UghEncoder::Encode(
    const UghConfig& config,
    const std::filesystem::path& targetEditedPath)
{
    if (!targetEditedPath.parent_path().empty() && !std::filesystem::exists(targetEditedPath.parent_path())) {
        std::filesystem::create_directories(targetEditedPath.parent_path());
    }

    std::ofstream out(targetEditedPath, std::ios::binary | std::ios::trunc);
    if (!out.is_open()) return false;

    out << "[general]\r\n";
    out << "numlevels=" << config.levels.size() << "\r\n";
    out << "startlevel=" << config.startLevel << "\r\n";
    if (!config.gfxTiles.empty()) out << "gfx_tiles=" << config.gfxTiles << "\r\n";
    if (!config.gfxBack.empty())  out << "gfx_back=" << config.gfxBack << "\r\n";

    for (const auto& [lvlId, lvl] : config.levels) {
        out << "\r\n[" << lvlId << "]\r\n";
        for (size_t r = 0; r < lvl.lines.size(); ++r) {
            out << "line" << std::setw(2) << std::setfill('0') << r << "=" << lvl.lines[r] << "\r\n";
        }
        for (const auto& [k, v] : lvl.properties) {
            out << k << "=" << v << "\r\n";
        }
    }

    out.close();
    return true;
}
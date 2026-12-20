#include "PacmanEncoder.h"
#include "MinigameUtils.h"
#include <fstream>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <set>

static std::string JoinIntArray(const std::vector<int>& arr) {
    std::ostringstream oss;
    for (size_t i = 0; i < arr.size(); ++i) {
        oss << arr[i];
        if (i + 1 < arr.size()) oss << ",";
    }
    return oss.str();
}

// Resolves the relative path to the Pacman level INI inside Exported-cdromek.res.
std::string PacmanEncoder::ResolveValidatedRelativePath(
    const std::string& minigameName,
    const std::filesystem::path& editRoot,
    const std::string& cdrIssue)
{
    (void)cdrIssue;
    std::string searchName = minigameName;
    std::transform(searchName.begin(), searchName.end(), searchName.begin(), ::tolower);

    std::string iniFileName = searchName + ".ini";
    std::filesystem::path expDir = editRoot / "Exported-cdromek.res";

    if (std::filesystem::exists(expDir / "blud" / iniFileName)) {
        return "Exported-cdromek.res/blud/" + iniFileName;
    }

    if (std::filesystem::exists(expDir)) {
        for (const auto& entry : std::filesystem::recursive_directory_iterator(expDir)) {
            if (entry.is_regular_file()) {
                std::string fname = entry.path().filename().string();
                std::transform(fname.begin(), fname.end(), fname.begin(), ::tolower);
                if (fname == iniFileName) {
                    std::string rel = std::filesystem::relative(entry.path(), expDir).string();
                    std::replace(rel.begin(), rel.end(), '\\', '/');
                    return "Exported-cdromek.res/" + rel;
                }
            }
        }
    }

    return "Exported-cdromek.res/blud/" + iniFileName;
}

// Serializes the Pacman INI preserving the original [general] template and writing all level grids, creatures, and teleports.
bool PacmanEncoder::Encode(
    const PacmanConfig& config,
    const std::filesystem::path& originalIniPath,
    const std::filesystem::path& targetEditedPath)
{
    if (!targetEditedPath.parent_path().empty() && !std::filesystem::exists(targetEditedPath.parent_path())) {
        std::filesystem::create_directories(targetEditedPath.parent_path());
    }

    std::vector<std::string> generalLines;
    if (std::filesystem::exists(originalIniPath)) {
        std::ifstream in(originalIniPath);
        std::string line;
        bool inGeneral = false;
        while (std::getline(in, line)) {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            std::string trimmed = line;
            size_t f = trimmed.find_first_not_of(" \t");
            if (f != std::string::npos) trimmed = trimmed.substr(f);

            if (!trimmed.empty() && trimmed.front() == '[' && trimmed.back() == ']') {
                std::string sec = trimmed.substr(1, trimmed.size() - 2);
                std::transform(sec.begin(), sec.end(), sec.begin(), ::tolower);
                if (sec == "general") {
                    inGeneral = true;
                    generalLines.push_back(line);
                    continue;
                }
                else if (inGeneral) {
                    break;
                }
            }
            if (inGeneral) {
                size_t eq = trimmed.find('=');
                if (eq != std::string::npos && trimmed[0] != ';' && trimmed.find("//") != 0) {
                    std::string k = trimmed.substr(0, eq);
                    std::transform(k.begin(), k.end(), k.begin(), ::tolower);
                    if (k == "numlevels") { generalLines.push_back("numlevels=" + std::to_string(config.numLevels)); continue; }
                    if (k == "startlevel") { generalLines.push_back("startlevel=" + std::to_string(config.startLevel)); continue; }
                    if (k == "music") { generalLines.push_back("music=" + config.music); continue; }
                    if (k == "wallxsz") { generalLines.push_back("WALLXSZ=" + std::to_string(config.wallXSz)); continue; }
                    if (k == "wallysz") { generalLines.push_back("WALLYSZ=" + std::to_string(config.wallYSz)); continue; }
                    if (k == "creatchgtime") { generalLines.push_back("CREATCHGTIME=" + std::to_string(config.creatChgTime)); continue; }
                    if (k == "creataddtime") { generalLines.push_back("CREATADDTIME=" + std::to_string(config.creatAddTime)); continue; }
                    if (k.find("creat") == 0 && k.find("_speed") != std::string::npos) {
                        try {
                            std::string numStr = k.substr(5);
                            numStr = numStr.substr(0, numStr.find("_"));
                            int crId = std::stoi(numStr);
                            if (config.creatSpeeds.count(crId)) {
                                generalLines.push_back("creat" + std::to_string(crId) + "_speed=" + std::to_string(config.creatSpeeds.at(crId)));
                                continue;
                            }
                        }
                        catch (...) {}
                    }
                }
                generalLines.push_back(line);
            }
        }
    }

    std::ofstream out(targetEditedPath, std::ios::binary | std::ios::trunc);
    if (!out.is_open()) return false;

    if (!generalLines.empty()) {
        for (const auto& l : generalLines) out << l << "\r\n";
    }
    else {
        out << "[general]\r\n";
        out << "numlevels=" << config.numLevels << "\r\n";
        out << "startlevel=" << config.startLevel << "\r\n";
        out << "fallenable=" << config.fallEnable << "\r\n";
        out << "cursorenable=" << config.cursorEnable << "\r\n";
        if (!config.music.empty()) out << "music=" << config.music << "\r\n";
        out << "creatchgtime=" << config.creatChgTime << "\r\n";
        out << "creataddtime=" << config.creatAddTime << "\r\n";
        out << "wallxsz=" << config.wallXSz << "\r\n";
        out << "wallysz=" << config.wallYSz << "\r\n";
        out << "maingfx=" << config.mainGfx << "\r\n";
        out << "ontopgfx=" << config.ontopGfx << "\r\n";
        if (!config.backGfx.empty()) out << "backgfx=" << config.backGfx << "\r\n";
        if (!config.ontopMap.empty()) out << "gfxontop0=" << JoinIntArray(config.ontopMap) << "\r\n";
        out << "plrcrtype=" << config.plrcrType << "\r\n";
        out << "plr_alwaysmoving=" << config.plrAlwaysMoving << "\r\n";
    }

    for (const auto& [lvlId, lvl] : config.levels) {
        out << "\r\n[" << lvlId << "]\r\n";
        out << "time=" << lvl.time << "\r\n";
        out << "maxcreats=" << lvl.maxCreats << "\r\n";
        out << "numkeys=" << lvl.numKeys << "\r\n";
        out << "numcreats=" << lvl.creatures.size() << "\r\n";
        out << "plr_pos=" << lvl.plrX << "," << lvl.plrY << "\r\n";
        out << "plr_dir=" << lvl.plrDir << "\r\n";

        for (size_t c = 0; c < lvl.creatures.size(); ++c) {
            std::ostringstream pfx;
            pfx << "cr" << std::setw(2) << std::setfill('0') << c << "_";
            out << pfx.str() << "type=" << lvl.creatures[c].type << "\r\n";
            out << pfx.str() << "pos=" << lvl.creatures[c].x << "," << lvl.creatures[c].y << "\r\n";
            out << pfx.str() << "numways=" << lvl.creatures[c].numWays << "\r\n";
        }

        for (const auto& [tpIdx, target] : lvl.ontopData2) {
            out << "ontop_data2_" << tpIdx << "=" << target.first << "," << target.second << "\r\n";
        }

        for (const auto& [rowIdx, rowStr] : lvl.lines) {
            out << "line" << std::setw(2) << std::setfill('0') << rowIdx << "=" << rowStr << "\r\n";
        }

        for (const auto& [rowIdx, rowStr] : lvl.ontop) {
            out << "ontop" << std::setw(2) << std::setfill('0') << rowIdx << "=" << rowStr << "\r\n";
        }
    }

    out.close();
    return true;
}
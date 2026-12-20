#include "LocoEncoder.h"
#include "MinigameUtils.h"
#include <fstream>
#include <sstream>
#include <iomanip>
#include <algorithm>

// Resolves the relative path to Loco's level INI from the master cdromek.ini (with fallback to loco*.ini).
std::string LocoEncoder::ResolveValidatedRelativePath(
    const std::string& minigameName,
    const std::filesystem::path& editRoot,
    const std::string& cdrIssue)
{
    (void)cdrIssue;
    auto trim = [](std::string& s) {
        size_t start = s.find_first_not_of(" \t\r\n");
        if (start == std::string::npos) { s = ""; return; }
        s = s.substr(start, s.find_last_not_of(" \t\r\n") - start + 1);
        };

    std::filesystem::path iniPath = editRoot / "Edited" / "cdromek.ini";
    if (!std::filesystem::exists(iniPath)) {
        iniPath = editRoot / "Exported-cdromek.res" / "cdromek.ini";
    }

    std::string searchName = minigameName;
    std::transform(searchName.begin(), searchName.end(), searchName.begin(), ::tolower);

    std::string levelIniRel = "loco/loco.ini";
    if (!searchName.empty() && searchName.find("loco") == 0) {
        if (std::filesystem::exists(editRoot / "Exported-cdromek.res" / ("loco/" + searchName + ".ini"))) {
            levelIniRel = "loco/" + searchName + ".ini";
        }
        else if (std::filesystem::exists(editRoot / "Exported-cdromek.res" / "loco/loco2.ini")) {
            levelIniRel = "loco/loco2.ini";
        }
    }

    if (std::filesystem::exists(iniPath)) {
        std::ifstream file(iniPath);
        std::string line, currentSection;
        std::map<std::string, std::map<std::string, std::string>> iniData;
        while (std::getline(file, line)) {
            size_t commentPos = line.find("//");
            if (commentPos != std::string::npos) line = line.substr(0, commentPos);
            trim(line);
            if (line.empty() || line[0] == ';') continue;
            if (line.front() == '[' && line.back() == ']') {
                currentSection = line.substr(1, line.size() - 2);
                std::transform(currentSection.begin(), currentSection.end(), currentSection.begin(), ::tolower);
            }
            else {
                auto pos = line.find('=');
                if (pos != std::string::npos) {
                    std::string k = line.substr(0, pos);
                    std::string v = line.substr(pos + 1);
                    trim(k); trim(v);
                    std::transform(k.begin(), k.end(), k.begin(), ::tolower);
                    iniData[currentSection][k] = v;
                }
            }
        }

        std::string targetSec;
        if (iniData.count(searchName)) targetSec = searchName;
        else if (iniData.count("loco")) targetSec = "loco";
        else {
            for (const auto& [sec, kv] : iniData) {
                if (sec.find("loco") == 0 && kv.count("levelini")) {
                    targetSec = sec;
                    break;
                }
            }
        }

        if (!targetSec.empty() && iniData[targetSec].count("levelini")) {
            levelIniRel = iniData[targetSec]["levelini"];
        }
    }

    for (char& c : levelIniRel) {
        if (c == '\\') c = '/';
    }
    if (!levelIniRel.empty() && levelIniRel.front() == '/') {
        levelIniRel.erase(0, 1);
    }

    return "Exported-cdromek.res/" + levelIniRel;
}

// Serializes the Loco [general] header and all active 12x10 track level grids with CRLF line endings.
bool LocoEncoder::Encode(
    const LocoConfig& config,
    const std::filesystem::path& originalIniPath,
    const std::filesystem::path& targetEditedPath)
{
    (void)originalIniPath;
    if (!targetEditedPath.parent_path().empty() && !std::filesystem::exists(targetEditedPath.parent_path())) {
        std::filesystem::create_directories(targetEditedPath.parent_path());
    }

    std::ofstream out(targetEditedPath, std::ios::binary | std::ios::trunc);
    if (!out.is_open()) return false;

    out << "[general]\r\n";
    out << "numlevels=" << config.numLevels << "\r\n";
    out << "startlevel=" << config.startLevel << "\r\n";
    for (const auto& [k, v] : config.extraParams) {
        if (k != "numlevels" && k != "startlevel") {
            out << k << "=" << v << "\r\n";
        }
    }

    for (const auto& [lvlId, lvl] : config.levels) {
        if (lvlId > config.numLevels) continue;

        out << "\r\n[" << lvlId << "]\r\n";
        out << "time=" << lvl.timeMs << "\r\n";

        for (int r = 0; r < 10; ++r) {
            out << "line" << std::setw(2) << std::setfill('0') << r << "=";
            for (int c = 0; c < 12; ++c) {
                int val = std::clamp(lvl.grid[r][c], 0, 99);
                out << std::setw(2) << std::setfill('0') << val;
                if (c < 11) out << ",";
            }
            out << "\r\n";
        }
    }

    out.close();
    return true;
}
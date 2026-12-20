#include "AtomixEncoder.h"
#include "MinigameUtils.h"
#include <fstream>
#include <sstream>
#include <iomanip>
#include <algorithm>

// Resolves the archive-relative INI path for Atomix via cdromek.ini.
std::string AtomixEncoder::ResolveValidatedRelativePath(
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

    std::string levelIniRel = "atomix/atomix.ini";
    if (!searchName.empty() && searchName.find("atomix") == 0) {
        if (std::filesystem::exists(editRoot / "Exported-cdromek.res" / ("atomix/" + searchName + ".ini"))) {
            levelIniRel = "atomix/" + searchName + ".ini";
        }
    }

    if (std::filesystem::exists(iniPath)) {
        std::ifstream file(iniPath);
        std::string line, currentSection;
        std::map<std::string, std::map<std::string, std::string>> iniData;
        while (std::getline(file, line)) {
            trim(line);
            if (line.empty() || line[0] == ';' || line.find("//") == 0) continue;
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
        std::string targetSec = "";
        if (iniData.count(searchName)) targetSec = searchName;
        else if (iniData.count("atomix")) targetSec = "atomix";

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

// Serializes Atomix [general] settings, 24x32 level boards, atom definitions, and 4x9 solution matrices.
bool AtomixEncoder::Encode(
    const AtomixConfig& config,
    const std::filesystem::path& originalIniPath,
    const std::filesystem::path& targetEditedPath)
{
    (void)originalIniPath;
    if (!targetEditedPath.parent_path().empty() && !std::filesystem::exists(targetEditedPath.parent_path())) {
        std::filesystem::create_directories(targetEditedPath.parent_path());
    }

    std::ofstream out(targetEditedPath, std::ios::binary | std::ios::trunc);
    if (!out.is_open()) return false;

    int maxLevelId = config.numLevels;
    for (const auto& [lvlId, lvl] : config.levels) {
        if (lvlId > maxLevelId && lvl.mname != "-1" && !lvl.molecules.empty()) {
            maxLevelId = lvlId;
        }
    }

    out << "[general]\r\n";
    out << "numlevels=" << config.numLevels << "\r\n";
    out << "startlevel=" << config.startLevel << "\r\n";
    for (const auto& [k, v] : config.extraParams) {
        if (k != "numlevels" && k != "startlevel") {
            out << k << "=" << v << "\r\n";
        }
    }

    for (const auto& [lvlId, lvl] : config.levels) {
        out << "[" << lvlId << "]\r\n";
        out << "mname=" << (lvl.mname.empty() ? "-1" : lvl.mname) << "\r\n";

        for (int r = 0; r < 24; ++r) {
            out << "line" << std::setw(2) << std::setfill('0') << r << "=";
            std::vector<int> row(32, 0);
            if (lvl.lines.count(r)) {
                const auto& src = lvl.lines.at(r);
                for (size_t c = 0; c < 32 && c < src.size(); ++c) {
                    row[c] = src[c];
                }
            }
            for (int c = 0; c < 32; ++c) {
                out << row[c] << (c + 1 < 32 ? "," : "");
            }
            out << "\r\n";
        }

        int numAtoms = (int)lvl.molecules.size();
        out << "numatoms=" << numAtoms << "\r\n";

        // 1. Atom definitions (molXX_name, molXX_typ, molXX_startpos)
        for (int i = 0; i < numAtoms; ++i) {
            const auto& mol = lvl.molecules[i];
            std::ostringstream pfx;
            pfx << "mol" << std::setw(2) << std::setfill('0') << i;
            out << pfx.str() << "_name=" << (mol.name.empty() ? "H" : mol.name) << "\r\n";
            out << pfx.str() << "_typ=" << mol.type << "\r\n";
            out << pfx.str() << "_startpos=" << mol.x << "," << mol.y << "\r\n";
        }

        // 2. 4x9 target solution matrix (mol00..mol03)
        for (int r = 0; r < 4; ++r) {
            std::ostringstream pfx;
            pfx << "mol" << std::setw(2) << std::setfill('0') << r;
            out << pfx.str() << "=";

            for (int c = 0; c < 9; ++c) {
                int v = lvl.solutionGrid[r][c];
                if (v < 0) {
                    out << "-1";
                }
                else {
                    out << std::setw(2) << std::setfill('0') << v;
                }
                if (c + 1 < 9) out << ",";
            }
            out << "\r\n";
        }
    }

    out.close();
    return true;
}

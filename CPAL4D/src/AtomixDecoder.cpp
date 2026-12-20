#include "AtomixDecoder.h"
#include "MinigameUtils.h"
#include <fstream>
#include <sstream>
#include <algorithm>

// Resolves the Atomix level INI via cdromek.ini, decodes all puzzle boards, atom definitions,
// 4x9 solution matrices, and initializes calibrated per-atom label offsets.
AtomixConfig AtomixDecoder::Decode(const std::string& minigameName, const std::filesystem::path& editRoot) {
    AtomixConfig config;
    std::filesystem::path iniPath = editRoot / "Edited" / "cdromek.ini";
    if (!std::filesystem::exists(iniPath)) iniPath = editRoot / "Exported-cdromek.res" / "cdromek.ini";
    if (!std::filesystem::exists(iniPath)) iniPath = editRoot / "cdromek.ini";

    auto trim = [](std::string& s) {
        size_t start = s.find_first_not_of(" \t\r\n");
        if (start == std::string::npos) { s = ""; return; }
        s = s.substr(start, s.find_last_not_of(" \t\r\n") - start + 1);
        };

    std::map<std::string, std::map<std::string, std::string>> iniData;
    std::string line, currentSection;

    if (std::filesystem::exists(iniPath)) {
        std::ifstream file(iniPath);
        while (std::getline(file, line)) {
            trim(line);
            if (line.empty() || line[0] == ';') continue;

            if (line.front() == '[' && line.back() == ']') {
                currentSection = line.substr(1, line.size() - 2);
                std::transform(currentSection.begin(), currentSection.end(), currentSection.begin(), ::tolower);
            }
            else {
                auto pos = line.find('=');
                if (pos != std::string::npos) {
                    std::string key = line.substr(0, pos);
                    std::string val = line.substr(pos + 1);
                    trim(key); trim(val);
                    std::transform(key.begin(), key.end(), key.begin(), ::tolower);
                    iniData[currentSection][key] = val;
                }
            }
        }
    }

    std::string targetSection = "";
    std::string searchName = minigameName;
    std::transform(searchName.begin(), searchName.end(), searchName.begin(), ::tolower);

    if (iniData.count(searchName)) targetSection = searchName;
    else if (iniData.count("atomix")) targetSection = "atomix";

    std::string levelIniRel = "atomix/" + minigameName + ".ini";
    if (!targetSection.empty() && iniData[targetSection].count("levelini")) {
        levelIniRel = iniData[targetSection]["levelini"];
    }
    for (char& c : levelIniRel) if (c == '\\') c = '/';

    std::filesystem::path aPath = ResolveRomAssetPath(levelIniRel, editRoot);
    if (!std::filesystem::exists(aPath)) {
        aPath = ResolveRomAssetPath("atomix/atomix.ini", editRoot);
    }
    if (!std::filesystem::exists(aPath)) return config;

    config.isAtomix = true;
    std::ifstream aFile(aPath);
    iniData.clear();
    currentSection = "";

    while (std::getline(aFile, line)) {
        trim(line);
        if (line.empty() || line[0] == ';') continue;
        if (line.front() == '[' && line.back() == ']') {
            currentSection = line.substr(1, line.size() - 2);
            std::transform(currentSection.begin(), currentSection.end(), currentSection.begin(), ::tolower);
        }
        else {
            auto pos = line.find('=');
            if (pos != std::string::npos) {
                std::string key = line.substr(0, pos);
                std::string val = line.substr(pos + 1);
                auto commentPos = val.find(';');
                if (commentPos != std::string::npos) val = val.substr(0, commentPos);
                trim(key); trim(val);
                std::transform(key.begin(), key.end(), key.begin(), ::tolower);
                iniData[currentSection][key] = val;
            }
        }
    }

    if (iniData.count("general")) {
        const auto& gen = iniData["general"];
        if (gen.count("numlevels")) config.numLevels = std::stoi(gen.at("numlevels"));
        if (gen.count("startlevel")) config.startLevel = std::stoi(gen.at("startlevel"));
        for (const auto& [k, v] : gen) {
            if (k != "numlevels" && k != "startlevel") config.extraParams[k] = v;
        }
    }

    for (int i = 0; i <= std::max(20, config.numLevels); ++i) {
        std::string sec = std::to_string(i);
        if (!iniData.count(sec)) continue;

        AtomixLevel lvl;
        const auto& lData = iniData[sec];

        if (lData.count("mname")) lvl.mname = lData.at("mname");

        for (const auto& [k, v] : lData) {
            if (k.substr(0, 4) == "line") {
                int lineIdx = std::stoi(k.substr(4));
                std::vector<int> row;
                std::stringstream ss(v);
                std::string token;
                while (std::getline(ss, token, ',')) {
                    trim(token);
                    if (!token.empty()) row.push_back(std::stoi(token));
                }
                lvl.lines[lineIdx] = row;
            }
        }

        // Parse all 4 rows of the 4x9 target solution matrix (mol00..mol03)
        for (int r = 0; r < 4; ++r) {
            std::string pfx = std::string("mol0") + std::to_string(r);
            if (lData.count(pfx)) {
                std::stringstream ss(lData.at(pfx));
                std::string t;
                int c = 0;
                while (std::getline(ss, t, ',') && c < 9) {
                    trim(t);
                    if (!t.empty()) {
                        try { lvl.solutionGrid[r][c] = std::stoi(t); }
                        catch (...) { lvl.solutionGrid[r][c] = -1; }
                        c++;
                    }
                }
            }
        }

        int numAtoms = lData.count("numatoms") ? std::stoi(lData.at("numatoms")) : 0;
        for (int k = 0; k < numAtoms; ++k) {
            std::string pfx = std::string("mol") + (k < 10 ? "0" : "") + std::to_string(k);
            if (lData.count(pfx + "_typ")) {
                AtomixMolecule mol;
                mol.type = std::stoi(lData.at(pfx + "_typ"));
                if (lData.count(pfx + "_name")) mol.name = lData.at(pfx + "_name");

                if (lData.count(pfx + "_startpos")) {
                    std::stringstream ss(lData.at(pfx + "_startpos"));
                    std::string t;
                    if (std::getline(ss, t, ',')) mol.x = std::stoi(t);
                    if (std::getline(ss, t, ',')) mol.y = std::stoi(t);
                }

                if (k < 4) {
                    mol.connections.assign(lvl.solutionGrid[k], lvl.solutionGrid[k] + 9);
                }
                lvl.molecules.push_back(mol);
            }
        }
        config.levels[i] = lvl;
    }

    // Calibrated element-symbol text offsets for atom GFX frames 9..31
    for (int id = 9; id <= 31; ++id) {
        config.textOffsets[id] = wxRealPoint(0.0, 0.0);
    }
    config.textOffsets[9] = wxRealPoint(0.25, 0.25);
    config.textOffsets[10] = wxRealPoint(0.25, 0.25);
    config.textOffsets[11] = wxRealPoint(0.0, 0.0);
    config.textOffsets[12] = wxRealPoint(0.4, -1.5);
    config.textOffsets[13] = wxRealPoint(0.0, 0.0);
    config.textOffsets[14] = wxRealPoint(0.4, 0.9);
    config.textOffsets[15] = wxRealPoint(0.4, 0.9);
    config.textOffsets[16] = wxRealPoint(0.4, 0.0);
    config.textOffsets[17] = wxRealPoint(3.65, -1.5);
    config.textOffsets[18] = wxRealPoint(-1.0, -2.0);
    config.textOffsets[19] = wxRealPoint(2.0, -2.2);
    config.textOffsets[20] = wxRealPoint(2.5, 0.5);
    config.textOffsets[21] = wxRealPoint(2.5, 0.0);
    config.textOffsets[22] = wxRealPoint(-0.5, 1.1);
    config.textOffsets[23] = wxRealPoint(-0.8, -2.5);
    config.textOffsets[24] = wxRealPoint(2.9, -2.5);
    config.textOffsets[25] = wxRealPoint(4.5, -3.5);
    config.textOffsets[26] = wxRealPoint(0.5, 0.0);
    config.textOffsets[27] = wxRealPoint(-0.75, -1.25);
    config.textOffsets[28] = wxRealPoint(3.25, -2.0);
    config.textOffsets[29] = wxRealPoint(0.5, -2.0);
    config.textOffsets[30] = wxRealPoint(0.5, 1.0);
    config.textOffsets[31] = wxRealPoint(0.0, 0.0);

    return config;
}

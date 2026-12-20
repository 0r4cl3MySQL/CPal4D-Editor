#include "LocoDecoder.h"
#include "MinigameUtils.h"
#include <fstream>
#include <sstream>
#include <iomanip>
#include <algorithm>

static std::string TrimString(const std::string& str) {
    size_t first = str.find_first_not_of(" \t\r\n\v");
    if (std::string::npos == first) return "";
    size_t last = str.find_last_not_of(" \t\r\n\v");
    return str.substr(first, (last - first + 1));
}

static std::map<std::string, std::map<std::string, std::string>> ParseIni(const std::filesystem::path& path) {
    std::map<std::string, std::map<std::string, std::string>> iniData;
    std::ifstream file(path);
    if (!file.is_open()) return iniData;

    std::string line, currentSection;
    while (std::getline(file, line)) {
        size_t commentPos = line.find("//");
        if (commentPos != std::string::npos) line = line.substr(0, commentPos);

        line = TrimString(line);
        if (line.empty() || line[0] == ';') continue;

        if (line.front() == '[' && line.back() == ']') {
            currentSection = line.substr(1, line.size() - 2);
            std::transform(currentSection.begin(), currentSection.end(), currentSection.begin(), ::tolower);
        }
        else {
            size_t eqPos = line.find('=');
            if (eqPos != std::string::npos) {
                std::string key = TrimString(line.substr(0, eqPos));
                std::string val = TrimString(line.substr(eqPos + 1));
                if (!val.empty() && val.front() == '"') val.erase(0, 1);
                if (!val.empty() && val.back() == '"') val.pop_back();
                std::transform(key.begin(), key.end(), key.begin(), ::tolower);
                iniData[currentSection][key] = val;
            }
        }
    }
    return iniData;
}

static std::string RebuildLocoLineString(const int row[12]) {
    std::ostringstream oss;
    for (int c = 0; c < 12; ++c) {
        oss << std::setw(2) << std::setfill('0') << std::clamp(row[c], 0, 99);
        if (c < 11) oss << ",";
    }
    return oss.str();
}

// Parses Loco minigame metadata from the master INI and decodes all 12x10 track grids from its level INI.
LocoConfig LocoDecoder::Decode(const std::filesystem::path& romFile, const std::filesystem::path& editRoot, const std::string& cdrIssue) {
    LocoConfig config;

    std::string romName = romFile.stem().string();
    std::transform(romName.begin(), romName.end(), romName.begin(), ::tolower);

    if (romName.find("loco") != 0) return config;

    // 1. Load master cdromek INI (Edited/ takes priority)
    std::filesystem::path masterIni = editRoot / "Edited" / "cdromek.ini";
    if (!std::filesystem::exists(masterIni)) {
        std::string expectedName = cdrIssue.empty() ? "cdromek.ini" : "cdromek_" + cdrIssue + ".ini";
        masterIni = ResolveRomAssetPath(expectedName, editRoot);
        if (!std::filesystem::exists(masterIni)) {
            masterIni = ResolveRomAssetPath("cdromek.ini", editRoot);
        }
    }

    std::map<std::string, std::map<std::string, std::string>> masterData;
    if (std::filesystem::exists(masterIni)) {
        masterData = ParseIni(masterIni);
    }

    // 2. Locate [loco*] section
    std::string targetSection;
    if (masterData.count(romName)) {
        targetSection = romName;
    }
    else {
        for (const auto& pair : masterData) {
            if (pair.first.find("loco") == 0 && pair.first.find("edit") == std::string::npos && pair.first.find("_ed") == std::string::npos) {
                targetSection = pair.first;
                break;
            }
        }
        if (targetSection.empty()) {
            for (const auto& pair : masterData) {
                if (pair.first.find("loco") == 0) {
                    targetSection = pair.first;
                    break;
                }
            }
        }
    }

    if (!targetSection.empty()) {
        config.sectionName = targetSection;
        if (masterData[targetSection].count("levelini")) config.levelIniPath = masterData[targetSection]["levelini"];
        if (masterData[targetSection].count("medalsafter")) config.medalsAfter = masterData[targetSection]["medalsafter"];
        if (masterData[targetSection].count("edit")) {
            try { config.editMode = std::stoi(masterData[targetSection]["edit"]); }
            catch (...) { config.editMode = 0; }
        }
    }
    else {
        config.sectionName = romName;
    }

    // 3. Resolve level INI path
    std::filesystem::path levelIni;
    if (!config.levelIniPath.empty()) {
        std::string cleanRel = config.levelIniPath;
        std::replace(cleanRel.begin(), cleanRel.end(), '\\', '/');
        levelIni = ResolveRomAssetPath(cleanRel, editRoot);
    }

    if (levelIni.empty() || !std::filesystem::exists(levelIni)) {
        std::vector<std::string> candidates = {
            "loco/" + romName + ".ini",
            romName + "/" + romName + ".ini",
            "loco/loco.ini",
            "loco/loco2.ini"
        };
        for (const auto& cand : candidates) {
            levelIni = ResolveRomAssetPath(cand, editRoot);
            if (std::filesystem::exists(levelIni)) {
                if (config.levelIniPath.empty()) config.levelIniPath = cand;
                break;
            }
        }
    }

    if (levelIni.empty() || !std::filesystem::exists(levelIni)) return config;

    config.isLoco = true;
    auto levelData = ParseIni(levelIni);

    if (levelData.count("general")) {
        const auto& gen = levelData["general"];
        if (gen.count("numlevels")) {
            try { config.numLevels = std::stoi(gen.at("numlevels")); }
            catch (...) { config.numLevels = 15; }
        }
        if (gen.count("startlevel")) {
            try { config.startLevel = std::stoi(gen.at("startlevel")); }
            catch (...) { config.startLevel = 1; }
        }
        for (const auto& [k, v] : gen) {
            if (k != "numlevels" && k != "startlevel") config.extraParams[k] = v;
        }
    }

    int maxScan = std::max(20, config.numLevels);
    for (int i = 1; i <= maxScan; ++i) {
        std::string sec = std::to_string(i);
        if (!levelData.count(sec)) continue;

        LocoLevel lvl;
        lvl.id = i;
        if (levelData[sec].count("time")) {
            try { lvl.timeMs = std::stoi(levelData[sec]["time"]); }
            catch (...) { lvl.timeMs = 0; }
        }

        lvl.lines.clear();
        for (int r = 0; r < 10; ++r) {
            std::string lineKey = "line0" + std::to_string(r);
            for (int c = 0; c < 12; ++c) lvl.grid[r][c] = 8;

            if (levelData[sec].count(lineKey)) {
                std::stringstream ss(levelData[sec][lineKey]);
                std::string tok;
                int c = 0;
                while (std::getline(ss, tok, ',') && c < 12) {
                    tok = TrimString(tok);
                    if (!tok.empty()) {
                        try { lvl.grid[r][c] = std::stoi(tok); }
                        catch (...) { lvl.grid[r][c] = 0; }
                    }
                    c++;
                }
            }
            lvl.lines.push_back(RebuildLocoLineString(lvl.grid[r]));
        }

        // Skip empty template sections beyond numLevels (e.g., [16]..[20] filled with zeros)
        if (i > config.numLevels) {
            bool allZero = (lvl.timeMs == 0);
            for (int r = 0; r < 10 && allZero; ++r) {
                for (int c = 0; c < 12; ++c) {
                    if (lvl.grid[r][c] != 0) { allZero = false; break; }
                }
            }
            if (allZero) continue;
        }

        config.levels[i] = lvl;
    }

    return config;
}
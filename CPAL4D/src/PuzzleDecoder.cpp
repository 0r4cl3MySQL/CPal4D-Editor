#include "PuzzleDecoder.h"
#include <fstream>
#include <algorithm>
#include <sstream>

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

// Parses Puzzle / Skládačka definitions (defs, picgfx, video, boxN cut rects) from the master cdromek INI.
PuzzleConfig PuzzleDecoder::Decode(const std::filesystem::path& romFile, const std::filesystem::path& editRoot, const std::string& cdrIssue) {
    PuzzleConfig config;

    std::string romName = romFile.stem().string();
    std::transform(romName.begin(), romName.end(), romName.begin(), ::tolower);

    // Require ROM name to start with "puzzle" or "skladacka" (excludes adventure rooms like cdr_40_posilka_puzzle)
    if (romName.find("puzzle") != 0 && romName.find("skladacka") != 0) return config;

    std::filesystem::path masterIni;
    std::map<std::string, std::map<std::string, std::string>> masterData;

    std::string expectedName = cdrIssue.empty() ? "cdromek.ini" : "cdromek_" + cdrIssue + ".ini";
    std::filesystem::path pathsToTry[] = {
        editRoot / "Edited" / expectedName,
        editRoot / "Edited" / "cdromek.ini",
        editRoot / expectedName,
        editRoot / "Exported-cdromek.res" / expectedName
    };
    for (const auto& p : pathsToTry) {
        if (std::filesystem::exists(p)) { masterIni = p; break; }
    }

    if (!masterIni.empty()) {
        masterData = ParseIni(masterIni);
    }
    else {
        std::filesystem::path fallbackPath1 = editRoot / "cdromek.ini";
        std::filesystem::path fallbackPath2 = editRoot / "Exported-cdromek.res" / "cdromek.ini";

        std::filesystem::path foundFallback;
        if (std::filesystem::exists(fallbackPath1)) foundFallback = fallbackPath1;
        else if (std::filesystem::exists(fallbackPath2)) foundFallback = fallbackPath2;

        if (!foundFallback.empty()) {
            auto tempData = ParseIni(foundFallback);
            if (tempData.count("global") && tempData["global"].count("cdrissue")) {
                if (tempData["global"]["cdrissue"] == cdrIssue) {
                    masterIni = foundFallback;
                    masterData = tempData;
                }
            }
        }
    }

    if (masterIni.empty() || masterData.empty()) return config;

    std::string targetSection;
    if (masterData.count(romName) && masterData[romName].count("defs")) {
        targetSection = romName;
    }
    else {
        for (const auto& pair : masterData) {
            if ((pair.first.find("puzzle") == 0 || pair.first.find("skladacka") == 0) && pair.second.count("defs")) {
                targetSection = pair.first;
                break;
            }
        }
    }

    if (targetSection.empty()) return config;

    std::stringstream ss(masterData[targetSection]["defs"]);
    std::string defItem;
    while (std::getline(ss, defItem, ',')) {
        defItem = TrimString(defItem);
        std::transform(defItem.begin(), defItem.end(), defItem.begin(), ::tolower);

        if (masterData.count(defItem)) {
            PuzzleLevel level;
            level.name = defItem;
            if (masterData[defItem].count("picgfx")) level.picgfx = masterData[defItem]["picgfx"];
            if (masterData[defItem].count("picframe")) level.picframe = std::stoi(masterData[defItem]["picframe"]);
            if (masterData[defItem].count("video")) level.video = masterData[defItem]["video"];

            int boxIdx = 1;
            while (true) {
                std::string boxKey = "box" + std::to_string(boxIdx);
                if (!masterData[defItem].count(boxKey)) break;

                std::string coords = masterData[defItem][boxKey];
                std::replace(coords.begin(), coords.end(), ',', ' ');
                std::stringstream coordStream(coords);

                PuzzleBox box;
                if (coordStream >> box.x1 >> box.y1 >> box.x2 >> box.y2) {
                    level.boxes.push_back(box);
                }
                boxIdx++;
            }
            config.levels.push_back(level);
        }
    }

    // Validate that at least one level has cut boxes and references a puzzle/skladacka GFX path
    bool isGenuinePuzzle = false;
    for (const auto& lvl : config.levels) {
        std::string picPath = lvl.picgfx;
        std::transform(picPath.begin(), picPath.end(), picPath.begin(), ::tolower);

        if (!lvl.boxes.empty() && (picPath.find("puzzle") != std::string::npos || picPath.find("skladacka") != std::string::npos)) {
            isGenuinePuzzle = true;
            break;
        }
    }

    if (isGenuinePuzzle) {
        config.isPuzzle = true;
        config.masterIniPath = masterIni;
        config.sectionName = targetSection;
    }
    else {
        config.levels.clear();
        config.isPuzzle = false;
    }

    return config;
}
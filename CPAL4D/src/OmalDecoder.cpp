#include "OmalDecoder.h"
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

// Parses Omalovánky ([omal] defs list and each referenced picture's GFX, frame, sound, and color palette) from the master INI.
OmalConfig OmalDecoder::Decode(const std::filesystem::path& romFile, const std::filesystem::path& editRoot, const std::string& cdrIssue) {
    OmalConfig config;

    std::string romName = romFile.stem().string();
    std::transform(romName.begin(), romName.end(), romName.begin(), ::tolower);

    if (romName.find("omal") != 0) return config;

    std::filesystem::path masterIni;
    std::map<std::string, std::map<std::string, std::string>> masterData;

    std::string expectedName = cdrIssue.empty() ? "cdromek.ini" : "cdromek_" + cdrIssue + ".ini";
    std::filesystem::path tryEdited1 = editRoot / "Edited" / expectedName;
    std::filesystem::path tryEdited2 = editRoot / "Edited" / "cdromek.ini";
    std::filesystem::path tryPath1 = editRoot / expectedName;
    std::filesystem::path tryPath2 = editRoot / "Exported-cdromek.res" / expectedName;

    if (std::filesystem::exists(tryEdited1)) masterIni = tryEdited1;
    else if (std::filesystem::exists(tryEdited2)) masterIni = tryEdited2;
    else if (std::filesystem::exists(tryPath1)) masterIni = tryPath1;
    else if (std::filesystem::exists(tryPath2)) masterIni = tryPath2;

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
            if (pair.first.find("omal") == 0 && pair.second.count("defs")) {
                targetSection = pair.first;
                break;
            }
        }
    }

    if (targetSection.empty()) return config;

    config.isOmal = true;
    config.masterIniPath = masterIni;
    config.sectionName = targetSection;

    std::stringstream ss(masterData[targetSection]["defs"]);
    std::string defItem;
    while (std::getline(ss, defItem, ',')) {
        defItem = TrimString(defItem);
        std::transform(defItem.begin(), defItem.end(), defItem.begin(), ::tolower);

        if (masterData.count(defItem)) {
            OmalLevel level;
            level.name = defItem;

            if (masterData[defItem].count("picgfx")) level.picgfx = masterData[defItem]["picgfx"];
            if (masterData[defItem].count("picframe")) level.picframe = std::stoi(masterData[defItem]["picframe"]);
            if (masterData[defItem].count("sound")) level.sound = masterData[defItem]["sound"];

            if (masterData[defItem].count("colors")) {
                std::stringstream colorStream(masterData[defItem]["colors"]);
                std::string colorItem;
                while (std::getline(colorStream, colorItem, ',')) {
                    if (!colorItem.empty()) {
                        try { level.colors.push_back(std::stoi(TrimString(colorItem))); }
                        catch (...) {}
                    }
                }
            }
            config.levels.push_back(level);
        }
    }

    for (const auto& [key, val] : masterData[targetSection]) {
        if (key != "defs") config.extraParams[key] = val;
    }

    return config;
}
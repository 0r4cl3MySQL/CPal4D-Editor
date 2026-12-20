#include "UghDecoder.h"
#include <fstream>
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
                // Split on the first '=' so '=' characters inside map rows are preserved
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

// Parses UGH (Ponorka) configuration and all numbered cave levels from its level INI, with default GFX fallbacks.
UghConfig UghDecoder::Decode(const std::filesystem::path& romFile, const std::filesystem::path& editRoot, const std::string& cdrIssue) {
    UghConfig config;

    std::string romName = romFile.stem().string();
    std::transform(romName.begin(), romName.end(), romName.begin(), ::tolower);

    if (romName.find("ugh") != 0) return config;

    std::filesystem::path masterIni;
    std::map<std::string, std::map<std::string, std::string>> masterData;

    std::string expectedName = cdrIssue.empty() ? "cdromek.ini" : "cdromek_" + cdrIssue + ".ini";
    std::filesystem::path tryPath1 = editRoot / expectedName;
    std::filesystem::path tryPath2 = editRoot / "Exported-cdromek.res" / expectedName;

    if (std::filesystem::exists(tryPath1)) masterIni = tryPath1;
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
    if (masterData.count(romName)) {
        targetSection = romName;
    }
    else {
        for (const auto& pair : masterData) {
            if (pair.first.find("ugh") == 0) {
                targetSection = pair.first;
                break;
            }
        }
    }

    if (targetSection.empty()) return config;

    config.isUgh = true;
    std::string levelIniStr;
    if (masterData[targetSection].count("levelini")) {
        levelIniStr = masterData[targetSection]["levelini"];
        std::replace(levelIniStr.begin(), levelIniStr.end(), '\\', '/');
    }
    else {
        levelIniStr = "ugh/" + romName + ".ini";
    }

    std::filesystem::path levelIni = editRoot / "Edited" / levelIniStr;
    if (!std::filesystem::exists(levelIni)) levelIni = editRoot / "Exported-cdromek.res" / levelIniStr;
    if (!std::filesystem::exists(levelIni)) levelIni = editRoot / levelIniStr;
    if (!std::filesystem::exists(levelIni)) levelIni = editRoot / "Exported-cdromek.res" / "ugh" / "ugh.ini";

    if (!std::filesystem::exists(levelIni)) {
        config.isUgh = false;
        return config;
    }

    auto levelData = ParseIni(levelIni);

    if (levelData.count("general")) {
        if (levelData["general"].count("numlevels")) config.numLevels = std::stoi(levelData["general"]["numlevels"]);
        if (levelData["general"].count("startlevel")) config.startLevel = std::stoi(levelData["general"]["startlevel"]);

        if (levelData["general"].count("gfx_tiles")) {
            config.gfxTiles = levelData["general"]["gfx_tiles"];
        }
        else {
            config.gfxTiles = "ugh\\tiles.gfx";
            config.isGuessedTiles = true;
        }

        if (levelData["general"].count("gfx_back")) {
            config.gfxBack = levelData["general"]["gfx_back"];
        }
        else {
            config.gfxBack = "ugh\\back.gfx";
            config.isGuessedBack = true;
        }
    }

    for (const auto& pair : levelData) {
        if (pair.first == "general") continue;

        try {
            int levelId = std::stoi(pair.first);
            UghLevel lvl;
            lvl.id = levelId;

            for (const auto& propPair : pair.second) {
                if (propPair.first.find("line") == 0) lvl.lines.push_back(propPair.second);
                else lvl.properties[propPair.first] = propPair.second;
            }
            config.levels[levelId] = lvl;
        }
        catch (...) {}
    }

    return config;
}
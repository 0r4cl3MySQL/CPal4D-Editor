#include "MemorizeDecoder.h"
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

// Parses Memorize (Pamatovák) settings (medalsafter, card GFX) from the master cdromek INI and populates the default 12-card layout.
MemorizeConfig MemorizeDecoder::Decode(const std::filesystem::path& romFile, const std::filesystem::path& editRoot, const std::string& cdrIssue) {
    MemorizeConfig config;

    std::string romName = romFile.stem().string();
    std::transform(romName.begin(), romName.end(), romName.begin(), ::tolower);

    if (romName.find("mem") != 0 && romName.find("pexeso") == std::string::npos) return config;

    std::filesystem::path masterIni;
    std::map<std::string, std::map<std::string, std::string>> masterData;

    std::string expectedName = cdrIssue.empty() ? "cdromek.ini" : "cdromek_" + cdrIssue + ".ini";
    std::filesystem::path candidates[] = {
        editRoot / "Edited" / expectedName,
        editRoot / "Edited" / "cdromek.ini",
        editRoot / expectedName,
        editRoot / "Exported-cdromek.res" / expectedName,
        editRoot / "cdromek.ini",
        editRoot / "Exported-cdromek.res" / "cdromek.ini"
    };
    for (const auto& p : candidates) {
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
    if (masterData.count(romName)) {
        targetSection = romName;
    }
    else {
        for (const auto& pair : masterData) {
            if (pair.first.find("mem") == 0) {
                targetSection = pair.first;
                break;
            }
        }
    }

    if (targetSection.empty()) return config;

    config.isMemorize = true;
    if (masterData[targetSection].count("medalsafter")) config.medalsAfter = masterData[targetSection]["medalsafter"];
    if (masterData[targetSection].count("gfx")) config.cardGfx = masterData[targetSection]["gfx"];

    // Default 12-card index mapping
    config.cardMapping[0] = 7;
    config.cardMapping[1] = 5;
    config.cardMapping[2] = 6;
    config.cardMapping[3] = 1;
    config.cardMapping[4] = 0;
    config.cardMapping[5] = 3;
    config.cardMapping[6] = 2;
    config.cardMapping[7] = 11;
    config.cardMapping[8] = 4;
    config.cardMapping[9] = 9;
    config.cardMapping[10] = 8;
    config.cardMapping[11] = 10;

    return config;
}
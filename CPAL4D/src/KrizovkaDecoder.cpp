#include "KrizovkaDecoder.h"
#include <fstream>
#include <sstream>
#include <algorithm>
#include "MinigameUtils.h"

static std::vector<int> ParseIntList(const std::string& str) {
    std::vector<int> res;
    std::stringstream ss(str);
    std::string item;
    while (std::getline(ss, item, ',')) {
        item.erase(0, item.find_first_not_of(" \t\r\n\v"));
        item.erase(item.find_last_not_of(" \t\r\n\v") + 1);
        try { res.push_back(std::stoi(item)); }
        catch (...) {}
    }
    return res;
}

static std::vector<std::string> ParseStringList(const std::string& str) {
    std::vector<std::string> res;
    std::stringstream ss(str);
    std::string item;
    while (std::getline(ss, item, ',')) {
        item.erase(0, item.find_first_not_of(" \t\r\n\v"));
        item.erase(item.find_last_not_of(" \t\r\n\v") + 1);
        if (!item.empty()) res.push_back(item);
    }
    return res;
}

// Parses the [krizovka] header, its [krizN] level sections, and checks whether Křížovka is enabled in [mainmenu].
KrizovkaConfig KrizovkaDecoder::Decode(const std::filesystem::path& romPath, const std::filesystem::path& editRoot, const std::string& cdrIssue) {
    KrizovkaConfig config;

    std::string digits;
    for (char c : cdrIssue) {
        if (std::isdigit(static_cast<unsigned char>(c))) digits.push_back(c);
    }
    std::string expectedName = digits.empty() ? "cdromek.ini" : "cdromek_" + digits + ".ini";

    std::filesystem::path candidates[] = {
        editRoot / "Edited" / "Exported-cdromek.res" / expectedName,
        editRoot / "Edited" / expectedName,
        ResolveRomAssetPath(expectedName, editRoot),
        editRoot / "Edited" / "Exported-cdromek.res" / "cdromek.ini",
        editRoot / "Edited" / "cdromek.ini",
        ResolveRomAssetPath("cdromek.ini", editRoot)
    };

    std::filesystem::path iniPath;
    for (const auto& c : candidates) {
        if (!c.empty() && std::filesystem::exists(c)) { iniPath = c; break; }
    }
    if (iniPath.empty()) return config;
    config.masterIniPath = iniPath;

    std::ifstream file(iniPath);
    std::string line, currentSection;
    bool inKrizovkaGlobal = false;

    while (std::getline(file, line)) {
        size_t first = line.find_first_not_of(" \t\r\n\v");
        if (first == std::string::npos) continue;
        line = line.substr(first, (line.find_last_not_of(" \t\r\n\v") - first + 1));
        if (line.empty() || line.find("//") == 0 || line.find(";") == 0) continue;

        if (line.front() == '[' && line.back() == ']') {
            currentSection = line.substr(1, line.size() - 2);
            std::transform(currentSection.begin(), currentSection.end(), currentSection.begin(), ::tolower);
            if (currentSection == "krizovka") {
                config.isKrizovka = true;
                inKrizovkaGlobal = true;
            }
            else {
                inKrizovkaGlobal = false;
            }
            continue;
        }

        size_t eq = line.find('=');
        if (eq != std::string::npos) {
            std::string key = line.substr(0, eq);
            std::string val = line.substr(eq + 1);

            key.erase(key.find_last_not_of(" \t\r\n\v") + 1);
            val.erase(0, val.find_first_not_of(" \t\r\n\v"));
            val.erase(val.find_last_not_of(" \t\r\n\v") + 1);
            std::transform(key.begin(), key.end(), key.begin(), ::tolower);

            if (currentSection == "mainmenu") {
                std::string lowVal = val;
                std::transform(lowVal.begin(), lowVal.end(), lowVal.begin(), ::tolower);
                if (key.find("_area") != std::string::npos && lowVal == "krizovka") {
                    config.isEnabledInMainMenu = true;
                }
            }
            else if (inKrizovkaGlobal) {
                if (key == "medalsafter") config.medalsAfter = ParseIntList(val);
                else if (key == "krizovky") config.levelNames = ParseStringList(val);
                else config.extraParams[key] = val;
            }
            else if (config.isKrizovka && std::find(config.levelNames.begin(), config.levelNames.end(), currentSection) != config.levelNames.end()) {
                auto& lvl = config.levels[currentSection];
                lvl.name = currentSection;

                if (key == "icongfx") lvl.iconGfx = val;
                else if (key == "texts") lvl.texts = ParseIntList(val);
                else if (key == "place") lvl.places = ParseIntList(val);
                else if (key == "icons") lvl.icons = ParseIntList(val);
            }
        }
    }

    return config;
}
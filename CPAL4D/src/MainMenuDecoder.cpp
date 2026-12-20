#include "MainMenuDecoder.h"
#include <fstream>
#include <sstream>
#include <algorithm>
#include "MinigameUtils.h"

// Parses legacy [mainmenu] (CDR 14–16) icon definitions and auto-detects 100px vs. 50px grid spacing.
MainMenuConfig MainMenuDecoder::Decode(const std::filesystem::path& romPath, const std::filesystem::path& editRoot, const std::string& cdrIssue) {
    MainMenuConfig config;

    std::string expectedName = cdrIssue.empty() ? "cdromek.ini" : "cdromek_" + cdrIssue + ".ini";
    std::filesystem::path iniPath = ResolveRomAssetPath(expectedName, editRoot);
    if (!std::filesystem::exists(iniPath)) iniPath = ResolveRomAssetPath("cdromek.ini", editRoot);
    if (!std::filesystem::exists(iniPath)) return config;

    std::ifstream file(iniPath);
    std::string line, currentSection;
    bool inMainMenu = false;

    while (std::getline(file, line)) {
        size_t first = line.find_first_not_of(" \t\r\n\v");
        if (first == std::string::npos) continue;
        line = line.substr(first, (line.find_last_not_of(" \t\r\n\v") - first + 1));
        if (line.empty() || line.find("//") == 0 || line.find(";") == 0) continue;

        if (line.front() == '[' && line.back() == ']') {
            currentSection = line.substr(1, line.size() - 2);
            std::transform(currentSection.begin(), currentSection.end(), currentSection.begin(), ::tolower);
            inMainMenu = (currentSection == "mainmenu");
            if (inMainMenu) config.isMainMenu = true;
            continue;
        }

        if (inMainMenu) {
            size_t eq = line.find('=');
            if (eq != std::string::npos) {
                std::string key = line.substr(0, eq);
                std::string val = line.substr(eq + 1);
                std::transform(key.begin(), key.end(), key.begin(), ::tolower);

                // Abort if type=1 (handled by MainMenu2Decoder)
                if (key == "type" && val.find("1") != std::string::npos) {
                    config.isMainMenu = false;
                    return config;
                }

                if (key.find("ico") == 0) {
                    size_t underscore = key.find('_');
                    if (underscore != std::string::npos) {
                        std::string idStr = key.substr(3, underscore - 3);
                        long id = -1;
                        if (std::strtol(idStr.c_str(), nullptr, 10)) {
                            id = std::stoi(idStr);
                        }

                        if (id >= 0) {
                            if (config.icons.find(id) == config.icons.end()) config.icons[id].id = id;
                            std::string prop = key.substr(underscore + 1);

                            if (prop == "gfxframe") config.icons[id].gfxFrame = std::stoi(val);
                            else if (prop == "xpos") config.icons[id].xPos = std::stoi(val);
                            else if (prop == "ypos") config.icons[id].yPos = std::stoi(val);
                            else if (prop == "textid") config.icons[id].textId = std::stoi(val);
                            else if (prop == "typ") config.icons[id].type = std::stoi(val);
                            else if (prop == "area") config.icons[id].area = val;
                        }
                    }
                }
                else {
                    config.extraParams[key] = val;
                }
            }
        }
    }

    // Auto-detect grid multiplier: 100px (CDR-14) vs. 50px (CDR-15+)
    config.gridMult = 100;
    for (const auto& [id, icon] : config.icons) {
        if (icon.xPos > 7 || icon.yPos > 5) {
            config.gridMult = 50;
            break;
        }
    }

    return config;
}
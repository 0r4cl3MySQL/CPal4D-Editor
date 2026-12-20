#include "MainMenu2Decoder.h"
#include <fstream>
#include <sstream>
#include <algorithm>
#include "MinigameUtils.h"

// Parses MainMenu 2 (type=1, CDR 17+) room-grouped icon definitions (la, sk, kn, ku) from the master cdromek INI.
MainMenu2Config MainMenu2Decoder::Decode(const std::filesystem::path& romPath, const std::filesystem::path& editRoot, const std::string& cdrIssue) {
    MainMenu2Config config;

    std::string expectedName = cdrIssue.empty() ? "cdromek.ini" : "cdromek_" + cdrIssue + ".ini";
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

    config.groups["la"].displayName = "Laboratoř (la)";
    config.groups["sk"].displayName = "Skříň (sk)";
    config.groups["kn"].displayName = "Kniha (kn)";
    config.groups["ku"].displayName = "Kuchyň (ku)";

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
            continue;
        }

        if (inMainMenu) {
            size_t eq = line.find('=');
            if (eq != std::string::npos) {
                std::string key = line.substr(0, eq);
                std::string val = line.substr(eq + 1);
                std::transform(key.begin(), key.end(), key.begin(), ::tolower);

                if (key == "type" && val.find("1") != std::string::npos) {
                    config.isMainMenu2 = true;
                }

                std::string pfx = key.substr(0, 2);
                if (pfx == "la" || pfx == "sk" || pfx == "kn" || pfx == "ku") {
                    size_t underscore = key.find('_');
                    if (underscore != std::string::npos && underscore > 2) {
                        std::string idStr = key.substr(2, underscore - 2);
                        long id = -1;
                        try { id = std::stoi(idStr); }
                        catch (...) {}

                        if (id >= 0) {
                            auto& icon = config.groups[pfx].icons[id];
                            icon.id = id;
                            std::string prop = key.substr(underscore + 1);

                            long numVal = 0;
                            try { numVal = std::stoi(val); }
                            catch (...) {}

                            if (prop == "gfxframe") icon.gfxFrame = numVal;
                            else if (prop == "titleid") icon.titleId = numVal;
                            else if (prop == "textid") icon.textId = numVal;
                            else if (prop == "typ") icon.type = numVal;
                            else if (prop == "choose") icon.choose = numVal;
                            else if (prop == "area") icon.area = val;
                        }
                    }
                }
                else if (key != "type") {
                    config.extraParams[key] = val;
                }
            }
        }
    }

    if (!config.groups["la"].icons.empty() || !config.groups["sk"].icons.empty() || !config.groups["kn"].icons.empty()) {
        config.isMainMenu2 = true;
    }

    return config;
}
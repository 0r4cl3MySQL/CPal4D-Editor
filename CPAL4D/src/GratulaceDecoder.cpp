#include "GratulaceDecoder.h"
#include <fstream>
#include <sstream>
#include <algorithm>
#include "MinigameUtils.h"

// Parses the [gratulace] medal table columns (colX_gfxframe, colX_typ, colX_area) from the master cdromek INI.
GratulaceConfig GratulaceDecoder::Decode(const std::filesystem::path& romPath, const std::filesystem::path& editRoot, const std::string& cdrIssue) {
    GratulaceConfig config;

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

    std::ifstream file(iniPath);
    std::string line, currentSection;
    bool inGratulace = false;

    while (std::getline(file, line)) {
        size_t first = line.find_first_not_of(" \t\r\n\v");
        if (first == std::string::npos) continue;
        line = line.substr(first, (line.find_last_not_of(" \t\r\n\v") - first + 1));
        if (line.empty() || line.find("//") == 0 || line.find(";") == 0) continue;

        if (line.front() == '[' && line.back() == ']') {
            currentSection = line.substr(1, line.size() - 2);
            std::transform(currentSection.begin(), currentSection.end(), currentSection.begin(), ::tolower);
            inGratulace = (currentSection == "gratulace");
            if (inGratulace) config.isGratulace = true;
            continue;
        }

        if (inGratulace) {
            size_t eq = line.find('=');
            if (eq != std::string::npos) {
                std::string key = line.substr(0, eq);
                std::string val = line.substr(eq + 1);

                key.erase(key.find_last_not_of(" \t\r\n\v") + 1);
                val.erase(0, val.find_first_not_of(" \t\r\n\v"));
                val.erase(val.find_last_not_of(" \t\r\n\v") + 1);
                std::transform(key.begin(), key.end(), key.begin(), ::tolower);

                if (key.find("col") == 0) {
                    size_t underscore = key.find('_');
                    if (underscore != std::string::npos) {
                        std::string idStr = key.substr(3, underscore - 3);
                        long id = -1;
                        try { id = std::stoi(idStr); }
                        catch (...) {}

                        if (id >= 0) {
                            auto& col = config.cols[id];
                            col.id = id;
                            std::string prop = key.substr(underscore + 1);

                            long numVal = 0;
                            try { numVal = std::stoi(val); }
                            catch (...) {}

                            if (prop == "gfxframe") col.gfxFrame = numVal;
                            else if (prop == "typ") col.typ = numVal;
                            else if (prop == "area") col.area = val;
                            continue;
                        }
                    }
                }
                config.extraParams[key] = val;
            }
        }
    }

    return config;
}
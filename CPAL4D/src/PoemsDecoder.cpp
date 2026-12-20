#include "PoemsDecoder.h"
#include <fstream>
#include <algorithm>
#include <sstream>

// Parses Poems minigame settings (medalsafter, poem/word TXF IDs) from the master cdromek INI.
PoemsConfig PoemsDecoder::Decode(const std::string& romName, const std::filesystem::path& editRoot) {
    PoemsConfig cfg;
    std::string nameLower = romName;
    std::transform(nameLower.begin(), nameLower.end(), nameLower.begin(), ::tolower);

    if (nameLower != "poems" && nameLower.find("basnicky") == std::string::npos) return cfg;

    std::filesystem::path cdromekPath;
    std::vector<std::filesystem::path> searchDirs = {
        editRoot / "Edited",
        editRoot / "Exported-cdromek.res",
        editRoot
    };

    for (const auto& searchDir : searchDirs) {
        if (std::filesystem::exists(searchDir)) {
            for (const auto& entry : std::filesystem::directory_iterator(searchDir)) {
                if (!entry.is_regular_file()) continue;
                std::string fname = entry.path().filename().string();
                std::transform(fname.begin(), fname.end(), fname.begin(), ::tolower);
                if (fname.find("cdromek") == 0 && fname.find(".ini") != std::string::npos) {
                    cdromekPath = entry.path();
                    if (fname == "cdromek.ini") break;
                }
            }
        }
        if (!cdromekPath.empty()) break;
    }

    if (cdromekPath.empty()) return cfg;

    std::ifstream file(cdromekPath);
    std::string line, currentSection;

    auto parseCsvToInts = [](const std::string& csv) {
        std::vector<int> res;
        std::stringstream ss(csv);
        std::string item;
        while (std::getline(ss, item, ',')) {
            try { res.push_back(std::stoi(item)); }
            catch (...) {}
        }
        return res;
        };

    while (std::getline(file, line)) {
        size_t first = line.find_first_not_of(" \t\r\n");
        if (first == std::string::npos) continue;
        line = line.substr(first);

        if (line.front() == '[') {
            currentSection = line.substr(1, line.find(']') - 1);
            std::transform(currentSection.begin(), currentSection.end(), currentSection.begin(), ::tolower);
        }
        else if (currentSection.find("poems") == 0) {
            cfg.isPoems = true;
            cfg.masterIniPath = cdromekPath;
            cfg.sectionName = currentSection;
            size_t eq = line.find('=');
            if (eq != std::string::npos) {
                std::string key = line.substr(0, eq);
                std::string val = line.substr(eq + 1);
                std::transform(key.begin(), key.end(), key.begin(), ::tolower);

                if (key == "medalsafter") cfg.medalsAfter = parseCsvToInts(val);
                else if (key == "poems") cfg.poemIds = parseCsvToInts(val);
                else if (key == "words") cfg.wordIds = parseCsvToInts(val);
                else cfg.extraParams[key] = val;
            }
        }
    }
    return cfg;
}
#include "FlappyDecoder.h"
#include "MinigameUtils.h"
#include <fstream>
#include <algorithm>
#include <sstream>

// Parses Flappy minigame difficulty level lists (levs_0..2) and medal thresholds from the master INI.
FlappyConfig FlappyDecoder::Decode(const std::string& minigameName, const std::filesystem::path& editRoot) {
    FlappyConfig cfg;

    std::string nameLower = minigameName;
    std::transform(nameLower.begin(), nameLower.end(), nameLower.begin(), ::tolower);
    if (nameLower.find("flappy") != 0) return cfg;

    std::filesystem::path cdromekPath = ResolveRomAssetPath("cdromek.ini", editRoot);
    if (cdromekPath.empty() || !std::filesystem::exists(cdromekPath)) {
        // Fallback scan for issue-suffixed cdromek_XX.ini
        std::vector<std::filesystem::path> searchDirs = { editRoot / "Edited", editRoot / "Exported-cdromek.res", editRoot };
        for (const auto& searchDir : searchDirs) {
            if (!std::filesystem::exists(searchDir)) continue;
            for (const auto& entry : std::filesystem::directory_iterator(searchDir)) {
                if (!entry.is_regular_file()) continue;
                std::string fname = entry.path().filename().string();
                std::transform(fname.begin(), fname.end(), fname.begin(), ::tolower);
                if (fname.find("cdromek") == 0 && fname.find(".ini") != std::string::npos) {
                    cdromekPath = entry.path();
                    break;
                }
            }
            if (!cdromekPath.empty()) break;
        }
    }

    if (cdromekPath.empty()) return cfg;

    std::ifstream file(cdromekPath);
    std::string line, currentSection;

    while (std::getline(file, line)) {
        size_t first = line.find_first_not_of(" \t\r\n");
        if (first == std::string::npos) continue;
        line = line.substr(first);

        if (line.front() == '[') {
            currentSection = line.substr(1, line.find(']') - 1);
            std::transform(currentSection.begin(), currentSection.end(), currentSection.begin(), ::tolower);
        }
        else if (currentSection == nameLower) {
            cfg.isFlappy = true;
            size_t eq = line.find('=');
            if (eq != std::string::npos) {
                std::string key = line.substr(0, eq);
                std::string val = line.substr(eq + 1);
                std::transform(key.begin(), key.end(), key.begin(), ::tolower);

                // Parse per-difficulty level ID lists (levs_0, levs_1, levs_2)
                if (key.find("levs_") == 0 && key.length() >= 6) {
                    int diffId = key[5] - '0';
                    std::stringstream ss(val);
                    std::string item;
                    while (std::getline(ss, item, ',')) {
                        try { cfg.difficultyLevels[diffId].push_back(std::stoi(item)); }
                        catch (...) {}
                    }
                }
                else if (key == "medalsafter") {
                    std::stringstream ss(val);
                    std::string item;
                    while (std::getline(ss, item, ',')) {
                        try { cfg.medalsAfter.push_back(std::stoi(item)); }
                        catch (...) {}
                    }
                }
                else {
                    cfg.extraParams[key] = val;
                }
            }
        }
    }
    return cfg;
}
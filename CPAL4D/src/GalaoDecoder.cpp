#include "GalaoDecoder.h"
#include <fstream>
#include <algorithm>
#include <sstream>

static std::string TrimGalao(const std::string& s) {
    size_t f = s.find_first_not_of(" \t\r\n");
    if (f == std::string::npos) return "";
    return s.substr(f, s.find_last_not_of(" \t\r\n") - f + 1);
}

// Parses Galao minigame settings (hiScore, medalsAfter, screens) from the master cdromek INI.
GalaoConfig GalaoDecoder::Decode(const std::string& minigameName, const std::filesystem::path& editRoot, const std::string& cdrIssue) {
    GalaoConfig cfg;

    std::string nameLower = minigameName;
    std::transform(nameLower.begin(), nameLower.end(), nameLower.begin(), ::tolower);

    if (nameLower.find("galao") != 0) return cfg;

    cfg.isGalao = true;
    cfg.name = nameLower;

    // 1. Locate master INI (Edited/ takes priority over Exported-cdromek.res/)
    std::vector<std::string> candidateFiles;
    if (!cdrIssue.empty()) candidateFiles.push_back("cdromek_" + cdrIssue + ".ini");
    candidateFiles.push_back("cdromek.ini");

    std::vector<std::filesystem::path> searchDirs = {
        editRoot / "Edited" / "Exported-cdromek.res",
        editRoot / "Edited",
        editRoot / "Exported-cdromek.res",
        editRoot
    };

    std::filesystem::path cdromekPath;
    for (const auto& fn : candidateFiles) {
        for (const auto& dir : searchDirs) {
            if (std::filesystem::exists(dir / fn)) {
                cdromekPath = dir / fn;
                break;
            }
        }
        if (!cdromekPath.empty()) break;
    }

    if (cdromekPath.empty()) {
        for (const auto& dir : searchDirs) {
            if (!std::filesystem::exists(dir)) continue;
            for (const auto& entry : std::filesystem::directory_iterator(dir)) {
                if (!entry.is_regular_file()) continue;
                std::string fname = entry.path().filename().string();
                std::transform(fname.begin(), fname.end(), fname.begin(), ::tolower);
                if (fname.find("cdromek") == 0 && entry.path().extension() == ".ini") {
                    cdromekPath = entry.path();
                    break;
                }
            }
            if (!cdromekPath.empty()) break;
        }
    }

    if (cdromekPath.empty() || !std::filesystem::exists(cdromekPath)) return cfg;

    // 2. Parse matching [galao*] section
    std::ifstream file(cdromekPath);
    std::string line, currentSection;

    while (std::getline(file, line)) {
        size_t cpos = line.find("//");
        if (cpos != std::string::npos) line = line.substr(0, cpos);
        line = TrimGalao(line);
        if (line.empty() || line[0] == ';') continue;

        if (line.front() == '[' && line.back() == ']') {
            currentSection = line.substr(1, line.size() - 2);
            std::transform(currentSection.begin(), currentSection.end(), currentSection.begin(), ::tolower);
        }
        else if (currentSection == nameLower) {
            size_t eq = line.find('=');
            if (eq != std::string::npos) {
                std::string key = TrimGalao(line.substr(0, eq));
                std::string val = TrimGalao(line.substr(eq + 1));
                std::transform(key.begin(), key.end(), key.begin(), ::tolower);

                if (key == "hiscore") {
                    try { cfg.hiScore = std::stoi(val); }
                    catch (...) {}
                }
                else if (key == "medalsafter" || key == "med") {
                    std::stringstream ss(val);
                    std::string item;
                    while (std::getline(ss, item, ',')) {
                        try { cfg.medalsAfter.push_back(std::stoi(TrimGalao(item))); }
                        catch (...) {}
                    }
                }
                else if (key == "screens") {
                    std::stringstream ss(val);
                    std::string item;
                    while (std::getline(ss, item, ',')) {
                        try { cfg.screens.push_back(std::stoi(TrimGalao(item))); }
                        catch (...) {}
                    }
                }
            }
        }
    }
    return cfg;
}
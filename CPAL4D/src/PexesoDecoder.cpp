#include "PexesoDecoder.h"
#include <fstream>
#include <algorithm>
#include <sstream>

static std::string TrimPex(const std::string& s) {
    size_t first = s.find_first_not_of(" \t\r\n\v");
    if (first == std::string::npos) return "";
    size_t last = s.find_last_not_of(" \t\r\n\v");
    return s.substr(first, last - first + 1);
}

// Parses all [pex*] variant sections (grid size, sound mode, card GFX frames, and medals) from the master cdromek INI.
PexesoConfig PexesoDecoder::Decode(const std::string& minigameName, const std::filesystem::path& editRoot) {
    PexesoConfig cfg;
    std::string nameLower = minigameName;
    std::transform(nameLower.begin(), nameLower.end(), nameLower.begin(), ::tolower);

    if (nameLower.find("pexeso") == std::string::npos) return cfg;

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
    cfg.masterIniPath = cdromekPath;

    std::ifstream file(cdromekPath);
    std::string line, currentSection;

    auto parseCsvToInts = [](const std::string& csv) {
        std::vector<int> res;
        std::stringstream ss(csv);
        std::string item;
        while (std::getline(ss, item, ',')) {
            item = TrimPex(item);
            if (!item.empty()) {
                try { res.push_back(std::stoi(item)); }
                catch (...) {}
            }
        }
        return res;
        };

    while (std::getline(file, line)) {
        size_t cPos = line.find("//");
        if (cPos != std::string::npos) line = line.substr(0, cPos);
        line = TrimPex(line);
        if (line.empty() || line[0] == ';') continue;

        if (line.front() == '[' && line.back() == ']') {
            currentSection = TrimPex(line.substr(1, line.size() - 2));
            std::transform(currentSection.begin(), currentSection.end(), currentSection.begin(), ::tolower);
        }
        else if (currentSection.find("pex") != std::string::npos) {
            cfg.isPexeso = true;
            if (cfg.variants.find(currentSection) == cfg.variants.end()) {
                cfg.variants[currentSection].name = currentSection;
                cfg.variantOrder.push_back(currentSection);
            }

            size_t eq = line.find('=');
            if (eq != std::string::npos) {
                std::string key = TrimPex(line.substr(0, eq));
                std::string val = TrimPex(line.substr(eq + 1));
                if (!val.empty() && val.front() == '"') val.erase(0, 1);
                if (!val.empty() && val.back() == '"') val.pop_back();
                std::transform(key.begin(), key.end(), key.begin(), ::tolower);

                auto& var = cfg.variants[currentSection];

                if (key == "pexsize") { try { var.pexsize = std::stoi(val); var.hasPexSize = true; } catch (...) {} }
                else if (key == "pexsound") { try { var.pexsound = std::stoi(val); } catch (...) {} }
                else if (key == "soundpath") var.soundPath = val;
                else if (key == "gfx_sound") { try { var.gfxSound = std::stoi(val); } catch (...) {} }
                else if (key == "back") var.backGfx = val;
                else if (key == "back_frame") { try { var.backFrame = std::stoi(val); } catch (...) {} }
                else if (key == "gfx") var.cardGfx = val;
                else if (key == "gfx_back") { try { var.cardBackFrame = std::stoi(val); } catch (...) {} }
                else if (key == "gfx_odd") var.gfxOdd = parseCsvToInts(val);
                else if (key == "gfx_even") var.gfxEven = parseCsvToInts(val);
                else if (key == "medalsafter") var.medalsAfter = parseCsvToInts(val);
                else var.extraParams[key] = val;
            }
        }
    }
    return cfg;
}
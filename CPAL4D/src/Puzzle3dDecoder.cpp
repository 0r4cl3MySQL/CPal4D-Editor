#include "Puzzle3dDecoder.h"
#include <fstream>
#include <algorithm>
#include <sstream>

static std::string TrimString(const std::string& str) {
    size_t first = str.find_first_not_of(" \t\r\n\v");
    if (std::string::npos == first) return "";
    size_t last = str.find_last_not_of(" \t\r\n\v");
    return str.substr(first, (last - first + 1));
}

static std::vector<int> ParseIntList(const std::string& line) {
    std::vector<int> res;
    std::stringstream ss(line);
    std::string item;
    while (std::getline(ss, item, ',')) {
        try { res.push_back(std::stoi(TrimString(item))); }
        catch (...) { res.push_back(-1); }
    }
    return res;
}

static std::vector<std::string> ParseStrList(const std::string& line) {
    std::vector<std::string> res;
    std::stringstream ss(line);
    std::string item;
    while (std::getline(ss, item, ',')) {
        res.push_back(TrimString(item));
    }
    return res;
}

static std::map<std::string, std::map<std::string, std::string>> ParseIni(const std::filesystem::path& path) {
    std::map<std::string, std::map<std::string, std::string>> iniData;
    std::ifstream file(path);
    if (!file.is_open()) return iniData;

    std::string line, currentSection;
    while (std::getline(file, line)) {
        size_t commentPos = line.find(";");
        if (commentPos != std::string::npos) line = line.substr(0, commentPos);
        line = TrimString(line);
        if (line.empty()) continue;

        if (line.front() == '[' && line.back() == ']') {
            currentSection = line.substr(1, line.size() - 2);
            std::transform(currentSection.begin(), currentSection.end(), currentSection.begin(), ::tolower);
        }
        else {
            size_t eqPos = line.find('=');
            if (eqPos != std::string::npos) {
                std::string key = TrimString(line.substr(0, eqPos));
                std::string val = TrimString(line.substr(eqPos + 1));
                std::transform(key.begin(), key.end(), key.begin(), ::tolower);
                iniData[currentSection][key] = val;
            }
        }
    }
    return iniData;
}

// Parses [puzzle_3d] / [puzzle3d] screen list and each referenced 3x3x3 puzzle's GFX, reward video, and slot sequence.
Puzzle3dConfig Puzzle3dDecoder::Decode(const std::filesystem::path& romFile, const std::filesystem::path& editRoot, const std::string& cdrIssue) {
    Puzzle3dConfig config;
    std::string romName = romFile.stem().string();
    std::transform(romName.begin(), romName.end(), romName.begin(), ::tolower);

    if (romName.find("puzzle_3d") != 0 && romName.find("puzzle3d") != 0) return config;
    config.isPuzzle3d = true;
    config.name = romName;

    std::string cleanIssue = cdrIssue;
    cleanIssue.erase(std::remove_if(cleanIssue.begin(), cleanIssue.end(), ::isspace), cleanIssue.end());
    std::string expectedName = cleanIssue.empty() ? "cdromek.ini" : "cdromek_" + cleanIssue + ".ini";
    std::filesystem::path masterPaths[] = {
        editRoot / "Edited" / expectedName,
        editRoot / "Edited" / "cdromek.ini",
        editRoot / expectedName,
        editRoot / "Exported-cdromek.res" / expectedName,
        editRoot / "cdromek.ini",
        editRoot / "Exported-cdromek.res" / "cdromek.ini"
    };

    for (const auto& p : masterPaths) {
        if (std::filesystem::exists(p)) {
            auto iniData = ParseIni(p);

            std::string searchName = config.name;
            if (!iniData.count(searchName)) {
                if (iniData.count("puzzle_3d")) searchName = "puzzle_3d";
                else if (iniData.count("puzzle3d")) searchName = "puzzle3d";
            }

            if (iniData.count(searchName)) {
                config.name = searchName;
                config.masterIniPath = p;
                const auto& mainSec = iniData[searchName];

                if (mainSec.count("screens")) {
                    config.screenOrder = ParseStrList(mainSec.at("screens"));

                    for (const auto& scrName : config.screenOrder) {
                        if (iniData.count(scrName)) {
                            const auto& scrSec = iniData[scrName];
                            Puzzle3dScreenDef scr;
                            scr.id = scrName;

                            if (scrSec.count("gfxfile")) {
                                scr.gfxFile = scrSec.at("gfxfile");
                                std::replace(scr.gfxFile.begin(), scr.gfxFile.end(), '\\', '/');
                            }
                            if (scrSec.count("video")) {
                                scr.video = scrSec.at("video");
                                std::replace(scr.video.begin(), scr.video.end(), '\\', '/');
                            }
                            if (scrSec.count("sequence")) {
                                scr.sequence = ParseIntList(scrSec.at("sequence"));
                            }
                            config.screens[scrName] = scr;
                        }
                    }
                }
                break;
            }
        }
    }
    return config;
}
#include "KapkyDecoder.h"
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
        catch (...) { res.push_back(0); }
    }
    return res;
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

// Parses Kapky minigame settings (medalsAfter, hiScore) from the master cdromek INI.
KapkyConfig KapkyDecoder::Decode(const std::filesystem::path& romFile, const std::filesystem::path& editRoot, const std::string& cdrIssue) {
    KapkyConfig config;
    std::string romName = romFile.stem().string();
    std::transform(romName.begin(), romName.end(), romName.begin(), ::tolower);

    if (romName.find("kapky") != 0) return config;

    config.isKapky = true;
    config.name = romName;

    std::string expectedName = cdrIssue.empty() ? "cdromek.ini" : "cdromek_" + cdrIssue + ".ini";
    std::filesystem::path masterPaths[] = {
        editRoot / expectedName,
        editRoot / "Exported-cdromek.res" / expectedName,
        editRoot / "cdromek.ini",
        editRoot / "Exported-cdromek.res" / "cdromek.ini"
    };

    for (const auto& p : masterPaths) {
        if (std::filesystem::exists(p)) {
            auto masterData = ParseIni(p);
            std::string targetSection;

            for (const auto& pair : masterData) {
                if (pair.first.find("kapky") == 0) {
                    targetSection = pair.first;
                    break;
                }
            }

            if (!targetSection.empty()) {
                if (masterData[targetSection].count("medalsafter")) {
                    config.medalsAfter = ParseIntList(masterData[targetSection]["medalsafter"]);
                }
                if (masterData[targetSection].count("hiscore")) {
                    config.hiScore = std::stoi(masterData[targetSection]["hiscore"]);
                }
                break;
            }
        }
    }

    return config;
}
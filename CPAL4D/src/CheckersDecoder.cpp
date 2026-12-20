#include "CheckersDecoder.h"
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

// Parses Checkers (dama / dama2) configuration from the master cdromek INI.
CheckersConfig CheckersDecoder::Decode(const std::filesystem::path& romFile, const std::filesystem::path& editRoot, const std::string& cdrIssue) {
    CheckersConfig config;
    std::string romName = romFile.stem().string();
    std::transform(romName.begin(), romName.end(), romName.begin(), ::tolower);

    if (romName.find("dama") != 0 && romName.find("checkers") != 0) return config;

    config.isCheckers = true;
    config.name = (romName == "checkers") ? "dama" : romName;
    config.isSmallGame = (config.name == "dama2");
    config.getMedals = false;

    std::string expectedName = cdrIssue.empty() ? "cdromek.ini" : "cdromek_" + cdrIssue + ".ini";
    std::vector<std::filesystem::path> masterPaths = {
        editRoot / "Edited" / expectedName,
        editRoot / "Edited" / "cdromek.ini",
        editRoot / expectedName,
        editRoot / "Exported-cdromek.res" / expectedName,
        editRoot / "cdromek.ini",
        editRoot / "Exported-cdromek.res" / "cdromek.ini"
    };

    for (const auto& dir : { editRoot / "Edited", editRoot / "Exported-cdromek.res", editRoot }) {
        if (!std::filesystem::exists(dir)) continue;
        for (const auto& entry : std::filesystem::directory_iterator(dir)) {
            if (!entry.is_regular_file()) continue;
            std::string fn = entry.path().filename().string();
            std::transform(fn.begin(), fn.end(), fn.begin(), ::tolower);
            if (fn.find("cdromek") == 0 && entry.path().extension() == ".ini") {
                masterPaths.push_back(entry.path());
            }
        }
    }

    for (const auto& p : masterPaths) {
        if (std::filesystem::exists(p)) {
            auto masterData = ParseIni(p);

            if (masterData.count(config.name)) {
                auto& sec = masterData[config.name];

                if (sec.count("medalsafter")) config.medalsAfter = ParseIntList(sec["medalsafter"]);
                if (sec.count("smallgame")) config.isSmallGame = (std::stoi(sec["smallgame"]) != 0);
                if (sec.count("getmedals")) config.getMedals = (std::stoi(sec["getmedals"]) != 0);

                for (const auto& [k, v] : sec) {
                    if (k != "medalsafter" && k != "smallgame" && k != "getmedals") {
                        config.extraParams[k] = v;
                    }
                }
                break;
            }
        }
    }

    return config;
}
#include "ZemepisDecoder.h"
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

// Parses Zeměpis ([zemepis*] main section and referenced [geo_*] map sub-sections) from the master cdromek INI.
ZemepisConfig ZemepisDecoder::Decode(const std::filesystem::path& romFile, const std::filesystem::path& editRoot, const std::string& cdrIssue) {
    ZemepisConfig config;
    std::string romName = romFile.stem().string();
    std::transform(romName.begin(), romName.end(), romName.begin(), ::tolower);

    if (romName.find("zemepis") != 0) return config;

    config.isZemepis = true;
    config.name = romName;

    std::string expectedName = cdrIssue.empty() ? "cdromek.ini" : "cdromek_" + cdrIssue + ".ini";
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
            auto masterData = ParseIni(p);

            // 1. Parse main [zemepis*] section
            if (masterData.count(config.name)) {
                config.masterIniPath = p;
                auto& sec = masterData[config.name];

                if (sec.count("med")) config.medals = ParseIntList(sec["med"]);
                else if (sec.count("medalsafter")) config.medals = ParseIntList(sec["medalsafter"]);

                if (sec.count("gfxfile")) config.gfxFile = sec["gfxfile"];
                if (sec.count("geoparts")) config.geoPartNames = ParseStrList(sec["geoparts"]);

                for (const auto& [k, v] : sec) {
                    if (k != "med" && k != "medalsafter" && k != "gfxfile" && k != "geoparts") {
                        config.extraParams[k] = v;
                    }
                }

                // 2. Parse referenced [geo_*] map sub-sections
                for (const auto& geoName : config.geoPartNames) {
                    if (masterData.count(geoName)) {
                        auto& geoSec = masterData[geoName];
                        ZemepisGeoPart partData;
                        partData.name = geoName;

                        if (geoSec.count("gfxfrejm")) partData.gfxFrame = std::stoi(geoSec["gfxfrejm"]);
                        if (geoSec.count("num")) partData.numPoints = std::stoi(geoSec["num"]);

                        for (const auto& [gk, gv] : geoSec) {
                            if (gk.find("data") == 0 && gk.size() > 4 && isdigit(gk[4])) {
                                int dataIdx = std::stoi(gk.substr(4));
                                partData.dataPoints[dataIdx] = ParseIntList(gv);
                            }
                            else if (gk != "gfxfrejm" && gk != "num") {
                                partData.extraParams[gk] = gv;
                            }
                        }
                        config.geoPartsData[geoName] = partData;
                    }
                }
                break;
            }
        }
    }

    return config;
}
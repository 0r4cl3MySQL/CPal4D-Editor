#include "AstroDecoder.h"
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

// Decodes Astro medal thresholds from cdromek.ini and global/wave parameters from astro*.ini.
AstroConfig AstroDecoder::Decode(const std::filesystem::path& romFile, const std::filesystem::path& editRoot, const std::string& cdrIssue) {
    AstroConfig config;
    std::string romName = romFile.stem().string();
    std::transform(romName.begin(), romName.end(), romName.begin(), ::tolower);

    if (romName.find("astro") != 0) return config;

    config.isAstro = true;
    config.name = romName;

    // 1. Parse master INI for medalsafter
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
            std::string targetSection = "";
            for (const auto& pair : masterData) {
                if (pair.first.find("astro") == 0) {
                    targetSection = pair.first;
                    break;
                }
            }
            if (!targetSection.empty()) {
                if (masterData[targetSection].count("medalsafter")) {
                    config.medalsAfter = ParseIntList(masterData[targetSection]["medalsafter"]);
                }
                break;
            }
        }
    }

    // 2. Locate astro*.ini in Edited/ or Exported-cdromek.res/
    std::filesystem::path specificIniPath;
    std::vector<std::filesystem::path> searchDirs = {
        editRoot / "Edited" / "astro",
        editRoot / "astro",
        editRoot / "Exported-cdromek.res" / "astro",
        romFile.parent_path()
    };

    for (const auto& dir : searchDirs) {
        if (std::filesystem::exists(dir) && std::filesystem::is_directory(dir)) {
            for (const auto& entry : std::filesystem::directory_iterator(dir)) {
                if (entry.is_regular_file()) {
                    std::string fname = entry.path().filename().string();
                    std::transform(fname.begin(), fname.end(), fname.begin(), ::tolower);
                    if (fname.find("astro") == 0 && entry.path().extension() == ".ini") {
                        specificIniPath = entry.path();
                        break;
                    }
                }
            }
        }
        if (!specificIniPath.empty()) break;
    }

    if (specificIniPath.empty()) return config;

    auto aData = ParseIni(specificIniPath);
    if (aData.empty()) return config;

    // 3. Parse [general]
    if (aData.count("general")) {
        auto& g = aData["general"];
        auto getInt = [&](const std::string& k, int def = 0) { return g.count(k) ? std::stoi(g[k]) : def; };

        config.numLevels = getInt("numlevels", 0);
        config.startLevel = getInt("startlevel", 0);
        config.numLives = getInt("numlives", 0);

        config.enMeteor = getInt("en_meteor", 0);
        config.enUfoFire = getInt("en_ufofire", 0);
        config.enUfo = getInt("en_ufo", 0);

        config.scMeteor = getInt("sc_meteor", 0);
        config.scUfo = getInt("sc_ufo", 0);
        config.scAddLive = getInt("sc_addlive", 0);
        config.scBonus = getInt("sc_bonus", 0);
    }

    // 4. Parse numbered wave sections [0]..[N]
    int maxSearch = std::max(config.startLevel + config.numLevels + 2, 20);
    for (int i = 0; i <= maxSearch; ++i) {
        std::string sec = std::to_string(i);
        if (aData.count(sec)) {
            auto& s = aData[sec];
            AstroLevel lvl;

            auto getInt = [&](const std::string& k, int def = 0) { return s.count(k) ? std::stoi(s[k]) : def; };

            lvl.bonus = getInt("bonus", 0);
            lvl.metStartNum = getInt("met_startnum", 0);
            lvl.metStartSize = getInt("met_startsize", 0);
            lvl.metEndSize = getInt("met_endsize", 0);
            lvl.metMaxCrash = getInt("met_maxcrash", 0);
            lvl.ufoMaxNum = getInt("ufo_maxnum", 0);
            lvl.ufoProbMin = getInt("ufo_probmin", 0);
            lvl.ufoProb = getInt("ufo_prob", 0);
            lvl.ufoMinAgress = getInt("ufo_minagress", 0);
            lvl.ufoAgression = getInt("ufo_agression", 0);

            config.levels[i] = lvl;
        }
    }

    return config;
}

#include "KrizovkaEncoder.h"
#include <fstream>
#include <sstream>
#include <vector>
#include <set>
#include <map>
#include <algorithm>

static std::string TrimKrz(const std::string& s) {
    size_t first = s.find_first_not_of(" \t\r\n\v");
    if (first == std::string::npos) return "";
    size_t last = s.find_last_not_of(" \t\r\n\v");
    return s.substr(first, last - first + 1);
}

static std::string ToLowerKrz(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), ::tolower);
    return s;
}

static std::string JoinIntsKrz(const std::vector<int>& v) {
    std::ostringstream oss;
    for (size_t i = 0; i < v.size(); ++i) {
        if (i > 0) oss << ",";
        oss << v[i];
    }
    return oss.str();
}

// Rewrites [krizovka] and all [krizN] sections in the master INI, toggling its [mainmenu] and [gratulace] hooks.
bool KrizovkaEncoder::SaveMasterIni(
    const KrizovkaConfig& config,
    const std::filesystem::path& origMasterIni,
    const std::filesystem::path& editedMasterIni)
{
    std::filesystem::path srcPath = std::filesystem::exists(editedMasterIni) ? editedMasterIni : origMasterIni;
    if (!std::filesystem::exists(srcPath)) return false;

    std::ifstream in(srcPath);
    if (!in.is_open()) return false;

    std::vector<std::string> lines;
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        lines.push_back(line);
    }
    in.close();

    // Build replacement blocks for [krizovka] and all [krizN]
    std::map<std::string, std::vector<std::string>> blocks;
    {
        std::vector<std::string> b;
        if (!config.medalsAfter.empty()) b.push_back("medalsafter=" + JoinIntsKrz(config.medalsAfter));
        std::ostringstream lvlOss;
        for (size_t i = 0; i < config.levelNames.size(); ++i) {
            if (i > 0) lvlOss << ",";
            lvlOss << config.levelNames[i];
        }
        b.push_back("krizovky=" + lvlOss.str());
        b.push_back("");
        blocks["krizovka"] = std::move(b);
    }

    for (const auto& lvlName : config.levelNames) {
        auto it = config.levels.find(lvlName);
        if (it == config.levels.end()) continue;
        const auto& lvl = it->second;
        std::string gfxPath = lvl.iconGfx;
        std::replace(gfxPath.begin(), gfxPath.end(), '/', '\\');

        std::vector<std::string> b;
        b.push_back("icongfx=" + gfxPath);
        b.push_back("texts=" + JoinIntsKrz(lvl.texts));
        b.push_back("place=" + JoinIntsKrz(lvl.places));
        b.push_back("icons=" + JoinIntsKrz(lvl.icons));
        b.push_back("");
        blocks[ToLowerKrz(lvlName)] = std::move(b);
    }

    std::set<std::string> written;
    std::vector<std::string> outLines;
    bool skipping = false;
    std::string curSec;

    for (size_t i = 0; i < lines.size(); ++i) {
        std::string rawLine = lines[i];
        std::string trimmed = TrimKrz(rawLine);

        // Toggle commented kn4_* lines in [mainmenu]
        if (curSec == "mainmenu") {
            std::string low = ToLowerKrz(trimmed);
            bool isKn4Commented = (low.find("//kn4_") == 0);
            bool isKn4Active = (low.find("kn4_") == 0);
            if (config.isEnabledInMainMenu && isKn4Commented) {
                rawLine = trimmed.substr(2);
            }
            else if (!config.isEnabledInMainMenu && isKn4Active) {
                rawLine = "//" + trimmed;
            }
        }
        // Toggle the 3-line Křížovka block in [gratulace] (col2 -> col11)
        else if (curSec == "gratulace" && i + 2 < lines.size()) {
            auto stripComment = [](const std::string& s) {
                return (s.find("//") == 0) ? TrimKrz(s.substr(2)) : s;
                };

            std::string c0 = stripComment(ToLowerKrz(TrimKrz(lines[i])));
            std::string c1 = stripComment(ToLowerKrz(TrimKrz(lines[i + 1])));
            std::string c2 = stripComment(ToLowerKrz(TrimKrz(lines[i + 2])));

            bool isKrizBlock =
                (c0.find("col") == 0 && c0.find("_gfxframe=") != std::string::npos) &&
                (c1.find("col") == 0 && c1.find("_typ=37") != std::string::npos) &&
                (c2.find("col") == 0 && c2.find("_area=krizovka") != std::string::npos);

            if (isKrizBlock) {
                std::string gfxVal = "152";
                size_t eqPos = c0.find('=');
                if (eqPos != std::string::npos) gfxVal = TrimKrz(c0.substr(eqPos + 1));

                if (config.isEnabledInMainMenu) {
                    outLines.push_back("col11_gfxframe=" + gfxVal);
                    outLines.push_back("col11_typ=37");
                    outLines.push_back("col11_area=krizovka");
                }
                else {
                    outLines.push_back("//col2_gfxframe=" + gfxVal);
                    outLines.push_back("//col2_typ=37");
                    outLines.push_back("//col2_area=krizovka");
                }
                i += 2;
                continue;
            }
        }

        std::string noComment = trimmed;
        size_t cPos = noComment.find("//");
        if (cPos != std::string::npos) noComment = TrimKrz(noComment.substr(0, cPos));

        if (!noComment.empty() && noComment.front() == '[' && noComment.back() == ']') {
            curSec = ToLowerKrz(noComment.substr(1, noComment.size() - 2));
            skipping = false;

            if (blocks.count(curSec)) {
                outLines.push_back(rawLine);
                for (const auto& nl : blocks[curSec]) outLines.push_back(nl);
                written.insert(curSec);
                skipping = true;
                continue;
            }
        }

        if (!skipping) outLines.push_back(rawLine);
    }

    for (const auto& lvlName : config.levelNames) {
        std::string low = ToLowerKrz(lvlName);
        if (!written.count(low) && blocks.count(low)) {
            outLines.push_back("[" + lvlName + "]");
            for (const auto& nl : blocks[low]) outLines.push_back(nl);
        }
    }

    std::filesystem::create_directories(editedMasterIni.parent_path());
    std::ofstream out(editedMasterIni, std::ios::binary | std::ios::trunc);
    if (!out.is_open()) return false;

    for (const auto& l : outLines) out << l << "\r\n";
    return true;
}
#include "BomberEncoder.h"
#include "MinigameUtils.h"
#include <fstream>
#include <sstream>
#include <iomanip>
#include <algorithm>

static std::string TrimString(const std::string& s) {
    size_t first = s.find_first_not_of(" \t\r\n\v");
    if (first == std::string::npos) return "";
    size_t last = s.find_last_not_of(" \t\r\n\v");
    return s.substr(first, (last - first + 1));
}

// Resolves the archive-relative INI path for Bomber (checking cdromek.ini aliases)
// and verifies that the target file contains [general] and assemblytype=2.
std::string BomberEncoder::ResolveValidatedRelativePath(
    const std::string& minigameName,
    const std::filesystem::path& editRoot,
    const std::string& cdrIssue)
{
    if (minigameName.empty()) return "";

    std::string expectedIni = minigameName;
    std::transform(expectedIni.begin(), expectedIni.end(), expectedIni.begin(), ::tolower);
    if (expectedIni.find(".ini") == std::string::npos) {
        expectedIni += ".ini";
    }

    // 1. Cross-check cdromek.ini for aliases (e.g. "bomber" -> "blud\blud3.ini")
    std::string cdrIniName = cdrIssue.empty() ? "cdromek.ini" : "cdromek_" + cdrIssue + ".ini";
    std::filesystem::path cdrIniPath = ResolveRomAssetPath(cdrIniName, editRoot);
    if (!std::filesystem::exists(cdrIniPath)) {
        cdrIniPath = ResolveRomAssetPath("cdromek.ini", editRoot);
    }

    if (std::filesystem::exists(cdrIniPath)) {
        std::ifstream f(cdrIniPath);
        std::string line, curSec;
        while (std::getline(f, line)) {
            line = TrimString(line);
            if (line.empty() || line[0] == ';' || line[0] == '/') continue;
            if (line.front() == '[' && line.back() == ']') {
                curSec = line.substr(1, line.size() - 2);
                std::transform(curSec.begin(), curSec.end(), curSec.begin(), ::tolower);
            }
            else if (curSec == minigameName || curSec == "bomber") {
                size_t eq = line.find('=');
                if (eq != std::string::npos) {
                    std::string k = TrimString(line.substr(0, eq));
                    std::string v = TrimString(line.substr(eq + 1));
                    std::transform(k.begin(), k.end(), k.begin(), ::tolower);
                    if (k == "levelini" && !v.empty()) {
                        std::string stem = std::filesystem::path(v).filename().string();
                        std::transform(stem.begin(), stem.end(), stem.begin(), ::tolower);
                        if (minigameName == "bomber" || stem == expectedIni) {
                            expectedIni = stem;
                        }
                    }
                }
            }
        }
    }

    // 2. Locate the exact file inside Exported-cdromek.res
    std::filesystem::path exportedDir = editRoot / "Exported-cdromek.res";
    std::filesystem::path foundPath;

    if (std::filesystem::exists(exportedDir)) {
        for (const auto& entry : std::filesystem::recursive_directory_iterator(exportedDir)) {
            if (entry.is_regular_file()) {
                std::string fname = entry.path().filename().string();
                std::transform(fname.begin(), fname.end(), fname.begin(), ::tolower);
                if (fname == expectedIni) {
                    foundPath = entry.path();
                    break;
                }
            }
        }
    }

    if (foundPath.empty() || !std::filesystem::exists(foundPath)) return "";

    // 3. Validate that the target file is an Assembly 2 Bomber INI
    std::ifstream checkFile(foundPath);
    std::stringstream buf;
    buf << checkFile.rdbuf();
    std::string contentLower = buf.str();
    std::transform(contentLower.begin(), contentLower.end(), contentLower.begin(), ::tolower);

    if (contentLower.find("[general]") == std::string::npos ||
        contentLower.find("assemblytype=2") == std::string::npos) {
        return "";
    }

    std::string rel = std::filesystem::relative(foundPath, editRoot).string();
    std::replace(rel.begin(), rel.end(), '\\', '/');
    return rel;
}

// Serializes BomberConfig to targetOutputPath with CRLF line endings after validating the template.
bool BomberEncoder::Encode(
    const BomberConfig& config,
    const std::filesystem::path& originalTemplatePath,
    const std::filesystem::path& targetOutputPath)
{
    if (!config.isBomber) return false;

    if (std::filesystem::exists(originalTemplatePath)) {
        std::ifstream check(originalTemplatePath);
        std::stringstream ss;
        ss << check.rdbuf();
        std::string lower = ss.str();
        std::transform(lower.begin(), lower.end(), lower.begin(), ::tolower);
        if (lower.find("assemblytype=2") == std::string::npos) {
            return false;
        }
    }

    std::error_code ec;
    if (targetOutputPath.has_parent_path()) {
        std::filesystem::create_directories(targetOutputPath.parent_path(), ec);
    }

    std::ofstream out(targetOutputPath, std::ios::binary);
    if (!out.is_open()) return false;

    auto joinIntVec = [](const std::vector<int>& vec) -> std::string {
        std::ostringstream oss;
        for (size_t i = 0; i < vec.size(); ++i) {
            oss << vec[i];
            if (i + 1 < vec.size()) oss << ",";
        }
        return oss.str();
        };

    // 1. [general] section
    out << "[general]\r\n";
    out << "numlevels=" << config.numLevels << "\r\n";
    out << "startlevel=" << config.startLevel << "\r\n\r\n";

    auto getExtraOrDefault = [&](const std::string& key, const std::string& defVal) -> std::string {
        auto it = config.extraParams.find(key);
        return (it != config.extraParams.end()) ? it->second : defVal;
        };

    out << "fallenable=" << getExtraOrDefault("fallenable", "0") << "\r\n";
    out << "cursorenable=" << getExtraOrDefault("cursorenable", "2") << "\r\n\r\n";

    out << "backgfx=" << getExtraOrDefault("backgfx", "") << "\r\n";
    out << "back_ds=" << getExtraOrDefault("back_ds", "0") << "\r\n";
    out << "maingfx=" << config.mainGfx << "\r\n";
    out << "ontopgfx=" << config.ontopGfx << "\r\n";
    out << "firegfx=" << config.fireGfx << "\r\n";
    out << "keygfx=" << config.keyGfx << "\r\n";
    out << "assemblytype=2\r\n";
    out << "PLRCRTYPE=" << config.plrCrType << "\r\n";
    out << "GFXIN0=" << getExtraOrDefault("gfxin0", "0") << "\r\n";
    out << "GFXINS=" << getExtraOrDefault("gfxins", "33") << "\r\n";
    out << "GFXWALL0=" << getExtraOrDefault("gfxwall0", "33") << "\r\n";
    out << "GFXWALLS=" << getExtraOrDefault("gfxwalls", "19") << "\r\n";
    out << "GFXFLOAT0=" << getExtraOrDefault("gfxfloat0", "-1") << "\r\n";
    out << "GFXFLOATS=" << getExtraOrDefault("gfxfloats", "0") << "\r\n";
    out << "GFXEXIT0=" << config.gfxExit0 << "\r\n";
    out << "GFXEXITS=" << getExtraOrDefault("gfxexits", "6") << "\r\n";
    out << "GFXEXITGATE0=" << getExtraOrDefault("gfxexitgate0", "58") << "\r\n";
    out << "GFXEXITGATES=" << getExtraOrDefault("gfxexitgates", "6") << "\r\n";
    out << "GFXKEY0=" << getExtraOrDefault("gfxkey0", "0") << "\r\n";
    out << "GFXKEYS=" << getExtraOrDefault("gfxkeys", "3") << "\r\n";
    out << "GFXLOCK0=" << getExtraOrDefault("gfxlock0", "3") << "\r\n";
    out << "GFXLOCKS=" << getExtraOrDefault("gfxlocks", "3") << "\r\n";

    if (!config.ontopMap.empty())  out << "GFXONTOP0=" << joinIntVec(config.ontopMap) << "\r\n";
    out << "GFXONTOPS=" << getExtraOrDefault("gfxontops", "1, 6,11, 1, 6, 1, 1, 1, 1") << "\r\n";
    out << "ONTOPLOOP=" << getExtraOrDefault("ontoploop", "-1,-1, 1,-1, 4,-1,-1,-1,-1") << "\r\n";
    if (!config.ontopWalk.empty()) out << "ONTOPWALK=" << joinIntVec(config.ontopWalk) << "\r\n";
    if (!config.ontopFx.empty())   out << "ONTOPFX=" << joinIntVec(config.ontopFx) << "\r\n";

    out << "WALLXSZ=" << config.wallXSz << "\r\n";
    out << "WALLYSZ=" << config.wallYSz << "\r\n";
    out << "EXITTYPE=" << getExtraOrDefault("exittype", "0") << "\r\n\r\n";

    const std::vector<std::string> handledKeys = {
        "numlevels", "startlevel", "fallenable", "cursorenable", "backgfx", "back_ds",
        "maingfx", "ontopgfx", "firegfx", "keygfx", "assemblytype", "plrcrtype",
        "gfxin0", "gfxins", "gfxwall0", "gfxwalls", "gfxfloat0", "gfxfloats",
        "gfxexit0", "gfxexits", "gfxexitgate0", "gfxexitgates", "gfxkey0", "gfxkeys",
        "gfxlock0", "gfxlocks", "gfxontop0", "gfxontops", "ontoploop", "ontopwalk",
        "ontopfx", "wallxsz", "wallysz", "exittype"
    };

    for (const auto& [k, v] : config.extraParams) {
        if (std::find(handledKeys.begin(), handledKeys.end(), k) != handledKeys.end()) continue;
        if (k.find("creat") == 0 && k.find("_speed") != std::string::npos) {
            try {
                int cId = std::stoi(k.substr(5, k.find('_') - 5));
                if (config.creatSpeeds.count(cId)) {
                    out << k << "=" << config.creatSpeeds.at(cId) << "\r\n";
                    continue;
                }
            }
            catch (...) {}
        }
        out << k << "=" << v << "\r\n";
    }
    out << "\r\n";

    // 2. Numbered level sections [1]..[N]
    for (const auto& [lvlId, lvl] : config.levels) {
        out << "[" << lvlId << "]\r\n";

        int maxLineRow = 79;
        if (!lvl.lines.empty()) maxLineRow = std::max(maxLineRow, lvl.lines.rbegin()->first);

        for (int r = 0; r <= maxLineRow; ++r) {
            std::string rowStr = lvl.lines.count(r) ? lvl.lines.at(r) : std::string(100, '0');
            out << "line" << std::setw(2) << std::setfill('0') << r << "=" << rowStr << "\r\n";
        }

        int maxOntopRow = 79;
        if (!lvl.ontop.empty()) maxOntopRow = std::max(maxOntopRow, lvl.ontop.rbegin()->first);

        for (int r = 0; r <= maxOntopRow; ++r) {
            std::string rowStr = lvl.ontop.count(r) ? lvl.ontop.at(r) : std::string(100, '0');
            out << "ontop" << std::setw(2) << std::setfill('0') << r << "=" << rowStr << "\r\n";
        }

        out << "\r\n";
        out << "time=" << lvl.time << "\r\n";
        out << "numkeys=" << lvl.keys.size() << "\r\n";
        out << "numcreats=" << lvl.creatures.size() << "\r\n";
        out << "plr_pos=" << lvl.plrX << "," << lvl.plrY << "\r\n";
        out << "plr_dir=" << lvl.plrDir << "\r\n";

        for (size_t k = 0; k < lvl.keys.size(); ++k) {
            const auto& keyObj = lvl.keys[k];
            std::ostringstream pfx;
            pfx << "key" << std::setw(2) << std::setfill('0') << k << "_";
            out << pfx.str() << "type=" << keyObj.type << "\r\n";
            out << pfx.str() << "pos=" << keyObj.x << "," << keyObj.y << "\r\n";
        }

        for (size_t c = 0; c < lvl.creatures.size(); ++c) {
            const auto& crObj = lvl.creatures[c];
            std::ostringstream pfx;
            pfx << "cr" << std::setw(2) << std::setfill('0') << c << "_";
            out << pfx.str() << "type=" << crObj.type << "\r\n";
            out << pfx.str() << "pos=" << crObj.x << "," << crObj.y << "\r\n";
            out << pfx.str() << "numways=" << crObj.numways << "\r\n";
        }

        out << "\r\n";
    }

    return out.good();
}

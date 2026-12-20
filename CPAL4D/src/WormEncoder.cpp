#include "WormEncoder.h"
#include "MinigameUtils.h"
#include <fstream>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <vector>

static std::string TrimWormStr(const std::string& s) {
    size_t first = s.find_first_not_of(" \t\r\n\v");
    if (first == std::string::npos) return "";
    size_t last = s.find_last_not_of(" \t\r\n\v");
    return s.substr(first, (last - first + 1));
}

// Resolves and validates the Worm level INI path inside Exported-cdromek.res.
std::string WormEncoder::ResolveValidatedRelativePath(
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

    std::string cdrIniName = cdrIssue.empty() ? "cdromek.ini" : "cdromek_" + cdrIssue + ".ini";
    std::filesystem::path cdrIniPath = ResolveRomAssetPath(cdrIniName, editRoot);
    if (!std::filesystem::exists(cdrIniPath)) {
        cdrIniPath = ResolveRomAssetPath("cdromek.ini", editRoot);
    }

    if (std::filesystem::exists(cdrIniPath)) {
        std::ifstream f(cdrIniPath);
        std::string line, curSec;
        while (std::getline(f, line)) {
            line = TrimWormStr(line);
            if (line.empty() || line[0] == ';' || line[0] == '/') continue;
            if (line.front() == '[' && line.back() == ']') {
                curSec = line.substr(1, line.size() - 2);
                std::transform(curSec.begin(), curSec.end(), curSec.begin(), ::tolower);
            }
            else if (curSec == minigameName || curSec == "worm") {
                size_t eq = line.find('=');
                if (eq != std::string::npos) {
                    std::string k = TrimWormStr(line.substr(0, eq));
                    std::string v = TrimWormStr(line.substr(eq + 1));
                    std::transform(k.begin(), k.end(), k.begin(), ::tolower);
                    if (k == "levelini" && !v.empty()) {
                        std::string stem = std::filesystem::path(v).filename().string();
                        std::transform(stem.begin(), stem.end(), stem.begin(), ::tolower);
                        if (minigameName == "worm" || stem == expectedIni) {
                            expectedIni = stem;
                        }
                    }
                }
            }
        }
    }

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

    std::ifstream checkFile(foundPath);
    std::stringstream buf;
    buf << checkFile.rdbuf();
    std::string contentLower = buf.str();
    std::transform(contentLower.begin(), contentLower.end(), contentLower.begin(), ::tolower);

    if (contentLower.find("[general]") == std::string::npos) return "";

    std::string rel = std::filesystem::relative(foundPath, editRoot).string();
    std::replace(rel.begin(), rel.end(), '\\', '/');
    return rel;
}

// Writes the Worm INI preserving template [general] comments/tables, original level order, keys, creatures, and waypoints.
bool WormEncoder::Encode(
    const WormConfig& config,
    const std::filesystem::path& originalTemplatePath,
    const std::filesystem::path& targetOutputPath)
{
    if (!config.isWorm) return false;
    if (!std::filesystem::exists(originalTemplatePath)) return false;

    std::vector<std::string> generalLines;
    std::vector<int> originalLevelOrder;

    {
        std::ifstream in(originalTemplatePath);
        if (!in.is_open()) return false;

        std::string line;
        bool inGeneral = true;
        while (std::getline(in, line)) {
            if (!line.empty() && line.back() == '\r') line.pop_back();

            std::string trimmed = TrimWormStr(line);
            if (!trimmed.empty() && trimmed.front() == '[' && trimmed.back() == ']') {
                std::string sec = trimmed.substr(1, trimmed.size() - 2);
                if (!sec.empty() && std::all_of(sec.begin(), sec.end(), ::isdigit)) {
                    inGeneral = false;
                    try { originalLevelOrder.push_back(std::stoi(sec)); }
                    catch (...) {}
                    continue;
                }
            }
            if (inGeneral) generalLines.push_back(line);
        }
    }

    std::error_code ec;
    if (targetOutputPath.has_parent_path()) {
        std::filesystem::create_directories(targetOutputPath.parent_path(), ec);
    }

    std::ofstream out(targetOutputPath, std::ios::binary);
    if (!out.is_open()) return false;

    // 1. Write [general] section preserving comments and inline suffixes
    for (const std::string& rawLine : generalLines) {
        std::string trimmed = TrimWormStr(rawLine);
        if (trimmed.empty() || trimmed[0] == ';' || trimmed[0] == '#' || trimmed[0] == '[') {
            out << rawLine << "\r\n";
            continue;
        }

        size_t eq = rawLine.find('=');
        if (eq != std::string::npos) {
            std::string keyPart = TrimWormStr(rawLine.substr(0, eq));
            std::string lowerKey = keyPart;
            std::transform(lowerKey.begin(), lowerKey.end(), lowerKey.begin(), ::tolower);

            std::string commentSuffix;
            size_t semiPos = rawLine.find(';', eq + 1);
            if (semiPos != std::string::npos) {
                size_t wsStart = rawLine.find_last_not_of(" \t", semiPos - 1);
                if (wsStart != std::string::npos && wsStart >= eq) commentSuffix = rawLine.substr(wsStart + 1);
                else commentSuffix = "\t" + rawLine.substr(semiPos);
            }

            if (lowerKey == "numlevels") {
                out << keyPart << "=" << config.levels.size() << commentSuffix << "\r\n";
                continue;
            }
            if (config.extraParams.count(lowerKey)) {
                out << keyPart << "=" << config.extraParams.at(lowerKey) << commentSuffix << "\r\n";
                continue;
            }
        }
        out << rawLine << "\r\n";
    }

    // 2. Preserve original level order, appending newly added levels at the end
    std::vector<int> writeOrder;
    for (int id : originalLevelOrder) {
        if (config.levels.count(id) && std::find(writeOrder.begin(), writeOrder.end(), id) == writeOrder.end()) {
            writeOrder.push_back(id);
        }
    }
    for (const auto& [id, _] : config.levels) {
        if (std::find(writeOrder.begin(), writeOrder.end(), id) == writeOrder.end()) {
            writeOrder.push_back(id);
        }
    }

    // 3. Write each level section
    for (int lvlId : writeOrder) {
        const auto& lvl = config.levels.at(lvlId);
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

        out << "numkeys=" << lvl.keys.size() << "\r\n";
        out << "numcreats=" << lvl.creatures.size() << "\r\n";
        out << "plr_pos=" << lvl.plrX << "," << lvl.plrY << "\r\n";
        out << "plr_dir=" << lvl.plrDir << "\r\n";

        for (size_t k = 0; k < lvl.keys.size(); ++k) {
            const auto& wkey = lvl.keys[k];
            std::ostringstream pfx;
            pfx << "key" << std::setw(2) << std::setfill('0') << k << "_";
            out << pfx.str() << "type=" << wkey.type << "\r\n";
            out << pfx.str() << "pos=" << wkey.x << "," << wkey.y << "\r\n";
        }

        for (size_t c = 0; c < lvl.creatures.size(); ++c) {
            const auto& cr = lvl.creatures[c];
            std::ostringstream pfx;
            pfx << "cr" << std::setw(2) << std::setfill('0') << c << "_";
            out << pfx.str() << "type=" << cr.type << "\r\n";
            out << pfx.str() << "pos=" << cr.x << "," << cr.y << "\r\n";
            out << pfx.str() << "numways=" << cr.ways.size() << "\r\n";
            for (size_t w = 0; w < cr.ways.size(); ++w) {
                out << pfx.str() << "way" << std::setw(2) << std::setfill('0') << w
                    << "=" << cr.ways[w].x << "," << cr.ways[w].y << "\r\n";
            }
        }

        out << "time=" << lvl.timeMs << "\r\n";
    }

    return out.good();
}
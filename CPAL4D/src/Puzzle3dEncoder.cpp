#include "Puzzle3dEncoder.h"
#include <fstream>
#include <sstream>
#include <vector>
#include <set>
#include <map>
#include <algorithm>

static std::string TrimP3d(const std::string& s) {
    size_t first = s.find_first_not_of(" \t\r\n\v");
    if (first == std::string::npos) return "";
    size_t last = s.find_last_not_of(" \t\r\n\v");
    return s.substr(first, last - first + 1);
}

static std::string ToLowerP3d(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), ::tolower);
    return s;
}

static std::string ToBackslashesP3d(std::string s) {
    std::replace(s.begin(), s.end(), '/', '\\');
    return s;
}

// Rewrites [puzzle_3d] and all referenced screen sub-sections in the master cdromek INI.
bool Puzzle3dEncoder::SaveMasterIni(
    const Puzzle3dConfig& config,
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

    std::string mainSec = config.name.empty() ? "puzzle_3d" : ToLowerP3d(config.name);
    std::map<std::string, std::vector<std::string>> blocks;

    std::ostringstream scrOss;
    for (size_t i = 0; i < config.screenOrder.size(); ++i) {
        if (i > 0) scrOss << ",";
        scrOss << config.screenOrder[i];
    }
    blocks[mainSec] = { "screens=" + scrOss.str(), "" };

    for (const auto& scrId : config.screenOrder) {
        if (!config.screens.count(scrId)) continue;
        const auto& scr = config.screens.at(scrId);
        std::vector<std::string> b;
        b.push_back("gfxfile=" + ToBackslashesP3d(scr.gfxFile));
        b.push_back("video=" + ToBackslashesP3d(scr.video));

        std::ostringstream seqOss;
        for (size_t i = 0; i < scr.sequence.size(); ++i) {
            if (i > 0) seqOss << ",";
            seqOss << scr.sequence[i];
        }
        b.push_back("sequence=" + seqOss.str());
        b.push_back("");
        blocks[ToLowerP3d(scrId)] = std::move(b);
    }

    std::set<std::string> written;
    std::vector<std::string> outLines;
    bool skipping = false;

    for (const auto& rawLine : lines) {
        std::string trimmed = TrimP3d(rawLine);
        std::string noComment = trimmed;
        size_t cPos = noComment.find("//");
        if (cPos != std::string::npos) noComment = TrimP3d(noComment.substr(0, cPos));

        if (!noComment.empty() && noComment.front() == '[' && noComment.back() == ']') {
            std::string sec = ToLowerP3d(noComment.substr(1, noComment.size() - 2));
            skipping = false;

            if (blocks.count(sec)) {
                outLines.push_back(rawLine);
                for (const auto& nl : blocks[sec]) outLines.push_back(nl);
                written.insert(sec);
                skipping = true;
                continue;
            }
        }

        if (!skipping) outLines.push_back(rawLine);
    }

    for (const auto& scrId : config.screenOrder) {
        std::string low = ToLowerP3d(scrId);
        if (!written.count(low) && blocks.count(low)) {
            outLines.push_back("[" + scrId + "]");
            for (const auto& nl : blocks[low]) outLines.push_back(nl);
        }
    }

    std::filesystem::create_directories(editedMasterIni.parent_path());
    std::ofstream out(editedMasterIni, std::ios::binary | std::ios::trunc);
    if (!out.is_open()) return false;

    for (const auto& l : outLines) out << l << "\r\n";
    return true;
}
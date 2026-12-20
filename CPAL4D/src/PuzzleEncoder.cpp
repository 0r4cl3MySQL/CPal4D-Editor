#include "PuzzleEncoder.h"
#include <fstream>
#include <sstream>
#include <vector>
#include <set>
#include <map>
#include <algorithm>

static std::string TrimPuz(const std::string& s) {
    size_t first = s.find_first_not_of(" \t\r\n\v");
    if (first == std::string::npos) return "";
    size_t last = s.find_last_not_of(" \t\r\n\v");
    return s.substr(first, last - first + 1);
}

static std::string ToLowerPuz(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), ::tolower);
    return s;
}

// Rewrites [puzzle] / [skladacka] and all referenced level sub-sections (picgfx, video, boxN) in the master cdromek INI.
bool PuzzleEncoder::SaveMasterIni(
    const PuzzleConfig& config,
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

    std::string mainSec = config.sectionName.empty() ? "puzzle" : ToLowerPuz(config.sectionName);
    std::map<std::string, std::vector<std::string>> blocks;

    std::ostringstream defsOss;
    for (size_t i = 0; i < config.levels.size(); ++i) {
        if (i > 0) defsOss << ",";
        defsOss << config.levels[i].name;
    }
    blocks[mainSec] = { "defs=" + defsOss.str(), "" };

    for (const auto& lvl : config.levels) {
        std::vector<std::string> b;
        b.push_back("picgfx=" + lvl.picgfx);
        b.push_back("picframe=" + std::to_string(lvl.picframe));
        b.push_back("video=" + lvl.video);
        for (size_t i = 0; i < lvl.boxes.size(); ++i) {
            const auto& bx = lvl.boxes[i];
            b.push_back("box" + std::to_string(i + 1) + "=" +
                std::to_string(bx.x1) + "," + std::to_string(bx.y1) + "," +
                std::to_string(bx.x2) + "," + std::to_string(bx.y2));
        }
        b.push_back("");
        blocks[ToLowerPuz(lvl.name)] = std::move(b);
    }

    std::set<std::string> written;
    std::vector<std::string> outLines;
    bool skipping = false;

    for (const auto& rawLine : lines) {
        std::string trimmed = TrimPuz(rawLine);
        std::string noComment = trimmed;
        size_t cPos = noComment.find("//");
        if (cPos != std::string::npos) noComment = TrimPuz(noComment.substr(0, cPos));

        if (!noComment.empty() && noComment.front() == '[' && noComment.back() == ']') {
            std::string sec = ToLowerPuz(noComment.substr(1, noComment.size() - 2));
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

    for (const auto& lvl : config.levels) {
        std::string low = ToLowerPuz(lvl.name);
        if (!written.count(low) && blocks.count(low)) {
            outLines.push_back("[" + lvl.name + "]");
            for (const auto& nl : blocks[low]) outLines.push_back(nl);
        }
    }

    std::filesystem::create_directories(editedMasterIni.parent_path());
    std::ofstream out(editedMasterIni, std::ios::binary | std::ios::trunc);
    if (!out.is_open()) return false;

    for (const auto& l : outLines) out << l << "\r\n";
    return true;
}
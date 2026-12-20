#include "KsichtyEncoder.h"
#include <fstream>
#include <sstream>
#include <vector>
#include <algorithm>

static std::string TrimKsh(const std::string& s) {
    size_t first = s.find_first_not_of(" \t\r\n\v");
    if (first == std::string::npos) return "";
    size_t last = s.find_last_not_of(" \t\r\n\v");
    return s.substr(first, last - first + 1);
}

static std::string ToLowerKsh(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), ::tolower);
    return s;
}

static std::string JoinIntsKsh(const std::vector<int>& vals) {
    std::ostringstream oss;
    for (size_t i = 0; i < vals.size(); ++i) {
        if (i > 0) oss << ",";
        oss << vals[i];
    }
    return oss.str();
}

// Rewrites the [ksichty] / [xichty] section in the master INI while preserving all other sections.
bool KsichtyEncoder::SaveMasterIni(
    const KsichtyConfig& config,
    const std::filesystem::path& origMasterIni,
    const std::filesystem::path& editedMasterIni)
{
    if (config.isLeftover) return false;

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

    std::string targetSec = config.name.empty() ? "ksichty" : ToLowerKsh(config.name);

    std::vector<std::string> block;
    if (config.medalsafter.size() >= 3) {
        block.push_back("medalsafter=" + JoinIntsKsh({ config.medalsafter[0], config.medalsafter[1], config.medalsafter[2] }));
    }
    block.push_back("");
    block.push_back("//gfxKsichtyHlava,gfxKsichtyNos,gfxKsichtyOci,gfxKsichtyHuba,gfxKsichtyUsi,gfxKsichtyVlasy,gfxKsichtyVousy,gfxKsichtyBryle");
    if (config.hasGfxFname && !config.gfxFiles.empty()) {
        block.push_back("gfxfname=" + config.gfxFiles[0]);
    }
    if (config.hasDefSprites && !config.defsprites.empty()) {
        block.push_back("defsprites=" + JoinIntsKsh(config.defsprites));
    }
    if (!config.startgfx.empty()) {
        block.push_back("startgfx=" + JoinIntsKsh(config.startgfx));
    }
    if (!config.numgfx.empty()) {
        block.push_back("numgfx=" + JoinIntsKsh(config.numgfx));
    }
    for (const auto& [k, v] : config.extraParams) {
        block.push_back(k + "=" + v);
    }
    block.push_back("");

    std::vector<std::string> outLines;
    bool skipping = false;
    bool written = false;

    for (const auto& rawLine : lines) {
        std::string trimmed = TrimKsh(rawLine);
        std::string noComment = trimmed;
        size_t cPos = noComment.find("//");
        if (cPos != std::string::npos) noComment = TrimKsh(noComment.substr(0, cPos));

        if (!noComment.empty() && noComment.front() == '[' && noComment.back() == ']') {
            std::string sec = ToLowerKsh(noComment.substr(1, noComment.size() - 2));
            skipping = false;

            if (sec == targetSec) {
                outLines.push_back(rawLine);
                for (const auto& nl : block) outLines.push_back(nl);
                written = true;
                skipping = true;
                continue;
            }
        }

        if (!skipping) outLines.push_back(rawLine);
    }

    if (!written) {
        outLines.push_back("");
        outLines.push_back("[" + targetSec + "]");
        for (const auto& nl : block) outLines.push_back(nl);
    }

    std::filesystem::create_directories(editedMasterIni.parent_path());
    std::ofstream out(editedMasterIni, std::ios::binary | std::ios::trunc);
    if (!out.is_open()) return false;

    for (const auto& l : outLines) out << l << "\r\n";
    return true;
}
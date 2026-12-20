#include "OmalEncoder.h"
#include <fstream>
#include <sstream>
#include <vector>
#include <set>
#include <algorithm>

static std::string TrimOmal(const std::string& s) {
    size_t first = s.find_first_not_of(" \t\r\n\v");
    if (first == std::string::npos) return "";
    size_t last = s.find_last_not_of(" \t\r\n\v");
    return s.substr(first, last - first + 1);
}

static std::string ToLowerOmal(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), ::tolower);
    return s;
}

static std::vector<std::string> BuildLevelBlock(const OmalLevel& lvl) {
    std::vector<std::string> out;
    out.push_back("picgfx=" + lvl.picgfx);
    out.push_back("picframe=" + std::to_string(lvl.picframe));
    out.push_back("sound=" + lvl.sound);
    std::ostringstream oss;
    for (size_t i = 0; i < lvl.colors.size(); ++i) {
        if (i > 0) oss << ",";
        oss << lvl.colors[i];
    }
    out.push_back("colors=" + oss.str());
    out.push_back("");
    return out;
}

// Rewrites the [omal*] section and all referenced picture sub-sections in the master cdromek INI.
bool OmalEncoder::SaveMasterIni(
    const OmalConfig& config,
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

    std::string mainSec = config.sectionName.empty() ? "omal" : ToLowerOmal(config.sectionName);

    std::vector<std::string> mainBlock;
    std::ostringstream defsOss;
    for (size_t i = 0; i < config.levels.size(); ++i) {
        if (i > 0) defsOss << ",";
        defsOss << config.levels[i].name;
    }
    mainBlock.push_back("defs=" + defsOss.str());
    for (const auto& [k, v] : config.extraParams) {
        mainBlock.push_back(k + "=" + v);
    }
    mainBlock.push_back("");

    std::map<std::string, std::vector<std::string>> subBlocks;
    for (const auto& lvl : config.levels) {
        subBlocks[ToLowerOmal(lvl.name)] = BuildLevelBlock(lvl);
    }

    std::set<std::string> writtenSections;
    std::vector<std::string> outLines;
    bool skipping = false;

    for (const auto& rawLine : lines) {
        std::string trimmed = TrimOmal(rawLine);
        std::string noComment = trimmed;
        size_t cPos = noComment.find("//");
        if (cPos != std::string::npos) noComment = TrimOmal(noComment.substr(0, cPos));

        if (!noComment.empty() && noComment.front() == '[' && noComment.back() == ']') {
            std::string sec = ToLowerOmal(noComment.substr(1, noComment.size() - 2));
            skipping = false;

            if (sec == mainSec) {
                outLines.push_back(rawLine);
                for (const auto& nl : mainBlock) outLines.push_back(nl);
                writtenSections.insert(sec);
                skipping = true;
                continue;
            }
            if (subBlocks.count(sec)) {
                outLines.push_back(rawLine);
                for (const auto& nl : subBlocks[sec]) outLines.push_back(nl);
                writtenSections.insert(sec);
                skipping = true;
                continue;
            }
        }

        if (!skipping) outLines.push_back(rawLine);
    }

    if (!writtenSections.count(mainSec)) {
        outLines.push_back("");
        outLines.push_back("[" + mainSec + "]");
        for (const auto& nl : mainBlock) outLines.push_back(nl);
    }
    for (const auto& lvl : config.levels) {
        std::string low = ToLowerOmal(lvl.name);
        if (!writtenSections.count(low) && subBlocks.count(low)) {
            outLines.push_back("[" + lvl.name + "]");
            for (const auto& nl : subBlocks[low]) outLines.push_back(nl);
        }
    }

    std::filesystem::create_directories(editedMasterIni.parent_path());
    std::ofstream out(editedMasterIni, std::ios::binary | std::ios::trunc);
    if (!out.is_open()) return false;

    for (const auto& l : outLines) out << l << "\r\n";
    return true;
}
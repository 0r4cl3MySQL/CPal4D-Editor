#include "PoemsEncoder.h"
#include <fstream>
#include <sstream>
#include <vector>
#include <algorithm>

static std::string TrimPoems(const std::string& s) {
    size_t first = s.find_first_not_of(" \t\r\n\v");
    if (first == std::string::npos) return "";
    size_t last = s.find_last_not_of(" \t\r\n\v");
    return s.substr(first, last - first + 1);
}

static std::string ToLowerPoems(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), ::tolower);
    return s;
}

static std::string JoinInts(const std::vector<int>& vals) {
    std::ostringstream oss;
    for (size_t i = 0; i < vals.size(); ++i) {
        if (i > 0) oss << ",";
        oss << vals[i];
    }
    return oss.str();
}

// Rewrites the [poems*] section (medalsafter, extra params, poems, words) in the master cdromek INI.
bool PoemsEncoder::SaveMasterIni(
    const PoemsConfig& config,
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

    std::string targetSec = config.sectionName.empty() ? "poems" : ToLowerPoems(config.sectionName);

    std::vector<std::string> newBlock;
    if (config.medalsAfter.size() >= 3) {
        newBlock.push_back("medalsafter=" + JoinInts({ config.medalsAfter[0], config.medalsAfter[1], config.medalsAfter[2] }));
    }
    for (const auto& kv : config.extraParams) {
        newBlock.push_back(kv.first + "=" + kv.second);
    }
    newBlock.push_back("");
    newBlock.push_back("poems=" + JoinInts(config.poemIds));
    newBlock.push_back("words=" + JoinInts(config.wordIds));
    newBlock.push_back("");

    std::vector<std::string> outLines;
    bool inTarget = false;
    bool foundSection = false;

    for (const auto& rawLine : lines) {
        std::string trimmed = TrimPoems(rawLine);
        if (!trimmed.empty() && trimmed.front() == '[' && trimmed.back() == ']') {
            std::string sec = ToLowerPoems(trimmed.substr(1, trimmed.size() - 2));
            if (inTarget) inTarget = false;

            outLines.push_back(rawLine);
            if (sec == targetSec) {
                inTarget = true;
                foundSection = true;
                for (const auto& nl : newBlock) outLines.push_back(nl);
            }
            continue;
        }
        if (!inTarget) outLines.push_back(rawLine);
    }

    if (!foundSection) {
        outLines.push_back("");
        outLines.push_back("[" + targetSec + "]");
        for (const auto& nl : newBlock) outLines.push_back(nl);
    }

    std::filesystem::create_directories(editedMasterIni.parent_path());
    std::ofstream out(editedMasterIni, std::ios::binary | std::ios::trunc);
    if (!out.is_open()) return false;

    for (const auto& l : outLines) out << l << "\r\n";
    return true;
}
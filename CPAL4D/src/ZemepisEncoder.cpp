#include "ZemepisEncoder.h"
#include <fstream>
#include <sstream>
#include <vector>
#include <set>
#include <algorithm>

static std::string TrimZem(const std::string& s) {
    size_t first = s.find_first_not_of(" \t\r\n\v");
    if (first == std::string::npos) return "";
    size_t last = s.find_last_not_of(" \t\r\n\v");
    return s.substr(first, last - first + 1);
}

static std::string ToLowerZem(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), ::tolower);
    return s;
}

static std::string JoinIntsZem(const std::vector<int>& vals) {
    std::ostringstream oss;
    for (size_t i = 0; i < vals.size(); ++i) {
        if (i > 0) oss << ",";
        oss << vals[i];
    }
    return oss.str();
}

static std::string JoinStrsZem(const std::vector<std::string>& vals) {
    std::ostringstream oss;
    for (size_t i = 0; i < vals.size(); ++i) {
        if (i > 0) oss << ",";
        oss << vals[i];
    }
    return oss.str();
}

static std::vector<std::string> BuildGeoBlock(const ZemepisGeoPart& part) {
    std::vector<std::string> out;
    out.push_back("gfxfrejm=" + std::to_string(part.gfxFrame));
    out.push_back("num=" + std::to_string(part.dataPoints.size()));
    int idx = 0;
    for (const auto& [oldId, arr] : part.dataPoints) {
        out.push_back("data" + std::to_string(idx++) + "=" + JoinIntsZem(arr));
    }
    for (const auto& [k, v] : part.extraParams) {
        out.push_back(k + "=" + v);
    }
    out.push_back("");
    return out;
}

// Rewrites the [zemepis*] section and all referenced [geo_*] map sub-sections in the master cdromek INI.
bool ZemepisEncoder::SaveMasterIni(
    const ZemepisConfig& config,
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

    std::string mainSec = config.name.empty() ? "zemepis" : ToLowerZem(config.name);

    std::vector<std::string> mainBlock;
    mainBlock.push_back("geoparts=" + JoinStrsZem(config.geoPartNames));
    if (!config.gfxFile.empty()) mainBlock.push_back("gfxfile=" + config.gfxFile);
    if (config.medals.size() >= 3) {
        mainBlock.push_back("med=" + JoinIntsZem({ config.medals[0], config.medals[1], config.medals[2] }));
    }
    for (const auto& [k, v] : config.extraParams) {
        mainBlock.push_back(k + "=" + v);
    }
    mainBlock.push_back("");

    std::map<std::string, std::vector<std::string>> geoBlocks;
    for (const auto& geoName : config.geoPartNames) {
        auto it = config.geoPartsData.find(geoName);
        if (it != config.geoPartsData.end()) {
            geoBlocks[ToLowerZem(geoName)] = BuildGeoBlock(it->second);
        }
    }

    std::set<std::string> writtenSections;
    std::vector<std::string> outLines;
    bool skippingCurrent = false;

    for (const auto& rawLine : lines) {
        std::string trimmed = TrimZem(rawLine);
        // Strip inline comments when checking section headers (e.g. "[geo_1] //svetadily")
        std::string noComment = trimmed;
        size_t cPos = noComment.find("//");
        if (cPos != std::string::npos) noComment = TrimZem(noComment.substr(0, cPos));

        if (!noComment.empty() && noComment.front() == '[' && noComment.back() == ']') {
            std::string sec = ToLowerZem(noComment.substr(1, noComment.size() - 2));
            skippingCurrent = false;

            if (sec == mainSec) {
                outLines.push_back(rawLine);
                for (const auto& nl : mainBlock) outLines.push_back(nl);
                writtenSections.insert(sec);
                skippingCurrent = true;
                continue;
            }
            if (geoBlocks.count(sec)) {
                outLines.push_back(rawLine);
                for (const auto& nl : geoBlocks[sec]) outLines.push_back(nl);
                writtenSections.insert(sec);
                skippingCurrent = true;
                continue;
            }
        }

        if (!skippingCurrent) outLines.push_back(rawLine);
    }

    if (!writtenSections.count(mainSec)) {
        outLines.push_back("");
        outLines.push_back("[" + mainSec + "]");
        for (const auto& nl : mainBlock) outLines.push_back(nl);
    }
    for (const auto& geoName : config.geoPartNames) {
        std::string lowerGeo = ToLowerZem(geoName);
        if (!writtenSections.count(lowerGeo) && geoBlocks.count(lowerGeo)) {
            outLines.push_back("[" + geoName + "]");
            for (const auto& nl : geoBlocks[lowerGeo]) outLines.push_back(nl);
        }
    }

    std::filesystem::create_directories(editedMasterIni.parent_path());
    std::ofstream out(editedMasterIni, std::ios::binary | std::ios::trunc);
    if (!out.is_open()) return false;

    for (const auto& l : outLines) out << l << "\r\n";
    return true;
}
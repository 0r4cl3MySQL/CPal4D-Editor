#pragma once
#include <string>
#include <vector>
#include <map>
#include <filesystem>

/// Single geography map sub-section (e.g. geo_6, geo_7) with its GFX frame and target coordinate points.
struct ZemepisGeoPart {
    std::string name;
    int gfxFrame = 0;
    int numPoints = 0;
    std::map<int, std::vector<int>> dataPoints; // Point index -> [TXF String ID, X, Y, ...]
    std::map<std::string, std::string> extraParams;
};

/// Full Zemepis (geography quiz) minigame configuration decoded from INI.
struct ZemepisConfig {
    bool isZemepis = false;
    std::string name;
    std::filesystem::path masterIniPath;

    std::string gfxFile;
    std::vector<std::string> geoPartNames;
    std::vector<int> medals;

    std::map<std::string, ZemepisGeoPart> geoPartsData;
    std::map<std::string, std::string> extraParams;
};

/// Parser for Zemepis minigame INI configuration files.
class ZemepisDecoder {
public:
    /// Decodes Zemepis map sub-sections, target points, and medal thresholds from the project workspace.
    static ZemepisConfig Decode(const std::filesystem::path& romFile, const std::filesystem::path& editRoot, const std::string& cdrIssue);
};

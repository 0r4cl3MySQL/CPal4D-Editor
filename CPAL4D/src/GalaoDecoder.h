#pragma once
#include <string>
#include <vector>
#include <filesystem>

/// Configuration data decoded from a Galao minigame INI file.
struct GalaoConfig {
    bool isGalao = false;
    std::string name = "galao";
    int hiScore = 0;
    std::vector<int> medalsAfter;
    std::vector<int> screens;
};

/// Parser for Galao minigame INI configuration files.
class GalaoDecoder {
public:
    /// Decodes Galao high-score defaults, medal thresholds, and screen frame indices from the project workspace.
    static GalaoConfig Decode(const std::string& minigameName, const std::filesystem::path& editRoot, const std::string& cdrIssue = "");
};

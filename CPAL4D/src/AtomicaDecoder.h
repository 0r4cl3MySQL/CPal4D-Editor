#pragma once
#include <string>
#include <vector>
#include <map>
#include <filesystem>

/// Configuration data decoded from an Atomica minigame INI file.
struct AtomicaConfig {
    bool isAtomica = false;
    std::string name;

    std::vector<int> medals;
    std::map<std::string, std::string> extraParams;
};

/// Parser for Atomica minigame configuration files.
class AtomicaDecoder {
public:
    /// Decodes Atomica medal thresholds and parameters from the project workspace.
    static AtomicaConfig Decode(const std::filesystem::path& romFile, const std::filesystem::path& editRoot, const std::string& cdrIssue);
};

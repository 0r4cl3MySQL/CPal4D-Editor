#pragma once
#include <string>
#include <vector>
#include <map>
#include <filesystem>

/// Single crossword level definition including clue icon sheet, TXF word IDs, and solution column offsets.
struct KrizovkaLevel {
    std::string name;
    std::string iconGfx;
    std::vector<int> texts;
    std::vector<int> places;
    std::vector<int> icons;
};

/// Full Krizovka (crossword) minigame configuration decoded from INI.
struct KrizovkaConfig {
    bool isKrizovka = false;
    bool isEnabledInMainMenu = false;
    std::filesystem::path masterIniPath;
    std::vector<int> medalsAfter;
    std::vector<std::string> levelNames;
    std::map<std::string, KrizovkaLevel> levels;
    std::map<std::string, std::string> extraParams;
};

/// Parser for Krizovka minigame INI configuration files.
class KrizovkaDecoder {
public:
    /// Decodes Krizovka crossword levels, word lists, and clue icon mappings from the project workspace.
    static KrizovkaConfig Decode(const std::filesystem::path& romPath, const std::filesystem::path& editRoot, const std::string& cdrIssue);
};

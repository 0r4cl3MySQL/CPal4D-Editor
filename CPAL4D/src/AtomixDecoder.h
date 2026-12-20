#pragma once
#include <string>
#include <vector>
#include <map>
#include <filesystem>
#include <wx/gdicmn.h>

/// Single atom/molecule piece placed on an Atomix puzzle board.
struct AtomixMolecule {
    std::string name;
    int type = 0;
    int x = 0;
    int y = 0;
    std::vector<int> connections;
};

/// Single Atomix level definition including board layout, active atoms, and target solution grid.
struct AtomixLevel {
    std::string mname = "-1";
    std::map<int, std::vector<int>> lines;
    std::vector<AtomixMolecule> molecules;
    int solutionGrid[4][9];

    AtomixLevel() {
        for (int r = 0; r < 4; ++r)
            for (int c = 0; c < 9; ++c)
                solutionGrid[r][c] = -1;
    }
};

/// Full Atomix minigame configuration decoded from INI.
struct AtomixConfig {
    bool isAtomix = false;
    int numLevels = 0;
    int startLevel = 1;
    int tileXSz = 25;
    int tileYSz = 25;

    std::map<int, AtomixLevel> levels;
    std::map<std::string, std::string> extraParams;
    std::map<int, wxRealPoint> textOffsets;
};

/// Parser for Atomix minigame level and molecule configuration files.
class AtomixDecoder {
public:
    /// Decodes Atomix levels, tile dimensions, and molecule definitions from the project workspace.
    static AtomixConfig Decode(const std::string& minigameName, const std::filesystem::path& editRoot);
};

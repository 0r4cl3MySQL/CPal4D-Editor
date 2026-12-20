#pragma once
#include <string>
#include <map>
#include <vector>
#include <filesystem>

/// Single Pexeso card-matching variant (standard 6x6, small 4x4, or audio-based SoundPexeso).
struct PexesoVariant {
    std::string name;
    int pexsize = 0;           // 0 = 6x6 (Normal, 18 pairs), 1 = 4x4 (Small, 8 pairs)
    bool hasPexSize = false;
    int pexsound = 0;          // 1 = SoundPexeso
    std::string soundPath;     // e.g. "sounds\pex_snd1\%u.wav"
    int gfxSound = -1;         // Sound icon frame index (e.g. 19)
    std::string backGfx;       // e.g. "pexeso\pexeso.gfx"
    int backFrame = 0;
    std::string cardGfx;       // e.g. "pexeso\pex01.gfx"
    int cardBackFrame = 0;
    std::vector<int> gfxOdd;   // First card frame of each pair
    std::vector<int> gfxEven;  // Second card frame of each pair
    std::vector<int> medalsAfter;
    std::map<std::string, std::string> extraParams;
};

/// Full Pexeso minigame configuration containing all discovered variants.
struct PexesoConfig {
    bool isPexeso = false;
    std::filesystem::path masterIniPath;
    std::vector<std::string> variantOrder;
    std::map<std::string, PexesoVariant> variants;
};

/// Parser for Pexeso minigame INI configuration files.
class PexesoDecoder {
public:
    /// Decodes Pexeso variants, card pair mappings, and asset paths from the project workspace.
    static PexesoConfig Decode(const std::string& minigameName, const std::filesystem::path& editRoot);
};

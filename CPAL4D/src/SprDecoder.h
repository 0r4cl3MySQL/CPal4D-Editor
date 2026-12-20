#pragma once

#include <string>
#include <vector>
#include <filesystem>

/// Single sprite definition parsed from a Centauri CPal2D .spr ("CP defsprites 1.4") file.
struct CpalSpriteDef {
    int id;              // Engine sprite ID
    int vis;             // Initial visibility flag (0 = hidden, non-zero = visible)
    int x;               // Pivot X coordinate (signed 16-bit wrapped)
    int y;               // Pivot Y coordinate (signed 16-bit wrapped)
    int z;               // Z-depth / layer threshold value
    int frameIndex;      // Frame index inside the referenced .gfx archive
    std::string gfxPath; // Relative path to the .gfx sprite sheet
};

/// Binary parser for Centauri CPal2D .spr sprite manifest files.
class SprDecoder {
public:
    /// Reads all 160-byte sprite records from sprFile and reverses them into back-to-front draw order.
    static std::vector<CpalSpriteDef> GetGfxPaths(const std::filesystem::path& sprFile);
};
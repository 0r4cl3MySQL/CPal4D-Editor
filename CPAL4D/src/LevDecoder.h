#pragma once

#include <string>
#include <vector>
#include <array>
#include <cstdint>

/// Single 3-byte wall or entity placement record stored in a Flappy .lev file.
struct LevEntity {
    uint8_t id = 0; // < 100 = wall tile (walls.gfx frame id-1), >= 100 = interactive entity (100..104)
    uint8_t x = 0;  // 1-based grid X coordinate
    uint8_t y = 0;  // 1-based grid Y coordinate
};

/// In-memory representation of a Centauri Flappy minigame .lev level file.
struct LevScene {
    bool isTextFormat = false;
    std::array<uint8_t, 6> header = { 0, 0, 0, 0, 0, 0 }; // Bytes 0..1 = entity count (uint16 LE), 2..5 = header params
    int gridW = 38;
    int gridH = 20;
    std::vector<uint8_t> grid; // 38 x 20 = 760 bytes (0 = solid wall, 1 = walkable path)
    std::vector<LevEntity> entities;

    // Contiguous raw binary buffer kept in sync for canvas rendering and debug inspection
    std::vector<uint8_t> rawData;

    /// Rebuilds rawData from header, grid, and entities (updating the uint16 entity count in header[0..1]).
    void RebuildRawData() {
        if (isTextFormat) return;
        uint16_t cnt = (uint16_t)entities.size();
        header[0] = (uint8_t)(cnt & 0xFF);
        header[1] = (uint8_t)((cnt >> 8) & 0xFF);
        rawData.clear();
        rawData.insert(rawData.end(), header.begin(), header.end());
        if (grid.size() < (size_t)(gridW * gridH)) grid.resize(gridW * gridH, 0);
        rawData.insert(rawData.end(), grid.begin(), grid.begin() + (gridW * gridH));
        for (const auto& e : entities) {
            rawData.push_back(e.id);
            rawData.push_back(e.x);
            rawData.push_back(e.y);
        }
    }
};

/// Binary/text parser for Centauri Flappy minigame .lev files.
class LevDecoder {
public:
    /// Parses a .lev file from disk into a LevScene structure (auto-detecting text vs. binary format).
    static LevScene Decode(const std::string& filepath);
};
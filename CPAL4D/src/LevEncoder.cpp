#include "LevEncoder.h"
#include <fstream>

// Serializes a LevScene back to disk (either verbatim text or binary 6B header + 760B grid + 3B entities).
bool LevEncoder::Encode(const LevScene& scene, const std::filesystem::path& outPath) {
    try {
        if (outPath.has_parent_path()) {
            std::filesystem::create_directories(outPath.parent_path());
        }
    }
    catch (...) { return false; }

    std::ofstream out(outPath, std::ios::binary | std::ios::trunc);
    if (!out.is_open()) return false;

    if (scene.isTextFormat) {
        out.write(reinterpret_cast<const char*>(scene.rawData.data()), scene.rawData.size());
        out.close();
        return true;
    }

    // 1. Write 6-byte header (bytes 0..1 updated with uint16 LE entity count)
    std::array<uint8_t, 6> hdr = scene.header;
    uint16_t cnt = (uint16_t)scene.entities.size();
    hdr[0] = (uint8_t)(cnt & 0xFF);
    hdr[1] = (uint8_t)((cnt >> 8) & 0xFF);
    out.write(reinterpret_cast<const char*>(hdr.data()), 6);

    // 2. Write 38x20 logical grid (760 bytes)
    const size_t gridBytes = (size_t)(scene.gridW * scene.gridH);
    std::vector<uint8_t> gridBuf(gridBytes, 0);
    std::copy(scene.grid.begin(), scene.grid.begin() + std::min(gridBytes, scene.grid.size()), gridBuf.begin());
    out.write(reinterpret_cast<const char*>(gridBuf.data()), gridBytes);

    // 3. Write 3-byte entity tuples (id, x, y)
    for (const auto& e : scene.entities) {
        uint8_t rec[3] = { e.id, e.x, e.y };
        out.write(reinterpret_cast<const char*>(rec), 3);
    }

    out.close();
    return true;
}
#include "LevDecoder.h"
#include <fstream>
#include <algorithm>

// Parses a Centauri Flappy .lev file:
//   - Auto-detects plain-text format if >80% of the first 50 bytes are printable ASCII
//   - Binary format:
//       [0x000..0x005] 6-byte header (bytes 0..1 = entity count)
//       [0x006..0x2FD] 38x20 logical grid (760 bytes: 0 = wall, 1 = path)
//       [0x2FE..EOF  ] Sequential 3-byte entity tuples (id, x, y)
LevScene LevDecoder::Decode(const std::string& filepath) {
    LevScene scene;
    std::ifstream file(filepath, std::ios::binary | std::ios::ate);
    if (!file.is_open()) return scene;

    size_t fileSize = static_cast<size_t>(file.tellg());
    file.seekg(0, std::ios::beg);
    if (fileSize == 0) return scene;

    scene.rawData.resize(fileSize);
    file.read(reinterpret_cast<char*>(scene.rawData.data()), fileSize);

    // Heuristic text-format detection
    int printable = 0;
    size_t checkLen = std::min(fileSize, (size_t)50);
    for (size_t i = 0; i < checkLen; i++) {
        uint8_t c = scene.rawData[i];
        if ((c >= 32 && c <= 126) || c == '\n' || c == '\r' || c == '\t') printable++;
    }
    scene.isTextFormat = (printable > (checkLen * 0.8));

    if (!scene.isTextFormat && fileSize >= 6) {
        for (int i = 0; i < 6; ++i) scene.header[i] = scene.rawData[i];

        const size_t gridBytes = (size_t)(scene.gridW * scene.gridH); // 760 bytes
        scene.grid.assign(gridBytes, 0);
        size_t copyLen = std::min(gridBytes, fileSize - 6);
        std::copy(scene.rawData.begin() + 6, scene.rawData.begin() + 6 + copyLen, scene.grid.begin());

        size_t entStart = 6 + gridBytes; // Offset 766
        if (fileSize > entStart) {
            for (size_t i = entStart; i + 2 < fileSize; i += 3) {
                scene.entities.push_back({ scene.rawData[i], scene.rawData[i + 1], scene.rawData[i + 2] });
            }
        }
    }

    return scene;
}
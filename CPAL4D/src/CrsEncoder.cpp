#include "CrsEncoder.h"
#include <fstream>
#include <vector>
#include <cstring>
#include <algorithm>

// Serializes a CrsScene back into the binary Centauri "CP cursors 2.2" format
// (160-byte header followed by 136-byte cursor records).
bool CrsEncoder::Encode(const std::string& filepath, const CrsScene& scene) {
    std::ofstream file(filepath, std::ios::binary);
    if (!file.is_open()) return false;

    // 1. Build 160-byte header
    std::vector<uint8_t> header(160, 0);

    const char* magic = "CP cursors 2.2\n\n";
    std::memcpy(header.data(), magic, 16);
    std::memcpy(&header[16], &scene.unk16, 4);

    // Ensure maxCursors is at least highestId + 1 so the engine allocates enough slots
    int32_t highestId = 0;
    for (const auto& c : scene.cursors) {
        if (c.id > highestId) highestId = c.id;
    }
    int32_t finalCount = std::max(scene.maxCursors, highestId + 1);
    std::memcpy(&header[20], &finalCount, 4);

    std::strncpy(reinterpret_cast<char*>(&header[24]), scene.mainGfxPath.c_str(), 64);
    std::strncpy(reinterpret_cast<char*>(&header[88]), scene.mainResPath.c_str(), 64);

    std::memcpy(&header[152], &scene.unk152, 4);
    std::memcpy(&header[156], &scene.unk156, 4);

    file.write(reinterpret_cast<const char*>(header.data()), 160);

    // 2. Write 136-byte cursor records
    for (const auto& cursor : scene.cursors) {
        std::vector<uint8_t> entry(136, 0);

        std::memcpy(&entry[0], &cursor.id, 4);
        std::memcpy(&entry[4], &cursor.frameIndex, 4);

        if (cursor.frameIndex == -1) {
            if (!cursor.aniPath.empty()) {
                std::strncpy(reinterpret_cast<char*>(&entry[8]), cursor.aniPath.c_str(), 64);
            }
            if (!cursor.resPath.empty()) {
                std::strncpy(reinterpret_cast<char*>(&entry[72]), cursor.resPath.c_str(), 64);
            }
        }
        else {
            // Restore original 128-byte binary payload for static cursors
            if (cursor.staticData.size() == 128) {
                std::memcpy(&entry[8], cursor.staticData.data(), 128);
            }
        }

        file.write(reinterpret_cast<const char*>(entry.data()), 136);
    }

    return file.good();
}
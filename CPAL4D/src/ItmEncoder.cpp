#include "ItmEncoder.h"
#include <fstream>
#include <cstring>

// Serializes an ItmScene into the binary Centauri .itm format
// (148-byte header followed by 40-byte item records).
bool ItmEncoder::Encode(const std::string& filepath, const ItmScene& scene) {
    std::ofstream file(filepath, std::ios::binary);
    if (!file.is_open()) return false;

    // 1. Write 16-byte header signature
    char headerBuf[16] = { 0 };
    std::strncpy(headerBuf, scene.header.c_str(), 15);
    file.write(headerBuf, 16);

    // 2. Write item count
    int32_t count = static_cast<int32_t>(scene.items.size());
    file.write(reinterpret_cast<const char*>(&count), 4);

    // 3. Write 64-byte GFX and RES filenames
    char gfxBuf[64] = { 0 };
    std::strncpy(gfxBuf, scene.gfxFilename.c_str(), 63);
    file.write(gfxBuf, 64);

    char resBuf[64] = { 0 };
    std::strncpy(resBuf, scene.resFilename.c_str(), 63);
    file.write(resBuf, 64);

    // 4. Write 40-byte item records
    for (const auto& item : scene.items) {
        file.write(reinterpret_cast<const char*>(&item.id), 4);
        file.write(reinterpret_cast<const char*>(&item.unk1), 4);
        file.write(reinterpret_cast<const char*>(&item.frame1), 4);
        file.write(reinterpret_cast<const char*>(&item.frame2), 4);
        file.write(reinterpret_cast<const char*>(&item.actionId1), 4);
        file.write(reinterpret_cast<const char*>(&item.actionId2), 4);
        file.write(reinterpret_cast<const char*>(&item.unk3), 4);
        file.write(reinterpret_cast<const char*>(&item.unk4), 4);
        file.write(reinterpret_cast<const char*>(&item.unk5), 4);
        file.write(reinterpret_cast<const char*>(&item.unk6), 4);
    }

    return file.good();
}
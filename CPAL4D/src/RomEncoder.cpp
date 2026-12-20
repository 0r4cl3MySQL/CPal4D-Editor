#include "RomEncoder.h"
#include <fstream>
#include <cstring>

// Serializes a RomScene into the exact 800-byte "CP roominfo 2.2" layout
// (20B magic + 8B dimensions + 6x128B layer slots + 4B trailing zero padding).
bool RomEncoder::Encode(const RomScene& scene, const std::filesystem::path& outPath) {
    std::ofstream file(outPath, std::ios::binary);
    if (!file.is_open()) return false;

    // 1. Write 20-byte header magic
    const char magic[20] = "CP roominfo 2.2\n\n\0\0";
    file.write(magic, 20);

    // 2. Write room dimensions
    file.write(reinterpret_cast<const char*>(&scene.width), 4);
    file.write(reinterpret_cast<const char*>(&scene.height), 4);

    // Writes a zero-padded 128-byte layer block (64B path + 64B archive)
    auto writeLayer = [&file](const std::string& path, const std::string& arc) {
        char pathBuf[64] = { 0 };
        char arcBuf[64] = { 0 };
        std::strncpy(pathBuf, path.c_str(), 63);
        std::strncpy(arcBuf, arc.c_str(), 63);
        file.write(pathBuf, 64);
        file.write(arcBuf, 64);
        };

    // 3. Write the 6 layer slots in fixed order (768 bytes total)
    writeLayer(scene.sprPath, scene.sprArc);
    writeLayer(scene.layPath, scene.layArc);
    writeLayer(scene.cbxPath, scene.cbxArc);
    writeLayer(scene.pthPath, scene.pthArc);
    writeLayer(scene.ansPath, scene.ansArc);
    writeLayer(scene.fltPath, scene.fltArc);

    // 4. Append 4-byte zero trailer to reach exact 800-byte file size
    uint32_t padding = 0;
    file.write(reinterpret_cast<const char*>(&padding), 4);

    return true;
}
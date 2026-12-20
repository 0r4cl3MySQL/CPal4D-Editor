#include "DefEncoder.h"
#include <fstream>
#include <cstring>
#include <filesystem>

// Serializes a DefScene back into the binary Centauri "CP mouthfile 1.0" format
// (48-byte header + entry count + 208-byte records with 0xFF emotion padding).
bool DefEncoder::Encode(const std::string& filepath, const DefScene& scene) {
    std::filesystem::path outPath(filepath);
    if (outPath.has_parent_path()) {
        std::error_code ec;
        std::filesystem::create_directories(outPath.parent_path(), ec);
    }

    std::ofstream file(outPath, std::ios::binary | std::ios::trunc);
    if (!file.is_open()) return false;

    // 1. Write 48-byte header: 19B magic + 8B phoneme table ("PMBAEIO\0") + 21B zero padding
    const char magic[] = "CP mouthfile 1.0\n\n\0";
    file.write(magic, 19);

    const char phonemes[] = "PMBAEIO\0";
    file.write(phonemes, 8);

    char headerPadding[21] = { 0 };
    file.write(headerPadding, 21);

    // 2. Write entry count
    uint32_t count = static_cast<uint32_t>(scene.entries.size());
    file.write(reinterpret_cast<const char*>(&count), 4);

    // 3. Write 208-byte lip-sync records (4B type + 64B filename + 5 x 28B emotion blocks)
    for (const auto& entry : scene.entries) {
        file.write(reinterpret_cast<const char*>(&entry.fileType), 4);

        char nameBuf[64] = { 0 };
        for (size_t i = 0; i < entry.filename.length() && i < 63; ++i) {
            nameBuf[i] = entry.filename[i];
        }
        file.write(nameBuf, 64);

        for (int e = 0; e < 5; ++e) {
            for (int p = 0; p < 7; ++p) {
                uint8_t val = static_cast<uint8_t>(entry.frames[e][p]);
                file.write(reinterpret_cast<const char*>(&val), 1);
            }
            // Pad remaining 21 bytes of each 28-byte emotion block with 0xFF
            char emotionPadding[21];
            std::memset(emotionPadding, 0xFF, 21);
            file.write(emotionPadding, 21);
        }
    }
    return file.good();
}
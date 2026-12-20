#include "CrsDecoder.h"
#include <fstream>
#include <cstring>
#include <algorithm>

// Extracts a printable ASCII string from a fixed-width buffer slice, stopping at the first null byte.
std::string CrsDecoder::ReadFixedString(const std::vector<uint8_t>& data, size_t length, size_t offset) {
    if (offset + length > data.size()) return "";

    std::string result(reinterpret_cast<const char*>(&data[offset]), length);
    size_t nullPos = result.find('\0');
    if (nullPos != std::string::npos) {
        result = result.substr(0, nullPos);
    }

    std::string clean = "";
    for (char c : result) {
        if (c >= 32 && c <= 126) clean += c;
    }
    return clean;
}

// Parses a Centauri CPal2D .crs cursor file:
//   [0x00..0x9F] 160-byte header:
//     +0x00 (16B) Magic ("CP cursors 2.2\n\n")
//     +0x10 ( 4B) unk16
//     +0x14 ( 4B) maxCursors
//     +0x18 (64B) mainGfxPath
//     +0x58 (64B) mainResPath
//     +0x98 ( 4B) unk152 (default cursor)
//     +0x9C ( 4B) unk156 (hover cursor)
//   [0xA0..EOF ] Sequential 136-byte cursor entries:
//     +0x00 ( 4B) id
//     +0x04 ( 4B) frameIndex (-1 = animated .ani, >= 0 = static GFX frame)
//     +0x08 (128B) Either 64B aniPath + 64B resPath (when animated) or preserved staticData
CrsScene CrsDecoder::Decode(const std::string& filepath) {
    CrsScene scene;
    std::ifstream file(filepath, std::ios::binary | std::ios::ate);
    if (!file.is_open()) return scene;

    size_t fileSize = static_cast<size_t>(file.tellg());
    file.seekg(0, std::ios::beg);

    std::vector<uint8_t> rawData(fileSize);
    file.read(reinterpret_cast<char*>(rawData.data()), fileSize);

    if (fileSize < 160) return scene;

    // 1. Read 160-byte file header
    scene.header = ReadFixedString(rawData, 16, 0);
    scene.unk16 = *reinterpret_cast<int32_t*>(&rawData[16]);
    scene.maxCursors = *reinterpret_cast<int32_t*>(&rawData[20]);
    scene.mainGfxPath = ReadFixedString(rawData, 64, 24);
    scene.mainResPath = ReadFixedString(rawData, 64, 88);
    scene.unk152 = *reinterpret_cast<int32_t*>(&rawData[152]);
    scene.unk156 = *reinterpret_cast<int32_t*>(&rawData[156]);

    // 2. Read 136-byte cursor entries
    size_t offset = 160;
    while (offset + 136 <= fileSize) {
        CrsEntry entry;
        entry.id = *reinterpret_cast<int32_t*>(&rawData[offset]);
        entry.frameIndex = *reinterpret_cast<int32_t*>(&rawData[offset + 4]);

        // Preserve all 128 trailing bytes verbatim for lossless static cursor re-encoding
        entry.staticData.assign(&rawData[offset + 8], &rawData[offset + 136]);

        if (entry.frameIndex == -1) {
            entry.aniPath = ReadFixedString(rawData, 64, offset + 8);
            entry.resPath = ReadFixedString(rawData, 64, offset + 72);
        }
        else {
            entry.aniPath = "";
            entry.resPath = "";
        }

        if (entry.id >= 0) {
            scene.cursors.push_back(entry);
        }

        offset += 136;
    }
    return scene;
}
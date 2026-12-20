#include "DefDecoder.h"
#include <fstream>
#include <cstring>

// Extracts printable ASCII characters up to the first null terminator or maxLen.
std::string DefDecoder::CleanFilename(const char* buffer, size_t maxLen) {
    std::string clean;
    for (size_t i = 0; i < maxLen && buffer[i] != '\0'; ++i) {
        if (buffer[i] >= 32 && buffer[i] <= 126) {
            clean += buffer[i];
        }
    }
    return clean;
}

// Parses a Centauri CPal2D .def ("CP mouthfile 1.0") lip-sync definition file:
//   [0x00..0x2F] 48-byte header (magic + "PMBAEIO\0" phoneme list + 21B padding)
//   [0x30..0x33] Entry count (uint32)
//   [0x34..EOF ] Sequential 208-byte entries:
//     +0x00 (  4B) fileType (0 = .pa, 1 = .ani)
//     +0x04 ( 64B) filename
//     +0x44 (140B) 5 emotions x 28 bytes (7 single-byte phoneme frame indices + 21B 0xFF padding)
DefScene DefDecoder::Decode(const std::string& filepath) {
    DefScene scene;
    std::ifstream file(filepath, std::ios::binary);
    if (!file.is_open()) return scene;

    // Skip the fixed 48-byte file header
    file.seekg(48, std::ios::beg);

    uint32_t entryCount = 0;
    file.read(reinterpret_cast<char*>(&entryCount), 4);
    scene.totalCount = entryCount;

    for (uint32_t i = 0; i < entryCount; ++i) {
        DefEntry entry;
        file.read(reinterpret_cast<char*>(&entry.fileType), 4);

        char nameBuf[64];
        file.read(nameBuf, 64);
        entry.filename = CleanFilename(nameBuf, 64);

        uint8_t rawFrames[140];
        file.read(reinterpret_cast<char*>(rawFrames), 140);

        for (int e = 0; e < 5; ++e) {
            uint8_t* bytePtr = &rawFrames[e * 28];
            for (int p = 0; p < 7; ++p) {
                // Each phoneme frame index is 1 byte (0xFF denotes an unassigned/empty frame)
                entry.frames[e][p] = bytePtr[p];
            }
        }
        scene.entries.push_back(entry);
    }
    return scene;
}
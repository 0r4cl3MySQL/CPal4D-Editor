#include "ItmDecoder.h"
#include <fstream>
#include <cstdio>
#include <vector>

// Reads a fixed-width null-terminated string from the binary stream.
std::string ItmDecoder::ReadFixedString(std::ifstream& file, size_t length) {
    std::vector<char> buffer(length);
    file.read(buffer.data(), length);
    return std::string(buffer.data());
}

// Parses a Centauri CPal2D .itm item database file:
//   [0x00..0x93] 148-byte header (16B magic + 4B itemCount + 64B gfxFilename + 64B resFilename)
//   [0x94..EOF ] itemCount x 40-byte item records (10 int32s each)
ItmScene ItmDecoder::Decode(const std::string& filepath) {
    ItmScene scene;
    std::ifstream file(filepath, std::ios::binary | std::ios::ate);
    if (!file.is_open()) return scene;

    size_t fileSize = static_cast<size_t>(file.tellg());
    file.seekg(0, std::ios::beg);

    // 1. Read 148-byte header
    scene.header = ReadFixedString(file, 16);
    file.read(reinterpret_cast<char*>(&scene.itemCount), 4);
    scene.gfxFilename = ReadFixedString(file, 64);
    scene.resFilename = ReadFixedString(file, 64);

    // 2. Read sequential 40-byte item records
    for (int i = 0; i < scene.itemCount; i++) {
        if (file.tellg() >= fileSize) break;

        ItmEntry item;
        file.read(reinterpret_cast<char*>(&item.id), 4);
        file.read(reinterpret_cast<char*>(&item.unk1), 4);
        file.read(reinterpret_cast<char*>(&item.frame1), 4);
        file.read(reinterpret_cast<char*>(&item.frame2), 4);
        file.read(reinterpret_cast<char*>(&item.actionId1), 4);
        file.read(reinterpret_cast<char*>(&item.actionId2), 4);
        file.read(reinterpret_cast<char*>(&item.unk3), 4);
        file.read(reinterpret_cast<char*>(&item.unk4), 4);
        file.read(reinterpret_cast<char*>(&item.unk5), 4);
        file.read(reinterpret_cast<char*>(&item.unk6), 4);

        scene.items.push_back(item);
    }
    return scene;
}
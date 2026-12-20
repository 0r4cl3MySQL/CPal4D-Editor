#include "DskDecoder.h"
#include <fstream>
#include <iostream>

// Reads a 32-bit signed integer at the given byte offset in the file stream.
int32_t DskDecoder::ReadInt(std::ifstream& file, size_t offset) {
    file.seekg(offset, std::ios::beg);
    int32_t val = 0;
    file.read(reinterpret_cast<char*>(&val), 4);
    return val;
}

// Reads a 16-byte rectangle (left, top, right, bottom) and converts it to (x, y, width, height).
wxRect2DDouble DskDecoder::ReadRect(std::ifstream& file, size_t offset) {
    int32_t left = ReadInt(file, offset);
    int32_t top = ReadInt(file, offset + 4);
    int32_t right = ReadInt(file, offset + 8);
    int32_t bottom = ReadInt(file, offset + 12);

    return wxRect2DDouble(left, top, right - left, bottom - top);
}

// Parses a Centauri CPal2D .dsk interface layout file from fixed binary offsets:
//   [0x0000..0x000F] 16-byte header string
//   [0x00B0] topBar, [0x00C0] extendedBar, [0x00E0] leftZone, [0x00F0] rightZone, [0x0184] bottomZone
//   [0x0110] bgColor (RGB), [0x016C] textColor (RGB)
DskScene DskDecoder::Decode(const std::string& filepath) {
    DskScene scene;
    std::ifstream file(filepath, std::ios::binary);
    if (!file.is_open()) return scene;

    std::vector<char> headBuf(16);
    file.read(headBuf.data(), 16);
    scene.header = std::string(headBuf.data());

    scene.topBar = ReadRect(file, 176);       // Offset 0x00B0
    scene.extendedBar = ReadRect(file, 192);  // Offset 0x00C0
    scene.leftZone = ReadRect(file, 224);     // Offset 0x00E0
    scene.rightZone = ReadRect(file, 240);    // Offset 0x00F0
    scene.bottomZone = ReadRect(file, 388);   // Offset 0x0184

    int32_t bgRaw = ReadInt(file, 272);       // Offset 0x0110
    scene.bgColor = wxColour((bgRaw >> 16) & 0xFF, (bgRaw >> 8) & 0xFF, bgRaw & 0xFF);

    int32_t textRaw = ReadInt(file, 364);     // Offset 0x016C
    scene.textColor = wxColour((textRaw >> 16) & 0xFF, (textRaw >> 8) & 0xFF, textRaw & 0xFF);

    return scene;
}
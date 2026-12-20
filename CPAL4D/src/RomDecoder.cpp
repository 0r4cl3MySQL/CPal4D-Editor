#include "RomDecoder.h"
#include <fstream>
#include <vector>

// Parses a Centauri CPal2D .rom ("CP roominfo 2.2") room descriptor file:
//   [0x000..0x013] 20-byte header ("CP roominfo 2.2\n\n\0\0\0")
//   [0x014..0x01B] Room dimensions (uint32 width, uint32 height)
//   [0x01C..0x31B] 6 x 128-byte layer slots (64B path + 64B archive): SPR, LAY, CBX, PTH, ANS, FLT
RomScene RomDecoder::Decode(const std::filesystem::path& romFile) {
    RomScene scene;
    if (!std::filesystem::exists(romFile)) return scene;

    std::ifstream file(romFile, std::ios::binary);
    if (!file.is_open()) return scene;

    // 1. Read 20-byte file magic
    char magic[20];
    file.read(magic, 20);

    // 2. Read logical room width and height
    file.read(reinterpret_cast<char*>(&scene.width), 4);
    file.read(reinterpret_cast<char*>(&scene.height), 4);

    // Reads a 128-byte layer block (64B asset path + 64B archive name)
    auto readLayer = [&file](std::string& outPath, std::string& outArc) {
        char pathBuf[64] = { 0 };
        char arcBuf[64] = { 0 };
        file.read(pathBuf, 64);
        file.read(arcBuf, 64);
        outPath = std::string(pathBuf);
        outArc = std::string(arcBuf);
        };

    // 3. Read the 6 fixed layer reference slots
    if (file.peek() != EOF) readLayer(scene.sprPath, scene.sprArc);
    if (file.peek() != EOF) readLayer(scene.layPath, scene.layArc);
    if (file.peek() != EOF) readLayer(scene.cbxPath, scene.cbxArc);
    if (file.peek() != EOF) readLayer(scene.pthPath, scene.pthArc);
    if (file.peek() != EOF) readLayer(scene.ansPath, scene.ansArc);
    if (file.peek() != EOF) readLayer(scene.fltPath, scene.fltArc);

    return scene;
}
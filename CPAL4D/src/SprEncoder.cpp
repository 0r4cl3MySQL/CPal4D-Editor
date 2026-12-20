#include "SprEncoder.h"
#include <fstream>
#include <cstring>
#include <algorithm>

#pragma pack(push, 1)
struct SprBlock160 {
    int32_t id;
    int32_t vis;
    int32_t x;
    int32_t y;
    int32_t z;
    int32_t frameIndex;
    int32_t flag;
    char gfxPath[132];
};

struct SprFilterBlock40 {
    int32_t size = 40; // 0x28
    int32_t type = 8;  // 0x08 (default empty filter)
    int32_t reserved[8] = { 0 };
};
#pragma pack(pop)

// Encodes LoadedSprFrame records into the binary "CP defsprites 1.4" format:
//   - Reverses frames back into engine order [foreground..background]
//   - Zero-initializes each 160-byte block and normalizes GFX paths to backslashes
//   - Appends one mandatory 40-byte default filter block per sprite
bool SprEncoder::Encode(const std::string& savePath, const std::vector<LoadedSprFrame>& frames) {
    std::ofstream outFile(savePath, std::ios::binary);
    if (!outFile.is_open()) return false;

    const char header[20] = { 'C', 'P', ' ', 'd', 'e', 'f', 's', 'p', 'r', 'i', 't', 'e', 's', ' ', '1', '.', '4', '\n', '\n', '\0' };
    outFile.write(header, 20);

    uint32_t count = static_cast<uint32_t>(frames.size());
    outFile.write(reinterpret_cast<const char*>(&count), 4);

    // Reverse from canvas order [background..foreground] back to engine order [foreground..background]
    auto engineOrderedFrames = frames;
    std::reverse(engineOrderedFrames.begin(), engineOrderedFrames.end());

    // 1. Write 160-byte sprite records
    for (const auto& f : engineOrderedFrames) {
        SprBlock160 block = { 0 };
        block.id = f.sprId;
        block.vis = f.vis;
        block.x = f.x;
        block.y = f.y;
        block.z = f.z;
        block.frameIndex = f.frameIndex;
        block.flag = -1;

        std::string enginePath = f.gfxPath;
        std::replace(enginePath.begin(), enginePath.end(), '/', '\\');
        std::strncpy(block.gfxPath, enginePath.c_str(), 131);

        outFile.write(reinterpret_cast<const char*>(&block), 160);
    }

    // 2. Write mandatory 40-byte filter blocks
    for (size_t i = 0; i < engineOrderedFrames.size(); ++i) {
        SprFilterBlock40 filter;
        outFile.write(reinterpret_cast<const char*>(&filter), 40);
    }

    outFile.close();
    return true;
}
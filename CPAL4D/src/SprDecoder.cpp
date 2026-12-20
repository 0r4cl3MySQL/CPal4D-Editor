#include "SprDecoder.h"
#include <fstream>
#include <algorithm>
#include <cstring>
#include <cstdint>

#pragma pack(push, 1)
struct SprBlock160 {
    int32_t id;
    int32_t vis;
    int32_t x;
    int32_t y;
    int32_t z;
    int32_t frameIndex;
    int32_t flag; // Usually -1
    char gfxPath[132];
};
#pragma pack(pop)

// Decodes a Centauri CPal2D .spr file ("CP defsprites 1.4", 20-byte header + uint32 count + N x 160B blocks)
// and reverses the list so background sprites sit at index 0 for back-to-front rendering.
std::vector<CpalSpriteDef> SprDecoder::GetGfxPaths(const std::filesystem::path& sprFile) {
    std::vector<CpalSpriteDef> sprites;
    if (!std::filesystem::exists(sprFile)) return sprites;

    std::ifstream file(sprFile, std::ios::binary);
    if (!file.is_open()) return sprites;

    char header[20];
    file.read(header, 20);
    if (std::string(header, 17) != "CP defsprites 1.4") return sprites;

    uint32_t count = 0;
    file.read(reinterpret_cast<char*>(&count), 4);

    for (uint32_t i = 0; i < count; ++i) {
        SprBlock160 block;
        file.read(reinterpret_cast<char*>(&block), 160);
        if (!file) break;

        CpalSpriteDef def;
        def.id = block.id;
        def.vis = block.vis;
        def.x = block.x > 32767 ? block.x - 65536 : block.x;
        def.y = block.y > 32767 ? block.y - 65536 : block.y;
        def.z = block.z;
        def.frameIndex = block.frameIndex;

        char safePath[133] = { 0 };
        std::memcpy(safePath, block.gfxPath, 132);
        def.gfxPath = std::string(safePath);

        sprites.push_back(def);
    }

    // Reverse from engine order [foreground..background] to canvas draw order [background..foreground]
    std::reverse(sprites.begin(), sprites.end());

    return sprites;
}
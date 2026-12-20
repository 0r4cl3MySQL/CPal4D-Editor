#include "LayDecoder.h"
#include <fstream>
#include <cstring>

// Parses a Centauri CPal2D .lay parallax file (matching sub_516540):
//   [0x00..0x10] 17-byte magic ("CP layers 1.01\n\n\0")
//   [0x11..0x13] 3-byte header padding
//   [0x14..0x17] Layer count (int32)
//   [0x18..EOF ] Sequential 16-byte layer records (layerId, scaleX, scaleY, thresholdId)
LayScene LayDecoder::Decode(const std::filesystem::path& layFile) {
    LayScene scene;
    if (!std::filesystem::exists(layFile)) return scene;

    std::ifstream file(layFile, std::ios::binary);
    if (!file.is_open()) return scene;

    std::vector<unsigned char> buffer(
        (std::istreambuf_iterator<char>(file)),
        std::istreambuf_iterator<char>()
    );
    scene.rawData = buffer;

    if (buffer.size() < 0x18) return scene;

    // 1. Extract clean ASCII header string and 3-byte padding
    size_t hdrEnd = 0;
    while (hdrEnd < 0x11 && buffer[hdrEnd] != '\0' && buffer[hdrEnd] != '\r' && buffer[hdrEnd] != '\n') {
        hdrEnd++;
    }
    scene.header.assign(reinterpret_cast<const char*>(buffer.data()), hdrEnd);
    std::memcpy(scene.headerPadding, &buffer[0x11], 3);

    int32_t count = 0;
    std::memcpy(&count, &buffer[0x14], sizeof(int32_t));
    if (count < 0) count = 0;
    scene.layerCount = count;

    // 2. Read sequential 16-byte parallax layer records
    size_t offset = 0x18;
    for (int i = 0; i < scene.layerCount; ++i) {
        if (offset + 16 > buffer.size()) break;

        LayLayer layer;
        std::memcpy(&layer.layerId, &buffer[offset + 0x00], sizeof(int32_t));
        std::memcpy(&layer.scaleX, &buffer[offset + 0x04], sizeof(float));
        std::memcpy(&layer.scaleY, &buffer[offset + 0x08], sizeof(float));
        std::memcpy(&layer.thresholdId, &buffer[offset + 0x0C], sizeof(int32_t));
        layer.SyncLegacyAliases();

        scene.layers.push_back(layer);
        offset += 16;
    }

    scene.layerCount = static_cast<int>(scene.layers.size());
    return scene;
}
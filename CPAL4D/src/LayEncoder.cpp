#include "LayEncoder.h"
#include <fstream>
#include <vector>
#include <cstring>
#include <algorithm>

// Serializes a LayScene into the binary Centauri "CP layers 1.01" format,
// sorting records descending by thresholdId so the engine's backward scan (sub_516400) resolves correctly.
bool LayEncoder::EncodeToFile(const LayScene& scene, const std::filesystem::path& outputPath) {
    std::error_code ec;
    if (outputPath.has_parent_path()) {
        std::filesystem::create_directories(outputPath.parent_path(), ec);
    }

    std::ofstream file(outputPath, std::ios::binary | std::ios::trunc);
    if (!file.is_open()) return false;

    // 1. Build 24-byte header: "CP layers 1.01\n\n\0" + 3B padding + int32 layerCount
    uint8_t headerBuf[0x18];
    std::memset(headerBuf, 0, sizeof(headerBuf));

    const char* magic = "CP layers 1.01\n\n";
    std::memcpy(headerBuf, magic, 16);
    headerBuf[16] = '\0';
    std::memcpy(&headerBuf[0x11], scene.headerPadding, 3);

    std::vector< LayLayer > sortedLayers = scene.layers;
    std::stable_sort(sortedLayers.begin(), sortedLayers.end(), [](const LayLayer& a, const LayLayer& b) {
        return a.thresholdId > b.thresholdId;
        });

    int32_t count = static_cast<int32_t>(sortedLayers.size());
    std::memcpy(&headerBuf[0x14], &count, sizeof(int32_t));

    file.write(reinterpret_cast<const char*>(headerBuf), sizeof(headerBuf));

    // 2. Write 16-byte layer records (keeping +0x00 layerId and +0x0C thresholdId identical)
    for (const auto& layer : sortedLayers) {
        int32_t layerId = layer.thresholdId;
        float scaleX = layer.scaleX;
        float scaleY = layer.scaleY;
        int32_t thresholdId = layer.thresholdId;

        file.write(reinterpret_cast<const char*>(&layerId), sizeof(int32_t));
        file.write(reinterpret_cast<const char*>(&scaleX), sizeof(float));
        file.write(reinterpret_cast<const char*>(&scaleY), sizeof(float));
        file.write(reinterpret_cast<const char*>(&thresholdId), sizeof(int32_t));
    }

    return file.good();
}
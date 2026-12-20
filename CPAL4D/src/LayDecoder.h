#pragma once

#include <string>
#include <vector>
#include <filesystem>
#include <cstdint>

/// Single 16-byte parallax layer record parsed from a Centauri .lay file (sub_516540 / sub_516400).
struct LayLayer {
    int32_t layerId = 0;       // +0x00: Layer / Sprite ID (e.g. 23, 22)
    float scaleX = 0.0f;       // +0x04: Horizontal parallax scroll multiplier (e.g. 0.25f, 0.55f)
    float scaleY = 0.0f;       // +0x08: Vertical parallax scroll multiplier (e.g. 0.0f)
    int32_t thresholdId = 0;   // +0x0C: Z-Depth / Sprite threshold compared in sub_516400

    bool isVisible = true;     // Editor-only visibility toggle

    // Legacy compatibility aliases used by RomCanvas
    int unknown = 0;
    int spriteIdA = 0;
    int spriteIdB = 0;
    float zDepth = 0.0f;

    /// Synchronizes legacy compatibility aliases from the primary binary fields.
    void SyncLegacyAliases() {
        unknown = layerId;
        spriteIdA = layerId;
        spriteIdB = thresholdId;
        zDepth = scaleX;
    }
};

/// In-memory representation of a Centauri .lay room parallax definition file.
struct LayScene {
    std::string header = "CP layers 1.01";
    uint8_t headerPadding[3] = { 0, 0, 0 };
    int layerCount = 0;
    std::vector<unsigned char> rawData;
    std::vector<LayLayer> layers;
};

/// Binary parser for Centauri CPal2D .lay parallax layer files.
class LayDecoder {
public:
    /// Parses a binary .lay file from disk into a LayScene structure.
    static LayScene Decode(const std::filesystem::path& layFile);
};
#include "CinEncoder.h"
#include <fstream>
#include <cstring>
#include <algorithm>

// Serializes a CinScene back into the binary Centauri .cin format, writing the 270-byte
// fixed-string blocks, 2-byte alignment padding, 7 configuration ints, and preserved trailing payload.
bool CinEncoder::Encode(const std::string& filepath, const CinScene& scene) {
    std::ofstream file(filepath, std::ios::binary);
    if (!file.is_open()) return false;

    // Zero-fills the fixed 64-byte buffer before copying the string to avoid leftover garbage bytes
    auto applyString = [](std::vector<uint8_t>& raw, const std::string& str) {
        std::fill(raw.begin(), raw.end(), 0);
        std::memcpy(raw.data(), str.c_str(), std::min(raw.size() - 1, str.length()));
        };

    CinScene outScene = scene;
    applyString(outScene.rawRegKey, scene.regKey);
    applyString(outScene.rawGameName, scene.gameName);
    applyString(outScene.rawWindowTitle, scene.windowTitle);

    // 1. Write fixed-width string blocks (14 + 64 + 64 + 64 + 64 = 270 bytes)
    file.write(reinterpret_cast<const char*>(outScene.rawHeader.data()), 14);
    file.write(reinterpret_cast<const char*>(outScene.rawRegKey.data()), 64);
    file.write(reinterpret_cast<const char*>(outScene.rawGameName.data()), 64);
    file.write(reinterpret_cast<const char*>(outScene.rawWindowTitle.data()), 64);
    file.write(reinterpret_cast<const char*>(outScene.rawMagicString.data()), 64);

    // 2. Write 2-byte alignment padding (offsets 270..271)
    uint16_t padding = 0;
    file.write(reinterpret_cast<const char*>(&padding), 2);

    // 3. Write 7 engine configuration integers (offsets 272..299)
    file.write(reinterpret_cast<const char*>(&outScene.memoryLimit), 4);
    file.write(reinterpret_cast<const char*>(&outScene.width), 4);
    file.write(reinterpret_cast<const char*>(&outScene.height), 4);
    file.write(reinterpret_cast<const char*>(&outScene.bpp), 4);
    file.write(reinterpret_cast<const char*>(&outScene.audioChannels), 4);
    file.write(reinterpret_cast<const char*>(&outScene.audioSampleRate), 4);
    file.write(reinterpret_cast<const char*>(&outScene.audioBits), 4);

    // 4. Write the preserved trailing file-dependency payload starting at offset 300
    if (!outScene.rawFileArray.empty()) {
        file.write(reinterpret_cast<const char*>(outScene.rawFileArray.data()), outScene.rawFileArray.size());
    }

    return file.good();
}
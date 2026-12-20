#include "PaEncoder.h"
#include <fstream>
#include <vector>
#include <cstring>

// Serializes a PaScene into the binary Centauri .pa format
// (16B header + 64B gfxPath + 64B resPath + 196B metadata + 24B action records).
bool PaEncoder::Encode(PaScene& scene, const std::filesystem::path& outputPath) {
    std::ofstream file(outputPath, std::ios::binary | std::ios::trunc);
    if (!file.is_open()) return false;

    // 1. Write 4-byte-aligned header
    std::string header = scene.header;
    if (header.empty()) header = "CP paction 2.5\n\n";
    file.write(header.c_str(), header.length());

    int mod = header.length() % 4;
    int paddingLen = (mod != 0) ? (4 - mod) : 0;
    if (paddingLen > 0) {
        std::vector<char> padding(paddingLen, 0x00);
        file.write(padding.data(), paddingLen);
    }

    // 2. Write 64-byte GFX path (offset +1 preserves the leading null byte expected by CPal2D)
    char gfxBuf[64] = { 0 };
    if (!scene.gfxPath.empty()) {
#ifdef _WIN32
        strncpy_s(gfxBuf + 1, 63, scene.gfxPath.c_str(), _TRUNCATE);
#else
        strncpy_s(gfxBuf + 1, scene.gfxPath.c_str(), 62);
#endif
    }
    file.write(gfxBuf, 64);

    // 3. Write 64-byte RES path
    char resBuf[64] = { 0 };
    if (!scene.resPath.empty()) {
#ifdef _WIN32
        strncpy_s(resBuf, 64, scene.resPath.c_str(), _TRUNCATE);
#else
        strncpy_s(resBuf, scene.resPath.c_str(), 63);
#endif
    }
    file.write(resBuf, 64);

    // 4. Synchronize frameCounts and write 196-byte metadata dictionary
    for (int s = 0; s < 8; s++) {
        if (s < scene.sequences.size()) {
            scene.metadata.frameCounts[s] = scene.sequences[s].size();
        }
        else {
            scene.metadata.frameCounts[s] = 0;
        }
    }

    file.write(reinterpret_cast<const char*>(&scene.metadata.unknown1), 4);
    file.write(reinterpret_cast<const char*>(&scene.metadata.sequenceCount), 4);
    file.write(reinterpret_cast<const char*>(&scene.metadata.unknown3), 4);
    file.write(reinterpret_cast<const char*>(&scene.metadata.unknown4), 4);

    for (int i = 0; i < 8; i++) file.write(reinterpret_cast<const char*>(&scene.metadata.angles[i]), 8);
    for (int i = 0; i < 8; i++) file.write(reinterpret_cast<const char*>(&scene.metadata.frameCounts[i]), 4);
    for (int i = 0; i < 8; i++) file.write(reinterpret_cast<const char*>(&scene.metadata.collision[i]), 4);
    for (int i = 0; i < 13; i++) file.write(reinterpret_cast<const char*>(&scene.metadata.padding[i]), 4);

    // 5. Write sequential 24-byte PaAction records for each sequence
    for (size_t s = 0; s < 8 && s < scene.sequences.size(); s++) {
        for (const auto& action : scene.sequences[s]) {
            file.write(reinterpret_cast<const char*>(&action.gfxFrameIndex), sizeof(int));
            file.write(reinterpret_cast<const char*>(&action.delay), sizeof(int));
            file.write(reinterpret_cast<const char*>(&action.seqCounter), sizeof(int));
            file.write(reinterpret_cast<const char*>(&action.moveY), sizeof(int));
            file.write(reinterpret_cast<const char*>(&action.eventId), sizeof(int));
            file.write(reinterpret_cast<const char*>(&action.param), sizeof(int));
        }
    }

    return file.good();
}
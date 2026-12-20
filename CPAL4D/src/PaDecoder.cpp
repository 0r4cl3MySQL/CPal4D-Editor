#include "PaDecoder.h"
#include <fstream>
#include <algorithm>

// Parses a Centauri CPal2D .pa animation script:
//   [0x00..0x0F] 16-byte header ("CP paction 2.5\n\n")
//   [0x10..0x4F] 64-byte GFX sprite-sheet path
//   [0x50..0x8F] 64-byte RES archive path
//   [0x90..0x153] 196-byte PaMetadata dictionary (angles, frameCounts[8], collision[8], padding)
//   [0x154..EOF ] 8 sequences of frameCounts[s] x 24-byte PaAction records
PaScene PaDecoder::Decode(const std::filesystem::path& paFile) {
    PaScene scene;
    if (!std::filesystem::exists(paFile)) return scene;

    std::ifstream file(paFile, std::ios::binary);
    if (!file.is_open()) return scene;

    std::vector<unsigned char> buffer((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    if (buffer.size() < 340) return scene;

    // 1. Read fixed 16-byte header
    for (int i = 0; i < 16; i++) {
        scene.header += buffer[i];
    }

    // Extracts a clean ASCII path from a 64-byte slot, skipping leading null bytes
    // and stopping at the first null terminator after text to ignore trailing garbage.
    auto extractPath = [&](int startOffset) {
        std::string path = "";
        bool started = false;
        for (int i = 0; i < 64; i++) {
            char c = buffer[startOffset + i];
            if (c != 0) {
                started = true;
                if (c >= 32 && c <= 126) path += c;
            }
            else if (started) {
                break;
            }
        }
        return path;
        };

    // 2. Read GFX and RES paths
    scene.gfxPath = extractPath(16);
    scene.resPath = extractPath(80);

    // 3. Read 196-byte metadata dictionary starting at offset 144 (0x90)
    size_t offset = 144;
    if (offset + 196 <= buffer.size()) {
        scene.metadata.unknown1 = *reinterpret_cast<int*>(&buffer[offset]); offset += 4;
        scene.metadata.sequenceCount = *reinterpret_cast<int*>(&buffer[offset]); offset += 4;
        scene.metadata.unknown3 = *reinterpret_cast<int*>(&buffer[offset]); offset += 4;
        scene.metadata.unknown4 = *reinterpret_cast<int*>(&buffer[offset]); offset += 4;

        for (int i = 0; i < 8; i++) { scene.metadata.angles[i] = *reinterpret_cast<double*>(&buffer[offset]); offset += 8; }
        for (int i = 0; i < 8; i++) { scene.metadata.frameCounts[i] = *reinterpret_cast<int*>(&buffer[offset]); offset += 4; }
        for (int i = 0; i < 8; i++) { scene.metadata.collision[i] = *reinterpret_cast<int*>(&buffer[offset]); offset += 4; }
        for (int i = 0; i < 13; i++) { scene.metadata.padding[i] = *reinterpret_cast<int*>(&buffer[offset]); offset += 4; }
    }

    // 4. Read up to 8 sequences of 24-byte PaAction records using metadata.frameCounts
    for (int s = 0; s < 8; s++) {
        std::vector<PaAction> currentSeq;
        int frameCount = scene.metadata.frameCounts[s];

        for (int i = 0; i < frameCount; i++) {
            if (offset + 24 > buffer.size()) break;

            PaAction action;
            action.gfxFrameIndex = *reinterpret_cast<int*>(&buffer[offset]);
            action.delay = *reinterpret_cast<int*>(&buffer[offset + 4]);
            action.seqCounter = *reinterpret_cast<int*>(&buffer[offset + 8]);
            action.moveY = *reinterpret_cast<int*>(&buffer[offset + 12]);
            action.eventId = *reinterpret_cast<int*>(&buffer[offset + 16]);
            action.param = *reinterpret_cast<int*>(&buffer[offset + 20]);
            offset += 24;

            currentSeq.push_back(action);
        }
        scene.sequences.push_back(currentSeq);
    }

    return scene;
}
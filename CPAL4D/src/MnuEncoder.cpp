#include "MnuEncoder.h"
#include <fstream>
#include <vector>
#include <cstring>

// Patches modified, deleted, and newly created hitboxes into a copy of sourcePath.
// Freed slots are zeroed first so newly created hitboxes (id >= 9000) can claim free 16-byte slots in 0x318..0x4E8.
bool MnuEncoder::Encode(MnuScene& scene, const std::filesystem::path& sourcePath, const std::filesystem::path& destPath) {
    std::ifstream inFile(sourcePath, std::ios::binary | std::ios::ate);
    if (!inFile.is_open()) return false;

    std::streamsize size = inFile.tellg();
    inFile.seekg(0, std::ios::beg);

    std::vector<char> buffer(size);
    if (!inFile.read(buffer.data(), size)) return false;
    inFile.close();

    // 1. Zero out deleted hitbox slots first to free space for new ones
    for (auto& btn : scene.buttons) {
        if (!btn.isActive && btn.id > 0 && btn.id < 9000) {
            int32_t zero = 0;
            std::memcpy(buffer.data() + btn.id, &zero, 4);
            std::memcpy(buffer.data() + btn.id + 4, &zero, 4);
            std::memcpy(buffer.data() + btn.id + 8, &zero, 4);
            std::memcpy(buffer.data() + btn.id + 12, &zero, 4);
        }
    }

    // 2. Write active hitboxes, allocating free 16-byte slots in 0x318..0x4E8 for new hitboxes (id >= 9000)
    for (auto& btn : scene.buttons) {
        if (!btn.isActive) continue;

        int targetOffset = btn.id;

        if (targetOffset >= 9000) {
            targetOffset = -1;
            for (size_t i = 0x318; i < 0x4E8; i += 16) {
                if (i + 16 > size) break;

                bool isEmpty = true;
                for (int j = 0; j < 16; j++) {
                    if (buffer[i + j] != 0x00) { isEmpty = false; break; }
                }

                if (isEmpty) {
                    targetOffset = static_cast<int>(i);
                    btn.id = targetOffset;
                    buffer[i] = 0xFF; // Mark slot claimed
                    break;
                }
            }
        }

        if (targetOffset != -1 && targetOffset + 16 <= size) {
            int32_t x1 = btn.rectX1;
            int32_t y1 = btn.rectY1;
            int32_t x2 = btn.rectX2;
            int32_t y2 = btn.rectY2;

            std::memcpy(buffer.data() + targetOffset, &x1, 4);
            std::memcpy(buffer.data() + targetOffset + 4, &y1, 4);
            std::memcpy(buffer.data() + targetOffset + 8, &x2, 4);
            std::memcpy(buffer.data() + targetOffset + 12, &y2, 4);
        }
    }

    std::ofstream outFile(destPath, std::ios::binary);
    if (!outFile.is_open()) return false;
    outFile.write(buffer.data(), size);
    outFile.close();

    return true;
}
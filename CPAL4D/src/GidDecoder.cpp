#include "GidDecoder.h"
#include <fstream>
#include <algorithm>

// Searches for an ASCII substring within a binary buffer starting at startPos.
size_t GidFindInBuffer(const std::vector<unsigned char>& buffer, const std::string& target, size_t startPos = 0) {
    for (size_t i = startPos; i <= buffer.size() - target.length(); i++) {
        bool match = true;
        for (size_t j = 0; j < target.length(); j++) {
            if (buffer[i + j] != (unsigned char)target[j]) { match = false; break; }
        }
        if (match) return i;
    }
    return std::string::npos;
}

// Parses a Centauri CPal2D .gid ("CP globalidfile 1.1") file:
//   - Text header terminated by "\n\n" (or "\r\n\r\n"), padded to a 4-byte boundary
//   - Entry count (int32)
//   - Sequential 16-byte entries: id, partIndex, type (character ID), flag
GidScene GidDecoder::Decode(const std::filesystem::path& gidFile) {
    GidScene scene;

    if (!std::filesystem::exists(gidFile)) return scene;
    std::ifstream file(gidFile, std::ios::binary);
    if (!file.is_open()) return scene;

    std::vector<unsigned char> buffer((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    if (buffer.size() < 16) return scene;

    // 1. Locate the "CP " header terminator and align to a 4-byte boundary
    size_t magicIdx = GidFindInBuffer(buffer, "CP ");
    if (magicIdx == std::string::npos) return scene;

    size_t headerEnd = GidFindInBuffer(buffer, "\n\n", magicIdx);
    int newlineLen = 2;

    if (headerEnd == std::string::npos) {
        headerEnd = GidFindInBuffer(buffer, "\r\n\r\n", magicIdx);
        newlineLen = 4;
    }
    if (headerEnd == std::string::npos) {
        headerEnd = magicIdx;
        while (headerEnd < buffer.size() && buffer[headerEnd] >= 0x20 && buffer[headerEnd] <= 0x7E) headerEnd++;
        newlineLen = 0;
    }

    headerEnd += newlineLen;
    int mod = headerEnd % 4;
    size_t startIdx = headerEnd + (mod != 0 ? 4 - mod : 0);
    if (startIdx + 4 > buffer.size()) return scene;

    // 2. Read sequential 16-byte GID records
    scene.totalCount = *reinterpret_cast<int*>(&buffer[startIdx]);
    size_t currentPtr = startIdx + 4;

    for (int i = 0; i < scene.totalCount; i++) {
        if (currentPtr + 16 > buffer.size()) break;

        GidEntry entry;
        entry.id = *reinterpret_cast<int*>(&buffer[currentPtr]);
        entry.partIndex = *reinterpret_cast<int*>(&buffer[currentPtr + 4]);
        entry.type = *reinterpret_cast<int*>(&buffer[currentPtr + 8]);
        entry.flag = *reinterpret_cast<int*>(&buffer[currentPtr + 12]);

        // Skip trailing all-zero sentinel record if present at EOF
        if (entry.id == 0 && entry.partIndex == 0 && entry.type == 0 && entry.flag == 0 && i == scene.totalCount - 1) {
            currentPtr += 16;
            continue;
        }

        scene.entries.push_back(entry);
        currentPtr += 16;
    }

    return scene;
}
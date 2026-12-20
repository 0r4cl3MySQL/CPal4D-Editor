#include "PidDecoder.h"
#include <fstream>

// Finds the first byte offset of target inside buffer starting at startPos, or npos if not found.
size_t PidFindInBuffer(const std::vector<unsigned char>& buffer, const std::string& target, size_t startPos = 0) {
    for (size_t i = startPos; i <= buffer.size() - target.length(); i++) {
        bool match = true;
        for (size_t j = 0; j < target.length(); j++) {
            if (buffer[i + j] != (unsigned char)target[j]) { match = false; break; }
        }
        if (match) return i;
    }
    return std::string::npos;
}

// Parses a Centauri CPal2D .pid file:
//   - Header: "CP personidfile 1.0\n\n" (16B/entry) or "1.1\n\n" (20B/entry), padded to 4-byte alignment
//   - Entry count (int32)
//   - Sequential records: characterId (int32), unk1 (int32), RGBA (4B), shad (int32), [v1.1: fontId (int32)]
PidScene PidDecoder::Decode(const std::filesystem::path& pidFile) {
    PidScene scene;

    if (!std::filesystem::exists(pidFile)) return scene;
    std::ifstream file(pidFile, std::ios::binary);
    if (!file.is_open()) return scene;

    std::vector<unsigned char> buffer((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    if (buffer.size() < 16) return scene;

    size_t magicIdx = PidFindInBuffer(buffer, "CP personidfile ");
    if (magicIdx == std::string::npos) return scene;

    bool isV11 = PidFindInBuffer(buffer, "1.1", magicIdx) < magicIdx + 25;
    scene.version = isV11 ? "1.1" : "1.0";
    int byteStep = isV11 ? 20 : 16;

    size_t headerEnd = PidFindInBuffer(buffer, "\n\n", magicIdx);
    int newlineLen = 2;

    if (headerEnd == std::string::npos) {
        headerEnd = PidFindInBuffer(buffer, "\r\n\r\n", magicIdx);
        newlineLen = 4;
    }

    headerEnd += newlineLen;
    int mod = headerEnd % 4;
    size_t startIdx = headerEnd + (mod != 0 ? 4 - mod : 0);
    if (startIdx + 4 > buffer.size()) return scene;

    scene.totalCount = *reinterpret_cast<int*>(&buffer[startIdx]);
    size_t currentPtr = startIdx + 4;

    for (int i = 0; i < scene.totalCount; i++) {
        if (currentPtr + byteStep > buffer.size()) break;

        PidEntry entry;
        entry.characterId = *reinterpret_cast<int*>(&buffer[currentPtr]);
        entry.unk1 = *reinterpret_cast<int*>(&buffer[currentPtr + 4]);

        unsigned char r = buffer[currentPtr + 8];
        unsigned char g = buffer[currentPtr + 9];
        unsigned char b = buffer[currentPtr + 10];
        entry.color = wxColour(r, g, b);

        entry.shad = *reinterpret_cast<int*>(&buffer[currentPtr + 12]);
        entry.fontId = isV11 ? *reinterpret_cast<int*>(&buffer[currentPtr + 16]) : -1;

        scene.entries.push_back(entry);
        currentPtr += byteStep;
    }

    return scene;
}
#include "FtiDecoder.h"
#include <fstream>

// Searches for an ASCII substring within a binary buffer starting at startPos.
size_t FtiFindInBuffer(const std::vector<unsigned char>& buffer, const std::string& target, size_t startPos = 0) {
    for (size_t i = startPos; i <= buffer.size() - target.length(); i++) {
        bool match = true;
        for (size_t j = 0; j < target.length(); j++) {
            if (buffer[i + j] != (unsigned char)target[j]) { match = false; break; }
        }
        if (match) return i;
    }
    return std::string::npos;
}

// Parses a Centauri CPal2D .fti font-info file:
//   [0x00..startIdx-1] Header ending with "\n\n" (or "\r\n\r\n"), 4-byte aligned (preserved in rawHeader)
//   [startIdx..+3    ] Font entry count (int32)
//   [startIdx+4..EOF ] Sequential 64-byte font blocks (id + Win32 LOGFONT-style fields + 32B faceName)
FtiScene FtiDecoder::Decode(const std::filesystem::path& ftiFile) {
    FtiScene scene;

    if (!std::filesystem::exists(ftiFile)) return scene;
    std::ifstream file(ftiFile, std::ios::binary);
    if (!file.is_open()) return scene;

    std::vector<unsigned char> buffer((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    if (buffer.size() < 16) return scene;

    // Locate the "CP " header terminator and align to a 4-byte boundary
    size_t magicIdx = FtiFindInBuffer(buffer, "CP ");
    if (magicIdx == std::string::npos) return scene;

    size_t headerEnd = FtiFindInBuffer(buffer, "\n\n", magicIdx);
    int newlineLen = 2;

    if (headerEnd == std::string::npos) {
        headerEnd = FtiFindInBuffer(buffer, "\r\n\r\n", magicIdx);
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

    // Preserve exact header bytes for 1:1 re-encoding
    scene.rawHeader.assign(buffer.begin(), buffer.begin() + startIdx);

    // Read 64-byte font records
    scene.totalCount = *reinterpret_cast<int*>(&buffer[startIdx]);
    size_t currentPtr = startIdx + 4;

    for (int i = 0; i < scene.totalCount; i++) {
        if (currentPtr + 64 > buffer.size()) break;

        FtiEntry entry;
        entry.id = *reinterpret_cast<int*>(&buffer[currentPtr]);
        entry.height = *reinterpret_cast<int*>(&buffer[currentPtr + 4]);
        entry.width = *reinterpret_cast<int*>(&buffer[currentPtr + 8]);
        // Skip Escapement (+12) and Orientation (+16)
        entry.weight = *reinterpret_cast<int*>(&buffer[currentPtr + 20]);
        entry.italic = buffer[currentPtr + 24] != 0;
        entry.underline = buffer[currentPtr + 25] != 0;
        entry.strikeOut = buffer[currentPtr + 26] != 0;
        entry.charSet = buffer[currentPtr + 27];

        // Extract 32-byte fixed-width typeface name
        char faceName[33] = { 0 };
        for (int c = 0; c < 32; c++) {
            faceName[c] = buffer[currentPtr + 32 + c];
        }
        entry.faceName = std::string(faceName);

        scene.entries.push_back(entry);
        currentPtr += 64;
    }

    return scene;
}
#pragma once

#include <vector>
#include <string>
#include <cstdint>

/// Single lip-sync animation mapping entry parsed from a Centauri .def file.
struct DefEntry {
    uint32_t fileType;      // 0 = .pa file, 1 = .ani file
    std::string filename;   // Referenced animation filename
    uint32_t frames[5][7];  // Frame index lookup table indexed by [Emotion][Phoneme]
};

/// In-memory representation of a Centauri .def lip-sync definition file.
struct DefScene {
    int totalCount = 0;
    std::vector<DefEntry> entries;
};

/// Binary parser for Centauri CPal2D .def lip-sync files.
class DefDecoder {
public:
    /// Parses a binary .def file from disk into a DefScene structure.
    static DefScene Decode(const std::string& filepath);

private:
    // Extracts a clean printable filename from a fixed-width binary buffer.
    static std::string CleanFilename(const char* buffer, size_t maxLen);
};
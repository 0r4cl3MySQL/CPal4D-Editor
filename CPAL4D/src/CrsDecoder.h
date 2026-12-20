#pragma once

#include <string>
#include <vector>
#include <cstdint>

/// Single cursor entry parsed from a Centauri .crs file (either a static GFX frame or an animated .ani reference).
struct CrsEntry {
    int id;
    int frameIndex;
    std::string aniPath;
    std::string resPath;

    // Preserves raw binary payload for static cursors to guarantee 1:1 re-encoding
    std::vector<uint8_t> staticData;

    bool isEdited = false;
};

/// In-memory representation of a Centauri .crs cursor configuration file.
struct CrsScene {
    std::string header;

    int unk16 = 0;       // Unknown header field at offset 0x10
    int maxCursors;
    std::string mainGfxPath;
    std::string mainResPath;
    int unk152 = 0;      // Global/default cursor value at offset 0x98 (e.g. 0xD9 / 217)
    int unk156 = 0;      // Hover cursor value at offset 0x9C (e.g. 0x02 / 2)

    std::vector<CrsEntry> cursors;
};

/// Binary parser for Centauri CPal2D .crs cursor definition files.
class CrsDecoder {
public:
    /// Parses a binary .crs file from disk into a CrsScene structure.
    static CrsScene Decode(const std::string& filepath);

private:
    // Reads a null-terminated fixed-width string starting at offset within data.
    static std::string ReadFixedString(const std::vector<uint8_t>& data, size_t length, size_t offset);
};
#pragma once

#include <string>
#include <vector>
#include <filesystem>
#include <cstdint>
#include <map>

/// Single timeline step parsed from a CHNK 2 block in a Centauri .ani file.
struct AniFrameDef {
    int frameIndex = 0;   // +0x00 in CHNK 2: GFX frame index
    int x = 0;            // +0x04 in CHNK 2: Base X pivot coordinate
    int y = 0;            // +0x08 in CHNK 2: Base Y pivot coordinate
    int zOrder = 10;      // +0x0C in CHNK 2: Z-Order / layer priority (e.g. 10)
    int durationMs = 40;  // Active frame duration set by CHNK 7 (or CHNK 1)
    bool isEdited = false;
};

/// Unparsed binary chunk stored verbatim for lossless re-encoding.
struct AniRawChunk {
    int32_t chunkType = 0;
    std::vector<unsigned char> payload;
};

/// In-memory representation of a Centauri .ani animation sequence ("CP anim 2.1").
struct AniSequence {
    std::string header = "CP anim 2.1";
    int totalChunks = 0;
    int headerFlags = 0;

    // Referenced sprite sheet (.gfx) and its source archive
    std::string gfxPath;
    std::string gfxArchive = "cdromek.res";
    int gfxFlags = 2;

    // Optional linked audio asset
    std::string soundPath;
    std::string soundArchive;

    int defaultDurationMs = 40;
    std::vector<AniFrameDef> frames;

    // Preserves non-frame/non-timer chunks (e.g. CHNK 0, CHNK 4, etc.) for 1:1 binary re-encoding
    std::vector<AniRawChunk> headerChunks;
};

/// Binary parser for Centauri CPal2D .ani animation files.
class AniDecoder {
public:
    /// Parses a binary .ani file from disk into an AniSequence structure.
    static AniSequence Decode(const std::filesystem::path& aniFile);

private:
    // Reads a null-terminated fixed-width string field from a binary chunk buffer.
    static std::string ExtractFixedString(const unsigned char* data, size_t maxLen);
};
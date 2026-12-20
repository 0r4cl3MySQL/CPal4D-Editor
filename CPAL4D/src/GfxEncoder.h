#pragma once

#include < wx/image.h >
#include < vector >
#include < filesystem >

/// Serializes wxImage frame sequences back into the binary Centauri "CP gfxdata 2.3" .gfx format.
class GfxEncoder {
public:
    /// Rebuilds a .gfx file from frames; if templatePath exists, untouched frames copy their original compressed streams 1:1 while modified or appended frames are zlib-compressed (24-bit BGR + 8-bit Alpha).
    static bool RebuildWithAppendedFrames(
        const std::filesystem::path& templatePath,
        const std::vector< wxImage >& frames,
        const std::filesystem::path& outPath
    );

    /// Encodes all frames from scratch into a new binary .gfx file at outPath.
    static bool Encode(
        const std::vector< wxImage >& frames,
        const std::filesystem::path& outPath
    );

private:
    // Compresses raw pixel/alpha data with zlib and prepends the engine's stream prefix byte.
    static std::vector< unsigned char > CompressWithPrefix(
        const unsigned char* rawData,
        size_t rawSize,
        unsigned char prefixByte = 0x00
    );
};
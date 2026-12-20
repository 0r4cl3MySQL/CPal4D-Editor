#pragma once

#include <wx/image.h>
#include <vector>
#include <string>
#include <filesystem>

/// Binary parser and zlib decompressor for Centauri CPal2D .gfx sprite-sheet files.
class GfxDecoder {
public:
    /// Decodes all sprite frames from a binary .gfx file into memory as wxImage objects (with OffsetX/OffsetY options).
    static std::vector<wxImage> DecodeInRAM(const std::filesystem::path& filePath);

private:
    // Decompresses a zlib stream safely, handling missing or inaccurate uncompressed size hints.
    static std::vector<unsigned char> SafeDecompress(const unsigned char* data, size_t compSize, size_t uncompHint = 0);
};
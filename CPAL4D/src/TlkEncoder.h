#pragma once

#include "TlkDecoder.h"
#include <filesystem>

/// Serializes a TlkScene back into the binary Centauri "CP talk 2.4" format.
class TlkEncoder {
public:
    /// Writes the 4-byte-aligned header, 29-int32 header table, Type A (72B) nodes, and Type B (36B) nodes to outputPath.
    static bool Encode(const TlkScene& scene, const std::filesystem::path& outputPath);
};
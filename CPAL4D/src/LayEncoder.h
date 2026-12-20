#pragma once

#include "LayDecoder.h"
#include <filesystem>

/// Serializes a LayScene back into the binary Centauri "CP layers 1.01" format.
class LayEncoder {
public:
    /// Writes the 24-byte header and 16-byte layer records sorted descending by thresholdId (matching sub_516400).
    static bool EncodeToFile(const LayScene& scene, const std::filesystem::path& outputPath);
};
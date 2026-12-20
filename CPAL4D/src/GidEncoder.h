#pragma once

#include "GidDecoder.h"
#include <filesystem>

/// Serializes a GidScene back into the binary Centauri .gid format.
class GidEncoder {
public:
    /// Writes the encoded .gid file to outputPath; returns true on success.
    static bool Encode(const GidScene& scene, const std::filesystem::path& outputPath);
};
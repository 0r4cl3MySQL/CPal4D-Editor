#pragma once

#include "PaDecoder.h"
#include <filesystem>

/// Serializes a PaScene back into the binary Centauri .pa ("CP paction 2.5") format.
class PaEncoder {
public:
    /// Updates frameCounts in scene.metadata and writes the binary .pa file to outputPath; returns true on success.
    static bool Encode(PaScene& scene, const std::filesystem::path& outputPath);
};
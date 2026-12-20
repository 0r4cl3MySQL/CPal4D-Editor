#pragma once

#include "LevDecoder.h"
#include <filesystem>

/// Serializes a LevScene back into the binary (or text) Centauri .lev format.
class LevEncoder {
public:
    /// Writes the 6-byte header, 38x20 logical grid, and 3-byte entity tuples to outPath; returns true on success.
    static bool Encode(const LevScene& scene, const std::filesystem::path& outPath);
};
#pragma once

#include "RomDecoder.h"
#include <filesystem>

/// Serializes a RomScene back into the fixed 800-byte Centauri "CP roominfo 2.2" .rom format.
class RomEncoder {
public:
    /// Writes the binary .rom file to outPath; returns true on success.
    static bool Encode(const RomScene& scene, const std::filesystem::path& outPath);
};
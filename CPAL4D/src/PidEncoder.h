#pragma once

#include "PidDecoder.h"
#include <filesystem>

/// Serializes a PidScene back into the binary Centauri "CP personidfile" format.
class PidEncoder {
public:
    /// Writes the 4-byte-aligned header, entry count, and 16B (v1.0) or 20B (v1.1) records to outputPath; returns true on success.
    static bool Encode(const std::filesystem::path& outputPath, const PidScene& scene);
};
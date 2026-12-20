#pragma once

#include "FtiDecoder.h"
#include <filesystem>

/// Serializes an FtiScene back into the binary Centauri .fti font-info format.
class FtiEncoder {
public:
    /// Writes the preserved header and font entries to outputPath; returns true on success.
    static bool Encode(const std::filesystem::path& outputPath, const FtiScene& scene);
};
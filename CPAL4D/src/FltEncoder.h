#pragma once

#include "FltDecoder.h"
#include <string>

/// Serializes an FltScene back into the binary Centauri .flt lighting/filter format.
class FltEncoder {
public:
    /// Encodes the filter scene to savePath, preserving header metadata from originalPath; returns true on success.
    static bool Encode(const std::string& originalPath, const std::string& savePath, const FltScene& scene);
};
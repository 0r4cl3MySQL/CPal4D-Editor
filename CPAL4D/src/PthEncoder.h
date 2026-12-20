#pragma once

#include "PthDecoder.h"
#include <string>

/// Serializes a PthScene back into the binary Centauri .pth format.
class PthEncoder {
public:
    /// Rebuilds the 35-int32 path headers, extra data blocks, and geometry records, preserving trailing data from originalPath.
    static bool Encode(const std::string& originalPath, const std::string& savePath, const PthScene& scene);
};
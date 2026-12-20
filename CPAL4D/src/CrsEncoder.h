#pragma once

#include "CrsDecoder.h"
#include <string>

/// Serializes a CrsScene back into the binary Centauri .crs cursor format.
class CrsEncoder {
public:
    /// Writes the binary .crs file to filepath; returns true on success.
    static bool Encode(const std::string& filepath, const CrsScene& scene);
};
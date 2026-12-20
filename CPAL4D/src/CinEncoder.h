#pragma once

#include "CinDecoder.h"
#include <string>

/// Serializes a CinScene back into the binary Centauri .cin configuration format.
class CinEncoder {
public:
    /// Writes the binary .cin file to filepath; returns true on success.
    static bool Encode(const std::string& filepath, const CinScene& scene);
};
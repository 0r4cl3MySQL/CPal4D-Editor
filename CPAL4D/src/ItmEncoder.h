#pragma once

#include "ItmDecoder.h"
#include <string>

/// Serializes an ItmScene back into the binary Centauri .itm item database format.
class ItmEncoder {
public:
    /// Writes the 148-byte header and 40-byte item records to filepath; returns true on success.
    static bool Encode(const std::string& filepath, const ItmScene& scene);
};
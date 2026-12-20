#pragma once

#include <string>
#include "DefDecoder.h"

/// Serializes a DefScene back into the binary Centauri .def lip-sync format.
class DefEncoder {
public:
    /// Writes the binary .def file to filepath; returns true on success.
    static bool Encode(const std::string& filepath, const DefScene& scene);
};
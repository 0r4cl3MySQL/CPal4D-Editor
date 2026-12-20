#pragma once

#include <string>

/// Plain-text writer for saving modified .h header files back to disk.
class HEncoder {
public:
    /// Writes rawContent to filepath in binary mode; returns true on success.
    static bool Encode(const std::string& filepath, const std::string& rawContent);
};
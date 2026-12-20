#pragma once
#include "GratulaceDecoder.h"
#include <filesystem>

/// Serializes a GratulaceConfig back into its game INI format.
class GratulaceEncoder {
public:
    /// Writes updated Gratulace columns to destIniPath using sourceIniPath as a template; returns true on success.
    static bool Save(
        const GratulaceConfig& config,
        const std::filesystem::path& sourceIniPath,
        const std::filesystem::path& destIniPath
    );
};

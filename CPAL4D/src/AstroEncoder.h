#pragma once
#include "AstroDecoder.h"
#include <filesystem>
#include <string>

/// Serializes an AstroConfig back into its game INI format.
class AstroEncoder {
public:
    /// Resolves and validates the target relative INI path for saving edited Astro data.
    static std::string ResolveValidatedRelativePath(
        const std::string& minigameName,
        const std::filesystem::path& editRoot);

    /// Writes the AstroConfig to outPath; returns true on success.
    static bool Encode(const AstroConfig& cfg, const std::filesystem::path& outPath);
};

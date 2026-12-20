#pragma once
#include "TapperDecoder.h"
#include <filesystem>
#include <string>

/// Serializes a TapperConfig back into its game INI format.
class TapperEncoder {
public:
    /// Resolves and validates the target relative INI path for saving edited Tapper data.
    static std::string ResolveValidatedRelativePath(
        const TapperConfig& cfg,
        const std::filesystem::path& editRoot);

    /// Writes the TapperConfig to outPath; returns true on success.
    static bool Encode(const TapperConfig& cfg, const std::filesystem::path& outPath);
};

#pragma once
#include "QuickmaniaDecoder.h"
#include <filesystem>
#include <string>

/// Serializes a QuickmaniaConfig back into its game INI format.
class QuickmaniaEncoder {
public:
    /// Resolves and validates the target relative INI path for saving edited Quickmania data.
    static std::string ResolveValidatedRelativePath(
        const QuickmaniaConfig& cfg,
        const std::filesystem::path& editRoot);

    /// Writes the QuickmaniaConfig to outPath; returns true on success.
    static bool Encode(const QuickmaniaConfig& cfg, const std::filesystem::path& outPath);
};

#pragma once
#include "BoulderDecoder.h"
#include <filesystem>
#include <string>

/// Serializes a BoulderConfig back into its game INI format.
class BoulderEncoder {
public:
    /// Resolves and validates the target relative INI path for saving edited Boulder levels.
    static std::string ResolveValidatedRelativePath(
        const std::string& minigameName,
        const std::filesystem::path& editRoot,
        const std::string& cdrIssue);

    /// Writes the BoulderConfig to outPath; returns true on success.
    static bool Encode(const BoulderConfig& cfg, const std::filesystem::path& outPath);
};

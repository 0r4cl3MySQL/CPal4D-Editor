#pragma once
#include "ArkDecoder.h"
#include <filesystem>
#include <string>

/// Serializes an ArkConfig back into its game INI format.
class ArkEncoder {
public:
    /// Resolves and validates the target relative INI path for saving edited Ark levels.
    static std::string ResolveValidatedRelativePath(
        const std::string& minigameName,
        const std::filesystem::path& editRoot,
        const std::string& cdrIssue);

    /// Writes the ArkConfig to outPath; returns true on success.
    static bool Encode(const ArkConfig& cfg, const std::filesystem::path& outPath);
};

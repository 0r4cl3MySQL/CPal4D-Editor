#pragma once
#include "UghDecoder.h"
#include <string>
#include <filesystem>

/// Serializes an UghConfig back into its game INI format.
class UghEncoder {
public:
    /// Resolves and validates the target relative INI path for saving edited Ugh levels.
    static std::string ResolveValidatedRelativePath(
        const std::string& minigameName,
        const std::filesystem::path& editRoot,
        const std::string& cdrIssue);

    /// Writes the UghConfig to targetEditedPath; returns true on success.
    static bool Encode(
        const UghConfig& config,
        const std::filesystem::path& targetEditedPath);
};

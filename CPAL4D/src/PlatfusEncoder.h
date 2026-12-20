#pragma once
#include "PlatfusDecoder.h"
#include <string>
#include <filesystem>

/// Serializes a PlatfusConfig back into its game INI format.
class PlatfusEncoder {
public:
    /// Resolves and validates the target relative INI path for saving edited Platfus levels.
    static std::string ResolveValidatedRelativePath(
        const std::string& minigameName,
        const std::filesystem::path& editRoot,
        const std::string& cdrIssue = ""
    );

    /// Writes the PlatfusConfig to targetEditedPath using origPath as a structural template; returns true on success.
    static bool Encode(
        const PlatfusConfig& config,
        const std::filesystem::path& origPath,
        const std::filesystem::path& targetEditedPath
    );
};

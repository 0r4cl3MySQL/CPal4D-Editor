#pragma once
#include "LocoDecoder.h"
#include <string>
#include <filesystem>

/// Serializes a LocoConfig back into its game INI format.
class LocoEncoder {
public:
    /// Resolves and validates the target relative INI path for saving edited Loco levels.
    static std::string ResolveValidatedRelativePath(
        const std::string& minigameName,
        const std::filesystem::path& editRoot,
        const std::string& cdrIssue);

    /// Writes the LocoConfig to targetEditedPath using originalIniPath as a structural template; returns true on success.
    static bool Encode(
        const LocoConfig& config,
        const std::filesystem::path& originalIniPath,
        const std::filesystem::path& targetEditedPath);
};

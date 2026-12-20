#pragma once
#include "AtomixDecoder.h"
#include <string>
#include <filesystem>

/// Serializes an AtomixConfig back into its game INI format.
class AtomixEncoder {
public:
    /// Resolves and validates the target relative INI path for saving edited Atomix levels.
    static std::string ResolveValidatedRelativePath(
        const std::string& minigameName,
        const std::filesystem::path& editRoot,
        const std::string& cdrIssue = "");

    /// Writes the AtomixConfig to targetEditedPath using originalIniPath as a structural template; returns true on success.
    static bool Encode(
        const AtomixConfig& config,
        const std::filesystem::path& originalIniPath,
        const std::filesystem::path& targetEditedPath);
};

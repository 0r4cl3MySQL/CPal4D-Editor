#pragma once
#include "PacmanDecoder.h"
#include <string>
#include <filesystem>

/// Serializes a PacmanConfig back into its game INI format.
class PacmanEncoder {
public:
    /// Resolves and validates the target relative INI path for saving edited Pacman levels.
    static std::string ResolveValidatedRelativePath(
        const std::string& minigameName,
        const std::filesystem::path& editRoot,
        const std::string& cdrIssue);

    /// Writes the PacmanConfig to targetEditedPath using originalIniPath as a structural template; returns true on success.
    static bool Encode(
        const PacmanConfig& config,
        const std::filesystem::path& originalIniPath,
        const std::filesystem::path& targetEditedPath);
};

#pragma once
#include "SpindaDecoder.h"
#include <string>
#include <filesystem>

/// Serializes a SpindaConfig back into its game INI format.
class SpindaEncoder {
public:
    /// Resolves and validates the target relative INI path for saving edited Spinda levels.
    static std::string ResolveValidatedRelativePath(
        const std::string& minigameName,
        const std::filesystem::path& editRoot,
        const std::string& cdrIssue = ""
    );

    /// Writes the SpindaConfig to targetEditedPath using origPath as a structural template; returns true on success.
    static bool Encode(
        const SpindaConfig& config,
        const std::filesystem::path& origPath,
        const std::filesystem::path& targetEditedPath
    );
};

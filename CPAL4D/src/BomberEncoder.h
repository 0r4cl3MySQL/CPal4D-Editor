#pragma once
#include "BomberDecoder.h"
#include <filesystem>
#include <string>

/// Serializes a BomberConfig back into its game INI format.
class BomberEncoder {
public:
    /// Resolves the archive-relative INI path (e.g. "Exported-cdromek.res/blud/blud3.ini")
    /// and validates that it is a Bomber configuration file.
    static std::string ResolveValidatedRelativePath(
        const std::string& minigameName,
        const std::filesystem::path& editRoot,
        const std::string& cdrIssue
    );

    /// Encodes BomberConfig into targetOutputPath using originalTemplatePath as a structural safeguard; returns true on success.
    static bool Encode(
        const BomberConfig& config,
        const std::filesystem::path& originalTemplatePath,
        const std::filesystem::path& targetOutputPath
    );
};

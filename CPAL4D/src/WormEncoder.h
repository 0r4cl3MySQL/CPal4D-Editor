#pragma once
#include "WormDecoder.h"
#include <filesystem>
#include <string>

/// Serializes a WormConfig back into its game INI format.
class WormEncoder {
public:
    /// Encodes WormConfig into targetOutputPath with strict CRLF (\r\n) line endings,
    /// including keys (keyXX_*) and creatures with waypoints (crXX_*), using originalTemplatePath as a template.
    static bool Encode(
        const WormConfig& config,
        const std::filesystem::path& originalTemplatePath,
        const std::filesystem::path& targetOutputPath
    );

    /// Resolves the relative path inside Edit/ (e.g. "Exported-cdromek.res/blud/worm.ini")
    /// and validates that it is a valid Worm INI file.
    static std::string ResolveValidatedRelativePath(
        const std::string& minigameName,
        const std::filesystem::path& editRoot,
        const std::string& cdrIssue = ""
    );
};

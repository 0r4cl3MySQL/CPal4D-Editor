#pragma once
#include "LaserDecoder.h"
#include <filesystem>
#include <string>

/// Serializes a LaserConfig back into its game INI format.
class LaserEncoder {
public:
    /// Encodes LaserConfig into targetOutputPath with strict CRLF (\r\n) line endings using originalTemplatePath as a safeguard.
    static bool Encode(
        const LaserConfig& config,
        const std::filesystem::path& originalTemplatePath,
        const std::filesystem::path& targetOutputPath
    );

    /// Resolves the relative path inside Edit/ (e.g. "Exported-cdromek.res/blud/laser.ini")
    /// and validates that it is a valid Assembly 3 Laser INI.
    static std::string ResolveValidatedRelativePath(
        const std::string& minigameName,
        const std::filesystem::path& editRoot,
        const std::string& cdrIssue = ""
    );
};

#pragma once
#include "SokoDecoder.h"
#include <filesystem>
#include <string>

/// Serializes a SokoConfig back into its game INI format.
class SokoEncoder {
public:
    /// Encodes SokoConfig into targetOutputPath with strict CRLF (\r\n) line endings,
    /// preserving original section ordering and formatted array tables from originalTemplatePath.
    static bool Encode(
        const SokoConfig& config,
        const std::filesystem::path& originalTemplatePath,
        const std::filesystem::path& targetOutputPath
    );

    /// Resolves the relative path inside Edit/ (e.g. "Exported-cdromek.res/blud/soko.ini")
    /// and validates that it is a valid Assembly 3 Sokoban INI.
    static std::string ResolveValidatedRelativePath(
        const std::string& minigameName,
        const std::filesystem::path& editRoot,
        const std::string& cdrIssue = ""
    );
};

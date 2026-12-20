#pragma once

#include <string>
#include <filesystem>

/// Filesystem-level unpacker for Centauri CPal2D .res archive files (supports standard and V17 layouts, including zlib-compressed entries).
class ResExtractor {
public:
    /// Extracts all entries from resFilePath into outFolder; returns true on success.
    static bool ExtractArchive(
        const std::filesystem::path& resFilePath,
        const std::filesystem::path& outFolder
    );

private:
    // Sanitizes extracted archive paths to strip invalid characters and prevent directory traversal.
    static std::string CleanFilename(const std::string& input);
};
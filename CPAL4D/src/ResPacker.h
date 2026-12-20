#pragma once

#include <string>
#include <filesystem>
#include <vector>
#include <functional>

/// Rebuilds Centauri CPal2D .res archives by injecting modified and newly added files from the project's Edited folder.
class ResPacker {
public:
    /// Repacks origResPath into outputResPath, replacing modified files from editedFolder and appending new assets.
    /// Optional progressCb(current, total, filename) returns false to cancel packing.
    static bool PackArchive(const std::filesystem::path& origResPath,
        const std::filesystem::path& editedFolder,
        const std::filesystem::path& outputResPath,
        const std::string& cdrIssue,
        std::function<bool(int, int, const std::string&)> progressCb = nullptr);

private:
    // Sanitizes archive filenames to printable ASCII without leading slashes or illegal characters.
    static std::string CleanFilename(const std::string& input);
};
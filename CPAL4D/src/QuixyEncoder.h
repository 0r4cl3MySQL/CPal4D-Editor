#pragma once
#include "QuixyDecoder.h"
#include <filesystem>
#include <string>

/// Serializes a QuixyConfig back into its game INI format.
class QuixyEncoder {
public:
    /// Resolves and validates the target relative INI path for saving edited Quixy levels.
    static std::string ResolveValidatedRelativePath(
        const std::string& minigameName,
        const std::filesystem::path& editRoot);

    /// Writes the QuixyConfig to outPath; returns true on success.
    static bool Encode(const QuixyConfig& cfg, const std::filesystem::path& outPath);
};

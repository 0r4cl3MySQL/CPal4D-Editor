#pragma once
#include "MainMenuDecoder.h"
#include <filesystem>

/// Serializes a MainMenuConfig back into its game INI format.
class MainMenuEncoder {
public:
    /// Rewrites only the [mainmenu] section in destIniPath using sourceIniPath as a template, preserving all other sections.
    static bool Save(
        const MainMenuConfig& config,
        const std::filesystem::path& sourceIniPath,
        const std::filesystem::path& destIniPath
    );
};

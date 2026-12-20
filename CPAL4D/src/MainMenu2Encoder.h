#pragma once
#include "MainMenu2Decoder.h"
#include <filesystem>

/// Serializes a MainMenu2Config back into its game INI format.
class MainMenu2Encoder {
public:
    /// Writes updated MainMenu2 groups to destIniPath using sourceIniPath as a template; returns true on success.
    static bool Save(
        const MainMenu2Config& config,
        const std::filesystem::path& sourceIniPath,
        const std::filesystem::path& destIniPath
    );
};

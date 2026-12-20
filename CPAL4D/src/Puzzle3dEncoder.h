#pragma once
#include "Puzzle3dDecoder.h"
#include <filesystem>

/// Serializes a Puzzle3dConfig back into the master game INI file.
class Puzzle3dEncoder {
public:
    /// Writes updated Puzzle3D screen sequences to editedMasterIni using origMasterIni as a template; returns true on success.
    static bool SaveMasterIni(
        const Puzzle3dConfig& config,
        const std::filesystem::path& origMasterIni,
        const std::filesystem::path& editedMasterIni
    );
};

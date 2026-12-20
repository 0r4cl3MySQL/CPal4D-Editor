#pragma once
#include "PuzzleDecoder.h"
#include <filesystem>

/// Serializes a PuzzleConfig back into the master game INI file.
class PuzzleEncoder {
public:
    /// Writes updated Puzzle levels to editedMasterIni using origMasterIni as a template; returns true on success.
    static bool SaveMasterIni(
        const PuzzleConfig& config,
        const std::filesystem::path& origMasterIni,
        const std::filesystem::path& editedMasterIni
    );
};

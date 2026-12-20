#pragma once
#include "Puzzle2Decoder.h"
#include <filesystem>

/// Serializes a Puzzle2Config back into the master game INI file.
class Puzzle2Encoder {
public:
    /// Writes updated Puzzle2 screen entries to editedMasterIni using origMasterIni as a template; returns true on success.
    static bool SaveMasterIni(
        const Puzzle2Config& config,
        const std::filesystem::path& origMasterIni,
        const std::filesystem::path& editedMasterIni
    );
};

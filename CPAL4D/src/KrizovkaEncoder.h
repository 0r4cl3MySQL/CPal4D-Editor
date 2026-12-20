#pragma once
#include "KrizovkaDecoder.h"
#include <filesystem>

/// Serializes a KrizovkaConfig back into the master game INI file.
class KrizovkaEncoder {
public:
    /// Writes updated crossword levels to editedMasterIni using origMasterIni as a template; returns true on success.
    static bool SaveMasterIni(
        const KrizovkaConfig& config,
        const std::filesystem::path& origMasterIni,
        const std::filesystem::path& editedMasterIni
    );
};

#pragma once
#include "PoemsDecoder.h"
#include <filesystem>

/// Serializes a PoemsConfig back into the master game INI file.
class PoemsEncoder {
public:
    /// Writes updated poem and word ID lists to editedMasterIni using origMasterIni as a template; returns true on success.
    static bool SaveMasterIni(
        const PoemsConfig& config,
        const std::filesystem::path& origMasterIni,
        const std::filesystem::path& editedMasterIni
    );
};

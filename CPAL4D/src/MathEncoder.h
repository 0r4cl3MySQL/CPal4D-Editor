#pragma once
#include "MathDecoder.h"
#include <filesystem>

/// Serializes a MathConfig back into the master game INI file.
class MathEncoder {
public:
    /// Writes updated Math exercises to editedMasterIni using origMasterIni as a template; returns true on success.
    static bool SaveMasterIni(
        const MathConfig& config,
        const std::filesystem::path& origMasterIni,
        const std::filesystem::path& editedMasterIni
    );
};

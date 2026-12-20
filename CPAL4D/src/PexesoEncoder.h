#pragma once
#include "PexesoDecoder.h"
#include <filesystem>

/// Serializes a PexesoConfig back into the master game INI file.
class PexesoEncoder {
public:
    /// Writes updated Pexeso variant sections to editedMasterIni using origMasterIni as a template; returns true on success.
    static bool SaveMasterIni(
        const PexesoConfig& config,
        const std::filesystem::path& origMasterIni,
        const std::filesystem::path& editedMasterIni
    );
};

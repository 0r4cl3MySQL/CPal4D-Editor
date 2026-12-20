#pragma once
#include "ZemepisDecoder.h"
#include <filesystem>

/// Serializes a ZemepisConfig back into the master game INI file.
class ZemepisEncoder {
public:
    /// Writes updated Zemepis geo sub-sections to editedMasterIni using origMasterIni as a template; returns true on success.
    static bool SaveMasterIni(
        const ZemepisConfig& config,
        const std::filesystem::path& origMasterIni,
        const std::filesystem::path& editedMasterIni
    );
};

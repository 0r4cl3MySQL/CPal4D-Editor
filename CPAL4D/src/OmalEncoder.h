#pragma once
#include "OmalDecoder.h"
#include <filesystem>

/// Serializes an OmalConfig back into the master game INI file.
class OmalEncoder {
public:
    /// Writes updated Omal coloring pages to editedMasterIni using origMasterIni as a template; returns true on success.
    static bool SaveMasterIni(
        const OmalConfig& config,
        const std::filesystem::path& origMasterIni,
        const std::filesystem::path& editedMasterIni
    );
};

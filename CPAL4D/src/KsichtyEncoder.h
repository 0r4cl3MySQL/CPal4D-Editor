#pragma once
#include "KsichtyDecoder.h"
#include <filesystem>

/// Serializes a KsichtyConfig back into the master game INI file.
class KsichtyEncoder {
public:
    /// Writes updated Ksichty settings to editedMasterIni using origMasterIni as a template; returns true on success.
    static bool SaveMasterIni(
        const KsichtyConfig& config,
        const std::filesystem::path& origMasterIni,
        const std::filesystem::path& editedMasterIni
    );
};

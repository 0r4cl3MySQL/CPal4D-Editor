#pragma once
#include "EnglishDecoder.h"
#include <filesystem>

/// Serializes an EnglishConfig back into the master game INI file.
class EnglishEncoder {
public:
    /// Writes updated Lesson and Exam sections to editedMasterIni using origMasterIni as a template; returns true on success.
    static bool SaveMasterIni(
        const EnglishConfig& config,
        const std::filesystem::path& origMasterIni,
        const std::filesystem::path& editedMasterIni
    );
};

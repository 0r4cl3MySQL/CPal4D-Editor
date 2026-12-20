#pragma once

#include "AniDecoder.h"
#include <filesystem>

/// Serializes an AniSequence back into the binary Centauri .ani ("CP anim 2.1") format.
class AniEncoder {
public:
    /// Writes header chunks, frame definitions, and timing chunks to outPath; returns true on success.
    static bool Encode(const AniSequence& seq, const std::filesystem::path& outPath);
};
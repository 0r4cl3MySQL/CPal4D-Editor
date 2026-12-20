#pragma once

#include "MnuDecoder.h"
#include <filesystem>

/// Serializes an MnuScene back into the binary Centauri .mnu format by patching hitbox slots in-place.
class MnuEncoder {
public:
    /// Patches modified, deleted, and newly created hitboxes into a copy of sourcePath and writes it to destPath.
    /// Note: scene is non-const because newly created hitboxes (id >= 9000) are assigned real binary slot offsets.
    static bool Encode(MnuScene& scene, const std::filesystem::path& sourcePath, const std::filesystem::path& destPath);
};
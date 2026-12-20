#pragma once

#include "AnsDecoder.h"
#include <filesystem>
#include <vector>
#include <cstdint>

/// Serializes an AnsScene back into the binary Centauri .ans format.
class AnsEncoder {
public:
    /// Encodes an AnsScene into a raw byte buffer in memory.
    static std::vector<uint8_t> EncodeToMemory(const AnsScene& scene);

    /// Writes the binary .ans file directly to disk (e.g. Edit/Edited/...).
    static bool EncodeToFile(const AnsScene& scene, const std::filesystem::path& outFile);
};
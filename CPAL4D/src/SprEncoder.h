#pragma once

#include <string>
#include <vector>
#include "SprCanvas.h"

/// Serializes LoadedSprFrame records back into the binary Centauri "CP defsprites 1.4" format.
class SprEncoder {
public:
    /// Writes the 20-byte header, count, 160-byte sprite blocks (reversed for engine order), and 40-byte filter blocks to savePath.
    static bool Encode(const std::string& savePath, const std::vector<LoadedSprFrame>& frames);
};
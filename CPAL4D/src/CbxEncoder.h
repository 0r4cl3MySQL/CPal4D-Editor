#pragma once

#include "CbxDecoder.h"
#include <string>

/// Serializes a CbxScene back into the binary Centauri .cbx collision format.
class CbxEncoder {
public:
    /// Encodes the polygon scene to savePath, preserving header metadata from originalPath; returns true on success.
    static bool Encode(const std::string& originalPath, const std::string& savePath, const CbxScene& scene);
};
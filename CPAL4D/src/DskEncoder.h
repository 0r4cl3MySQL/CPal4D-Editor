#pragma once

#include "DskDecoder.h"
#include <string>
#include <vector>

/// Serializes a DskScene back into the binary Centauri .dsk format by patching modified fields into the original file buffer.
class DskEncoder {
public:
    /// Copies originalFilePath, patches updated zone rectangles and colors, and writes the result to savePath.
    static bool Encode(const std::string& originalFilePath, const std::string& savePath, const DskScene& scene);

private:
    // Writes a 32-bit integer at the specified byte offset in the output buffer.
    static void WriteInt(std::vector<char>& buffer, size_t offset, int32_t value);
    // Writes a rectangle (left, top, right, bottom) at the specified byte offset in the output buffer.
    static void WriteRect(std::vector<char>& buffer, size_t offset, const wxRect2DDouble& rect);
};
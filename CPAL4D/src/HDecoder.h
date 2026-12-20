#pragma once

#include <string>

/// In-memory representation of a leftover C/C++ header (.h) file bundled in the game archives.
struct HScene {
    std::string content; // Full raw text content of the header file
    int lineCount = 0;   // Total number of lines
    int defineCount = 0; // Count of #define preprocessor directives
};

/// Plain-text reader and metadata scanner for .h header files.
class HDecoder {
public:
    /// Reads a .h file from disk and counts its lines and #define macros.
    static HScene Decode(const std::string& filepath);
};
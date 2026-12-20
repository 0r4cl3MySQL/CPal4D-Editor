#pragma once

#include <string>
#include <vector>
#include <filesystem>

/// Single font definition entry parsed from a Centauri .fti font-info file.
struct FtiEntry {
    int id;               // Font identifier referenced by .ans and persons.pid
    int height;           // Font height (Win32 LOGFONT lfHeight)
    int width;            // Font width (Win32 LOGFONT lfWidth)
    int weight;           // Font weight (e.g. 400 = normal, 700 = bold)
    bool italic;          // Italic style flag
    bool underline;       // Underline style flag
    bool strikeOut;       // Strikeout style flag
    int charSet;          // Character set identifier (e.g. 238 = EASTEUROPE_CHARSET)
    std::string faceName; // Typeface name (e.g. Arial, Times New Roman)
};

/// In-memory representation of a Centauri .fti font configuration file.
struct FtiScene {
    int totalCount = 0;
    std::vector<FtiEntry> entries;
    std::vector<unsigned char> rawHeader; // Preserved binary header for 1:1 re-encoding
};

/// Binary parser for Centauri CPal2D .fti font-info files.
class FtiDecoder {
public:
    /// Parses a binary .fti file from disk into an FtiScene structure.
    static FtiScene Decode(const std::filesystem::path& ftiFile);
};
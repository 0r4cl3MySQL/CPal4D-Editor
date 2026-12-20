#pragma once

#include <string>
#include <vector>
#include <filesystem>
#include <wx/colour.h>

/// Single character dialogue styling entry parsed from a Centauri .pid file.
struct PidEntry {
    int characterId; // Character/speaker identifier
    int unk1;        // Format-specific reserved/unknown field
    wxColour color;  // Subtitle text RGB color
    int shad;        // Shadow / outline RGB value
    int fontId;      // Font ID referencing fonts.fti (-1 in v1.0)
};

/// In-memory representation of a Centauri .pid character profile table.
struct PidScene {
    std::string version;          // Format version ("1.0" or "1.1")
    int totalCount = 0;           // Number of entries in the file
    std::vector<PidEntry> entries;
};

/// Binary parser for Centauri CPal2D .pid ("CP personidfile") files.
class PidDecoder {
public:
    /// Parses a binary .pid file from disk into a PidScene structure.
    static PidScene Decode(const std::filesystem::path& pidFile);
};
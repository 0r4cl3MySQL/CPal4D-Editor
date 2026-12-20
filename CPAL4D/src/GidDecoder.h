#pragma once

#include <string>
#include <vector>
#include <filesystem>

/// Single decoded game-ID / dialog-mapping entry from a Centauri .gid file.
struct GidEntry {
    int id;        // Unique entry identifier
    int partIndex; // Associated text/part segment index
    int type;      // Format-defined entry type identifier
    int flag;      // Bitmask or state flag
};

/// In-memory container holding all decoded entries from a .gid file.
struct GidScene {
    int totalCount = 0;
    std::vector<GidEntry> entries;
};

/// Binary parser for Centauri CPal2D .gid files.
class GidDecoder {
public:
    /// Parses a binary .gid file from disk into a GidScene structure.
    static GidScene Decode(const std::filesystem::path& gidFile);
};
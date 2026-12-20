#pragma once

#include <string>
#include <vector>

/// Single decoded inventory item entry from a Centauri .itm file.
struct ItmEntry {
    int id;          // Unique item identifier
    int unk1;        // Format-specific parameter / type flag
    int frame1;      // Cursor ID in cursors.crs (used when holding the item)
    int frame2;      // Inventory icon frame index in the linked .gfx sheet
    int actionId1;   // Primary script/text action ID
    int actionId2;   // Secondary script/text action ID
    int unk3, unk4, unk5, unk6; // Trailing engine fields (typically -1)

    bool isEdited = false;
};

/// In-memory representation of a Centauri .itm item database file.
struct ItmScene {
    std::string header;      // 16-byte file signature
    int itemCount;           // Number of 40-byte item records
    std::string gfxFilename; // Linked inventory sprite sheet (.gfx)
    std::string resFilename; // Linked resource archive (.res)
    std::vector<ItmEntry> items;
};

/// Binary parser for Centauri CPal2D .itm item database files.
class ItmDecoder {
public:
    /// Parses a binary .itm file from disk into an ItmScene structure.
    static ItmScene Decode(const std::string& filepath);

private:
    // Reads a null-terminated fixed-width string from the binary stream.
    static std::string ReadFixedString(std::ifstream& file, size_t length);
};
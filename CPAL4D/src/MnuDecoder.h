#pragma once

#include <string>
#include <vector>

/// Single interactive button/hitbox slot parsed from a Centauri .mnu menu file.
struct MnuButton {
    int id;                     // Byte offset in the .mnu file (or >= 9000 for newly created custom hitboxes)
    std::string name;           // Human-readable button label
    int rectX1, rectY1, rectX2, rectY2; // Screen-space hitbox bounds (800x600)
    int group;                  // 0 = Empty, 1 = Known Options control, 2 = Detected custom, 3 = User-created
    bool isActive;              // False if slot is empty or marked for deletion
    bool isVisible = true;      // Editor-only visibility toggle
    unsigned char rawBytes[16]; // Raw 16-byte coordinate record from the binary file
};

/// In-memory representation of a Centauri .mnu menu layout file.
struct MnuScene {
    std::string header;         // 14-byte file signature
    std::string gfxFilename;    // Linked menu background sprite sheet (.gfx)
    std::string resFilename;    // Linked resource/script file
    std::vector<MnuButton> buttons;
};

/// Binary parser for Centauri CPal2D .mnu menu files.
class MnuDecoder {
public:
    /// Parses a binary .mnu file from disk into an MnuScene structure (filtering out garbage-memory slots).
    static MnuScene Decode(const std::string& filepath);

private:
    // Reads a null-terminated fixed-width string from the binary stream.
    static std::string ReadFixedString(std::ifstream& file, size_t length);
};
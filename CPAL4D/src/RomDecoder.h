#pragma once

#include <string>
#include <filesystem>

/// In-memory representation of a Centauri .rom room descriptor file (800 bytes total).
struct RomScene {
    uint32_t width = 800;
    uint32_t height = 600;

    // Six 128-byte layer references (64B relative path + 64B archive name)
    std::string sprPath; std::string sprArc; // Index 0: Room sprites (.spr)
    std::string layPath; std::string layArc; // Index 1: Parallax layers (.lay)
    std::string cbxPath; std::string cbxArc; // Index 2: Interaction/collision boxes (.cbx)
    std::string pthPath; std::string pthArc; // Index 3: Walkable paths (.pth)
    std::string ansPath; std::string ansArc; // Index 4: Room animations/scripts (.ans)
    std::string fltPath; std::string fltArc; // Index 5: Lighting/color filters (.flt)
};

/// Binary parser for Centauri CPal2D .rom room descriptor files.
class RomDecoder {
public:
    /// Parses a binary .rom file from disk into a RomScene structure.
    static RomScene Decode(const std::filesystem::path& romFile);
};
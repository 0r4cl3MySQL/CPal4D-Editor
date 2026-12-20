#pragma once

#include <string>
#include <vector>
#include <filesystem>

/// Single 24-byte animation action frame parsed from a Centauri .pa file.
struct PaAction {
    int gfxFrameIndex; // +0x00: Frame index in the linked .gfx sprite sheet
    int delay;         // +0x04: Frame duration / playback delay
    int seqCounter;    // +0x08: Sequence/action state ID (-1, 0, 1, 2...)
    int moveY;         // +0x0C: Vertical offset / Z-offset
    int eventId;       // +0x10: Engine event trigger ID (e.g. 1 = footstep sound)
    int param;         // +0x14: Reserved / extra parameter

    bool isEdited = false;
};

/// 196-byte metadata dictionary describing the up to 8 directional/action sequences in a .pa file.
struct PaMetadata {
    int unknown1 = 0;
    int sequenceCount = 2;
    int unknown3 = 0;
    int unknown4 = 0;

    double angles[8] = { 0 };
    int frameCounts[8] = { 0 };
    int collision[8] = { 0 };
    int padding[13] = { 0 };
};

/// In-memory representation of a Centauri .pa 2D sprite animation script.
struct PaScene {
    std::string header;
    std::string gfxPath;
    std::string resPath;
    PaMetadata metadata;
    std::vector<std::vector<PaAction>> sequences;
};

/// Binary parser for Centauri CPal2D .pa sprite animation files.
class PaDecoder {
public:
    /// Parses a binary .pa file from disk into a PaScene structure.
    static PaScene Decode(const std::filesystem::path& paFile);
};
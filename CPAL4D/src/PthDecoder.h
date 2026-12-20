#pragma once

#include <wx/wx.h>
#include <vector>
#include <array>
#include <filesystem>

/// Single walkable path (line or polygon with optional NO-GO hole contours) parsed from a Centauri .pth file.
struct PthPath {
    int id;
    std::vector<std::vector<wxPoint2DDouble>> contours; // [0] = main walkable area/line, [1..N] = NO-GO holes
    std::vector<std::vector<std::array<int32_t, 4>>> flags; // Per-vertex 4-int32 engine flags
    wxColour color;
    bool isVisible = true;
    bool hasSizePrefixes = false;

    // Preserved binary header/padding blocks for lossless re-encoding
    std::vector<int32_t> prePathPadding;
    std::vector<int32_t> pathHeader; // 35-int32 engine path header (ID, type, scale, links, flags, offsets)
};

/// In-memory representation of a Centauri .pth room navigation mesh file.
struct PthScene {
    std::vector<PthPath> paths;
    bool isFixedPoint = false; // True if vertex coordinates are stored as 16.16 fixed-point integers

    std::vector<unsigned char> rawHeaderBytes;
    std::vector<int32_t> rawInts;

    int rawIntsPathsStart = -1;
    int rawIntsPathsEnd = -1;
};

/// Binary parser for Centauri CPal2D .pth navigation path files.
class PthDecoder {
public:
    /// Parses a binary .pth file from disk into a PthScene structure using the 35-int32 header table.
    static PthScene Decode(const std::filesystem::path& filepath);

private:
    static bool IsValidPathVertex(const std::vector<int>& ints, size_t i);
};
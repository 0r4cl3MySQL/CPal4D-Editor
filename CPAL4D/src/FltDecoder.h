#pragma once

#include <wx/wx.h>
#include <vector>
#include <filesystem>

/// Single decoded lighting/color filter polygon from a Centauri .flt file.
struct FltPolygon {
    int id; // Editor-assigned polygon index

    // 9-integer binary header fields
    int type = 1;
    int unk1 = 1;
    int blendMode = 0; // 0 = Hard, 1 = Y-Axis, 2 = X-Axis, 3 = Radial
    int filterId = 10; // Fade radius in pixels
    int flag = -1;
    int unk2 = 0;
    int unk3 = 0;

    std::vector<wxPoint2DDouble> points; // Polygon vertices in room coordinates

    // Material & color data
    int colorFlag = 16;
    int colorEdgeFlag = 0;

    wxColour color;     // Primary filter tint color
    wxColour colorEdge; // Secondary edge color for gradient filters
    bool isGradient = false;
    bool isVisible = true; // Editor-only visibility toggle
};

/// In-memory container holding all decoded filter polygons for a .flt file.
struct FltScene {
    std::vector<FltPolygon> polygons;
};

/// Binary parser for Centauri CPal2D .flt lighting/filter area files.
class FltDecoder {
public:
    /// Parses a binary .flt file from disk into an FltScene structure.
    static FltScene Decode(const std::filesystem::path& filepath);
};
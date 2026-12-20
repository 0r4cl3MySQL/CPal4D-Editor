#pragma once

#include <wx/wx.h>
#include <vector>
#include <filesystem>

/// Single decoded collision polygon from a Centauri .cbx file.
struct CbxPolygon {
    int id;                              // Editor-assigned polygon index
    int cbxId;                           // Collision box / object identifier
    int flag;                            // Collision behavior flag
    std::vector<wxPoint2DDouble> points; // Polygon vertices in room coordinates
    wxColour color;                      // Display color in the editor viewport
    bool isVisible = true;               // Editor-only visibility toggle
};

/// In-memory container holding all decoded collision polygons for a .cbx file.
struct CbxScene {
    std::vector<CbxPolygon> polygons;
};

/// Binary parser for Centauri CPal2D .cbx collision polygon files.
class CbxDecoder {
public:
    /// Parses a binary .cbx file from disk into a CbxScene structure.
    static CbxScene Decode(const std::filesystem::path& filepath);
};
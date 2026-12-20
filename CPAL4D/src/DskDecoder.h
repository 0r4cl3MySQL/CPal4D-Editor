#pragma once

#include <string>
#include <wx/colour.h>
#include <wx/geometry.h>

/// In-memory representation of a Centauri .dsk desktop/interface layout file.
struct DskScene {
    std::string header;

    // Interface layout zones in screen coordinates
    wxRect2DDouble topBar;
    wxRect2DDouble extendedBar;
    wxRect2DDouble leftZone;
    wxRect2DDouble rightZone;
    wxRect2DDouble bottomZone;

    // Interface display colors
    wxColour bgColor;
    wxColour textColor;
};

/// Binary parser for Centauri CPal2D .dsk interface layout files.
class DskDecoder {
public:
    /// Parses a binary .dsk file from disk into a DskScene structure.
    static DskScene Decode(const std::string& filepath);

private:
    // Reads a 32-bit integer at the specified byte offset in the file stream.
    static int32_t ReadInt(std::ifstream& file, size_t offset);
    // Reads a rectangle (left, top, right, bottom) at the specified byte offset.
    static wxRect2DDouble ReadRect(std::ifstream& file, size_t offset);
};
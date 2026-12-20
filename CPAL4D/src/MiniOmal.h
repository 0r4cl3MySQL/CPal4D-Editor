#pragma once
#include <string>
#include <filesystem>
#include <vector>
#include "OmalDecoder.h"
#include <wx/graphics.h>
#include <wx/bitmap.h>

/// Single colorable region layer with its hit-test mask and pivot offset for Omal (coloring book).
struct OmalLayer {
    wxBitmap bitmap;
    wxImage maskImage;
    int offsetX = 0;
    int offsetY = 0;
};

/// Minigame preview module for Omal (interactive coloring book with per-segment recoloring).
class OmalModule {
public:
    OmalConfig config;
    int selectedLevelIndex = 0;
    std::string selectedInspectorItem = "none";

    std::vector<OmalLayer> coloredLayers;
    std::vector<OmalLayer> blankLayers;

    /// Loads Omal configuration and initializes the default coloring page.
    void LoadMinigame(const std::string& romName, const std::filesystem::path& editRoot, const std::string& cdrIssue);
    /// Switches the active coloring page and decodes its colored and blank segment layers.
    void SetLevel(int levelIndex, const std::filesystem::path& editRoot);

    /// Returns the index of the colorable segment at the given world coordinates, or -1 if none.
    int HitTestSegment(float worldX, float worldY) const;
    /// Recolors the specified segment using a palette color ID.
    void RecolorSegment(int segIdx, int colorId);

    /// Renders the active coloring page layers.
    void Draw(wxGraphicsContext* gc);
};

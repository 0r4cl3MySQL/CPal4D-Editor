#pragma once
#include <string>
#include <filesystem>
#include <vector>
#include <wx/graphics.h>
#include <wx/bitmap.h>
#include "BoulderDecoder.h"
#include "GfxDecoder.h"

/// Minigame preview module for Boulder (tile-based cave levels and hero sprites).
class BoulderModule {
public:
    BoulderConfig config;
    int selectedLevel = 1;
    std::string selectedInspectorItem = "none";

    std::vector<wxBitmap> m_boulderGfx;
    std::vector<wxBitmap> m_backGfx;
    std::vector<wxBitmap> m_heroGfx;

    bool showGrid = true;
    bool showBackground = true;
    bool showTiles = true;

    /// Loads Boulder level definitions and decodes tile, background, and hero GFX files.
    void LoadMinigame(const std::string& romName, const std::filesystem::path& editRoot, const std::string& cdrIssue);
    /// Renders the currently selected Boulder level.
    void Draw(wxGraphicsContext* gc);

private:
    /// Decodes a relative GFX file into a vector of wxBitmaps.
    void LoadGfxFile(const std::filesystem::path& editRoot, const std::string& relativePath, std::vector<wxBitmap>& outBitmaps);
};

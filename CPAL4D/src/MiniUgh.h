#pragma once
#include <wx/wx.h>
#include <wx/graphics.h>
#include <vector>
#include <map>
#include "UghDecoder.h"

/// Minigame preview module for Ugh (cave levels, terrain tiles, player sprite, and bubble selection).
class UghModule {
public:
    UghConfig config;

    bool showGrid = true;
    bool showRocks = true;

    int selectedLevel = 0;
    wxBitmap backBmp;
    std::vector<wxBitmap> tileBmps;
    std::vector<wxPoint> tileOffsets;

    wxBitmap playerBmp;
    wxPoint playerOffset = wxPoint(0, 0);
    int playerFrameId = 0;

    int selectedBubbleIndex = -1;

    // Per-cave X/Y placement offsets
    std::map<int, std::pair<float, float>> caveOffsets;

    /// Loads Ugh configuration and decodes initial theme GFX assets.
    void LoadMinigame(const std::string& romName, const std::filesystem::path& editRoot, const std::string& cdrIssue);
    /// Renders the active Ugh cave level, terrain tiles, player, and optional grid.
    void Draw(wxGraphicsContext* gc);
    /// Reloads background, tile, and player GFX for the active level's theme.
    void ReloadThemeGfx(const std::filesystem::path& editRoot);
    /// Returns the total number of caves defined in the loaded configuration.
    int GetCaveCount() const;
};

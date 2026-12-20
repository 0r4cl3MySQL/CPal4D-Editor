#pragma once
#include <wx/wx.h>
#include <wx/graphics.h>
#include <map>
#include <vector>
#include "LocoDecoder.h"

/// Minigame preview module for Loco (tile-based track/train puzzle).
class LocoModule {
public:
    LocoConfig config;
    int selectedLevel = 1;
    float offsetX = 161.0f;
    float offsetY = 20.0f;
    int tileSize = 50;
    int idOffset = 0;

    bool showGround = true;
    bool showGrid = true;

    /// Loads Loco level definitions from the project workspace.
    void LoadMinigame(const std::string& romName, const std::filesystem::path& editRoot, const std::string& cdrIssue);
    /// Renders the active Loco level tiles and optional grid overlay.
    void Draw(wxGraphicsContext* gc, const std::map<std::string, std::vector<wxBitmap>>& decodedGfx);
};

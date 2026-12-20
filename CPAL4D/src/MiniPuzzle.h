#pragma once
#include <wx/wx.h>
#include <wx/graphics.h>
#include "PuzzleDecoder.h"

/// Minigame preview module for Puzzle (2D rectangular piece-box puzzle with rulers and hit-testing).
class PuzzleModule {
public:
    PuzzleConfig config;
    int selectedLevel = 0;
    int selectedBoxIndex = -1;
    bool showRulers = true;
    bool showGrid = false;
    wxBitmap bitmap;

    float offsetX = 0.0f;
    float offsetY = 0.0f;

    /// Loads Puzzle configuration and initializes the default level.
    void LoadMinigame(const std::string& romName, const std::filesystem::path& editRoot, const std::string& cdrIssue);
    /// Switches the active puzzle level and decodes its target image bitmap.
    void SetLevel(int levelIndex, const std::filesystem::path& editRoot);
    /// Renders the puzzle image, piece boxes, and optional rulers/grid.
    void Draw(wxGraphicsContext* gc);
    /// Returns the index of the puzzle box under the given world coordinates, or -1 if none.
    int HitTestBox(float worldX, float worldY) const;
};

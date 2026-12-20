#pragma once
#include "FlappyDecoder.h"
#include "LevDecoder.h"
#include <wx/graphics.h>
#include <wx/bitmap.h>
#include <string>
#include <map>
#include <vector>

/// Minigame preview module for Flappy (difficulty-tiered .lev puzzles, walls, and paths).
class FlappyModule {
public:
    FlappyConfig config;
    std::string selectedInspectorItem = "none";
    std::string m_romName = "flappy"; // Used to dynamically locate minigame asset folders

    int selectedDifficulty = 0;
    int selectedLevelIndex = 0;
    int selectedBackground = 0;

    bool showLogicalWalls = true;
    bool showLogicalPaths = true;

    LevScene currentLevScene;

    // Manually decoded wall tiles and auxiliary sprite sheets
    std::vector<wxBitmap> m_walls;
    std::map<std::string, std::vector<wxBitmap>> m_extraGfx;

    // Decoded background variants (e.g. back.gfx / back2.gfx)
    std::vector<wxBitmap> m_backgrounds;
    std::vector<std::string> m_bgNames;

    std::string debugMessage = "";

    /// Loads Flappy configuration, backgrounds, and shared GFX assets.
    void LoadMinigame(const std::string& romName, const std::filesystem::path& editRoot);
    /// Switches the active difficulty/level and decodes its corresponding .lev scene.
    void SetLevel(int difficulty, int levelIndex, const std::filesystem::path& editRoot);
    /// Renders the active Flappy level, walls, and optional logical overlays.
    void Draw(wxGraphicsContext* gc, const std::map<std::string, std::vector<wxBitmap>>& decodedGfx);
};

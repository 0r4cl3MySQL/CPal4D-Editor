#pragma once
#include <wx/wx.h>
#include <wx/graphics.h>
#include <vector>
#include <string>
#include "PacmanDecoder.h"

/// Minigame preview module for Pacman (maze tiles, creature spawns, and teleport links).
class PacmanModule {
public:
    PacmanConfig config;
    int selectedLevel = 1;

    std::vector<wxBitmap> mainGfxBmps;
    std::vector<wxBitmap> ontopGfxBmps;
    std::vector<wxBitmap> creatureGfxBmps;
    wxBitmap backBmp;

    bool showGround = true;
    bool showOntop = true;
    bool showAutoEdges = true; // Visual-only edge smoothing (never written back to INI)
    bool showLogic = true;     // Displays spawn zones and creature IDs
    bool showLinks = true;     // Displays teleport markers (T#) and destination lines

    int ontopOffsetX = 0;
    int ontopOffsetY = 0;
    int playerFrameId = 15;
    std::string selectedInspectorItem = "none";

    /// Loads Pacman level definitions and decodes tile, ontop, creature, and background GFX.
    void LoadMinigame(const std::string& minigameName, const std::filesystem::path& editRoot);
    /// Renders the active Pacman maze, entities, and optional logic/link overlays.
    void Draw(wxGraphicsContext* gc);
    /// Renders the room background bitmap or a solid fallback backdrop.
    void DrawBackground(wxGraphicsContext* gc, int roomWidth, int roomHeight, bool useWhiteBackground);
};

#pragma once
#include <wx/wx.h>
#include <wx/graphics.h>
#include <vector>
#include <string>
#include "BomberDecoder.h"

/// Minigame preview module for Bomber (grid-based maze, entities, keys, and logic links).
class BomberModule {
public:
    BomberConfig config;
    int selectedLevel = 1;

    std::vector<wxBitmap> mainGfxBmps;
    std::vector<wxBitmap> ontopGfxBmps;
    std::vector<wxBitmap> creatureGfxBmps;
    std::vector<wxBitmap> keyGfxBmps;

    // Exit door visual offset in pixels (positive = right/down, negative = left/up)
    float exitOffX = 40.0f;
    float exitOffY = 40.0f;

    bool showGround = true;
    bool showOntop = true;
    bool showLogic = false; // Disabled by default for rendering performance
    bool showLinks = true;
    std::string selectedInspectorItem = "none";

    /// Loads Bomber configuration and decodes all required GFX sprite sheets.
    void LoadMinigame(const std::string& minigameName, const std::filesystem::path& editRoot);
    /// Renders the active Bomber level layers and optional logic overlays.
    void Draw(wxGraphicsContext* gc, float camX, float camY, float zoom, int clientW, int clientH);

private:
    /// Maps a creature type and facing direction to its sprite frame index.
    int GetCreatureGfxId(int type, int plrDir);
};

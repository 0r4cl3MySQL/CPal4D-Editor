#pragma once
#include <wx/graphics.h>
#include <wx/bitmap.h>
#include <vector>
#include <string>
#include <filesystem>
#include "SpindaDecoder.h"

/// Minigame preview and editor module for Spinda (maze levels, creatures, keys, and patrol paths).
class SpindaModule {
public:
    SpindaConfig config;
    std::vector<wxBitmap> mainGfxBmps;
    std::vector<wxBitmap> creatureGfxBmps;

    /// Updates the type of a creature at the given index in the active level.
    void SetCreatureType(int index, int type);
    /// Updates the grid position of a creature at the given index in the active level.
    void SetCreaturePos(int index, int x, int y);
    /// Updates the type of a key at the given index in the active level.
    void SetKeyType(int index, int type);
    /// Updates the grid position of a key at the given index in the active level.
    void SetKeyPos(int index, int x, int y);

    int selectedLevel = 0;
    bool showGround = true;
    bool showOntop = true; // Toggles auto-edge border rendering
    bool showLinks = true; // Displays key-to-lock links
    bool showPaths = true; // Displays creature patrol paths

    bool showBackground = false;
    wxBitmap bgGfxBmp;

    std::string selectedInspectorItem = "none";

    /// Loads Spinda level definitions and decodes tile, creature, and background GFX sheets.
    void LoadMinigame(const std::string& minigameName, const std::filesystem::path& editRoot);
    /// Renders the active Spinda level, entities, patrol paths, and key-lock links.
    void Draw(wxGraphicsContext* gc);
    /// Maps a creature type and movement vector (dx, dy) to its sprite frame index.
    int GetCreatureGfxId(int type, int dx, int dy);
};

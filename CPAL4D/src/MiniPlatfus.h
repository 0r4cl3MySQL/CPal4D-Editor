#pragma once
#include <wx/wx.h>
#include <wx/graphics.h>
#include "PlatfusDecoder.h"
#include <filesystem>
#include <vector>

/// Minigame preview module for Platfus (grid-based platform/puzzle levels with auto-shadows).
class PlatfusModule {
public:
    /// Loads Platfus level definitions and decodes tile, creature, and background GFX sheets.
    void LoadMinigame(const std::string& minigameName, const std::filesystem::path& editRoot);
    /// Renders the active Platfus level, entities, and optional grid/link/shadow overlays.
    void Draw(wxGraphicsContext* gc);

    /// Maps a creature type and movement vector (dx, dy) to its sprite frame index.
    int GetCreatureGfxId(int type, int dx, int dy);

    PlatfusConfig config;
    int selectedLevel = 1;
    std::string selectedInspectorItem = "none";

    // Property Grid and editor visualization toggles
    bool showGrid = true;
    bool showLinks = true;
    bool showBg = false;
    bool showShadows = true; // Auto-edge dynamic shadows

    // Decoded sprite and background sheets
    std::vector<wxBitmap> mainGfxBmps;
    std::vector<wxBitmap> creatureGfxBmps;
    std::vector<wxBitmap> creature3GfxBmps;
    std::vector<wxBitmap> bgBmps;

private:
    /// Resolves an internal ROM asset path against the project's Edit directory.
    std::filesystem::path ResolveRomAssetPath(const std::string& internalPath, const std::filesystem::path& editRoot);
};

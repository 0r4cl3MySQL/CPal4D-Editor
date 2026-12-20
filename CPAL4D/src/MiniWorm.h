#pragma once
#include <wx/wx.h>
#include <wx/graphics.h>
#include "WormDecoder.h"

/// Minigame preview module for Worm (grid-based snake/worm levels with auto-shadows).
class WormModule {
public:
    WormConfig config;
    int selectedLevel = 0;

    bool showBg = true;
    bool showGround = true;
    bool showOntop = true;
    bool enableAutoShadows = true;
    std::string selectedInspectorItem = "none";

    std::vector<wxBitmap> mainGfxBmps;
    std::vector<wxBitmap> ontopGfxBmps;
    std::vector<wxBitmap> heroGfxBmps;

    /// Loads Worm level definitions and decodes ground, ontop, and hero GFX sheets.
    void LoadMinigame(const std::string& minigameName, const std::filesystem::path& editRoot);
    /// Renders the active Worm level and optional auto-shadow overlays.
    void Draw(wxGraphicsContext* gc);

private:
    /// Resolves an internal ROM asset path against the project's Edit directory.
    std::filesystem::path ResolveRomAssetPath(const std::string& internalPath, const std::filesystem::path& editRoot);
};

#pragma once
#include <wx/wx.h>
#include <wx/graphics.h>
#include "ArkDecoder.h"

/// Minigame preview module for Arkanoid/Ark (brick grid levels and multi-sheet GFX).
class ArkModule {
public:
    ArkConfig config;
    int selectedLevel = 0;

    std::string selectedInspectorItem = "none";

    // Decoded GFX sheets indexed by the file list declared in the minigame INI
    std::vector<std::vector<wxBitmap>> gfxFiles;

    bool showGrid = true;
    bool showBricks = true;

    // Brick cell dimensions in pixels
    float tileW = 22.0f;
    float tileH = 15.0f;

    /// Resolves an internal ROM asset path against the project's Edit directory.
    std::filesystem::path ResolveRomAssetPath(const std::string& internalPath, const std::filesystem::path& editRoot);
    /// Loads Ark level definitions and initial GFX sheets.
    void LoadMinigame(const std::string& minigameName, const std::filesystem::path& editRoot);
    /// Reloads all GFX sheets referenced by the current Ark configuration.
    void ReloadGfx(const std::filesystem::path& editRoot);
    /// Renders the active Ark brick layout and optional grid overlay.
    void Draw(wxGraphicsContext* gc);
};

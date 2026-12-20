#pragma once
#include <string>
#include <filesystem>
#include <vector>
#include <wx/graphics.h>
#include <wx/bitmap.h>
#include "KapkyDecoder.h"

/// Minigame preview module for Kapky (droplet-catching minigame and object gallery).
class KapkyModule {
public:
    KapkyConfig config;
    std::vector<wxBitmap> objektyGfx;

    bool showObjectGallery = true;
    std::string selectedInspectorItem = "none";

    /// Loads Kapky configuration and decodes object GFX sprites.
    void LoadMinigame(const std::string& romName, const std::filesystem::path& editRoot, const std::string& cdrIssue);
    /// Renders the Kapky minigame preview and optional object gallery.
    void Draw(wxGraphicsContext* gc);
};

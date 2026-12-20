#pragma once
#include <string>
#include <filesystem>
#include <vector>
#include <wx/graphics.h>
#include <wx/bitmap.h>
#include "AstroDecoder.h"

/// Minigame preview module for Astro (level selection and background rendering).
class AstroModule {
public:
    AstroConfig config;
    int selectedLevelIndex = 0;
    std::string selectedInspectorItem = "none";

    std::vector<wxBitmap> bgGfx;

    /// Loads Astro configuration and decodes background GFX assets.
    void LoadMinigame(const std::string& romName, const std::filesystem::path& editRoot, const std::string& cdrIssue);
    /// Renders the active Astro level.
    void Draw(wxGraphicsContext* gc);
};

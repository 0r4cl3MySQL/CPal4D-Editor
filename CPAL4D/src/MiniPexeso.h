#pragma once
#include "PexesoDecoder.h"
#include <wx/graphics.h>
#include <wx/bitmap.h>
#include <string>
#include <vector>

/// Minigame preview module for Pexeso (memory card-matching variants and pair layout).
class PexesoModule {
public:
    PexesoConfig config;
    std::string selectedInspectorItem = "none";
    std::string selectedVariant = "";
    int selectedPairIndex = -1;
    bool showBacks = false;

    float PexOffsetX = 60.0f;
    float PexOffsetY = 0.0f;

    wxBitmap m_bgBmp;
    std::vector<wxBitmap> m_cardBmps;

    /// Returns the card pair index under the given world coordinates, or -1 if none.
    int HitTestPair(float worldX, float worldY) const;

    /// Loads Pexeso configuration and initializes the default card variant.
    void LoadMinigame(const std::string& romName, const std::filesystem::path& editRoot);
    /// Switches the active Pexeso variant and decodes its background and card GFX frames.
    void SetVariant(const std::string& variantName, const std::filesystem::path& editRoot);
    /// Renders the card grid (faces or backs) and selection highlights.
    void Draw(wxGraphicsContext* gc);
};

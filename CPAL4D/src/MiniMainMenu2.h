#pragma once
#include <string>
#include <filesystem>
#include <vector>
#include <map>
#include <cmath>
#include <wx/graphics.h>
#include <wx/bitmap.h>
#include "MainMenu2Decoder.h"
#include "GfxDecoder.h"
#include "TxfDecoder.h"
#include "CbxDecoder.h"

/// Minigame preview module for MainMenu2 (multi-room hub menu with CBX hitboxes and TXF labels).
class MainMenu2Module {
public:
    MainMenu2Config config;
    std::string selectedInspectorItem = "none";

    std::vector<wxBitmap> m_iconsGfx;
    std::vector<wxBitmap> m_bgBmps;

    // Active sub-screen: 0 = Hub, 1 = Book (kn), 2 = Kitchen (ku), 3 = Lab (la), 4 = Wardrobe (sk)
    int selectedScreenIndex = 0;

    std::map<int, wxRect2DDouble> m_rowRects;

    /// Returns the menu row ID under the given world coordinates, or -1 if none.
    int HitTestRow(float worldX, float worldY) const;

    /// Loads MainMenu2 configuration, sub-screen backgrounds, and icon GFX frames.
    void LoadMinigame(const std::string& romName, const std::filesystem::path& editRoot, const std::string& cdrIssue);
    /// Renders the background bitmap for the currently selected sub-screen.
    void DrawBackground(wxGraphicsContext* gc);
    /// Renders menu items, TXF labels, and CBX interactive regions for the active sub-screen.
    void Draw(wxGraphicsContext* gc, const TxfScene& txf, const CbxScene& cbx);
};

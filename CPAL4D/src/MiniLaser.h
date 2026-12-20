#pragma once
#include <wx/wx.h>
#include <wx/graphics.h>
#include <vector>
#include <string>
#include "LaserDecoder.h"

/// Represents a selectable Laser level-pack variant discovered in the workspace.
struct LaserVariant {
    std::string name;
    bool isRegistered;
};

/// Static lookup tables matching the original blud.ini ontop tile behavior.
namespace LaserLogic {
    constexpr int ONTOPFX[] = {
        10, 10, 11, 0, 11, 0, 11, 0, 11, 0, 12, 12, 12, 12, 12, 12, 12, 12, 12, 13,
        13, 13, 13, 14, 14, 14, 14, 15, 16, 15, 16, 15, 16, 17, 17, 17, 17, 17, 17, 17, 17,
        0, 0, 0, 0, 0, 0, 0, 0
    };
    constexpr int ONTOPPARAM[] = {
        0, 1, 0, 0, 1, 1, 2, 2, 3, 3, 12, 14, 13, 11, 15, 9, 3, 6, 7, 0,
        2, 1, 3, 12, 6, 9, 3, 1, 1, 2, 2, 3, 3, 0, 1, 2, 3, 0, 1, 2, 3,
        0, 0, 0, 0, 0, 0, 0, 0
    };
    constexpr int ONTOPWALK[] = {
        1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 2, 2, 2, 2, 2, 2,
        2, 2, 2, 0, 0, 0, 0, 0, 0, 0, 0, 2, 2, 2, 2, 2, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0
    };
}

/// Minigame preview module for Laser (mirrors, emitters, lenses, colorizers, doors, and logic links).
class LaserModule {
public:
    LaserConfig config;
    int selectedLevel = 1;
    std::vector<LaserVariant> variants;
    int selectedVariantIndex = 0;

    std::vector<wxBitmap> mainGfxBmps;
    std::vector<wxBitmap> ontopGfxBmps;
    std::vector<wxBitmap> creatureGfxBmps;
    std::vector<wxBitmap> beamGfxBmps;
    wxBitmap backBmp;
    std::vector<wxBitmap> backBmps;

    bool showGround = true;
    bool showOntop = true;
    bool showTiledBackground = false;
    bool enableAutoShadows = true;

    // Logic and link visualization toggles
    bool showLogicLaser = true;   // Emitters and receivers
    bool showLogicMirror = true;  // Mirrors
    bool showLogicFast = true;    // ontop_data2 links (Target->Door, Button->Mirror)

    // Fine-tuned pixel offsets for lenses (IDs 26-34)
    int lens26OffX = -4, lens26OffY = 0;
    int lens28OffX = -4, lens28OffY = 0;
    int lens31OffX = -4, lens31OffY = 0;
    int lensOffX = -14, lensOffY = 0;

    // Fine-tuned pixel offsets for mirrors (ID 39 vs. IDs 40-42)
    int mirror39OffX = -10, mirror39OffY = 0;
    int mirrorOffX = -7, mirrorOffY = 0;

    // Fine-tuned pixel offsets for emitters (A: 35-36, B: 37-38)
    int emitAOffX = -15, emitAOffY = 0;
    int emitBOffX = -10, emitBOffY = 0;

    // Fine-tuned pixel offsets for beam colorizers
    int colorAOffX = -15, colorAOffY = 0;         // Type 1 (43-48)
    int colorBOffX = -15, colorBOffY = 0;         // Type 2 (55-60)
    int colorCOffX = -15, colorCOffY = 0;         // Type 3 (67-72)
    int colorOtherOffX = -10, colorOtherOffY = 0; // Remaining (49-54, 61-66, 73-78)

    // Fine-tuned pixel offsets for horizontal (79-102) and vertical (103-126) doors
    int hdoorOffX = 0, hdoorOffY = 11;
    int vdoorOffX = 3, vdoorOffY = 0;

    // Tile randomization multiplier (GFXRND)
    int rndMultiplier = 13;

    int playerFrameId = 40;
    std::string selectedInspectorItem = "none";

    // Live drag-preview state when authoring a new logic link
    bool isDrawingLink = false;
    wxPoint linkPreviewStart = wxPoint(-1, -1);
    wxPoint linkPreviewEnd = wxPoint(-1, -1);

    /// Loads a specific Laser level file and decodes all associated GFX sheets.
    void Load(const std::string& filepath, const std::filesystem::path& editRoot, const std::string& cdrIssue);
    /// Discovers Laser variants and loads the default minigame configuration.
    void LoadMinigame(const std::string& minigameName, const std::filesystem::path& editRoot);
    /// Renders the active Laser level, entities, beams, and logic overlays.
    void Draw(wxGraphicsContext* gc);
    /// Renders either the tiled/single background bitmap or a solid fallback backdrop.
    void DrawBackground(wxGraphicsContext* gc, int roomWidth, int roomHeight, bool useWhiteBackground);

private:
    /// Maps a player facing direction to its sprite frame index.
    int GetPlayerGfxId(int dir) const;
};

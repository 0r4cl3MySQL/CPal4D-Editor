#pragma once
#include <wx/wx.h>
#include <wx/graphics.h>
#include <vector>
#include <string>
#include "SokoDecoder.h"

/// Minigame preview module for Soko (Sokoban-style puzzle with crates, lasers, doors, and logic links).
class SokoModule {
public:
    SokoConfig config;
    int selectedLevel = 1;

    std::vector<wxBitmap> mainGfxBmps;
    std::vector<wxBitmap> ontopGfxBmps;
    std::vector<wxBitmap> beamGfxBmps;
    std::vector<wxBitmap> keyGfxBmps;
    std::vector<wxBitmap> creatureGfxBmps;

    // Fine-tuned pixel offsets for crates
    float crateOffX = -15.0f, crateOffY = 0.0f;

    // Fine-tuned pixel offsets for standard emitters (IDs 35-38)
    float emit35OffX = -16.0f, emit35OffY = 0.0f;
    float emit36OffX = -15.0f, emit36OffY = 0.0f;
    float emit37OffX = -10.0f, emit37OffY = 0.0f;
    float emit38OffX = -10.0f, emit38OffY = 0.0f;

    // Fine-tuned pixel offsets for horizontal and vertical doors
    float hdoorOffX = 0.0f, hdoorOffY = 11.0f;
    float vdoorOffX = 3.0f, vdoorOffY = 0.0f;

    // Fine-tuned pixel offsets for lenses
    float lens28OffX = -4.0f, lens28OffY = 0.0f;
    float lens31OffX = -4.0f, lens31OffY = 0.0f;
    float lensOffX = -14.0f, lensOffY = 0.0f;

    // Fine-tuned pixel offsets for mirrors (ID 39 vs. IDs 40-42)
    float mirror39OffX = -10.0f, mirror39OffY = 0.0f;
    float mirrorOffX = -7.0f, mirrorOffY = 0.0f;

    // Fine-tuned pixel offsets for beam colorizers
    float colorAOffX = -16.0f, colorAOffY = 0.0f;
    float colorBOffX = -16.0f, colorBOffY = 0.0f;
    float colorCOffX = -16.0f, colorCOffY = 0.0f;
    float colorOtherOffX = -10.0f, colorOtherOffY = 0.0f;

    // Fine-tuned pixel offsets for colored emitters (IDs 133-144)
    float extra133OffX = -16.0f, extra133OffY = 0.0f;
    float extra134OffX = -15.0f, extra134OffY = 0.0f;
    float extra135OffX = -10.0f, extra135OffY = 0.0f;
    float extra136OffX = -10.0f, extra136OffY = 0.0f;
    float extra137OffX = -16.0f, extra137OffY = 0.0f;
    float extra138OffX = -15.0f, extra138OffY = 0.0f;
    float extra139OffX = -10.0f, extra139OffY = 0.0f;
    float extra140OffX = -10.0f, extra140OffY = 0.0f;
    float extra141OffX = -16.0f, extra141OffY = 0.0f;
    float extra142OffX = -15.0f, extra142OffY = 0.0f;
    float extra143OffX = -10.0f, extra143OffY = 0.0f;
    float extra144OffX = -10.0f, extra144OffY = 0.0f;

    bool showGround = true;
    bool showOntop = true;
    bool showLogic = true;
    bool showLinks = true;
    bool enableAutoShadows = true;
    std::string selectedInspectorItem = "none";

    // Live drag-preview state when authoring a new logic link
    bool isDrawingLink = false;
    wxPoint linkPreviewStart = wxPoint(-1, -1);
    wxPoint linkPreviewEnd = wxPoint(-1, -1);

    /// Loads Soko level definitions and decodes all required GFX sprite sheets.
    void LoadMinigame(const std::string& minigameName, const std::filesystem::path& editRoot);
    /// Renders the active Soko level, entities, beams, and logic overlays.
    void Draw(wxGraphicsContext* gc);

private:
    /// Maps a creature type and facing direction to its sprite frame index.
    int GetCreatureGfxId(int type, int dir);
};
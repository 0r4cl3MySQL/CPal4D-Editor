#pragma once
#include <string>
#include <filesystem>
#include <vector>
#include <wx/graphics.h>
#include <wx/bitmap.h>
#include <wx/image.h>
#include "Puzzle3dDecoder.h"
#include "GfxDecoder.h"

/// Minigame preview module for Puzzle3D (3x3x3 isometric cube puzzle with rotation and floor filtering).
class Puzzle3dModule {
public:
    Puzzle3dConfig config;
    std::string selectedScreen = "";
    std::string selectedInspectorItem = "none";

    // Isometric grid basis vectors and origin in pixels
    int basePosX = 400;
    int basePosY = 325;
    int stepX_X = 65;
    int stepX_Y = 37;
    int stepY_X = -65;
    int stepY_Y = 37;
    int stepZ_Y = -75;

    int customOffsetX = 0;
    int customOffsetY = 0;

    int viewRotation = 0; // 0 = 0°, 1 = 90°, 2 = 180°, 3 = 270°
    int selectedSlotIndex = -1;
    int hoveredSlotIndex = -1;
    int swapFirstSlot = -1;
    int floorFilter = 0; // 0 = All floors, 1 = Floor 1 (0-8), 2 = Floor 2 (9-17), 3 = Floor 3 (18-26)
    bool showSlotLabels = false;
    bool showGhostGrid = true;
    bool showRulers = true;

    std::vector<wxBitmap> m_mainGfx;
    std::vector<wxBitmap> m_puzzleGfx;
    std::vector<wxImage> m_puzzleGfxImages;

    /// Loads Puzzle3D configuration and decodes shared UI/board GFX assets.
    void LoadMinigame(const std::string& romName, const std::filesystem::path& editRoot, const std::string& cdrIssue);
    /// Switches the active puzzle screen and loads its cube piece GFX sheet.
    void SetScreen(const std::string& screenId, const std::filesystem::path& editRoot);
    /// Renders the isometric 3D puzzle, ghost wireframe grid, and slot highlights.
    void Draw(wxGraphicsContext* gc);
    /// Returns the isometric slot index (0-26) under the given world coordinates, or -1 if none.
    int HitTestSlot(float worldX, float worldY) const;
    /// Replaces the piece placement sequence for the currently active screen.
    void SetSequence(const std::vector<int>& newSeq) {
        if (config.screens.count(selectedScreen)) config.screens[selectedScreen].sequence = newSeq;
    }

private:
    /// Decodes a relative GFX file into wxBitmaps and optionally retains raw wxImages.
    void LoadGfxFile(const std::filesystem::path& editRoot, const std::string& relativePath, std::vector<wxBitmap>& outBitmaps, std::vector<wxImage>* outImages = nullptr);
    /// Draws a single isometric wireframe cube centered at (cx, cy).
    void DrawIsoWireframeBox(wxGraphicsContext* gc, double cx, double cy, const wxColour& strokeCol, const wxColour& fillCol, double lineWidth) const;
};

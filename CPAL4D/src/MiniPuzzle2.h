#pragma once
#include <string>
#include <filesystem>
#include <vector>
#include <wx/graphics.h>
#include <wx/bitmap.h>
#include "Puzzle2Decoder.h"
#include "GfxDecoder.h"
#include "SprCanvas.h"

/// Minigame preview and editor module for Puzzle2 (SPR/GFX-backed freeform jigsaw puzzle).
class Puzzle2Module {
public:
    Puzzle2Config config;
    std::string selectedScreen = "";
    std::string selectedInspectorItem = "none";
    std::string currentSprRelPath = "";
    std::string currentGfxRelPath = "";

    int customOffsetX = 0;
    int customOffsetY = 0;
    int activeGfxFirst = 2;
    int puzzleOriginX = 0;
    int puzzleOriginY = 0;
    int puzzleWidth = 600;
    int puzzleHeight = 450;

    // All frames decoded from the active screen's .gfx (used by Content Browser & Add Piece mode)
    std::vector<wxImage> m_gfxImages;
    std::vector<wxBitmap> m_gfxBitmaps;
    std::vector<wxBitmap> m_gfxOutlines;

    // Live sprite instances from the active screen's .spr (editable and saved via SprEncoder)
    std::vector<LoadedSprFrame> m_sprFrames;

    // Legacy compatibility arrays for PropertyGrid visibility checkboxes
    std::vector<wxBitmap> m_activeSlice;
    std::vector<bool> m_pieceVisible;

    wxBitmap m_backgroundGfx;
    int selectedPieceIndex = -1;
    bool m_showDebugText = false;
    bool showGrid = false;
    bool showRulers = true;

    // Ghost preview state for Add Piece mode
    bool showAddPreview = false;
    wxBitmap addPreviewBmp;
    int addPreviewOffX = 0;
    int addPreviewOffY = 0;
    float addPreviewWorldX = 0.0f;
    float addPreviewWorldY = 0.0f;

    /// Loads Puzzle2 configuration from the project workspace.
    void LoadMinigame(const std::string& romName, const std::filesystem::path& editRoot, const std::string& cdrIssue);
    /// Switches the active puzzle screen and loads its .spr and .gfx assets.
    void SetScreen(const std::string& screenId, const std::filesystem::path& editRoot);
    /// Renders the background, puzzle pieces, selection outlines, and optional Add Piece ghost preview.
    void Draw(wxGraphicsContext* gc);
    /// Returns the index of the puzzle piece under the given world coordinates, or -1 if none.
    int HitTestPiece(float worldX, float worldY) const;
    /// Synchronizes the legacy active slice and visibility arrays with m_sprFrames.
    void SyncActiveSlice();

private:
    /// Decodes the .spr sprite definitions and .gfx frames for a given screen asset path.
    void LoadScreenAssets(const std::filesystem::path& editRoot, const std::string& relativePath);
};

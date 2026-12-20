#pragma once
#include <string>
#include <filesystem>
#include <vector>
#include <wx/graphics.h>
#include <wx/bitmap.h>
#include <wx/image.h>
#include "KrizovkaDecoder.h"
#include "TxfDecoder.h"

/// Minigame preview module for Krizovka (crossword grids, clue icons, and TXF word lookup).
class KrizovkaModule {
public:
    KrizovkaConfig config;
    std::string selectedInspectorItem = "none";
    std::string selectedLevel = "";
    int selectedWordIndex = -1;

    std::vector<wxBitmap> m_iconsGfx;
    std::vector<wxImage> m_iconImages;
    std::vector<wxBitmap> m_fieldsGfx;

    /// Loads Krizovka configuration and initializes the active crossword level.
    void LoadMinigame(const std::string& romName, const std::filesystem::path& editRoot, const std::string& cdrIssue);
    /// Decodes icon and field GFX sheets for the currently selected crossword level.
    void LoadLevelGfx(const std::filesystem::path& editRoot);
    /// Renders the active crossword grid, icons, and TXF-resolved clues.
    void Draw(wxGraphicsContext* gc, const TxfScene& txf);
    /// Returns the index of the crossword word at the given world coordinates, or -1 if none.
    int HitTestWord(float worldX, float worldY, const TxfScene& txf) const;
};

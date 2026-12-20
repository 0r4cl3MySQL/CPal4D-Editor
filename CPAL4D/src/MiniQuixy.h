#pragma once
#include <string>
#include <filesystem>
#include <vector>
#include <wx/graphics.h>
#include <wx/bitmap.h>
#include "QuixyDecoder.h"
#include "TxfDecoder.h"

/// Minigame preview module for Quixy (block puzzle with textured backgrounds and TXF text lookup).
class QuixyModule {
public:
    QuixyConfig config;
    int selectedLevelIndex = 1;
    bool showBlocks = true;
    bool showBackground = true;
    std::string selectedInspectorItem = "none";

    int blockRenderStyle = 0;

    // Background alignment offsets in pixels
    float bgOffsetX = 107.0f;
    float bgOffsetY = 25.0f;

    std::vector<wxBitmap> screensGfx;
    std::vector<wxBitmap> backsGfx;
    std::vector<wxBitmap> texturesGfx;

    const TxfScene* m_txfScene = nullptr;

    /// Loads Quixy configuration, decodes screen/background/texture GFX, and binds the TXF scene.
    void LoadMinigame(const std::string& romName, const std::filesystem::path& editRoot, const std::string& cdrIssue, const TxfScene* txfScene);
    /// Renders the active Quixy level background and blocks.
    void Draw(wxGraphicsContext* gc);
};

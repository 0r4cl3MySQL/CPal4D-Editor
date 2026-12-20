#pragma once
#include <string>
#include <filesystem>
#include <vector>
#include <map>
#include <wx/graphics.h>
#include <wx/bitmap.h>
#include "ZemepisDecoder.h"
#include "GfxDecoder.h"
#include "TxfDecoder.h"

/// Decoded GFX frame paired with its pivot offset for Zemepis map overlays.
struct ZemepisGfxFrame {
    wxBitmap bmp;
    int offsetX = 0;
    int offsetY = 0;
};

/// Minigame preview module for Zemepis (geography map quiz with TXF-backed region labels).
class ZemepisModule {
public:
    ZemepisConfig config;
    std::string selectedGeoPart = "";
    std::string selectedInspectorItem = "none";

    int customGfxOffsetX = 100;
    int customGfxOffsetY = 66;

    std::vector<ZemepisGfxFrame> m_gfxFrames;
    std::map<int, std::string> m_mapTexts;

    bool m_isTxfV42 = false; // Tracks whether the loaded TXF uses v4.2 text encoding

    /// Loads Zemepis configuration, map GFX frames, and localized region texts.
    void LoadMinigame(const std::string& romName, const std::filesystem::path& editRoot, const std::string& cdrIssue);
    /// Renders the active geography map and region overlays.
    void Draw(wxGraphicsContext* gc);
};

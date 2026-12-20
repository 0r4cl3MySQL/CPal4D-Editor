#pragma once
#include <string>
#include <filesystem>
#include <vector>
#include <wx/graphics.h>
#include <wx/bitmap.h>
#include "MainMenuDecoder.h"
#include "GfxDecoder.h"
#include "TxfDecoder.h"

/// Minigame preview module for MainMenu (icon layout, TXF labels, and message box overlay).
class MainMenuModule {
private:
    std::filesystem::path m_loadedIconsPath;
    std::filesystem::path m_loadedMboxPath;

public:
    MainMenuConfig config;
    std::string selectedInspectorItem = "none";
    std::vector<wxBitmap> m_iconsGfx;
    std::vector<wxBitmap> m_mboxGfx;

    // Independent message box overlay settings
    bool showMbox = true;
    double mboxX = 120.0;
    double mboxY = 100.0;
    double mboxW = 560.0;
    double mboxH = 420.0;
    double mboxAlpha = 0.65; // 0.0 (invisible) to 1.0 (opaque)

    wxColour m_mboxCenterColor = wxColour(0, 0, 0, 255);

    /// Loads MainMenu configuration and decodes icon and message box GFX sheets.
    void LoadMinigame(const std::string& romName, const std::filesystem::path& editRoot, const std::string& cdrIssue);
    /// Renders the menu icons, TXF text labels, and optional message box overlay.
    void Draw(wxGraphicsContext* gc, const TxfScene& txf);
};

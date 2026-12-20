#pragma once
#include <string>
#include <filesystem>
#include <vector>
#include <wx/graphics.h>
#include <wx/bitmap.h>
#include "GratulaceDecoder.h"

/// Minigame preview module for Gratulace (congratulation screen, icons, and message box overlay).
class GratulaceModule {
private:
    std::filesystem::path m_loadedIconsPath;
    std::filesystem::path m_loadedMboxPath;
    std::filesystem::path m_loadedBgPath;

public:
    GratulaceConfig config;
    std::string selectedInspectorItem = "none";
    std::vector<wxBitmap> m_iconsGfx;
    std::vector<wxBitmap> m_mboxGfx;

    bool showMbox = true;
    double mboxX = 20.0;
    double mboxY = 40.0;
    double mboxW = 760.0;
    double mboxH = 490.0;
    double mboxAlpha = 0.65;
    wxColour m_mboxCenterColor = wxColour(0, 0, 0, 255);

    wxBitmap m_bgBmp;

    bool HasBackground() const { return m_bgBmp.IsOk(); }
    /// Renders the decoded background bitmap if available.
    void DrawBackground(wxGraphicsContext* gc) const;

    /// Loads Gratulace configuration, background, icons, and message box GFX frames.
    void LoadMinigame(const std::string& romName, const std::filesystem::path& editRoot, const std::string& cdrIssue);
    /// Renders the Gratulace icons and optional message box overlay.
    void Draw(wxGraphicsContext* gc);
};

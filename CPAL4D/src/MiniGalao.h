#pragma once
#include "GalaoDecoder.h"
#include <wx/graphics.h>
#include <string>

/// Minigame preview module for Galao (multi-screen background and frame preview).
class GalaoModule {
public:
    GalaoConfig config;
    std::string selectedInspectorItem = "none";
    int selectedScreen = 0;
    int previewFrame = -1;

    std::vector<wxBitmap> bgFrames;

    /// Loads Galao configuration and decodes background screen frames.
    void LoadMinigame(const std::string& romName, const std::filesystem::path& editRoot);
    /// Renders the selected Galao screen or preview frame.
    void Draw(wxGraphicsContext* gc);
};

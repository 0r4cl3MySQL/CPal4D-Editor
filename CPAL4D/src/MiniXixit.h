#pragma once
#include <string>
#include <filesystem>
#include <vector>
#include <wx/graphics.h>
#include <wx/bitmap.h>
#include "XixitDecoder.h"

/// Minigame preview module for Xixit (falling-blocks puzzle).
class XixitModule {
public:
    XixitConfig config;
    std::string selectedInspectorItem = "none";

    /// Loads Xixit configuration from the project workspace.
    void LoadMinigame(const std::string& romName, const std::filesystem::path& editRoot, const std::string& cdrIssue);
    /// Renders the Xixit board preview.
    void Draw(wxGraphicsContext* gc);
};

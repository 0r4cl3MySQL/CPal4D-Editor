#pragma once
#include <string>
#include <filesystem>
#include <vector>
#include <wx/graphics.h>
#include <wx/bitmap.h>
#include "QuickmaniaDecoder.h"

/// Minigame preview module for Quickmania.
class QuickmaniaModule {
public:
    QuickmaniaConfig config;
    int selectedLevelIndex = 1;
    std::string selectedInspectorItem = "none";

    /// Loads Quickmania level definitions from the project workspace.
    void LoadMinigame(const std::string& romName, const std::filesystem::path& editRoot, const std::string& cdrIssue);
    /// Renders the currently selected Quickmania level.
    void Draw(wxGraphicsContext* gc);
};

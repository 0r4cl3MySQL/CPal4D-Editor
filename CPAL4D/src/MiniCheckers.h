#pragma once
#include <string>
#include <filesystem>
#include <wx/graphics.h>
#include "CheckersDecoder.h"

/// Minigame preview module for Checkers.
class CheckersModule {
public:
    CheckersConfig config;
    std::string selectedInspectorItem = "none";

    /// Loads Checkers configuration and assets from the project workspace.
    void LoadMinigame(const std::string& romName, const std::filesystem::path& editRoot, const std::string& cdrIssue);
    /// Renders the Checkers board preview.
    void Draw(wxGraphicsContext* gc);
};

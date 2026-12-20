#pragma once
#include <string>
#include <filesystem>
#include <wx/graphics.h>
#include "PiskDecoder.h"

/// Minigame preview module for Pisk (Piškvorky / Tic-Tac-Toe).
class PiskModule {
public:
    PiskConfig config;
    std::string selectedInspectorItem = "none";

    /// Loads Pisk configuration from the project workspace.
    void LoadMinigame(const std::string& romName, const std::filesystem::path& editRoot, const std::string& cdrIssue);
    /// Renders the Pisk board preview.
    void Draw(wxGraphicsContext* gc);
};

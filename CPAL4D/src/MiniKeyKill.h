#pragma once
#include <string>
#include <filesystem>
#include <wx/graphics.h>
#include "KeyKillDecoder.h"

/// Minigame preview module for KeyKill (typing/keyboard reflex minigame).
class KeyKillModule {
public:
    KeyKillConfig config;
    std::string selectedInspectorItem = "none";

    /// Loads KeyKill configuration from the project workspace.
    void LoadMinigame(const std::string& romName, const std::filesystem::path& editRoot, const std::string& cdrIssue);
    /// Renders the KeyKill minigame preview.
    void Draw(wxGraphicsContext* gc);
};

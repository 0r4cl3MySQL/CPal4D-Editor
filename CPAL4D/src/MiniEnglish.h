#pragma once
#include <wx/wx.h>
#include <wx/graphics.h>
#include "EnglishDecoder.h"

/// Minigame data module for English vocabulary/quiz exercises.
class EnglishModule {
public:
    EnglishConfig config;
    std::string selectedInspectorItem = "none";

    /// Loads and decodes the English minigame configuration from the project workspace.
    void LoadMinigame(const std::string& minigameName, const std::filesystem::path& editRoot);
};

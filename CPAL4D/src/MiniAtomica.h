#pragma once
#include <string>
#include <filesystem>
#include <wx/graphics.h>
#include "AtomicaDecoder.h"

/// Minigame preview module for Atomica.
class AtomicaModule {
public:
    AtomicaConfig config;
    std::string selectedInspectorItem = "none";

    /// Loads Atomica configuration and assets from the project workspace.
    void LoadMinigame(const std::string& romName, const std::filesystem::path& editRoot, const std::string& cdrIssue);
    /// Renders the Atomica minigame preview.
    void Draw(wxGraphicsContext* gc);
};

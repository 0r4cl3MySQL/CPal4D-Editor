#pragma once
#include <string>
#include <filesystem>
#include <vector>
#include <map>
#include <wx/graphics.h>
#include <wx/bitmap.h>
#include "TapperDecoder.h"
#include "GfxDecoder.h"

/// Minigame preview module for Tapper (multi-level background caching and rendering).
class TapperModule {
public:
    TapperConfig config;
    int selectedLevel = 1;
    std::string selectedInspectorItem = "none";

    std::map<std::string, std::vector<wxBitmap>> m_loadedBackgrounds;

    /// Loads Tapper level definitions from the project workspace.
    void LoadMinigame(const std::string& romName, const std::filesystem::path& editRoot, const std::string& cdrIssue);
    /// Renders the currently selected Tapper level.
    void Draw(wxGraphicsContext* gc);

    /// Lazily decodes and caches the background GFX frames for the given relative path.
    void EnsureBackgroundLoaded(const std::string& bgPath, const std::filesystem::path& editRoot);

private:
    /// Decodes a relative GFX file into a vector of wxBitmaps.
    void LoadGfxFile(const std::filesystem::path& editRoot, const std::string& relativePath, std::vector<wxBitmap>& outBitmaps);
};

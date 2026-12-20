#pragma once
#include <string>
#include <filesystem>
#include <vector>
#include <map>
#include "KsichtyDecoder.h"
#include <wx/graphics.h>
#include <wx/bitmap.h>

/// Single decoded sprite layer with its pivot offset for Ksichty face assembly.
struct KsichtyLayer {
    wxBitmap bitmap;
    int offsetX = 0;
    int offsetY = 0;
};

/// Per-category X/Y placement offsets for a specific CD-Romek issue.
struct KsichtyOffsets {
    float offX[8] = { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
    float offY[8] = { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
};

/// Minigame preview module for Ksichty (layered character face creator with per-issue offsets).
class KsichtyModule {
public:
    KsichtyConfig config;

    // Maps a CD-Romek issue number (e.g. 14, 16, 24) to its calibrated category offsets
    std::map<int, KsichtyOffsets> issueDatabase;
    int currentIssue = 14;

    std::vector<KsichtyLayer> mainFrames;
    std::vector<KsichtyLayer> partsFrames;

    int selectedParts[8] = { 0 };
    std::string selectedInspectorItem = "none";

    /// Loads Ksichty configuration and decodes base face and part sprite frames.
    void LoadMinigame(const std::string& romName, const std::filesystem::path& editRoot, const std::string& cdrIssue);
    /// Renders the assembled face using the currently selected parts and issue offsets.
    void Draw(wxGraphicsContext* gc);

    /// Populates built-in per-issue category offset presets.
    void InitializeDefaultOffsets();
    float GetOffsetX(int cat) const;
    void SetOffsetX(int cat, float val);
    float GetOffsetY(int cat) const;
    void SetOffsetY(int cat, float val);
};

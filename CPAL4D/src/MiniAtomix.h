#pragma once
#include <wx/wx.h>
#include <wx/graphics.h>
#include "AtomixDecoder.h"

/// Minigame preview module for Atomix (molecular puzzle boards, bonds, and auto-shadows).
class AtomixModule {
public:
    AtomixConfig config;
    int selectedLevel = 1;

    bool showGround = true;
    bool showMolecules = true;
    bool showSolutionBonds = true;
    bool showAutoShadows = true;
    std::string selectedInspectorItem = "none";

    std::vector<wxBitmap> gfxBmps;

    /// Loads Atomix level definitions and decodes atom/board GFX sprites.
    void LoadMinigame(const std::string& minigameName, const std::filesystem::path& editRoot);
    /// Renders the active Atomix puzzle board and optional solution bond overlays.
    void Draw(wxGraphicsContext* gc);

private:
    /// Resolves an internal ROM asset path against the project's Edit directory.
    std::filesystem::path ResolveRomAssetPath(const std::string& internalPath, const std::filesystem::path& editRoot);
};

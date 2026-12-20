#pragma once
#include "PoemsDecoder.h"
#include "TxfDecoder.h"
#include <wx/graphics.h>
#include <string>

/// Minigame preview module for Poems (renders TXF-backed poem verses with configurable offsets).
class PoemsModule {
public:
    PoemsConfig config;
    std::string selectedInspectorItem = "none";
    int selectedPoemIndex = 0;

    float PoemOffsetX = -52.5f;
    float PoemOffsetY = -10.0f;

    /// Loads Poems configuration from the project workspace.
    void LoadMinigame(const std::string& romName, const std::filesystem::path& editRoot);
    /// Renders the currently selected poem using text entries from the provided TXF scene.
    void Draw(wxGraphicsContext* gc, const TxfScene& txfScene);

private:
    /// Looks up a text string by ID in the loaded TXF scene.
    wxString GetTextFromTxf(int id, const TxfScene& txfScene);
};

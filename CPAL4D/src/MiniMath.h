#pragma once
#include <string>
#include <filesystem>
#include "MathDecoder.h"
#include <wx/graphics.h>

/// Minigame preview module for Math exercises.
class MathModule {
public:
    MathConfig config;
    int selectedExerciseIndex = 0;
    std::string selectedInspectorItem = "none";

    /// Loads Math exercise definitions from the project workspace.
    void LoadMinigame(const std::string& romName, const std::filesystem::path& editRoot, const std::string& cdrIssue);
    /// Renders the currently selected Math exercise preview.
    void Draw(wxGraphicsContext* gc);
};

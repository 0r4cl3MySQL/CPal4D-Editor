#pragma once
#include <string>
#include <filesystem>
#include <wx/graphics.h>
#include "XQuestDecoder.h"

/// Minigame preview module for XQuest.
class XQuestModule {
public:
    XQuestConfig config;
    int selectedLevel = 0;
    std::string selectedInspectorItem = "none";

    /// Loads XQuest level definitions from the project workspace.
    void LoadMinigame(const std::string& romName, const std::filesystem::path& editRoot, const std::string& cdrIssue);
    /// Renders the currently selected XQuest level.
    void Draw(wxGraphicsContext* gc);
};

#pragma once
#include <string>
#include <filesystem>
#include "MemorizeDecoder.h"

/// Minigame data module for Memorize.
class MemoModule {
public:
    MemorizeConfig config;
    std::string selectedInspectorItem = "none";

    /// Loads and decodes the Memorize minigame configuration from the project workspace.
    void LoadMinigame(const std::string& romName, const std::filesystem::path& editRoot, const std::string& cdrIssue);
};

#include "MiniQuickMania.h"
#include "MinigameUtils.h"

// Decodes Quickmania configuration and selects the first available level.
void QuickmaniaModule::LoadMinigame(const std::string& romName, const std::filesystem::path& editRoot, const std::string& cdrIssue) {
    config = QuickmaniaDecoder::Decode(editRoot / romName, editRoot, cdrIssue);

    if (config.isQuickmania) {
        if (!config.levels.empty()) selectedLevelIndex = config.levels.begin()->first;
    }
}

void QuickmaniaModule::Draw(wxGraphicsContext* gc) {
    if (!config.isQuickmania) return;
}

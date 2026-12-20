#include "MiniXQuest.h"

// Decodes XQuest level definitions and initializes the starting level.
void XQuestModule::LoadMinigame(const std::string& romName, const std::filesystem::path& editRoot, const std::string& cdrIssue) {
    config = XQuestDecoder::Decode(editRoot / romName, editRoot, cdrIssue);
    selectedLevel = config.startLevel;
}

void XQuestModule::Draw(wxGraphicsContext* gc) {
    if (!config.isXQuest) return;
}

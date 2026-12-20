#include "MiniCheckers.h"

// Decodes Checkers configuration from the project workspace.
void CheckersModule::LoadMinigame(const std::string& romName, const std::filesystem::path& editRoot, const std::string& cdrIssue) {
    config = CheckersDecoder::Decode(editRoot / romName, editRoot, cdrIssue);
}

void CheckersModule::Draw(wxGraphicsContext* gc) {
    if (!config.isCheckers) return;
    // Visuals are rendered by the standard engine SPR/BCK layers
}

#include "MiniKeyKill.h"

// Decodes KeyKill configuration from the project workspace.
void KeyKillModule::LoadMinigame(const std::string& romName, const std::filesystem::path& editRoot, const std::string& cdrIssue) {
    config = KeyKillDecoder::Decode(editRoot / romName, editRoot, cdrIssue);
}

void KeyKillModule::Draw(wxGraphicsContext* gc) {
    if (!config.isKeyKill) return;
}

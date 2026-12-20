#include "MiniPisk.h"

// Decodes Pisk (Piškvorky) configuration from the project workspace.
void PiskModule::LoadMinigame(const std::string& romName, const std::filesystem::path& editRoot, const std::string& cdrIssue) {
    config = PiskDecoder::Decode(editRoot / romName, editRoot, cdrIssue);
}

void PiskModule::Draw(wxGraphicsContext* gc) {
    if (!config.isPisk) return;
    // Visuals are rendered by the standard engine SPR/BCK layers
}

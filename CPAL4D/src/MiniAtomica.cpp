#include "MiniAtomica.h"

// Decodes Atomica configuration from the project workspace.
void AtomicaModule::LoadMinigame(const std::string& romName, const std::filesystem::path& editRoot, const std::string& cdrIssue) {
    config = AtomicaDecoder::Decode(editRoot / romName, editRoot, cdrIssue);
}

void AtomicaModule::Draw(wxGraphicsContext* gc) {
    if (!config.isAtomica) return;
}
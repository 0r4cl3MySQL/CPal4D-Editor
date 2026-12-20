#include "MiniMemo.h"

// Decodes Memorize minigame configuration from the project workspace.
void MemoModule::LoadMinigame(const std::string& romName, const std::filesystem::path& editRoot, const std::string& cdrIssue) {
    config = MemorizeDecoder::Decode(editRoot / romName, editRoot, cdrIssue);
}

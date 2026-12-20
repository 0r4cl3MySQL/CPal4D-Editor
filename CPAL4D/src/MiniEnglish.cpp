#include "MiniEnglish.h"

// Decodes English minigame exercises from the project workspace.
void EnglishModule::LoadMinigame(const std::string& minigameName, const std::filesystem::path& editRoot) {
    config = EnglishDecoder::Decode(minigameName, editRoot);
    selectedInspectorItem = "none";
}
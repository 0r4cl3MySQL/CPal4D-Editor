#include "MiniXixit.h"
#include "MinigameUtils.h"
#include "GfxDecoder.h"

// Decodes Xixit medal thresholds and INI parameters for the Property Grid.
void XixitModule::LoadMinigame(const std::string& romName, const std::filesystem::path& editRoot, const std::string& cdrIssue) {
    config = XixitDecoder::Decode(editRoot / romName, editRoot, cdrIssue);
}

void XixitModule::Draw(wxGraphicsContext* gc) {
    if (!config.isXixit) return;
}

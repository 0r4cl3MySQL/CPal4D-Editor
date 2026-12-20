#include "MiniAstro.h"
#include "MinigameUtils.h"
#include "GfxDecoder.h"

// Decodes Astro configuration and loads the main background sheet (astro_main.gfx).
void AstroModule::LoadMinigame(const std::string& romName, const std::filesystem::path& editRoot, const std::string& cdrIssue) {
    config = AstroDecoder::Decode(editRoot / romName, editRoot, cdrIssue);
    bgGfx.clear();

    if (config.isAstro) {
        if (config.levels.count(config.startLevel)) selectedLevelIndex = config.startLevel;
        else if (!config.levels.empty()) selectedLevelIndex = config.levels.begin()->first;

        auto bgPath = ResolveRomAssetPath(romName + "\\astro_main.gfx", editRoot);
        if (std::filesystem::exists(bgPath)) {
            auto frames = GfxDecoder::DecodeInRAM(bgPath.string());
            for (const auto& f : frames) {
                if (f.IsOk()) bgGfx.push_back(wxBitmap(f));
            }
        }
    }
}

void AstroModule::Draw(wxGraphicsContext* gc) {
    if (!config.isAstro) return;

    if (!bgGfx.empty() && bgGfx[0].IsOk()) {
        gc->DrawBitmap(bgGfx[0], 0, 0, bgGfx[0].GetWidth(), bgGfx[0].GetHeight());
    }
}
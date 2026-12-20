#include "MiniGalao.h"
#include "GfxDecoder.h"
#include "MinigameUtils.h"
#include <algorithm>

// Decodes Galao configuration and loads its multi-screen background sheet (screens.gfx).
void GalaoModule::LoadMinigame(const std::string& romName, const std::filesystem::path& editRoot) {
    config = GalaoDecoder::Decode(romName, editRoot);
    selectedInspectorItem = "none";
    selectedScreen = 0;
    previewFrame = -1;
    bgFrames.clear();

    if (!config.isGalao) return;

    std::vector<std::string> candidates = {
        "galao/screens.gfx",
        "galao/screen.gfx",
        "screens.gfx",
        "screen.gfx"
    };

    std::filesystem::path targetGfx;
    for (const auto& rel : candidates) {
        std::filesystem::path p = ResolveRomAssetPath(rel, editRoot);
        if (std::filesystem::exists(p)) {
            targetGfx = p;
            break;
        }
    }

    if (!targetGfx.empty()) {
        auto frames = GfxDecoder::DecodeInRAM(targetGfx.string());
        for (const auto& f : frames) {
            bgFrames.push_back(f.IsOk() ? wxBitmap(f) : wxNullBitmap);
        }
    }
}

// Renders either the explicit previewFrame or the frame mapped to selectedScreen.
void GalaoModule::Draw(wxGraphicsContext* gc) {
    if (!config.isGalao || bgFrames.empty()) return;

    int activeGfxFrame = previewFrame;
    if (activeGfxFrame < 0) {
        if (!config.screens.empty()) {
            int idx = std::clamp(selectedScreen, 0, (int)config.screens.size() - 1);
            activeGfxFrame = config.screens[idx];
        }
        else {
            activeGfxFrame = 0; // Fallback when INI omits screens=
        }
    }

    if (activeGfxFrame >= 0 && activeGfxFrame < (int)bgFrames.size() && bgFrames[activeGfxFrame].IsOk()) {
        wxBitmap& bmp = bgFrames[activeGfxFrame];
        gc->DrawBitmap(bmp, 0, 0, bmp.GetWidth(), bmp.GetHeight());
    }
}
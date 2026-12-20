#include "MiniKapky.h"
#include "MinigameUtils.h"
#include "GfxDecoder.h"
#include <wx/brush.h>
#include <wx/pen.h>
#include <wx/font.h>

// Decodes Kapky configuration and loads gameplay object sprites from objekty.gfx.
void KapkyModule::LoadMinigame(const std::string& romName, const std::filesystem::path& editRoot, const std::string& cdrIssue) {
    config = KapkyDecoder::Decode(editRoot / romName, editRoot, cdrIssue);
    objektyGfx.clear();

    if (config.isKapky) {
        auto objektyPath = ResolveRomAssetPath(romName + "\\objekty.gfx", editRoot);
        if (std::filesystem::exists(objektyPath)) {
            auto frames = GfxDecoder::DecodeInRAM(objektyPath.string());
            for (const auto& f : frames) {
                if (f.IsOk()) objektyGfx.push_back(wxBitmap(f));
            }
        }
    }
}

// Renders an optional diagnostic gallery of all decoded objekty.gfx sprites with their frame IDs.
void KapkyModule::Draw(wxGraphicsContext* gc) {
    if (!config.isKapky) return;

    if (showObjectGallery && !objektyGfx.empty()) {
        int startX = 50;
        int startY = 50;
        int currentX = startX;
        int currentY = startY;
        int rowHeight = 0;
        int maxRowWidth = 700;

        gc->SetFont(wxFont(10, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), *wxBLACK);

        for (size_t i = 0; i < objektyGfx.size(); ++i) {
            const auto& bmp = objektyGfx[i];
            if (!bmp.IsOk()) continue;

            if (currentX + bmp.GetWidth() > maxRowWidth) {
                currentX = startX;
                currentY += rowHeight + 40;
                rowHeight = 0;
            }

            gc->DrawBitmap(bmp, currentX, currentY, bmp.GetWidth(), bmp.GetHeight());

            wxString label = wxString::Format("ID: %d", (int)i);
            gc->DrawText(label, currentX, currentY + bmp.GetHeight() + 5);

            currentX += bmp.GetWidth() + 30;
            if (bmp.GetHeight() > rowHeight) {
                rowHeight = bmp.GetHeight();
            }
        }
    }
}

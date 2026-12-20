#include "MiniLoco.h"

// Decodes Loco level definitions and resets default board layout parameters.
void LocoModule::LoadMinigame(const std::string& romName, const std::filesystem::path& editRoot, const std::string& cdrIssue) {
    config = LocoDecoder::Decode(editRoot / romName, editRoot, cdrIssue);
    selectedLevel = 1;
    offsetX = 161.0f;
    offsetY = 20.0f;
    tileSize = 50;
    idOffset = 0;
    showGround = true;
    showGrid = true;
}

// Renders the 12x10 Loco track grid using decoded GFX tiles and an optional grid overlay.
void LocoModule::Draw(wxGraphicsContext* gc, const std::map<std::string, std::vector<wxBitmap>>& decodedGfx) {
    auto it = config.levels.find(selectedLevel);
    if (it == config.levels.end()) return;

    const std::vector<wxBitmap>* targetGfxArray = nullptr;
    for (const auto& pair : decodedGfx) {
        if (pair.first.find("loco") != std::string::npos) {
            targetGfxArray = &pair.second;
            break;
        }
    }
    if (!targetGfxArray && !decodedGfx.empty()) {
        targetGfxArray = &decodedGfx.begin()->second;
    }

    if (showGround) {
        for (int y = 0; y < 10; ++y) {
            for (int x = 0; x < 12; ++x) {
                int tileId = it->second.grid[y][x];
                float px = offsetX + (x * tileSize);
                float py = offsetY + (y * tileSize);

                // Frame 0 in loco.gfx is the 800x600 background; 00 in INI denotes an empty sliding slot
                if (tileId > 0) {
                    int targetId = tileId + idOffset;
                    if (targetGfxArray && targetId > 0 && targetId < (int)targetGfxArray->size() && (*targetGfxArray)[targetId].IsOk()) {
                        gc->DrawBitmap((*targetGfxArray)[targetId], px, py, (*targetGfxArray)[targetId].GetWidth(), (*targetGfxArray)[targetId].GetHeight());
                    }
                    else {
                        gc->SetPen(wxPen(wxColour(255, 180, 0, 220), 1));
                        gc->SetBrush(wxBrush(wxColour(255, 180, 0, 60)));
                        gc->DrawRectangle(px, py, tileSize, tileSize);
                        gc->SetFont(wxFont(9, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), *wxWHITE);
                        gc->DrawText(wxString::Format("%02d", tileId), px + 4, py + 4);
                    }
                }
            }
        }
    }

    if (showGrid) {
        gc->SetPen(wxPen(wxColour(255, 255, 255, 70), 1, wxPENSTYLE_SOLID));
        wxGraphicsPath gridPath = gc->CreatePath();
        for (int i = 0; i <= 12; ++i) {
            gridPath.MoveToPoint(offsetX + (i * tileSize), offsetY);
            gridPath.AddLineToPoint(offsetX + (i * tileSize), offsetY + (10 * tileSize));
        }
        for (int i = 0; i <= 10; ++i) {
            gridPath.MoveToPoint(offsetX, offsetY + (i * tileSize));
            gridPath.AddLineToPoint(offsetX + (12 * tileSize), offsetY + (i * tileSize));
        }
        gc->StrokePath(gridPath);
    }
}

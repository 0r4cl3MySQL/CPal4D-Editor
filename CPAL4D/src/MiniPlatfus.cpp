#include "MiniPlatfus.h"
#include "GfxDecoder.h"
#include <wx/msgdlg.h>
#include <algorithm>
#include <cmath>

// Resolves a Platfus asset path, checking Edited/ overrides before Exported-cdromek.res/.
std::filesystem::path PlatfusModule::ResolveRomAssetPath(const std::string& internalPath, const std::filesystem::path& editRoot) {
    std::string normalized = internalPath;
    for (char& c : normalized) { if (c == '\\') c = '/'; }
    if (!normalized.empty() && normalized[0] == '/') normalized = normalized.substr(1);

    std::filesystem::path pEdited1 = editRoot / "Edited" / "Exported-cdromek.res" / normalized;
    if (std::filesystem::exists(pEdited1)) return pEdited1;

    std::filesystem::path pEdited2 = editRoot / "Edited" / normalized;
    if (std::filesystem::exists(pEdited2)) return pEdited2;

    std::filesystem::path p1 = editRoot / "Exported-cdromek.res" / normalized;
    if (std::filesystem::exists(p1)) return p1;

    return editRoot / normalized;
}

// Decodes Platfus level data and loads ground, creature (potvory/potvory3), and background GFX sheets.
void PlatfusModule::LoadMinigame(const std::string& minigameName, const std::filesystem::path& editRoot) {
    config = PlatfusDecoder::Decode(minigameName, editRoot);
    mainGfxBmps.clear();
    creatureGfxBmps.clear();
    creature3GfxBmps.clear();
    bgBmps.clear();

    selectedLevel = config.startLevel;
    if (selectedLevel == 0 && config.levels.count(1)) selectedLevel = 1;
    else if (!config.levels.count(selectedLevel) && !config.levels.empty()) selectedLevel = config.levels.begin()->first;

    if (config.isPlatfus && !config.mainGfx.empty()) {
        auto path = ResolveRomAssetPath(config.mainGfx, editRoot);
        if (std::filesystem::exists(path)) {
            auto frames = GfxDecoder::DecodeInRAM(path.string());
            for (const auto& f : frames) mainGfxBmps.push_back(wxBitmap(f));
        }

        auto creatPath = ResolveRomAssetPath("blud/potvory.gfx", editRoot);
        if (std::filesystem::exists(creatPath)) {
            auto frames = GfxDecoder::DecodeInRAM(creatPath.string());
            for (const auto& f : frames) creatureGfxBmps.push_back(wxBitmap(f));
        }

        auto creat3Path = ResolveRomAssetPath("blud/potvory3.gfx", editRoot);
        if (std::filesystem::exists(creat3Path)) {
            auto frames = GfxDecoder::DecodeInRAM(creat3Path.string());
            for (const auto& f : frames) creature3GfxBmps.push_back(wxBitmap(f));
        }

        auto bgPath = ResolveRomAssetPath("blud/back.gfx", editRoot);
        if (!std::filesystem::exists(bgPath)) bgPath = ResolveRomAssetPath("blud/back2.gfx", editRoot);
        if (std::filesystem::exists(bgPath)) {
            auto frames = GfxDecoder::DecodeInRAM(bgPath.string());
            for (const auto& f : frames) {
                if (f.IsOk()) bgBmps.push_back(wxBitmap(f));
            }
        }
    }
}

// Maps creature type and dominant movement direction (dx, dy) to a sprite frame index.
int PlatfusModule::GetCreatureGfxId(int type, int dx, int dy) {
    // 0 = Right, 1 = Down, 2 = Left, 3 = Up
    int dir = 1;
    if (std::abs(dx) > std::abs(dy)) {
        dir = (dx > 0) ? 0 : 2;
    }
    else if (std::abs(dy) > std::abs(dx)) {
        dir = (dy > 0) ? 1 : 3;
    }

    if (type == 0) { // Spider: Right=0, Down=16, Left=32, Up=48
        if (dir == 0) return 0;
        if (dir == 1) return 16;
        if (dir == 2) return 32;
        return 48;
    }
    if (type == 1) { // Pindik: Right=80, Down=90, Left=100, Up=110
        if (dir == 0) return 80;
        if (dir == 1) return 90;
        if (dir == 2) return 100;
        return 110;
    }
    if (type == 2) { // Slime: Left/Right=144, Up/Down=160
        return (dir == 0 || dir == 2) ? 144 : 160;
    }

    if (type == 6) return 46;
    if (type == 8) return 58;
    if (type == 9) return 64;
    if (type == 10) return 70;

    return -1;
}

// Renders tiled background, auto-shadowed terrain, key-lock links, patrol paths, player/creatures, and grid.
void PlatfusModule::Draw(wxGraphicsContext* gc) {
    if (mainGfxBmps.empty()) return;

    auto it = config.levels.find(selectedLevel);
    if (it == config.levels.end()) return;
    const PlatfusLevel& lvl = it->second;

    int tileX = (config.wallXSz > 0) ? config.wallXSz : 30;
    int tileY = (config.wallYSz > 0) ? config.wallYSz : 30;

    double cx, cy, cw, ch;
    gc->GetClipBox(&cx, &cy, &cw, &ch);
    int startCol = std::max(0, (int)(cx / tileX));
    int endCol = std::min(100, (int)((cx + cw) / tileX) + 1);
    int startRow = std::max(0, (int)(cy / tileY));
    int endRow = std::min(80, (int)((cy + ch) / tileY) + 1);

    wxPen gridPen(wxColour(255, 255, 255, 30), 1, wxPENSTYLE_SHORT_DASH);

    int startBlockFrame = 42;
    if (config.extraParams.count("gfxstart0")) {
        try { startBlockFrame = std::stoi(config.extraParams.at("gfxstart0")); }
        catch (...) {}
    }

    auto getTileIdAt = [&](int tx, int ty) -> int {
        auto rowIt = lvl.lines.find(ty);
        if (rowIt != lvl.lines.end() && tx >= 0 && tx < (int)rowIt->second.length()) {
            char c = rowIt->second[tx];
            if (c == '0' || c == ' ') return -1;
            if (c == '~') return 16;
            if (c == 'V') return startBlockFrame;
            if (c == 'U') return 51;
            return (int)(unsigned char)c - 43;
        }
        return -1;
        };

    auto isSolid = [](int id) {
        return (id >= 19 && id <= 34) || (id >= 42 && id <= 51);
        };

    if (showBg && !bgBmps.empty()) {
        float mapWidth = 100.0f * tileX;
        float mapHeight = 80.0f * tileY;
        for (int i = (int)bgBmps.size() - 1; i >= 0; --i) {
            if (!bgBmps[i].IsOk()) continue;
            float bgW = bgBmps[i].GetWidth();
            float bgH = bgBmps[i].GetHeight();
            if (bgW > 0 && bgH > 0) {
                int bgStartCol = std::max(0, (int)(cx / bgW));
                int bgEndCol = std::min((int)(mapWidth / bgW) + 1, (int)((cx + cw) / bgW) + 1);
                int bgStartRow = std::max(0, (int)(cy / bgH));
                int bgEndRow = std::min((int)(mapHeight / bgH) + 1, (int)((cy + ch) / bgH) + 1);
                for (int y = bgStartRow; y <= bgEndRow; ++y) {
                    for (int x = bgStartCol; x <= bgEndCol; ++x) {
                        gc->DrawBitmap(bgBmps[i], x * bgW, y * bgH, bgW, bgH);
                    }
                }
            }
        }
    }

    for (int y = startRow; y <= endRow; ++y) {
        auto rowIt = lvl.lines.find(y);
        if (rowIt == lvl.lines.end()) continue;
        const std::string& row = rowIt->second;

        for (int x = startCol; x <= endCol && x < (int)row.length(); ++x) {
            char c = row[x];
            if (c == '0' || c == ' ') continue;

            int tileId = getTileIdAt(x, y);

            // Auto-edge dynamic shadow tiles (IDs 0..5) over base ground (ID 6)
            if (showShadows && tileId == 6) {
                int nT = getTileIdAt(x, y - 1);
                int nTR = getTileIdAt(x + 1, y - 1);
                int nR = getTileIdAt(x + 1, y);
                int mask = (isSolid(nTR) ? 1 : 0) | (isSolid(nT) ? 2 : 0) | (isSolid(nR) ? 4 : 0);
                switch (mask) {
                case 1: tileId = 2; break;
                case 2: tileId = 5; break;
                case 3: tileId = 3; break;
                case 4: tileId = 0; break;
                case 5: tileId = 1; break;
                case 6:
                case 7: tileId = 4; break;
                default: tileId = 6; break;
                }
            }

            if (c == 'V') {
                tileId = 43; // Closed start block in newer platfus2.ini
            }
            else if (tileId >= 42 && tileId <= 51) {
                int plrCellX = (lvl.plrX >= 0) ? (lvl.plrX / tileX) : -1;
                int plrCellY = (lvl.plrY >= 0) ? (lvl.plrY / tileY) : -1;
                // Under the player spawn 'U' uses start frame 42; elsewhere it uses open finish frame 51
                tileId = (x == plrCellX && y == plrCellY) ? 42 : 51;
            }

            float px = x * tileX, py = y * tileY;
            if (tileId >= 0 && tileId < (int)mainGfxBmps.size() && mainGfxBmps[tileId].IsOk()) {
                gc->DrawBitmap(mainGfxBmps[tileId], px, py, tileX, tileY);
            }
            else {
                gc->SetPen(*wxRED_PEN); gc->SetBrush(*wxTRANSPARENT_BRUSH);
                gc->DrawRectangle(px, py, tileX, tileY);
            }
        }
    }

    // Key-to-lock link lines
    if (showLinks) {
        for (size_t i = 0; i < lvl.keys.size(); ++i) {
            int kType = lvl.keys[i].type;
            if (kType >= 0 && kType <= 2) {
                int targetType = kType + 3;
                for (size_t j = 0; j < lvl.keys.size(); ++j) {
                    if (lvl.keys[j].type == targetType) {
                        float startX = lvl.keys[i].x + tileX / 2.0f;
                        float startY = lvl.keys[i].y + tileY / 2.0f;
                        float endX = lvl.keys[j].x + tileX / 2.0f;
                        float endY = lvl.keys[j].y + tileY / 2.0f;
                        wxColour linkCol = (kType == 0) ? wxColour(255, 50, 50, 200) :
                            (kType == 1) ? wxColour(200, 50, 255, 200) : wxColour(255, 255, 50, 200);
                        gc->SetPen(wxPen(linkCol, 2, wxPENSTYLE_SHORT_DASH));
                        gc->StrokeLine(startX, startY, endX, endY);
                    }
                }
            }
        }
    }

    // Keys and locks
    for (size_t i = 0; i < lvl.keys.size(); ++i) {
        float kx = lvl.keys[i].x;
        float ky = lvl.keys[i].y;
        int gfxId = 52 + lvl.keys[i].type;

        if (gfxId >= 0 && gfxId < (int)mainGfxBmps.size() && mainGfxBmps[gfxId].IsOk()) {
            float bmpW = mainGfxBmps[gfxId].GetWidth();
            float bmpH = mainGfxBmps[gfxId].GetHeight();
            float scale = std::min((float)tileX / bmpW, (float)tileY / bmpH);
            if (scale > 1.0f) scale = 1.0f;
            float drawX = kx + (tileX - (bmpW * scale)) / 2.0f;
            float drawY = ky + (tileY - (bmpH * scale)) / 2.0f;
            gc->DrawBitmap(mainGfxBmps[gfxId], drawX, drawY, bmpW * scale, bmpH * scale);
        }

        if (selectedInspectorItem == "key_" + std::to_string(i)) {
            gc->SetPen(wxPen(*wxYELLOW, 2)); gc->SetBrush(*wxTRANSPARENT_BRUSH);
            gc->DrawRectangle(kx - 2, ky - 2, tileX + 4, tileY + 4);
        }
    }

    // Creature patrol paths
    if (showLinks) {
        gc->SetFont(wxFont(9, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), *wxWHITE);
        for (size_t i = 0; i < lvl.creatures.size(); ++i) {
            const auto& cr = lvl.creatures[i];
            if (cr.ways.empty()) continue;
            bool isSelectedCr = (selectedInspectorItem == "creature_" + std::to_string(i));
            wxColour pathCol = isSelectedCr ? wxColour(255, 230, 0, 230) : wxColour(255, 60, 60, 180);
            gc->SetPen(wxPen(pathCol, isSelectedCr ? 3 : 2, wxPENSTYLE_SHORT_DASH));
            gc->StrokeLine(cr.x, cr.y, cr.ways[0].x, cr.ways[0].y);
            for (size_t w = 0; w + 1 < cr.ways.size(); ++w) {
                gc->StrokeLine(cr.ways[w].x, cr.ways[w].y, cr.ways[w + 1].x, cr.ways[w + 1].y);
            }
            if (cr.ways.size() > 2) {
                gc->StrokeLine(cr.ways.back().x, cr.ways.back().y, cr.ways.front().x, cr.ways.front().y);
            }
        }
    }

    // Player spawn (Right=80, Down=90, Left=100, Up=110)
    if (lvl.plrX > 0 || lvl.plrY > 0) {
        int plrGfxId = 90;
        switch (lvl.plrDir) {
        case 0: plrGfxId = 80;  break;
        case 1: plrGfxId = 90;  break;
        case 2: plrGfxId = 100; break;
        case 3: plrGfxId = 110; break;
        default: plrGfxId = 113; break;
        }

        if (plrGfxId >= 0 && plrGfxId < (int)creatureGfxBmps.size() && creatureGfxBmps[plrGfxId].IsOk()) {
            float pW = creatureGfxBmps[plrGfxId].GetWidth();
            float pH = creatureGfxBmps[plrGfxId].GetHeight();
            gc->DrawBitmap(creatureGfxBmps[plrGfxId], lvl.plrX - (pW / 2.0f), lvl.plrY - (pH / 2.0f), pW, pH);
        }
        else {
            gc->SetBrush(wxBrush(wxColour(0, 255, 0, 150)));
            gc->DrawEllipse(lvl.plrX - 15, lvl.plrY - 15, 30, 30);
        }
    }

    // Creatures
    for (size_t i = 0; i < lvl.creatures.size(); ++i) {
        const auto& cr = lvl.creatures[i];
        int dx = 0, dy = 1;
        if (!cr.ways.empty()) {
            for (const auto& w : cr.ways) {
                if (w.x != cr.x || w.y != cr.y) {
                    dx = w.x - cr.x;
                    dy = w.y - cr.y;
                    break;
                }
            }
        }

        int crGfxId = GetCreatureGfxId(cr.type, dx, dy);
        const std::vector<wxBitmap>* targetBmps = (cr.type > 4) ? &creature3GfxBmps : &creatureGfxBmps;

        if (cr.type > 4 && creature3GfxBmps.empty()) {
            float boxSize = 30.0f;
            gc->SetPen(wxPen(wxColour(255, 40, 40), 2));
            gc->SetBrush(wxBrush(wxColour(140, 0, 0, 180)));
            gc->DrawRectangle(cr.x - boxSize / 2.0f, cr.y - boxSize / 2.0f, boxSize, boxSize);

            gc->SetPen(wxPen(wxColour(255, 60, 60), 3));
            gc->StrokeLine(cr.x - 10, cr.y - 10, cr.x + 10, cr.y + 10);
            gc->StrokeLine(cr.x - 10, cr.y + 10, cr.x + 10, cr.y - 10);

            gc->SetFont(wxFont(7, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), *wxWHITE);
            gc->DrawText("Neni v CDR", cr.x - 22, cr.y + 16);
        }
        else if (crGfxId >= 0 && crGfxId < (int)targetBmps->size() && (*targetBmps)[crGfxId].IsOk()) {
            float cW = (*targetBmps)[crGfxId].GetWidth();
            float cH = (*targetBmps)[crGfxId].GetHeight();
            gc->DrawBitmap((*targetBmps)[crGfxId], cr.x - (cW / 2.0f), cr.y - (cH / 2.0f), cW, cH);
        }
        else {
            gc->SetPen(wxPen(wxColour(255, 100, 0, 200), 2)); gc->SetBrush(wxBrush(wxColour(255, 100, 0, 80)));
            gc->DrawEllipse(cr.x - 15, cr.y - 15, 30, 30);
        }

        if (selectedInspectorItem == "creature_" + std::to_string(i)) {
            gc->SetPen(wxPen(*wxYELLOW, 2)); gc->SetBrush(*wxTRANSPARENT_BRUSH);
            gc->DrawEllipse(cr.x - 18, cr.y - 18, 36, 36);
        }
    }

    if (selectedInspectorItem == "player") {
        gc->SetPen(wxPen(*wxYELLOW, 3, wxPENSTYLE_SOLID));
        gc->SetBrush(*wxTRANSPARENT_BRUSH);
        gc->DrawRectangle(lvl.plrX - 18, lvl.plrY - 18, 36, 36);
    }

    if (showGrid) {
        gc->SetPen(gridPen);
        for (int i = startCol; i <= endCol; ++i) gc->StrokeLine(i * tileX, startRow * tileY, i * tileX, endRow * tileY);
        for (int i = startRow; i <= endRow; ++i) gc->StrokeLine(startCol * tileX, i * tileY, endCol * tileX, i * tileY);
    }
}

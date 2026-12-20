#include <wx/wx.h>
#include "MiniSpinda.h"
#include "MinigameUtils.h"
#include "GfxDecoder.h"
#include <algorithm>
#include <cmath>

// Decodes Spinda level definitions and loads ground, creature (potvory.gfx), and background GFX.
void SpindaModule::LoadMinigame(const std::string& minigameName, const std::filesystem::path& editRoot) {
    config = SpindaDecoder::Decode(minigameName, editRoot);
    mainGfxBmps.clear();
    creatureGfxBmps.clear();

    selectedLevel = config.startLevel;
    if (selectedLevel == 0 && config.levels.count(1)) selectedLevel = 1;
    else if (!config.levels.count(selectedLevel) && !config.levels.empty()) selectedLevel = config.levels.begin()->first;

    if (config.isSpinda) {
        if (!config.mainGfx.empty()) {
            auto path = ResolveRomAssetPath(config.mainGfx, editRoot);
            if (std::filesystem::exists(path)) {
                auto frames = GfxDecoder::DecodeInRAM(path.string());
                for (const auto& f : frames) mainGfxBmps.push_back(wxBitmap(f));
            }
        }

        auto creatPath = ResolveRomAssetPath("blud/potvory.gfx", editRoot);
        if (std::filesystem::exists(creatPath)) {
            auto frames = GfxDecoder::DecodeInRAM(creatPath.string());
            for (const auto& f : frames) creatureGfxBmps.push_back(wxBitmap(f));
        }

        std::string bgRel = config.backGfx.empty() ? "blud/back2.gfx" : config.backGfx;
        auto bgPath = ResolveRomAssetPath(bgRel, editRoot);
        if (!std::filesystem::exists(bgPath)) bgPath = ResolveRomAssetPath("blud/back2.gfx", editRoot);
        if (std::filesystem::exists(bgPath)) {
            auto frames = GfxDecoder::DecodeInRAM(bgPath.string());
            if (!frames.empty()) bgGfxBmp = wxBitmap(frames[0]);
        }
    }
}

// Maps creature type and dominant movement vector (dx, dy) to a sprite frame index in potvory.gfx.
int SpindaModule::GetCreatureGfxId(int type, int dx, int dy) {
    int dir = 1; // Default Down
    if (dx != 0 || dy != 0) {
        if (std::abs(dx) >= std::abs(dy)) {
            dir = (dx > 0) ? 0 : 2;
        }
        else {
            dir = (dy > 0) ? 1 : 3;
        }
    }

    if (type == 0) { // Spider: Right=0, Down=16, Left=32, Up=48
        if (dir == 0) return 0;
        if (dir == 1) return 16;
        if (dir == 2) return 32;
        if (dir == 3) return 48;
    }
    if (type == 1) { // Pindik: Right=80, Down=90, Left=100, Up=111
        if (dir == 0) return 80;
        if (dir == 1) return 90;
        if (dir == 2) return 100;
        if (dir == 3) return 111;
    }
    if (type == 2) { // Slime: Left/Right=144, Up/Down=160
        if (dir == 0 || dir == 2) return 144;
        if (dir == 1 || dir == 3) return 160;
    }
    if (type == 4) { // Pinda (Player): Right=188, Down=198, Left=208, Up=218
        if (dir == 0) return 188;
        if (dir == 1) return 198;
        if (dir == 2) return 208;
        if (dir == 3) return 218;
    }

    return 0;
}

void SpindaModule::SetCreatureType(int index, int type) {
    if (config.levels.count(selectedLevel) && index >= 0 && index < (int)config.levels[selectedLevel].creatures.size()) {
        config.levels[selectedLevel].creatures[index].type = type;
    }
}

void SpindaModule::SetCreaturePos(int index, int x, int y) {
    if (config.levels.count(selectedLevel) && index >= 0 && index < (int)config.levels[selectedLevel].creatures.size()) {
        config.levels[selectedLevel].creatures[index].x = x;
        config.levels[selectedLevel].creatures[index].y = y;
    }
}

void SpindaModule::SetKeyType(int index, int type) {
    if (config.levels.count(selectedLevel) && index >= 0 && index < (int)config.levels[selectedLevel].keys.size()) {
        config.levels[selectedLevel].keys[index].type = type;
    }
}

void SpindaModule::SetKeyPos(int index, int x, int y) {
    if (config.levels.count(selectedLevel) && index >= 0 && index < (int)config.levels[selectedLevel].keys.size()) {
        config.levels[selectedLevel].keys[index].x = x;
        config.levels[selectedLevel].keys[index].y = y;
    }
}

// Renders tiled background, terrain with bitmask auto-edges (gravel/grass), key-lock links,
// numbered patrol paths, player/creature sprites, and the grid overlay.
void SpindaModule::Draw(wxGraphicsContext* gc) {
    if (mainGfxBmps.empty()) return;

    auto it = config.levels.find(selectedLevel);
    if (it == config.levels.end()) return;
    const SpindaLevel& lvl = it->second;

    int tileSize = 30;

    double cx, cy, cw, ch;
    gc->GetClipBox(&cx, &cy, &cw, &ch);

    int startCol = std::max(0, (int)(cx / tileSize));
    int endCol = std::min(100, (int)((cx + cw) / tileSize) + 1);
    int startRow = std::max(0, (int)(cy / tileSize));
    int endRow = std::min(80, (int)((cy + ch) / tileSize) + 1);

    wxPen gridPen(wxColour(255, 255, 255, 30), 1, wxPENSTYLE_SHORT_DASH);

    // 0. Tiled background layer
    if (showBackground && bgGfxBmp.IsOk()) {
        float bgW = bgGfxBmp.GetWidth();
        float bgH = bgGfxBmp.GetHeight();

        if (bgW > 0 && bgH > 0) {
            int bgStartCol = std::max(0, (int)(cx / bgW));
            int bgEndCol = (int)((cx + cw) / bgW) + 1;
            int bgStartRow = std::max(0, (int)(cy / bgH));
            int bgEndRow = (int)((cy + ch) / bgH) + 1;

            for (int y = bgStartRow; y <= bgEndRow; ++y) {
                for (int x = bgStartCol; x <= bgEndCol; ++x) {
                    gc->DrawBitmap(bgGfxBmp, x * bgW, y * bgH, bgW, bgH);
                }
            }
        }
    }

    auto getTileIdAt = [&](int tx, int ty) -> int {
        auto rowIt = lvl.lines.find(ty);
        if (rowIt != lvl.lines.end() && tx >= 0 && tx < (int)rowIt->second.length()) {
            char c = rowIt->second[tx];
            if (c == '0' || c == ' ') return -1;
            if (c == '~' || c == ';') return 13; // Bridge
            if (c == 'J') return 37;             // Finish block
            return (int)(unsigned char)c - 46;
        }
        return -1;
        };

    // Bitmask edge lookup tables (bits: 1=Top, 2=Right, 4=Bottom, 8=Left)
    auto getGravelEdges = [&](int mask) -> std::vector<int> {
        switch (mask) {
        case 1: return { 75 }; case 2: return { 86 }; case 3: return { 89 };
        case 4: return { 82 }; case 5: return { 75, 82 }; case 6: return { 90 };
        case 7: return { 89, 82 }; case 8: return { 78 }; case 9: return { 81 };
        case 10: return { 78, 86 }; case 11: return { 81, 86 }; case 12: return { 85 };
        case 13: return { 81, 82 }; case 14: return { 85, 86 }; case 15: return { 81, 90 };
        }
        return {};
        };

    auto getGrassEdges = [&](int mask) -> std::vector<int> {
        switch (mask) {
        case 1: return { 91 }; case 2: return { 102 }; case 3: return { 105 };
        case 4: return { 98 }; case 5: return { 91, 98 }; case 6: return { 106 };
        case 7: return { 105, 98 }; case 8: return { 94 }; case 9: return { 97 };
        case 10: return { 94, 102 }; case 11: return { 97, 102 }; case 12: return { 101 };
        case 13: return { 97, 98 }; case 14: return { 101, 102 }; case 15: return { 107 };
        }
        return {};
        };

    auto getInternalGrassEdges = [&](int mask, int x, int y) -> std::vector<int> {
        switch (mask) {
        case 1: return { 44 + ((x + y) % 3) }; case 2: return { 62 + ((x + y) % 3) };
        case 3: return { 65 }; case 4: return { 51 + ((x + y) % 3) };
        case 5: return { 54 + ((x + y) % 6) }; case 6: return { 72 };
        case 7: return { 73 }; case 8: return { 47 + ((x + y) % 3) };
        case 9: return { 50 }; case 10: return { 66 + ((x + y) % 5) };
        case 11: return { 71 }; case 12: return { 60 };
        case 13: return { 61 }; case 14: return { 74 }; case 15: return { 107 };
        }
        return {};
        };

    // 1. Ground tiles and auto-edge borders
    if (showGround) {
        for (int y = startRow; y <= endRow; ++y) {
            for (int x = startCol; x <= endCol; ++x) {
                int tileId = getTileIdAt(x, y);
                float px = x * tileSize, py = y * tileSize;

                if (tileId >= 0 && tileId < (int)mainGfxBmps.size() && mainGfxBmps[tileId].IsOk()) {
                    gc->DrawBitmap(mainGfxBmps[tileId], px, py, tileSize, tileSize);
                }
                else if (tileId >= 0) {
                    gc->SetPen(*wxRED_PEN); gc->SetBrush(*wxTRANSPARENT_BRUSH);
                    gc->DrawRectangle(px, py, tileSize, tileSize);
                    gc->SetFont(wxFont(8, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), *wxRED);
                    gc->DrawText(wxString::Format("%d", tileId), px + 5, py + 5);
                }

                auto drawEdgeArray = [&](const std::vector<int>& edges) {
                    for (int baseId : edges) {
                        int idToDraw = baseId;
                        if (baseId == 75 || baseId == 78 || baseId == 82 || baseId == 86 ||
                            baseId == 91 || baseId == 94 || baseId == 98 || baseId == 102) {
                            idToDraw += ((x + y) % 3);
                        }

                        if (idToDraw >= 0 && idToDraw < (int)mainGfxBmps.size() && mainGfxBmps[idToDraw].IsOk()) {
                            float nativeW = mainGfxBmps[idToDraw].GetWidth();
                            float nativeH = mainGfxBmps[idToDraw].GetHeight();
                            float drawX = px, drawY = py, drawW = tileSize, drawH = tileSize;

                            if ((idToDraw >= 75 && idToDraw <= 77) || (idToDraw >= 91 && idToDraw <= 93)) {
                                drawW = tileSize; drawH = nativeH;
                            }
                            else if ((idToDraw >= 78 && idToDraw <= 80) || (idToDraw >= 94 && idToDraw <= 96)) {
                                drawW = nativeW; drawH = tileSize;
                            }
                            else if ((idToDraw >= 82 && idToDraw <= 84) || (idToDraw >= 98 && idToDraw <= 100)) {
                                drawW = tileSize; drawH = nativeH;
                                drawY = py + tileSize - nativeH;
                            }
                            else if ((idToDraw >= 86 && idToDraw <= 88) || (idToDraw >= 102 && idToDraw <= 104)) {
                                drawW = nativeW; drawH = tileSize;
                                drawX = px + tileSize - nativeW;
                            }
                            gc->DrawBitmap(mainGfxBmps[idToDraw], drawX, drawY, drawW, drawH);
                        }
                    }
                    };

                auto isGravel = [](int id) { return (id >= 0 && id <= 3) || (id >= 19 && id <= 21); };
                auto isGrass = [](int id) { return (id >= 4 && id <= 9) || (id >= 16 && id <= 18) || (id >= 22 && id <= 27); };

                int nT = getTileIdAt(x, y - 1);
                int nR = getTileIdAt(x + 1, y);
                int nB = getTileIdAt(x, y + 1);
                int nL = getTileIdAt(x - 1, y);

                if (showOntop) {
                    if (tileId >= 0 && tileId <= 3) {
                        int mask = (isGrass(nT) ? 1 : 0) | (isGrass(nR) ? 2 : 0) |
                            (isGrass(nB) ? 4 : 0) | (isGrass(nL) ? 8 : 0);
                        if (mask > 0) drawEdgeArray(getInternalGrassEdges(mask, x, y));
                    }

                    if (tileId == -1) {
                        int gravelMask = (isGravel(nT) ? 1 : 0) | (isGravel(nR) ? 2 : 0) |
                            (isGravel(nB) ? 4 : 0) | (isGravel(nL) ? 8 : 0);
                        int grassMask = (isGrass(nT) ? 1 : 0) | (isGrass(nR) ? 2 : 0) |
                            (isGrass(nB) ? 4 : 0) | (isGrass(nL) ? 8 : 0);

                        if (gravelMask > 0) drawEdgeArray(getGravelEdges(gravelMask));
                        if (grassMask > 0) drawEdgeArray(getGrassEdges(grassMask));
                    }
                }
            }
        }
    }

    // 2. Key-to-lock links
    if (showLinks) {
        for (size_t i = 0; i < lvl.keys.size(); ++i) {
            int kType = lvl.keys[i].type;
            if (kType >= 0 && kType <= 2) {
                int targetType = kType + 3;
                for (size_t j = 0; j < lvl.keys.size(); ++j) {
                    if (lvl.keys[j].type == targetType) {
                        float startX = lvl.keys[i].x + tileSize / 2.0f;
                        float startY = lvl.keys[i].y + tileSize / 2.0f;
                        float endX = lvl.keys[j].x + tileSize / 2.0f;
                        float endY = lvl.keys[j].y + tileSize / 2.0f;

                        wxColour linkCol = *wxWHITE;
                        if (kType == 0) linkCol = wxColour(255, 50, 50, 200);
                        else if (kType == 1) linkCol = wxColour(200, 50, 255, 200);
                        else if (kType == 2) linkCol = wxColour(255, 255, 50, 200);

                        gc->SetPen(wxPen(linkCol, 2, wxPENSTYLE_SHORT_DASH));
                        gc->StrokeLine(startX, startY, endX, endY);
                    }
                }
            }
        }
    }

    // 3. Keys and locks
    for (size_t i = 0; i < lvl.keys.size(); ++i) {
        float kx = lvl.keys[i].x;
        float ky = lvl.keys[i].y;
        int keyGfxId = config.gfxKey0 + lvl.keys[i].type;

        if (keyGfxId >= 0 && keyGfxId < (int)mainGfxBmps.size() && mainGfxBmps[keyGfxId].IsOk()) {
            float bmpW = mainGfxBmps[keyGfxId].GetWidth();
            float bmpH = mainGfxBmps[keyGfxId].GetHeight();
            float drawX = kx + (tileSize - bmpW) / 2.0f;
            float drawY = ky + (tileSize - bmpH) / 2.0f;
            gc->DrawBitmap(mainGfxBmps[keyGfxId], drawX, drawY, bmpW, bmpH);
        }
        else {
            gc->SetPen(wxPen(*wxCYAN, 2)); gc->SetBrush(wxBrush(wxColour(0, 255, 255, 100)));
            gc->DrawRectangle(kx, ky, tileSize, tileSize);
            gc->SetFont(wxFont(8, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), *wxWHITE);
            gc->DrawText(wxString::Format("K%d", lvl.keys[i].type), kx + 5, ky + 5);
        }

        if (selectedInspectorItem == "key_" + std::to_string(i)) {
            gc->SetPen(wxPen(*wxYELLOW, 2)); gc->SetBrush(*wxTRANSPARENT_BRUSH);
            gc->DrawRectangle(kx - 2, ky - 2, tileSize + 4, tileSize + 4);
        }
    }

    // 4. Creature patrol paths with numbered waypoints
    if (showPaths) {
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

            for (size_t w = 0; w < cr.ways.size(); ++w) {
                double wx = cr.ways[w].x;
                double wy = cr.ways[w].y;
                gc->SetPen(wxPen(wxColour(0, 0, 0, 220), 2));
                gc->SetBrush(wxBrush(isSelectedCr ? wxColour(255, 215, 0, 255) : wxColour(255, 70, 70, 230)));
                gc->DrawEllipse(wx - 5, wy - 5, 10, 10);

                wxString numStr = wxString::Format("%zu", w);
                double tw = 0, th = 0;
                gc->GetTextExtent(numStr, &tw, &th);
                gc->SetBrush(wxBrush(wxColour(0, 0, 0, 180)));
                gc->SetPen(*wxTRANSPARENT_PEN);
                gc->DrawRoundedRectangle(wx + 6, wy - th / 2 - 2, tw + 6, th + 4, 3);
                gc->DrawText(numStr, wx + 9, wy - th / 2);
            }
        }
    }

    // 5. Player spawn
    if (lvl.plrX > 0 || lvl.plrY > 0) {
        int pdx = 0, pdy = -1;
        if (lvl.plrDir == 0) { pdx = 1; pdy = 0; }
        else if (lvl.plrDir == 1) { pdx = 0; pdy = 1; }
        else if (lvl.plrDir == 2) { pdx = -1; pdy = 0; }
        else if (lvl.plrDir == 3) { pdx = 0; pdy = -1; }

        int plrGfxId = GetCreatureGfxId(4, pdx, pdy);
        if (plrGfxId >= 0 && plrGfxId < (int)creatureGfxBmps.size() && creatureGfxBmps[plrGfxId].IsOk()) {
            float pW = creatureGfxBmps[plrGfxId].GetWidth(), pH = creatureGfxBmps[plrGfxId].GetHeight();
            gc->DrawBitmap(creatureGfxBmps[plrGfxId], lvl.plrX - (pW / 2.0f), lvl.plrY - (pH / 2.0f), pW, pH);
        }
        else {
            gc->SetBrush(wxBrush(wxColour(0, 255, 0, 150)));
            gc->DrawEllipse(lvl.plrX - 15, lvl.plrY - 15, 30, 30);
        }
    }

    // 6. Creatures oriented along their first patrol segment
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

        if (crGfxId >= 0 && crGfxId < (int)creatureGfxBmps.size() && creatureGfxBmps[crGfxId].IsOk()) {
            float cW = creatureGfxBmps[crGfxId].GetWidth(), cH = creatureGfxBmps[crGfxId].GetHeight();
            gc->DrawBitmap(creatureGfxBmps[crGfxId], cr.x - (cW / 2.0f), cr.y - (cH / 2.0f), cW, cH);
        }
        else {
            gc->SetPen(wxPen(wxColour(255, 100, 0, 200), 2)); gc->SetBrush(wxBrush(wxColour(255, 100, 0, 80)));
            gc->DrawEllipse(cr.x - 15, cr.y - 15, 30, 30);
            gc->SetFont(wxFont(10, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), *wxWHITE);
            gc->DrawText(wxString::Format("%d", cr.type), cr.x - 8, cr.y - 8);
        }

        if (selectedInspectorItem == "creature_" + std::to_string(i)) {
            gc->SetPen(wxPen(*wxYELLOW, 2)); gc->SetBrush(*wxTRANSPARENT_BRUSH);
            gc->DrawEllipse(cr.x - 18, cr.y - 18, 36, 36);
        }
    }

    gc->SetPen(wxPen(*wxYELLOW, 3, wxPENSTYLE_SOLID));
    gc->SetBrush(*wxTRANSPARENT_BRUSH);
    if (selectedInspectorItem == "player") gc->DrawRectangle(lvl.plrX - 18, lvl.plrY - 18, 36, 36);

    gc->SetPen(gridPen);
    for (int i = startCol; i <= endCol; ++i) gc->StrokeLine(i * tileSize, startRow * tileSize, i * tileSize, endRow * tileSize);
    for (int i = startRow; i <= endRow; ++i) gc->StrokeLine(startCol * tileSize, i * tileSize, endCol * tileSize, i * tileSize);
}

#include "MiniPacman.h"
#include "MinigameUtils.h"
#include "GfxDecoder.h"
#include <fstream>
#include <sstream>
#include <algorithm>

// Decodes Pacman level definitions and loads background, ground, ontop, and creature GFX sheets.
void PacmanModule::LoadMinigame(const std::string& minigameName, const std::filesystem::path& editRoot) {
    config = PacmanDecoder::Decode(minigameName, editRoot);
    mainGfxBmps.clear();
    ontopGfxBmps.clear();
    creatureGfxBmps.clear();
    backBmp = wxNullBitmap;

    selectedLevel = config.startLevel;
    if (selectedLevel == 0 && config.levels.count(1)) selectedLevel = 1;
    else if (!config.levels.count(selectedLevel) && !config.levels.empty()) selectedLevel = config.levels.begin()->first;

    if (config.isCustomBlud) {
        if (!config.backGfx.empty()) {
            auto path = ResolveRomAssetPath(config.backGfx, editRoot);
            if (std::filesystem::exists(path)) {
                auto frames = GfxDecoder::DecodeInRAM(path.string());
                if (!frames.empty() && frames[0].IsOk()) backBmp = wxBitmap(frames[0]);
            }
        }
        if (!config.mainGfx.empty()) {
            auto path = ResolveRomAssetPath(config.mainGfx, editRoot);
            if (std::filesystem::exists(path)) {
                auto frames = GfxDecoder::DecodeInRAM(path.string());
                for (const auto& f : frames) mainGfxBmps.push_back(wxBitmap(f));
            }
        }
        if (!config.ontopGfx.empty()) {
            auto path = ResolveRomAssetPath(config.ontopGfx, editRoot);
            if (std::filesystem::exists(path)) {
                auto frames = GfxDecoder::DecodeInRAM(path.string());
                for (const auto& f : frames) ontopGfxBmps.push_back(wxBitmap(f));
            }
        }
        std::string creatGfxName = "blud/pacman.gfx";
        auto creatPath = ResolveRomAssetPath(creatGfxName, editRoot);
        if (std::filesystem::exists(creatPath)) {
            auto frames = GfxDecoder::DecodeInRAM(creatPath.string());
            for (const auto& f : frames) creatureGfxBmps.push_back(wxBitmap(f));
        }
    }
}

// Draws only the visible clipped slice of the background bitmap (or a solid white fallback).
void PacmanModule::DrawBackground(wxGraphicsContext* gc, int roomWidth, int roomHeight, bool useWhiteBackground) {
    if (backBmp.IsOk()) {
        double cx, cy, cw, ch;
        gc->GetClipBox(&cx, &cy, &cw, &ch);

        int sx = std::max(0, (int)cx);
        int sy = std::max(0, (int)cy);
        int sw = (int)cw + 2;
        int sh = (int)ch + 2;

        if (sx + sw > backBmp.GetWidth()) sw = backBmp.GetWidth() - sx;
        if (sy + sh > backBmp.GetHeight()) sh = backBmp.GetHeight() - sy;

        if (sw > 0 && sh > 0 && sx < backBmp.GetWidth() && sy < backBmp.GetHeight()) {
            wxBitmap subBmp = backBmp.GetSubBitmap(wxRect(sx, sy, sw, sh));
            gc->DrawBitmap(subBmp, sx, sy, sw, sh);
        }
    }
    else if (useWhiteBackground) {
        double cx, cy, cw, ch;
        gc->GetClipBox(&cx, &cy, &cw, &ch);
        gc->SetBrush(wxBrush(wxColour(255, 255, 255)));
        gc->SetPen(*wxTRANSPARENT_PEN);
        gc->DrawRectangle(cx, cy, cw, ch);
    }
}

// Renders viewport-culled ground/ontop tiles, spawn/monster-wall logic markers, teleport links,
// player/creature sprites, and the grid overlay.
void PacmanModule::Draw(wxGraphicsContext* gc) {
    auto it = config.levels.find(selectedLevel);
    if (it == config.levels.end()) return;
    const PacmanLevel& lvl = it->second;
    int tileSize = (config.wallXSz > 0) ? config.wallXSz : 40;

    double cx, cy, cw, ch;
    gc->GetClipBox(&cx, &cy, &cw, &ch);
    int startCol = std::max(0, (int)(cx / tileSize));
    int endCol = std::min(100, (int)((cx + cw) / tileSize) + 1);
    int startRow = std::max(0, (int)(cy / tileSize));
    int endRow = std::min(80, (int)((cy + ch) / tileSize) + 1);

    wxPen gridPen(wxColour(255, 255, 255, 30), 1, wxPENSTYLE_SHORT_DASH);

    auto drawLayer = [&](const std::map<int, std::string>& layerData, const std::vector<wxBitmap>& gfxBmps, bool isOntop) {
        auto getTileValAt = [&](int ty, int tx) -> int {
            auto rowIt = layerData.find(ty);
            if (rowIt != layerData.end() && tx >= 0 && tx < (int)rowIt->second.length()) {
                char c = rowIt->second[tx];
                if (c >= '0' && c <= '9') return c - '0';
                if (c >= 'a' && c <= 'z') return c - 'a' + 10;
                if (c >= 'A' && c <= 'Z') return c - 'A' + 10;
                if (c == '~') return 11;
            }
            return 0;
            };

        for (auto itRow = layerData.lower_bound(startRow); itRow != layerData.end() && itRow->first <= endRow; ++itRow) {
            int y = itRow->first;
            const std::string& line = itRow->second;

            for (int x = startCol; x <= endCol && x < (int)line.length(); ++x) {
                char c = line[x];
                if (c == '0' || c == ' ') continue;

                int tileId = -1;
                if (!isOntop) {
                    int val = getTileValAt(y, x);
                    if (val == 1) {
                        if (showAutoEdges) {
                            int mask = ((getTileValAt(y - 1, x) >= 2) ? 4 : 0) | ((getTileValAt(y, x + 1) >= 2) ? 2 : 0) | ((getTileValAt(y - 1, x + 1) >= 2) ? 1 : 0);
                            static const int engineShadowMap[8] = { 6, 2, 0, 1, 5, 3, 4, 4 };
                            tileId = engineShadowMap[mask];
                        }
                        else {
                            tileId = 6;
                        }
                    }
                    else if (val >= 2) tileId = config.gfxWall0 + (val - 2);
                }
                else {
                    if (c == '4' || c == '@') {
                        tileId = -1;
                    }
                    else {
                        tileId = (c == '~') ? 10 : (c - '1');
                        if (tileId >= 0 && tileId < (int)config.ontopMap.size()) tileId = config.ontopMap[tileId];
                        else tileId = -1;
                    }
                }

                if (tileId >= 0 && tileId < (int)gfxBmps.size() && gfxBmps[tileId].IsOk()) {
                    float px = x * tileSize, py = y * tileSize;
                    float bmpW = gfxBmps[tileId].GetWidth(), bmpH = gfxBmps[tileId].GetHeight();
                    float drawX = px, drawY = py;

                    if (isOntop) {
                        drawX = px + (tileSize - bmpW) / 2.0f; drawY = py + (tileSize - bmpH) / 2.0f;
                        if (tileId == 3) { drawX = px + (tileSize - bmpW); drawY = py + (tileSize - bmpH); }
                        else if (tileId == 4) { drawY = py + 6; }
                        else if (tileId == 5) { drawX = px; drawY = py + (tileSize - bmpH); }
                        else if (tileId == 6) { drawX = px + 10; }
                        else if (tileId == 7) { drawX = px + (tileSize - bmpW) - 14; }
                        else if (tileId == 8) { drawX = px + (tileSize - bmpW); drawY = py; }
                        else if (tileId == 9) { drawY = py + (tileSize - bmpH) - 2; }
                        else if (tileId == 10) { drawX = px; drawY = py; }
                        drawX += ontopOffsetX; drawY += ontopOffsetY;
                    }
                    gc->DrawBitmap(gfxBmps[tileId], drawX, drawY, bmpW, bmpH);
                }

                if (isOntop && c == '4' && showLogic) {
                    gc->SetPen(wxPen(wxColour(255, 50, 50, 200), 2, wxPENSTYLE_SHORT_DASH));
                    gc->SetBrush(wxBrush(wxColour(255, 50, 50, 40)));
                    gc->DrawRectangle(x * tileSize, y * tileSize, tileSize, tileSize);
                    gc->SetFont(wxFont(8, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), wxColour(255, 100, 100));
                    gc->DrawText("SPAWN", x * tileSize + 2, y * tileSize + 2);
                }

                if (isOntop && c == '@' && showLogic) {
                    gc->SetPen(wxPen(wxColour(180, 70, 255, 220), 2, wxPENSTYLE_SHORT_DASH));
                    gc->SetBrush(wxBrush(wxColour(180, 70, 255, 50)));
                    gc->DrawRectangle(x * tileSize, y * tileSize, tileSize, tileSize);
                    gc->SetFont(wxFont(7, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), wxColour(225, 160, 255));
                    gc->DrawText("M-ZED", x * tileSize + 2, y * tileSize + 2);
                }
            }
        }
        };

    if (showGround) drawLayer(lvl.lines, mainGfxBmps, false);
    if (showOntop) drawLayer(lvl.ontop, ontopGfxBmps, true);

    // Teleport markers ('3') and destination links from ontopData2
    if (showLinks) {
        wxColour tpColors[] = {
            wxColour(0, 255, 255), wxColour(255, 128, 0), wxColour(0, 255, 0),
            wxColour(255, 0, 255), wxColour(255, 255, 0), wxColour(128, 128, 255),
            wxColour(255, 100, 100), wxColour(100, 255, 100), wxColour(200, 100, 255)
        };

        int tpIndex = 0;
        std::map<std::pair<int, int>, int> overlappingTargets;

        for (const auto& rowPair : lvl.ontop) {
            int y = rowPair.first;
            const std::string& line = rowPair.second;
            for (size_t x = 0; x < line.length(); ++x) {
                if (line[x] == '3') {
                    float startX = x * tileSize + (tileSize / 2.0f);
                    float startY = y * tileSize + (tileSize / 2.0f);
                    wxColour currentColor = tpColors[tpIndex % 9];

                    gc->SetBrush(wxBrush(wxColour(currentColor.Red(), currentColor.Green(), currentColor.Blue(), 40)));
                    gc->SetPen(wxPen(wxColour(currentColor.Red(), currentColor.Green(), currentColor.Blue(), 200), 2));
                    gc->DrawEllipse(startX - 15, startY - 15, 30, 30);
                    gc->SetFont(wxFont(9, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), *wxWHITE);
                    gc->DrawText(wxString::Format("T%d", tpIndex), startX - 8, startY - 7);

                    if (lvl.ontopData2.count(tpIndex)) {
                        auto dest = lvl.ontopData2.at(tpIndex);
                        float destX = dest.first * tileSize + (tileSize / 2.0f);
                        float destY = dest.second * tileSize + (tileSize / 2.0f);

                        int overlapCount = overlappingTargets[{dest.first, dest.second}]++;

                        gc->SetPen(wxPen(wxColour(currentColor.Red(), currentColor.Green(), currentColor.Blue(), 180), 2, wxPENSTYLE_LONG_DASH));
                        gc->StrokeLine(startX, startY, destX, destY);

                        gc->SetPen(wxPen(currentColor, 2));
                        gc->StrokeLine(destX - 8, destY - 8, destX + 8, destY + 8);
                        gc->StrokeLine(destX - 8, destY + 8, destX + 8, destY - 8);

                        gc->SetFont(wxFont(8, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), currentColor);
                        gc->DrawText(wxString::Format("Cíl T%d", tpIndex), destX + 10, destY - 10 + (overlapCount * 12));
                    }

                    if (selectedInspectorItem == "teleport_" + std::to_string(tpIndex)) {
                        gc->SetPen(wxPen(wxColour(255, 255, 255, 255), 3));
                        gc->SetBrush(*wxTRANSPARENT_BRUSH);
                        gc->DrawEllipse(startX - 20, startY - 20, 40, 40);
                    }
                    tpIndex++;
                }
            }
        }
    }

    // Player spawn
    if (lvl.plrX > 0 || lvl.plrY > 0) {
        static const int dirToFrame[4] = { 0, 5, 10, 15 }; // 0=Right, 1=Down, 2=Left, 3=Up
        int drawPlrFrame = dirToFrame[std::clamp(lvl.plrDir, 0, 3)];
        if (drawPlrFrame >= 0 && drawPlrFrame < (int)creatureGfxBmps.size() && creatureGfxBmps[drawPlrFrame].IsOk()) {
            float pW = creatureGfxBmps[drawPlrFrame].GetWidth(), pH = creatureGfxBmps[drawPlrFrame].GetHeight();
            gc->DrawBitmap(creatureGfxBmps[drawPlrFrame], lvl.plrX - (pW / 2.0f), lvl.plrY - (pH / 2.0f), pW, pH);
        }
        if (selectedInspectorItem == "player") {
            gc->SetPen(wxPen(wxColour(255, 255, 0, 255), 2));
            gc->SetBrush(*wxTRANSPARENT_BRUSH);
            gc->DrawEllipse(lvl.plrX - 20, lvl.plrY - 20, 40, 40);
        }
    }

    // Creatures
    for (size_t i = 0; i < lvl.creatures.size(); ++i) {
        const auto& cr = lvl.creatures[i];

        int crFrameId = cr.type;
        if (cr.type == 15) crFrameId = 58;
        else if (cr.type == 16) crFrameId = 53;
        else if (cr.type == 17) crFrameId = 48;
        else if (cr.type == 18) crFrameId = 40;

        if (crFrameId >= 0 && crFrameId < (int)creatureGfxBmps.size() && creatureGfxBmps[crFrameId].IsOk()) {
            float cW = creatureGfxBmps[crFrameId].GetWidth(), cH = creatureGfxBmps[crFrameId].GetHeight();
            gc->DrawBitmap(creatureGfxBmps[crFrameId], cr.x - (cW / 2.0f), cr.y - (cH / 2.0f), cW, cH);
            if (showLogic) {
                gc->SetFont(wxFont(9, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), *wxWHITE);
                gc->DrawText(wxString::Format("ID:%d", cr.type), cr.x - 12, cr.y - (cH / 2.0f) - 15);
            }
        }
        else {
            gc->SetPen(wxPen(wxColour(255, 100, 0, 200), 2));
            gc->SetBrush(wxBrush(wxColour(255, 100, 0, 80)));
            gc->DrawEllipse(cr.x - 15, cr.y - 15, 30, 30);
            gc->SetFont(wxFont(10, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), *wxWHITE);
            gc->DrawText(wxString::Format("%d", cr.type), cr.x - 8, cr.y - 8);
        }

        if (selectedInspectorItem == "creature_" + std::to_string(i)) {
            gc->SetPen(wxPen(wxColour(255, 255, 0, 255), 2));
            gc->SetBrush(*wxTRANSPARENT_BRUSH);
            gc->DrawEllipse(cr.x - 20, cr.y - 20, 40, 40);
        }
    }

    // Viewport-culled grid overlay
    gc->SetPen(gridPen);
    for (int i = startCol; i <= endCol; ++i) gc->StrokeLine(i * tileSize, startRow * tileSize, i * tileSize, endRow * tileSize);
    for (int i = startRow; i <= endRow; ++i) gc->StrokeLine(startCol * tileSize, i * tileSize, endCol * tileSize, i * tileSize);
}

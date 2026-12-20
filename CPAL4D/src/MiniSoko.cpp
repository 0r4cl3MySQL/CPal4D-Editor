#include "MiniSoko.h"
#include "MinigameUtils.h"
#include "GfxDecoder.h"
#include "LaserBeamSimulator.h"
#include <filesystem>
#include <cmath>

// Decodes Soko level definitions and loads ground, ontop, beam, key, and player/creature GFX sheets.
void SokoModule::LoadMinigame(const std::string& minigameName, const std::filesystem::path& editRoot) {
    config = SokoDecoder::Decode(minigameName, editRoot);
    mainGfxBmps.clear(); ontopGfxBmps.clear(); creatureGfxBmps.clear(); beamGfxBmps.clear(); keyGfxBmps.clear();

    selectedLevel = config.startLevel;
    if (selectedLevel == 0 && config.levels.count(1)) selectedLevel = 1;
    else if (!config.levels.count(selectedLevel) && !config.levels.empty()) selectedLevel = config.levels.begin()->first;

    if (config.isSoko) {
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
        if (!config.beamGfx.empty()) {
            auto path = ResolveRomAssetPath(config.beamGfx, editRoot);
            if (std::filesystem::exists(path)) {
                auto frames = GfxDecoder::DecodeInRAM(path.string());
                for (const auto& f : frames) beamGfxBmps.push_back(wxBitmap(f));
            }
        }
        if (!config.keyGfx.empty()) {
            auto path = ResolveRomAssetPath(config.keyGfx, editRoot);
            if (std::filesystem::exists(path)) {
                auto frames = GfxDecoder::DecodeInRAM(path.string());
                for (const auto& f : frames) keyGfxBmps.push_back(wxBitmap(f));
            }
        }

        auto creatPath = ResolveRomAssetPath("blud/myspulin.gfx", editRoot);
        if (!std::filesystem::exists(creatPath)) creatPath = ResolveRomAssetPath("blud/potvory3.gfx", editRoot);

        if (std::filesystem::exists(creatPath)) {
            auto frames = GfxDecoder::DecodeInRAM(creatPath.string());
            for (const auto& f : frames) creatureGfxBmps.push_back(wxBitmap(f));
        }
    }
}

// Maps player facing direction (0=Right, 1=Down, 2=Left, 3=Up) to sprite frame index.
int SokoModule::GetCreatureGfxId(int type, int dir) {
    if (type == config.plrCrType) {
        if (dir == 0) return 40;
        if (dir == 1) return 44;
        if (dir == 2) return 48;
        return 52;
    }
    return 0;
}

// Renders Soko ground/ontop layers (with dynamic wall shadows and light falloff), simulated laser beams,
// target/AND-gate logic links, player spawn, selection highlights, and grid overlay.
void SokoModule::Draw(wxGraphicsContext* gc) {
    if (mainGfxBmps.empty()) return;

    auto it = config.levels.find(selectedLevel);
    if (it == config.levels.end()) return;
    const SokoLevel& lvl = it->second;
    int tileSize = (config.wallXSz > 0) ? config.wallXSz : 40;

    double cx, cy, cw, ch;
    gc->GetClipBox(&cx, &cy, &cw, &ch);
    int startCol = std::max(0, (int)(cx / tileSize));
    int endCol = std::min(100, (int)((cx + cw) / tileSize) + 1);
    int startRow = std::max(0, (int)(cy / tileSize));
    int endRow = std::min(80, (int)((cy + ch) / tileSize) + 1);

    wxPen gridPen(wxColour(255, 255, 255, 30), 1, wxPENSTYLE_SHORT_DASH);

    // Scan light sources across both ground (wall/lamp tiles) and ontop (target tiles 128..131)
    std::vector<std::pair<int, int>> lightSources;

    for (auto const& [y, lineStr] : lvl.lines) {
        for (int x = 0; x < (int)lineStr.length(); ++x) {
            char c = lineStr[x];
            if (c == '0' || c == ' ') continue;

            int tileId = (c == '~') ? config.gfxWall1 : (c - '2') + config.gfxWall0;
            if (tileId == 28 || (tileId >= 50 && tileId <= 53)) {
                lightSources.push_back({ x, y });
            }
        }
    }

    for (auto const& [y, lineStr] : lvl.ontop) {
        for (int x = 0; x < (int)lineStr.length(); ++x) {
            char c = lineStr[x];
            if (c == '0' || c == ' ') continue;

            int rawId = c - '1';
            if (rawId >= 0 && rawId < (int)config.ontopMap.size()) {
                int tileId = config.ontopMap[rawId];
                if (tileId >= 128 && tileId <= 131) {
                    lightSources.push_back({ x, y });
                }
            }
        }
    }

    auto drawLayer = [&](const std::map<int, std::string>& layerData, const std::vector<wxBitmap>& gfxBmps, bool isOntop) {
        for (auto itRow = layerData.lower_bound(startRow); itRow != layerData.end() && itRow->first <= endRow; ++itRow) {
            int y = itRow->first;
            const std::string& line = itRow->second;

            for (int x = startCol; x <= endCol && x < (int)line.length(); ++x) {
                char c = line[x];
                if (c == '0' || c == ' ') continue;

                float px = x * tileSize, py = y * tileSize;

                if (!isOntop) {
                    int tileId = -1;

                    if (c == '1' || (unsigned char)c < '0') {
                        tileId = config.gfxIn0;
                    }
                    else if (c == '~') {
                        tileId = config.gfxWall1;
                    }
                    else {
                        tileId = (c - '2') + config.gfxWall0;
                    }

                    if (tileId >= 0 && tileId <= 27 && enableAutoShadows) {
                        auto isWallAt = [&](int tx, int ty) -> bool {
                            if (ty < 0 || ty >= 80 || tx < 0 || tx >= 100) return false;
                            auto rIt = lvl.lines.find(ty);
                            if (rIt == lvl.lines.end() || tx >= (int)rIt->second.length()) return false;
                            char ch = rIt->second[tx];
                            if (ch <= '1') return false;
                            int tid = (ch == '~') ? config.gfxWall1 : (ch - '2') + config.gfxWall0;
                            return (tid >= 28 && tid <= 49);
                            };

                        int mask = (isWallAt(x, y - 1) ? 4 : 0) |
                            (isWallAt(x + 1, y) ? 2 : 0) |
                            (isWallAt(x + 1, y - 1) ? 1 : 0);
                        static const int sokoShadowMap[8] = { 6, 2, 0, 1, 5, 3, 4, 4 };
                        int basePattern = sokoShadowMap[mask];

                        float radiusBrightest = 1.5f, radiusBright = 2.5f, radiusDark = 3.5f;
                        int intensityBrightest = 21, intensityBright = 14, intensityDark = 7, intensityDarkest = 0;

                        float minLightDist = 999.0f;
                        for (const auto& src : lightSources) {
                            float dist = std::sqrt((float)((x - src.first) * (x - src.first) + (y - src.second) * (y - src.second)));
                            if (dist < minLightDist) minLightDist = dist;
                        }

                        int lightOffset = intensityDarkest;
                        if (minLightDist == 0.0f) lightOffset = intensityBright;
                        else if (minLightDist <= radiusBrightest) lightOffset = intensityBrightest;
                        else if (minLightDist <= radiusBright) lightOffset = intensityBright;
                        else if (minLightDist <= radiusDark) lightOffset = intensityDark;

                        tileId = basePattern + lightOffset;
                    }

                    if (tileId >= 0 && tileId < (int)gfxBmps.size() && gfxBmps[tileId].IsOk()) {
                        gc->DrawBitmap(gfxBmps[tileId], px, py, tileSize, tileSize);
                    }
                    else {
                        gc->SetPen(*wxRED_PEN); gc->SetBrush(*wxTRANSPARENT_BRUSH);
                        gc->DrawRectangle(px, py, tileSize, tileSize);
                        gc->StrokeLine(px, py, px + tileSize, py + tileSize);
                        gc->SetFont(wxFont(8, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), *wxRED);
                        gc->DrawText(wxString::Format("%d", tileId), px + 5, py + 5);
                    }
                }
                else {
                    int rawId = c - '1';
                    int tileId = -1;
                    int fx = -1;

                    if (rawId >= 0 && rawId < (int)config.ontopMap.size()) {
                        tileId = config.ontopMap[rawId];
                        if (rawId < (int)config.ontopFx.size()) fx = config.ontopFx[rawId];
                    }

                    if (tileId >= 0 && tileId < (int)ontopGfxBmps.size() && ontopGfxBmps[tileId].IsOk()) {
                        float drawX = px;
                        float drawY = py;
                        float bmpW = ontopGfxBmps[tileId].GetWidth();
                        float bmpH = ontopGfxBmps[tileId].GetHeight();

                        bool forceTileSize = (tileId >= 0 && tileId <= 25) || (tileId == 132);

                        if (forceTileSize) {
                            bmpW = (float)tileSize;
                            bmpH = (float)tileSize;
                        }
                        else if (tileId >= 128 && tileId <= 131) {
                            // Targets 128..131 render at native 1:1 size centered in the tile
                            drawX = px + (tileSize - bmpW) / 2.0f;
                            drawY = py + (tileSize - bmpH) / 2.0f;
                        }

                        // Explicit dimensions and pixel offsets for crates, emitters, optics, and doors
                        if (tileId == 127) { drawX += crateOffX; drawY += crateOffY; bmpW = 55.0f; bmpH = 55.0f; }
                        else if (tileId == 35) { drawX += emit35OffX; drawY += emit35OffY; bmpW = 56.0f; bmpH = 50.0f; }
                        else if (tileId == 36) { drawX += emit36OffX; drawY += emit36OffY; bmpW = 55.0f; bmpH = 50.0f; }
                        else if (tileId == 37) { drawX += emit37OffX; drawY += emit37OffY; bmpW = 50.0f; bmpH = 55.0f; }
                        else if (tileId == 38) { drawX += emit38OffX; drawY += emit38OffY; bmpW = 50.0f; bmpH = 56.0f; }
                        else if (tileId == 28) { drawX += lens28OffX; drawY += lens28OffY; }
                        else if (tileId == 31) { drawX += lens31OffX; drawY += lens31OffY; }
                        else if (tileId >= 26 && tileId <= 34) { drawX += lensOffX; drawY += lensOffY; }
                        else if (tileId == 39) { drawX += mirror39OffX; drawY += mirror39OffY; }
                        else if (tileId >= 40 && tileId <= 42) { drawX += mirrorOffX; drawY += mirrorOffY; }
                        else if (tileId >= 43 && tileId <= 48) { drawX += colorAOffX; drawY += colorAOffY; }
                        else if (tileId >= 55 && tileId <= 60) { drawX += colorBOffX; drawY += colorBOffY; }
                        else if (tileId >= 67 && tileId <= 72) { drawX += colorCOffX; drawY += colorCOffY; }
                        else if (tileId >= 43 && tileId <= 78) { drawX += colorOtherOffX; drawY += colorOtherOffY; }
                        else if (tileId >= 79 && tileId <= 102) { drawX += hdoorOffX; drawY += hdoorOffY; }
                        else if (tileId >= 103 && tileId <= 126) { drawX += vdoorOffX; drawY += vdoorOffY; }
                        else if (tileId == 133) { drawX += extra133OffX; drawY += extra133OffY; bmpW = 56.0f; bmpH = 50.0f; }
                        else if (tileId == 134) { drawX += extra134OffX; drawY += extra134OffY; bmpW = 55.0f; bmpH = 50.0f; }
                        else if (tileId == 135) { drawX += extra135OffX; drawY += extra135OffY; bmpW = 50.0f; bmpH = 55.0f; }
                        else if (tileId == 136) { drawX += extra136OffX; drawY += extra136OffY; bmpW = 50.0f; bmpH = 56.0f; }
                        else if (tileId == 137) { drawX += extra137OffX; drawY += extra137OffY; bmpW = 56.0f; bmpH = 50.0f; }
                        else if (tileId == 138) { drawX += extra138OffX; drawY += extra138OffY; bmpW = 55.0f; bmpH = 50.0f; }
                        else if (tileId == 139) { drawX += extra139OffX; drawY += extra139OffY; bmpW = 50.0f; bmpH = 55.0f; }
                        else if (tileId == 140) { drawX += extra140OffX; drawY += extra140OffY; bmpW = 50.0f; bmpH = 56.0f; }
                        else if (tileId == 141) { drawX += extra141OffX; drawY += extra141OffY; bmpW = 56.0f; bmpH = 50.0f; }
                        else if (tileId == 142) { drawX += extra142OffX; drawY += extra142OffY; bmpW = 55.0f; bmpH = 50.0f; }
                        else if (tileId == 143) { drawX += extra143OffX; drawY += extra143OffY; bmpW = 50.0f; bmpH = 55.0f; }
                        else if (tileId == 144) { drawX += extra144OffX; drawY += extra144OffY; bmpW = 50.0f; bmpH = 56.0f; }

                        gc->DrawBitmap(ontopGfxBmps[tileId], drawX, drawY, bmpW, bmpH);
                    }
                    else if (tileId >= 0 && tileId < (int)mainGfxBmps.size() && mainGfxBmps[tileId].IsOk()) {
                        gc->DrawBitmap(mainGfxBmps[tileId], px, py, tileSize, tileSize);
                    }

                    if (showLogic && fx >= 0) {
                        wxString lbl = "";
                        wxColour col = *wxWHITE;

                        if (tileId == 127) { lbl = "Bedna"; col = wxColour(255, 180, 100); }
                        else if (tileId == 128) { lbl = "Cíl (Bílý)"; col = wxColour(255, 255, 255); }
                        else if (tileId == 129) { lbl = "Cíl (Červený)"; col = wxColour(255, 100, 100); }
                        else if (tileId == 130) { lbl = "Cíl (Modrý)"; col = wxColour(100, 150, 255); }
                        else if (tileId == 131) { lbl = "Cíl (Zelený)"; col = wxColour(100, 255, 100); }
                        else if (tileId == 132) { lbl = "AND Blok"; col = wxColour(255, 100, 255); }
                        else if ((tileId >= 10 && tileId <= 20) || (tileId >= 79 && tileId <= 126)) { lbl = "Dveře"; col = wxColour(255, 255, 100); }
                        else if (tileId > 0) { lbl = wxString::Format("FX %d", fx); col = wxColour(200, 200, 200); }

                        if (!lbl.IsEmpty()) {
                            gc->SetPen(wxPen(col, 2));
                            gc->SetBrush(*wxTRANSPARENT_BRUSH);
                            gc->DrawRectangle(px + 2, py + 2, tileSize - 4, tileSize - 4);

                            gc->SetFont(wxFont(7, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), col);
                            double txtW, txtH, d, el;
                            gc->GetTextExtent(lbl, &txtW, &txtH, &d, &el);

                            gc->SetBrush(wxBrush(wxColour(0, 0, 0, 230)));
                            gc->SetPen(*wxTRANSPARENT_PEN);
                            gc->DrawRectangle(px + 2, py + 2, txtW + 4, txtH + 4);
                            gc->DrawText(lbl, px + 4, py + 4);
                        }
                    }
                }
            }
        }
        };

    if (showGround) drawLayer(lvl.lines, mainGfxBmps, false);
    if (showOntop) {
        drawLayer(lvl.ontop, ontopGfxBmps, true);
        LaserBeamSimulator::DrawBeams(gc, lvl.lines, lvl.ontop, config.ontopMap, beamGfxBmps, tileSize, true, config.gfxWall0, config.gfxWall1);
    }

    // Logic links (Targets 128..131 and AND gates 132 -> doors / secondary nodes)
    float halfT = tileSize / 2.0f;

    if (showLinks && !lvl.ontopData2.empty()) {
        std::map<std::pair<int, int>, int> nodeTypes;
        std::map<std::pair<int, int>, int> nodeFx;

        for (auto const& [ty, lineStr] : lvl.ontop) {
            for (int tx = 0; tx < (int)lineStr.length(); ++tx) {
                char c = lineStr[tx];
                if (c == '0' || c == ' ') continue;
                int rawId = c - '1';
                if (rawId >= 0 && rawId < (int)config.ontopMap.size()) {
                    nodeTypes[{tx, ty}] = config.ontopMap[rawId];
                    if (rawId < (int)config.ontopFx.size()) {
                        nodeFx[{tx, ty}] = config.ontopFx[rawId];
                    }
                }
            }
        }

        int linkIndex = 0;

        for (int ty = 0; ty < 80; ++ty) {
            auto rowIt = lvl.ontop.find(ty);
            if (rowIt == lvl.ontop.end()) continue;
            const std::string& lineStr = rowIt->second;

            for (int tx = 0; tx < (int)lineStr.length(); ++tx) {
                char c = lineStr[tx];
                if (c == '0' || c == ' ') continue;

                int rawId = c - '1';
                if (rawId >= 0 && rawId < (int)config.ontopMap.size()) {
                    int srcTileId = config.ontopMap[rawId];

                    if (srcTileId >= 128 && srcTileId <= 132) {
                        if (lvl.ontopData2.count(linkIndex)) {
                            auto destPos = lvl.ontopData2.at(linkIndex);
                            int destX = destPos.first;
                            int destY = destPos.second;

                            if (destX >= 0 && destY >= 0) {
                                int destTileId = -1;
                                int destFx = -1;
                                if (nodeTypes.count({ destX, destY })) {
                                    destTileId = nodeTypes[{destX, destY}];
                                    destFx = nodeFx[{destX, destY}];
                                }

                                wxColour linkCol = wxColour(255, 255, 255, 200);
                                if (srcTileId == 129) linkCol = wxColour(255, 100, 100, 200);
                                else if (srcTileId == 130) linkCol = wxColour(100, 150, 255, 200);
                                else if (srcTileId == 131) linkCol = wxColour(100, 255, 100, 200);
                                else if (srcTileId == 132) linkCol = wxColour(255, 100, 255, 200);

                                wxPenStyle lineStyle = wxPENSTYLE_SHORT_DASH;

                                if (srcTileId >= 128 && srcTileId <= 131) {
                                    lineStyle = (destTileId == 132) ? wxPENSTYLE_DOT_DASH : wxPENSTYLE_SHORT_DASH;
                                }
                                else if (srcTileId == 132) {
                                    lineStyle = (destFx == 13 || destFx == 12) ? wxPENSTYLE_DOT : wxPENSTYLE_SOLID;
                                }

                                gc->SetPen(wxPen(linkCol, 3, lineStyle));
                                gc->StrokeLine(tx * tileSize + halfT, ty * tileSize + halfT, destX * tileSize + halfT, destY * tileSize + halfT);

                                wxString lbl = wxString::Format("IN: %d", linkIndex);
                                gc->SetFont(wxFont(6, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), *wxWHITE);
                                double w, h, d, el;
                                gc->GetTextExtent(lbl, &w, &h, &d, &el);
                                gc->SetBrush(wxBrush(wxColour(0, 0, 0, 200)));
                                gc->SetPen(*wxTRANSPARENT_PEN);
                                gc->DrawRectangle(destX * tileSize - 1, destY * tileSize - 10 - 1, w + 2, h + 2);
                                gc->DrawText(lbl, destX * tileSize, destY * tileSize - 10);

                                if (selectedInspectorItem == "teleport_" + std::to_string(linkIndex)) {
                                    gc->SetPen(wxPen(wxColour(255, 255, 0, 255), 3));
                                    gc->SetBrush(*wxTRANSPARENT_BRUSH);
                                    gc->DrawRectangle(tx * tileSize - 2, ty * tileSize - 2, tileSize + 4, tileSize + 4);
                                    gc->DrawRectangle(destX * tileSize - 2, destY * tileSize - 2, tileSize + 4, tileSize + 4);
                                }
                            }
                        }
                        linkIndex++;
                    }
                }
            }
        }
    }

    // Rubber-band preview line when authoring a new link
    if (isDrawingLink && linkPreviewStart.x >= 0 && linkPreviewEnd.x >= 0) {
        float sx = linkPreviewStart.x * tileSize + halfT;
        float sy = linkPreviewStart.y * tileSize + halfT;
        float ex = linkPreviewEnd.x * tileSize + halfT;
        float ey = linkPreviewEnd.y * tileSize + halfT;

        gc->SetPen(wxPen(wxColour(0, 255, 255, 230), 3, wxPENSTYLE_SHORT_DASH));
        gc->StrokeLine(sx, sy, ex, ey);
        gc->SetBrush(wxBrush(wxColour(0, 255, 255, 220)));
        gc->SetPen(wxPen(*wxBLACK, 1));
        gc->DrawEllipse(sx - 5, sy - 5, 10, 10);
        gc->DrawEllipse(ex - 5, ey - 5, 10, 10);
    }

    // Player spawn
    if (lvl.plrX > 0 || lvl.plrY > 0) {
        int plrGfxId = GetCreatureGfxId(config.plrCrType, lvl.plrDir);
        if (plrGfxId >= 0 && plrGfxId < (int)creatureGfxBmps.size() && creatureGfxBmps[plrGfxId].IsOk()) {
            float pW = creatureGfxBmps[plrGfxId].GetWidth(), pH = creatureGfxBmps[plrGfxId].GetHeight();
            gc->DrawBitmap(creatureGfxBmps[plrGfxId], lvl.plrX - (pW / 2.0f), lvl.plrY - (pH / 2.0f), pW, pH);
        }
        else {
            gc->SetBrush(wxBrush(wxColour(0, 255, 0, 150)));
            gc->DrawEllipse(lvl.plrX - 20, lvl.plrY - 20, 40, 40);
        }
    }

    // Inspector selection highlight
    if (selectedInspectorItem == "player") {
        gc->SetPen(wxPen(wxColour(0, 255, 255, 255), 3, wxPENSTYLE_SHORT_DASH));
        gc->SetBrush(*wxTRANSPARENT_BRUSH);
        gc->DrawEllipse(lvl.plrX - 22, lvl.plrY - 22, 44, 44);
        gc->SetPen(wxPen(*wxYELLOW, 2, wxPENSTYLE_SOLID));
        gc->DrawRectangle(lvl.plrX - 24, lvl.plrY - 24, 48, 48);
    }
    else if (selectedInspectorItem.find("tile_") == 0) {
        int tx = -1, ty = -1;
        if (sscanf(selectedInspectorItem.c_str(), "tile_%d_%d", &tx, &ty) == 2) {
            gc->SetPen(wxPen(*wxYELLOW, 3, wxPENSTYLE_SOLID));
            gc->SetBrush(wxBrush(wxColour(255, 255, 0, 45)));
            gc->DrawRectangle(tx * tileSize - 2, ty * tileSize - 2, tileSize + 4, tileSize + 4);
        }
    }

    gc->SetPen(gridPen);
    for (int i = startCol; i <= endCol; ++i) gc->StrokeLine(i * tileSize, startRow * tileSize, i * tileSize, endRow * tileSize);
    for (int i = startRow; i <= endRow; ++i) gc->StrokeLine(startCol * tileSize, i * tileSize, endCol * tileSize, i * tileSize);
}

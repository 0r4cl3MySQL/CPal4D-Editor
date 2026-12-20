#include "MiniLaser.h"
#include "MinigameUtils.h"
#include "GfxDecoder.h"
#include "LaserBeamSimulator.h"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cmath>

// Decodes Laser level definitions and loads background, ground, ontop, beam, and creature GFX sheets.
void LaserModule::LoadMinigame(const std::string& minigameName, const std::filesystem::path& editRoot) {
    config = LaserDecoder::Decode(minigameName, editRoot);
    mainGfxBmps.clear(); ontopGfxBmps.clear(); creatureGfxBmps.clear(); beamGfxBmps.clear();
    backBmps.clear(); backBmp = wxNullBitmap;

    selectedLevel = config.startLevel;
    if (selectedLevel == 0 && config.levels.count(1)) selectedLevel = 1;
    else if (!config.levels.count(selectedLevel) && !config.levels.empty()) selectedLevel = config.levels.begin()->first;

    if (config.isLaser) {
        if (!config.backGfx.empty()) {
            auto path = ResolveRomAssetPath(config.backGfx, editRoot);
            if (std::filesystem::exists(path)) {
                auto frames = GfxDecoder::DecodeInRAM(path.string());
                for (const auto& f : frames) if (f.IsOk()) backBmps.push_back(wxBitmap(f));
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
        if (!config.beamGfx.empty()) {
            auto path = ResolveRomAssetPath(config.beamGfx, editRoot);
            if (std::filesystem::exists(path)) {
                auto frames = GfxDecoder::DecodeInRAM(path.string());
                for (const auto& f : frames) beamGfxBmps.push_back(wxBitmap(f));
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
int LaserModule::GetPlayerGfxId(int dir) const {
    if (dir == 0) return 40;
    if (dir == 1) return 44;
    if (dir == 2) return 48;
    return 52;
}

void LaserModule::DrawBackground(wxGraphicsContext* gc, int roomWidth, int roomHeight, bool useWhiteBackground) {
    if (!showTiledBackground) {
        if (useWhiteBackground) {
            double cx, cy, cw, ch;
            gc->GetClipBox(&cx, &cy, &cw, &ch);
            gc->SetBrush(wxBrush(wxColour(255, 255, 255)));
            gc->SetPen(*wxTRANSPARENT_PEN);
            gc->DrawRectangle(cx, cy, cw, ch);
        }
        return;
    }

    int tileSize = (config.wallXSz > 0) ? config.wallXSz : 40;
    int gridW = 100 * tileSize;
    int gridH = 80 * tileSize;

    double cx, cy, cw, ch;
    gc->GetClipBox(&cx, &cy, &cw, &ch);

    int startX = std::max(0, (int)cx);
    int startY = std::max(0, (int)cy);
    int endX = std::min(gridW, (int)(cx + cw));
    int endY = std::min(gridH, (int)(cy + ch));

    if (backBmps.size() >= 2) {
        int bw1 = backBmps[1].GetWidth(), bh1 = backBmps[1].GetHeight();
        if (bw1 > 0 && bh1 > 0) {
            int snapX = (startX / bw1) * bw1;
            int snapY = (startY / bh1) * bh1;
            for (int y = snapY; y <= endY; y += bh1) {
                for (int x = snapX; x <= endX; x += bw1) {
                    gc->DrawBitmap(backBmps[1], x, y, bw1, bh1);
                }
            }
        }
        int bw0 = backBmps[0].GetWidth(), bh0 = backBmps[0].GetHeight();
        if (bw0 > 0 && bh0 > 0) {
            int snapX = (startX / bw0) * bw0;
            int snapY = (startY / bh0) * bh0;
            for (int y = snapY; y <= endY; y += bh0) {
                for (int x = snapX; x <= endX; x += bw0) {
                    gc->DrawBitmap(backBmps[0], x, y, bw0, bh0);
                }
            }
        }
    }
    else if (backBmps.size() == 1) {
        int bw = backBmps[0].GetWidth(), bh = backBmps[0].GetHeight();
        if (bw > 0 && bh > 0) {
            int snapX = (startX / bw) * bw;
            int snapY = (startY / bh) * bh;
            for (int y = snapY; y <= endY; y += bh) {
                for (int x = snapX; x <= endX; x += bw) {
                    gc->DrawBitmap(backBmps[0], x, y, bw, bh);
                }
            }
        }
    }
}

// Renders ground/ontop layers (with auto-shadow/light falloff), simulated laser beams,
// logic links (Target->Door, Button->Mirror), entities, and grid overlay.
void LaserModule::Draw(wxGraphicsContext* gc) {
    auto it = config.levels.find(selectedLevel);
    if (it == config.levels.end()) return;
    const LaserLevel& lvl = it->second;
    int tileSize = (config.wallXSz > 0) ? config.wallXSz : 40;

    double cx, cy, cw, ch;
    gc->GetClipBox(&cx, &cy, &cw, &ch);
    int startCol = std::max(0, (int)(cx / tileSize));
    int endCol = std::min(100, (int)((cx + cw) / tileSize) + 1);
    int startRow = std::max(0, (int)(cy / tileSize));
    int endRow = std::min(80, (int)((cy + ch) / tileSize) + 1);

    wxFont doorFont(10, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD);
    wxPen selectPen(wxColour(255, 255, 0, 255), 3);
    wxPen selectPenThin(wxColour(255, 255, 0, 255), 2);
    wxBrush transBrush(*wxTRANSPARENT_BRUSH);
    wxBrush greenBrush(wxColour(0, 255, 0, 150));
    wxPen orangePen(wxColour(255, 100, 0, 200), 2);
    wxBrush orangeBrush(wxColour(255, 100, 0, 80));
    wxPen gridPen(wxColour(255, 255, 255, 30), 1, wxPENSTYLE_SHORT_DASH);

    auto getTileValAt = [&](int ty, int tx) -> int {
        if (ty >= 0 && ty < 80) {
            auto rowIt = lvl.lines.find(ty);
            if (rowIt != lvl.lines.end() && tx >= 0 && tx < (int)rowIt->second.length()) {
                char c = rowIt->second[tx];
                if (c == '0' || c == ' ') return 0;
                if (c == '~') return 11;
                if (c >= '=' && c <= '@') return 1;
                if (c >= 'A' && c <= 'Z') return c - 'A' + 10;
                if (c >= 'a' && c <= 'z') return c - 'a' + 10;
                return c - '0';
            }
        }
        return 0;
        };

    auto drawLayer = [&](const std::map<int, std::string>& layerData, const std::vector<wxBitmap>& gfxBmps, bool isOntop) {
        for (auto itRow = layerData.lower_bound(startRow); itRow != layerData.end() && itRow->first <= endRow; ++itRow) {
            int y = itRow->first;
            const std::string& line = itRow->second;

            for (int x = startCol; x <= endCol && x < (int)line.length(); ++x) {
                char c = line[x];
                if (c == '0' || c == ' ') continue;

                // '~' (or ';') in the ontop layer maps to index 10 (Ontop #11, Frame 26)
                int rawId = (isOntop && (c == '~' || c == ';')) ? 10 : (c - '1');
                int tileId = -1;

                if (!isOntop) {
                    int val = (c == '~' || c == ';') ? 11 : (c - '0');
                    bool needsFloor = (val >= 9 && val <= 16);
                    int floorTileId = -1;

                    if (val == 1 || needsFloor) {
                        if (!enableAutoShadows) {
                            floorTileId = config.gfxIn0;
                        }
                        else {
                            int mask = ((getTileValAt(y - 1, x) >= 2) ? 4 : 0) | ((getTileValAt(y, x + 1) >= 2) ? 2 : 0) | ((getTileValAt(y - 1, x + 1) >= 2) ? 1 : 0);
                            static const int engineShadowMap[8] = { 6, 2, 0, 1, 5, 3, 4, 4 };
                            int baseShadow = engineShadowMap[mask];

                            float radiusBrightest = 1.5f;
                            float radiusBright = 2.5f;
                            float radiusDark = 3.5f;
                            int intensityBrightest = 21, intensityBright = 14, intensityDark = 7, intensityDarkest = 0;

                            float minLightDist = 999.0f;
                            for (int dy = -4; dy <= 4; ++dy) {
                                for (int dx = -4; dx <= 4; ++dx) {
                                    if (getTileValAt(y + dy, x + dx) == 2) {
                                        float dist = std::sqrt((float)(dx * dx + dy * dy));
                                        if (dist < minLightDist) minLightDist = dist;
                                    }
                                }
                            }

                            int lightOffset = intensityDarkest;
                            if (minLightDist == 0.0f) lightOffset = intensityBright;
                            else if (minLightDist <= radiusBrightest) lightOffset = intensityBrightest;
                            else if (minLightDist <= radiusBright) lightOffset = intensityBright;
                            else if (minLightDist <= radiusDark) lightOffset = intensityDark;

                            floorTileId = baseShadow + lightOffset;

                            if (floorTileId == 6) {
                                int rndArray[] = { 6, 49, 50, 51 };
                                if (y > 0 && x < 99) {
                                    int safeY = (y == 0) ? 1 : y;
                                    int intDiv = (x * rndMultiplier) / safeY;
                                    double floatDiv = (double)(x * rndMultiplier) / (double)safeY;

                                    bool inWindow1 = (floatDiv >= 11.0f && floatDiv <= 11.5f);
                                    bool inWindow2 = (floatDiv >= 15.5f && floatDiv <= 16.0f);

                                    if (inWindow1 || inWindow2) {
                                        floorTileId = rndArray[0];
                                    }
                                    else {
                                        int index = std::abs(intDiv) % 4;
                                        floorTileId = rndArray[index];
                                    }
                                }
                            }
                        }
                    }

                    if (val == 1) tileId = floorTileId;
                    else if (val >= 2) {
                        if (needsFloor && floorTileId >= 0 && floorTileId < (int)gfxBmps.size()) {
                            gc->DrawBitmap(gfxBmps[floorTileId], x * tileSize, y * tileSize, tileSize, tileSize);
                        }
                        tileId = config.gfxWall0 + (val - 2);
                    }
                }
                else {
                    if (rawId >= 0 && rawId < (int)config.ontopMap.size()) {
                        tileId = config.ontopMap[rawId];
                    }
                }

                if (tileId >= 0 && tileId < (int)gfxBmps.size() && gfxBmps[tileId].IsOk()) {
                    float px = x * tileSize, py = y * tileSize;
                    float bmpW = gfxBmps[tileId].GetWidth(), bmpH = gfxBmps[tileId].GetHeight();
                    float drawX = px, drawY = py;

                    if (isOntop) {
                        if (tileId == 26) { drawX += lens26OffX; drawY += lens26OffY; }
                        else if (tileId == 28) { drawX += lens28OffX; drawY += lens28OffY; }
                        else if (tileId == 31) { drawX += lens31OffX; drawY += lens31OffY; }
                        else if (tileId >= 26 && tileId <= 34) { drawX += lensOffX; drawY += lensOffY; }
                        else if (tileId == 35 || tileId == 36) { drawX += emitAOffX; drawY += emitAOffY; }
                        else if (tileId == 37 || tileId == 38) { drawX += emitBOffX; drawY += emitBOffY; }
                        else if (tileId == 39) { drawX += mirror39OffX; drawY += mirror39OffY; }
                        else if (tileId >= 40 && tileId <= 42) { drawX += mirrorOffX; drawY += mirrorOffY; }
                        else if (tileId >= 43 && tileId <= 48) { drawX += colorAOffX; drawY += colorAOffY; }
                        else if (tileId >= 55 && tileId <= 60) { drawX += colorBOffX; drawY += colorBOffY; }
                        else if (tileId >= 67 && tileId <= 72) { drawX += colorCOffX; drawY += colorCOffY; }
                        else if (tileId >= 43 && tileId <= 78) { drawX += colorOtherOffX; drawY += colorOtherOffY; }
                        else if (tileId >= 79 && tileId <= 102) { drawX += hdoorOffX; drawY += hdoorOffY; }
                        else if (tileId >= 103 && tileId <= 126) { drawX += vdoorOffX; drawY += vdoorOffY; }
                    }

                    gc->DrawBitmap(gfxBmps[tileId], drawX, drawY, bmpW, bmpH);

                    if (isOntop && rawId >= 0 && rawId < (int)(sizeof(LaserLogic::ONTOPFX) / sizeof(int))) {
                        int fx = LaserLogic::ONTOPFX[rawId];
                        int param = LaserLogic::ONTOPPARAM[rawId];
                        int walk = LaserLogic::ONTOPWALK[rawId];

                        bool isDoor = (fx == 17);
                        wxColour c0 = wxColour(255, 255, 255);
                        wxColour c1 = isDoor ? wxColour(50, 150, 255) : wxColour(255, 50, 50);
                        wxColour c2 = isDoor ? wxColour(255, 50, 50) : wxColour(50, 150, 255);
                        wxColour c3 = wxColour(50, 255, 50);

                        wxString n0 = "Bílá";
                        wxString n1 = isDoor ? "Modrá" : "Červená";
                        wxString n2 = isDoor ? "Červená" : "Modrá";
                        wxString n3 = "Zelená";

                        wxColour chColors[4] = { c0, c1, c2, c3 };
                        wxString chNames[4] = { n0, n1, n2, n3 };

                        auto drawLabel = [&](const wxString& text, const wxColour& textCol, float ox, float oy) {
                            gc->SetFont(wxFont(6, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), textCol);
                            double w, h, d, el;
                            gc->GetTextExtent(text, &w, &h, &d, &el);
                            gc->SetBrush(wxBrush(wxColour(0, 0, 0, 180)));
                            gc->SetPen(*wxTRANSPARENT_PEN);
                            gc->DrawRectangle(px + ox - 1, py + oy - 1, w + 2, h + 2);
                            gc->DrawText(text, px + ox, py + oy);
                            };

                        if (walk > 0 && (showLogicLaser || showLogicMirror)) {
                            gc->SetPen(wxPen(wxColour(255, 255, 0, 150), 1, wxPENSTYLE_DOT));
                            gc->SetBrush(*wxTRANSPARENT_BRUSH);
                            gc->DrawRectangle(px + 1, py + 1, tileSize - 2, tileSize - 2);

                            gc->SetBrush(wxBrush(wxColour(200, 200, 0, 255)));
                            gc->DrawRectangle(px + tileSize - 9, py + 1, 8, 8);
                            gc->SetFont(wxFont(5, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), *wxBLACK);
                            gc->DrawText(walk == 2 ? "M" : "I", px + tileSize - 7, py + 2);
                        }

                        if (showLogicLaser && (fx == 11 || fx == 13 || fx == 15 || fx == 16 || fx == 17)) {
                            wxColour logicCol = (param >= 0 && param < 4) ? chColors[param] : *wxWHITE;
                            wxString chName = (param >= 0 && param < 4) ? chNames[param] : wxString("?");

                            if (fx == 13) { logicCol = *wxWHITE; chName = ""; }

                            gc->SetPen(wxPen(logicCol, 3));
                            gc->SetBrush(*wxTRANSPARENT_BRUSH);
                            gc->DrawRectangle(px + 2, py + 2, tileSize - 4, tileSize - 4);

                            wxString lbl = "";
                            if (fx == 11) lbl = "Cíl";
                            else if (fx == 13) lbl = "Emit";
                            else if (fx == 15 || fx == 16) lbl = "Barva";
                            else if (fx == 17) lbl = "Dveře";

                            drawLabel(lbl, logicCol, 4, 4);
                            if (!chName.IsEmpty()) {
                                drawLabel(chName, *wxWHITE, 4, 14);
                            }
                        }
                        else if (showLogicMirror && fx == 14) {
                            gc->SetPen(wxPen(wxColour(255, 255, 0, 200), 2));
                            gc->SetBrush(*wxTRANSPARENT_BRUSH);
                            gc->DrawEllipse(px + 4, py + 4, tileSize - 8, tileSize - 8);

                            wxString dir = "Neznámý";
                            if (param == 12) dir = "Zpr>Dolů";
                            else if (param == 6) dir = "Zlev>Dolů";
                            else if (param == 9) dir = "Zpr>Nah";
                            else if (param == 3) dir = "Zlev>Nah";

                            drawLabel("Zrcadlo", *wxYELLOW, 4, 12);
                            drawLabel(dir, *wxWHITE, 4, 22);
                        }
                        else if (showLogicLaser && fx == 12) {
                            gc->SetPen(wxPen(wxColour(200, 200, 200, 200), 2));
                            gc->SetBrush(*wxTRANSPARENT_BRUSH);
                            gc->DrawEllipse(px + 4, py + 4, tileSize - 8, tileSize - 8);

                            wxString type = "Neznámá";
                            if (param == 12) type = "Zesp>Zpr";
                            else if (param == 14) type = "T Zes>L/P";
                            else if (param == 13) type = "T Zes>Na/P";
                            else if (param == 11) type = "T Sho>L/P";
                            else if (param == 15) type = "Kříž";
                            else if (param == 9) type = "Sho>Zpr";
                            else if (param == 3) type = "Sho>Zlev";
                            else if (param == 6) type = "Zlev>Dol";
                            else if (param == 7) type = "T Zes>Na/L";

                            drawLabel("Čočka", wxColour(200, 200, 200), 4, 12);
                            drawLabel(type, *wxWHITE, 4, 22);
                        }
                        else if (showLogicLaser && fx == 10) {
                            gc->SetPen(wxPen(wxColour(255, 128, 0, 200), 2));
                            gc->SetBrush(*wxTRANSPARENT_BRUSH);
                            gc->DrawRectangle(px + 6, py + 6, tileSize - 12, tileSize - 12);

                            wxString bState = (param == 0) ? "ON" : "OFF";
                            drawLabel("Tlačítko", wxColour(255, 150, 50), 4, 12);
                            drawLabel(bState, *wxWHITE, 4, 22);
                        }
                    }
                }
            }
        }
        };

    if (showGround) drawLayer(lvl.lines, mainGfxBmps, false);
    if (showOntop) {
        drawLayer(lvl.ontop, ontopGfxBmps, true);
        LaserBeamSimulator::DrawBeams(gc, lvl.lines, lvl.ontop, config.ontopMap, beamGfxBmps, tileSize, false, config.gfxWall0, 0);
    }

    // Logic links (Target -> Door and Button -> Mirror)
    float halfT = tileSize / 2.0f;

    if (showLogicFast && !lvl.ontopData2.empty()) {
        int linkIndex = 0;

        for (int ty = 0; ty < 80; ++ty) {
            auto rowIt = lvl.ontop.find(ty);
            if (rowIt == lvl.ontop.end()) continue;
            const std::string& lineStr = rowIt->second;

            for (int tx = 0; tx < (int)lineStr.length(); ++tx) {
                char c = lineStr[tx];
                if (c <= '0') continue;

                int rawId = c - '1';
                int srcFx = -1;
                int srcParam = 0;
                if (rawId >= 0 && rawId < (int)config.ontopFx.size()) {
                    srcFx = config.ontopFx[rawId];
                }
                else if (rawId >= 0 && rawId < (int)(sizeof(LaserLogic::ONTOPFX) / sizeof(int))) {
                    srcFx = LaserLogic::ONTOPFX[rawId];
                }
                if (rawId >= 0 && rawId < (int)(sizeof(LaserLogic::ONTOPPARAM) / sizeof(int))) {
                    srcParam = LaserLogic::ONTOPPARAM[rawId];
                }

                // Triggers: FX 10 (Button -> Mirror) and FX 11 (Laser Target -> Door)
                if (srcFx == 10 || srcFx == 11) {
                    if (lvl.ontopData2.count(linkIndex)) {
                        auto destPos = lvl.ontopData2.at(linkIndex);
                        int destX = destPos.first;
                        int destY = destPos.second;

                        if (destX >= 0 && destY >= 0) {
                            wxColour linkCol = wxColour(255, 255, 255, 220);
                            wxPenStyle lineStyle = wxPENSTYLE_SHORT_DASH;

                            if (srcFx == 10) {
                                linkCol = wxColour(255, 180, 40, 230);
                                lineStyle = wxPENSTYLE_DOT_DASH;
                            }
                            else {
                                if (srcParam == 1) linkCol = wxColour(255, 80, 80, 230);
                                else if (srcParam == 2) linkCol = wxColour(80, 165, 255, 230);
                                else if (srcParam == 3) linkCol = wxColour(80, 255, 100, 230);
                                else linkCol = wxColour(255, 255, 255, 230);
                                lineStyle = wxPENSTYLE_SHORT_DASH;
                            }

                            gc->SetPen(wxPen(linkCol, 3, lineStyle));
                            gc->StrokeLine(tx * tileSize + halfT, ty * tileSize + halfT, destX * tileSize + halfT, destY * tileSize + halfT);

                            gc->SetBrush(wxBrush(wxColour(linkCol.Red(), linkCol.Green(), linkCol.Blue(), 40)));
                            gc->SetPen(wxPen(linkCol, 2, wxPENSTYLE_SHORT_DASH));
                            gc->DrawRectangle(destX * tileSize, destY * tileSize, tileSize, tileSize);

                            wxString lbl = wxString::Format("IN: %d", linkIndex);
                            gc->SetFont(wxFont(6, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), *wxWHITE);
                            double w, h, d, el;
                            gc->GetTextExtent(lbl, &w, &h, &d, &el);
                            gc->SetBrush(wxBrush(wxColour(0, 0, 0, 200)));
                            gc->SetPen(*wxTRANSPARENT_PEN);
                            gc->DrawRectangle(destX * tileSize + 3, destY * tileSize + tileSize - 11, w + 2, h + 2);
                            gc->DrawText(lbl, destX * tileSize + 4, destY * tileSize + tileSize - 10);

                            if (selectedInspectorItem == "teleport_" + std::to_string(linkIndex)) {
                                gc->SetPen(selectPen);
                                gc->SetBrush(transBrush);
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

    // Rubber-band preview line when interactively authoring a new link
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
        int plrGfxId = GetPlayerGfxId(lvl.plrDir);
        if (plrGfxId >= 0 && plrGfxId < (int)creatureGfxBmps.size() && creatureGfxBmps[plrGfxId].IsOk()) {
            float pW = creatureGfxBmps[plrGfxId].GetWidth(), pH = creatureGfxBmps[plrGfxId].GetHeight();
            gc->DrawBitmap(creatureGfxBmps[plrGfxId], lvl.plrX - (pW / 2.0f), lvl.plrY - (pH / 2.0f), pW, pH);
        }
        else {
            gc->SetBrush(greenBrush);
            gc->DrawEllipse(lvl.plrX - 20, lvl.plrY - 20, 40, 40);
        }
        if (selectedInspectorItem == "player") {
            gc->SetPen(wxPen(wxColour(0, 255, 255, 255), 3, wxPENSTYLE_SHORT_DASH));
            gc->SetBrush(transBrush);
            gc->DrawEllipse(lvl.plrX - 22, lvl.plrY - 22, 44, 44);
            gc->SetPen(wxPen(*wxYELLOW, 2, wxPENSTYLE_SOLID));
            gc->DrawRectangle(lvl.plrX - 24, lvl.plrY - 24, 48, 48);
        }
    }

    // Selected tile highlight
    if (selectedInspectorItem.find("tile_") == 0) {
        int tx = -1, ty = -1;
        if (sscanf(selectedInspectorItem.c_str(), "tile_%d_%d", &tx, &ty) == 2) {
            gc->SetPen(wxPen(*wxYELLOW, 3, wxPENSTYLE_SOLID));
            gc->SetBrush(wxBrush(wxColour(255, 255, 0, 45)));
            gc->DrawRectangle(tx * tileSize - 2, ty * tileSize - 2, tileSize + 4, tileSize + 4);
        }
    }

    // Creatures
    for (size_t i = 0; i < lvl.creatures.size(); ++i) {
        const auto& cr = lvl.creatures[i];
        if (cr.type >= 0 && cr.type < (int)creatureGfxBmps.size() && creatureGfxBmps[cr.type].IsOk()) {
            float cW = creatureGfxBmps[cr.type].GetWidth(), cH = creatureGfxBmps[cr.type].GetHeight();
            gc->DrawBitmap(creatureGfxBmps[cr.type], cr.x - (cW / 2.0f), cr.y - (cH / 2.0f), cW, cH);
        }
        else {
            gc->SetPen(orangePen); gc->SetBrush(orangeBrush);
            gc->DrawEllipse(cr.x - 15, cr.y - 15, 30, 30);
            gc->SetFont(doorFont, *wxWHITE);
            gc->DrawText(wxString::Format("%d", cr.type), cr.x - 8, cr.y - 8);
        }
        if (selectedInspectorItem == "creature_" + std::to_string(i)) {
            gc->SetPen(selectPenThin); gc->SetBrush(transBrush);
            gc->DrawEllipse(cr.x - 20, cr.y - 20, 40, 40);
        }
    }

    // Grid overlay
    gc->SetPen(gridPen);
    for (int i = startCol; i <= endCol; ++i) gc->StrokeLine(i * tileSize, startRow * tileSize, i * tileSize, endRow * tileSize);
    for (int i = startRow; i <= endRow; ++i) gc->StrokeLine(startCol * tileSize, i * tileSize, endCol * tileSize, i * tileSize);
}

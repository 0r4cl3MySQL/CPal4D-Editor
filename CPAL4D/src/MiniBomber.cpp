#include "MiniBomber.h"
#include "MinigameUtils.h"
#include "GfxDecoder.h"
#include <filesystem>

// Decodes Bomber level definitions and loads main, ontop, key, and creature GFX sheets.
void BomberModule::LoadMinigame(const std::string& minigameName, const std::filesystem::path& editRoot) {
    config = BomberDecoder::Decode(minigameName, editRoot);
    mainGfxBmps.clear(); ontopGfxBmps.clear(); creatureGfxBmps.clear(); keyGfxBmps.clear();

    selectedLevel = config.startLevel;
    if (selectedLevel == 0 && config.levels.count(1)) selectedLevel = 1;
    else if (!config.levels.count(selectedLevel) && !config.levels.empty()) selectedLevel = config.levels.begin()->first;

    if (config.isBomber) {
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
        if (!config.keyGfx.empty()) {
            auto keyPath = ResolveRomAssetPath(config.keyGfx, editRoot);
            if (std::filesystem::exists(keyPath)) {
                auto frames = GfxDecoder::DecodeInRAM(keyPath.string());
                for (const auto& f : frames) keyGfxBmps.push_back(wxBitmap(f));
            }
        }

        auto creatPath = ResolveRomAssetPath("blud/potvory3.gfx", editRoot);
        if (std::filesystem::exists(creatPath)) {
            auto frames = GfxDecoder::DecodeInRAM(creatPath.string());
            for (const auto& f : frames) creatureGfxBmps.push_back(wxBitmap(f));
        }
    }
}

// Maps creature type IDs (and player facing direction 0..3) to frame indices in potvory3.gfx.
int BomberModule::GetCreatureGfxId(int type, int plrDir) {
    switch (type) {
    case 5: // BomberGirl player
        if (plrDir == 0) return 16; // Right
        if (plrDir == 1) return 8;  // Down
        if (plrDir == 2) return 0;  // Left
        if (plrDir == 3) return 24; // Up
        return 8;
    case 6: return 46;  // Robot
    case 7: return 52;  // Flyer
    case 8: return 58;  // Spring
    case 9: return 64;  // Golem 1
    case 10: return 70; // Golem 2
    case 11: return 76; // Sphere
    default: return 0;
    }
}

// Renders the active Bomber level (culled to the viewport), entities, keys, logic overlays, and grid.
void BomberModule::Draw(wxGraphicsContext* gc, float camX, float camY, float zoom, int clientW, int clientH) {
    if (mainGfxBmps.empty()) return;

    auto it = config.levels.find(selectedLevel);
    if (it == config.levels.end()) return;
    const BomberLevel& lvl = it->second;
    int tileSize = (config.wallXSz > 0) ? config.wallXSz : 40;

    int cols = lvl.lines.empty() ? 100 : (int)lvl.lines.begin()->second.length();
    int rows = lvl.lines.empty() ? 80 : lvl.lines.rbegin()->first + 1;

    gc->SetPen(wxPen(wxColour(150, 150, 150, 150), 2, wxPENSTYLE_SOLID));
    gc->SetBrush(*wxTRANSPARENT_BRUSH);
    gc->DrawRectangle(0, 0, cols * tileSize, rows * tileSize);

    int startCol = std::max(0, (int)std::floor(-camX / tileSize) - 1);
    int endCol = std::min(cols, (int)std::ceil((clientW / zoom - camX) / tileSize) + 1);
    int startRow = std::max(0, (int)std::floor(-camY / tileSize) - 1);
    int endRow = std::min(rows, (int)std::ceil((clientH / zoom - camY) / tileSize) + 1);

    wxFont logicFont(7, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD);

    auto drawLayer = [&](const std::map<int, std::string>& layerData, const std::vector<wxBitmap>& gfxBmps, bool isOntop) {
        for (auto itRow = layerData.lower_bound(startRow); itRow != layerData.end() && itRow->first <= endRow; ++itRow) {
            int y = itRow->first;
            const std::string& line = itRow->second;

            for (int x = startCol; x <= endCol && x < line.length(); ++x) {
                char c = line[x];
                if (c == '0' || c == ' ') continue;

                float px = x * tileSize, py = y * tileSize;

                if (!isOntop) {
                    if (c == '~') {
                        if (10 >= 0 && 10 < gfxBmps.size() && gfxBmps[10].IsOk()) {
                            gc->DrawBitmap(gfxBmps[10], px, py, tileSize, tileSize);
                        }
                    }
                    else {
                        int tileId = c - '1';
                        if (tileId >= 0 && tileId < gfxBmps.size() && gfxBmps[tileId].IsOk()) {
                            if (tileId == 52) { // 3x2 level exit gate
                                float exitPx = px - tileSize + exitOffX;
                                float exitPy = py - tileSize + exitOffY;
                                gc->DrawBitmap(gfxBmps[tileId], exitPx, exitPy, tileSize * 3, tileSize * 2);

                                if (showLogic) {
                                    wxColour col = wxColour(255, 255, 0);
                                    gc->SetPen(wxPen(col, 2));
                                    gc->SetBrush(*wxTRANSPARENT_BRUSH);
                                    gc->DrawRectangle(exitPx, exitPy, tileSize * 3, tileSize * 2);

                                    if (zoom >= 1.2f) {
                                        gc->SetFont(logicFont, col);
                                        double tw, th;
                                        gc->GetTextExtent("Východ (Exit)", &tw, &th);
                                        gc->SetPen(*wxTRANSPARENT_PEN);
                                        gc->SetBrush(wxBrush(wxColour(0, 0, 0, 180)));
                                        gc->DrawRectangle(exitPx + 2, exitPy + 2, tw + 4, th + 4);
                                        gc->DrawText("Východ (Exit)", exitPx + 4, exitPy + 4);
                                    }
                                }
                            }
                            else {
                                gc->DrawBitmap(gfxBmps[tileId], px, py, tileSize, tileSize);
                            }
                        }
                        else {
                            gc->SetPen(*wxRED_PEN); gc->SetBrush(*wxTRANSPARENT_BRUSH);
                            gc->DrawRectangle(px, py, tileSize, tileSize);
                            gc->StrokeLine(px, py, px + tileSize, py + tileSize);
                        }
                    }
                }
                else {
                    if (c >= '1' && c <= '9') {
                        int rawId = c - '1';
                        int tileId = -1, fx = -1;

                        if (rawId >= 0 && rawId < config.ontopMap.size()) {
                            tileId = config.ontopMap[rawId];
                            if (rawId < config.ontopFx.size()) fx = config.ontopFx[rawId];
                        }

                        if (tileId >= 0 && tileId < ontopGfxBmps.size() && ontopGfxBmps[tileId].IsOk()) {
                            gc->DrawBitmap(ontopGfxBmps[tileId], px, py, tileSize, tileSize);
                        }

                        if (showLogic && tileId >= 0) {
                            wxColour col = *wxWHITE;
                            wxString lbl = "";

                            if (tileId == 0) { lbl = "Strom"; col = wxColour(100, 255, 100); }
                            else if (tileId == 1) { lbl = "Spálený strom"; col = wxColour(200, 100, 50); }
                            else if (tileId == 12) { lbl = "Zničený Electron"; col = wxColour(255, 100, 255); }
                            else if (tileId == 13) { lbl = "Electron"; col = wxColour(100, 200, 255); }
                            else if (tileId == 19) { lbl = "Bomba"; col = wxColour(255, 100, 100); }
                            else if (tileId == 25) { lbl = "Plamen+"; col = wxColour(255, 150, 50); }
                            else if (tileId == 26) { lbl = "Bomba+"; col = wxColour(255, 50, 50); }
                            else if (tileId == 27) { lbl = "Život+"; col = wxColour(200, 200, 200); }
                            else if (tileId == 28) { lbl = "Rychlost+"; col = wxColour(50, 255, 255); }

                            if (!lbl.IsEmpty()) {
                                gc->SetPen(wxPen(col, 2));
                                gc->SetBrush(*wxTRANSPARENT_BRUSH);
                                gc->DrawRectangle(px + 2, py + 2, tileSize - 4, tileSize - 4);
                                if (zoom >= 1.2f) {
                                    gc->SetFont(logicFont, col);
                                    double tw, th;
                                    gc->GetTextExtent(lbl, &tw, &th);
                                    gc->SetPen(*wxTRANSPARENT_PEN);
                                    gc->SetBrush(wxBrush(wxColour(0, 0, 0, 180)));
                                    gc->DrawRectangle(px + 4, py + 4, tw + 2, th + 2);
                                    gc->DrawText(lbl, px + 5, py + 5);
                                }
                            }
                        }
                    }
                    else {
                        int tileId = c - '1';
                        if (tileId >= 0 && tileId < mainGfxBmps.size() && mainGfxBmps[tileId].IsOk()) {
                            gc->DrawBitmap(mainGfxBmps[tileId], px, py, tileSize, tileSize);
                        }
                    }
                }
            }
        }
        };

    if (showGround) drawLayer(lvl.lines, mainGfxBmps, false);
    if (showOntop) drawLayer(lvl.ontop, ontopGfxBmps, true);

    // Proportionally downscales oversized creature sprites (e.g. Golem) to fit within a tile
    auto getScaledCreatureSize = [&](int gfxId) -> std::pair<float, float> {
        if (gfxId >= 0 && gfxId < (int)creatureGfxBmps.size() && creatureGfxBmps[gfxId].IsOk()) {
            float w = (float)creatureGfxBmps[gfxId].GetWidth();
            float h = (float)creatureGfxBmps[gfxId].GetHeight();
            float maxDim = tileSize * 1.05f;
            if (w > maxDim || h > maxDim) {
                float scale = std::min(maxDim / w, maxDim / h);
                w *= scale;
                h *= scale;
            }
            return { w, h };
        }
        return { (float)tileSize, (float)tileSize };
        };

    // Player spawn
    if (lvl.plrX > 0 || lvl.plrY > 0) {
        int plrGfxId = GetCreatureGfxId(config.plrCrType, lvl.plrDir);
        if (plrGfxId >= 0 && plrGfxId < (int)creatureGfxBmps.size() && creatureGfxBmps[plrGfxId].IsOk()) {
            auto [pW, pH] = getScaledCreatureSize(plrGfxId);
            gc->DrawBitmap(creatureGfxBmps[plrGfxId], lvl.plrX - (pW / 2.0f), lvl.plrY - (pH / 2.0f), pW, pH);
        }
        else {
            gc->SetBrush(wxBrush(wxColour(0, 255, 0, 150))); gc->DrawEllipse(lvl.plrX - 20, lvl.plrY - 20, 40, 40);
        }
    }

    // Creatures
    for (size_t i = 0; i < lvl.creatures.size(); ++i) {
        const auto& cr = lvl.creatures[i];
        int crGfxId = GetCreatureGfxId(cr.type, 1);

        if (crGfxId > 0 && crGfxId < (int)creatureGfxBmps.size() && creatureGfxBmps[crGfxId].IsOk()) {
            auto [cW, cH] = getScaledCreatureSize(crGfxId);
            gc->DrawBitmap(creatureGfxBmps[crGfxId], cr.x - (cW / 2.0f), cr.y - (cH / 2.0f), cW, cH);
        }
        else {
            gc->SetPen(wxPen(wxColour(255, 100, 0, 200), 2)); gc->SetBrush(wxBrush(wxColour(255, 100, 0, 80)));
            gc->DrawEllipse(cr.x - 15, cr.y - 15, 30, 30);
            gc->SetFont(wxFont(10, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), *wxWHITE);
            gc->DrawText(wxString::Format("%d", cr.type), cr.x - 8, cr.y - 8);
        }
    }

    // Keys and locks
    for (size_t i = 0; i < lvl.keys.size(); ++i) {
        const auto& k = lvl.keys[i];
        if (k.type >= 0 && k.type < (int)keyGfxBmps.size() && keyGfxBmps[k.type].IsOk()) {
            float kW = keyGfxBmps[k.type].GetWidth(), kH = keyGfxBmps[k.type].GetHeight();
            gc->DrawBitmap(keyGfxBmps[k.type], k.x + (tileSize - kW) / 2.0f, k.y + (tileSize - kH) / 2.0f, kW, kH);
        }
        else {
            gc->SetPen(wxPen(wxColour(255, 255, 0, 200), 2)); gc->SetBrush(wxBrush(wxColour(255, 255, 0, 80)));
            gc->DrawRectangle(k.x + 5, k.y + 5, tileSize - 10, tileSize - 10);
            gc->SetFont(wxFont(10, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), *wxWHITE);
            gc->DrawText(wxString::Format("K%d", k.type), k.x + 10, k.y + 10);
        }
    }

    // Key-to-lock link lines
    if (showLogic) {
        if (showLinks) {
            for (const auto& k1 : lvl.keys) {
                if (k1.type >= 0 && k1.type <= 2) {
                    int targetHoleType = k1.type + 3;
                    wxColour linkCol = (k1.type == 0) ? wxColour(255, 50, 50, 200) : (k1.type == 1) ? wxColour(200, 50, 255, 200) : wxColour(255, 255, 50, 200);
                    gc->SetPen(wxPen(linkCol, 3, wxPENSTYLE_SOLID));
                    for (const auto& k2 : lvl.keys) {
                        if (k2.type == targetHoleType) {
                            float halfT = tileSize / 2.0f;
                            gc->StrokeLine(k1.x + halfT, k1.y + halfT, k2.x + halfT, k2.y + halfT);
                        }
                    }
                }
            }
        }
    }

    // Inspector selection highlight
    gc->SetPen(wxPen(*wxYELLOW, 3, wxPENSTYLE_SOLID));
    gc->SetBrush(*wxTRANSPARENT_BRUSH);
    if (selectedInspectorItem == "player") {
        int plrGfxId = GetCreatureGfxId(config.plrCrType, lvl.plrDir);
        auto [pW, pH] = getScaledCreatureSize(plrGfxId);
        gc->DrawRectangle(lvl.plrX - (pW / 2.0f), lvl.plrY - (pH / 2.0f), pW, pH);
    }
    else if (selectedInspectorItem.find("creature_") == 0) {
        int sIdx = std::stoi(selectedInspectorItem.substr(9));
        if (sIdx >= 0 && sIdx < (int)lvl.creatures.size()) {
            int crGfxId = GetCreatureGfxId(lvl.creatures[sIdx].type, 1);
            auto [cW, cH] = getScaledCreatureSize(crGfxId);
            gc->DrawRectangle(lvl.creatures[sIdx].x - (cW / 2.0f), lvl.creatures[sIdx].y - (cH / 2.0f), cW, cH);
        }
    }
    else if (selectedInspectorItem.find("key_") == 0) {
        int sIdx = std::stoi(selectedInspectorItem.substr(4));
        if (sIdx >= 0 && sIdx < (int)lvl.keys.size()) {
            float kW = 40, kH = 40;
            int type = lvl.keys[sIdx].type;
            if (type >= 0 && type < (int)keyGfxBmps.size() && keyGfxBmps[type].IsOk()) {
                kW = keyGfxBmps[type].GetWidth(); kH = keyGfxBmps[type].GetHeight();
            }
            gc->DrawRectangle(lvl.keys[sIdx].x + (tileSize - kW) / 2.0f, lvl.keys[sIdx].y + (tileSize - kH) / 2.0f, kW, kH);
        }
    }
    else if (selectedInspectorItem.find("tile_") == 0) {
        int tx = 0, ty = 0;
        if (sscanf(selectedInspectorItem.c_str(), "tile_%d_%d", &tx, &ty) == 2) {
            gc->DrawRectangle(tx * tileSize, ty * tileSize, tileSize, tileSize);
        }
    }

    // Viewport-culled grid overlay
    if (zoom >= 0.25f) {
        gc->SetPen(wxPen(wxColour(255, 255, 255, 30), 1, wxPENSTYLE_SOLID));
        wxGraphicsPath gridPath = gc->CreatePath();
        for (int i = startCol; i <= endCol; ++i) {
            gridPath.MoveToPoint(i * tileSize, startRow * tileSize);
            gridPath.AddLineToPoint(i * tileSize, endRow * tileSize);
        }
        for (int i = startRow; i <= endRow; ++i) {
            gridPath.MoveToPoint(startCol * tileSize, i * tileSize);
            gridPath.AddLineToPoint(endCol * tileSize, i * tileSize);
        }
        gc->StrokePath(gridPath);
    }
}
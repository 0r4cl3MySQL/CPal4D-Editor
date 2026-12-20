#include "MiniWorm.h"
#include "GfxDecoder.h"

// Resolves a Worm asset path, preferring Edited/ overrides over Exported-cdromek.res/.
std::filesystem::path WormModule::ResolveRomAssetPath(const std::string& internalPath, const std::filesystem::path& editRoot) {
    std::string normalized = internalPath;
    for (char& c : normalized) { if (c == '\\') c = '/'; }
    if (!normalized.empty() && normalized[0] == '/') normalized = normalized.substr(1);

    std::filesystem::path pEdited = editRoot / "Edited" / "Exported-cdromek.res" / normalized;
    if (std::filesystem::exists(pEdited)) return pEdited;

    std::filesystem::path p1 = editRoot / "Exported-cdromek.res" / normalized;
    if (std::filesystem::exists(p1)) return p1;
    return editRoot / normalized;
}

// Decodes Worm level definitions and loads ground, ontop (applying black color-key to frames 4/5), and hero GFX.
void WormModule::LoadMinigame(const std::string& minigameName, const std::filesystem::path& editRoot) {
    config = WormDecoder::Decode(minigameName, editRoot);
    mainGfxBmps.clear();
    ontopGfxBmps.clear();
    heroGfxBmps.clear();

    selectedLevel = config.startLevel;
    if (selectedLevel == 0 && config.levels.count(1)) selectedLevel = 1;
    else if (!config.levels.count(selectedLevel) && !config.levels.empty()) selectedLevel = config.levels.begin()->first;

    if (config.isWorm) {
        auto mainPath = ResolveRomAssetPath(config.extraParams.count("maingfx") ? config.extraParams.at("maingfx") : "blud/worm.gfx", editRoot);
        if (std::filesystem::exists(mainPath)) {
            auto frames = GfxDecoder::DecodeInRAM(mainPath.string());
            for (const auto& f : frames) mainGfxBmps.push_back(wxBitmap(f));
        }

        auto ontopPath = ResolveRomAssetPath(config.extraParams.count("ontopgfx") ? config.extraParams.at("ontopgfx") : "blud/worm_ontop.gfx", editRoot);
        if (std::filesystem::exists(ontopPath)) {
            auto frames = GfxDecoder::DecodeInRAM(ontopPath.string());
            for (size_t i = 0; i < frames.size(); ++i) {
                wxImage img = frames[i];
                if (img.IsOk()) {
                    // Frames 4 and 5 lack an alpha channel in the original GFX; mask pure black as transparent
                    if (i == 4 || i == 5) {
                        img.SetMaskColour(0, 0, 0);
                    }
                    ontopGfxBmps.push_back(wxBitmap(img));
                }
                else {
                    ontopGfxBmps.push_back(wxNullBitmap);
                }
            }
        }

        auto heroPath = ResolveRomAssetPath(config.extraParams.count("herogfx") ? config.extraParams.at("herogfx") : "blud/worm_hero.gfx", editRoot);
        if (std::filesystem::exists(heroPath)) {
            auto frames = GfxDecoder::DecodeInRAM(heroPath.string());
            for (const auto& f : frames) heroGfxBmps.push_back(wxBitmap(f));
        }
    }
}

// Renders the Worm level with flower-based radial light mapping, auto-shadowed ground tiles,
// ontop collectibles, player spawn, grid, and inspector selection highlight.
void WormModule::Draw(wxGraphicsContext* gc) {
    if (mainGfxBmps.empty()) return;
    auto it = config.levels.find(selectedLevel);
    if (it == config.levels.end()) return;
    const WormLevel& lvl = it->second;

    int tileX = (config.wallXSz > 0) ? config.wallXSz : 32;
    int tileY = (config.wallYSz > 0) ? config.wallYSz : 32;

    double cx, cy, cw, ch;
    gc->GetClipBox(&cx, &cy, &cw, &ch);
    int startCol = std::max(0, (int)(cx / tileX));
    int endCol = std::min(25, (int)((cx + cw) / tileX) + 1);
    int startRow = std::max(0, (int)(cy / tileY));
    int endRow = std::min(19, (int)((cy + ch) / tileY) + 1);

    wxPen gridPen(wxColour(255, 255, 255, 30), 1, wxPENSTYLE_SHORT_DASH);

    // 0. Precompute light map (0=Darkest .. 3=Brightest) around light-emitting ontop tiles
    std::map<std::pair<int, int>, int> lightMap;

    if (showOntop && enableAutoShadows) {
        int lightSourceOntopId = config.extraParams.count("gfxontoplight0")
            ? std::atoi(config.extraParams.at("gfxontoplight0").c_str())
            : 4;

        for (const auto& [ly, rowStr] : lvl.ontop) {
            for (int lx = 0; lx < (int)rowStr.length(); ++lx) {
                char c = rowStr[lx];
                if (c == '0' || c == ' ') continue;

                int ontopId = -1;
                if (c >= '1' && c <= '9') {
                    int index = c - '1';
                    if (index >= 0 && index < (int)config.gfxOntop0.size()) {
                        ontopId = config.gfxOntop0[index];
                    }
                }

                if (ontopId == lightSourceOntopId && lightSourceOntopId >= 0) {
                    for (int dy = -4; dy <= 4; ++dy) {
                        for (int dx = -4; dx <= 4; ++dx) {
                            int absX = std::abs(dx);
                            int absY = std::abs(dy);
                            int maxDist = std::max(absX, absY);
                            int sumDist = absX + absY;
                            int L = 0;

                            if (maxDist <= 1) {
                                L = 3;
                            }
                            else if (maxDist == 2) {
                                L = (sumDist == 4) ? 1 : 2;
                            }
                            else if (maxDist == 3) {
                                L = (sumDist >= 5) ? 0 : 1;
                            }

                            if (L > 0) {
                                lightMap[{lx + dx, ly + dy}] = std::max(lightMap[{lx + dx, ly + dy}], L);
                            }
                        }
                    }
                }
            }
        }
    }

    // 1. Ground and walls with wall-shadow bitmask + light map offset
    auto isWall = [&](int checkX, int checkY) {
        auto rowIt = lvl.lines.find(checkY);
        if (rowIt == lvl.lines.end()) return false;
        if (checkX < 0 || checkX >= (int)rowIt->second.length()) return false;
        char wc = rowIt->second[checkX];
        return (wc >= '2' && wc <= '9');
        };

    if (showGround) {
        for (int y = startRow; y <= endRow; ++y) {
            auto rowIt = lvl.lines.find(y);
            if (rowIt == lvl.lines.end()) continue;
            const std::string& row = rowIt->second;

            for (int x = startCol; x <= endCol && x < (int)row.length(); ++x) {
                char c = row[x];
                if (c == ' ' || c == '0') continue;

                int tileId = -1;

                if (c == '1') {
                    int shadowId = 6;

                    if (enableAutoShadows) {
                        bool t = isWall(x, y - 1);
                        bool r = isWall(x + 1, y);
                        bool tr = isWall(x + 1, y - 1);

                        int bitmask = (t ? 4 : 0) | (r ? 2 : 0) | (tr ? 1 : 0);
                        static const int shadowLookup[8] = { 6, 2, 0, 1, 5, 3, 4, 4 };
                        shadowId = shadowLookup[bitmask];
                    }

                    int L = enableAutoShadows ? lightMap[{x, y}] : 0;
                    if (L > 3) L = 3;

                    tileId = (config.gfxIn0 - 6) + shadowId + (L * 7);
                }
                else if (c >= '2' && c <= '9') {
                    tileId = config.gfxWall0 + (c - '2');
                }

                float px = x * tileX, py = y * tileY;

                if (tileId >= 0 && tileId < (int)mainGfxBmps.size() && mainGfxBmps[tileId].IsOk()) {
                    gc->DrawBitmap(mainGfxBmps[tileId], px, py, tileX, tileY);
                }
                else {
                    gc->SetPen(*wxRED_PEN); gc->SetBrush(*wxTRANSPARENT_BRUSH);
                    gc->DrawRectangle(px, py, tileX, tileY);
                    gc->SetFont(wxFont(8, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), *wxRED);
                    gc->DrawText(wxString::Format("%c", c), px + 5, py + 5);
                }
            }
        }
    }

    // 2. Ontop collectibles (apples, cherries, timers, flowers)
    if (showOntop) {
        for (int y = startRow; y <= endRow; ++y) {
            auto rowIt = lvl.ontop.find(y);
            if (rowIt == lvl.ontop.end()) continue;
            const std::string& row = rowIt->second;

            for (int x = startCol; x <= endCol && x < (int)row.length(); ++x) {
                char c = row[x];
                if (c == '0' || c == ' ') continue;

                int ontopId = -1;
                if (c >= '1' && c <= '9') {
                    int index = c - '1';
                    if (index >= 0 && index < (int)config.gfxOntop0.size()) {
                        ontopId = config.gfxOntop0[index];
                    }
                }

                float px = x * tileX, py = y * tileY;

                if (ontopId >= 0 && ontopId < (int)ontopGfxBmps.size() && ontopGfxBmps[ontopId].IsOk()) {
                    float bmpW = ontopGfxBmps[ontopId].GetWidth();
                    float bmpH = ontopGfxBmps[ontopId].GetHeight();
                    float drawX = px + (tileX - bmpW) / 2.0f;
                    float drawY = py + (tileY - bmpH) / 2.0f;
                    gc->DrawBitmap(ontopGfxBmps[ontopId], drawX, drawY, bmpW, bmpH);
                }
            }
        }
    }

    // 3. Player spawn (fixed head frame 7)
    if (lvl.plrX > 0 || lvl.plrY > 0) {
        int heroId = 7;

        if (heroId >= 0 && heroId < (int)heroGfxBmps.size() && heroGfxBmps[heroId].IsOk()) {
            float hW = heroGfxBmps[heroId].GetWidth();
            float hH = heroGfxBmps[heroId].GetHeight();
            gc->DrawBitmap(heroGfxBmps[heroId], lvl.plrX - (hW / 2.0f), lvl.plrY - (hH / 2.0f), hW, hH);
        }
        else {
            gc->SetBrush(wxBrush(wxColour(0, 255, 0, 150)));
            gc->DrawEllipse(lvl.plrX - 15, lvl.plrY - 15, 30, 30);
        }
    }

    if (showBg) {
        gc->SetPen(gridPen);
        for (int i = startCol; i <= endCol; ++i) gc->StrokeLine(i * tileX, startRow * tileY, i * tileX, endRow * tileY);
        for (int i = startRow; i <= endRow; ++i) gc->StrokeLine(startCol * tileX, i * tileY, endCol * tileX, i * tileY);
    }

    // 4. Inspector selection highlight
    if (selectedInspectorItem == "player") {
        gc->SetPen(wxPen(*wxYELLOW, 3, wxPENSTYLE_SOLID));
        gc->SetBrush(*wxTRANSPARENT_BRUSH);
        gc->DrawRectangle(lvl.plrX - 18, lvl.plrY - 18, 36, 36);
    }
    else if (selectedInspectorItem.rfind("tile_", 0) == 0) {
        int selX = -1, selY = -1;
        if (std::sscanf(selectedInspectorItem.c_str(), "tile_%d_%d", &selX, &selY) == 2) {
            if (selX >= 0 && selY >= 0) {
                gc->SetPen(wxPen(*wxYELLOW, 3, wxPENSTYLE_SOLID));
                gc->SetBrush(*wxTRANSPARENT_BRUSH);
                gc->DrawRectangle(selX * tileX, selY * tileY, tileX, tileY);
            }
        }
    }
}

#include "MiniAtomix.h"
#include "GfxDecoder.h"

std::filesystem::path AtomixModule::ResolveRomAssetPath(const std::string& internalPath, const std::filesystem::path& editRoot) {
    std::string normalized = internalPath;
    for (char& c : normalized) { if (c == '\\') c = '/'; }
    if (!normalized.empty() && normalized[0] == '/') normalized = normalized.substr(1);
    std::filesystem::path p1 = editRoot / "Exported-cdromek.res" / normalized;
    if (std::filesystem::exists(p1)) return p1;
    return editRoot / normalized;
}

// Decodes Atomix level data and loads the shared atomix/atomix.gfx sprite sheet.
void AtomixModule::LoadMinigame(const std::string& minigameName, const std::filesystem::path& editRoot) {
    config = AtomixDecoder::Decode(minigameName, editRoot);
    gfxBmps.clear();

    selectedLevel = config.startLevel;
    if (selectedLevel <= 0 && !config.levels.empty()) selectedLevel = config.levels.begin()->first;

    if (config.isAtomix) {
        auto mainPath = ResolveRomAssetPath("atomix/atomix.gfx", editRoot);
        if (std::filesystem::exists(mainPath)) {
            auto frames = GfxDecoder::DecodeInRAM(mainPath.string());
            for (const auto& f : frames) gfxBmps.push_back(wxBitmap(f));
        }
    }
}

// Renders the Atomix board (walls, auto-shadowed floor, solution bond lines, active atoms, and grid).
void AtomixModule::Draw(wxGraphicsContext* gc) {
    if (gfxBmps.empty()) return;
    auto it = config.levels.find(selectedLevel);
    if (it == config.levels.end()) return;
    const AtomixLevel& lvl = it->second;

    int tileX = config.tileXSz > 0 ? config.tileXSz : 25;
    int tileY = config.tileYSz > 0 ? config.tileYSz : 25;

    // Per-atom pixel alignment offsets to compensate for asymmetric sprite padding (IDs 9..31)
    auto getAtomOffset = [](int id) -> wxRealPoint {
        if (id == 27 || id == 28 || id == 29) {
            return wxRealPoint(0.0, 2.0);
        }
        else if (id == 9 || id == 10 || id == 23 || id == 24) {
            return wxRealPoint(0.0, 1.0);
        }
        if (id == 17 || id == 18) {
            return wxRealPoint(0.0, 2.5);
        }
        else if (id == 17 || id == 18 || id == 21) {
            return wxRealPoint(-1.0, 0.0);
        }
        else if (id == 19 || id == 20) {
            return wxRealPoint(-2.0, 0.0);
        }
        else if (id == 25) {
            return wxRealPoint(-4.0, 4.0);
        }
        else if (id == 16) {
            return wxRealPoint(0.0, 0.5);
        }

        return wxRealPoint(0.0, 0.0);
        };

    auto getTextOffset = [this](int id) -> wxRealPoint {
        auto it = config.textOffsets.find(id);
        if (it != config.textOffsets.end()) {
            return it->second;
        }
        return wxRealPoint(0.0, 0.0);
        };

    // Checks whether an atom sprite (IDs 9..31) has a bond connector pointing in direction (dx, dy)
    auto hasFoot = [](int id, int dx, int dy) -> bool {
        std::vector<wxRealPoint> feet;
        auto add = [&](float x, float y) { feet.push_back(wxRealPoint(x, y)); };

        switch (id) {
        case 9:  add(-1, -1); add(-1, 1); add(1, 0); break;
        case 10: add(1, -1); add(1, 1); add(-1, 0); break;
        case 11: add(1, -1); add(1, 1); add(-1, 0); break;
        case 12: add(0, 1); add(-1, 0); add(1, 0); break;
        case 13: add(0, -1); add(-1, 0); add(1, 0); break;
        case 14: add(-1, 0); add(1, 0); add(0, -1); break;
        case 15: add(1, 0); add(-1, 0); add(0, -1); break;
        case 16: add(-1, 0); add(1, 0); add(0, -1); add(0, 1); break;
        case 17: add(-1, 0); break;
        case 18: add(1, 0); break;
        case 19: add(0, 1); break;
        case 20: add(0, -1); break;
        case 21: add(-1, -1); break;
        case 22: add(1, -1); break;
        case 23: add(1, 1); break;
        case 24: add(-1, 1); break;
        case 25: add(-1, 1); break;
        case 26: add(0, -1); add(-1, 1); add(1, 1); add(0, 1); break;
        case 27: add(1, 0); break;
        case 28: add(-1, 0); break;
        case 29: add(-1, 0); add(1, 0); break;
        case 30: add(1, 0); add(-1, -1); break;
        case 31: add(1, 0); add(0, -1); break;
        }
        for (auto& f : feet) { if (f.x == dx && f.y == dy) return true; }
        return false;
        };

    double cx, cy, cw, ch;
    gc->GetClipBox(&cx, &cy, &cw, &ch);
    int startCol = std::max(0, (int)(cx / tileX));
    int endCol = std::min(100, (int)((cx + cw) / tileX) + 1);
    int startRow = std::max(0, (int)(cy / tileY));
    int endRow = std::min(80, (int)((cy + ch) / tileY) + 1);

    auto isWall = [&](int checkX, int checkY) {
        auto rowIt = lvl.lines.find(checkY);
        if (rowIt == lvl.lines.end()) return false;
        if (checkX < 0 || checkX >= rowIt->second.size()) return false;
        return rowIt->second[checkX] == 2;
        };

    // 1. Base map (walls, auto-shadowed floor tiles, and embedded atoms)
    if (showGround) {
        for (int y = startRow; y <= endRow; ++y) {
            auto rowIt = lvl.lines.find(y);
            if (rowIt == lvl.lines.end()) continue;
            const auto& row = rowIt->second;

            for (int x = startCol; x <= endCol && x < row.size(); ++x) {
                int c = row[x];
                if (c == 0) continue;

                float px = x * tileX, py = y * tileY;
                int tileId = -1;

                if (c == 2) {
                    tileId = 1;
                    if (tileId >= 0 && tileId < gfxBmps.size() && gfxBmps[tileId].IsOk()) {
                        gc->DrawBitmap(gfxBmps[tileId], px, py, tileX, tileY);
                    }
                }
                else if (c == 1 || (c >= 9 && c <= 31)) {
                    if (showAutoShadows) {
                        bool t = isWall(x, y - 1); bool r = isWall(x + 1, y); bool tr = isWall(x + 1, y - 1);
                        int bitmask = (t ? 4 : 0) | (r ? 2 : 0) | (tr ? 1 : 0);
                        static const int shadowLookup[8] = { 2, 6, 8, 7, 5, 4, 3, 3 };
                        tileId = shadowLookup[bitmask];
                    }
                    else {
                        tileId = 2;
                    }

                    if (tileId >= 0 && tileId < gfxBmps.size() && gfxBmps[tileId].IsOk()) {
                        gc->DrawBitmap(gfxBmps[tileId], px, py, tileX, tileY);
                    }

                    if (c >= 9 && c <= 31 && c < gfxBmps.size() && gfxBmps[c].IsOk()) {
                        wxRealPoint offset = getAtomOffset(c);
                        float bmpW = gfxBmps[c].GetWidth(), bmpH = gfxBmps[c].GetHeight();
                        gc->DrawBitmap(gfxBmps[c], px + (tileX - bmpW) / 2.0f + offset.x, py + (tileY - bmpH) / 2.0f + offset.y, bmpW, bmpH);
                    }
                }
            }
        }
    }

    // 2. Logical solution bonds connecting pairs of atoms that form the target molecule
    if (showMolecules && showSolutionBonds) {
        const int MAX_ROWS = 4;
        const int MAX_COLS = 9;
        std::vector<std::vector<int>> solGrid(MAX_ROWS, std::vector<int>(MAX_COLS, -1));

        for (int r = 0; r < 4; ++r) {
            for (int c = 0; c < 9; ++c) {
                solGrid[r][c] = lvl.solutionGrid[r][c];
            }
        }

        auto drawSolutionBond = [&](int x, int y, int dx, int dy) {
            int targetX = x + dx;
            int targetY = y + dy;
            if (targetX < 0 || targetX >= MAX_COLS || targetY < 0 || targetY >= MAX_ROWS) return;

            int idxA = solGrid[y][x];
            int idxB = solGrid[targetY][targetX];

            if (idxA == -1 || idxB == -1) return;
            if (idxA >= lvl.molecules.size() || idxB >= lvl.molecules.size()) return;

            const auto& molA = lvl.molecules[idxA];
            const auto& molB = lvl.molecules[idxB];

            int gfxIdA = molA.type + 9;
            int gfxIdB = molB.type + 9;

            if (!hasFoot(gfxIdA, dx, dy)) return;
            if (!hasFoot(gfxIdB, -dx, -dy)) return;

            wxColour bondColor(200, 200, 200, 200);
            if (gfxIdA >= 9 && gfxIdA <= 16)       bondColor = wxColour(255, 50, 50, 200);
            else if (gfxIdA >= 17 && gfxIdA <= 24) bondColor = wxColour(240, 240, 240, 200);
            else if (gfxIdA == 26)                 bondColor = wxColour(50, 255, 50, 200);
            else if (gfxIdA == 25 || (gfxIdA >= 27 && gfxIdA <= 31)) bondColor = wxColour(50, 150, 255, 200);

            wxRealPoint offsetA = getAtomOffset(gfxIdA);
            wxRealPoint offsetB = getAtomOffset(gfxIdB);

            float centerAx = molA.x * tileX + (tileX / 2.0f) + offsetA.x;
            float centerAy = molA.y * tileY + (tileY / 2.0f) + offsetA.y;
            float centerBx = molB.x * tileX + (tileX / 2.0f) + offsetB.x;
            float centerBy = molB.y * tileY + (tileY / 2.0f) + offsetB.y;

            float startX = centerAx + (dx * (tileX * 0.45f));
            float startY = centerAy + (dy * (tileY * 0.45f));
            float endX = centerBx + (-dx * (tileX * 0.45f));
            float endY = centerBy + (-dy * (tileY * 0.45f));

            gc->SetPen(wxPen(bondColor, 2, wxPENSTYLE_LONG_DASH));
            gc->StrokeLine(startX, startY, endX, endY);
            };

        for (int y = 0; y < MAX_ROWS; ++y) {
            for (int x = 0; x < MAX_COLS; ++x) {
                if (solGrid[y][x] != -1) {
                    drawSolutionBond(x, y, 1, 0);
                    drawSolutionBond(x, y, 0, 1);
                    drawSolutionBond(x, y, 1, 1);
                    drawSolutionBond(x, y, -1, 1);
                }
            }
        }
    }

    // 3. Active atoms (sprites, element symbols, and inspector selection highlight)
    if (showMolecules) {
        for (size_t i = 0; i < lvl.molecules.size(); ++i) {
            const auto& mol = lvl.molecules[i];
            int heroId = mol.type + 9;

            float px = mol.x * tileX, py = mol.y * tileY;
            if (heroId >= 0 && heroId < gfxBmps.size() && gfxBmps[heroId].IsOk()) {
                wxRealPoint gfxOffset = getAtomOffset(heroId);
                float bmpW = gfxBmps[heroId].GetWidth(), bmpH = gfxBmps[heroId].GetHeight();
                gc->DrawBitmap(gfxBmps[heroId], px + (tileX - bmpW) / 2.0f + gfxOffset.x, py + (tileY - bmpH) / 2.0f + gfxOffset.y, bmpW, bmpH);

                if (!mol.name.empty()) {
                    wxRealPoint txtOffset = getTextOffset(heroId);
                    gc->SetFont(wxFont(10, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), *wxBLACK);

                    double tw, th; gc->GetTextExtent(mol.name, &tw, &th);

                    gc->DrawText(mol.name,
                        px + (tileX - tw) / 2.0 + gfxOffset.x + txtOffset.x,
                        py + (tileY - th) / 2.0 + gfxOffset.y + txtOffset.y);
                }
            }
            if (selectedInspectorItem == "mol_" + std::to_string(i)) {
                gc->SetPen(wxPen(*wxYELLOW, 3, wxPENSTYLE_SOLID)); gc->SetBrush(*wxTRANSPARENT_BRUSH);
                gc->DrawRectangle(px, py, tileX, tileY);
            }
        }
    }

    // 4. Grid overlay
    gc->SetPen(wxPen(wxColour(255, 255, 255, 30), 1, wxPENSTYLE_SHORT_DASH));
    for (int i = startCol; i <= endCol; ++i) gc->StrokeLine(i * tileX, startRow * tileY, i * tileX, endRow * tileY);
    for (int i = startRow; i <= endRow; ++i) gc->StrokeLine(startCol * tileX, i * tileY, endCol * tileX, i * tileY);
}
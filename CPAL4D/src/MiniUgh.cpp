#include "MiniUgh.h"
#include "MinigameUtils.h"
#include "GfxDecoder.h"
#include <sstream>
#include <algorithm>

void UghModule::LoadMinigame(const std::string& romName, const std::filesystem::path& editRoot, const std::string& cdrIssue) {
    config = UghDecoder::Decode(editRoot / romName, editRoot, cdrIssue);
    if (config.isUgh) {
        selectedLevel = config.startLevel;
        if (!config.levels.count(selectedLevel) && !config.levels.empty()) selectedLevel = config.levels.begin()->first;
        ReloadThemeGfx(editRoot);
    }
}

// Counts cave entrance tiles (ID 36) in the currently selected level.
int UghModule::GetCaveCount() const {
    if (!config.isUgh || !config.levels.count(selectedLevel)) return 0;
    int count = 0;
    for (const auto& line : config.levels.at(selectedLevel).lines) {
        for (char c : line) if (c != '0' && c != ' ' && (c == '~' ? ';' : c) - '1' == 36) count++;
    }
    return count;
}

// Renders caves behind rocks/platforms, bubble stream zones, player start position,
// per-cave passenger badges, and the optional 20x15 grid.
void UghModule::Draw(wxGraphicsContext* gc) {
    auto it = config.levels.find(selectedLevel);
    if (it == config.levels.end()) return;
    const UghLevel& lvl = it->second;
    const int tileSize = 40;

    auto drawTile = [&](int x, int y, int tileId) {
        float px = x * tileSize, py = y * tileSize;
        if (tileId >= 0 && tileId < (int)tileBmps.size() && tileBmps[tileId].IsOk()) {
            float bmpW = tileBmps[tileId].GetWidth(), bmpH = tileBmps[tileId].GetHeight();
            float drawX = px + (tileId < (int)tileOffsets.size() ? tileOffsets[tileId].x : 0);
            float drawY = py + (tileId < (int)tileOffsets.size() ? tileOffsets[tileId].y : 0);
            gc->DrawBitmap(tileBmps[tileId], drawX, drawY, bmpW, bmpH);
        }
        else {
            gc->SetPen(wxPen(wxColour(255, 50, 50, 200), 1));
            gc->SetBrush(wxBrush(wxColour(255, 50, 50, 60)));
            gc->DrawRectangle(px, py, tileSize, tileSize);
        }
        };

    if (showRocks) {
        // Pass 1 (Z = 105): Caves (ID 36) render behind all terrain
        for (size_t y = 0; y < lvl.lines.size(); ++y) {
            const std::string& line = lvl.lines[y];
            for (size_t x = 0; x < line.length(); ++x) {
                char c = line[x];
                if (c == '0' || c == ' ') continue;
                if (c == '~') c = ';';
                if ((c - '1') == 36) drawTile((int)x, (int)y, 36);
            }
        }

        // Pass 2 (Z = 100): Rocks, platforms, and cave number signs (V/W/X/Y)
        for (size_t y = 0; y < lvl.lines.size(); ++y) {
            const std::string& line = lvl.lines[y];
            for (size_t x = 0; x < line.length(); ++x) {
                char c = line[x];
                if (c == '0' || c == ' ') continue;
                if (c == '~') c = ';';
                int tileId = c - '1';
                if (tileId == 36) continue;
                drawTile((int)x, (int)y, tileId);
            }
        }
    }

    auto getInt = [&](const std::string& k, int def) {
        if (!lvl.properties.count(k)) return def;
        try { return std::stoi(lvl.properties.at(k)); }
        catch (...) { return def; }
        };
    auto getPair = [&](const std::string& k, int dx, int dy) -> std::pair<int, int> {
        if (!lvl.properties.count(k)) return { dx, dy };
        std::stringstream ss(lvl.properties.at(k));
        std::string xs, ys;
        if (std::getline(ss, xs, ',') && std::getline(ss, ys)) {
            try { return { std::stoi(xs), std::stoi(ys) }; }
            catch (...) {}
        }
        return { dx, dy };
        };

    // 3. Bubble stream zones (bs_num, bs_xsz, bs_ysz, bsX_pos)
    int bsNum = getInt("bs_num", 0);
    if (bsNum > 0) {
        int bsW = getInt("bs_xsz", 50);
        int bsH = getInt("bs_ysz", 100);
        for (int i = 0; i < bsNum; ++i) {
            auto [bx, by] = getPair("bs" + std::to_string(i) + "_pos", 0, 0);
            float rx = bx - bsW / 2.0f;
            float ry = by - (float)bsH;
            bool isSel = (i == selectedBubbleIndex);

            wxColour strokeCol = isSel ? wxColour(255, 220, 0, 255) : wxColour(0, 220, 255, 220);
            wxColour fillCol = isSel ? wxColour(255, 220, 0, 65) : wxColour(0, 200, 255, 40);
            gc->SetPen(wxPen(strokeCol, isSel ? 3 : 2, isSel ? wxPENSTYLE_SOLID : wxPENSTYLE_SHORT_DASH));
            gc->SetBrush(wxBrush(fillCol));
            gc->DrawRectangle(rx, ry, bsW, bsH);

            gc->SetBrush(wxBrush(strokeCol));
            gc->DrawEllipse(bx - 4, by - 4, 8, 8);
            gc->SetFont(wxFont(8, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), strokeCol);
            gc->DrawText(wxString::Format("BS#%d (%dx%d)", i, bsW, bsH), rx + 3, ry + 3);
        }
    }

    // 4. Player start position (plr_pos with native raketa.gfx pivot offset)
    auto [plrCol, plrRow] = getPair("plr_pos", 10, 7);
    float plrX = plrCol * tileSize;
    float plrY = plrRow * tileSize;
    if (playerBmp.IsOk()) {
        gc->DrawBitmap(playerBmp, plrX + playerOffset.x, plrY + playerOffset.y, playerBmp.GetWidth(), playerBmp.GetHeight());
    }
    else {
        gc->SetPen(wxPen(wxColour(255, 220, 0), 2));
        gc->SetBrush(wxBrush(wxColour(255, 220, 0, 70)));
        gc->DrawEllipse(plrX + 4, plrY + 4, tileSize - 8, tileSize - 8);
    }
    gc->SetPen(wxPen(wxColour(255, 230, 0, 200), 1, wxPENSTYLE_SHORT_DASH));
    gc->SetBrush(*wxTRANSPARENT_BRUSH);
    gc->DrawRectangle(plrX, plrY, tileSize, tileSize);
    gc->SetFont(wxFont(8, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), wxColour(255, 235, 80));
    gc->DrawText("START", plrX + 2, plrY - 13);

    // 5. Cave passenger badges summarizing perX_typ / perX_cave trips
    std::map<int, std::map<int, int>> cavePersonCounts;
    static const wchar_t* personNames[3] = { L"Bobík", L"Fifinka", L"Pinďa" };
    int pIdx = 0;
    while (lvl.properties.count("per" + std::to_string(pIdx) + "_typ")) {
        int pType = std::clamp(getInt("per" + std::to_string(pIdx) + "_typ", 0), 0, 2);
        std::string cavesStr = lvl.properties.count("per" + std::to_string(pIdx) + "_cave")
            ? lvl.properties.at("per" + std::to_string(pIdx) + "_cave") : "";
        std::stringstream ss(cavesStr);
        std::string tok;
        while (std::getline(ss, tok, ',')) {
            try {
                int cNum = std::stoi(tok);
                if (cNum >= 1 && cNum <= 4) cavePersonCounts[cNum][pType]++;
            }
            catch (...) {}
        }
        pIdx++;
    }

    auto getTileIdAt = [&](int tx, int ty) -> int {
        if (ty < 0 || ty >= (int)lvl.lines.size() || tx < 0 || tx >= (int)lvl.lines[ty].size()) return -1;
        char ch = lvl.lines[ty][tx];
        if (ch == '0' || ch == ' ') return -1;
        if (ch == '~') ch = ';';
        return ch - '1';
        };

    int fallbackCaveNum = 1;
    gc->SetFont(wxFont(8, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), *wxWHITE);
    for (int y = 0; y < (int)lvl.lines.size(); ++y) {
        for (int x = 0; x < (int)lvl.lines[y].size(); ++x) {
            if (getTileIdAt(x, y) != 36) continue;

            int caveNum = fallbackCaveNum++;
            int lx = x, rx = x;
            while (lx >= 0 && getTileIdAt(lx, y + 1) >= 0 && getTileIdAt(lx, y + 1) < 10) lx--;
            while (rx < 20 && getTileIdAt(rx, y + 1) >= 0 && getTileIdAt(rx, y + 1) < 10) rx++;
            for (int sx = lx + 1; sx < rx; ++sx) {
                int t = getTileIdAt(sx, y);
                if (t >= 37 && t <= 40) { caveNum = (t - 37) + 1; break; }
            }

            wxString badge = wxString::Format(L"J%d:", caveNum);
            if (cavePersonCounts.count(caveNum)) {
                for (const auto& [pt, cnt] : cavePersonCounts[caveNum]) {
                    badge += wxString::Format(L" %s(%dx)", personNames[pt], cnt);
                }
            }
            else {
                badge += L" -";
            }

            double tw = 0, th = 0;
            gc->GetTextExtent(badge, &tw, &th);
            float bx = x * tileSize;
            float by = std::max(2.0f, (float)(y * tileSize - 26));
            if (bx + tw + 8 > 800) bx = 800 - (float)tw - 8;

            gc->SetPen(wxPen(wxColour(255, 180, 60, 220), 1));
            gc->SetBrush(wxBrush(wxColour(20, 20, 20, 210)));
            gc->DrawRoundedRectangle(bx, by, tw + 8, th + 4, 3);
            gc->DrawText(badge, bx + 4, by + 2);
        }
    }

    if (showGrid) {
        gc->SetPen(wxPen(wxColour(255, 255, 255, 60), 1, wxPENSTYLE_SHORT_DASH));
        for (int i = 0; i <= 20; ++i) gc->StrokeLine(i * tileSize, 0, i * tileSize, 600);
        for (int i = 0; i <= 15; ++i) gc->StrokeLine(0, i * tileSize, 800, i * tileSize);
    }
}

// Decodes background, terrain tile sheet (with pivot offsets), and player rocket sprite.
void UghModule::ReloadThemeGfx(const std::filesystem::path& editRoot) {
    backBmp = wxNullBitmap;
    tileBmps.clear();
    tileOffsets.clear();

    if (!config.gfxBack.empty()) {
        auto bgPath = ResolveRomAssetPath(config.gfxBack, editRoot);
        if (std::filesystem::exists(bgPath)) {
            auto frames = GfxDecoder::DecodeInRAM(bgPath.string());
            if (!frames.empty() && frames[0].IsOk()) backBmp = wxBitmap(frames[0]);
        }
    }
    if (!config.gfxTiles.empty()) {
        auto tilesPath = ResolveRomAssetPath(config.gfxTiles, editRoot);
        if (std::filesystem::exists(tilesPath)) {
            auto frames = GfxDecoder::DecodeInRAM(tilesPath.string());
            for (const auto& f : frames) {
                int ox = f.HasOption("OffsetX") ? f.GetOptionInt("OffsetX") : 0;
                int oy = f.HasOption("OffsetY") ? f.GetOptionInt("OffsetY") : 0;
                tileOffsets.push_back(wxPoint(ox, oy));
                tileBmps.push_back(wxBitmap(f));
            }
        }
    }

    playerBmp = wxNullBitmap;
    playerOffset = wxPoint(0, 0);
    auto plrPath = ResolveRomAssetPath("ugh/raketa.gfx", editRoot);
    if (std::filesystem::exists(plrPath)) {
        auto frames = GfxDecoder::DecodeInRAM(plrPath.string());
        if (!frames.empty()) {
            int fIdx = std::clamp(playerFrameId, 0, (int)frames.size() - 1);
            if (frames[fIdx].IsOk()) {
                int ox = frames[fIdx].HasOption("OffsetX") ? frames[fIdx].GetOptionInt("OffsetX") : 0;
                int oy = frames[fIdx].HasOption("OffsetY") ? frames[fIdx].GetOptionInt("OffsetY") : 0;
                playerOffset = wxPoint(ox, oy);
                playerBmp = wxBitmap(frames[fIdx]);
            }
        }
    }
}

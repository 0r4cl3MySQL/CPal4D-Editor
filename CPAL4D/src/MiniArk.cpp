#include "MiniArk.h"
#include "GfxDecoder.h"

// Resolves an Ark asset path, preferring Edited/ overrides over Exported-cdromek.res/.
std::filesystem::path ArkModule::ResolveRomAssetPath(const std::string& internalPath, const std::filesystem::path& editRoot) {
    std::string normalized = internalPath;
    for (char& c : normalized) { if (c == '\\') c = '/'; }
    if (!normalized.empty() && normalized[0] == '/') normalized = normalized.substr(1);
    std::filesystem::path p0 = editRoot / "Edited" / normalized;
    if (std::filesystem::exists(p0)) return p0;
    std::filesystem::path p1 = editRoot / "Exported-cdromek.res" / normalized;
    if (std::filesystem::exists(p1)) return p1;
    return editRoot / normalized;
}

// Decodes Ark level definitions and loads all GFX sheets listed in [general] gdh_files.
void ArkModule::LoadMinigame(const std::string& minigameName, const std::filesystem::path& editRoot) {
    config = ArkDecoder::Decode(minigameName, editRoot);
    gfxFiles.clear();

    selectedLevel = 0;
    if (!config.levels.empty()) selectedLevel = config.levels.begin()->first;

    if (config.isArk) {
        for (const std::string& gfxRel : config.gdhFiles) {
            std::vector<wxBitmap> fileBmps;
            auto resolvedPath = ResolveRomAssetPath(gfxRel, editRoot);
            if (std::filesystem::exists(resolvedPath)) {
                auto frames = GfxDecoder::DecodeInRAM(resolvedPath.string());
                for (const auto& f : frames) fileBmps.push_back(wxBitmap(f));
            }
            gfxFiles.push_back(fileBmps);
        }
    }
}

void ArkModule::ReloadGfx(const std::filesystem::path& editRoot) {
    gfxFiles.clear();
    if (!config.isArk) return;
    for (const std::string& gfxRel : config.gdhFiles) {
        std::vector<wxBitmap> fileBmps;
        auto resolvedPath = ResolveRomAssetPath(gfxRel, editRoot);
        if (std::filesystem::exists(resolvedPath)) {
            auto frames = GfxDecoder::DecodeInRAM(resolvedPath.string());
            for (const auto& f : frames) fileBmps.push_back(wxBitmap(f));
        }
        gfxFiles.push_back(fileBmps);
    }
}

// Renders the active Ark brick layout (culled to the clip box) and optional grid overlay.
void ArkModule::Draw(wxGraphicsContext* gc) {
    if (config.levels.empty()) return;
    auto it = config.levels.find(selectedLevel);
    if (it == config.levels.end()) return;
    const ArkLevel& lvl = it->second;

    double cx, cy, cw, ch;
    gc->GetClipBox(&cx, &cy, &cw, &ch);

    int startCol = std::max(0, (int)(cx / tileW));
    int endCol = std::min(100, (int)((cx + cw) / tileW) + 1);
    int startRow = std::max(0, (int)(cy / tileH));
    int endRow = std::min(80, (int)((cy + ch) / tileH) + 1);

    int maxCols = 31;
    int maxRows = 40;

    if (showGrid) {
        gc->SetPen(wxPen(wxColour(255, 255, 255, 35), 1, wxPENSTYLE_SOLID));
        wxGraphicsPath gridPath = gc->CreatePath();
        for (int i = 0; i <= maxCols; ++i) {
            gridPath.MoveToPoint(i * tileW, 0);
            gridPath.AddLineToPoint(i * tileW, maxRows * tileH);
        }
        for (int i = 0; i <= maxRows; ++i) {
            gridPath.MoveToPoint(0, i * tileH);
            gridPath.AddLineToPoint(maxCols * tileW, i * tileH);
        }
        gc->StrokePath(gridPath);
    }

    if (showBricks) {
        for (const auto& [y, row] : lvl.lines) {
            if (y < startRow || y > endRow) continue;

            for (size_t x = 0; x < row.size(); ++x) {
                if (x < startCol || x > endCol) continue;

                int brickId = row[x];
                if (brickId >= 0) {
                    float px = x * tileW;
                    float py = y * tileH;
                    float bW = tileW * 2.0f;
                    float bH = tileH * 2.0f;

                    int targetFileNr = 0;
                    int targetFrame = -1;

                    // Resolve brick dimensions and frame from INI, or fall back to standard frame indices
                    if (config.bricks.count(brickId)) {
                        const ArkBrick& brick = config.bricks.at(brickId);
                        bW = tileW * brick.xsz;
                        bH = tileH * brick.ysz;
                        targetFileNr = brick.fileNr;
                        targetFrame = brick.frame0;
                    }
                    else {
                        switch (brickId) {
                        case 0: targetFrame = 0; break;   // Red
                        case 1: targetFrame = 8; break;   // Purple
                        case 2: targetFrame = 16; break;  // Orange
                        case 3: targetFrame = 24; break;  // Light Blue
                        case 4: targetFrame = 32; break;  // Dark Blue
                        case 5: targetFrame = 40; break;  // Green
                        case 6: targetFrame = 48; break;  // Yellow
                        case 7: targetFrame = 56; break;  // Hazard
                        case 8: targetFrame = 64; break;  // Glass untouched
                        case 9: targetFrame = 74; break;  // Glass hit
                        case 10: targetFrame = 84; break; // Solid iron
                        default: targetFrame = -1; break;
                        }
                    }

                    if (targetFrame >= 0 && targetFileNr < gfxFiles.size() && targetFrame < gfxFiles[targetFileNr].size()) {
                        const wxBitmap& bmp = gfxFiles[targetFileNr][targetFrame];
                        if (bmp.IsOk()) gc->DrawBitmap(bmp, px, py, bmp.GetWidth(), bmp.GetHeight());
                    }
                    else {
                        gc->SetPen(wxPen(*wxRED, 1)); gc->SetBrush(wxBrush(wxColour(255, 0, 0, 100)));
                        gc->DrawRectangle(px, py, bW, bH);
                    }

                    if (selectedInspectorItem == "brick_" + std::to_string(x) + "_" + std::to_string(y)) {
                        gc->SetPen(wxPen(*wxYELLOW, 3, wxPENSTYLE_SOLID));
                        gc->SetBrush(*wxTRANSPARENT_BRUSH);
                        gc->DrawRectangle(px, py, bW, bH);
                    }
                }
            }
        }
    }
}
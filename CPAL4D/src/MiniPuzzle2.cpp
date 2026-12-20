#include "MiniPuzzle2.h"
#include "SprDecoder.h"
#include <wx/pen.h>
#include <wx/brush.h>
#include <algorithm>

// Decodes the active screen's .gfx frames (precomputing 2px cyan selection outlines),
// parses its .spr piece definitions, and computes the combined puzzle bounding box.
void Puzzle2Module::LoadScreenAssets(const std::filesystem::path& editRoot, const std::string& relativePath) {
    m_gfxImages.clear();
    m_gfxBitmaps.clear();
    m_gfxOutlines.clear();
    m_sprFrames.clear();
    m_activeSlice.clear();
    m_pieceVisible.clear();
    currentSprRelPath.clear();
    currentGfxRelPath.clear();

    std::string basePath = relativePath;
    std::replace(basePath.begin(), basePath.end(), '\\', '/');
    if (basePath.find_last_of('.') != std::string::npos) {
        basePath = basePath.substr(0, basePath.find_last_of('.'));
    }

    currentSprRelPath = "Exported-cdromek.res/" + basePath + ".spr";
    currentGfxRelPath = basePath + ".gfx";

    std::filesystem::path pathsToTry[] = {
        editRoot / "Edited",
        editRoot,
        editRoot / "Exported-cdromek.res"
    };

    std::filesystem::path gfxPath, sprPath;
    for (const auto& root : pathsToTry) {
        if (gfxPath.empty() && std::filesystem::exists(root / (basePath + ".gfx"))) {
            gfxPath = root / (basePath + ".gfx");
        }
        if (sprPath.empty() && std::filesystem::exists(root / (basePath + ".spr"))) {
            sprPath = root / (basePath + ".spr");
        }
    }

    // 1. Decode GFX frames and precompute 2px alpha contour outlines for selection highlighting
    if (std::filesystem::exists(gfxPath)) {
        m_gfxImages = GfxDecoder::DecodeInRAM(gfxPath.string());
        for (const auto& img : m_gfxImages) {
            if (!img.IsOk()) {
                m_gfxBitmaps.push_back(wxNullBitmap);
                m_gfxOutlines.push_back(wxNullBitmap);
                continue;
            }
            m_gfxBitmaps.push_back(wxBitmap(img));

            int w = img.GetWidth();
            int h = img.GetHeight();
            wxImage outlineImg(w, h, true);
            outlineImg.InitAlpha();
            unsigned char* outAlpha = outlineImg.GetAlpha();
            unsigned char* outRgb = outlineImg.GetData();
            std::memset(outAlpha, 0, static_cast<size_t>(w) * h);

            bool hasAlpha = img.HasAlpha();
            const unsigned char* srcAlpha = hasAlpha ? img.GetAlpha() : nullptr;

            auto isSolid = [&](int px, int py) -> bool {
                if (px < 0 || py < 0 || px >= w || py >= h) return false;
                return hasAlpha ? (srcAlpha[py * w + px] > 20) : true;
                };

            for (int y = 0; y < h; ++y) {
                for (int x = 0; x < w; ++x) {
                    if (!isSolid(x, y)) continue;
                    bool isEdge = !isSolid(x - 1, y) || !isSolid(x + 1, y) ||
                        !isSolid(x, y - 1) || !isSolid(x, y + 1) ||
                        !isSolid(x - 2, y) || !isSolid(x + 2, y) ||
                        !isSolid(x, y - 2) || !isSolid(x, y + 2);
                    if (isEdge) {
                        size_t idx = static_cast<size_t>(y) * w + x;
                        outRgb[idx * 3 + 0] = 0;
                        outRgb[idx * 3 + 1] = 230;
                        outRgb[idx * 3 + 2] = 255;
                        outAlpha[idx] = 255;
                    }
                }
            }
            m_gfxOutlines.push_back(wxBitmap(outlineImg));
        }
    }

    // 2. Decode SPR sprite definitions
    if (std::filesystem::exists(sprPath)) {
        auto defs = SprDecoder::GetGfxPaths(sprPath);
        int nextId = 0;
        for (const auto& d : defs) {
            LoadedSprFrame lf;
            lf.id = nextId++;
            lf.sprId = d.id;
            lf.vis = d.vis;
            lf.z = d.z;
            lf.x = d.x;
            lf.y = d.y;
            lf.frameIndex = d.frameIndex;
            lf.gfxPath = d.gfxPath.empty() ? currentGfxRelPath : d.gfxPath;
            lf.isVisible = (d.vis != 0);
            lf.offsetX = 0;
            lf.offsetY = 0;

            if (lf.frameIndex >= 0 && lf.frameIndex < static_cast<int>(m_gfxImages.size()) && m_gfxImages[lf.frameIndex].IsOk()) {
                lf.bmp = m_gfxBitmaps[lf.frameIndex];
                if (m_gfxImages[lf.frameIndex].HasOption("OffsetX")) lf.offsetX = m_gfxImages[lf.frameIndex].GetOptionInt("OffsetX");
                if (m_gfxImages[lf.frameIndex].HasOption("OffsetY")) lf.offsetY = m_gfxImages[lf.frameIndex].GetOptionInt("OffsetY");
            }
            m_sprFrames.push_back(lf);
        }
    }

    auto isBgSprite = [](const LoadedSprFrame& f) {
        std::string low = f.gfxPath;
        std::transform(low.begin(), low.end(), low.begin(), ::tolower);
        return low.find("puzzle2.gfx") != std::string::npos;
        };

    // Compute puzzle bounding box from actual pieces (skipping background and sprId < activeGfxFirst)
    int minX = 99999, minY = 99999, maxX = -99999, maxY = -99999;
    bool hasPiece = false;
    for (const auto& f : m_sprFrames) {
        if (f.sprId < activeGfxFirst || isBgSprite(f) || !f.bmp.IsOk()) continue;
        int x1 = f.x + f.offsetX;
        int y1 = f.y + f.offsetY;
        minX = std::min(minX, x1);
        minY = std::min(minY, y1);
        maxX = std::max(maxX, x1 + f.bmp.GetWidth());
        maxY = std::max(maxY, y1 + f.bmp.GetHeight());
        hasPiece = true;
    }
    if (hasPiece) {
        puzzleOriginX = minX;
        puzzleOriginY = minY;
        puzzleWidth = std::max(100, maxX - minX);
        puzzleHeight = std::max(100, maxY - minY);
    }
    else {
        puzzleOriginX = 0; puzzleOriginY = 0;
        puzzleWidth = 600; puzzleHeight = 450;
    }

    SyncActiveSlice();
}

void Puzzle2Module::SyncActiveSlice() {
    m_activeSlice.clear();
    m_pieceVisible.clear();
    for (const auto& f : m_sprFrames) {
        m_activeSlice.push_back(f.bmp);
        m_pieceVisible.push_back(f.isVisible);
    }
}

void Puzzle2Module::LoadMinigame(const std::string& romName, const std::filesystem::path& editRoot, const std::string& cdrIssue) {
    config = Puzzle2Decoder::Decode(editRoot / romName, editRoot, cdrIssue);
    selectedPieceIndex = -1;
    showAddPreview = false;

    std::filesystem::path bgPath = editRoot / "Edited" / (romName + ".gfx");
    if (!std::filesystem::exists(bgPath)) bgPath = editRoot / (romName + ".gfx");
    if (!std::filesystem::exists(bgPath)) bgPath = editRoot / "Exported-cdromek.res" / (romName + ".gfx");

    if (std::filesystem::exists(bgPath)) {
        auto bgFrames = GfxDecoder::DecodeInRAM(bgPath.string());
        if (!bgFrames.empty() && bgFrames[0].IsOk()) {
            m_backgroundGfx = wxBitmap(bgFrames[0]);
        }
    }

    if (!config.screenOrder.empty()) {
        SetScreen(config.screenOrder[0], editRoot);
    }
}

void Puzzle2Module::SetScreen(const std::string& screenId, const std::filesystem::path& editRoot) {
    if (config.screens.count(screenId)) {
        selectedScreen = screenId;
        selectedPieceIndex = -1;
        const auto& scr = config.screens.at(screenId);
        activeGfxFirst = scr.gfxFirst;
        LoadScreenAssets(editRoot, scr.screenPath);
    }
}

// Renders puzzle pieces shifted to (0,0), selection contours/pivots, debug coordinate pills,
// and the Add Piece ghost preview.
void Puzzle2Module::Draw(wxGraphicsContext* gc) {
    if (!config.isPuzzle2 || selectedScreen.empty()) return;

    if (showGrid) {
        gc->SetPen(wxPen(wxColour(255, 255, 255, 35), 1, wxPENSTYLE_SOLID));
        wxGraphicsPath gp = gc->CreatePath();
        for (int x = 0; x <= puzzleWidth; x += 25) { gp.MoveToPoint(x, 0); gp.AddLineToPoint(x, puzzleHeight); }
        for (int y = 0; y <= puzzleHeight; y += 25) { gp.MoveToPoint(0, y); gp.AddLineToPoint(puzzleWidth, y); }
        gc->StrokePath(gp);
    }

    auto isBgSprite = [](const LoadedSprFrame& f) {
        std::string low = f.gfxPath;
        std::transform(low.begin(), low.end(), low.begin(), ::tolower);
        return low.find("puzzle2.gfx") != std::string::npos;
        };

    // Pass 1: Puzzle piece bitmaps and active selection outline/pivot
    for (size_t i = 0; i < m_sprFrames.size(); ++i) {
        if (i < m_pieceVisible.size() && !m_pieceVisible[i]) continue;
        const auto& f = m_sprFrames[i];
        if (f.sprId < activeGfxFirst || isBgSprite(f) || !f.bmp.IsOk()) continue;

        double drawX = static_cast<double>(f.x + f.offsetX - puzzleOriginX);
        double drawY = static_cast<double>(f.y + f.offsetY - puzzleOriginY);
        gc->DrawBitmap(f.bmp, drawX, drawY, f.bmp.GetWidth(), f.bmp.GetHeight());

        bool isSel = (static_cast<int>(i) == selectedPieceIndex);
        if (isSel) {
            if (f.frameIndex >= 0 && f.frameIndex < static_cast<int>(m_gfxOutlines.size()) && m_gfxOutlines[f.frameIndex].IsOk()) {
                gc->DrawBitmap(m_gfxOutlines[f.frameIndex], drawX, drawY, f.bmp.GetWidth(), f.bmp.GetHeight());
            }
            gc->SetPen(wxPen(wxColour(255, 60, 60, 255), 1));
            gc->SetBrush(wxBrush(wxColour(255, 60, 60, 255)));
            gc->DrawEllipse((f.x - puzzleOriginX) - 3, (f.y - puzzleOriginY) - 3, 6, 6);
        }
    }

    // Pass 2: Floating debug coordinate pills drawn above all pieces
    if (m_showDebugText) {
        gc->SetFont(wxFont(8, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), wxColour(235, 240, 248));
        for (size_t i = 0; i < m_sprFrames.size(); ++i) {
            if (i < m_pieceVisible.size() && !m_pieceVisible[i]) continue;
            const auto& f = m_sprFrames[i];
            if (f.sprId < activeGfxFirst || isBgSprite(f) || !f.bmp.IsOk()) continue;

            double cx = (f.x + f.offsetX - puzzleOriginX) + (f.bmp.GetWidth() * 0.5);
            double cy = (f.y + f.offsetY - puzzleOriginY) + (f.bmp.GetHeight() * 0.5);

            wxString posText = wxString::Format("#%d  %d,%d", f.sprId, f.x - puzzleOriginX, f.y - puzzleOriginY);
            double tw = 0, th = 0;
            gc->GetTextExtent(posText, &tw, &th);

            double padX = 6.0, padY = 3.0;
            double bx = cx - (tw * 0.5) - padX;
            double by = cy - (th * 0.5) - padY;

            bool isSel = (static_cast<int>(i) == selectedPieceIndex);
            gc->SetBrush(wxBrush(isSel ? wxColour(12, 55, 85, 225) : wxColour(22, 25, 32, 210)));
            gc->SetPen(wxPen(isSel ? wxColour(0, 220, 255, 255) : wxColour(95, 115, 145, 180), 1));
            gc->DrawRoundedRectangle(bx, by, tw + padX * 2.0, th + padY * 2.0, 4.0);
            gc->DrawText(posText, bx + padX, by + padY);
        }
    }

    // Ghost preview for Add Piece mode
    if (showAddPreview && addPreviewBmp.IsOk()) {
        double drawX = addPreviewWorldX + addPreviewOffX;
        double drawY = addPreviewWorldY + addPreviewOffY;
        gc->DrawBitmap(addPreviewBmp, drawX, drawY, addPreviewBmp.GetWidth(), addPreviewBmp.GetHeight());
        gc->SetPen(wxPen(wxColour(0, 255, 255, 220), 2, wxPENSTYLE_SHORT_DASH));
        gc->SetBrush(*wxTRANSPARENT_BRUSH);
        gc->DrawRectangle(drawX, drawY, addPreviewBmp.GetWidth(), addPreviewBmp.GetHeight());
    }
}

// Performs top-to-bottom alpha-aware hit testing against visible puzzle pieces.
int Puzzle2Module::HitTestPiece(float worldX, float worldY) const {
    for (int i = static_cast<int>(m_sprFrames.size()) - 1; i >= 0; --i) {
        if (i < static_cast<int>(m_pieceVisible.size()) && !m_pieceVisible[i]) continue;
        const auto& f = m_sprFrames[i];
        std::string low = f.gfxPath;
        std::transform(low.begin(), low.end(), low.begin(), ::tolower);
        if (f.sprId < activeGfxFirst || low.find("puzzle2.gfx") != std::string::npos || !f.bmp.IsOk()) continue;
        float drawX = static_cast<float>(f.x + f.offsetX - puzzleOriginX);
        float drawY = static_cast<float>(f.y + f.offsetY - puzzleOriginY);
        if (worldX >= drawX && worldX < drawX + f.bmp.GetWidth() &&
            worldY >= drawY && worldY < drawY + f.bmp.GetHeight()) {
            if (f.frameIndex >= 0 && f.frameIndex < static_cast<int>(m_gfxImages.size()) && m_gfxImages[f.frameIndex].HasAlpha()) {
                int lx = static_cast<int>(worldX - drawX);
                int ly = static_cast<int>(worldY - drawY);
                if (m_gfxImages[f.frameIndex].GetAlpha(lx, ly) <= 20) continue;
            }
            return i;
        }
    }
    return -1;
}

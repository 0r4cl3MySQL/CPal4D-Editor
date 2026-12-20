#include "MiniPuzzle.h"
#include "MinigameUtils.h"
#include "GfxDecoder.h"

void PuzzleModule::LoadMinigame(const std::string& romName, const std::filesystem::path& editRoot, const std::string& cdrIssue) {
    config = PuzzleDecoder::Decode(editRoot / romName, editRoot, cdrIssue);

    selectedLevel = 0;
    selectedBoxIndex = -1;
    if (config.isPuzzle && !config.levels.empty()) {
        SetLevel(0, editRoot);
    }
}

// Loads the opaque target puzzle bitmap for the requested level index.
void PuzzleModule::SetLevel(int levelIndex, const std::filesystem::path& editRoot) {
    if (levelIndex < 0 || levelIndex >= static_cast<int>(config.levels.size())) return;
    selectedLevel = levelIndex;
    selectedBoxIndex = -1;
    bitmap = wxNullBitmap;
    const PuzzleLevel& lvl = config.levels[levelIndex];
    if (!lvl.picgfx.empty()) {
        auto gfxPath = ResolveRomAssetPath(lvl.picgfx, editRoot);
        if (std::filesystem::exists(gfxPath)) {
            auto frames = GfxDecoder::DecodeInRAM(gfxPath.string());
            if (lvl.picframe >= 0 && lvl.picframe < static_cast<int>(frames.size()) && frames[lvl.picframe].IsOk()) {
                wxImage img = frames[lvl.picframe];
                img.SetMask(false);
                if (img.HasAlpha()) img.ClearAlpha();
                bitmap = wxBitmap(img);
            }
        }
    }
}

// Renders the puzzle image, optional 25px grid, and numbered rectangular piece boxes.
void PuzzleModule::Draw(wxGraphicsContext* gc) {
    if (selectedLevel < 0 || selectedLevel >= static_cast<int>(config.levels.size())) return;

    int imgW = bitmap.IsOk() ? bitmap.GetWidth() : 600;
    int imgH = bitmap.IsOk() ? bitmap.GetHeight() : 450;

    if (bitmap.IsOk()) {
        gc->DrawBitmap(bitmap, offsetX, offsetY, imgW, imgH);
    }

    if (showGrid) {
        gc->SetPen(wxPen(wxColour(255, 255, 255, 40), 1, wxPENSTYLE_SOLID));
        wxGraphicsPath gp = gc->CreatePath();
        for (int x = 0; x <= imgW; x += 25) { gp.MoveToPoint(offsetX + x, offsetY); gp.AddLineToPoint(offsetX + x, offsetY + imgH); }
        for (int y = 0; y <= imgH; y += 25) { gp.MoveToPoint(offsetX, offsetY + y); gp.AddLineToPoint(offsetX + imgW, offsetY + y); }
        gc->StrokePath(gp);
    }

    const auto& boxes = config.levels[selectedLevel].boxes;
    for (size_t i = 0; i < boxes.size(); ++i) {
        const PuzzleBox& b = boxes[i];
        bool isSel = (static_cast<int>(i) == selectedBoxIndex);

        float drawX = b.x1 + offsetX;
        float drawY = b.y1 + offsetY;
        float width = static_cast<float>(b.x2 - b.x1);
        float height = static_cast<float>(b.y2 - b.y1);

        gc->SetPen(wxPen(isSel ? wxColour(0, 230, 255, 255) : wxColour(255, 255, 0, 200), isSel ? 3 : 2));
        gc->SetBrush(isSel ? wxBrush(wxColour(0, 230, 255, 45)) : *wxTRANSPARENT_BRUSH);
        gc->DrawRectangle(drawX, drawY, width, height);

        gc->SetFont(wxFont(9, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD),
            isSel ? wxColour(0, 230, 255) : wxColour(255, 255, 0));
        gc->DrawText(wxString::Format("#%d", static_cast<int>(i) + 1), drawX + 5, drawY + 5);
    }
}

int PuzzleModule::HitTestBox(float worldX, float worldY) const {
    if (selectedLevel < 0 || selectedLevel >= static_cast<int>(config.levels.size())) return -1;
    float lx = worldX - offsetX;
    float ly = worldY - offsetY;
    const auto& boxes = config.levels[selectedLevel].boxes;
    for (int i = static_cast<int>(boxes.size()) - 1; i >= 0; --i) {
        if (lx >= boxes[i].x1 && lx <= boxes[i].x2 && ly >= boxes[i].y1 && ly <= boxes[i].y2) {
            return i;
        }
    }
    return -1;
}

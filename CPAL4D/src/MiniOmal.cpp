#include "MiniOmal.h"
#include "MinigameUtils.h"
#include "GfxDecoder.h"

// Fixed 14-color Omal coloring book palette (1:1 with INI color IDs).
static wxColour GetOmalColor(int id) {
    static const wxColour uiPalette[14] = {
        wxColour(255, 255, 255), // 0: White
        wxColour(255, 255, 0),   // 1: Yellow
        wxColour(255, 180, 197), // 2: Pink
        wxColour(255, 189, 8),   // 3: Yellow-Orange
        wxColour(246, 106, 24),  // 4: Orange
        wxColour(255, 98, 98),   // 5: Light Red
        wxColour(238, 0, 0),     // 6: Red
        wxColour(246, 49, 213),  // 7: Magenta
        wxColour(0, 74, 197),    // 8: Dark Blue
        wxColour(0, 189, 255),   // 9: Light Blue
        wxColour(164, 255, 255), // 10: Cyan
        wxColour(106, 205, 65),  // 11: Green
        wxColour(197, 156, 82),  // 12: Brown
        wxColour(139, 139, 139)  // 13: Gray
    };

    if (id < 0 || id > 13) return wxColour(0, 0, 0);
    return uiPalette[id];
}

void OmalModule::LoadMinigame(const std::string& romName, const std::filesystem::path& editRoot, const std::string& cdrIssue) {
    config = OmalDecoder::Decode(editRoot / romName, editRoot, cdrIssue);
    selectedLevelIndex = 0;
    if (config.isOmal && !config.levels.empty()) {
        SetLevel(0, editRoot);
    }
}

// Decodes the active coloring page GFX into both pre-colored reference layers and white blank layers.
void OmalModule::SetLevel(int levelIndex, const std::filesystem::path& editRoot) {
    if (levelIndex < 0 || levelIndex >= config.levels.size()) return;

    selectedLevelIndex = levelIndex;
    coloredLayers.clear();
    blankLayers.clear();

    const auto& lvl = config.levels[levelIndex];
    if (!lvl.picgfx.empty()) {
        auto gfxPath = ResolveRomAssetPath(lvl.picgfx, editRoot);

        if (std::filesystem::exists(gfxPath)) {
            auto frames = GfxDecoder::DecodeInRAM(gfxPath.string());

            for (size_t i = 0; i < frames.size(); i++) {
                if (frames[i].IsOk()) {
                    wxImage img = frames[i];

                    OmalLayer baseLayer;
                    if (img.HasOption("OffsetX")) baseLayer.offsetX = img.GetOptionInt("OffsetX");
                    if (img.HasOption("OffsetY")) baseLayer.offsetY = img.GetOptionInt("OffsetY");

                    if (i == 0) {
                        // Frame 0 is the black line-art outline shared by both sides
                        baseLayer.bitmap = wxBitmap(img);
                        coloredLayers.push_back(baseLayer);
                        blankLayers.push_back(baseLayer);
                    }
                    else {
                        wxImage coloredImg = img.Copy();
                        wxImage blankImg = img.Copy();

                        wxColour targetCol = wxColour(255, 255, 255);
                        if (i < lvl.colors.size()) {
                            targetCol = GetOmalColor(lvl.colors[i]);
                        }

                        int w = img.GetWidth();
                        int h = img.GetHeight();

                        for (int y = 0; y < h; y++) {
                            for (int x = 0; x < w; x++) {
                                if (img.HasAlpha() && img.GetAlpha(x, y) > 0) {
                                    coloredImg.SetRGB(x, y, targetCol.Red(), targetCol.Green(), targetCol.Blue());
                                    blankImg.SetRGB(x, y, 255, 255, 255);
                                }
                            }
                        }

                        baseLayer.maskImage = img;
                        OmalLayer cLayer = baseLayer;

                        cLayer.bitmap = wxBitmap(coloredImg);
                        coloredLayers.push_back(cLayer);

                        OmalLayer bLayer = baseLayer;
                        bLayer.bitmap = wxBitmap(blankImg);
                        blankLayers.push_back(bLayer);
                    }
                }
            }
        }
    }
}

// Performs pixel-accurate alpha hit-testing against the left-side colored reference layers.
int OmalModule::HitTestSegment(float worldX, float worldY) const {
    const float leftX = 18.0f, leftY = 89.0f;
    for (int i = static_cast<int>(coloredLayers.size()) - 1; i >= 1; --i) {
        const auto& lay = coloredLayers[i];
        if (!lay.maskImage.IsOk()) continue;
        int lx = static_cast<int>(worldX - (leftX + lay.offsetX));
        int ly = static_cast<int>(worldY - (leftY + lay.offsetY));
        if (lx >= 0 && ly >= 0 && lx < lay.maskImage.GetWidth() && ly < lay.maskImage.GetHeight()) {
            if (lay.maskImage.HasAlpha() && lay.maskImage.GetAlpha(lx, ly) > 0) {
                return i;
            }
        }
    }
    return -1;
}

// Re-tints all opaque pixels of a segment's mask image with the requested palette color.
void OmalModule::RecolorSegment(int segIdx, int colorId) {
    if (segIdx < 1 || segIdx >= static_cast<int>(coloredLayers.size())) return;
    auto& lay = coloredLayers[segIdx];
    if (!lay.maskImage.IsOk()) return;

    wxImage recolored = lay.maskImage.Copy();
    wxColour col = GetOmalColor(colorId);
    int w = recolored.GetWidth(), h = recolored.GetHeight();
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            if (recolored.HasAlpha() && recolored.GetAlpha(x, y) > 0) {
                recolored.SetRGB(x, y, col.Red(), col.Green(), col.Blue());
            }
        }
    }
    lay.bitmap = wxBitmap(recolored);
}

// Renders the colored reference image on the left and the blank coloring canvas on the right.
void OmalModule::Draw(wxGraphicsContext* gc) {
    if (!config.isOmal || coloredLayers.empty() || blankLayers.empty()) return;

    // Exact side-by-side canvas coordinates from the original engine
    float leftX = 18.0f;
    float leftY = 89.0f;
    float rightX = 408.0f;
    float rightY = 89.0f;

    // 1. Left side: colored reference template (segments first, outline frame 0 on top)
    for (size_t i = 1; i < coloredLayers.size(); i++) {
        if (coloredLayers[i].bitmap.IsOk()) {
            gc->DrawBitmap(coloredLayers[i].bitmap, leftX + coloredLayers[i].offsetX, leftY + coloredLayers[i].offsetY, coloredLayers[i].bitmap.GetWidth(), coloredLayers[i].bitmap.GetHeight());
        }
    }
    if (coloredLayers[0].bitmap.IsOk()) {
        gc->DrawBitmap(coloredLayers[0].bitmap, leftX + coloredLayers[0].offsetX, leftY + coloredLayers[0].offsetY, coloredLayers[0].bitmap.GetWidth(), coloredLayers[0].bitmap.GetHeight());
    }

    // 2. Right side: blank coloring canvas
    for (size_t i = 1; i < blankLayers.size(); i++) {
        if (blankLayers[i].bitmap.IsOk()) {
            gc->DrawBitmap(blankLayers[i].bitmap, rightX + blankLayers[i].offsetX, rightY + blankLayers[i].offsetY, blankLayers[i].bitmap.GetWidth(), blankLayers[i].bitmap.GetHeight());
        }
    }
    if (blankLayers[0].bitmap.IsOk()) {
        gc->DrawBitmap(blankLayers[0].bitmap, rightX + blankLayers[0].offsetX, rightY + blankLayers[0].offsetY, blankLayers[0].bitmap.GetWidth(), blankLayers[0].bitmap.GetHeight());
    }
}

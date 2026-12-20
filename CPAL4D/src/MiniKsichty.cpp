#include "MiniKsichty.h"
#include "MinigameUtils.h"
#include "GfxDecoder.h"

// Populates calibrated per-issue X/Y placement offsets for all 8 face part categories.
void KsichtyModule::InitializeDefaultOffsets() {
    if (issueDatabase.find(14) == issueDatabase.end()) {
        KsichtyOffsets cdr14;
        cdr14.offX[0] = 405.0f; cdr14.offY[0] = 115.0f; // Head
        cdr14.offX[1] = 520.0f; cdr14.offY[1] = 225.0f; // Nose
        cdr14.offX[2] = 471.0f; cdr14.offY[2] = 207.0f; // Eyes
        cdr14.offX[3] = 490.0f; cdr14.offY[3] = 325.0f; // Mouth
        cdr14.offX[4] = 400.0f; cdr14.offY[4] = 210.0f; // Ears
        cdr14.offX[5] = 380.0f; cdr14.offY[5] = 18.0f;  // Hair
        cdr14.offX[6] = 430.0f; cdr14.offY[6] = 305.0f; // Beard
        cdr14.offX[7] = 459.0f; cdr14.offY[7] = 217.0f; // Glasses
        issueDatabase[14] = cdr14;
    }

    if (issueDatabase.find(16) == issueDatabase.end()) {
        KsichtyOffsets cdr16;
        for (int i = 0; i < 8; i++) { cdr16.offX[i] = 400.0f; cdr16.offY[i] = 40.0f; }
        issueDatabase[16] = cdr16;
    }

    if (issueDatabase.find(18) == issueDatabase.end()) {
        KsichtyOffsets cdr18;
        for (int i = 0; i < 8; i++) { cdr18.offX[i] = 356.0f; cdr18.offY[i] = 0.0f; }
        issueDatabase[18] = cdr18;
    }

    if (issueDatabase.find(24) == issueDatabase.end()) {
        KsichtyOffsets cdr24;
        for (int i = 0; i < 8; i++) { cdr24.offX[i] = 400.0f; cdr24.offY[i] = 40.0f; }
        issueDatabase[24] = cdr24;
    }

    if (issueDatabase.find(34) == issueDatabase.end()) {
        KsichtyOffsets cdr34;
        for (int i = 0; i < 8; i++) { cdr34.offX[i] = 372.0f; cdr34.offY[i] = 20.0f; }
        issueDatabase[34] = cdr34;
    }

    // Fallback for uncalibrated issues
    if (issueDatabase.find(currentIssue) == issueDatabase.end()) {
        KsichtyOffsets unknownIssue;
        for (int i = 0; i < 8; i++) {
            unknownIssue.offX[i] = 400.0f;
            unknownIssue.offY[i] = 40.0f;
        }
        issueDatabase[currentIssue] = unknownIssue;
    }
}

float KsichtyModule::GetOffsetX(int cat) const {
    if (issueDatabase.count(currentIssue)) return issueDatabase.at(currentIssue).offX[cat];
    return 0.0f;
}
void KsichtyModule::SetOffsetX(int cat, float val) {
    issueDatabase[currentIssue].offX[cat] = val;
}
float KsichtyModule::GetOffsetY(int cat) const {
    if (issueDatabase.count(currentIssue)) return issueDatabase.at(currentIssue).offY[cat];
    return 0.0f;
}
void KsichtyModule::SetOffsetY(int cat, float val) {
    issueDatabase[currentIssue].offY[cat] = val;
}

// Decodes Ksichty configuration, initializes issue offsets, and loads base and part GFX banks.
void KsichtyModule::LoadMinigame(const std::string& romName, const std::filesystem::path& editRoot, const std::string& cdrIssue) {
    config = KsichtyDecoder::Decode(editRoot / romName, editRoot, cdrIssue);
    mainFrames.clear();
    partsFrames.clear();

    if (config.isKsichty) {
        currentIssue = 14;
        try {
            std::string cleanIssue = cdrIssue;
            cleanIssue.erase(std::remove_if(cleanIssue.begin(), cleanIssue.end(), ::isspace), cleanIssue.end());
            if (!cleanIssue.empty()) currentIssue = std::stoi(cleanIssue);
        }
        catch (...) {}

        InitializeDefaultOffsets();
        if (issueDatabase.find(currentIssue) == issueDatabase.end()) {
            issueDatabase[currentIssue] = KsichtyOffsets();
        }

        // Clamp out-of-range default sprite indices
        for (int i = 0; i < 8; i++) {
            int defVal = config.defsprites[i];
            if (config.numgfx[i] > 0 && defVal >= config.numgfx[i]) defVal = defVal % config.numgfx[i];
            else if (config.numgfx[i] == 0) defVal = -1;
            selectedParts[i] = defVal;
        }

        // Load primary GFX bank (main.gfx or ksichty2.gfx)
        if (config.gfxFiles.size() >= 1) {
            auto gfxPath = ResolveRomAssetPath(config.gfxFiles[0], editRoot);
            if (std::filesystem::exists(gfxPath)) {
                auto decodedFrames = GfxDecoder::DecodeInRAM(gfxPath.string());
                for (auto& img : decodedFrames) {
                    if (img.IsOk()) {
                        KsichtyLayer layer; layer.bitmap = wxBitmap(img);
                        if (img.HasOption("OffsetX")) layer.offsetX = img.GetOptionInt("OffsetX");
                        if (img.HasOption("OffsetY")) layer.offsetY = img.GetOptionInt("OffsetY");
                        mainFrames.push_back(layer);
                    }
                }
            }
        }

        // Load secondary parts GFX bank (casti.gfx), falling back to mainFrames if absent
        if (config.gfxFiles.size() >= 2) {
            auto gfxPath2 = ResolveRomAssetPath(config.gfxFiles[1], editRoot);
            if (std::filesystem::exists(gfxPath2)) {
                auto decodedFrames = GfxDecoder::DecodeInRAM(gfxPath2.string());
                for (auto& img : decodedFrames) {
                    if (img.IsOk()) {
                        KsichtyLayer layer; layer.bitmap = wxBitmap(img);
                        if (img.HasOption("OffsetX")) layer.offsetX = img.GetOptionInt("OffsetX");
                        if (img.HasOption("OffsetY")) layer.offsetY = img.GetOptionInt("OffsetY");
                        partsFrames.push_back(layer);
                    }
                }
            }
        }
        else {
            partsFrames = mainFrames;
        }
    }
}

// Composites the base backdrop and all 8 selected face parts in painter's order.
void KsichtyModule::Draw(wxGraphicsContext* gc) {
    if (!config.isKsichty) return;

    if (!mainFrames.empty() && mainFrames[0].bitmap.IsOk()) {
        gc->DrawBitmap(mainFrames[0].bitmap, 0, 0, mainFrames[0].bitmap.GetWidth(), mainFrames[0].bitmap.GetHeight());
    }

    KsichtyOffsets& activeOffsets = issueDatabase[currentIssue];
    const int renderOrder[8] = { 0, 4, 2, 3, 1, 6, 7, 5 };

    for (int i = 0; i < 8; i++) {
        int cat = renderOrder[i];
        int partIndex = selectedParts[cat];

        if (partIndex >= 0 && partIndex < config.numgfx[cat]) {
            int absoluteFrameIndex = config.startgfx[cat] + partIndex;
            const auto& targetBank = (cat == 0) ? mainFrames : partsFrames;

            if (absoluteFrameIndex >= 0 && absoluteFrameIndex < targetBank.size()) {
                const auto& layer = targetBank[absoluteFrameIndex];
                if (layer.bitmap.IsOk()) {
                    gc->DrawBitmap(layer.bitmap,
                        activeOffsets.offX[cat] + layer.offsetX,
                        activeOffsets.offY[cat] + layer.offsetY,
                        layer.bitmap.GetWidth(),
                        layer.bitmap.GetHeight()
                    );
                }
            }
        }
    }
}

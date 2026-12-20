#include "MiniPexeso.h"
#include "MinigameUtils.h"
#include "GfxDecoder.h"
#include <wx/brush.h>
#include <wx/pen.h>
#include <algorithm>

void PexesoModule::LoadMinigame(const std::string& romName, const std::filesystem::path& editRoot) {
    config = PexesoDecoder::Decode(romName, editRoot);
    selectedInspectorItem = "none";
    selectedVariant = "";
    selectedPairIndex = -1;

    if (!config.isPexeso || config.variants.empty()) return;

    std::string firstVar = !config.variantOrder.empty() ? config.variantOrder[0] : config.variants.begin()->first;
    SetVariant(firstVar, editRoot);
}

// Loads the background bitmap and card GFX sheet for the chosen Pexeso variant.
void PexesoModule::SetVariant(const std::string& variantName, const std::filesystem::path& editRoot) {
    selectedVariant = variantName;
    m_bgBmp = wxNullBitmap;
    m_cardBmps.clear();

    if (config.variants.find(variantName) == config.variants.end()) return;
    const auto& var = config.variants[variantName];

    auto huntFile = [&](const std::string& internalPath) -> std::string {
        if (internalPath.empty()) return "";
        auto resolved = ResolveRomAssetPath(internalPath, editRoot);
        if (std::filesystem::exists(resolved)) return resolved.string();

        std::string fname = std::filesystem::path(internalPath).filename().string();
        std::vector<std::string> subDirs = {
            "Edited\\pexeso", "Edited\\mpexeso", "Edited",
            "Exported-cdromek.res\\pexeso", "Exported-cdromek.res\\mpexeso",
            "Exported-cdromek.res", "pexeso", "mpexeso", ""
        };
        for (const auto& sd : subDirs) {
            std::filesystem::path p = sd.empty() ? editRoot / fname : editRoot / sd / fname;
            if (std::filesystem::exists(p)) return p.string();
        }
        return "";
        };

    std::string bgPath = huntFile(var.backGfx);
    if (!bgPath.empty()) {
        auto frames = GfxDecoder::DecodeInRAM(bgPath);
        if (var.backFrame >= 0 && var.backFrame < static_cast<int>(frames.size()) && frames[var.backFrame].IsOk()) {
            m_bgBmp = wxBitmap(frames[var.backFrame]);
        }
    }

    std::string cardsPath = huntFile(var.cardGfx);
    if (!cardsPath.empty()) {
        auto frames = GfxDecoder::DecodeInRAM(cardsPath);
        for (const auto& f : frames) {
            m_cardBmps.push_back(f.IsOk() ? wxBitmap(f) : wxNullBitmap);
        }
    }
}

// Renders the 4x4 or 6x6 card grid (faces or backs), pair badges (P#A/P#B), and selection highlight.
void PexesoModule::Draw(wxGraphicsContext* gc) {
    if (!config.isPexeso) return;
    if (config.variants.find(selectedVariant) == config.variants.end()) return;
    const auto& var = config.variants.at(selectedVariant);

    if (m_bgBmp.IsOk()) {
        gc->DrawBitmap(m_bgBmp, 0, 0, m_bgBmp.GetWidth(), m_bgBmp.GetHeight());
    }

    int cols = (var.pexsize == 0) ? 6 : 4;
    int rows = (var.pexsize == 0) ? 6 : 4;

    int cardW = 80, cardH = 80;
    for (const auto& b : m_cardBmps) {
        if (b.IsOk()) { cardW = b.GetWidth(); cardH = b.GetHeight(); break; }
    }

    int paddingX = 4;
    int paddingY = 4;
    float startX = ((800.0f - (cols * cardW + (cols - 1) * paddingX)) / 2.0f) + PexOffsetX;
    float startY = ((600.0f - (rows * cardH + (rows - 1) * paddingY)) / 2.0f) + PexOffsetY;

    struct CardSlot { int frame; int pairIdx; bool isEven; };
    std::vector<CardSlot> layout;
    size_t pairCount = std::min(var.gfxOdd.size(), var.gfxEven.size());
    for (size_t i = 0; i < pairCount; ++i) {
        layout.push_back({ var.gfxOdd[i], static_cast<int>(i), false });
        layout.push_back({ var.gfxEven[i], static_cast<int>(i), true });
    }

    int idx = 0;
    gc->SetFont(wxFont(8, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), *wxWHITE);

    for (int y = 0; y < rows; ++y) {
        for (int x = 0; x < cols; ++x) {
            float tx = startX + x * (cardW + paddingX);
            float ty = startY + y * (cardH + paddingY);

            int frameToDraw = var.cardBackFrame;
            int pairIdx = -1;
            bool isEven = false;

            if (idx < static_cast<int>(layout.size())) {
                pairIdx = layout[idx].pairIdx;
                isEven = layout[idx].isEven;
                if (!showBacks) {
                    if (var.pexsound == 1 && isEven && var.gfxSound >= 0) {
                        frameToDraw = var.gfxSound; // SoundPexeso: second card displays the sound icon
                    }
                    else {
                        frameToDraw = layout[idx].frame;
                    }
                }
            }
            idx++;

            if (frameToDraw >= 0 && frameToDraw < static_cast<int>(m_cardBmps.size()) && m_cardBmps[frameToDraw].IsOk()) {
                gc->DrawBitmap(m_cardBmps[frameToDraw], tx, ty, cardW, cardH);
            }
            else {
                gc->SetBrush(wxBrush(wxColour(90, 90, 90, 200)));
                gc->SetPen(wxPen(wxColour(180, 180, 180), 1));
                gc->DrawRectangle(tx, ty, cardW, cardH);
            }

            if (pairIdx >= 0) {
                bool isSel = (pairIdx == selectedPairIndex);
                if (isSel) {
                    gc->SetPen(wxPen(wxColour(255, 230, 0, 255), 3));
                    gc->SetBrush(*wxTRANSPARENT_BRUSH);
                    gc->DrawRectangle(tx, ty, cardW, cardH);
                }

                wxString badge = wxString::Format("P%d%s", pairIdx + 1, isEven ? "B" : "A");
                gc->SetBrush(wxBrush(isSel ? wxColour(200, 160, 0, 220) : wxColour(0, 0, 0, 170)));
                gc->SetPen(*wxTRANSPARENT_PEN);
                gc->DrawRectangle(tx + 2, ty + 2, 28, 14);
                gc->DrawText(badge, tx + 4, ty + 3);
            }
        }
    }
}

int PexesoModule::HitTestPair(float worldX, float worldY) const {
    if (!config.isPexeso || config.variants.find(selectedVariant) == config.variants.end()) return -1;
    const auto& var = config.variants.at(selectedVariant);

    int cols = (var.pexsize == 0) ? 6 : 4;
    int rows = (var.pexsize == 0) ? 6 : 4;
    int cardW = 80, cardH = 80;
    for (const auto& b : m_cardBmps) {
        if (b.IsOk()) { cardW = b.GetWidth(); cardH = b.GetHeight(); break; }
    }

    int paddingX = 4, paddingY = 4;
    float startX = ((800.0f - (cols * cardW + (cols - 1) * paddingX)) / 2.0f) + PexOffsetX;
    float startY = ((600.0f - (rows * cardH + (rows - 1) * paddingY)) / 2.0f) + PexOffsetY;

    int pairCount = static_cast<int>(std::min(var.gfxOdd.size(), var.gfxEven.size()));
    int idx = 0;
    for (int y = 0; y < rows; ++y) {
        for (int x = 0; x < cols; ++x) {
            float tx = startX + x * (cardW + paddingX);
            float ty = startY + y * (cardH + paddingY);
            if (worldX >= tx && worldX <= tx + cardW && worldY >= ty && worldY <= ty + cardH) {
                int pairIdx = idx / 2;
                return (pairIdx < pairCount) ? pairIdx : -1;
            }
            idx++;
        }
    }
    return -1;
}

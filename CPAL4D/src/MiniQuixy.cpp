#include "MiniQuixy.h"
#include "MinigameUtils.h"
#include "GfxDecoder.h"
#include <wx/brush.h>
#include <wx/pen.h>
#include <wx/font.h>

// Decodes Quixy level definitions and loads screens, background artwork, and optional block textures.
void QuixyModule::LoadMinigame(const std::string& romName, const std::filesystem::path& editRoot, const std::string& cdrIssue, const TxfScene* txfScene) {
    config = QuixyDecoder::Decode(editRoot / romName, editRoot, cdrIssue);
    m_txfScene = txfScene;
    screensGfx.clear();
    backsGfx.clear();
    texturesGfx.clear();

    if (config.isQuixy) {
        if (config.levels.count(config.startLevel)) selectedLevelIndex = config.startLevel;
        else if (!config.levels.empty()) selectedLevelIndex = config.levels.begin()->first;

        auto screensPath = ResolveRomAssetPath(romName + "\\screens.gfx", editRoot);
        if (std::filesystem::exists(screensPath)) {
            auto frames = GfxDecoder::DecodeInRAM(screensPath.string());
            for (const auto& f : frames) {
                if (f.IsOk()) screensGfx.push_back(wxBitmap(f));
            }
        }

        std::string backTarget = config.customBacksPath.empty() ? (romName + "\\backs.gfx") : config.customBacksPath;
        auto backsPath = ResolveRomAssetPath(backTarget, editRoot);
        if (std::filesystem::exists(backsPath)) {
            auto frames = GfxDecoder::DecodeInRAM(backsPath.string());
            for (const auto& f : frames) {
                if (f.IsOk()) backsGfx.push_back(wxBitmap(f));
            }
        }

        auto texturesPath = ResolveRomAssetPath(romName + "\\textures.gfx", editRoot);
        if (std::filesystem::exists(texturesPath)) {
            auto frames = GfxDecoder::DecodeInRAM(texturesPath.string());
            for (const auto& f : frames) {
                if (f.IsOk()) texturesGfx.push_back(wxBitmap(f));
            }
        }
    }
}

// Renders the UI frame, level artwork, TXF title banner, and obstacle blocks for the active level.
void QuixyModule::Draw(wxGraphicsContext* gc) {
    if (!config.isQuixy) return;

    if (config.levels.count(selectedLevelIndex)) {
        const QuixyLevel& lvl = config.levels.at(selectedLevelIndex);

        // Layer 1: UI frame
        if (!screensGfx.empty() && screensGfx[0].IsOk()) {
            gc->DrawBitmap(screensGfx[0], 0, 0, screensGfx[0].GetWidth(), screensGfx[0].GetHeight());
        }

        // Layer 2: Background artwork
        if (showBackground && lvl.back >= 0 && lvl.back < (int)backsGfx.size() && backsGfx[lvl.back].IsOk()) {
            gc->DrawBitmap(backsGfx[lvl.back], bgOffsetX, bgOffsetY, backsGfx[lvl.back].GetWidth(), backsGfx[lvl.back].GetHeight());
        }

        // Layer 3: TXF level title
        if (lvl.textId >= 0 && m_txfScene) {
            for (const auto& entry : m_txfScene->entries) {
                if (entry.id == lvl.textId) {
                    wxString txt = wxString::FromUTF8(entry.rawText.c_str());
                    if (txt.IsEmpty()) {
                        wxCSConv conv1250(wxFONTENCODING_CP1250);
                        txt = wxString(entry.rawText.c_str(), conv1250);
                    }

                    gc->SetFont(wxFont(14, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), wxColour(255, 255, 0));
                    double tW, tH;
                    gc->GetTextExtent(txt, &tW, &tH);

                    gc->SetBrush(wxBrush(wxColour(0, 0, 0, 180)));
                    gc->SetPen(*wxTRANSPARENT_PEN);
                    gc->DrawRectangle(15, 15, tW + 10, tH + 10);
                    gc->DrawText(txt, 20, 20);
                    break;
                }
            }
        }

        // Layer 4: Obstacle blocks (solid blue by default, or textured when blockRenderStyle > 0)
        if (showBlocks) {
            for (size_t i = 0; i < lvl.blocks.size(); ++i) {
                const auto& b = lvl.blocks[i];
                bool isSelected = (selectedInspectorItem == "qx_b_" + std::to_string(i));

                if (blockRenderStyle > 0 && (blockRenderStyle - 1) < texturesGfx.size() && texturesGfx[blockRenderStyle - 1].IsOk()) {
                    gc->DrawBitmap(texturesGfx[blockRenderStyle - 1], b.x, b.y, b.w, b.h);
                }
                else {
                    gc->SetBrush(wxBrush(wxColour(0, 0, 255, 255)));
                    gc->SetPen(*wxTRANSPARENT_PEN);
                    gc->DrawRectangle(b.x, b.y, b.w, b.h);
                }

                gc->SetBrush(*wxTRANSPARENT_BRUSH);
                gc->SetPen(wxPen(isSelected ? wxColour(255, 255, 0, 255) : wxColour(255, 255, 255, 255), isSelected ? 3 : 2, wxPENSTYLE_SOLID));
                gc->DrawRectangle(b.x, b.y, b.w, b.h);

                gc->SetFont(wxFont(10, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), *wxWHITE);
                wxString label = wxString::Format("Blok %d", (int)i);
                gc->DrawText(label, b.x + 6, b.y + 6);
                gc->SetFont(wxFont(10, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), *wxBLACK);
                gc->DrawText(label, b.x + 5, b.y + 5);
            }
        }
    }
}

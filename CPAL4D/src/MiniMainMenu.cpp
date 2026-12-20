#include "MiniMainMenu.h"
#include "MinigameUtils.h"
#include <wx/brush.h>
#include <wx/pen.h>
#include <algorithm>

// Decodes MainMenu configuration and caches icons.gfx and mbox.gfx (sampling the 9-slice fill color).
void MainMenuModule::LoadMinigame(const std::string& romName, const std::filesystem::path& editRoot, const std::string& cdrIssue) {
    config = MainMenuDecoder::Decode(editRoot / romName, editRoot, cdrIssue);

    if (!config.isMainMenu) return;

    auto loadGfxCached = [&](const std::string& name, std::vector<wxBitmap>& out, std::filesystem::path& cachedPath) {
        std::filesystem::path p = ResolveRomAssetPath(name, editRoot);
        if (!std::filesystem::exists(p)) p = editRoot / "Exported-cdromek.res" / name;
        if (!std::filesystem::exists(p)) p = editRoot / name;
        if (!std::filesystem::exists(p)) {
            out.clear();
            cachedPath.clear();
            return;
        }
        if (p == cachedPath && !out.empty()) return;

        out.clear();
        auto frames = GfxDecoder::DecodeInRAM(p.string());

        if (name == "mbox.gfx" && !frames.empty() && frames[0].IsOk()) {
            const wxImage& tl = frames[0];
            int sx = tl.GetWidth() - 1;
            int sy = tl.GetHeight() - 1;
            unsigned char a = tl.HasAlpha() ? tl.GetAlpha(sx, sy) : 255;
            m_mboxCenterColor = wxColour(tl.GetRed(sx, sy), tl.GetGreen(sx, sy), tl.GetBlue(sx, sy), a);
        }

        out.reserve(frames.size());
        for (const auto& frame : frames) {
            out.push_back(frame.IsOk() ? wxBitmap(frame) : wxNullBitmap);
        }
        cachedPath = p;
        };

    loadGfxCached("icons.gfx", m_iconsGfx, m_loadedIconsPath);
    loadGfxCached("mbox.gfx", m_mboxGfx, m_loadedMboxPath);
}

// Renders the 9-slice message box overlay and grid-positioned menu icons with TXF labels.
void MainMenuModule::Draw(wxGraphicsContext* gc, const TxfScene& txf) {
    if (!config.isMainMenu) return;

    int mult = config.gridMult > 0 ? config.gridMult : 100;

    // 1. 9-slice mbox.gfx with unified layer opacity across center and edges
    if (showMbox && m_mboxGfx.size() >= 8 && mboxAlpha > 0.01) {
        const wxBitmap& tl = m_mboxGfx[0];
        const wxBitmap& tr = m_mboxGfx[1];
        const wxBitmap& br = m_mboxGfx[2];
        const wxBitmap& bl = m_mboxGfx[3];
        const wxBitmap& topStr = m_mboxGfx[4];
        const wxBitmap& rgtStr = m_mboxGfx[5];
        const wxBitmap& botStr = m_mboxGfx[6];
        const wxBitmap& lftStr = m_mboxGfx[7];

        double wL = tl.IsOk() ? tl.GetWidth() : 53.0;
        double hT = tl.IsOk() ? tl.GetHeight() : 48.0;
        double wR = tr.IsOk() ? tr.GetWidth() : 50.0;
        double hB = bl.IsOk() ? bl.GetHeight() : 45.0;

        double boxW = std::max(wL + wR + 2.0, mboxW);
        double boxH = std::max(hT + hB + 2.0, mboxH);
        double innerW = boxW - wL - wR;
        double innerH = boxH - hT - hB;

        gc->BeginLayer(std::clamp(mboxAlpha, 0.0, 1.0));

        gc->SetBrush(wxBrush(m_mboxCenterColor));
        gc->SetPen(*wxTRANSPARENT_PEN);
        gc->DrawRectangle(mboxX + wL, mboxY + hT, innerW, innerH);

        if (topStr.IsOk()) gc->DrawBitmap(topStr, mboxX + wL, mboxY, innerW, hT);
        if (rgtStr.IsOk()) gc->DrawBitmap(rgtStr, mboxX + boxW - wR, mboxY + hT, wR, innerH);
        if (botStr.IsOk()) gc->DrawBitmap(botStr, mboxX + wL, mboxY + boxH - hB, innerW, hB);
        if (lftStr.IsOk()) gc->DrawBitmap(lftStr, mboxX, mboxY + hT, wL, innerH);

        if (tl.IsOk()) gc->DrawBitmap(tl, mboxX, mboxY, wL, hT);
        if (tr.IsOk()) gc->DrawBitmap(tr, mboxX + boxW - wR, mboxY, wR, hT);
        if (br.IsOk()) gc->DrawBitmap(br, mboxX + boxW - wR, mboxY + boxH - hB, wR, hB);
        if (bl.IsOk()) gc->DrawBitmap(bl, mboxX, mboxY + boxH - hB, wL, hB);

        gc->EndLayer();
    }

    // 2. Menu icons and TXF-resolved labels
    for (const auto& [id, icon] : config.icons) {
        double drawX = (icon.xPos * mult) + (145 - mult);
        double drawY = (icon.yPos * mult) + (125 - mult);

        if (icon.gfxFrame >= 0 && icon.gfxFrame < static_cast<int>(m_iconsGfx.size())) {
            const wxBitmap& bmp = m_iconsGfx[icon.gfxFrame];
            if (bmp.IsOk()) {
                gc->DrawBitmap(bmp, drawX, drawY, bmp.GetWidth(), bmp.GetHeight());
            }
        }

        wxString labelText = "Neznámý text";
        if (icon.textId >= 0) {
            for (const auto& entry : txf.entries) {
                if (entry.id == icon.textId) {
                    if (txf.isV42) {
                        labelText = wxString::FromUTF8(entry.rawText.c_str());
                    }
                    else {
                        wxCSConv conv1250(wxFONTENCODING_CP1250);
                        labelText = wxString(entry.rawText.c_str(), conv1250);
                        if (labelText.IsEmpty()) labelText = wxString::From8BitData(entry.rawText.c_str());
                    }
                    labelText.Replace("\n", " ");
                    labelText.Replace("\r", "");
                    break;
                }
            }
        }

        gc->SetFont(wxFont(10, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), *wxWHITE);
        double tW, tH;
        gc->GetTextExtent(labelText, &tW, &tH);

        double textX = drawX + 50 - (tW / 2);
        double textY = (mult == 50) ? (drawY + 65) : (drawY + 90);

        gc->SetBrush(wxBrush(wxColour(0, 0, 0, 180)));
        gc->SetPen(*wxTRANSPARENT_PEN);
        gc->DrawRectangle(textX - 2, textY - 2, tW + 4, tH + 4);
        gc->DrawText(labelText, textX, textY);

        if (selectedInspectorItem == "icon_" + std::to_string(id)) {
            gc->SetPen(wxPen(wxColour(255, 255, 0), 4, wxPENSTYLE_DOT));
            gc->SetBrush(*wxTRANSPARENT_BRUSH);
            gc->DrawRectangle(drawX - 5, drawY - 5, 110, 110);
        }
    }
}

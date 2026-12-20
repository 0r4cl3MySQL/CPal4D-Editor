#include "MiniGratulace.h"
#include "GfxDecoder.h"
#include "MinigameUtils.h"
#include <wx/brush.h>
#include <wx/pen.h>
#include <algorithm>

// Decodes Gratulace config, caches icons/mbox GFX sheets (sampling the 9-slice fill color),
// and locates the congratulation screen background.
void GratulaceModule::LoadMinigame(const std::string& romName, const std::filesystem::path& editRoot, const std::string& cdrIssue) {
    config = GratulaceDecoder::Decode(editRoot / romName, editRoot, cdrIssue);
    if (!config.isGratulace) return;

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
            // Sample the inner corner pixel of the top-left frame as the solid center fill color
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

    std::vector<std::string> bgCandidates = {
        romName + "/" + romName + ".gfx",
        "gratulace/gratulace.gfx",
        romName + ".gfx",
        "gratulace/back.gfx"
    };

    std::filesystem::path foundBg;
    for (const auto& rel : bgCandidates) {
        std::filesystem::path p = ResolveRomAssetPath(rel, editRoot);
        if (!std::filesystem::exists(p)) p = editRoot / "Exported-cdromek.res" / rel;
        if (!std::filesystem::exists(p)) p = editRoot / rel;
        if (std::filesystem::exists(p)) {
            foundBg = p;
            break;
        }
    }

    if (foundBg.empty()) {
        m_bgBmp = wxNullBitmap;
        m_loadedBgPath.clear();
    }
    else if (foundBg != m_loadedBgPath || !m_bgBmp.IsOk()) {
        auto bgFrames = GfxDecoder::DecodeInRAM(foundBg.string());
        m_bgBmp = (!bgFrames.empty() && bgFrames[0].IsOk()) ? wxBitmap(bgFrames[0]) : wxNullBitmap;
        m_loadedBgPath = foundBg;
    }
}

// Renders the 9-slice message box, 6-player scoreboard row guides, and minigame icon column headers.
void GratulaceModule::Draw(wxGraphicsContext* gc) {
    if (!config.isGratulace) return;

    // 1. 9-slice mbox.gfx backdrop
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

    int numIcons = static_cast<int>(config.cols.size());
    if (numIcons == 0) return;

    // 2. Column headers (minigame icons) and 6-player placeholder rows
    double nameColW = 110.0;
    double tableLeft = mboxX + 35.0;
    double iconsAreaW = (mboxW - 70.0) - nameColW;
    double cellW = std::min(80.0, iconsAreaW / numIcons);
    double startX = tableLeft + nameColW;
    double startY = mboxY + 25.0;
    double rowsTop = startY + 95.0;
    double rowH = 54.0;

    gc->SetFont(wxFont(10, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), wxColour(220, 220, 220, 180));
    for (int r = 0; r < 6; ++r) {
        double ry = rowsTop + r * rowH;
        gc->SetPen(wxPen(wxColour(255, 255, 255, 35), 1));
        gc->StrokeLine(tableLeft, ry, startX + numIcons * cellW, ry);
        gc->DrawText(wxString::Format(L"Hráč %d", r + 1), tableLeft + 6, ry + 16);
    }

    int i = 0;
    for (const auto& [id, col] : config.cols) {
        double drawX = startX + (i * cellW);
        double drawY = startY;

        if (selectedInspectorItem == "col_" + std::to_string(id)) {
            gc->SetPen(wxPen(wxColour(255, 255, 0), 3, wxPENSTYLE_DOT));
            gc->SetBrush(wxBrush(wxColour(255, 255, 0, 40)));
            gc->DrawRectangle(drawX, drawY - 6, cellW, (rowsTop - drawY) + 6 * rowH);
        }

        if (col.gfxFrame >= 0 && col.gfxFrame < static_cast<int>(m_iconsGfx.size())) {
            const wxBitmap& bmp = m_iconsGfx[col.gfxFrame];
            if (bmp.IsOk()) {
                double scale = std::min(1.0, (cellW - 6.0) / std::max(1, bmp.GetWidth()));
                double dw = bmp.GetWidth() * scale;
                double dh = bmp.GetHeight() * scale;
                double cx = drawX + (cellW - dw) / 2.0;
                gc->DrawBitmap(bmp, cx, drawY, dw, dh);
            }
        }

        wxString label = wxString(col.area.c_str());
        gc->SetFont(wxFont(8, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), *wxWHITE);
        double tW, tH;
        gc->GetTextExtent(label, &tW, &tH);
        double tx = drawX + (cellW / 2.0) - (tW / 2.0);
        double ty = drawY + 68.0;

        gc->SetBrush(wxBrush(wxColour(0, 0, 0, 180)));
        gc->SetPen(*wxTRANSPARENT_PEN);
        gc->DrawRectangle(tx - 2, ty - 2, tW + 4, tH + 4);
        gc->DrawText(label, tx, ty);

        i++;
    }
}

void GratulaceModule::DrawBackground(wxGraphicsContext* gc) const {
    if (m_bgBmp.IsOk()) {
        gc->DrawBitmap(m_bgBmp, 0, 0, m_bgBmp.GetWidth(), m_bgBmp.GetHeight());
    }
}
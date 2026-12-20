#include "MiniKrizovka.h"
#include "GfxDecoder.h"
#include "MinigameUtils.h"
#include <wx/brush.h>
#include <wx/pen.h>

#ifdef __WXMSW__
#include <wx/msw/wrapwin.h>
#endif

// Converts a Unicode string to uppercase with proper Czech diacritics handling on Windows.
static wxString ToUpperUnicode(const wxString& s) {
#ifdef __WXMSW__
    std::wstring ws = s.ToStdWstring();
    if (!ws.empty()) {
        ::CharUpperBuffW(ws.data(), static_cast<DWORD>(ws.size()));
    }
    return wxString(ws);
#else
    return s.Upper();
#endif
}

void KrizovkaModule::LoadMinigame(const std::string& romName, const std::filesystem::path& editRoot, const std::string& cdrIssue) {
    config = KrizovkaDecoder::Decode(editRoot / romName, editRoot, cdrIssue);

    if (config.isKrizovka && !config.levelNames.empty()) {
        selectedLevel = config.levelNames[0];
        LoadLevelGfx(editRoot);
    }
}

// Decodes the clue icon sheet and cell tile sheet (fields.gfx) for the active crossword level.
void KrizovkaModule::LoadLevelGfx(const std::filesystem::path& editRoot) {
    m_iconsGfx.clear();
    m_iconImages.clear();
    m_fieldsGfx.clear();

    if (config.levels.count(selectedLevel)) {
        std::string gfxRelPath = config.levels[selectedLevel].iconGfx;
        std::filesystem::path fullGfxPath = ResolveRomAssetPath(gfxRelPath, editRoot);

        if (std::filesystem::exists(fullGfxPath)) {
            auto frames = GfxDecoder::DecodeInRAM(fullGfxPath.string());
            for (const auto& frame : frames) {
                m_iconImages.push_back(frame);
                m_iconsGfx.push_back(frame.IsOk() ? wxBitmap(frame) : wxNullBitmap);
            }
        }

        std::filesystem::path fieldsPath = ResolveRomAssetPath("krizovka/fields.gfx", editRoot);
        if (std::filesystem::exists(fieldsPath)) {
            auto frames = GfxDecoder::DecodeInRAM(fieldsPath.string());
            for (const auto& frame : frames) {
                if (frame.IsOk()) m_fieldsGfx.push_back(wxBitmap(frame));
                else m_fieldsGfx.push_back(wxNullBitmap);
            }
        }
    }
}

// Renders the crossword rows aligned on the solution column, with clue icons and uppercase TXF letters.
void KrizovkaModule::Draw(wxGraphicsContext* gc, const TxfScene& txf) {
    if (!config.isKrizovka || !config.levels.count(selectedLevel)) return;

    const auto& lvl = config.levels.at(selectedLevel);

    auto getTxfText = [&](int id) -> wxString {
        for (const auto& entry : txf.entries) {
            if (entry.id == id) {
                wxString res = txf.isV42 ? wxString::FromUTF8(entry.rawText.c_str()) : wxString(entry.rawText.c_str(), wxCSConv(wxFONTENCODING_CP1250));
                if (res.IsEmpty()) res = wxString::From8BitData(entry.rawText.c_str());
                res.Replace("\n", " "); res.Replace("\r", "");
                return res;
            }
        }
        return "";
        };

    int maxPlace = 0;
    for (int p : lvl.places) {
        if (p > maxPlace) maxPlace = p;
    }

    double boxSize = 40.0;
    if (!m_fieldsGfx.empty() && m_fieldsGfx[0].IsOk()) {
        boxSize = m_fieldsGfx[0].GetWidth();
    }

    double baseX = 200.0;
    double currentY = 150.0;
    double paddingY = 2.0;

    size_t count = lvl.texts.size();
    for (size_t i = 0; i < count; ++i) {
        int textId = i < lvl.texts.size() ? lvl.texts[i] : -1;
        int iconIdx = i < lvl.icons.size() ? lvl.icons[i] : -1;
        int placeVal = i < lvl.places.size() ? lvl.places[i] : 0;

        wxString wordText = ToUpperUnicode(getTxfText(textId));
        double rowStartX = baseX + (maxPlace - placeVal) * boxSize;

        bool isSel = (selectedInspectorItem == "kr_" + std::to_string(i)) || (static_cast<int>(i) == selectedWordIndex);
        if (isSel) {
            gc->SetPen(wxPen(wxColour(0, 230, 255), 2, wxPENSTYLE_SOLID));
            gc->SetBrush(wxBrush(wxColour(0, 230, 255, 40)));
            double wCount = std::max<size_t>(1, wordText.Length());
            gc->DrawRectangle(rowStartX - boxSize - 6, currentY - 4, (wCount + 1) * boxSize + 12, boxSize + 8);
        }

        if (wordText.IsEmpty()) {
            gc->SetBrush(wxBrush(wxColour(180, 35, 35, 210)));
            gc->SetPen(wxPen(wxColour(255, 110, 110), 1));
            gc->DrawRoundedRectangle(rowStartX, currentY + 4, 150, boxSize - 8, 4);
            gc->SetFont(wxFont(9, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), *wxWHITE);
            gc->DrawText(wxString::Format("CHYBI TXF #%d", textId), rowStartX + 8, currentY + 12);
        }

        // Clue icon to the left of the first letter
        if (iconIdx >= 0 && iconIdx < m_iconsGfx.size()) {
            const wxBitmap& bmp = m_iconsGfx[iconIdx];
            if (bmp.IsOk()) {
                gc->DrawBitmap(bmp, rowStartX - boxSize, currentY, bmp.GetWidth(), bmp.GetHeight());
            }
        }

        gc->SetFont(wxFont(16, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD), wxColour(30, 30, 30));

        for (size_t j = 0; j < wordText.Length(); ++j) {
            double cellX = rowStartX + j * boxSize;

            // Frame 1 = solution column cell, Frame 0 = standard letter cell
            int fieldIdx = (j == placeVal) ? 1 : 0;

            if (fieldIdx < m_fieldsGfx.size() && m_fieldsGfx[fieldIdx].IsOk()) {
                gc->DrawBitmap(m_fieldsGfx[fieldIdx], cellX, currentY, boxSize, boxSize);
            }
            else {
                gc->SetBrush(wxBrush(j == placeVal ? wxColour(255, 200, 200) : wxColour(255, 255, 255)));
                gc->SetPen(wxPen(wxColour(0, 0, 0), 1));
                gc->DrawRectangle(cellX, currentY, boxSize, boxSize);
            }

            wxString charStr = wordText.Mid(j, 1);
            double textW, textH;
            gc->GetTextExtent(charStr, &textW, &textH);
            gc->DrawText(charStr, cellX + (boxSize - textW) / 2.0, currentY + (boxSize - textH) / 2.0);
        }

        currentY += boxSize + paddingY;
    }
}

int KrizovkaModule::HitTestWord(float worldX, float worldY, const TxfScene& txf) const {
    if (!config.isKrizovka || !config.levels.count(selectedLevel)) return -1;
    const auto& lvl = config.levels.at(selectedLevel);

    int maxPlace = 0;
    for (int p : lvl.places) if (p > maxPlace) maxPlace = p;

    double boxSize = (!m_fieldsGfx.empty() && m_fieldsGfx[0].IsOk()) ? m_fieldsGfx[0].GetWidth() : 40.0;
    double baseX = 200.0;
    double currentY = 150.0;
    double paddingY = 2.0;

    for (size_t i = 0; i < lvl.texts.size(); ++i) {
        int textId = lvl.texts[i];
        int placeVal = (i < lvl.places.size()) ? lvl.places[i] : 0;

        size_t len = 4;
        for (const auto& entry : txf.entries) {
            if (entry.id == textId) {
                wxString res = txf.isV42 ? wxString::FromUTF8(entry.rawText.c_str()) : wxString(entry.rawText.c_str(), wxCSConv(wxFONTENCODING_CP1250));
                len = std::max<size_t>(1, res.Length());
                break;
            }
        }

        double rowStartX = baseX + (maxPlace - placeVal) * boxSize;
        double left = rowStartX - boxSize;
        double right = rowStartX + len * boxSize;
        if (worldX >= left && worldX <= right && worldY >= currentY && worldY <= currentY + boxSize) {
            return static_cast<int>(i);
        }
        currentY += boxSize + paddingY;
    }
    return -1;
}

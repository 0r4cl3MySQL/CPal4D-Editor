#include "MiniPoems.h"
#include <wx/log.h>
#include <wx/brush.h>
#include <wx/pen.h>
#include <wx/font.h>

void PoemsModule::LoadMinigame(const std::string& romName, const std::filesystem::path& editRoot) {
    config = PoemsDecoder::Decode(romName, editRoot);
    selectedInspectorItem = "none";
}

// Looks up a TXF entry by ID, preserving line breaks so poem verses wrap properly.
wxString PoemsModule::GetTextFromTxf(int id, const TxfScene& txfScene) {
    for (const auto& entry : txfScene.entries) {
        if (entry.id == id) {
            if (txfScene.isV42) {
                return wxString::FromUTF8(entry.rawText.c_str());
            }
            else {
                wxCSConv conv1250(wxFONTENCODING_CP1250);
                wxString s(entry.rawText.c_str(), conv1250);
                if (s.IsEmpty()) s = wxString::From8BitData(entry.rawText.c_str());
                return s;
            }
        }
    }
    return wxString::Format("[ID: %d NENALEZENO]", id);
}

// Renders the selected poem's verses and the 5x4 word bank grid (highlighting the matching word in green).
void PoemsModule::Draw(wxGraphicsContext* gc, const TxfScene& txfScene) {
    if (!config.isPoems) return;

    if (config.poemIds.empty() || selectedPoemIndex < 0 || selectedPoemIndex >= config.poemIds.size()) {
        return;
    }

    auto drawShadowText = [&](const wxString& text, float x, float y, wxFont font, wxColour color) {
        gc->SetFont(font, wxColour(0, 0, 0, 200));
        gc->DrawText(text, x + 2, y + 2);
        gc->SetFont(font, color);
        gc->DrawText(text, x, y);
        };

    // 1. Selected poem text at original engine coordinates (104, 165)
    float startX = 104.0f;
    float startY = 165.0f;

    int currentPoemId = config.poemIds[selectedPoemIndex];
    wxString poemText = GetTextFromTxf(currentPoemId, txfScene);
    wxArrayString lines = wxSplit(poemText, '\n');

    wxFont titleFont(18, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD);
    drawShadowText(wxString::Format("Básnička %d (TXF ID: %d)", selectedPoemIndex + 1, currentPoemId), startX, startY - 45.0f, titleFont, *wxWHITE);

    wxFont poemFont(18, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_NORMAL);

    float yPos = startY;
    for (size_t i = 0; i < lines.GetCount(); i++) {
        wxString cleanLine = lines[i];
        cleanLine.Replace("\r", "");
        drawShadowText(cleanLine, startX, yPos, poemFont, wxColour(220, 220, 220));
        yPos += 30.0f;
    }

    // 2. Word bank grid (up to 20 words in 5 columns)
    int correctWordId = -1;
    if (selectedPoemIndex >= 0 && selectedPoemIndex < config.wordIds.size()) {
        correctWordId = config.wordIds[selectedPoemIndex];
    }

    wxFont wordFont(12, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD);

    float cellWidth = 110.0f;
    float gridStartX = 306.0f + PoemOffsetX;
    float baseGridY = 443.0f + PoemOffsetY;

    size_t maxWords = std::min<size_t>(config.wordIds.size(), 20);
    for (size_t i = 0; i < maxWords; i++) {
        int id = config.wordIds[i];
        wxString text = GetTextFromTxf(id, txfScene);
        text.Replace("\n", ""); text.Replace("\r", "");

        wxString label = wxString::Format("[%s]", text);

        gc->SetFont(wordFont, *wxWHITE);
        double w, h;
        gc->GetTextExtent(label, &w, &h);

        float cellX = gridStartX + (i % 5) * cellWidth;
        float ty = baseGridY + (i / 5) * 43.0f;
        float tx = cellX + (cellWidth / 2.0f) - (w / 2.0f);

        wxColour wordColor = (id == correctWordId) ? wxColour(50, 255, 50) : wxColour(255, 80, 80);
        drawShadowText(label, tx, ty, wordFont, wordColor);
    }
}

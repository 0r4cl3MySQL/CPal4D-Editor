#include "MiniMath.h"
#include <wx/pen.h>
#include <wx/brush.h>
#include <wx/font.h>
#include <wx/colour.h>

// Decodes Math exercise definitions from the project workspace.
void MathModule::LoadMinigame(const std::string& romName, const std::filesystem::path& editRoot, const std::string& cdrIssue) {
    config = MathDecoder::Decode(editRoot / romName, editRoot, cdrIssue);
    selectedExerciseIndex = 0;
}

// Renders the active math equation and highlights the correct answer cell on the 20-number grid.
void MathModule::Draw(wxGraphicsContext* gc) {
    if (!config.isMath || config.exercises.empty()) return;

    auto drawShadowText = [&](const wxString& text, float x, float y, const wxFont& font, const wxColour& color, bool center) {
        double w, h;
        gc->SetFont(font, color);
        gc->GetTextExtent(text, &w, &h);

        float drawX = center ? x - (w / 2.0f) : x;
        float drawY = center ? y - (h / 2.0f) : y;

        gc->SetFont(font, wxColour(0, 0, 0, 180));
        gc->DrawText(text, drawX + 3, drawY + 3);
        gc->SetFont(font, color);
        gc->DrawText(text, drawX, drawY);
        };

    const auto& ex = config.exercises[selectedExerciseIndex];

    // 1. Active equation
    wxFont eqFont(36, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_BOLD);
    wxString eqText = wxString::Format("%s = ?", ex.equation.c_str());
    drawShadowText(eqText, 200.0f, 150.0f, eqFont, wxColour(255, 255, 255), true);

    // 2. Highlight box over the correct answer position (numbers are pre-rendered in the background)
    float gridStartX = 280.0f;
    float gridStartY = 450.0f;
    float gridSpacingX = 55.0f;
    float gridSpacingY = 60.0f;
    int gridCols = 10;
    float boxSize = 40.0f;

    for (int i = 1; i <= 20; i++) {
        if (i != ex.answer) continue;

        int col = (i - 1) % gridCols;
        int row = (i - 1) / gridCols;

        float bx = gridStartX + (col * gridSpacingX);
        float by = gridStartY + (row * gridSpacingY);

        gc->SetPen(wxPen(wxColour(50, 255, 50, 255), 4));
        gc->SetBrush(wxBrush(wxColour(50, 255, 50, 60)));
        gc->DrawRectangle(bx - (boxSize / 2.0f), by - (boxSize / 2.0f), boxSize, boxSize);
    }
}

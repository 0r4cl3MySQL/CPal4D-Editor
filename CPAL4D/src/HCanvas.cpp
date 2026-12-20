#include "HCanvas.h"
#include <wx/sizer.h>

// Initializes a dark-mode wxStyledTextCtrl configured with C/C++ syntax highlighting and line numbers.
HCanvas::HCanvas(wxWindow* parent)
    : wxPanel(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxFULL_REPAINT_ON_RESIZE)
{
    SetDoubleBuffered(true);
    wxBoxSizer* sizer = new wxBoxSizer(wxVERTICAL);

    m_textCtrl = new wxStyledTextCtrl(this, wxID_ANY);
    wxFont font(11, wxFONTFAMILY_TELETYPE, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_NORMAL);
    m_textCtrl->StyleSetFont(wxSTC_STYLE_DEFAULT, font);
    m_textCtrl->StyleSetBackground(wxSTC_STYLE_DEFAULT, wxColour(30, 30, 32));
    m_textCtrl->StyleSetForeground(wxSTC_STYLE_DEFAULT, wxColour(220, 220, 220));
    m_textCtrl->StyleClearAll();

    // Configure C/C++ lexer token colors
    m_textCtrl->SetLexer(wxSTC_LEX_CPP);
    m_textCtrl->StyleSetForeground(wxSTC_C_COMMENT, wxColour(106, 153, 85));
    m_textCtrl->StyleSetForeground(wxSTC_C_COMMENTLINE, wxColour(106, 153, 85));
    m_textCtrl->StyleSetForeground(wxSTC_C_PREPROCESSOR, wxColour(197, 134, 192));
    m_textCtrl->StyleSetForeground(wxSTC_C_NUMBER, wxColour(181, 206, 168));
    m_textCtrl->StyleSetForeground(wxSTC_C_STRING, wxColour(206, 145, 120));
    m_textCtrl->StyleSetForeground(wxSTC_C_WORD, wxColour(86, 156, 214));

    // Configure selection highlight and left line-number gutter
    m_textCtrl->SetSelBackground(true, wxColour(60, 60, 80));
    m_textCtrl->SetMarginType(0, wxSTC_MARGIN_NUMBER);
    m_textCtrl->SetMarginWidth(0, 45);
    m_textCtrl->StyleSetBackground(wxSTC_STYLE_LINENUMBER, wxColour(40, 40, 45));
    m_textCtrl->StyleSetForeground(wxSTC_STYLE_LINENUMBER, wxColour(120, 120, 120));

    // Start locked in read-only mode with the caret hidden
    m_textCtrl->SetBufferedDraw(true);
    m_textCtrl->SetReadOnly(true);
    m_textCtrl->SetCaretWidth(0);

    m_textCtrl->Bind(wxEVT_STC_CHANGE, &HCanvas::OnTextChanged, this);

    sizer->Add(m_textCtrl, 1, wxEXPAND | wxALL, 0);
    SetSizer(sizer);
}

// Temporarily unlocks the control to clear all text, then restores read-only state.
void HCanvas::ClearCanvas() {
    m_textCtrl->SetReadOnly(false);
    m_textCtrl->ClearAll();
    m_textCtrl->SetReadOnly(true);
    m_scene = HScene();
    m_isDirty = false;
}

// Loads decoded header text into the editor, clears the Scintilla undo buffer, and locks it read-only.
void HCanvas::LoadHScene(const HScene& scene) {
    ClearCanvas();
    m_scene = scene;

    m_textCtrl->Freeze();
    m_textCtrl->SetReadOnly(false);
    m_textCtrl->SetText(wxString::FromUTF8(scene.content.c_str()));
    m_textCtrl->EmptyUndoBuffer();
    m_textCtrl->SetReadOnly(true);
    m_textCtrl->Thaw();

    m_isDirty = false;
}

wxString HCanvas::GetText() const { return m_textCtrl->GetText(); }

// Marks the canvas dirty only when edits occur while unlocked in Edit Mode.
void HCanvas::OnTextChanged(wxStyledTextEvent& event) {
    if (!m_textCtrl->GetReadOnly()) m_isDirty = true;
    event.Skip();
}

void HCanvas::SetEditMode(bool editable) {
    m_textCtrl->SetReadOnly(!editable);
    m_textCtrl->SetCaretWidth(editable ? 1 : 0);
    if (editable) m_textCtrl->SetCaretForeground(*wxWHITE);
}

bool HCanvas::IsEditMode() const { return !m_textCtrl->GetReadOnly(); }
bool HCanvas::HasUnsavedChanges() const { return m_isDirty; }
void HCanvas::MarkSaved() { m_isDirty = false; }
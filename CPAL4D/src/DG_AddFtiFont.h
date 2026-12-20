#pragma once

#include <wx/artprov.h>
#include <wx/xrc/xmlres.h>
#include <wx/intl.h>
#include <wx/font.h>
#include <wx/fontpicker.h>
#include <wx/gdicmn.h>
#include <wx/colour.h>
#include <wx/settings.h>
#include <wx/string.h>
#include <wx/sizer.h>
#include <wx/statbox.h>
#include <wx/stattext.h>
#include <wx/spinctrl.h>
#include <wx/statline.h>
#include <wx/choice.h>
#include <wx/textctrl.h>
#include <wx/checkbox.h>
#include <wx/button.h>
#include <wx/bitmap.h>
#include <wx/image.h>
#include <wx/icon.h>
#include <wx/panel.h>
#include <wx/dialog.h>

///////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
/// Class DG_AddFtiFont
///////////////////////////////////////////////////////////////////////////////
class DG_AddFtiFont : public wxDialog
{
private:

protected:
	enum
	{
		wxID_DGADDFTIFONT = 6550,
		wxID_WPMAINPANEL,
		wxID_VSBAUTOSELECTSIZER,
		wxID_FNTPAUTOFONTPICKER,
		wxID_VSBFONTSIZER,
		wxID_TXTFONTID,
		wxID_SPNCTRLFONTID,
		wxID_SPLITTERFONTIDCHARSET,
		wxID_TXTCHARSETTITLE,
		wxID_CHCCHARSET,
		wxID_SPLITTERCHARSETFONTNAME,
		wxID_TXTFONTNAME,
		wxID_TXTCTRLFONTNAME,
		wxID_SPLITTERFONTNAMEHEIGHT,
		wxID_TXTFONTHEIGHT,
		wxID_SPNCTRLFONTHEIGHT,
		wxID_SPLITTERFONTHEIGHTWIDTH,
		wxID_TXTFONTWIDTH,
		wxID_SPNCTRLFONTWIDTH,
		wxID_SPLITTERFONTWIDTHTHICKNESS,
		wxID_TXTFONTTHICKNESS,
		wxID_CHCFONTTHICKNESS,
		wxID_HSBFONTSTYLESIZER,
		wxID_TXTITALIC,
		wxID_CHCBITALIC,
		wxID_SPLITTERITALICUNDERLINE,
		wxID_TXTUNDERLINE,
		wxID_CHCBUNDERLINE,
		wxID_SPLITTERUNDERLINECROSS,
		wxID_TXTCROSS,
		wxID_CHCBCROSS,
		wxID_BTNCREATE,
		wxID_SPLITTERCREATECLOSE,
	};

	wxPanel* WP_MainPanel;
	wxFontPickerCtrl* FntP_AutoFontPicker;
	wxStaticText* Txt_FontId;
	wxSpinCtrl* SpnCtrl_FontId;
	wxStaticLine* SplitterFontIdCharset;
	wxStaticText* Txt_CharSetTitle;
	wxChoice* ChC_CharSet;
	wxStaticLine* SplitterCharSetFontName;
	wxStaticText* Txt_FontName;
	wxTextCtrl* TxtCtrl_FontName;
	wxStaticLine* SplitterFontNameHeight;
	wxStaticText* Txt_FontHeight;
	wxSpinCtrl* SpnCtrl_FontHeight;
	wxStaticLine* SplitterFontHeightWidth;
	wxStaticText* Txt_FontWidth;
	wxSpinCtrl* SpnCtrl_FontWidth;
	wxStaticLine* SplitterFontWidthThickness;
	wxStaticText* Txt_FontThickness;
	wxChoice* ChC_FontThickness;
	wxStaticText* Txt_Italic;
	wxCheckBox* ChcB_Italic;
	wxStaticLine* SplitterItalicUnderline;
	wxStaticText* Txt_Underline;
	wxCheckBox* ChcB_Underline;
	wxStaticLine* SplitterUnderlineCross;
	wxStaticText* Txt_Cross;
	wxCheckBox* ChcB_Cross;
	wxButton* Btn_Create;
	wxStaticLine* SplitterCreateClose;
	wxButton* Btn_Close;

public:

	DG_AddFtiFont(wxWindow* parent, wxWindowID id = wxID_DGADDFTIFONT, const wxString& title = _("Přidat nový font do Fti"), const wxPoint& pos = wxDefaultPosition, const wxSize& size = wxSize(340, 470), long style = wxDEFAULT_DIALOG_STYLE);

	~DG_AddFtiFont();

};
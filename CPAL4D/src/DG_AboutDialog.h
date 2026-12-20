#pragma once

#include <wx/artprov.h>
#include <wx/xrc/xmlres.h>
#include <wx/intl.h>
#include <wx/bitmap.h>
#include <wx/image.h>
#include <wx/icon.h>
#include <wx/statbmp.h>
#include <wx/gdicmn.h>
#include <wx/font.h>
#include <wx/colour.h>
#include <wx/settings.h>
#include <wx/string.h>
#include <wx/richtext/richtextctrl.h>
#include <wx/statline.h>
#include <wx/button.h>
#include <wx/sizer.h>
#include <wx/panel.h>
#include <wx/dialog.h>


///////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
/// Class DG_About
///////////////////////////////////////////////////////////////////////////////
class DG_About : public wxDialog
{
private:

protected:
	enum
	{
		wxID_DGABOUT = 9150,
		wxID_WPMAINPANEL,
		wxID_BMPICON,
		wxID_RCHTXTABOUT,
		wxID_SPLITTERABOUTLICENSES,
		wxID_BTNLICENSES,
	};

	wxPanel* WP_MainPanel;
	wxStaticBitmap* Bmp_Icon;
	wxRichTextCtrl* RchTxt_About;
	wxStaticLine* Splitter_AboutLicenses;
	wxButton* Btn_Licenses;

public:

	DG_About(wxWindow* parent, wxWindowID id = wxID_DGABOUT, const wxString& title = _("O aplikaci"), const wxPoint& pos = wxDefaultPosition, const wxSize& size = wxSize(400, 660), long style = wxDEFAULT_DIALOG_STYLE);

	~DG_About();

};
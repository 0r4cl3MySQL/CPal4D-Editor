#pragma once

#include <wx/artprov.h>
#include <wx/xrc/xmlres.h>
#include <wx/intl.h>
#include <wx/string.h>
#include <wx/listbox.h>
#include <wx/gdicmn.h>
#include <wx/font.h>
#include <wx/colour.h>
#include <wx/settings.h>
#include <wx/statline.h>
#include <wx/stattext.h>
#include <wx/textctrl.h>
#include <wx/sizer.h>
#include <wx/button.h>
#include <wx/bitmap.h>
#include <wx/image.h>
#include <wx/icon.h>
#include <wx/panel.h>
#include <wx/dialog.h>

///////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
/// Class DG_Licenses
///////////////////////////////////////////////////////////////////////////////
class DG_Licenses : public wxDialog
{
private:

protected:
	enum
	{
		wxID_DGLICENSES = 9250,
		wxID_WPMAINPANEL,
		wxID_LSTBLICENSES,
		wxID_SPLITTERLISTTEXT,
		wxID_TXTLICENSETITLE,
		wxID_SPLITTERTEXTLICENSE,
		wxID_SPLITTERBOTTOM,
	};

	wxPanel* WP_MainPanel;
	wxListBox* LstB_Licenses;
	wxStaticLine* Splitter_ListText;
	wxStaticText* Txt_LicenseTitle;
	wxStaticLine* Splitter_TextLicense;
	wxTextCtrl* TxtCtrl_LicenseText;
	wxStaticLine* Splitter_Bottom;
	wxButton* Btn_Close;

public:

	DG_Licenses(wxWindow* parent, wxWindowID id = wxID_DGLICENSES, const wxString& title = _("Licence Třetích stran"), const wxPoint& pos = wxDefaultPosition, const wxSize& size = wxSize(900, 500), long style = wxDEFAULT_DIALOG_STYLE);

	~DG_Licenses();

};
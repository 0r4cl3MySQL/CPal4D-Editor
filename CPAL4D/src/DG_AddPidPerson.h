#pragma once

#include <wx/artprov.h>
#include <wx/xrc/xmlres.h>
#include <wx/intl.h>
#include <wx/string.h>
#include <wx/spinctrl.h>
#include <wx/gdicmn.h>
#include <wx/font.h>
#include <wx/colour.h>
#include <wx/settings.h>
#include <wx/sizer.h>
#include <wx/statbox.h>
#include <wx/clrpicker.h>
#include <wx/choice.h>
#include <wx/panel.h>
#include <wx/button.h>
#include <wx/bitmap.h>
#include <wx/image.h>
#include <wx/icon.h>
#include <wx/statline.h>
#include <wx/dialog.h>

///////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
/// Class DG_AddPidPerson
///////////////////////////////////////////////////////////////////////////////
class DG_AddPidPerson : public wxDialog
{
private:

protected:
	enum
	{
		wxID_DGADDPIDPERSON = 6750,
		wxID_WPMAINPANEL,
		wxID_VSBPIDIDSIZER,
		wxID_SPNCTRLPIDID,
		wxID_VBPERSONTEXTCOLOR,
		wxID_CLRPCKPERSONTEXTCOLOR,
		wxID_VBFONTSIZER,
		wxID_CHCFONTSELECTION,
		wxID_VSBTEXTPREVIEW,
		wxID_WPTEXTPREVIEW,
		wxID_BTNCREATE,
		wxID_SPLITTERCREATECANCEL,
	};

	wxPanel* WP_MainPanel;
	wxSpinCtrl* SpnCtrl_PidId;
	wxColourPickerCtrl* ClrPck_PersonTextColor;
	wxChoice* ChC_FontSelection;
	wxPanel* WP_TextPreview;
	wxButton* Btn_Create;
	wxStaticLine* SplitterCreateCancel;
	wxButton* Btn_Cancel;

public:

	DG_AddPidPerson(wxWindow* parent, wxWindowID id = wxID_DGADDPIDPERSON, const wxString& title = _("Přidání nového záznamu do .pid"), const wxPoint& pos = wxDefaultPosition, const wxSize& size = wxSize(280, 340), long style = wxDEFAULT_DIALOG_STYLE);

	~DG_AddPidPerson();

};
#pragma once

#include <wx/artprov.h>
#include <wx/xrc/xmlres.h>
#include <wx/intl.h>
#include <wx/string.h>
#include <wx/stattext.h>
#include <wx/gdicmn.h>
#include <wx/font.h>
#include <wx/colour.h>
#include <wx/settings.h>
#include <wx/spinctrl.h>
#include <wx/sizer.h>
#include <wx/statbox.h>
#include <wx/textctrl.h>
#include <wx/button.h>
#include <wx/bitmap.h>
#include <wx/image.h>
#include <wx/icon.h>
#include <wx/statline.h>
#include <wx/panel.h>
#include <wx/dialog.h>

///////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
/// Class DG_AddStringTxf
///////////////////////////////////////////////////////////////////////////////
class DG_AddStringTxf : public wxDialog
{
private:

protected:
	enum
	{
		wxID_DGADDNEWSTRINGTXF = 6650,
		wxID_WPMAINPANEL,
		wxID_HSBIDSIZER,
		wxID_TXTID,
		wxID_SPNCTRLID,
		wxID_HSBPA,
		wxID_TXTPA,
		wxID_SPNCTRLPA,
		wxID_HSBAUDIOPATH,
		wxID_TXTCTRLAUDIO,
		wxID_BTNCREATE,
		wxID_SPLITTERCREATECANCEL,
		wxID_BTNCANCEL,
	};

	wxPanel* WP_MainPanel;
	wxStaticText* Txt_ID;
	wxSpinCtrlDouble* SpnCtrl_ID;
	wxStaticText* Txt_PA;
	wxSpinCtrl* SpnCtrl_PA;
	wxTextCtrl* TxtCtrl_Audio;
	wxButton* Btn_Create;
	wxStaticLine* SplitterCreateCancel;
	wxButton* BTN_Cancel;

public:

	DG_AddStringTxf(wxWindow* parent, wxWindowID id = wxID_DGADDNEWSTRINGTXF, const wxString& title = _("Vytvořit nové .txf ID"), const wxPoint& pos = wxDefaultPosition, const wxSize& size = wxSize(200, 250), long style = wxDEFAULT_DIALOG_STYLE);

	~DG_AddStringTxf();

};
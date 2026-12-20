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
#include <wx/textctrl.h>
#include <wx/sizer.h>
#include <wx/radiobut.h>
#include <wx/statbox.h>
#include <wx/button.h>
#include <wx/bitmap.h>
#include <wx/image.h>
#include <wx/icon.h>
#include <wx/statline.h>
#include <wx/listbox.h>
#include <wx/panel.h>
#include <wx/dialog.h>

///////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
/// Class DG_SearchTxf
///////////////////////////////////////////////////////////////////////////////
class DG_SearchTxf : public wxDialog
{
private:

protected:
	enum
	{
		wxID_DGSEARCHTXF = 7350,
		wxID_TXTSEARCH,
		wxID_TXTCTRLSEARCHBOX,
		wxID_HSBSEARCHDIR,
		wxID_RDBTNUP,
		wxID_RDBTNDOWN,
		wxID_RDBTNBOTH,
		wxID_BTNFINDNEXT,
		wxID_SPLITTERFINDNEXTALL,
		wxID_BTNFINDALL,
		wxID_VBRESULTS,
		wxID_TXTSEARCHRESULTSTITLE,
		wxID_LSTBXRESULTS,
	};

	wxPanel* WP_MainPanel;
	wxStaticText* Txt_Search;
	wxTextCtrl* TxtCtrl_SearchBox;
	wxRadioButton* RdBtn_UP;
	wxRadioButton* RdBtn_Down;
	wxRadioButton* RdBtn_Both;
	wxButton* Btn_FindNext;
	wxStaticLine* SplitterFindNextAll;
	wxButton* Btn_FindAll;
	wxStaticText* Txt_SearchResultsTitle;
	wxListBox* LstBx_Results;

public:

	DG_SearchTxf(wxWindow* parent, wxWindowID id = wxID_DGSEARCHTXF, const wxString& title = _("Vyhledat"), const wxPoint& pos = wxDefaultPosition, const wxSize& size = wxSize(400, 450), long style = wxDEFAULT_DIALOG_STYLE | wxSTAY_ON_TOP);

	~DG_SearchTxf();

};
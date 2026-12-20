#pragma once

#include <wx/artprov.h>
#include <wx/xrc/xmlres.h>
#include <wx/intl.h>
#include <wx/string.h>
#include <wx/srchctrl.h>
#include <wx/gdicmn.h>
#include <wx/font.h>
#include <wx/colour.h>
#include <wx/settings.h>
#include <wx/statline.h>
#include <wx/choice.h>
#include <wx/sizer.h>
#include <wx/treectrl.h>
#include <wx/button.h>
#include <wx/bitmap.h>
#include <wx/image.h>
#include <wx/icon.h>
#include <wx/panel.h>
#include <wx/dialog.h>

///////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
/// Class DG_Curiosites
///////////////////////////////////////////////////////////////////////////////
class DG_Curiosites : public wxDialog
{
private:

protected:
	enum
	{
		wxID_DGCURIOSITES = 9350,
		wxID_WPMAINPANEL,
		wxID_SRCCTRLSEARCH,
		wxID_SPLITTERSEARCHCAT,
		wxID_CHCCATEGORIESFILTER,
		wxID_TRCTRLTREE,
		wxID_BTNBACK,
		wxID_BTNFORWARD,
		wxID_SPLITTERNAVHOME,
		wxID_BTNHOME,
		wxID_WPWEBVIEWHOST,
	};

	wxPanel* WP_MainPanel;
	wxSearchCtrl* SrcCtrl_Search;
	wxStaticLine* Splitter_SearchCat;
	wxChoice* ChC_CategoriesFilter;
	wxTreeCtrl* TrCtrl_Tree;
	wxButton* Btn_Back;
	wxButton* Btn_Forward;
	wxStaticLine* Splitter_NavHome;
	wxButton* Btn_Home;
	wxPanel* WP_WebViewHost;

public:

	DG_Curiosites(wxWindow* parent, wxWindowID id = wxID_DGCURIOSITES, const wxString& title = _("Zajímavosti"), const wxPoint& pos = wxDefaultPosition, const wxSize& size = wxSize(960, 590), long style = wxDEFAULT_DIALOG_STYLE | wxMAXIMIZE_BOX | wxMINIMIZE_BOX);

	~DG_Curiosites();

};
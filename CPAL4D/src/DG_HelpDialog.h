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
#include <wx/webview.h>
#include <wx/panel.h>
#include <wx/dialog.h>

class DG_Help : public wxDialog
{
protected:
	enum
	{
		wxID_DGHELP = 9050,
		wxID_WPMAINPANEL,
		wxID_SRCCTRLHELPSEARCH,
		wxID_SPLITTERSEARCHCAT,
		wxID_CHCCATEGORIESFILTER,
		wxID_TRCTRLHELPTREE,
		wxID_BTNHELPBACK,
		wxID_BTNHELPFORWARD,
		wxID_SPLITTERMOVEHOME,
		wxID_BTNHELPHOME,
		wxID_HTMLWHELP,
	};

	wxPanel* WP_MainPanel;
	wxSearchCtrl* SrcCtrl_HelpSearch;
	wxStaticLine* SplitterSearchCat;
	wxChoice* ChC_CategoriesFilter;
	wxTreeCtrl* TrCtrl_HelpTree;
	wxButton* Btn_HelpBack;
	wxButton* Btn_HelpForward;
	wxStaticLine* SplitterMoveHome;
	wxButton* Btn_HelpHome;
	wxWebView* HtmlW_Help;

public:
	DG_Help(wxWindow* parent, wxWindowID id = wxID_DGHELP, const wxString& title = _("Nápověda"), const wxPoint& pos = wxDefaultPosition, const wxSize& size = wxSize(960, 680), long style = wxDEFAULT_DIALOG_STYLE | wxRESIZE_BORDER | wxMAXIMIZE_BOX | wxMINIMIZE_BOX);
	~DG_Help();
};
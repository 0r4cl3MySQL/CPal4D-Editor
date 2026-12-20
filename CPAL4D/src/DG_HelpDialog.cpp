#include "DG_HelpDialog.h"

#include <wx/stdpaths.h>

DG_Help::DG_Help(wxWindow* parent, wxWindowID id, const wxString& title, const wxPoint& pos, const wxSize& size, long style)
	: wxDialog(parent, id, title, pos, size, style)
{
	this->SetSizeHints(wxDefaultSize, wxDefaultSize);

	wxBoxSizer* VB_MainSizer = new wxBoxSizer(wxVERTICAL);

	WP_MainPanel = new wxPanel(this, wxID_WPMAINPANEL, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_MainPanelSizer = new wxBoxSizer(wxVERTICAL);
	wxBoxSizer* HB_MainPanel = new wxBoxSizer(wxHORIZONTAL);

	// Left Sidebar (Search + Category + Tree)
	wxBoxSizer* VB_HelpTreeSizer = new wxBoxSizer(wxVERTICAL);
	wxBoxSizer* HB_TreeControls = new wxBoxSizer(wxHORIZONTAL);

	SrcCtrl_HelpSearch = new wxSearchCtrl(WP_MainPanel, wxID_SRCCTRLHELPSEARCH, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER);
#ifndef __WXMAC__
	SrcCtrl_HelpSearch->ShowSearchButton(true);
#endif
	SrcCtrl_HelpSearch->ShowCancelButton(true);
	SrcCtrl_HelpSearch->SetHint(_("Hledat v nápovědě..."));
	HB_TreeControls->Add(SrcCtrl_HelpSearch, 0, wxALL, 5);

	SplitterSearchCat = new wxStaticLine(WP_MainPanel, wxID_SPLITTERSEARCHCAT, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_TreeControls->Add(SplitterSearchCat, 0, wxEXPAND | wxALL, 5);

	wxArrayString ChC_CategoriesFilterChoices;
	ChC_CategoriesFilter = new wxChoice(WP_MainPanel, wxID_CHCCATEGORIESFILTER, wxDefaultPosition, wxDefaultSize, ChC_CategoriesFilterChoices, 0);
	ChC_CategoriesFilter->SetSelection(0);
	HB_TreeControls->Add(ChC_CategoriesFilter, 0, wxALL, 5);

	VB_HelpTreeSizer->Add(HB_TreeControls, 0, wxEXPAND, 5);

	wxBoxSizer* VB_HelpTree = new wxBoxSizer(wxVERTICAL);
	TrCtrl_HelpTree = new wxTreeCtrl(WP_MainPanel, wxID_TRCTRLHELPTREE, wxDefaultPosition, wxDefaultSize, wxTR_DEFAULT_STYLE | wxTR_FULL_ROW_HIGHLIGHT | wxTR_TWIST_BUTTONS);
	VB_HelpTree->Add(TrCtrl_HelpTree, 1, wxALL | wxEXPAND, 5);

	VB_HelpTreeSizer->Add(VB_HelpTree, 1, wxEXPAND, 5);
	HB_MainPanel->Add(VB_HelpTreeSizer, 0, wxEXPAND, 5);

	// Right Content Area (Nav Bar + wxWebView)
	wxBoxSizer* VB_HelpText = new wxBoxSizer(wxVERTICAL);
	wxBoxSizer* HB_HelpContrls = new wxBoxSizer(wxHORIZONTAL);

	HB_HelpContrls->Add(0, 0, 1, wxEXPAND, 5);

	Btn_HelpBack = new wxButton(WP_MainPanel, wxID_BTNHELPBACK, _("<"), wxDefaultPosition, wxDefaultSize, 0);
	HB_HelpContrls->Add(Btn_HelpBack, 0, wxALL, 5);

	Btn_HelpForward = new wxButton(WP_MainPanel, wxID_BTNHELPFORWARD, _(">"), wxDefaultPosition, wxDefaultSize, 0);
	HB_HelpContrls->Add(Btn_HelpForward, 0, wxALL, 5);

	SplitterMoveHome = new wxStaticLine(WP_MainPanel, wxID_SPLITTERMOVEHOME, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_HelpContrls->Add(SplitterMoveHome, 0, wxEXPAND | wxALL, 5);

	Btn_HelpHome = new wxButton(WP_MainPanel, wxID_BTNHELPHOME, _("Domů"), wxDefaultPosition, wxDefaultSize, 0);
	HB_HelpContrls->Add(Btn_HelpHome, 0, wxALL, 5);

	HB_HelpContrls->Add(0, 0, 1, wxEXPAND, 5);
	VB_HelpText->Add(HB_HelpContrls, 0, wxEXPAND, 5);

	wxBoxSizer* VB_MainHelpWindow = new wxBoxSizer(wxVERTICAL);

	// Prefer Edge WebView2 on Windows for full HTML5/CSS3 support
	wxString backend = wxWebView::IsBackendAvailable(wxWebViewBackendEdge)
		? wxWebViewBackendEdge
		: wxWebViewBackendDefault;

	wxWebViewConfiguration cfg = wxWebView::NewConfiguration(backend);
	if (backend == wxWebViewBackendEdge) {
		wxString userDataDir = wxStandardPaths::Get().GetUserLocalDataDir() + "\\WebView2";
		cfg.SetDataPath(userDataDir);
	}

	HtmlW_Help = wxWebView::New(cfg);
	HtmlW_Help->Create(WP_MainPanel, wxID_HTMLWHELP, wxWebViewDefaultURLStr, wxDefaultPosition, wxDefaultSize);
	VB_MainHelpWindow->Add(HtmlW_Help, 1, wxALL | wxEXPAND, 5);

	VB_HelpText->Add(VB_MainHelpWindow, 1, wxEXPAND, 5);
	HB_MainPanel->Add(VB_HelpText, 1, wxEXPAND, 5);

	VB_MainPanelSizer->Add(HB_MainPanel, 1, wxEXPAND, 5);

	WP_MainPanel->SetSizer(VB_MainPanelSizer);
	WP_MainPanel->Layout();
	VB_MainPanelSizer->Fit(WP_MainPanel);
	VB_MainSizer->Add(WP_MainPanel, 1, wxEXPAND | wxALL, 5);

	this->SetSizer(VB_MainSizer);
	this->Layout();
	this->Centre(wxBOTH);
}

DG_Help::~DG_Help() {}
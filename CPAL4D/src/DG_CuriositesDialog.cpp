#include "DG_CuriositesDialog.h"

///////////////////////////////////////////////////////////////////////////

DG_Curiosites::DG_Curiosites(wxWindow* parent, wxWindowID id, const wxString& title, const wxPoint& pos, const wxSize& size, long style) : wxDialog(parent, id, title, pos, size, style)
{
	this->SetSizeHints(wxDefaultSize, wxDefaultSize);

	wxBoxSizer* VB_MainSizer;
	VB_MainSizer = new wxBoxSizer(wxVERTICAL);

	WP_MainPanel = new wxPanel(this, wxID_WPMAINPANEL, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_MainPanelSizer;
	VB_MainPanelSizer = new wxBoxSizer(wxVERTICAL);

	wxBoxSizer* HB_MainPanel;
	HB_MainPanel = new wxBoxSizer(wxHORIZONTAL);

	wxBoxSizer* VB_TreeSizer;
	VB_TreeSizer = new wxBoxSizer(wxVERTICAL);

	wxBoxSizer* HB_TreeControls;
	HB_TreeControls = new wxBoxSizer(wxHORIZONTAL);

	SrcCtrl_Search = new wxSearchCtrl(WP_MainPanel, wxID_SRCCTRLSEARCH, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER);
#ifndef __WXMAC__
	SrcCtrl_Search->ShowSearchButton(true);
#endif
	SrcCtrl_Search->ShowCancelButton(false);
	HB_TreeControls->Add(SrcCtrl_Search, 1, wxALL, 5);

	Splitter_SearchCat = new wxStaticLine(WP_MainPanel, wxID_SPLITTERSEARCHCAT, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_TreeControls->Add(Splitter_SearchCat, 0, wxEXPAND | wxALL, 5);

	wxArrayString ChC_CategoriesFilterChoices;
	ChC_CategoriesFilter = new wxChoice(WP_MainPanel, wxID_CHCCATEGORIESFILTER, wxDefaultPosition, wxDefaultSize, ChC_CategoriesFilterChoices, 0);
	ChC_CategoriesFilter->SetSelection(0);
	HB_TreeControls->Add(ChC_CategoriesFilter, 1, wxALL, 5);


	VB_TreeSizer->Add(HB_TreeControls, 0, wxEXPAND, 5);

	TrCtrl_Tree = new wxTreeCtrl(WP_MainPanel, wxID_TRCTRLTREE, wxDefaultPosition, wxDefaultSize, wxTR_DEFAULT_STYLE | wxTR_FULL_ROW_HIGHLIGHT | wxTR_TWIST_BUTTONS);
	VB_TreeSizer->Add(TrCtrl_Tree, 1, wxALL | wxEXPAND, 5);


	HB_MainPanel->Add(VB_TreeSizer, 0, wxEXPAND, 5);

	wxBoxSizer* VB_ContentSizer;
	VB_ContentSizer = new wxBoxSizer(wxVERTICAL);

	wxBoxSizer* HB_NavControls;
	HB_NavControls = new wxBoxSizer(wxHORIZONTAL);


	HB_NavControls->Add(0, 0, 1, wxEXPAND, 5);

	Btn_Back = new wxButton(WP_MainPanel, wxID_BTNBACK, _("<"), wxDefaultPosition, wxDefaultSize, 0);
	HB_NavControls->Add(Btn_Back, 0, wxALL, 5);

	Btn_Forward = new wxButton(WP_MainPanel, wxID_BTNFORWARD, _(">"), wxDefaultPosition, wxDefaultSize, 0);
	HB_NavControls->Add(Btn_Forward, 0, wxALL, 5);

	Splitter_NavHome = new wxStaticLine(WP_MainPanel, wxID_SPLITTERNAVHOME, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_NavControls->Add(Splitter_NavHome, 0, wxEXPAND | wxALL, 5);

	Btn_Home = new wxButton(WP_MainPanel, wxID_BTNHOME, _("Domů"), wxDefaultPosition, wxDefaultSize, 0);
	HB_NavControls->Add(Btn_Home, 0, wxALL, 5);


	HB_NavControls->Add(0, 0, 1, wxEXPAND, 5);


	VB_ContentSizer->Add(HB_NavControls, 0, wxEXPAND, 5);

	WP_WebViewHost = new wxPanel(WP_MainPanel, wxID_WPWEBVIEWHOST, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_WebViewSizer;
	VB_WebViewSizer = new wxBoxSizer(wxVERTICAL);


	WP_WebViewHost->SetSizer(VB_WebViewSizer);
	WP_WebViewHost->Layout();
	VB_WebViewSizer->Fit(WP_WebViewHost);
	VB_ContentSizer->Add(WP_WebViewHost, 1, wxEXPAND | wxALL, 5);


	HB_MainPanel->Add(VB_ContentSizer, 1, wxEXPAND, 5);


	VB_MainPanelSizer->Add(HB_MainPanel, 1, wxEXPAND, 5);


	WP_MainPanel->SetSizer(VB_MainPanelSizer);
	WP_MainPanel->Layout();
	VB_MainPanelSizer->Fit(WP_MainPanel);
	VB_MainSizer->Add(WP_MainPanel, 1, wxEXPAND | wxALL, 5);


	this->SetSizer(VB_MainSizer);
	this->Layout();

	this->Centre(wxBOTH);
}

DG_Curiosites::~DG_Curiosites()
{}

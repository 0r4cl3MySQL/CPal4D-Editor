#include "DG_AboutDialog.h"

///////////////////////////////////////////////////////////////////////////

DG_About::DG_About(wxWindow* parent, wxWindowID id, const wxString& title, const wxPoint& pos, const wxSize& size, long style) : wxDialog(parent, id, title, pos, size, style)
{
	this->SetSizeHints(wxDefaultSize, wxDefaultSize);

	wxBoxSizer* VB_MainSizer;
	VB_MainSizer = new wxBoxSizer(wxVERTICAL);

	WP_MainPanel = new wxPanel(this, wxID_WPMAINPANEL, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_MainPanelSizer;
	VB_MainPanelSizer = new wxBoxSizer(wxVERTICAL);

	wxBoxSizer* VB_AboutText;
	VB_AboutText = new wxBoxSizer(wxVERTICAL);

	Bmp_Icon = new wxStaticBitmap(WP_MainPanel, wxID_BMPICON, wxNullBitmap, wxDefaultPosition, wxDefaultSize, 0);
	VB_AboutText->Add(Bmp_Icon, 0, wxALL | wxALIGN_CENTER_HORIZONTAL, 12);

	RchTxt_About = new wxRichTextCtrl(WP_MainPanel, wxID_RCHTXTABOUT, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_AUTO_URL | wxTE_READONLY | wxWANTS_CHARS);
	VB_AboutText->Add(RchTxt_About, 1, wxEXPAND | wxALL, 5);

	Splitter_AboutLicenses = new wxStaticLine(WP_MainPanel, wxID_SPLITTERABOUTLICENSES, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_AboutText->Add(Splitter_AboutLicenses, 0, wxEXPAND | wxALL, 5);

	Btn_Licenses = new wxButton(WP_MainPanel, wxID_BTNLICENSES, _("Licence Třetích stran"), wxDefaultPosition, wxDefaultSize, 0);
	VB_AboutText->Add(Btn_Licenses, 0, wxALL | wxALIGN_CENTER_HORIZONTAL, 5);


	VB_MainPanelSizer->Add(VB_AboutText, 1, wxEXPAND, 5);


	WP_MainPanel->SetSizer(VB_MainPanelSizer);
	WP_MainPanel->Layout();
	VB_MainPanelSizer->Fit(WP_MainPanel);
	VB_MainSizer->Add(WP_MainPanel, 1, wxEXPAND | wxALL, 5);


	this->SetSizer(VB_MainSizer);
	this->Layout();

	this->Centre(wxBOTH);
}

DG_About::~DG_About()
{}
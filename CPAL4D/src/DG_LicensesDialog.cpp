#include "DG_LicensesDialog.h"

///////////////////////////////////////////////////////////////////////////

DG_Licenses::DG_Licenses(wxWindow* parent, wxWindowID id, const wxString& title, const wxPoint& pos, const wxSize& size, long style) : wxDialog(parent, id, title, pos, size, style)
{
	this->SetSizeHints(wxDefaultSize, wxDefaultSize);

	wxBoxSizer* VB_MainSizer;
	VB_MainSizer = new wxBoxSizer(wxVERTICAL);

	WP_MainPanel = new wxPanel(this, wxID_WPMAINPANEL, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_MainPanelSizer;
	VB_MainPanelSizer = new wxBoxSizer(wxVERTICAL);

	wxBoxSizer* HB_ContentSizer;
	HB_ContentSizer = new wxBoxSizer(wxHORIZONTAL);

	LstB_Licenses = new wxListBox(WP_MainPanel, wxID_LSTBLICENSES, wxDefaultPosition, wxSize(260, -1), 0, NULL, wxLB_ALWAYS_SB | wxLB_SINGLE);
	HB_ContentSizer->Add(LstB_Licenses, 0, wxALL | wxEXPAND, 5);

	Splitter_ListText = new wxStaticLine(WP_MainPanel, wxID_SPLITTERLISTTEXT, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_ContentSizer->Add(Splitter_ListText, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* VB_TextSizer;
	VB_TextSizer = new wxBoxSizer(wxVERTICAL);

	Txt_LicenseTitle = new wxStaticText(WP_MainPanel, wxID_TXTLICENSETITLE, _("Vyberte knihovnu"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_LicenseTitle->Wrap(-1);
	VB_TextSizer->Add(Txt_LicenseTitle, 0, wxALL | wxALIGN_CENTER_HORIZONTAL, 5);

	Splitter_TextLicense = new wxStaticLine(WP_MainPanel, wxID_SPLITTERTEXTLICENSE, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_TextSizer->Add(Splitter_TextLicense, 0, wxEXPAND | wxALL, 5);

	TxtCtrl_LicenseText = new wxTextCtrl(WP_MainPanel, wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxHSCROLL | wxTE_AUTO_URL | wxTE_MULTILINE | wxTE_READONLY);
	VB_TextSizer->Add(TxtCtrl_LicenseText, 1, wxALL | wxEXPAND, 5);


	HB_ContentSizer->Add(VB_TextSizer, 1, wxEXPAND, 5);


	VB_MainPanelSizer->Add(HB_ContentSizer, 1, wxEXPAND, 5);

	Splitter_Bottom = new wxStaticLine(WP_MainPanel, wxID_SPLITTERBOTTOM, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_MainPanelSizer->Add(Splitter_Bottom, 0, wxEXPAND | wxALL, 5);

	Btn_Close = new wxButton(WP_MainPanel, wxID_CANCEL, _("Zavřít"), wxDefaultPosition, wxDefaultSize, 0);
	VB_MainPanelSizer->Add(Btn_Close, 0, wxALL | wxALIGN_CENTER_HORIZONTAL, 5);


	WP_MainPanel->SetSizer(VB_MainPanelSizer);
	WP_MainPanel->Layout();
	VB_MainPanelSizer->Fit(WP_MainPanel);
	VB_MainSizer->Add(WP_MainPanel, 1, wxEXPAND | wxALL, 5);


	this->SetSizer(VB_MainSizer);
	this->Layout();

	this->Centre(wxBOTH);
}

DG_Licenses::~DG_Licenses()
{}
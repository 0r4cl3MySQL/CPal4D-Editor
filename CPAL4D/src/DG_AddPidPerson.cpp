#include "DG_AddPidPerson.h"

///////////////////////////////////////////////////////////////////////////

DG_AddPidPerson::DG_AddPidPerson(wxWindow* parent, wxWindowID id, const wxString& title, const wxPoint& pos, const wxSize& size, long style) : wxDialog(parent, id, title, pos, size, style)
{
	this->SetSizeHints(wxSize(280, 340), wxDefaultSize);

	wxBoxSizer* VB_MainSizer;
	VB_MainSizer = new wxBoxSizer(wxVERTICAL);

	WP_MainPanel = new wxPanel(this, wxID_WPMAINPANEL, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_MainPanelSizer;
	VB_MainPanelSizer = new wxBoxSizer(wxVERTICAL);

	wxStaticBoxSizer* VSB_PidIdSizer;
	VSB_PidIdSizer = new wxStaticBoxSizer(new wxStaticBox(WP_MainPanel, wxID_VSBPIDIDSIZER, _("ID")), wxVERTICAL);

	SpnCtrl_PidId = new wxSpinCtrl(VSB_PidIdSizer->GetStaticBox(), wxID_SPNCTRLPIDID, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	VSB_PidIdSizer->Add(SpnCtrl_PidId, 0, wxALL | wxEXPAND, 5);


	VB_MainPanelSizer->Add(VSB_PidIdSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* VB_PersonTextColor;
	VB_PersonTextColor = new wxStaticBoxSizer(new wxStaticBox(WP_MainPanel, wxID_VBPERSONTEXTCOLOR, _("Barva")), wxVERTICAL);

	ClrPck_PersonTextColor = new wxColourPickerCtrl(VB_PersonTextColor->GetStaticBox(), wxID_CLRPCKPERSONTEXTCOLOR, wxColour(193, 194, 255), wxDefaultPosition, wxDefaultSize, wxCLRP_DEFAULT_STYLE);
	VB_PersonTextColor->Add(ClrPck_PersonTextColor, 0, wxALL | wxALIGN_CENTER_HORIZONTAL, 5);


	VB_MainPanelSizer->Add(VB_PersonTextColor, 0, wxEXPAND, 5);

	wxStaticBoxSizer* VB_FontSizer;
	VB_FontSizer = new wxStaticBoxSizer(new wxStaticBox(WP_MainPanel, wxID_VBFONTSIZER, _("Font")), wxVERTICAL);

	wxArrayString ChC_FontSelectionChoices;
	ChC_FontSelection = new wxChoice(VB_FontSizer->GetStaticBox(), wxID_CHCFONTSELECTION, wxDefaultPosition, wxDefaultSize, ChC_FontSelectionChoices, 0);
	ChC_FontSelection->SetSelection(0);
	VB_FontSizer->Add(ChC_FontSelection, 0, wxALL | wxEXPAND, 5);


	VB_MainPanelSizer->Add(VB_FontSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_TextPreview;
	VSB_TextPreview = new wxStaticBoxSizer(new wxStaticBox(WP_MainPanel, wxID_VSBTEXTPREVIEW, _("Náhled")), wxVERTICAL);

	WP_TextPreview = new wxPanel(VSB_TextPreview->GetStaticBox(), wxID_WPTEXTPREVIEW, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	WP_TextPreview->SetMinSize(wxSize(-1, 60));

	VSB_TextPreview->Add(WP_TextPreview, 1, wxEXPAND | wxALL, 5);


	VB_MainPanelSizer->Add(VSB_TextPreview, 0, wxEXPAND, 5);

	wxBoxSizer* HB_ControlsSizer;
	HB_ControlsSizer = new wxBoxSizer(wxHORIZONTAL);


	HB_ControlsSizer->Add(0, 0, 1, wxEXPAND, 5);

	Btn_Create = new wxButton(WP_MainPanel, wxID_BTNCREATE, _("Vytvořit"), wxDefaultPosition, wxDefaultSize, 0);
	HB_ControlsSizer->Add(Btn_Create, 0, wxALL, 5);

	SplitterCreateCancel = new wxStaticLine(WP_MainPanel, wxID_SPLITTERCREATECANCEL, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_ControlsSizer->Add(SplitterCreateCancel, 0, wxEXPAND | wxALL, 5);

	Btn_Cancel = new wxButton(WP_MainPanel, wxID_CANCEL, _("Zrušit"), wxDefaultPosition, wxDefaultSize, 0);
	HB_ControlsSizer->Add(Btn_Cancel, 0, wxALL, 5);


	HB_ControlsSizer->Add(0, 0, 1, wxEXPAND, 5);


	VB_MainPanelSizer->Add(HB_ControlsSizer, 0, wxEXPAND, 5);


	WP_MainPanel->SetSizer(VB_MainPanelSizer);
	WP_MainPanel->Layout();
	VB_MainPanelSizer->Fit(WP_MainPanel);
	VB_MainSizer->Add(WP_MainPanel, 1, wxEXPAND | wxALL, 5);


	this->SetSizer(VB_MainSizer);
	this->Layout();

	this->Centre(wxBOTH);
}

DG_AddPidPerson::~DG_AddPidPerson()
{}

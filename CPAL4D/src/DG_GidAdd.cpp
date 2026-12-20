#include "DG_GidAdd.h"

///////////////////////////////////////////////////////////////////////////

DG_AddGID::DG_AddGID(wxWindow* parent, wxWindowID id, const wxString& title, const wxPoint& pos, const wxSize& size, long style) : wxDialog(parent, id, title, pos, size, style)
{
	this->SetSizeHints(wxSize(320, 395), wxDefaultSize);

	wxBoxSizer* VB_MainSizer;
	VB_MainSizer = new wxBoxSizer(wxVERTICAL);

	WP_MainSizerPanel = new wxPanel(this, wxID_WPMAINPANELSIZER, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_PanelSizer;
	VB_PanelSizer = new wxBoxSizer(wxVERTICAL);

	wxStaticBoxSizer* HSB_GidSizer;
	HSB_GidSizer = new wxStaticBoxSizer(new wxStaticBox(WP_MainSizerPanel, wxID_HSBGIDSIZER, _("GID ID")), wxVERTICAL);

	wxBoxSizer* HB_GIDSizer;
	HB_GIDSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_GidIdTitle = new wxStaticText(HSB_GidSizer->GetStaticBox(), wxID_TXTGIDIDTITLE, _("ID:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_GidIdTitle->Wrap(-1);
	HB_GIDSizer->Add(Txt_GidIdTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_GidID = new wxSpinCtrl(HSB_GidSizer->GetStaticBox(), wxID_SPNCTRLGIDID, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 9999, 0);
	HB_GIDSizer->Add(SpnCtrl_GidID, 1, wxALL, 5);


	HSB_GidSizer->Add(HB_GIDSizer, 1, wxEXPAND, 5);

	SplitterIdExistingId = new wxStaticLine(HSB_GidSizer->GetStaticBox(), wxID_SPLITTERIDEXISTINGID, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	HSB_GidSizer->Add(SplitterIdExistingId, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_ExistingIdSizer;
	HB_ExistingIdSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_ExistingId = new wxStaticText(HSB_GidSizer->GetStaticBox(), wxID_TXTEXISTINGID, _("Existující ID:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ExistingId->Wrap(-1);
	HB_ExistingIdSizer->Add(Txt_ExistingId, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxArrayString ChC_ExistingIdChoices;
	ChC_ExistingId = new wxChoice(HSB_GidSizer->GetStaticBox(), wxID_CHCEXISTINGID, wxDefaultPosition, wxDefaultSize, ChC_ExistingIdChoices, 0);
	ChC_ExistingId->SetSelection(0);
	HB_ExistingIdSizer->Add(ChC_ExistingId, 1, wxALL | wxALIGN_CENTER_VERTICAL, 5);


	HSB_GidSizer->Add(HB_ExistingIdSizer, 0, wxEXPAND, 5);

	SplitterControlsId = new wxStaticLine(HSB_GidSizer->GetStaticBox(), wxID_SPLITTERCONTROLSID, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	HSB_GidSizer->Add(SplitterControlsId, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_ControlsIdSizer;
	HB_ControlsIdSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_UnbindedOnly = new wxStaticText(HSB_GidSizer->GetStaticBox(), wxID_TXTUNBINDEDONLY, _("Pouze nenavázané:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_UnbindedOnly->Wrap(-1);
	HB_ControlsIdSizer->Add(Txt_UnbindedOnly, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	ChB_UnbindedOnly = new wxCheckBox(HSB_GidSizer->GetStaticBox(), wxID_CHBUNBINDEDONLY, wxEmptyString, wxDefaultPosition, wxDefaultSize, 0);
	ChB_UnbindedOnly->SetValue(true);
	HB_ControlsIdSizer->Add(ChB_UnbindedOnly, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SplitterUnbindedDabing = new wxStaticLine(HSB_GidSizer->GetStaticBox(), wxID_SPLITTERUNBINDEDDABING, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_ControlsIdSizer->Add(SplitterUnbindedDabing, 0, wxEXPAND | wxALL, 5);

	Txt_OnlyDabing = new wxStaticText(HSB_GidSizer->GetStaticBox(), wxID_TXTONLYDABING, _("Pouze dabing:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_OnlyDabing->Wrap(-1);
	HB_ControlsIdSizer->Add(Txt_OnlyDabing, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	ChB_DabingOnly = new wxCheckBox(HSB_GidSizer->GetStaticBox(), wxID_CHBDABINGONLY, wxEmptyString, wxDefaultPosition, wxDefaultSize, 0);
	ChB_DabingOnly->SetValue(true);
	HB_ControlsIdSizer->Add(ChB_DabingOnly, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SplitterOnlyDabingClear = new wxStaticLine(HSB_GidSizer->GetStaticBox(), wxID_SPLITTERONLYDABINGCLEAR, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_ControlsIdSizer->Add(SplitterOnlyDabingClear, 0, wxEXPAND | wxALL, 5);

	Btn_Clear = new wxButton(HSB_GidSizer->GetStaticBox(), wxID_ANY, _("Vyčistit"), wxDefaultPosition, wxDefaultSize, 0);
	HB_ControlsIdSizer->Add(Btn_Clear, 1, wxALL, 5);


	HSB_GidSizer->Add(HB_ControlsIdSizer, 1, wxEXPAND, 5);


	VB_PanelSizer->Add(HSB_GidSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* HSB_PartsSizer;
	HSB_PartsSizer = new wxStaticBoxSizer(new wxStaticBox(WP_MainSizerPanel, wxID_HSBPARTSSIZER, _("Části textu")), wxHORIZONTAL);

	Txt_PartsTitle = new wxStaticText(HSB_PartsSizer->GetStaticBox(), wxID_TXTPARTSTITLE, _("Části:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_PartsTitle->Wrap(-1);
	HSB_PartsSizer->Add(Txt_PartsTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrlParts = new wxSpinCtrl(HSB_PartsSizer->GetStaticBox(), wxID_SPNCTRLPARTS, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 10, 0);
	HSB_PartsSizer->Add(SpnCtrlParts, 1, wxALL | wxALIGN_CENTER_VERTICAL, 5);


	VB_PanelSizer->Add(HSB_PartsSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* HSB_PersonSizer;
	HSB_PersonSizer = new wxStaticBoxSizer(new wxStaticBox(WP_MainSizerPanel, wxID_ANY, _("Postavy")), wxHORIZONTAL);

	Txt_PersonTitle = new wxStaticText(HSB_PersonSizer->GetStaticBox(), wxID_TXTPERSONTITLE, _("Postava:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_PersonTitle->Wrap(-1);
	HSB_PersonSizer->Add(Txt_PersonTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxArrayString ChC_PersonChoices;
	ChC_Person = new wxChoice(HSB_PersonSizer->GetStaticBox(), wxID_CHCPERSON, wxDefaultPosition, wxDefaultSize, ChC_PersonChoices, 0);
	ChC_Person->SetSelection(0);
	HSB_PersonSizer->Add(ChC_Person, 1, wxALL | wxALIGN_CENTER_VERTICAL, 5);


	VB_PanelSizer->Add(HSB_PersonSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* HSB_ExtraSizer;
	HSB_ExtraSizer = new wxStaticBoxSizer(new wxStaticBox(WP_MainSizerPanel, wxID_ANY, _("Extra příznak")), wxHORIZONTAL);

	SpnCtrl_Extra = new wxSpinCtrl(HSB_ExtraSizer->GetStaticBox(), wxID_SPNCTRLEXTRA, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 10, 0);
	HSB_ExtraSizer->Add(SpnCtrl_Extra, 1, wxALL, 5);


	VB_PanelSizer->Add(HSB_ExtraSizer, 0, wxEXPAND, 5);

	wxBoxSizer* HB_ControlsSizer;
	HB_ControlsSizer = new wxBoxSizer(wxHORIZONTAL);


	HB_ControlsSizer->Add(0, 0, 1, wxEXPAND, 5);

	Btn_Create = new wxButton(WP_MainSizerPanel, wxID_BTNCREATE, _("Vytvořit"), wxDefaultPosition, wxDefaultSize, 0);
	HB_ControlsSizer->Add(Btn_Create, 0, wxALL, 5);

	SplitterCreateCancel = new wxStaticLine(WP_MainSizerPanel, wxID_SPLITTERCREATECANCEL, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_ControlsSizer->Add(SplitterCreateCancel, 0, wxEXPAND | wxALL, 5);

	Btn_Cancel = new wxButton(WP_MainSizerPanel, wxID_CANCEL, _("Zrušit"), wxDefaultPosition, wxDefaultSize, 0);
	HB_ControlsSizer->Add(Btn_Cancel, 0, wxALL, 5);


	HB_ControlsSizer->Add(0, 0, 1, wxEXPAND, 5);


	VB_PanelSizer->Add(HB_ControlsSizer, 0, wxEXPAND, 5);


	WP_MainSizerPanel->SetSizer(VB_PanelSizer);
	WP_MainSizerPanel->Layout();
	VB_PanelSizer->Fit(WP_MainSizerPanel);
	VB_MainSizer->Add(WP_MainSizerPanel, 1, wxEXPAND | wxALL, 5);


	this->SetSizer(VB_MainSizer);
	this->Layout();

	this->Centre(wxBOTH);
}

DG_AddGID::~DG_AddGID()
{}
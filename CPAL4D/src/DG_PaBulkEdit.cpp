#include "DG_PaBulkEdit.h"

///////////////////////////////////////////////////////////////////////////

DG_PaBulkEdit::DG_PaBulkEdit(wxWindow* parent, wxWindowID id, const wxString& title, const wxPoint& pos, const wxSize& size, long style) : wxDialog(parent, id, title, pos, size, style)
{
	this->SetSizeHints(wxSize(245, 415), wxDefaultSize);

	wxBoxSizer* VB_MainSizer;
	VB_MainSizer = new wxBoxSizer(wxVERTICAL);

	WP_MainPanel = new wxPanel(this, wxID_WPMAINPANEL, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_MainPanelSizer;
	VB_MainPanelSizer = new wxBoxSizer(wxVERTICAL);

	wxStaticBoxSizer* HSB_GfxSizer;
	HSB_GfxSizer = new wxStaticBoxSizer(new wxStaticBox(WP_MainPanel, wxID_HSBGFXSIZER, _("GFX Index")), wxHORIZONTAL);

	ChcB_GfxId = new wxCheckBox(HSB_GfxSizer->GetStaticBox(), wxID_CHSBGFXID, _("Posunout GFX ID o:"), wxDefaultPosition, wxDefaultSize, 0);
	HSB_GfxSizer->Add(ChcB_GfxId, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_GfxId = new wxSpinCtrl(HSB_GfxSizer->GetStaticBox(), wxID_SPNCTRLGFXID, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, -100, 100, 0);
	HSB_GfxSizer->Add(SpnCtrl_GfxId, 1, wxALL, 5);


	VB_MainPanelSizer->Add(HSB_GfxSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* HSB_DelaySizer;
	HSB_DelaySizer = new wxStaticBoxSizer(new wxStaticBox(WP_MainPanel, wxID_HSBDELAYSIZER, _("Zpoždění animace")), wxHORIZONTAL);

	ChcB_Delay = new wxCheckBox(HSB_DelaySizer->GetStaticBox(), wxID_CHCBDELAY, _("Zpoždění o:"), wxDefaultPosition, wxDefaultSize, 0);
	HSB_DelaySizer->Add(ChcB_Delay, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_Delay = new wxSpinCtrl(HSB_DelaySizer->GetStaticBox(), wxID_SPNCTRLDELAY, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 1, 100, 20);
	HSB_DelaySizer->Add(SpnCtrl_Delay, 1, wxALL, 5);


	VB_MainPanelSizer->Add(HSB_DelaySizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* HSB_SequenceIdSizer;
	HSB_SequenceIdSizer = new wxStaticBoxSizer(new wxStaticBox(WP_MainPanel, wxID_HSBSEQUENCEIDSIZER, _("ID sekvence")), wxHORIZONTAL);

	ChcB_ActionId = new wxCheckBox(HSB_SequenceIdSizer->GetStaticBox(), wxID_CHCBACTIONID, _("Action sequence ID:"), wxDefaultPosition, wxDefaultSize, 0);
	HSB_SequenceIdSizer->Add(ChcB_ActionId, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_SequenceId = new wxSpinCtrl(HSB_SequenceIdSizer->GetStaticBox(), wxID_SPNCTRLSEQUENCEID, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, -1, 100, 0);
	HSB_SequenceIdSizer->Add(SpnCtrl_SequenceId, 1, wxALL, 5);


	VB_MainPanelSizer->Add(HSB_SequenceIdSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* HSB_ZOffsetSizer;
	HSB_ZOffsetSizer = new wxStaticBoxSizer(new wxStaticBox(WP_MainPanel, wxID_HSBZOFFSETSIZER, _("Z-Offset")), wxHORIZONTAL);

	ChcB_ZOffset = new wxCheckBox(HSB_ZOffsetSizer->GetStaticBox(), wxID_CHCBZOFFSET, _("Z-Offset posun:"), wxDefaultPosition, wxDefaultSize, 0);
	HSB_ZOffsetSizer->Add(ChcB_ZOffset, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_ZOffset = new wxSpinCtrl(HSB_ZOffsetSizer->GetStaticBox(), wxID_SPNCTRLZOFFSET, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, -100, 100, 0);
	HSB_ZOffsetSizer->Add(SpnCtrl_ZOffset, 1, wxALL, 5);


	VB_MainPanelSizer->Add(HSB_ZOffsetSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* HSB_EventIdSizer;
	HSB_EventIdSizer = new wxStaticBoxSizer(new wxStaticBox(WP_MainPanel, wxID_HSBEVENTIDSIZER, _("Event ID")), wxHORIZONTAL);

	ChcB_EventId = new wxCheckBox(HSB_EventIdSizer->GetStaticBox(), wxID_CHCBEVENTID, _("Event ID animace:"), wxDefaultPosition, wxDefaultSize, 0);
	HSB_EventIdSizer->Add(ChcB_EventId, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_EventId = new wxSpinCtrl(HSB_EventIdSizer->GetStaticBox(), wxID_SPNCTRLEVENTID, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 100, 0);
	HSB_EventIdSizer->Add(SpnCtrl_EventId, 1, wxALL, 5);


	VB_MainPanelSizer->Add(HSB_EventIdSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* HSB_ParameterSizer;
	HSB_ParameterSizer = new wxStaticBoxSizer(new wxStaticBox(WP_MainPanel, wxID_HSBPARAMETERSIZER, _("Parameter")), wxHORIZONTAL);

	ChcB_Parameter = new wxCheckBox(HSB_ParameterSizer->GetStaticBox(), wxID_CHCBPARAMETER, _("Dodatečný parametr:"), wxDefaultPosition, wxDefaultSize, 0);
	HSB_ParameterSizer->Add(ChcB_Parameter, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_Parameter = new wxSpinCtrl(HSB_ParameterSizer->GetStaticBox(), wxID_SPNCTRLAPRAMETER, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 100, 0);
	HSB_ParameterSizer->Add(SpnCtrl_Parameter, 1, wxALL, 5);


	VB_MainPanelSizer->Add(HSB_ParameterSizer, 0, wxEXPAND, 5);

	wxBoxSizer* HB_Controls;
	HB_Controls = new wxBoxSizer(wxHORIZONTAL);


	HB_Controls->Add(0, 0, 1, wxEXPAND, 5);

	Btn_Edit = new wxButton(WP_MainPanel, wxID_BTNEDIT, _("Upravit"), wxDefaultPosition, wxDefaultSize, 0);
	HB_Controls->Add(Btn_Edit, 0, wxALL, 5);

	SplitterEditClose = new wxStaticLine(WP_MainPanel, wxID_SPLITTEREDITCLOSE, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_Controls->Add(SplitterEditClose, 0, wxEXPAND | wxALL, 5);

	Btn_Close = new wxButton(WP_MainPanel, wxID_CANCEL, _("Zavřít"), wxDefaultPosition, wxDefaultSize, 0);
	HB_Controls->Add(Btn_Close, 0, wxALL, 5);


	HB_Controls->Add(0, 0, 1, wxEXPAND, 5);


	VB_MainPanelSizer->Add(HB_Controls, 0, wxEXPAND, 5);


	WP_MainPanel->SetSizer(VB_MainPanelSizer);
	WP_MainPanel->Layout();
	VB_MainPanelSizer->Fit(WP_MainPanel);
	VB_MainSizer->Add(WP_MainPanel, 1, wxEXPAND | wxALL, 5);


	this->SetSizer(VB_MainSizer);
	this->Layout();

	this->Centre(wxBOTH);
}

DG_PaBulkEdit::~DG_PaBulkEdit()
{}
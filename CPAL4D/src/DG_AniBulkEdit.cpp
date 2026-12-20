#include "DG_AniBulkEdit.h"

///////////////////////////////////////////////////////////////////////////

DG_AniBulkEdit::DG_AniBulkEdit(wxWindow* parent, wxWindowID id, const wxString& title, const wxPoint& pos, const wxSize& size, long style) : wxDialog(parent, id, title, pos, size, style)
{
	this->SetSizeHints(wxSize(245, 345), wxDefaultSize);

	wxBoxSizer* VB_MainSizer;
	VB_MainSizer = new wxBoxSizer(wxVERTICAL);

	WP_MainPanel = new wxPanel(this, wxID_WPMAINPANEL, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_MainPanelSizer;
	VB_MainPanelSizer = new wxBoxSizer(wxVERTICAL);

	wxStaticBoxSizer* HSB_GfxSizer;
	HSB_GfxSizer = new wxStaticBoxSizer(new wxStaticBox(WP_MainPanel, wxID_HSBGFXSIZER, _("GFX Index")), wxHORIZONTAL);

	ChcB_GfxId = new wxCheckBox(HSB_GfxSizer->GetStaticBox(), wxID_CHSBGFXID, _("Posunout GFX ID o:"), wxDefaultPosition, wxDefaultSize, 0);
	HSB_GfxSizer->Add(ChcB_GfxId, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_GfxId = new wxSpinCtrl(HSB_GfxSizer->GetStaticBox(), wxID_SPNCTRLGFXID, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, -1000, 9999, 0);
	HSB_GfxSizer->Add(SpnCtrl_GfxId, 1, wxALL, 5);


	VB_MainPanelSizer->Add(HSB_GfxSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* HSB_SequenceLenghtSizer;
	HSB_SequenceLenghtSizer = new wxStaticBoxSizer(new wxStaticBox(WP_MainPanel, wxID_HSBSEQUENCELENGHTSIZER, _("Délka sekvence")), wxHORIZONTAL);

	ChcB_SequenceLenght = new wxCheckBox(HSB_SequenceLenghtSizer->GetStaticBox(), wxID_CHCBSEQUENCELENGHT, _("Trvání snímku (ms):"), wxDefaultPosition, wxDefaultSize, 0);
	HSB_SequenceLenghtSizer->Add(ChcB_SequenceLenght, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_SequenceLenght = new wxSpinCtrl(HSB_SequenceLenghtSizer->GetStaticBox(), wxID_SPNCTRLSEQUENCELENGHT, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 1, 60000, 40);
	HSB_SequenceLenghtSizer->Add(SpnCtrl_SequenceLenght, 1, wxALL, 5);


	VB_MainPanelSizer->Add(HSB_SequenceLenghtSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_XYPositionSizer;
	VSB_XYPositionSizer = new wxStaticBoxSizer(new wxStaticBox(WP_MainPanel, wxID_VSBXYPOSITIONSIZER, _("X a Y pozice")), wxVERTICAL);

	wxBoxSizer* HB_XPosition;
	HB_XPosition = new wxBoxSizer(wxHORIZONTAL);

	ChcB_XPosition = new wxCheckBox(VSB_XYPositionSizer->GetStaticBox(), wxID_CHCBXPOSITION, _("Pozice (X):"), wxDefaultPosition, wxDefaultSize, 0);
	HB_XPosition->Add(ChcB_XPosition, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_XPosition = new wxSpinCtrl(VSB_XYPositionSizer->GetStaticBox(), wxID_SPNCTRLXPOSITION, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, -9999, 9999, 0);
	HB_XPosition->Add(SpnCtrl_XPosition, 1, wxALL, 5);


	VSB_XYPositionSizer->Add(HB_XPosition, 1, wxEXPAND, 5);

	SplitterXYPosition = new wxStaticLine(VSB_XYPositionSizer->GetStaticBox(), wxID_SPLITTERXYPOSITION, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_XYPositionSizer->Add(SplitterXYPosition, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_YPosition;
	HB_YPosition = new wxBoxSizer(wxHORIZONTAL);

	ChcB_YPosition = new wxCheckBox(VSB_XYPositionSizer->GetStaticBox(), wxID_CHCBYPOSITION, _("Pozice (Y):"), wxDefaultPosition, wxDefaultSize, 0);
	HB_YPosition->Add(ChcB_YPosition, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_YPosition = new wxSpinCtrl(VSB_XYPositionSizer->GetStaticBox(), wxID_SPNCTRLYPOSITION, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, -9999, 9999, 0);
	HB_YPosition->Add(SpnCtrl_YPosition, 1, wxALL, 5);


	VSB_XYPositionSizer->Add(HB_YPosition, 1, wxEXPAND, 5);


	VB_MainPanelSizer->Add(VSB_XYPositionSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* HSB_ZOrderSizer;
	HSB_ZOrderSizer = new wxStaticBoxSizer(new wxStaticBox(WP_MainPanel, wxID_HSBZORDERSIZER, _("Z-Offset")), wxHORIZONTAL);

	ChcB_ZOrder = new wxCheckBox(HSB_ZOrderSizer->GetStaticBox(), wxID_CHCBZORDER, _("Z-Order snímku:"), wxDefaultPosition, wxDefaultSize, 0);
	HSB_ZOrderSizer->Add(ChcB_ZOrder, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_ZOrder = new wxSpinCtrl(HSB_ZOrderSizer->GetStaticBox(), wxID_SPNCTRLZORDER, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, -1000, 9999, 0);
	HSB_ZOrderSizer->Add(SpnCtrl_ZOrder, 1, wxALL, 5);


	VB_MainPanelSizer->Add(HSB_ZOrderSizer, 0, wxEXPAND, 5);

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

DG_AniBulkEdit::~DG_AniBulkEdit()
{}
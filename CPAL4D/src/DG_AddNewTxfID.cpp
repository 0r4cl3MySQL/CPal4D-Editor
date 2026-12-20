#include "DG_AddNewTxfID.h"

///////////////////////////////////////////////////////////////////////////

DG_AddStringTxf::DG_AddStringTxf(wxWindow* parent, wxWindowID id, const wxString& title, const wxPoint& pos, const wxSize& size, long style) : wxDialog(parent, id, title, pos, size, style)
{
	this->SetSizeHints(wxSize(200, 250), wxSize(200, 250));

	wxBoxSizer* VB_MainSizer;
	VB_MainSizer = new wxBoxSizer(wxVERTICAL);

	WP_MainPanel = new wxPanel(this, wxID_WPMAINPANEL, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_MainPanelSizer;
	VB_MainPanelSizer = new wxBoxSizer(wxVERTICAL);

	wxStaticBoxSizer* HSB_IDSizer;
	HSB_IDSizer = new wxStaticBoxSizer(new wxStaticBox(WP_MainPanel, wxID_HSBIDSIZER, _("ID textu")), wxHORIZONTAL);

	Txt_ID = new wxStaticText(HSB_IDSizer->GetStaticBox(), wxID_TXTID, _("Txf ID:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ID->Wrap(-1);
	HSB_IDSizer->Add(Txt_ID, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_ID = new wxSpinCtrlDouble(HSB_IDSizer->GetStaticBox(), wxID_SPNCTRLID, wxT("6620"), wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 9999, 0, 1);
	SpnCtrl_ID->SetDigits(0);
	HSB_IDSizer->Add(SpnCtrl_ID, 1, wxALL | wxALIGN_CENTER_VERTICAL, 5);


	VB_MainPanelSizer->Add(HSB_IDSizer, 1, wxEXPAND, 5);

	wxStaticBoxSizer* HSB_PA;
	HSB_PA = new wxStaticBoxSizer(new wxStaticBox(WP_MainPanel, wxID_HSBPA, _("Anim trigger (PA)")), wxHORIZONTAL);

	Txt_PA = new wxStaticText(HSB_PA->GetStaticBox(), wxID_TXTPA, _("PA ID:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_PA->Wrap(-1);
	HSB_PA->Add(Txt_PA, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_PA = new wxSpinCtrl(HSB_PA->GetStaticBox(), wxID_SPNCTRLPA, wxT("1"), wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 3, 0);
	HSB_PA->Add(SpnCtrl_PA, 1, wxALL | wxALIGN_CENTER_VERTICAL, 5);


	VB_MainPanelSizer->Add(HSB_PA, 1, wxEXPAND, 5);

	wxStaticBoxSizer* HSB_AudioPath;
	HSB_AudioPath = new wxStaticBoxSizer(new wxStaticBox(WP_MainPanel, wxID_HSBAUDIOPATH, _("Cesta k audiu")), wxHORIZONTAL);

	TxtCtrl_Audio = new wxTextCtrl(HSB_AudioPath->GetStaticBox(), wxID_TXTCTRLAUDIO, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER | wxTE_RICH | wxTE_RICH2);
	HSB_AudioPath->Add(TxtCtrl_Audio, 1, wxALL | wxALIGN_CENTER_VERTICAL, 5);


	VB_MainPanelSizer->Add(HSB_AudioPath, 1, wxEXPAND, 5);

	wxBoxSizer* HB_AudioPath;
	HB_AudioPath = new wxBoxSizer(wxHORIZONTAL);

	Btn_Create = new wxButton(WP_MainPanel, wxID_BTNCREATE, _("Vytvořit"), wxDefaultPosition, wxDefaultSize, 0);
	HB_AudioPath->Add(Btn_Create, 1, wxALL | wxEXPAND, 5);

	SplitterCreateCancel = new wxStaticLine(WP_MainPanel, wxID_SPLITTERCREATECANCEL, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_AudioPath->Add(SplitterCreateCancel, 0, wxEXPAND | wxALL, 5);

	BTN_Cancel = new wxButton(WP_MainPanel, wxID_BTNCANCEL, _("Zrušit"), wxDefaultPosition, wxDefaultSize, 0);
	HB_AudioPath->Add(BTN_Cancel, 1, wxALL | wxEXPAND, 5);


	VB_MainPanelSizer->Add(HB_AudioPath, 0, wxEXPAND, 5);


	WP_MainPanel->SetSizer(VB_MainPanelSizer);
	WP_MainPanel->Layout();
	VB_MainPanelSizer->Fit(WP_MainPanel);
	VB_MainSizer->Add(WP_MainPanel, 1, wxEXPAND | wxALL, 5);


	this->SetSizer(VB_MainSizer);
	this->Layout();

	this->Centre(wxBOTH);
}

DG_AddStringTxf::~DG_AddStringTxf()
{}
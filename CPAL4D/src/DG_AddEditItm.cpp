#include "DG_AddEditItm.h"

///////////////////////////////////////////////////////////////////////////

DG_AddEditItm::DG_AddEditItm(wxWindow* parent, wxWindowID id, const wxString& title, const wxPoint& pos, const wxSize& size, long style) : wxDialog(parent, id, title, pos, size, style)
{
	this->SetSizeHints(wxSize(320, 390), wxDefaultSize);

	wxBoxSizer* WB_MainSizer;
	WB_MainSizer = new wxBoxSizer(wxVERTICAL);

	WP_MainPanel = new wxPanel(this, wxID_WPMAINPANEL, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_MainPanelSizer;
	VB_MainPanelSizer = new wxBoxSizer(wxVERTICAL);

	wxStaticBoxSizer* HSB_ItemSizer;
	HSB_ItemSizer = new wxStaticBoxSizer(new wxStaticBox(WP_MainPanel, wxID_HSBITEMSIZER, _("Předmět")), wxHORIZONTAL);

	Txt_ItemTitle = new wxStaticText(HSB_ItemSizer->GetStaticBox(), wxID_TXTITEMTITLE, _("ID předmětu:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ItemTitle->Wrap(-1);
	HSB_ItemSizer->Add(Txt_ItemTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_ItemId = new wxSpinCtrl(HSB_ItemSizer->GetStaticBox(), wxID_SPNCTRLITEMID, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HSB_ItemSizer->Add(SpnCtrl_ItemId, 1, wxALL, 5);


	VB_MainPanelSizer->Add(HSB_ItemSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* HSB_ParamSizer;
	HSB_ParamSizer = new wxStaticBoxSizer(new wxStaticBox(WP_MainPanel, wxID_ANY, _("Parametr")), wxHORIZONTAL);

	Txt_ParamTitle = new wxStaticText(HSB_ParamSizer->GetStaticBox(), wxID_TXTPARAMTITLE, _("Parametr:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ParamTitle->Wrap(-1);
	HSB_ParamSizer->Add(Txt_ParamTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_Param = new wxSpinCtrl(HSB_ParamSizer->GetStaticBox(), wxID_SPNCTRLPARAM, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HSB_ParamSizer->Add(SpnCtrl_Param, 1, wxALL, 5);


	VB_MainPanelSizer->Add(HSB_ParamSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_IconsSizer;
	VSB_IconsSizer = new wxStaticBoxSizer(new wxStaticBox(WP_MainPanel, wxID_VSBICONSSIZER, _("Ikony")), wxVERTICAL);

	wxBoxSizer* HB_CrsIconSizer;
	HB_CrsIconSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_CrsIdTitle = new wxStaticText(VSB_IconsSizer->GetStaticBox(), wxID_TXTCRSIDTITLE, _("ID Kurzoru (CRS):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_CrsIdTitle->Wrap(-1);
	HB_CrsIconSizer->Add(Txt_CrsIdTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_CrsId = new wxSpinCtrl(VSB_IconsSizer->GetStaticBox(), wxID_SPNCTRLCRSID, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, -1, 999, 0);
	HB_CrsIconSizer->Add(SpnCtrl_CrsId, 1, wxALL, 5);

	SplitterCrsIdPreview = new wxStaticLine(VSB_IconsSizer->GetStaticBox(), wxID_SPLITTERCRSIDPREVIEW, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_CrsIconSizer->Add(SplitterCrsIdPreview, 0, wxEXPAND | wxALL, 5);

	Btn_CrsPreview = new wxButton(VSB_IconsSizer->GetStaticBox(), wxID_BTNCRSPREVIEW, _("Náhled CRS"), wxDefaultPosition, wxDefaultSize, 0);
	HB_CrsIconSizer->Add(Btn_CrsPreview, 0, wxALL, 5);


	VSB_IconsSizer->Add(HB_CrsIconSizer, 1, wxEXPAND, 5);

	SplitterCrsItm = new wxStaticLine(VSB_IconsSizer->GetStaticBox(), wxID_SPLITTERCRSITM, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_IconsSizer->Add(SplitterCrsItm, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_ItmItemSizer;
	HB_ItmItemSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_ItmIdTitle = new wxStaticText(VSB_IconsSizer->GetStaticBox(), wxID_TXTITMIDTITLE, _("ID Předmětu (ITM):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ItmIdTitle->Wrap(-1);
	HB_ItmItemSizer->Add(Txt_ItmIdTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_ItmId = new wxSpinCtrl(VSB_IconsSizer->GetStaticBox(), wxID_SPNCTRLITMID, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, -1, 999, 0);
	HB_ItmItemSizer->Add(SpnCtrl_ItmId, 1, wxALL, 5);

	SplitterItmIdPreview = new wxStaticLine(VSB_IconsSizer->GetStaticBox(), wxID_SPLITTERITMIDPREVIEW, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_ItmItemSizer->Add(SplitterItmIdPreview, 0, wxEXPAND | wxALL, 5);

	Btn_ItmPreview = new wxButton(VSB_IconsSizer->GetStaticBox(), wxID_BTNITMPREVIEW, _("Náhled ITM"), wxDefaultPosition, wxDefaultSize, 0);
	HB_ItmItemSizer->Add(Btn_ItmPreview, 0, wxALL, 5);


	VSB_IconsSizer->Add(HB_ItmItemSizer, 1, wxEXPAND, 5);


	VB_MainPanelSizer->Add(VSB_IconsSizer, 1, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_ActionSizer;
	VSB_ActionSizer = new wxStaticBoxSizer(new wxStaticBox(WP_MainPanel, wxID_VSBACTIONSIZER, _("Akce")), wxVERTICAL);

	wxBoxSizer* HB_Action1Sizer;
	HB_Action1Sizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_Action1Title = new wxStaticText(VSB_ActionSizer->GetStaticBox(), wxID_TXTACTION1TITLE, _("Akce/Text 1:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_Action1Title->Wrap(-1);
	HB_Action1Sizer->Add(Txt_Action1Title, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_Action1 = new wxSpinCtrl(VSB_ActionSizer->GetStaticBox(), wxID_SPNCTRLACTION1, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, -1, 9999, 0);
	HB_Action1Sizer->Add(SpnCtrl_Action1, 1, wxALL, 5);


	VSB_ActionSizer->Add(HB_Action1Sizer, 1, wxEXPAND, 5);

	SplitterAction1And2 = new wxStaticLine(VSB_ActionSizer->GetStaticBox(), wxID_SPLITTERACTION1AND2, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_ActionSizer->Add(SplitterAction1And2, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_Action2Sizer;
	HB_Action2Sizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_Action2Title = new wxStaticText(VSB_ActionSizer->GetStaticBox(), wxID_TXTACTION2TITLE, _("Akce/Text 2:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_Action2Title->Wrap(-1);
	HB_Action2Sizer->Add(Txt_Action2Title, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_Action2 = new wxSpinCtrl(VSB_ActionSizer->GetStaticBox(), wxID_SPNCTRLACTION2, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, -1, 9999, 0);
	HB_Action2Sizer->Add(SpnCtrl_Action2, 1, wxALL, 5);


	VSB_ActionSizer->Add(HB_Action2Sizer, 1, wxEXPAND, 5);


	VB_MainPanelSizer->Add(VSB_ActionSizer, 1, wxEXPAND, 5);

	wxBoxSizer* HB_Controls;
	HB_Controls = new wxBoxSizer(wxHORIZONTAL);


	HB_Controls->Add(0, 0, 1, wxEXPAND, 5);

	Btn_Edit = new wxButton(WP_MainPanel, wxID_BTNEDIT, _("Upravit"), wxDefaultPosition, wxDefaultSize, 0);
	HB_Controls->Add(Btn_Edit, 0, wxALL, 5);

	SplitterEditCancel = new wxStaticLine(WP_MainPanel, wxID_SPLITTEREDITCANCEL, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_Controls->Add(SplitterEditCancel, 0, wxEXPAND | wxALL, 5);

	Btn_Cancel = new wxButton(WP_MainPanel, wxID_CANCEL, _("Zrušit"), wxDefaultPosition, wxDefaultSize, 0);
	HB_Controls->Add(Btn_Cancel, 0, wxALL, 5);


	HB_Controls->Add(0, 0, 1, wxEXPAND, 5);


	VB_MainPanelSizer->Add(HB_Controls, 0, wxEXPAND, 5);


	WP_MainPanel->SetSizer(VB_MainPanelSizer);
	WP_MainPanel->Layout();
	VB_MainPanelSizer->Fit(WP_MainPanel);
	WB_MainSizer->Add(WP_MainPanel, 1, wxEXPAND | wxALL, 5);


	this->SetSizer(WB_MainSizer);
	this->Layout();

	this->Centre(wxBOTH);
}

DG_AddEditItm::~DG_AddEditItm()
{}
#include "CbxToolsPage.h"

///////////////////////////////////////////////////////////////////////////

P_CbxToolsPanel::P_CbxToolsPanel(wxWindow* parent, wxWindowID id, const wxPoint& pos, const wxSize& size, long style, const wxString& name) : wxPanel(parent, id, pos, size, style, name)
{
	wxBoxSizer* VB_MainPanelSizer;
	VB_MainPanelSizer = new wxBoxSizer(wxVERTICAL);

	wxStaticBoxSizer* VB_ControlsSizer;
	VB_ControlsSizer = new wxStaticBoxSizer(new wxStaticBox(this, wxID_VBCONTROLSSIZER, _("Aktivní nástroj")), wxVERTICAL);

	RdBtn_SelectHitbox = new wxRadioButton(VB_ControlsSizer->GetStaticBox(), wxID_RDBTNSELECTHITBOX, _("Výběr a posun kolizí"), wxDefaultPosition, wxDefaultSize, 0);
	VB_ControlsSizer->Add(RdBtn_SelectHitbox, 0, wxALL, 5);

	wxStaticBoxSizer* VSB_CreatePathSizer;
	VSB_CreatePathSizer = new wxStaticBoxSizer(new wxStaticBox(VB_ControlsSizer->GetStaticBox(), wxID_VSBCREATEPATHSIZER, _("Tvorba kolizí")), wxVERTICAL);

	RdBtn_CreatePolygonCollision = new wxRadioButton(VSB_CreatePathSizer->GetStaticBox(), wxID_RDBTNCREATEPOLYGONPCOLLISION, _("Vytvořit kolizní box"), wxDefaultPosition, wxDefaultSize, 0);
	VSB_CreatePathSizer->Add(RdBtn_CreatePolygonCollision, 0, wxALL, 5);


	VB_ControlsSizer->Add(VSB_CreatePathSizer, 1, wxEXPAND, 5);


	VB_MainPanelSizer->Add(VB_ControlsSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_LayersSizer;
	VSB_LayersSizer = new wxStaticBoxSizer(new wxStaticBox(this, wxID_VSBLYAERSSIZER, _("Kolize")), wxVERTICAL);

	LsB_Layers = new wxListBox(VSB_LayersSizer->GetStaticBox(), wxID_LSBLAYERS, wxDefaultPosition, wxDefaultSize, 0, NULL, wxLB_ALWAYS_SB);
	VSB_LayersSizer->Add(LsB_Layers, 1, wxALL | wxEXPAND, 5);

	wxBoxSizer* VB_DeletePathSizer;
	VB_DeletePathSizer = new wxBoxSizer(wxVERTICAL);

	Btn_DeleteCollision = new wxButton(VSB_LayersSizer->GetStaticBox(), wxID_BTNDELETECOLLISION, _("Smazat kolizi"), wxDefaultPosition, wxDefaultSize, 0);
	VB_DeletePathSizer->Add(Btn_DeleteCollision, 0, wxALL | wxALIGN_CENTER_HORIZONTAL, 5);


	VSB_LayersSizer->Add(VB_DeletePathSizer, 0, wxEXPAND, 5);


	VB_MainPanelSizer->Add(VSB_LayersSizer, 1, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_CollisionOptionsSizer;
	VSB_CollisionOptionsSizer = new wxStaticBoxSizer(new wxStaticBox(this, wxID_VSBCOLLISIONOPTIONSSIZER, _("Vlastnosti kolize")), wxVERTICAL);

	wxBoxSizer* HB_CollisionIdSizer;
	HB_CollisionIdSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_CollisionIdTitle = new wxStaticText(VSB_CollisionOptionsSizer->GetStaticBox(), wxID_TXTCOLLISIONIDTITLE, _("ID kolize:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_CollisionIdTitle->Wrap(-1);
	HB_CollisionIdSizer->Add(Txt_CollisionIdTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_CollisionId = new wxSpinCtrl(VSB_CollisionOptionsSizer->GetStaticBox(), wxID_SPNCTRLCOLLISIONID, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 9999, 0);
	HB_CollisionIdSizer->Add(SpnCtrl_CollisionId, 1, wxALL, 5);


	VSB_CollisionOptionsSizer->Add(HB_CollisionIdSizer, 1, wxEXPAND, 5);

	SplitterIDFlagColl = new wxStaticLine(VSB_CollisionOptionsSizer->GetStaticBox(), wxID_SPLITTERIDFLAGCOLL, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_CollisionOptionsSizer->Add(SplitterIDFlagColl, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_CollisionFlags;
	HB_CollisionFlags = new wxBoxSizer(wxHORIZONTAL);

	Txt_CollisionFlagTitle = new wxStaticText(VSB_CollisionOptionsSizer->GetStaticBox(), wxID_TXTCOLLISIONFLAGTITLE, _("Flag kolize:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_CollisionFlagTitle->Wrap(-1);
	HB_CollisionFlags->Add(Txt_CollisionFlagTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_CollisionFlag = new wxSpinCtrl(VSB_CollisionOptionsSizer->GetStaticBox(), wxID_SPNCTRLCOLLISIONFLAG, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 9999, 0);
	HB_CollisionFlags->Add(SpnCtrl_CollisionFlag, 1, wxALL | wxALIGN_CENTER_VERTICAL, 5);


	VSB_CollisionOptionsSizer->Add(HB_CollisionFlags, 1, wxEXPAND, 5);


	VB_MainPanelSizer->Add(VSB_CollisionOptionsSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_GridSizer;
	VSB_GridSizer = new wxStaticBoxSizer(new wxStaticBox(this, wxID_VSBGRIDSIZER, _("Mřížka")), wxVERTICAL);

	wxBoxSizer* HB_ShowGridSizer;
	HB_ShowGridSizer = new wxBoxSizer(wxHORIZONTAL);

	ChcB_ShowGridCbx = new wxCheckBox(VSB_GridSizer->GetStaticBox(), wxID_CHCBSHOWGRIDCBX, _("Zobrazit mřížku:"), wxDefaultPosition, wxDefaultSize, wxALIGN_RIGHT);
	HB_ShowGridSizer->Add(ChcB_ShowGridCbx, 0, wxALL, 5);


	VSB_GridSizer->Add(HB_ShowGridSizer, 0, wxEXPAND, 5);

	wxBoxSizer* HB_SnapGridSizer;
	HB_SnapGridSizer = new wxBoxSizer(wxHORIZONTAL);

	ChcB_SnapGridCbx = new wxCheckBox(VSB_GridSizer->GetStaticBox(), wxID_CHCBSNAPGRIDCBX, _("Přichytávat k mřížce:"), wxDefaultPosition, wxDefaultSize, wxALIGN_RIGHT);
	HB_SnapGridSizer->Add(ChcB_SnapGridCbx, 0, wxALL, 5);


	VSB_GridSizer->Add(HB_SnapGridSizer, 0, wxEXPAND, 5);

	SplitterSnapGridSize = new wxStaticLine(VSB_GridSizer->GetStaticBox(), wxID_SPLITTERSNAPGRIDSIZE, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_GridSizer->Add(SplitterSnapGridSize, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_GridSizeSizer;
	HB_GridSizeSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_GridSizeTitle = new wxStaticText(VSB_GridSizer->GetStaticBox(), wxID_TXTGRIDSIZETITLE, _("Velikost mřížky (px):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_GridSizeTitle->Wrap(-1);
	HB_GridSizeSizer->Add(Txt_GridSizeTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	Sld_GridSizeCbx = new wxSlider(VSB_GridSizer->GetStaticBox(), wxID_SLDGRIDSIZECBX, 10, 4, 50, wxDefaultPosition, wxDefaultSize, wxSL_HORIZONTAL | wxSL_LABELS);
	HB_GridSizeSizer->Add(Sld_GridSizeCbx, 1, wxALL, 5);


	VSB_GridSizer->Add(HB_GridSizeSizer, 0, wxEXPAND, 5);


	VB_MainPanelSizer->Add(VSB_GridSizer, 0, wxEXPAND, 5);


	this->SetSizer(VB_MainPanelSizer);
	this->Layout();
	VB_MainPanelSizer->Fit(this);
}

P_CbxToolsPanel::~P_CbxToolsPanel()
{}
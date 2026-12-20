#include "LayToolsPage.h"

///////////////////////////////////////////////////////////////////////////

P_LayToolsPanel::P_LayToolsPanel(wxWindow* parent, wxWindowID id, const wxPoint& pos, const wxSize& size, long style, const wxString& name) : wxPanel(parent, id, pos, size, style, name)
{
	wxBoxSizer* VB_MainPanelSizer;
	VB_MainPanelSizer = new wxBoxSizer(wxVERTICAL);

	wxStaticBoxSizer* VSB_ToolsSizer;
	VSB_ToolsSizer = new wxStaticBoxSizer(new wxStaticBox(this, wxID_VSBTOOLSSIZER, _("Nástroje")), wxVERTICAL);

	RdBtn_SelectLayer = new wxRadioButton(VSB_ToolsSizer->GetStaticBox(), wxID_RDBTNSELECTLAYER, _("Výběr vrstvy"), wxDefaultPosition, wxDefaultSize, 0);
	VSB_ToolsSizer->Add(RdBtn_SelectLayer, 0, wxALL, 5);

	SplitterSelectCreateLayer = new wxStaticLine(VSB_ToolsSizer->GetStaticBox(), wxID_SPLITTERSELECTCREATELAYER, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_ToolsSizer->Add(SplitterSelectCreateLayer, 0, wxEXPAND | wxALL, 5);

	RdBtn_CreateLayer = new wxRadioButton(VSB_ToolsSizer->GetStaticBox(), wxID_RDBTNCREATELAYER, _("Vytvoření nové vrstvy"), wxDefaultPosition, wxDefaultSize, 0);
	VSB_ToolsSizer->Add(RdBtn_CreateLayer, 0, wxALL, 5);


	VB_MainPanelSizer->Add(VSB_ToolsSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* VB_LayersLay;
	VB_LayersLay = new wxStaticBoxSizer(new wxStaticBox(this, wxID_VBLAYERSLAY, _("Vrstvy")), wxVERTICAL);

	VB_LayersLay->SetMinSize(wxSize(-1, 125));
	wxArrayString ChCLst_LayersChoices;
	ChCLst_Layers = new wxCheckListBox(VB_LayersLay->GetStaticBox(), wxID_CHCLSTLAYERS, wxDefaultPosition, wxDefaultSize, ChCLst_LayersChoices, 0);
	VB_LayersLay->Add(ChCLst_Layers, 1, wxALL | wxEXPAND, 5);

	wxBoxSizer* HB_RemoveLayer;
	HB_RemoveLayer = new wxBoxSizer(wxHORIZONTAL);


	HB_RemoveLayer->Add(0, 0, 1, wxEXPAND, 5);

	Btn_RemoveLayer = new wxButton(VB_LayersLay->GetStaticBox(), wxID_BTNREMOVELAYER, _("Smazat vrstvu"), wxDefaultPosition, wxDefaultSize, 0);
	HB_RemoveLayer->Add(Btn_RemoveLayer, 0, wxALL, 5);


	HB_RemoveLayer->Add(0, 0, 1, wxEXPAND, 5);


	VB_LayersLay->Add(HB_RemoveLayer, 0, wxEXPAND, 5);


	VB_MainPanelSizer->Add(VB_LayersLay, 0, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_LayerProperties;
	VSB_LayerProperties = new wxStaticBoxSizer(new wxStaticBox(this, wxID_VSBLAYERPROPERTIES, _("Vlastnosti vrstvy")), wxVERTICAL);

	wxBoxSizer* HB_ZOrderTreshold;
	HB_ZOrderTreshold = new wxBoxSizer(wxHORIZONTAL);

	Txt_ZOrderTresholdTitle = new wxStaticText(VSB_LayerProperties->GetStaticBox(), wxID_TXTXZORDERTRESHOLDTITLE, _("Hranice Z-Order:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ZOrderTresholdTitle->Wrap(-1);
	HB_ZOrderTreshold->Add(Txt_ZOrderTresholdTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_ZOrderTreshold = new wxSpinCtrl(VSB_LayerProperties->GetStaticBox(), wxID_SPNCTRLZORDERTRESHOLD, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 1000, 20);
	HB_ZOrderTreshold->Add(SpnCtrl_ZOrderTreshold, 1, wxALL, 5);


	VSB_LayerProperties->Add(HB_ZOrderTreshold, 1, wxEXPAND, 5);

	SplitterZOrderXScroll = new wxStaticLine(VSB_LayerProperties->GetStaticBox(), wxID_SPLITTERZORDERXSCROLL, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_LayerProperties->Add(SplitterZOrderXScroll, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_XScroll;
	HB_XScroll = new wxBoxSizer(wxHORIZONTAL);

	Txt_XScrollTitle = new wxStaticText(VSB_LayerProperties->GetStaticBox(), wxID_TXTXSCROLLTITLE, _("Rychlost posunu osy X:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_XScrollTitle->Wrap(-1);
	HB_XScroll->Add(Txt_XScrollTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_XScroll = new wxSpinCtrlDouble(VSB_LayerProperties->GetStaticBox(), wxID_SPNCTRLXSCROLL, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, -10, 10, 0, 0.05);
	SpnCtrl_XScroll->SetDigits(2);
	HB_XScroll->Add(SpnCtrl_XScroll, 1, wxALL, 5);


	VSB_LayerProperties->Add(HB_XScroll, 1, wxEXPAND, 5);

	SplitterXYScroll = new wxStaticLine(VSB_LayerProperties->GetStaticBox(), wxID_SPLITTERXYSCROLL, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_LayerProperties->Add(SplitterXYScroll, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_YScroll;
	HB_YScroll = new wxBoxSizer(wxHORIZONTAL);

	Txt_YScrollTitle = new wxStaticText(VSB_LayerProperties->GetStaticBox(), wxID_TXTYSCROLLTITLE, _("Rychlost posunu osy Y:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_YScrollTitle->Wrap(-1);
	HB_YScroll->Add(Txt_YScrollTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_YScroll = new wxSpinCtrlDouble(VSB_LayerProperties->GetStaticBox(), wxID_SPNCTRLYSCROLL, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, -10, 10, 0, 0.05);
	SpnCtrl_YScroll->SetDigits(2);
	HB_YScroll->Add(SpnCtrl_YScroll, 1, wxALL, 5);


	VSB_LayerProperties->Add(HB_YScroll, 1, wxEXPAND, 5);


	VB_MainPanelSizer->Add(VSB_LayerProperties, 0, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_ZOrderSprites;
	VSB_ZOrderSprites = new wxStaticBoxSizer(new wxStaticBox(this, wxID_VSBZORDERSPRITES, _("Z-Order Spritů")), wxVERTICAL);

	LstB_SpriteList = new wxListBox(VSB_ZOrderSprites->GetStaticBox(), wxID_LSTBSPRITELIST, wxDefaultPosition, wxDefaultSize, 0, NULL, wxLB_ALWAYS_SB);
	VSB_ZOrderSprites->Add(LstB_SpriteList, 1, wxALL | wxEXPAND, 5);

	ChB_ShowAll = new wxCheckBox(VSB_ZOrderSprites->GetStaticBox(), wxID_CHBSHOWALL, _("Zobrazit skryté vrstvy:"), wxDefaultPosition, wxDefaultSize, wxALIGN_RIGHT);
	VSB_ZOrderSprites->Add(ChB_ShowAll, 0, wxALL, 5);


	VB_MainPanelSizer->Add(VSB_ZOrderSprites, 0, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_CameraTest;
	VSB_CameraTest = new wxStaticBoxSizer(new wxStaticBox(this, wxID_VSBCAMERATEST, _("Test kamery")), wxVERTICAL);

	wxBoxSizer* HB_CameraXMovement;
	HB_CameraXMovement = new wxBoxSizer(wxHORIZONTAL);

	Txt_CameraXMovementTitle = new wxStaticText(VSB_CameraTest->GetStaticBox(), wxID_TXTCAMERAXMOVEMENTTITLE, _("Posun kamery X:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_CameraXMovementTitle->Wrap(-1);
	HB_CameraXMovement->Add(Txt_CameraXMovementTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_XCameraMovement = new wxSpinCtrl(VSB_CameraTest->GetStaticBox(), wxID_SPNCTRLXCAMERAMOVEMENT, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, -2000, 2000, 0);
	HB_CameraXMovement->Add(SpnCtrl_XCameraMovement, 1, wxALL, 5);


	VSB_CameraTest->Add(HB_CameraXMovement, 1, wxEXPAND, 5);

	SplitterXYCameraMovement = new wxStaticLine(VSB_CameraTest->GetStaticBox(), wxID_SPLITTERXYCAMERAMOVEMENT, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_CameraTest->Add(SplitterXYCameraMovement, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_CameraYMovement;
	HB_CameraYMovement = new wxBoxSizer(wxHORIZONTAL);

	Txt_CameraYMovementTitle = new wxStaticText(VSB_CameraTest->GetStaticBox(), wxID_TXTCAMERAYMOVEMENTTITLE, _("Posun kamery Y:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_CameraYMovementTitle->Wrap(-1);
	HB_CameraYMovement->Add(Txt_CameraYMovementTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_YCameraMovement = new wxSpinCtrl(VSB_CameraTest->GetStaticBox(), wxID_SPNCTRLYCAMERAMOVEMENT, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, -2000, 2000, 0);
	HB_CameraYMovement->Add(SpnCtrl_YCameraMovement, 1, wxALL, 5);


	VSB_CameraTest->Add(HB_CameraYMovement, 1, wxEXPAND, 5);

	SplitterYMovementReset = new wxStaticLine(VSB_CameraTest->GetStaticBox(), wxID_SPLITTERYMOVEMENTRESET, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_CameraTest->Add(SplitterYMovementReset, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* VB_ResetCamera;
	VB_ResetCamera = new wxBoxSizer(wxVERTICAL);

	Btn_ResetCamera = new wxButton(VSB_CameraTest->GetStaticBox(), wxID_BTNRESETCAMERA, _("Resetovat kameru"), wxDefaultPosition, wxDefaultSize, 0);
	VB_ResetCamera->Add(Btn_ResetCamera, 0, wxALL | wxALIGN_CENTER_HORIZONTAL, 5);


	VSB_CameraTest->Add(VB_ResetCamera, 0, wxEXPAND, 5);


	VB_MainPanelSizer->Add(VSB_CameraTest, 0, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_Grid;
	VSB_Grid = new wxStaticBoxSizer(new wxStaticBox(this, wxID_VSBGRID, _("Mřížka")), wxVERTICAL);

	wxBoxSizer* HB_ShowGrid;
	HB_ShowGrid = new wxBoxSizer(wxHORIZONTAL);

	ChcB_ShowGrid = new wxCheckBox(VSB_Grid->GetStaticBox(), wxID_CHCBSHOWGRID, _("Zobrazit mřížku:"), wxDefaultPosition, wxDefaultSize, wxALIGN_RIGHT);
	HB_ShowGrid->Add(ChcB_ShowGrid, 0, wxALL, 5);


	VSB_Grid->Add(HB_ShowGrid, 0, wxEXPAND, 5);

	wxBoxSizer* HB_SnapGrid;
	HB_SnapGrid = new wxBoxSizer(wxHORIZONTAL);

	ChcB_SnapGrid = new wxCheckBox(VSB_Grid->GetStaticBox(), wxID_CHCBSNAPGRID, _("Přichytávat k mřížce:"), wxDefaultPosition, wxDefaultSize, wxALIGN_RIGHT);
	HB_SnapGrid->Add(ChcB_SnapGrid, 0, wxALL, 5);


	VSB_Grid->Add(HB_SnapGrid, 0, wxEXPAND, 5);

	SplitterSnapGridSize = new wxStaticLine(VSB_Grid->GetStaticBox(), wxID_SPLITTERSNAPGRIDSIZE, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Grid->Add(SplitterSnapGridSize, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_GridSize;
	HB_GridSize = new wxBoxSizer(wxHORIZONTAL);

	Txt_GridSizeTitle = new wxStaticText(VSB_Grid->GetStaticBox(), wxID_TXTGRIDSIZETITLE, _("Velikost mřížky (px):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_GridSizeTitle->Wrap(-1);
	HB_GridSize->Add(Txt_GridSizeTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	Sld_GridSize = new wxSlider(VSB_Grid->GetStaticBox(), wxID_SLDGRIDSIZE, 10, 4, 50, wxDefaultPosition, wxDefaultSize, wxSL_HORIZONTAL | wxSL_LABELS);
	HB_GridSize->Add(Sld_GridSize, 1, wxALL, 5);


	VSB_Grid->Add(HB_GridSize, 0, wxEXPAND, 5);


	VB_MainPanelSizer->Add(VSB_Grid, 0, wxEXPAND, 5);


	this->SetSizer(VB_MainPanelSizer);
	this->Layout();
	VB_MainPanelSizer->Fit(this);
}

P_LayToolsPanel::~P_LayToolsPanel()
{}
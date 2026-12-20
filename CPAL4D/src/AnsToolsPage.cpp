#include "AnsToolsPage.h"

///////////////////////////////////////////////////////////////////////////

P_AnsToolsPanel::P_AnsToolsPanel(wxWindow* parent, wxWindowID id, const wxPoint& pos, const wxSize& size, long style, const wxString& name) : wxPanel(parent, id, pos, size, style, name)
{
	wxBoxSizer* VB_MainPanelSizer;
	VB_MainPanelSizer = new wxBoxSizer(wxVERTICAL);

	wxStaticBoxSizer* VB_LayersAns;
	VB_LayersAns = new wxStaticBoxSizer(new wxStaticBox(this, wxID_VBLAYERSANS, _("Vrstvy")), wxVERTICAL);

	VB_LayersAns->SetMinSize(wxSize(-1, 125));
	LsB_LayersList = new wxListBox(VB_LayersAns->GetStaticBox(), wxID_LSBLAYERSLIST, wxDefaultPosition, wxDefaultSize, 0, NULL, wxLB_ALWAYS_SB);
	VB_LayersAns->Add(LsB_LayersList, 1, wxALL | wxEXPAND, 5);


	VB_MainPanelSizer->Add(VB_LayersAns, 0, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_Preview;
	VSB_Preview = new wxStaticBoxSizer(new wxStaticBox(this, wxID_VSBPREVIEW, _("Náhled")), wxVERTICAL);

	Txt_PreviewText = new wxStaticText(VSB_Preview->GetStaticBox(), wxID_TXTPPREVIEWTEXT, _("Ahoj tady Čtyřlístek!"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_PreviewText->Wrap(-1);
	VSB_Preview->Add(Txt_PreviewText, 0, wxALL | wxALIGN_CENTER_HORIZONTAL, 5);


	VB_MainPanelSizer->Add(VSB_Preview, 0, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_Position;
	VSB_Position = new wxStaticBoxSizer(new wxStaticBox(this, wxID_VSBPOSITION, _("Pozice")), wxVERTICAL);

	wxBoxSizer* HB_XPosition;
	HB_XPosition = new wxBoxSizer(wxHORIZONTAL);

	Txt_XPosTitle = new wxStaticText(VSB_Position->GetStaticBox(), wxID_TXTXPOSTITLE, _("Pozice X:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_XPosTitle->Wrap(-1);
	HB_XPosition->Add(Txt_XPosTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_XPos = new wxSpinCtrl(VSB_Position->GetStaticBox(), wxID_SPNCTRLXPOS, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 9999, 0);
	HB_XPosition->Add(SpnCtrl_XPos, 1, wxALL, 5);


	VSB_Position->Add(HB_XPosition, 1, wxEXPAND, 5);

	SplitterXYPos = new wxStaticLine(VSB_Position->GetStaticBox(), wxID_SPLITTERXYPOS, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Position->Add(SplitterXYPos, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_YPosition;
	HB_YPosition = new wxBoxSizer(wxHORIZONTAL);

	Txt_YPosTitle = new wxStaticText(VSB_Position->GetStaticBox(), wxID_TXTYPOSTITLE, _("Pozice Y:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_YPosTitle->Wrap(-1);
	HB_YPosition->Add(Txt_YPosTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_YPos = new wxSpinCtrl(VSB_Position->GetStaticBox(), wxID_SPNCTRLYPOS, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 9999, 0);
	HB_YPosition->Add(SpnCtrl_YPos, 1, wxALL, 5);


	VSB_Position->Add(HB_YPosition, 1, wxEXPAND, 5);


	VB_MainPanelSizer->Add(VSB_Position, 0, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_Audio;
	VSB_Audio = new wxStaticBoxSizer(new wxStaticBox(this, wxID_VSBAUDIO, _("Zvuk")), wxVERTICAL);

	Txt_StereoPanTitle = new wxStaticText(VSB_Audio->GetStaticBox(), wxID_TXTSTEREOPANTITLE, _("Vyvážení zvuku"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_StereoPanTitle->Wrap(-1);
	VSB_Audio->Add(Txt_StereoPanTitle, 0, wxALL | wxALIGN_CENTER_HORIZONTAL, 5);

	SplitterStereoPan = new wxStaticLine(VSB_Audio->GetStaticBox(), wxID_SPLITTERSTEREOPAN, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Audio->Add(SplitterStereoPan, 0, wxEXPAND | wxALL, 5);

	Sld_StereoPan = new wxSlider(VSB_Audio->GetStaticBox(), wxID_SLDSTEREOPAN, 0, -9999, 9999, wxDefaultPosition, wxDefaultSize, wxSL_BOTH | wxSL_HORIZONTAL);
	VSB_Audio->Add(Sld_StereoPan, 0, wxALL | wxEXPAND, 5);

	wxBoxSizer* HB_StereoPan;
	HB_StereoPan = new wxBoxSizer(wxHORIZONTAL);

	Txt_StereoCenterTitle = new wxStaticText(VSB_Audio->GetStaticBox(), wxID_TXTSTEREOCENTERTITLE, _("Střed:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_StereoCenterTitle->Wrap(-1);
	HB_StereoPan->Add(Txt_StereoCenterTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_StereoCenter = new wxSpinCtrl(VSB_Audio->GetStaticBox(), wxID_SPNCTRLSTEREOCENTER, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, -9999, 9999, 0);
	HB_StereoPan->Add(SpnCtrl_StereoCenter, 1, wxALL, 5);

	Btn_Center = new wxButton(VSB_Audio->GetStaticBox(), wxID_BTNCENTER, _("Vystředit"), wxDefaultPosition, wxDefaultSize, 0);
	HB_StereoPan->Add(Btn_Center, 0, wxALL, 5);


	VSB_Audio->Add(HB_StereoPan, 1, wxEXPAND, 5);


	VB_MainPanelSizer->Add(VSB_Audio, 0, wxEXPAND, 5);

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

P_AnsToolsPanel::~P_AnsToolsPanel()
{}

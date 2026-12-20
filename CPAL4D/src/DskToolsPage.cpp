#include "DskToolsPage.h"

///////////////////////////////////////////////////////////////////////////

P_DskToolsPanel::P_DskToolsPanel(wxWindow* parent, wxWindowID id, const wxPoint& pos, const wxSize& size, long style, const wxString& name) : wxPanel(parent, id, pos, size, style, name)
{
	wxBoxSizer* VB_MainPanelSizer;
	VB_MainPanelSizer = new wxBoxSizer(wxVERTICAL);

	wxStaticBoxSizer* VSB_Layers;
	VSB_Layers = new wxStaticBoxSizer(new wxStaticBox(this, wxID_VSBLAYERS, _("Výběr vrstvy")), wxVERTICAL);

	LstCtrl_LayerList = new wxListCtrl(VSB_Layers->GetStaticBox(), wxID_LSTCTRLLAYERLIST, wxDefaultPosition, wxDefaultSize, wxLC_HRULES | wxLC_NO_HEADER | wxLC_REPORT | wxLC_SINGLE_SEL);
	VSB_Layers->Add(LstCtrl_LayerList, 1, wxALL | wxEXPAND, 5);


	VB_MainPanelSizer->Add(VSB_Layers, 1, wxEXPAND, 5);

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

P_DskToolsPanel::~P_DskToolsPanel()
{}
#include "FltToolsPage.h"

///////////////////////////////////////////////////////////////////////////

P_FltToolsPanel::P_FltToolsPanel(wxWindow* parent, wxWindowID id, const wxPoint& pos, const wxSize& size, long style, const wxString& name) : wxPanel(parent, id, pos, size, style, name)
{
	wxBoxSizer* VB_MainPanelSizer;
	VB_MainPanelSizer = new wxBoxSizer(wxVERTICAL);

	wxStaticBoxSizer* VB_ControlsSizer;
	VB_ControlsSizer = new wxStaticBoxSizer(new wxStaticBox(this, wxID_VBCONTROLSSIZER, _("Aktivní nástroj")), wxVERTICAL);

	RdBtn_SelectFilter = new wxRadioButton(VB_ControlsSizer->GetStaticBox(), wxID_RDBTNSELECTFILTER, _("Výběr a posun filtrů"), wxDefaultPosition, wxDefaultSize, 0);
	VB_ControlsSizer->Add(RdBtn_SelectFilter, 0, wxALL, 5);

	wxStaticBoxSizer* VSB_CreateFilterSizer;
	VSB_CreateFilterSizer = new wxStaticBoxSizer(new wxStaticBox(VB_ControlsSizer->GetStaticBox(), wxID_VSBCREATEFILTERSIZER, _("Tvorba filtrů")), wxVERTICAL);

	RdBtn_CreatePolygonFilter = new wxRadioButton(VSB_CreateFilterSizer->GetStaticBox(), wxID_RDBTNCREATEPOLYGONPFILTER, _("Vytvořit nový filtr"), wxDefaultPosition, wxDefaultSize, 0);
	VSB_CreateFilterSizer->Add(RdBtn_CreatePolygonFilter, 0, wxALL, 5);


	VB_ControlsSizer->Add(VSB_CreateFilterSizer, 1, wxEXPAND, 5);


	VB_MainPanelSizer->Add(VB_ControlsSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_LayersSizer;
	VSB_LayersSizer = new wxStaticBoxSizer(new wxStaticBox(this, wxID_VSBLYAERSSIZER, _("Filtry")), wxVERTICAL);

	LsB_Layers = new wxListBox(VSB_LayersSizer->GetStaticBox(), wxID_LSBLAYERS, wxDefaultPosition, wxDefaultSize, 0, NULL, wxLB_ALWAYS_SB);
	LsB_Layers->SetMinSize(wxSize(-1, 80));

	VSB_LayersSizer->Add(LsB_Layers, 1, wxALL | wxEXPAND, 5);

	wxBoxSizer* VB_DeleteFilterSizer;
	VB_DeleteFilterSizer = new wxBoxSizer(wxVERTICAL);

	Btn_DeleteFilter = new wxButton(VSB_LayersSizer->GetStaticBox(), wxID_BTNDELETEFILTER, _("Smazat filtr"), wxDefaultPosition, wxDefaultSize, 0);
	VB_DeleteFilterSizer->Add(Btn_DeleteFilter, 0, wxALL | wxALIGN_CENTER_HORIZONTAL, 5);


	VSB_LayersSizer->Add(VB_DeleteFilterSizer, 0, wxEXPAND, 5);


	VB_MainPanelSizer->Add(VSB_LayersSizer, 1, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_FilterOptionsSizer;
	VSB_FilterOptionsSizer = new wxStaticBoxSizer(new wxStaticBox(this, wxID_VSBFILTEROPTIONSSIZER, _("Vlastnosti filtru")), wxVERTICAL);

	wxBoxSizer* HB_FilterIdSizer;
	HB_FilterIdSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_FilterIdTitle = new wxStaticText(VSB_FilterOptionsSizer->GetStaticBox(), wxID_TXTFILTERIDTITLE, _("ID filtru:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_FilterIdTitle->Wrap(-1);
	HB_FilterIdSizer->Add(Txt_FilterIdTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_FilterID = new wxSpinCtrl(VSB_FilterOptionsSizer->GetStaticBox(), wxID_SPNCTRLFILTERID, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_FilterIdSizer->Add(SpnCtrl_FilterID, 1, wxALL, 5);


	VSB_FilterOptionsSizer->Add(HB_FilterIdSizer, 0, wxEXPAND, 5);

	SplitterFilterIdRadius = new wxStaticLine(VSB_FilterOptionsSizer->GetStaticBox(), wxID_SPLITTERFILTERIDRADIUS, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_FilterOptionsSizer->Add(SplitterFilterIdRadius, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_FilterRadiusSizer;
	HB_FilterRadiusSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_FilterRadiusTitle = new wxStaticText(VSB_FilterOptionsSizer->GetStaticBox(), wxID_TXTFILTERRADIUSTITLE, _("Poloměr přechodu:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_FilterRadiusTitle->Wrap(-1);
	HB_FilterRadiusSizer->Add(Txt_FilterRadiusTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_FilterId = new wxSpinCtrl(VSB_FilterOptionsSizer->GetStaticBox(), wxID_SPNCTRLFILTERID, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 9999, 0);
	HB_FilterRadiusSizer->Add(SpnCtrl_FilterId, 1, wxALL, 5);


	VSB_FilterOptionsSizer->Add(HB_FilterRadiusSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_BlendMode;
	VSB_BlendMode = new wxStaticBoxSizer(new wxStaticBox(VSB_FilterOptionsSizer->GetStaticBox(), wxID_VSBBLENDMODE, _("Režim prolnutí")), wxVERTICAL);

	wxBoxSizer* HB_GradientPolygon;
	HB_GradientPolygon = new wxBoxSizer(wxVERTICAL);

	ChcB_GradientPolygon = new wxCheckBox(VSB_BlendMode->GetStaticBox(), wxID_CHCBGRADIENTPOLYGON, _("Aktivovat přechod mezi filtry:"), wxDefaultPosition, wxDefaultSize, wxALIGN_RIGHT);
	HB_GradientPolygon->Add(ChcB_GradientPolygon, 1, wxALL, 5);


	VSB_BlendMode->Add(HB_GradientPolygon, 0, wxEXPAND, 5);

	SplitterFlagGradient = new wxStaticLine(VSB_BlendMode->GetStaticBox(), wxID_SPLITTERFLAGGRADIENT, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_BlendMode->Add(SplitterFlagGradient, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_BlendMode;
	HB_BlendMode = new wxBoxSizer(wxHORIZONTAL);

	Txt_BlendModeTitle = new wxStaticText(VSB_BlendMode->GetStaticBox(), wxID_TXTBLENDMODETITLE, _("Prolnutí:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_BlendModeTitle->Wrap(-1);
	HB_BlendMode->Add(Txt_BlendModeTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxString ChC_BlendModeChoices[] = { _("0 : Tvrdý okraj"), _("1: Horizontální osa Y"), _("2: Vertikální osa Y"), _("3: Radiální středový") };
	int ChC_BlendModeNChoices = sizeof(ChC_BlendModeChoices) / sizeof(wxString);
	ChC_BlendMode = new wxChoice(VSB_BlendMode->GetStaticBox(), wxID_CHCBLENDMODE, wxDefaultPosition, wxDefaultSize, ChC_BlendModeNChoices, ChC_BlendModeChoices, 0);
	ChC_BlendMode->SetSelection(0);
	HB_BlendMode->Add(ChC_BlendMode, 1, wxALL, 5);


	VSB_BlendMode->Add(HB_BlendMode, 0, wxEXPAND, 5);


	VSB_FilterOptionsSizer->Add(VSB_BlendMode, 0, wxEXPAND, 5);

	SplitterIDFlagFlt = new wxStaticLine(VSB_FilterOptionsSizer->GetStaticBox(), wxID_SPLITTERIDFLAGFLT, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_FilterOptionsSizer->Add(SplitterIDFlagFlt, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_FilterFlags;
	HB_FilterFlags = new wxBoxSizer(wxHORIZONTAL);

	Txt_FilterFlagTitle = new wxStaticText(VSB_FilterOptionsSizer->GetStaticBox(), wxID_TXTFILTERFLAGTITLE, _("Flag filtru:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_FilterFlagTitle->Wrap(-1);
	HB_FilterFlags->Add(Txt_FilterFlagTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_FilterFlag = new wxSpinCtrl(VSB_FilterOptionsSizer->GetStaticBox(), wxID_SPNCTRLFILTERFLAG, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, -1, 9999, -1);
	HB_FilterFlags->Add(SpnCtrl_FilterFlag, 1, wxALL | wxALIGN_CENTER_VERTICAL, 5);


	VSB_FilterOptionsSizer->Add(HB_FilterFlags, 0, wxEXPAND, 5);

	SplitterFlagColor = new wxStaticLine(VSB_FilterOptionsSizer->GetStaticBox(), wxID_SPLITTERFLAGCOLOR, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_FilterOptionsSizer->Add(SplitterFlagColor, 0, wxEXPAND | wxALL, 5);

	wxStaticBoxSizer* VSB_FilterColors;
	VSB_FilterColors = new wxStaticBoxSizer(new wxStaticBox(VSB_FilterOptionsSizer->GetStaticBox(), wxID_VSBFILTERCOLORS, _("Barvy")), wxVERTICAL);

	wxBoxSizer* VB_FilterColorFill;
	VB_FilterColorFill = new wxBoxSizer(wxVERTICAL);

	Txt_FillColor = new wxStaticText(VSB_FilterColors->GetStaticBox(), wxID_TXTFILLCOLOR, _("Barva výplně"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_FillColor->Wrap(-1);
	VB_FilterColorFill->Add(Txt_FillColor, 0, wxALL | wxALIGN_CENTER_HORIZONTAL, 5);

	VP_FilterColorFill = new wxPanel(VSB_FilterColors->GetStaticBox(), wxID_VPFILTERCOLORFILL, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	VB_FilterColorFill->Add(VP_FilterColorFill, 0, wxEXPAND | wxALL, 5);


	VSB_FilterColors->Add(VB_FilterColorFill, 1, wxEXPAND, 5);

	SplitterColors = new wxStaticLine(VSB_FilterColors->GetStaticBox(), wxID_SPLITTERCOLORS, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	VSB_FilterColors->Add(SplitterColors, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* VB_FilterColorEdge;
	VB_FilterColorEdge = new wxBoxSizer(wxVERTICAL);

	Txt_EgdeColor = new wxStaticText(VSB_FilterColors->GetStaticBox(), wxID_TXTEDGECOLOR, _("Barva okraje"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_EgdeColor->Wrap(-1);
	VB_FilterColorEdge->Add(Txt_EgdeColor, 0, wxALL | wxALIGN_CENTER_HORIZONTAL, 5);

	VP_FilterColorEdge = new wxPanel(VSB_FilterColors->GetStaticBox(), wxID_VPFILTERCOLOREDGE, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	VB_FilterColorEdge->Add(VP_FilterColorEdge, 1, wxEXPAND | wxALL, 5);


	VSB_FilterColors->Add(VB_FilterColorEdge, 1, wxEXPAND, 5);


	VSB_FilterOptionsSizer->Add(VSB_FilterColors, 1, wxEXPAND, 5);


	VB_MainPanelSizer->Add(VSB_FilterOptionsSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* HSB_Dummy;
	HSB_Dummy = new wxStaticBoxSizer(new wxStaticBox(this, wxID_HSBDUMMY, _("Dummy postava")), wxHORIZONTAL);

	Txt_DummyTitle = new wxStaticText(HSB_Dummy->GetStaticBox(), wxID_TXTDUMMYTITLE, _("Vzhled postavy:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_DummyTitle->Wrap(-1);
	HSB_Dummy->Add(Txt_DummyTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxString ChC_DummyChoices[] = { _("Myšpulín"), _("Bobík"), _("Finka"), _("Pinďa") };
	int ChC_DummyNChoices = sizeof(ChC_DummyChoices) / sizeof(wxString);
	ChC_Dummy = new wxChoice(HSB_Dummy->GetStaticBox(), wxID_CHCDUMMY, wxDefaultPosition, wxDefaultSize, ChC_DummyNChoices, ChC_DummyChoices, 0);
	ChC_Dummy->SetSelection(0);
	HSB_Dummy->Add(ChC_Dummy, 1, wxALL, 5);


	VB_MainPanelSizer->Add(HSB_Dummy, 0, wxEXPAND, 5);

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

P_FltToolsPanel::~P_FltToolsPanel()
{}
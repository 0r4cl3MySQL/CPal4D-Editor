#include "PthToolsPage.h"

///////////////////////////////////////////////////////////////////////////


P_PthToolsPanel::P_PthToolsPanel(wxWindow* parent, wxWindowID id, const wxPoint& pos, const wxSize& size, long style, const wxString& name) : wxPanel(parent, id, pos, size, style, name)
{
	wxBoxSizer* VB_MainPanelSizer;
	VB_MainPanelSizer = new wxBoxSizer(wxVERTICAL);

	wxStaticBoxSizer* VB_ControlsSizer;
	VB_ControlsSizer = new wxStaticBoxSizer(new wxStaticBox(this, wxID_VBCONTROLSSIZER, _("Aktivní nástroj")), wxVERTICAL);

	RdBtn_SelectHitbox = new wxRadioButton(VB_ControlsSizer->GetStaticBox(), wxID_RDBTNSELECTHITBOX, _("Výběr a posun uzlů"), wxDefaultPosition, wxDefaultSize, 0);
	VB_ControlsSizer->Add(RdBtn_SelectHitbox, 0, wxALL, 5);

	wxStaticBoxSizer* VSB_CreatePathSizer;
	VSB_CreatePathSizer = new wxStaticBoxSizer(new wxStaticBox(VB_ControlsSizer->GetStaticBox(), wxID_VSBCREATEPATHSIZER, _("Tvorba cest")), wxVERTICAL);

	RdBtn_CreatePolygonPath = new wxRadioButton(VSB_CreatePathSizer->GetStaticBox(), wxID_RDBTNCREATEPOLYGONPATH, _("Vytvořit polygon"), wxDefaultPosition, wxDefaultSize, 0);
	VSB_CreatePathSizer->Add(RdBtn_CreatePolygonPath, 0, wxALL, 5);

	RdBtn_CreateLinePath = new wxRadioButton(VSB_CreatePathSizer->GetStaticBox(), wxID_RDBTNCREATELINEPATH, _("Vytvořit linku"), wxDefaultPosition, wxDefaultSize, 0);
	VSB_CreatePathSizer->Add(RdBtn_CreateLinePath, 0, wxALL, 5);

	RdBtn_CreateNoGoPath = new wxRadioButton(VSB_CreatePathSizer->GetStaticBox(), wxID_RDBTNCREATENOGOPATH, _("Vytvořit \"NO-GO\" zónu"), wxDefaultPosition, wxDefaultSize, 0);
	VSB_CreatePathSizer->Add(RdBtn_CreateNoGoPath, 0, wxALL, 5);


	VB_ControlsSizer->Add(VSB_CreatePathSizer, 1, wxEXPAND, 5);


	VB_MainPanelSizer->Add(VB_ControlsSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_LayersSizer;
	VSB_LayersSizer = new wxStaticBoxSizer(new wxStaticBox(this, wxID_VSBLYAERSSIZER, _("Cesty")), wxVERTICAL);

	LsB_Layers = new wxListBox(VSB_LayersSizer->GetStaticBox(), wxID_LSBLAYERS, wxDefaultPosition, wxDefaultSize, 0, NULL, wxLB_ALWAYS_SB);
	VSB_LayersSizer->Add(LsB_Layers, 1, wxALL | wxEXPAND, 5);

	wxBoxSizer* VB_DeletePathSizer;
	VB_DeletePathSizer = new wxBoxSizer(wxVERTICAL);

	Btn_DeletePath = new wxButton(VSB_LayersSizer->GetStaticBox(), wxID_BTNDELETEPATH, _("Smazat cestu"), wxDefaultPosition, wxDefaultSize, 0);
	VB_DeletePathSizer->Add(Btn_DeletePath, 0, wxALL | wxALIGN_CENTER_HORIZONTAL, 5);


	VSB_LayersSizer->Add(VB_DeletePathSizer, 0, wxEXPAND, 5);


	VB_MainPanelSizer->Add(VSB_LayersSizer, 1, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_NoGoZonesSizer;
	VSB_NoGoZonesSizer = new wxStaticBoxSizer(new wxStaticBox(this, wxID_VSBNOGOZONESIZER, _("NO-GO zóny")), wxVERTICAL);

	LsB_NoGoZones = new wxListBox(VSB_NoGoZonesSizer->GetStaticBox(), wxID_LSBNOGOZONES, wxDefaultPosition, wxDefaultSize, 0, NULL, wxLB_ALWAYS_SB);
	VSB_NoGoZonesSizer->Add(LsB_NoGoZones, 1, wxALL | wxEXPAND, 5);

	wxBoxSizer* VB_RemoveNoGoSizer;
	VB_RemoveNoGoSizer = new wxBoxSizer(wxVERTICAL);

	Btn_RemoveNoGoZone = new wxButton(VSB_NoGoZonesSizer->GetStaticBox(), wxID_BTNREMOVENOGOZONE, _("Smazat \"NO-GO\" zónu"), wxDefaultPosition, wxDefaultSize, 0);
	VB_RemoveNoGoSizer->Add(Btn_RemoveNoGoZone, 0, wxALL | wxALIGN_CENTER_HORIZONTAL, 5);


	VSB_NoGoZonesSizer->Add(VB_RemoveNoGoSizer, 0, wxEXPAND, 5);


	VB_MainPanelSizer->Add(VSB_NoGoZonesSizer, 1, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_PathOptionsSizer;
	VSB_PathOptionsSizer = new wxStaticBoxSizer(new wxStaticBox(this, wxID_VSBPATHOPTIONSSIZER, _("Vlastnosti cesty")), wxVERTICAL);

	wxBoxSizer* HB_ScaleTopSizer;
	HB_ScaleTopSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_TopScaleTitle = new wxStaticText(VSB_PathOptionsSizer->GetStaticBox(), wxID_TXTTOPSCALETITLE, _("Velikost v dálce (horní okraj obrazovky):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_TopScaleTitle->Wrap(-1);
	HB_ScaleTopSizer->Add(Txt_TopScaleTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_TopScale = new wxSpinCtrl(VSB_PathOptionsSizer->GetStaticBox(), wxID_SPNCTRLTOPSCALE, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 9999, 0);
	HB_ScaleTopSizer->Add(SpnCtrl_TopScale, 1, wxALL, 5);


	VSB_PathOptionsSizer->Add(HB_ScaleTopSizer, 1, wxEXPAND, 5);

	SplitterTopBottomScale = new wxStaticLine(VSB_PathOptionsSizer->GetStaticBox(), wxID_SPLITTERTOPBOTTOMSCALE, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_PathOptionsSizer->Add(SplitterTopBottomScale, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_ScaleBottomSizer;
	HB_ScaleBottomSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_BottomScaleTitle = new wxStaticText(VSB_PathOptionsSizer->GetStaticBox(), wxID_TXTBOTTOMSCALETITLE, _("Velikost na blízko (dolní okraj obrazovky):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_BottomScaleTitle->Wrap(-1);
	HB_ScaleBottomSizer->Add(Txt_BottomScaleTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_BottomScale = new wxSpinCtrl(VSB_PathOptionsSizer->GetStaticBox(), wxID_SPNCTRLBOTTOMSCALE, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 9999, 0);
	HB_ScaleBottomSizer->Add(SpnCtrl_BottomScale, 1, wxALL, 5);


	VSB_PathOptionsSizer->Add(HB_ScaleBottomSizer, 1, wxEXPAND, 5);

	SplitterBottomRadiusScale = new wxStaticLine(VSB_PathOptionsSizer->GetStaticBox(), wxID_SPLITTERBOTTOMRADIUSSCALE, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_PathOptionsSizer->Add(SplitterBottomRadiusScale, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_ScaleRadiusSizer;
	HB_ScaleRadiusSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_ConnectionRadiusTitle = new wxStaticText(VSB_PathOptionsSizer->GetStaticBox(), wxID_TXTCONNECTIONRADIUSTITLE, _("Rádius velikosti postavy:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ConnectionRadiusTitle->Wrap(-1);
	HB_ScaleRadiusSizer->Add(Txt_ConnectionRadiusTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_RadiusScale = new wxSpinCtrl(VSB_PathOptionsSizer->GetStaticBox(), wxID_SPNCTRLRADIUSSCALE, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 9999, 0);
	HB_ScaleRadiusSizer->Add(SpnCtrl_RadiusScale, 1, wxALL, 5);


	VSB_PathOptionsSizer->Add(HB_ScaleRadiusSizer, 1, wxEXPAND, 5);

	SplitterScaleType = new wxStaticLine(VSB_PathOptionsSizer->GetStaticBox(), wxID_SPLITTERSCALETYPE, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_PathOptionsSizer->Add(SplitterScaleType, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_PathTypeSizer;
	HB_PathTypeSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_PathTypeTitle = new wxStaticText(VSB_PathOptionsSizer->GetStaticBox(), wxID_TXTPATHTYPETITLE, _("Typ cesty (0 = STOP, 1 = Linka, 5 = Polygon):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_PathTypeTitle->Wrap(-1);
	HB_PathTypeSizer->Add(Txt_PathTypeTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxString ChC_PathTypeChoices[] = { _("0"), _("1"), _("5"), wxEmptyString };
	int ChC_PathTypeNChoices = sizeof(ChC_PathTypeChoices) / sizeof(wxString);
	ChC_PathType = new wxChoice(VSB_PathOptionsSizer->GetStaticBox(), wxID_CHCPATHTYPE, wxDefaultPosition, wxDefaultSize, ChC_PathTypeNChoices, ChC_PathTypeChoices, 0);
	ChC_PathType->SetSelection(0);
	HB_PathTypeSizer->Add(ChC_PathType, 1, wxALL, 5);


	VSB_PathOptionsSizer->Add(HB_PathTypeSizer, 1, wxEXPAND, 5);


	VB_MainPanelSizer->Add(VSB_PathOptionsSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_ConnectionMatrixPath;
	VSB_ConnectionMatrixPath = new wxStaticBoxSizer(new wxStaticBox(this, wxID_VSBCONNECTIONMATRIXTYPE, _("Matice propojení cest - ID cesty")), wxVERTICAL);

	wxBoxSizer* HB_Martix03Sizer;
	HB_Martix03Sizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_ID00Con = new wxStaticText(VSB_ConnectionMatrixPath->GetStaticBox(), wxID_TXTID00CON, _("ID-00:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ID00Con->Wrap(-1);
	HB_Martix03Sizer->Add(Txt_ID00Con, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_ID00Con = new wxSpinCtrl(VSB_ConnectionMatrixPath->GetStaticBox(), wxID_SPNCTRLID00CON, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, -1, 20, -1);
	HB_Martix03Sizer->Add(SpnCtrl_ID00Con, 0, wxALL, 5);


	HB_Martix03Sizer->Add(0, 0, 1, wxEXPAND, 5);

	SplitterID01 = new wxStaticLine(VSB_ConnectionMatrixPath->GetStaticBox(), wxID_ANY, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_Martix03Sizer->Add(SplitterID01, 0, wxEXPAND | wxALL, 5);


	HB_Martix03Sizer->Add(0, 0, 1, wxEXPAND, 5);

	Txt_ID01Con = new wxStaticText(VSB_ConnectionMatrixPath->GetStaticBox(), wxID_TXTID01CON, _("ID-01:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ID01Con->Wrap(-1);
	HB_Martix03Sizer->Add(Txt_ID01Con, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_ID01Con = new wxSpinCtrl(VSB_ConnectionMatrixPath->GetStaticBox(), wxID_SPNCTRLID01CON, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, -1, 20, -1);
	HB_Martix03Sizer->Add(SpnCtrl_ID01Con, 0, wxALL, 5);


	HB_Martix03Sizer->Add(0, 0, 1, wxEXPAND, 5);

	SplitterID12 = new wxStaticLine(VSB_ConnectionMatrixPath->GetStaticBox(), wxID_SPLITTERID12, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_Martix03Sizer->Add(SplitterID12, 0, wxEXPAND | wxALL, 5);


	HB_Martix03Sizer->Add(0, 0, 1, wxEXPAND, 5);

	Txt_ID02Con = new wxStaticText(VSB_ConnectionMatrixPath->GetStaticBox(), wxID_TXTID02CON, _("ID-02:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ID02Con->Wrap(-1);
	HB_Martix03Sizer->Add(Txt_ID02Con, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_ID02Con = new wxSpinCtrl(VSB_ConnectionMatrixPath->GetStaticBox(), wxID_SPNCTRLID02CON, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, -1, 20, -1);
	HB_Martix03Sizer->Add(SpnCtrl_ID02Con, 0, wxALL, 5);


	HB_Martix03Sizer->Add(0, 0, 1, wxEXPAND, 5);

	SplitterID23 = new wxStaticLine(VSB_ConnectionMatrixPath->GetStaticBox(), wxID_SPLITTERID23, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_Martix03Sizer->Add(SplitterID23, 0, wxEXPAND | wxALL, 5);


	HB_Martix03Sizer->Add(0, 0, 1, wxEXPAND, 5);

	Txt_ID03Con = new wxStaticText(VSB_ConnectionMatrixPath->GetStaticBox(), wxID_TXTID03CON, _("ID-03:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ID03Con->Wrap(-1);
	HB_Martix03Sizer->Add(Txt_ID03Con, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_ID03Con = new wxSpinCtrl(VSB_ConnectionMatrixPath->GetStaticBox(), wxID_SPNCTRLID03CON, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, -1, 20, -1);
	HB_Martix03Sizer->Add(SpnCtrl_ID03Con, 0, wxALL, 5);


	VSB_ConnectionMatrixPath->Add(HB_Martix03Sizer, 0, wxEXPAND, 5);

	SplitterID03 = new wxStaticLine(VSB_ConnectionMatrixPath->GetStaticBox(), wxID_SPLITTERID03, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_ConnectionMatrixPath->Add(SplitterID03, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_Martix47Sizer;
	HB_Martix47Sizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_ID04Con = new wxStaticText(VSB_ConnectionMatrixPath->GetStaticBox(), wxID_TXTID04CON, _("ID-04:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ID04Con->Wrap(-1);
	HB_Martix47Sizer->Add(Txt_ID04Con, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_ID04Con = new wxSpinCtrl(VSB_ConnectionMatrixPath->GetStaticBox(), wxID_SPNCTRLID04CON, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, -1, 20, -1);
	HB_Martix47Sizer->Add(SpnCtrl_ID04Con, 0, wxALL, 5);


	HB_Martix47Sizer->Add(0, 0, 1, wxEXPAND, 5);

	SplitterID45 = new wxStaticLine(VSB_ConnectionMatrixPath->GetStaticBox(), wxID_SPLITTERID45, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_Martix47Sizer->Add(SplitterID45, 0, wxEXPAND | wxALL, 5);


	HB_Martix47Sizer->Add(0, 0, 1, wxEXPAND, 5);

	Txt_ID05Con = new wxStaticText(VSB_ConnectionMatrixPath->GetStaticBox(), wxID_TXTID05CON, _("ID-05:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ID05Con->Wrap(-1);
	HB_Martix47Sizer->Add(Txt_ID05Con, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_ID05Con = new wxSpinCtrl(VSB_ConnectionMatrixPath->GetStaticBox(), wxID_SPNCTRLID05CON, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, -1, 20, -1);
	HB_Martix47Sizer->Add(SpnCtrl_ID05Con, 0, wxALL, 5);


	HB_Martix47Sizer->Add(0, 0, 1, wxEXPAND, 5);

	SplitterID56 = new wxStaticLine(VSB_ConnectionMatrixPath->GetStaticBox(), wxID_SPLITTERID56, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL | wxLI_VERTICAL);
	HB_Martix47Sizer->Add(SplitterID56, 0, wxEXPAND | wxALL, 5);


	HB_Martix47Sizer->Add(0, 0, 1, wxEXPAND, 5);

	Txt_ID06Con = new wxStaticText(VSB_ConnectionMatrixPath->GetStaticBox(), wxID_TXTID06CON, _("ID-06:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ID06Con->Wrap(-1);
	HB_Martix47Sizer->Add(Txt_ID06Con, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_ID06Con = new wxSpinCtrl(VSB_ConnectionMatrixPath->GetStaticBox(), wxID_SPNCTRLID06CON, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, -1, 20, -1);
	HB_Martix47Sizer->Add(SpnCtrl_ID06Con, 0, wxALL, 5);


	HB_Martix47Sizer->Add(0, 0, 1, wxEXPAND, 5);

	SplitterID67 = new wxStaticLine(VSB_ConnectionMatrixPath->GetStaticBox(), wxID_SPLITTERID67, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_Martix47Sizer->Add(SplitterID67, 0, wxEXPAND | wxALL, 5);


	HB_Martix47Sizer->Add(0, 0, 1, wxEXPAND, 5);

	Txt_ID07Con = new wxStaticText(VSB_ConnectionMatrixPath->GetStaticBox(), wxID_ANY, _("ID-07:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ID07Con->Wrap(-1);
	HB_Martix47Sizer->Add(Txt_ID07Con, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_ID07Con = new wxSpinCtrl(VSB_ConnectionMatrixPath->GetStaticBox(), wxID_SPNCTRLID07CON, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, -1, 20, -1);
	HB_Martix47Sizer->Add(SpnCtrl_ID07Con, 0, wxALL, 5);


	VSB_ConnectionMatrixPath->Add(HB_Martix47Sizer, 0, wxEXPAND, 5);

	SplitterID47 = new wxStaticLine(VSB_ConnectionMatrixPath->GetStaticBox(), wxID_SPLITTERID47, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_ConnectionMatrixPath->Add(SplitterID47, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_Martix811Sizer;
	HB_Martix811Sizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_ID08Con = new wxStaticText(VSB_ConnectionMatrixPath->GetStaticBox(), wxID_TXTID08CON, _("ID-08:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ID08Con->Wrap(-1);
	HB_Martix811Sizer->Add(Txt_ID08Con, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_ID08Con = new wxSpinCtrl(VSB_ConnectionMatrixPath->GetStaticBox(), wxID_SPNCTRLID08CON, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, -1, 20, -1);
	HB_Martix811Sizer->Add(SpnCtrl_ID08Con, 0, wxALL, 5);


	HB_Martix811Sizer->Add(0, 0, 1, wxEXPAND, 5);

	SplitterID89 = new wxStaticLine(VSB_ConnectionMatrixPath->GetStaticBox(), wxID_SPLITTERID89, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL | wxLI_VERTICAL);
	HB_Martix811Sizer->Add(SplitterID89, 0, wxEXPAND | wxALL, 5);


	HB_Martix811Sizer->Add(0, 0, 1, wxEXPAND, 5);

	Txt_ID09Con = new wxStaticText(VSB_ConnectionMatrixPath->GetStaticBox(), wxID_TXTID09CON, _("ID-09:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ID09Con->Wrap(-1);
	HB_Martix811Sizer->Add(Txt_ID09Con, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_ID09Con = new wxSpinCtrl(VSB_ConnectionMatrixPath->GetStaticBox(), wxID_SPNCTRLID09CON, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, -1, 20, -1);
	HB_Martix811Sizer->Add(SpnCtrl_ID09Con, 0, wxALL, 5);


	HB_Martix811Sizer->Add(0, 0, 1, wxEXPAND, 5);

	SplitterID910 = new wxStaticLine(VSB_ConnectionMatrixPath->GetStaticBox(), wxID_SPLITTERID910, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_Martix811Sizer->Add(SplitterID910, 0, wxEXPAND | wxALL, 5);


	HB_Martix811Sizer->Add(0, 0, 1, wxEXPAND, 5);

	Txt_ID10Con = new wxStaticText(VSB_ConnectionMatrixPath->GetStaticBox(), wxID_TXTOID10CON, _("ID-10:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ID10Con->Wrap(-1);
	HB_Martix811Sizer->Add(Txt_ID10Con, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_ID10Con = new wxSpinCtrl(VSB_ConnectionMatrixPath->GetStaticBox(), wxID_SPNCTRLID10CON, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, -1, 20, -1);
	HB_Martix811Sizer->Add(SpnCtrl_ID10Con, 0, wxALL, 5);


	HB_Martix811Sizer->Add(0, 0, 1, wxEXPAND, 5);

	SplitterID1011 = new wxStaticLine(VSB_ConnectionMatrixPath->GetStaticBox(), wxID_SPLITTERID1011, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL | wxLI_VERTICAL);
	HB_Martix811Sizer->Add(SplitterID1011, 0, wxEXPAND | wxALL, 5);


	HB_Martix811Sizer->Add(0, 0, 1, wxEXPAND, 5);

	Txt_ID11Con = new wxStaticText(VSB_ConnectionMatrixPath->GetStaticBox(), wxID_TXTID11CON, _("ID-11:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ID11Con->Wrap(-1);
	HB_Martix811Sizer->Add(Txt_ID11Con, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_ID11Con = new wxSpinCtrl(VSB_ConnectionMatrixPath->GetStaticBox(), wxID_SPNCTRLID11CON, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, -1, 20, -1);
	HB_Martix811Sizer->Add(SpnCtrl_ID11Con, 0, wxALL, 5);


	VSB_ConnectionMatrixPath->Add(HB_Martix811Sizer, 0, wxEXPAND, 5);

	SplitterID811 = new wxStaticLine(VSB_ConnectionMatrixPath->GetStaticBox(), wxID_SPLITTERID811, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_ConnectionMatrixPath->Add(SplitterID811, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_Martrix1215Sizer;
	HB_Martrix1215Sizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_ID12Con = new wxStaticText(VSB_ConnectionMatrixPath->GetStaticBox(), wxID_TXTID12CON, _("ID-12:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ID12Con->Wrap(-1);
	HB_Martrix1215Sizer->Add(Txt_ID12Con, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_ID12Con = new wxSpinCtrl(VSB_ConnectionMatrixPath->GetStaticBox(), wxID_SPNCTRLID12CON, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, -1, 20, -1);
	HB_Martrix1215Sizer->Add(SpnCtrl_ID12Con, 0, wxALL, 5);


	HB_Martrix1215Sizer->Add(0, 0, 1, wxEXPAND, 5);

	SplitterID1213 = new wxStaticLine(VSB_ConnectionMatrixPath->GetStaticBox(), wxID_SPLITTERID1213, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_Martrix1215Sizer->Add(SplitterID1213, 0, wxEXPAND | wxALL, 5);


	HB_Martrix1215Sizer->Add(0, 0, 1, wxEXPAND, 5);

	Txt_ID13Con = new wxStaticText(VSB_ConnectionMatrixPath->GetStaticBox(), wxID_TXTID13CON, _("ID-13:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ID13Con->Wrap(-1);
	HB_Martrix1215Sizer->Add(Txt_ID13Con, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_ID13Con = new wxSpinCtrl(VSB_ConnectionMatrixPath->GetStaticBox(), wxID_SPNCTRLID13CON, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, -1, 20, -1);
	HB_Martrix1215Sizer->Add(SpnCtrl_ID13Con, 0, wxALL, 5);


	HB_Martrix1215Sizer->Add(0, 0, 1, wxEXPAND, 5);

	SplitterID1314 = new wxStaticLine(VSB_ConnectionMatrixPath->GetStaticBox(), wxID_SPLITTERID1314, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_Martrix1215Sizer->Add(SplitterID1314, 0, wxEXPAND | wxALL, 5);


	HB_Martrix1215Sizer->Add(0, 0, 1, wxEXPAND, 5);

	Txt_ID14Con = new wxStaticText(VSB_ConnectionMatrixPath->GetStaticBox(), wxID_TXTID14CON, _("ID-14:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ID14Con->Wrap(-1);
	HB_Martrix1215Sizer->Add(Txt_ID14Con, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_ID14Con = new wxSpinCtrl(VSB_ConnectionMatrixPath->GetStaticBox(), wxID_SPNCTRLID14CON, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, -1, 20, -1);
	HB_Martrix1215Sizer->Add(SpnCtrl_ID14Con, 0, wxALL, 5);


	HB_Martrix1215Sizer->Add(0, 0, 1, wxEXPAND, 5);

	SplitterID1415 = new wxStaticLine(VSB_ConnectionMatrixPath->GetStaticBox(), wxID_SPLITTERID1415, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_Martrix1215Sizer->Add(SplitterID1415, 0, wxEXPAND | wxALL, 5);


	HB_Martrix1215Sizer->Add(0, 0, 1, wxEXPAND, 5);

	Txt_ID15Con = new wxStaticText(VSB_ConnectionMatrixPath->GetStaticBox(), wxID_TXTID15CON, _("ID-15:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ID15Con->Wrap(-1);
	HB_Martrix1215Sizer->Add(Txt_ID15Con, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_ID15Con = new wxSpinCtrl(VSB_ConnectionMatrixPath->GetStaticBox(), wxID_SPNCTRLID15CON, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, -1, 20, -1);
	HB_Martrix1215Sizer->Add(SpnCtrl_ID15Con, 0, wxALL, 5);


	VSB_ConnectionMatrixPath->Add(HB_Martrix1215Sizer, 0, wxEXPAND, 5);

	SplitterID1215 = new wxStaticLine(VSB_ConnectionMatrixPath->GetStaticBox(), wxID_SPLITTERID1215, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_ConnectionMatrixPath->Add(SplitterID1215, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_Matrix1619Sizer;
	HB_Matrix1619Sizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_ID16Con = new wxStaticText(VSB_ConnectionMatrixPath->GetStaticBox(), wxID_TXTID16CON, _("ID-16:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ID16Con->Wrap(-1);
	HB_Matrix1619Sizer->Add(Txt_ID16Con, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_ID16Con = new wxSpinCtrl(VSB_ConnectionMatrixPath->GetStaticBox(), wxID_SPNCTRLID16CON, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, -1, 20, -1);
	HB_Matrix1619Sizer->Add(SpnCtrl_ID16Con, 0, wxALL, 5);


	HB_Matrix1619Sizer->Add(0, 0, 1, wxEXPAND, 5);

	SplitterID1617 = new wxStaticLine(VSB_ConnectionMatrixPath->GetStaticBox(), wxID_SPLITTERID1617, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_Matrix1619Sizer->Add(SplitterID1617, 0, wxEXPAND | wxALL, 5);


	HB_Matrix1619Sizer->Add(0, 0, 1, wxEXPAND, 5);

	Txt_ID17Con = new wxStaticText(VSB_ConnectionMatrixPath->GetStaticBox(), wxID_TXTID17CON, _("ID-17:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ID17Con->Wrap(-1);
	HB_Matrix1619Sizer->Add(Txt_ID17Con, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_ID17Con = new wxSpinCtrl(VSB_ConnectionMatrixPath->GetStaticBox(), wxID_SPNCTRLID17CON, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, -1, 20, -1);
	HB_Matrix1619Sizer->Add(SpnCtrl_ID17Con, 0, wxALL, 5);


	HB_Matrix1619Sizer->Add(0, 0, 1, wxEXPAND, 5);

	SplitterID1718 = new wxStaticLine(VSB_ConnectionMatrixPath->GetStaticBox(), wxID_SPLITTERID1718, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_Matrix1619Sizer->Add(SplitterID1718, 0, wxEXPAND | wxALL, 5);


	HB_Matrix1619Sizer->Add(0, 0, 1, wxEXPAND, 5);

	Txt_ID18Con = new wxStaticText(VSB_ConnectionMatrixPath->GetStaticBox(), wxID_TXTID18CON, _("ID-18:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ID18Con->Wrap(-1);
	HB_Matrix1619Sizer->Add(Txt_ID18Con, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_ID18Con = new wxSpinCtrl(VSB_ConnectionMatrixPath->GetStaticBox(), wxID_SPNCTRLID18CON, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, -1, 20, -1);
	HB_Matrix1619Sizer->Add(SpnCtrl_ID18Con, 0, wxALL, 5);


	HB_Matrix1619Sizer->Add(0, 0, 1, wxEXPAND, 5);

	SplitterID1819 = new wxStaticLine(VSB_ConnectionMatrixPath->GetStaticBox(), wxID_SPLITTIERID1819, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_Matrix1619Sizer->Add(SplitterID1819, 0, wxEXPAND | wxALL, 5);


	HB_Matrix1619Sizer->Add(0, 0, 1, wxEXPAND, 5);

	Txt_ID19Con = new wxStaticText(VSB_ConnectionMatrixPath->GetStaticBox(), wxID_TXTID19CON, _("ID-19:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ID19Con->Wrap(-1);
	HB_Matrix1619Sizer->Add(Txt_ID19Con, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_ID19Con = new wxSpinCtrl(VSB_ConnectionMatrixPath->GetStaticBox(), wxID_SPNCTRLID18CON, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, -1, 20, -1);
	HB_Matrix1619Sizer->Add(SpnCtrl_ID19Con, 0, wxALL, 5);


	VSB_ConnectionMatrixPath->Add(HB_Matrix1619Sizer, 0, wxEXPAND, 5);


	VB_MainPanelSizer->Add(VSB_ConnectionMatrixPath, 1, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_ConnectionTypeMatrixSizer;
	VSB_ConnectionTypeMatrixSizer = new wxStaticBoxSizer(new wxStaticBox(this, wxID_VSBCONNECTIONMATRIXSIZER, _("Matice napojení (0: 1<->1 | 1: 0->1 | 2: 1->0 | 3: 0<->0 | Poly=1)")), wxVERTICAL);

	wxGridSizer* Gs_TitlesGridSizer;
	Gs_TitlesGridSizer = new wxGridSizer(1, 5, 0, 0);


	Gs_TitlesGridSizer->Add(0, 0, 1, wxEXPAND, 5);

	Txt_ID1Title = new wxStaticText(VSB_ConnectionTypeMatrixSizer->GetStaticBox(), wxID_TXTID1TITLE, _("ID: 1"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ID1Title->Wrap(-1);
	Gs_TitlesGridSizer->Add(Txt_ID1Title, 0, wxALL | wxALIGN_CENTER_HORIZONTAL | wxALIGN_CENTER_VERTICAL, 5);

	Txt_ID2Title = new wxStaticText(VSB_ConnectionTypeMatrixSizer->GetStaticBox(), wxID_TXTID2TITLE, _("ID: 2"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ID2Title->Wrap(-1);
	Gs_TitlesGridSizer->Add(Txt_ID2Title, 0, wxALL | wxALIGN_CENTER_HORIZONTAL | wxALIGN_CENTER_VERTICAL, 5);

	Txt_ID3Title = new wxStaticText(VSB_ConnectionTypeMatrixSizer->GetStaticBox(), wxID_TXTID3TITLE, _("ID: 3"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ID3Title->Wrap(-1);
	Gs_TitlesGridSizer->Add(Txt_ID3Title, 0, wxALL | wxALIGN_CENTER_HORIZONTAL | wxALIGN_CENTER_VERTICAL, 5);

	Txt_ID4Title = new wxStaticText(VSB_ConnectionTypeMatrixSizer->GetStaticBox(), wxID_TXTID4TITLE, _("ID: 4"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ID4Title->Wrap(-1);
	Gs_TitlesGridSizer->Add(Txt_ID4Title, 0, wxALL | wxALIGN_CENTER_HORIZONTAL | wxALIGN_CENTER_VERTICAL, 5);


	VSB_ConnectionTypeMatrixSizer->Add(Gs_TitlesGridSizer, 0, wxEXPAND, 5);

	wxGridSizer* Gs_ConnectionMatrixGridSizer;
	Gs_ConnectionMatrixGridSizer = new wxGridSizer(0, 5, 0, 0);

	Txt_Line1Connection = new wxStaticText(VSB_ConnectionTypeMatrixSizer->GetStaticBox(), wxID_TXTLINE1CONNECTION, _("Řada 1:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_Line1Connection->Wrap(-1);
	Gs_ConnectionMatrixGridSizer->Add(Txt_Line1Connection, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_Con1 = new wxSpinCtrl(VSB_ConnectionTypeMatrixSizer->GetStaticBox(), wxID_SPNCTRLCON1, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, -1, 3, -1);
	Gs_ConnectionMatrixGridSizer->Add(SpnCtrl_Con1, 0, wxALL | wxALIGN_CENTER_VERTICAL | wxALIGN_CENTER_HORIZONTAL, 5);

	SpnCtrl_Con2 = new wxSpinCtrl(VSB_ConnectionTypeMatrixSizer->GetStaticBox(), wxID_SPNCTRLCON2, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, -1, 3, -1);
	Gs_ConnectionMatrixGridSizer->Add(SpnCtrl_Con2, 0, wxALL | wxALIGN_CENTER_VERTICAL | wxALIGN_CENTER_HORIZONTAL, 5);

	SpnCtrl_Con3 = new wxSpinCtrl(VSB_ConnectionTypeMatrixSizer->GetStaticBox(), wxID_SPNCTRLCON3, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, -1, 3, -1);
	Gs_ConnectionMatrixGridSizer->Add(SpnCtrl_Con3, 0, wxALL | wxALIGN_CENTER_HORIZONTAL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_Con4 = new wxSpinCtrl(VSB_ConnectionTypeMatrixSizer->GetStaticBox(), wxID_SPNCTRLCON4, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, -1, 3, -1);
	Gs_ConnectionMatrixGridSizer->Add(SpnCtrl_Con4, 0, wxALL | wxALIGN_CENTER_HORIZONTAL | wxALIGN_CENTER_VERTICAL, 5);

	Txt_Line2Connection = new wxStaticText(VSB_ConnectionTypeMatrixSizer->GetStaticBox(), wxID_TXTLINE2CONNECTION, _("Řada 2:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_Line2Connection->Wrap(-1);
	Gs_ConnectionMatrixGridSizer->Add(Txt_Line2Connection, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_Con5 = new wxSpinCtrl(VSB_ConnectionTypeMatrixSizer->GetStaticBox(), wxID_SPNCTRLCON5, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, -1, 3, -1);
	Gs_ConnectionMatrixGridSizer->Add(SpnCtrl_Con5, 0, wxALL | wxALIGN_CENTER_HORIZONTAL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_Con6 = new wxSpinCtrl(VSB_ConnectionTypeMatrixSizer->GetStaticBox(), wxID_SPNCTRLCON6, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, -1, 3, -1);
	Gs_ConnectionMatrixGridSizer->Add(SpnCtrl_Con6, 0, wxALL | wxALIGN_CENTER_HORIZONTAL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_Con7 = new wxSpinCtrl(VSB_ConnectionTypeMatrixSizer->GetStaticBox(), wxID_SPNCTRLCON7, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, -1, 3, -1);
	Gs_ConnectionMatrixGridSizer->Add(SpnCtrl_Con7, 0, wxALL | wxALIGN_CENTER_HORIZONTAL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_Con8 = new wxSpinCtrl(VSB_ConnectionTypeMatrixSizer->GetStaticBox(), wxID_SPNCTRLCON8, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, -1, 3, -1);
	Gs_ConnectionMatrixGridSizer->Add(SpnCtrl_Con8, 0, wxALL | wxALIGN_CENTER_HORIZONTAL | wxALIGN_CENTER_VERTICAL, 5);

	Txt_Line3Connection = new wxStaticText(VSB_ConnectionTypeMatrixSizer->GetStaticBox(), wxID_TXTLINE3CONNECTION, _("Řada 3:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_Line3Connection->Wrap(-1);
	Gs_ConnectionMatrixGridSizer->Add(Txt_Line3Connection, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_Con9 = new wxSpinCtrl(VSB_ConnectionTypeMatrixSizer->GetStaticBox(), wxID_SPNCTRLCON9, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, -1, 3, -1);
	Gs_ConnectionMatrixGridSizer->Add(SpnCtrl_Con9, 0, wxALL | wxALIGN_CENTER_HORIZONTAL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_Con10 = new wxSpinCtrl(VSB_ConnectionTypeMatrixSizer->GetStaticBox(), wxID_SPNCTRLCON10, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, -1, 3, -1);
	Gs_ConnectionMatrixGridSizer->Add(SpnCtrl_Con10, 0, wxALL | wxALIGN_CENTER_HORIZONTAL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_Con11 = new wxSpinCtrl(VSB_ConnectionTypeMatrixSizer->GetStaticBox(), wxID_SPNCTRLCON11, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, -1, 3, -1);
	Gs_ConnectionMatrixGridSizer->Add(SpnCtrl_Con11, 0, wxALL | wxALIGN_CENTER_HORIZONTAL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_Con12 = new wxSpinCtrl(VSB_ConnectionTypeMatrixSizer->GetStaticBox(), wxID_SPNCTRLCON12, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, -1, 3, -1);
	Gs_ConnectionMatrixGridSizer->Add(SpnCtrl_Con12, 0, wxALL | wxALIGN_CENTER_HORIZONTAL | wxALIGN_CENTER_VERTICAL, 5);

	Txt_Line4Connection = new wxStaticText(VSB_ConnectionTypeMatrixSizer->GetStaticBox(), wxID_TXTLINE4CONNECTION, _("Řada 4:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_Line4Connection->Wrap(-1);
	Gs_ConnectionMatrixGridSizer->Add(Txt_Line4Connection, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_Con13 = new wxSpinCtrl(VSB_ConnectionTypeMatrixSizer->GetStaticBox(), wxID_SPNCTRLCON13, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, -1, 3, -1);
	Gs_ConnectionMatrixGridSizer->Add(SpnCtrl_Con13, 0, wxALL | wxALIGN_CENTER_HORIZONTAL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_Con14 = new wxSpinCtrl(VSB_ConnectionTypeMatrixSizer->GetStaticBox(), wxID_SPNCTRLCON14, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, -1, 3, -1);
	Gs_ConnectionMatrixGridSizer->Add(SpnCtrl_Con14, 0, wxALL | wxALIGN_CENTER_HORIZONTAL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_Con15 = new wxSpinCtrl(VSB_ConnectionTypeMatrixSizer->GetStaticBox(), wxID_SPNCTRLCON15, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, -1, 3, -1);
	Gs_ConnectionMatrixGridSizer->Add(SpnCtrl_Con15, 0, wxALL | wxALIGN_CENTER_HORIZONTAL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_Con16 = new wxSpinCtrl(VSB_ConnectionTypeMatrixSizer->GetStaticBox(), wxID_SPNCTRLCON16, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, -1, 3, -1);
	Gs_ConnectionMatrixGridSizer->Add(SpnCtrl_Con16, 0, wxALL | wxALIGN_CENTER_HORIZONTAL | wxALIGN_CENTER_VERTICAL, 5);

	Txt_Line5Connection = new wxStaticText(VSB_ConnectionTypeMatrixSizer->GetStaticBox(), wxID_TXTLINE5CONNECTION, _("Řada 5:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_Line5Connection->Wrap(-1);
	Gs_ConnectionMatrixGridSizer->Add(Txt_Line5Connection, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_Con17 = new wxSpinCtrl(VSB_ConnectionTypeMatrixSizer->GetStaticBox(), wxID_SPNCTRLCON17, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, -1, 3, -1);
	Gs_ConnectionMatrixGridSizer->Add(SpnCtrl_Con17, 0, wxALL | wxALIGN_CENTER_HORIZONTAL, 5);

	SpnCtrl_Con18 = new wxSpinCtrl(VSB_ConnectionTypeMatrixSizer->GetStaticBox(), wxID_SPNCTRLCON18, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, -1, 3, -1);
	Gs_ConnectionMatrixGridSizer->Add(SpnCtrl_Con18, 0, wxALL | wxALIGN_CENTER_HORIZONTAL, 5);

	SpnCtrl_Con19 = new wxSpinCtrl(VSB_ConnectionTypeMatrixSizer->GetStaticBox(), wxID_SPNCTRLCON19, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, -1, 3, -1);
	Gs_ConnectionMatrixGridSizer->Add(SpnCtrl_Con19, 0, wxALL | wxALIGN_CENTER_HORIZONTAL, 5);

	SpnCtrl_Con20 = new wxSpinCtrl(VSB_ConnectionTypeMatrixSizer->GetStaticBox(), wxID_SPNCTRLCON20, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, -1, 3, -1);
	Gs_ConnectionMatrixGridSizer->Add(SpnCtrl_Con20, 0, wxALL | wxALIGN_CENTER_HORIZONTAL, 5);


	VSB_ConnectionTypeMatrixSizer->Add(Gs_ConnectionMatrixGridSizer, 1, wxEXPAND, 5);


	VB_MainPanelSizer->Add(VSB_ConnectionTypeMatrixSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_GridSizer;
	VSB_GridSizer = new wxStaticBoxSizer(new wxStaticBox(this, wxID_VSBGRIDSIZER, _("Mřížka")), wxVERTICAL);

	wxBoxSizer* HB_ShowGridSizer;
	HB_ShowGridSizer = new wxBoxSizer(wxHORIZONTAL);

	ChcB_ShowGridPth = new wxCheckBox(VSB_GridSizer->GetStaticBox(), wxID_CHCBSHOWGRIDPTH, _("Zobrazit mřížku:"), wxDefaultPosition, wxDefaultSize, wxALIGN_RIGHT);
	HB_ShowGridSizer->Add(ChcB_ShowGridPth, 0, wxALL, 5);


	VSB_GridSizer->Add(HB_ShowGridSizer, 0, wxEXPAND, 5);

	wxBoxSizer* HB_SnapGridSizer;
	HB_SnapGridSizer = new wxBoxSizer(wxHORIZONTAL);

	ChcB_SnapGridPth = new wxCheckBox(VSB_GridSizer->GetStaticBox(), wxID_CHCBSNAPGRIDPTH, _("Přichytávat k mřížce:"), wxDefaultPosition, wxDefaultSize, wxALIGN_RIGHT);
	HB_SnapGridSizer->Add(ChcB_SnapGridPth, 0, wxALL, 5);


	VSB_GridSizer->Add(HB_SnapGridSizer, 0, wxEXPAND, 5);

	SplitterSnapGridSize = new wxStaticLine(VSB_GridSizer->GetStaticBox(), wxID_SPLITTERSNAPGRIDSIZE, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_GridSizer->Add(SplitterSnapGridSize, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_GridSizeSizer;
	HB_GridSizeSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_GridSizeTitle = new wxStaticText(VSB_GridSizer->GetStaticBox(), wxID_TXTGRIDSIZETITLE, _("Velikost mřížky (px):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_GridSizeTitle->Wrap(-1);
	HB_GridSizeSizer->Add(Txt_GridSizeTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	Sld_GridSizePth = new wxSlider(VSB_GridSizer->GetStaticBox(), wxID_SLDGRIDSIZEPTH, 10, 4, 50, wxDefaultPosition, wxDefaultSize, wxSL_HORIZONTAL | wxSL_LABELS);
	HB_GridSizeSizer->Add(Sld_GridSizePth, 1, wxALL, 5);


	VSB_GridSizer->Add(HB_GridSizeSizer, 0, wxEXPAND, 5);


	VB_MainPanelSizer->Add(VSB_GridSizer, 0, wxEXPAND, 5);


	this->SetSizer(VB_MainPanelSizer);
	this->Layout();
	VB_MainPanelSizer->Fit(this);
}

P_PthToolsPanel::~P_PthToolsPanel()
{}
#include "GfxToolsPage.h"

///////////////////////////////////////////////////////////////////////////

P_GfxToolsPanel::P_GfxToolsPanel(wxWindow* parent, wxWindowID id, const wxPoint& pos, const wxSize& size, long style, const wxString& name) : wxPanel(parent, id, pos, size, style, name)
{
	wxBoxSizer* VB_MainPanelSizer;
	VB_MainPanelSizer = new wxBoxSizer(wxVERTICAL);

	wxStaticBoxSizer* VSB_Layers;
	VSB_Layers = new wxStaticBoxSizer(new wxStaticBox(this, wxID_VSBLAYERS, _("Vrstvy")), wxVERTICAL);

	VSB_Layers->SetMinSize(wxSize(-1, 225));
	LstCtrl_Layers = new wxListCtrl(VSB_Layers->GetStaticBox(), wxID_LSTCTRLLAYERS, wxDefaultPosition, wxDefaultSize, wxLC_NO_HEADER | wxLC_REPORT);
	VSB_Layers->Add(LstCtrl_Layers, 1, wxALL | wxEXPAND, 5);

	wxBoxSizer* VB_LayersControls;
	VB_LayersControls = new wxBoxSizer(wxVERTICAL);

	wxBoxSizer* HB_LayerMoveTools;
	HB_LayerMoveTools = new wxBoxSizer(wxHORIZONTAL);


	HB_LayerMoveTools->Add(0, 0, 1, wxEXPAND, 5);

	Btn_MoveUpLayer = new wxButton(VSB_Layers->GetStaticBox(), wxID_BTNMOVEUPLAYER, wxString(L"Posun: \u25B2"), wxDefaultPosition, wxDefaultSize, 0);
	HB_LayerMoveTools->Add(Btn_MoveUpLayer, 0, wxALL, 5);

	SplitterMoveUpDown = new wxStaticText(VSB_Layers->GetStaticBox(), wxID_SPLITTERMOVEUPDOWN, _("-"), wxDefaultPosition, wxDefaultSize, 0);
	SplitterMoveUpDown->Wrap(-1);
	HB_LayerMoveTools->Add(SplitterMoveUpDown, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	Btn_MoveDownLayer = new wxButton(VSB_Layers->GetStaticBox(), wxID_BTNMOVEDOWNLAYER, wxString(L"Posun: \u25BC"), wxDefaultPosition, wxDefaultSize, 0);
	HB_LayerMoveTools->Add(Btn_MoveDownLayer, 0, wxALL, 5);

	SplitterMoveDownMerge = new wxStaticLine(VSB_Layers->GetStaticBox(), wxID_SPLITTERMOVEDOWNMERGE, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_LayerMoveTools->Add(SplitterMoveDownMerge, 0, wxEXPAND | wxALL, 5);

	Btn_MergeLayer = new wxButton(VSB_Layers->GetStaticBox(), wxID_BTNMERGELAYER, _("Sloučit"), wxDefaultPosition, wxDefaultSize, 0);
	HB_LayerMoveTools->Add(Btn_MergeLayer, 0, wxALL, 5);


	HB_LayerMoveTools->Add(0, 0, 1, wxEXPAND, 5);


	VB_LayersControls->Add(HB_LayerMoveTools, 0, wxEXPAND, 5);

	wxBoxSizer* HB_AddRemoveLayer;
	HB_AddRemoveLayer = new wxBoxSizer(wxHORIZONTAL);


	HB_AddRemoveLayer->Add(0, 0, 1, wxEXPAND, 5);

	Btn_AddLayer = new wxButton(VSB_Layers->GetStaticBox(), wxID_BTNADDLAYER, _("Přidat"), wxDefaultPosition, wxDefaultSize, 0);
	HB_AddRemoveLayer->Add(Btn_AddLayer, 0, wxALL, 5);

	SplitterAddRemove = new wxStaticLine(VSB_Layers->GetStaticBox(), wxID_SPLITTERADDREMOVE, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_AddRemoveLayer->Add(SplitterAddRemove, 0, wxEXPAND | wxALL, 5);

	Btn_RemoveLayer = new wxButton(VSB_Layers->GetStaticBox(), wxID_BTNREMOVELAYER, _("Smazat"), wxDefaultPosition, wxDefaultSize, 0);
	HB_AddRemoveLayer->Add(Btn_RemoveLayer, 0, wxALL, 5);


	HB_AddRemoveLayer->Add(0, 0, 1, wxEXPAND, 5);


	VB_LayersControls->Add(HB_AddRemoveLayer, 0, wxEXPAND, 5);


	VSB_Layers->Add(VB_LayersControls, 0, wxEXPAND, 5);


	VB_MainPanelSizer->Add(VSB_Layers, 1, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_ToolsSizer;
	VSB_ToolsSizer = new wxStaticBoxSizer(new wxStaticBox(this, wxID_VSBTOOLSSIZER, _("Nastavení nástroje")), wxVERTICAL);

	SB_ToolsNotebook = new wxSimplebook(VSB_ToolsSizer->GetStaticBox(), wxID_SBTOOLSNOTEBOOK, wxDefaultPosition, wxDefaultSize, 0);
	WP_SelectP1Panel = new wxPanel(SB_ToolsNotebook, wxID_WPSELECTP1PAGE, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_SelectSizer;
	VB_SelectSizer = new wxBoxSizer(wxVERTICAL);

	wxBoxSizer* HB_OffsetSizer;
	HB_OffsetSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_XOffsetTitle = new wxStaticText(WP_SelectP1Panel, wxID_TXTXOFFSETTITLE, _("X offset:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_XOffsetTitle->Wrap(-1);
	HB_OffsetSizer->Add(Txt_XOffsetTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_XOffset = new wxSpinCtrl(WP_SelectP1Panel, wxID_SPNCTRLXOFFSET, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, -9999, 9999, 0);
	HB_OffsetSizer->Add(SpnCtrl_XOffset, 0, wxALL, 5);

	SplitterXYOffset = new wxStaticLine(WP_SelectP1Panel, wxID_SPLITTERXYOFFSET, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_OffsetSizer->Add(SplitterXYOffset, 0, wxEXPAND | wxALL, 5);

	Txt_YOffsetTitle = new wxStaticText(WP_SelectP1Panel, wxID_TXTYOFFSETTITLE, _("Y offset:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_YOffsetTitle->Wrap(-1);
	HB_OffsetSizer->Add(Txt_YOffsetTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_YOffset = new wxSpinCtrl(WP_SelectP1Panel, wxID_SPNCTRYOFFSET, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, -9999, 9999, 0);
	HB_OffsetSizer->Add(SpnCtrl_YOffset, 0, wxALL, 5);

	SplitterResetXOffset = new wxStaticLine(WP_SelectP1Panel, wxID_SPLITTERRESETXOFFSET, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_OffsetSizer->Add(SplitterResetXOffset, 0, wxEXPAND | wxALL, 5);

	Btn_ResetOffset = new wxButton(WP_SelectP1Panel, wxID_BTNRESETOFFSET, _("Resetovat"), wxDefaultPosition, wxDefaultSize, 0);
	HB_OffsetSizer->Add(Btn_ResetOffset, 0, wxALL, 5);


	VB_SelectSizer->Add(HB_OffsetSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* HSB_AllignSizer;

	HSB_AllignSizer = new wxStaticBoxSizer(new wxStaticBox(WP_SelectP1Panel, wxID_HSBALLIGNSIZER, _("Zarovnání")), wxHORIZONTAL);

	HSB_AllignSizer->Add(0, 0, 1, wxEXPAND, 5);

	BtnP_AllignHLeft = new wxBitmapButton(HSB_AllignSizer->GetStaticBox(), wxID_BTNPALLIGNHLEFT, wxBitmapBundle::FromSVGFile("resource/icons/align_h_left.svg", wxSize(18, 18)), wxDefaultPosition, wxDefaultSize, wxBU_AUTODRAW | 0);
	HSB_AllignSizer->Add(BtnP_AllignHLeft, 0, wxALL, 5);

	BtnP_AllignHCenter = new wxBitmapButton(HSB_AllignSizer->GetStaticBox(), wxID_BTNPALLIGNHCENTER, wxBitmapBundle::FromSVGFile("resource/icons/align_h_center.svg", wxSize(18, 18)), wxDefaultPosition, wxDefaultSize, wxBU_AUTODRAW | 0);
	HSB_AllignSizer->Add(BtnP_AllignHCenter, 0, wxALL, 5);

	BtnP_AllignHRight = new wxBitmapButton(HSB_AllignSizer->GetStaticBox(), wxID_BTNPALLIGNHRIGHT, wxBitmapBundle::FromSVGFile("resource/icons/align_h_right.svg", wxSize(18, 18)), wxDefaultPosition, wxDefaultSize, wxBU_AUTODRAW | 0);
	HSB_AllignSizer->Add(BtnP_AllignHRight, 0, wxALL, 5);

	SplitterLeftCenter = new wxStaticLine(HSB_AllignSizer->GetStaticBox(), wxID_SPLITTERLEFTCENTER, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HSB_AllignSizer->Add(SplitterLeftCenter, 0, wxEXPAND | wxALL, 5);

	BtnP_AllignCenterAll = new wxBitmapButton(HSB_AllignSizer->GetStaticBox(), wxID_BTNPALLIGNCENTERALL, wxBitmapBundle::FromSVGFile("resource/icons/align_center.svg", wxSize(18, 18)), wxDefaultPosition, wxDefaultSize, wxBU_AUTODRAW | 0);
	HSB_AllignSizer->Add(BtnP_AllignCenterAll, 0, wxALL, 5);

	SplitterCenterRight = new wxStaticLine(HSB_AllignSizer->GetStaticBox(), wxID_SPLITTERCENTERRIGHT, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HSB_AllignSizer->Add(SplitterCenterRight, 0, wxEXPAND | wxALL, 5);

	BtnP_AllignVTop = new wxBitmapButton(HSB_AllignSizer->GetStaticBox(), wxID_BTNPALLIGNVTOP, wxBitmapBundle::FromSVGFile("resource/icons/align_v_top.svg", wxSize(18, 18)), wxDefaultPosition, wxDefaultSize, wxBU_AUTODRAW | 0);
	HSB_AllignSizer->Add(BtnP_AllignVTop, 0, wxALL, 5);

	BtnP_AllignVCenter = new wxBitmapButton(HSB_AllignSizer->GetStaticBox(), wxID_BTNPALLIGNVCENTER, wxBitmapBundle::FromSVGFile("resource/icons/align_v_center.svg", wxSize(18, 18)), wxDefaultPosition, wxDefaultSize, wxBU_AUTODRAW | 0);
	HSB_AllignSizer->Add(BtnP_AllignVCenter, 0, wxALL, 5);

	BtnP_AllignVBottom = new wxBitmapButton(HSB_AllignSizer->GetStaticBox(), wxID_BTNPALLIGNVBOTTOM, wxBitmapBundle::FromSVGFile("resource/icons/align_v_bottom.svg", wxSize(18, 18)), wxDefaultPosition, wxDefaultSize, wxBU_AUTODRAW | 0);
	HSB_AllignSizer->Add(BtnP_AllignVBottom, 0, wxALL, 5);

	HSB_AllignSizer->Add(0, 0, 1, wxEXPAND, 5);

	VB_SelectSizer->Add(HSB_AllignSizer, 0, wxEXPAND, 5);


	WP_SelectP1Panel->SetSizer(VB_SelectSizer);
	WP_SelectP1Panel->Layout();
	VB_SelectSizer->Fit(WP_SelectP1Panel);
	SB_ToolsNotebook->AddPage(WP_SelectP1Panel, _("a page"), false);
	WP_FreeTransformP2Panel = new wxPanel(SB_ToolsNotebook, wxID_WPFREETRANSFORMP2PAGE, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_FreeTransformSizer;
	VB_FreeTransformSizer = new wxBoxSizer(wxVERTICAL);

	wxBoxSizer* HB_TransformOffsetSizer;
	HB_TransformOffsetSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_XCenter = new wxStaticText(WP_FreeTransformP2Panel, wxID_TXTXCENTER, _("Střed X (px):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_XCenter->Wrap(-1);
	HB_TransformOffsetSizer->Add(Txt_XCenter, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_XCenter = new wxSpinCtrl(WP_FreeTransformP2Panel, wxID_SPNCTRLXCENTER, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, -9999, 9999, 0);
	HB_TransformOffsetSizer->Add(SpnCtrl_XCenter, 0, wxALL, 5);

	SplitterXYCenter = new wxStaticLine(WP_FreeTransformP2Panel, wxID_SPLITTERXYCENTER, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_TransformOffsetSizer->Add(SplitterXYCenter, 0, wxEXPAND | wxALL, 5);

	Txt_YCenter = new wxStaticText(WP_FreeTransformP2Panel, wxID_TXTYCENTER, _("Střed Y (px):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_YCenter->Wrap(-1);
	HB_TransformOffsetSizer->Add(Txt_YCenter, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_YCenter = new wxSpinCtrl(WP_FreeTransformP2Panel, wxID_SPNCTRLYCENTER, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, -9999, 9999, 0);
	HB_TransformOffsetSizer->Add(SpnCtrl_YCenter, 0, wxALL, 5);

	SplitterResetXOffset1 = new wxStaticLine(WP_FreeTransformP2Panel, wxID_SPLITTERRESETXOFFSET, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_TransformOffsetSizer->Add(SplitterResetXOffset1, 0, wxEXPAND | wxALL, 5);

	Btn_ResetCenter = new wxButton(WP_FreeTransformP2Panel, wxID_BTNRESETCENTER, _("Resetovat"), wxDefaultPosition, wxDefaultSize, 0);
	HB_TransformOffsetSizer->Add(Btn_ResetCenter, 0, wxALL, 5);


	VB_FreeTransformSizer->Add(HB_TransformOffsetSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_ScaleSizer;
	VSB_ScaleSizer = new wxStaticBoxSizer(new wxStaticBox(WP_FreeTransformP2Panel, wxID_VSBSCALESIZER, _("Velikost")), wxVERTICAL);

	wxBoxSizer* HB_ScaleSizer;
	HB_ScaleSizer = new wxBoxSizer(wxHORIZONTAL);


	HB_ScaleSizer->Add(0, 0, 1, wxEXPAND, 5);

	Txt_WidthTitle = new wxStaticText(VSB_ScaleSizer->GetStaticBox(), wxID_TXTWIDTHTITLE, _("Šířka (%):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_WidthTitle->Wrap(-1);
	HB_ScaleSizer->Add(Txt_WidthTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrlD_Width = new wxSpinCtrlDouble(VSB_ScaleSizer->GetStaticBox(), wxID_SPNCTRLDWIDTH, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0.01, 9999, 100.000000, 0.01);
	SpnCtrlD_Width->SetDigits(2);
	HB_ScaleSizer->Add(SpnCtrlD_Width, 0, wxALL, 5);

	SplitterWidthHeight = new wxStaticLine(VSB_ScaleSizer->GetStaticBox(), wxID_SPLITTERWIDTHHEIGHT, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL | wxLI_VERTICAL);
	HB_ScaleSizer->Add(SplitterWidthHeight, 0, wxEXPAND | wxALL, 5);

	Txt_HeightTitle = new wxStaticText(VSB_ScaleSizer->GetStaticBox(), wxID_TXTHEIGHTTITLE, _("Výška (%):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_HeightTitle->Wrap(-1);
	HB_ScaleSizer->Add(Txt_HeightTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrlD_Height = new wxSpinCtrlDouble(VSB_ScaleSizer->GetStaticBox(), wxID_SPNCTRLDHEIGHT, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0.01, 9999, 100, 0.01);
	SpnCtrlD_Height->SetDigits(2);
	HB_ScaleSizer->Add(SpnCtrlD_Height, 0, wxALL, 5);


	HB_ScaleSizer->Add(0, 0, 1, wxEXPAND, 5);


	VSB_ScaleSizer->Add(HB_ScaleSizer, 1, wxEXPAND, 5);

	SplitterScaleLock = new wxStaticLine(VSB_ScaleSizer->GetStaticBox(), wxID_SPLITTERSCALELOCK, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_ScaleSizer->Add(SplitterScaleLock, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_AspectRatioSizer;
	HB_AspectRatioSizer = new wxBoxSizer(wxHORIZONTAL);

	ChB_KeepAspectRatio = new wxCheckBox(VSB_ScaleSizer->GetStaticBox(), wxID_CHBKEEPASPECTRATIO, _("Zachovat poměr stran:"), wxDefaultPosition, wxDefaultSize, wxALIGN_RIGHT);
	HB_AspectRatioSizer->Add(ChB_KeepAspectRatio, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);


	VSB_ScaleSizer->Add(HB_AspectRatioSizer, 1, wxEXPAND, 5);


	VB_FreeTransformSizer->Add(VSB_ScaleSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_RotationAndSkew;
	VSB_RotationAndSkew = new wxStaticBoxSizer(new wxStaticBox(WP_FreeTransformP2Panel, wxID_VSBROTATIONANDSKEW, _("Rotace a Zkosení")), wxVERTICAL);

	wxBoxSizer* HB_RotationSizer;
	HB_RotationSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_RotationTitle = new wxStaticText(VSB_RotationAndSkew->GetStaticBox(), wxID_TXTROTATIONTITLE, _("Úhel rotace (°):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_RotationTitle->Wrap(-1);
	HB_RotationSizer->Add(Txt_RotationTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_Rotation = new wxSpinCtrl(VSB_RotationAndSkew->GetStaticBox(), wxID_SPNCTRLROTATION, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, -360, 360, 0);
	HB_RotationSizer->Add(SpnCtrl_Rotation, 1, wxALL, 5);


	VSB_RotationAndSkew->Add(HB_RotationSizer, 1, wxEXPAND, 5);

	SplitterRotationSkewX = new wxStaticLine(VSB_RotationAndSkew->GetStaticBox(), wxID_SPLITTERROTATIONSKEWX, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_RotationAndSkew->Add(SplitterRotationSkewX, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_SkewXTitle;
	HB_SkewXTitle = new wxBoxSizer(wxHORIZONTAL);

	Txt_SkewXTitle = new wxStaticText(VSB_RotationAndSkew->GetStaticBox(), wxID_TXTSKEWXTITLE, _("Horizontální zkosení (°):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_SkewXTitle->Wrap(-1);
	HB_SkewXTitle->Add(Txt_SkewXTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_SkewXScale = new wxSpinCtrl(VSB_RotationAndSkew->GetStaticBox(), wxID_SPNCTRLSKEWXSCALE, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, -9999, 9999, 0);
	HB_SkewXTitle->Add(SpnCtrl_SkewXScale, 1, wxALL, 5);


	VSB_RotationAndSkew->Add(HB_SkewXTitle, 1, wxEXPAND, 5);

	SplitterSkewXY = new wxStaticLine(VSB_RotationAndSkew->GetStaticBox(), wxID_SPLITTERSKEWXY, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_RotationAndSkew->Add(SplitterSkewXY, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_SkewYSizer;
	HB_SkewYSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_SkewYTitle = new wxStaticText(VSB_RotationAndSkew->GetStaticBox(), wxID_TXTSKEWYTITLE, _("Vertikální zkosení (°):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_SkewYTitle->Wrap(-1);
	HB_SkewYSizer->Add(Txt_SkewYTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_SkewYScale = new wxSpinCtrl(VSB_RotationAndSkew->GetStaticBox(), wxID_SPNCTRLSKEWYSCALE, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, -9999, 9999, 0);
	HB_SkewYSizer->Add(SpnCtrl_SkewYScale, 1, wxALL, 5);


	VSB_RotationAndSkew->Add(HB_SkewYSizer, 1, wxEXPAND, 5);


	VB_FreeTransformSizer->Add(VSB_RotationAndSkew, 0, wxEXPAND, 5);

	wxBoxSizer* HB_InterpolationQuality;
	HB_InterpolationQuality = new wxBoxSizer(wxHORIZONTAL);

	Txt_RenderModeTitle = new wxStaticText(WP_FreeTransformP2Panel, wxID_TXTRENDERMODETITLE, _("Vykreslovací mód:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_RenderModeTitle->Wrap(-1);
	HB_InterpolationQuality->Add(Txt_RenderModeTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxString ChC_RenderModeChoices[] = { _("Nejbližší soused (Nearest Neighbor)"), _("Bilineární (Bilinear)"), _("Bikubická (Bicubic)") };
	int ChC_RenderModeNChoices = sizeof(ChC_RenderModeChoices) / sizeof(wxString);
	ChC_RenderMode = new wxChoice(WP_FreeTransformP2Panel, wxID_CHCRENDERMODE, wxDefaultPosition, wxDefaultSize, ChC_RenderModeNChoices, ChC_RenderModeChoices, 0);
	ChC_RenderMode->SetSelection(0);
	HB_InterpolationQuality->Add(ChC_RenderMode, 1, wxALL, 5);


	VB_FreeTransformSizer->Add(HB_InterpolationQuality, 0, wxEXPAND, 5);

	SplitterRenderModeControls = new wxStaticLine(WP_FreeTransformP2Panel, wxID_SPLITTERRENDERMODECONTROLS, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_FreeTransformSizer->Add(SplitterRenderModeControls, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_Controls;
	HB_Controls = new wxBoxSizer(wxHORIZONTAL);


	HB_Controls->Add(0, 0, 1, wxEXPAND, 5);

	Btn_ConfirmTransform = new wxButton(WP_FreeTransformP2Panel, wxID_BTNCONFIRMTRANSFORM, _("Potvrdit"), wxDefaultPosition, wxDefaultSize, 0);
	HB_Controls->Add(Btn_ConfirmTransform, 0, wxALL, 5);

	SplitterConfirmCancel = new wxStaticLine(WP_FreeTransformP2Panel, wxID_SPLITTERCONFIRMCANCEL, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_Controls->Add(SplitterConfirmCancel, 0, wxEXPAND | wxALL, 5);

	Btn_CancelTransform = new wxButton(WP_FreeTransformP2Panel, wxID_CANCEL, _("Zrušit"), wxDefaultPosition, wxDefaultSize, 0);
	HB_Controls->Add(Btn_CancelTransform, 0, wxALL, 5);


	HB_Controls->Add(0, 0, 1, wxEXPAND, 5);


	VB_FreeTransformSizer->Add(HB_Controls, 0, wxEXPAND, 5);


	WP_FreeTransformP2Panel->SetSizer(VB_FreeTransformSizer);
	WP_FreeTransformP2Panel->Layout();
	VB_FreeTransformSizer->Fit(WP_FreeTransformP2Panel);
	SB_ToolsNotebook->AddPage(WP_FreeTransformP2Panel, _("a page"), false);
	WP_MarqueeP3Page = new wxPanel(SB_ToolsNotebook, wxID_WPMARWUEEP3PAGE, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_MarqueeSizer;
	VB_MarqueeSizer = new wxBoxSizer(wxVERTICAL);

	wxBoxSizer* VB_SelectionSizer;
	VB_SelectionSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_SelectionModeTitle = new wxStaticText(WP_MarqueeP3Page, wxID_TXTSELECTIONMODETITLE, _("Režim výběru:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_SelectionModeTitle->Wrap(-1);
	VB_SelectionSizer->Add(Txt_SelectionModeTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxArrayString ChC_SelectionModeChoices;
	ChC_SelectionMode = new wxChoice(WP_MarqueeP3Page, wxID_CHCSELECTIONMODE, wxDefaultPosition, wxDefaultSize, ChC_SelectionModeChoices, 0);
	ChC_SelectionMode->SetSelection(0);
	VB_SelectionSizer->Add(ChC_SelectionMode, 1, wxALL, 5);


	VB_MarqueeSizer->Add(VB_SelectionSizer, 0, wxEXPAND, 5);


	WP_MarqueeP3Page->SetSizer(VB_MarqueeSizer);
	WP_MarqueeP3Page->Layout();
	VB_MarqueeSizer->Fit(WP_MarqueeP3Page);
	SB_ToolsNotebook->AddPage(WP_MarqueeP3Page, _("a page"), false);
	WP_MagicWandP4Page = new wxPanel(SB_ToolsNotebook, wxID_WPMAGICWANDP4PAGE, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_MagicWandSizer;
	VB_MagicWandSizer = new wxBoxSizer(wxVERTICAL);

	wxBoxSizer* HB_WandToleranceSizer;
	HB_WandToleranceSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_WandToleranceTitle = new wxStaticText(WP_MagicWandP4Page, wxID_TXTWANDTOLERANCETITLE, _("Tolerance:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_WandToleranceTitle->Wrap(-1);
	HB_WandToleranceSizer->Add(Txt_WandToleranceTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_WandTolerance = new wxSpinCtrl(WP_MagicWandP4Page, wxID_SPNCTRLWANDTOLERANCE, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 255, 30);
	HB_WandToleranceSizer->Add(SpnCtrl_WandTolerance, 0, wxALL, 5);


	VB_MagicWandSizer->Add(HB_WandToleranceSizer, 0, wxEXPAND, 5);

	SplitterWandToleranceSimilar = new wxStaticLine(WP_MagicWandP4Page, wxID_SPLITTERWANDTOLERANCESIMILAR, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_MagicWandSizer->Add(SplitterWandToleranceSimilar, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* VB_OnlySimilarSizer;
	VB_OnlySimilarSizer = new wxBoxSizer(wxVERTICAL);

	ChB_OnlySimilar = new wxCheckBox(WP_MagicWandP4Page, wxID_CHBONLYSIMILAR, _("Pouze sousedící pixely:"), wxDefaultPosition, wxDefaultSize, wxALIGN_RIGHT);
	VB_OnlySimilarSizer->Add(ChB_OnlySimilar, 0, wxTOP | wxBOTTOM | wxRIGHT, 5);


	VB_MagicWandSizer->Add(VB_OnlySimilarSizer, 0, wxEXPAND, 5);


	WP_MagicWandP4Page->SetSizer(VB_MagicWandSizer);
	WP_MagicWandP4Page->Layout();
	VB_MagicWandSizer->Fit(WP_MagicWandP4Page);
	SB_ToolsNotebook->AddPage(WP_MagicWandP4Page, _("a page"), false);
	WP_BrushP5Page = new wxPanel(SB_ToolsNotebook, wxID_WPBRUSHP5PAGE, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_BrushSizer;
	VB_BrushSizer = new wxBoxSizer(wxVERTICAL);

	wxBoxSizer* HB_BrushType;
	HB_BrushType = new wxBoxSizer(wxHORIZONTAL);

	Txt_BrushTypeTitle = new wxStaticText(WP_BrushP5Page, wxID_TXTBRUSHTYPETITLE, _("Tvar štětce:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_BrushTypeTitle->Wrap(-1);
	HB_BrushType->Add(Txt_BrushTypeTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxArrayString ChC_BrushTypeChoices;
	ChC_BrushType = new wxChoice(WP_BrushP5Page, wxID_CHCBRUSHTYPE, wxDefaultPosition, wxDefaultSize, ChC_BrushTypeChoices, 0);
	ChC_BrushType->SetSelection(0);
	HB_BrushType->Add(ChC_BrushType, 1, wxALL, 5);


	VB_BrushSizer->Add(HB_BrushType, 0, wxEXPAND, 5);

	SplitterBrushTypeSizer = new wxStaticLine(WP_BrushP5Page, wxID_SPLITTERBRUSHTYPESIZE, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_BrushSizer->Add(SplitterBrushTypeSizer, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_BrushSize;
	HB_BrushSize = new wxBoxSizer(wxHORIZONTAL);

	Txt_BrushSizeTitle = new wxStaticText(WP_BrushP5Page, wxID_TXTBRUUSHSIZETITLE, _("Velikost štětce (px):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_BrushSizeTitle->Wrap(-1);
	HB_BrushSize->Add(Txt_BrushSizeTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	Sld_BrushSize = new wxSlider(WP_BrushP5Page, wxID_SLDBRUSHSIZE, 5, 1, 100, wxDefaultPosition, wxDefaultSize, wxSL_HORIZONTAL | wxSL_MIN_MAX_LABELS);
	HB_BrushSize->Add(Sld_BrushSize, 1, wxALL, 5);


	VB_BrushSizer->Add(HB_BrushSize, 0, wxEXPAND, 5);

	SplitterSizeHardness = new wxStaticLine(WP_BrushP5Page, wxID_SPLITTERSIZEHARDNESS, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_BrushSizer->Add(SplitterSizeHardness, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_BrushHardness;
	HB_BrushHardness = new wxBoxSizer(wxHORIZONTAL);

	Txt_BrushHardnessTitle = new wxStaticText(WP_BrushP5Page, wxID_TXTBRUSHHARDNESSTITLE, _("Tvrdost (%):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_BrushHardnessTitle->Wrap(-1);
	HB_BrushHardness->Add(Txt_BrushHardnessTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	Sld_BrushHardness = new wxSlider(WP_BrushP5Page, wxID_SLDBRUSHHARDNESS, 100, 1, 100, wxDefaultPosition, wxDefaultSize, wxSL_HORIZONTAL | wxSL_MIN_MAX_LABELS);
	HB_BrushHardness->Add(Sld_BrushHardness, 1, wxALL, 5);


	VB_BrushSizer->Add(HB_BrushHardness, 0, wxEXPAND, 5);

	SplitterHardnessOpacity = new wxStaticLine(WP_BrushP5Page, wxID_SPLITTERHARDNESSOPACITY, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_BrushSizer->Add(SplitterHardnessOpacity, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_BrushOpacity;
	HB_BrushOpacity = new wxBoxSizer(wxHORIZONTAL);

	Txt_BrushOpacityTitle = new wxStaticText(WP_BrushP5Page, wxID_TXTBRUSHOPACITYTITLE, _("Krytí (%):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_BrushOpacityTitle->Wrap(-1);
	HB_BrushOpacity->Add(Txt_BrushOpacityTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	Sld_BrushOpacity = new wxSlider(WP_BrushP5Page, wxID_SLDBRUSHOPACITY, 100, 1, 100, wxDefaultPosition, wxDefaultSize, wxSL_HORIZONTAL | wxSL_MIN_MAX_LABELS);
	HB_BrushOpacity->Add(Sld_BrushOpacity, 1, wxALL, 5);


	VB_BrushSizer->Add(HB_BrushOpacity, 0, wxEXPAND, 5);


	WP_BrushP5Page->SetSizer(VB_BrushSizer);
	WP_BrushP5Page->Layout();
	VB_BrushSizer->Fit(WP_BrushP5Page);
	SB_ToolsNotebook->AddPage(WP_BrushP5Page, _("a page"), false);
	WP_EraseP6Page = new wxPanel(SB_ToolsNotebook, wxID_WPERASEP6PAGE, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_EraseBrushSizer;
	VB_EraseBrushSizer = new wxBoxSizer(wxVERTICAL);

	wxBoxSizer* HB_EraseBrushType;
	HB_EraseBrushType = new wxBoxSizer(wxHORIZONTAL);

	Txt_EraseBrushTypeTitle = new wxStaticText(WP_EraseP6Page, wxID_TXTERASEBRUSHTYPETITLE, _("Tvar štětce:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_EraseBrushTypeTitle->Wrap(-1);
	HB_EraseBrushType->Add(Txt_EraseBrushTypeTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxArrayString ChC_EraseBrushTypeChoices;
	ChC_EraseBrushType = new wxChoice(WP_EraseP6Page, wxID_CHCERASEBRUSHTYPE, wxDefaultPosition, wxDefaultSize, ChC_EraseBrushTypeChoices, 0);
	ChC_EraseBrushType->SetSelection(0);
	HB_EraseBrushType->Add(ChC_EraseBrushType, 1, wxALL, 5);


	VB_EraseBrushSizer->Add(HB_EraseBrushType, 0, wxEXPAND, 5);

	SplitterEraseBrushTypeSizer = new wxStaticLine(WP_EraseP6Page, wxID_SPLITTERBERASERUSHTYPESIZE, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_EraseBrushSizer->Add(SplitterEraseBrushTypeSizer, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_EraseBrushSize;
	HB_EraseBrushSize = new wxBoxSizer(wxHORIZONTAL);

	Txt_EraseBrushSizeTitle = new wxStaticText(WP_EraseP6Page, wxID_TXTERASEBRUUSHSIZETITLE, _("Velikost štětce (px):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_EraseBrushSizeTitle->Wrap(-1);
	HB_EraseBrushSize->Add(Txt_EraseBrushSizeTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	Sld_EraseBrushSize = new wxSlider(WP_EraseP6Page, wxID_SLDERASEBRUSHSIZE, 5, 1, 100, wxDefaultPosition, wxDefaultSize, wxSL_HORIZONTAL | wxSL_MIN_MAX_LABELS);
	HB_EraseBrushSize->Add(Sld_EraseBrushSize, 1, wxALL, 5);


	VB_EraseBrushSizer->Add(HB_EraseBrushSize, 0, wxEXPAND, 5);

	SplitterEraseSizeHardness = new wxStaticLine(WP_EraseP6Page, wxID_SPLITTERERASESIZEHARDNESS, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_EraseBrushSizer->Add(SplitterEraseSizeHardness, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_EraseBrushHardness;
	HB_EraseBrushHardness = new wxBoxSizer(wxHORIZONTAL);

	Txt_EraseBrushHardnessTitle = new wxStaticText(WP_EraseP6Page, wxID_TXTERASEBRUSHHARDNESSTITLE, _("Tvrdost (%):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_EraseBrushHardnessTitle->Wrap(-1);
	HB_EraseBrushHardness->Add(Txt_EraseBrushHardnessTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	Sld_EraseBrushHardness = new wxSlider(WP_EraseP6Page, wxID_SLDERASEBRUSHHARDNESS, 100, 1, 100, wxDefaultPosition, wxDefaultSize, wxSL_HORIZONTAL | wxSL_MIN_MAX_LABELS);
	HB_EraseBrushHardness->Add(Sld_EraseBrushHardness, 1, wxALL, 5);


	VB_EraseBrushSizer->Add(HB_EraseBrushHardness, 0, wxEXPAND, 5);

	SplitterEraseHardnessOpacity = new wxStaticLine(WP_EraseP6Page, wxID_SPLITTERERASEHARDNESSOPACITY, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_EraseBrushSizer->Add(SplitterEraseHardnessOpacity, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_EraseBrushOpacity;
	HB_EraseBrushOpacity = new wxBoxSizer(wxHORIZONTAL);

	Txt_EraseBrushOpacityTitle = new wxStaticText(WP_EraseP6Page, wxID_TXTERASEBRUSHOPACITYTITLE, _("Krytí (%):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_EraseBrushOpacityTitle->Wrap(-1);
	HB_EraseBrushOpacity->Add(Txt_EraseBrushOpacityTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	Sld_EraseBrushOpacity = new wxSlider(WP_EraseP6Page, wxID_SLDERASEBRUSHOPACITY, 100, 1, 100, wxDefaultPosition, wxDefaultSize, wxSL_HORIZONTAL | wxSL_MIN_MAX_LABELS);
	HB_EraseBrushOpacity->Add(Sld_EraseBrushOpacity, 1, wxALL, 5);


	VB_EraseBrushSizer->Add(HB_EraseBrushOpacity, 0, wxEXPAND, 5);


	WP_EraseP6Page->SetSizer(VB_EraseBrushSizer);
	WP_EraseP6Page->Layout();
	VB_EraseBrushSizer->Fit(WP_EraseP6Page);
	SB_ToolsNotebook->AddPage(WP_EraseP6Page, _("a page"), false);
	WP_HealingBrushP7Panel = new wxPanel(SB_ToolsNotebook, wxID_WP_HEALINGBRUSHP7PANEL, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_HealingBrushSizer;
	VB_HealingBrushSizer = new wxBoxSizer(wxVERTICAL);

	wxBoxSizer* HB_HealTypeSizer;
	HB_HealTypeSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_HealTypeTitle = new wxStaticText(WP_HealingBrushP7Panel, wxID_TXTHEALTYPETITLE, _("Typ retuše:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_HealTypeTitle->Wrap(-1);
	HB_HealTypeSizer->Add(Txt_HealTypeTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxArrayString ChC_HealTypeChoices;
	ChC_HealType = new wxChoice(WP_HealingBrushP7Panel, wxID_CHCHEALTYPE, wxDefaultPosition, wxDefaultSize, ChC_HealTypeChoices, 0);
	ChC_HealType->SetSelection(0);
	HB_HealTypeSizer->Add(ChC_HealType, 1, wxALL, 5);

	SplitterHealTypeLook = new wxStaticLine(WP_HealingBrushP7Panel, wxID_SPLITTERHEALTYPELOOK, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_HealTypeSizer->Add(SplitterHealTypeLook, 0, wxEXPAND | wxALL, 5);

	wxArrayString ChC_HealBrushTypeChoices;
	ChC_HealBrushType = new wxChoice(WP_HealingBrushP7Panel, wxID_CHCHEALBRUSHTYPE, wxDefaultPosition, wxDefaultSize, ChC_HealBrushTypeChoices, 0);
	ChC_HealBrushType->SetSelection(0);
	HB_HealTypeSizer->Add(ChC_HealBrushType, 1, wxALL, 5);


	VB_HealingBrushSizer->Add(HB_HealTypeSizer, 0, wxEXPAND, 5);

	SplitterHealTypeSize = new wxStaticLine(WP_HealingBrushP7Panel, wxID_SPLITTERHEALTYPESIZE, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_HealingBrushSizer->Add(SplitterHealTypeSize, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_HealBrushSize;
	HB_HealBrushSize = new wxBoxSizer(wxHORIZONTAL);

	Txt_HealBrushSizeTitle = new wxStaticText(WP_HealingBrushP7Panel, wxID_TXTHEALBRUSHSIZETITLE, _("Velikost štětce (px):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_HealBrushSizeTitle->Wrap(-1);
	HB_HealBrushSize->Add(Txt_HealBrushSizeTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	Sld_HealBrushSize = new wxSlider(WP_HealingBrushP7Panel, wxID_SLDHEALBRUSHSIZE, 5, 1, 100, wxDefaultPosition, wxDefaultSize, wxSL_HORIZONTAL | wxSL_MIN_MAX_LABELS);
	HB_HealBrushSize->Add(Sld_HealBrushSize, 1, wxALL, 5);


	VB_HealingBrushSizer->Add(HB_HealBrushSize, 0, wxEXPAND, 5);

	SplitterHealSizeHardness = new wxStaticLine(WP_HealingBrushP7Panel, wxID_SPLITTERHEALSIZEHARDNESS, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_HealingBrushSizer->Add(SplitterHealSizeHardness, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_HealBrushHardnessSizer;
	HB_HealBrushHardnessSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_HealBrushHardnessTitle = new wxStaticText(WP_HealingBrushP7Panel, wxID_TXTHEALBRUSHHARDNESSTITLE, _("Tvrdost (%):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_HealBrushHardnessTitle->Wrap(-1);
	HB_HealBrushHardnessSizer->Add(Txt_HealBrushHardnessTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	Sld_HealBrushHardness = new wxSlider(WP_HealingBrushP7Panel, wxID_SLDHEALBRUSHHARDNESS, 100, 1, 100, wxDefaultPosition, wxDefaultSize, wxSL_HORIZONTAL | wxSL_MIN_MAX_LABELS);
	HB_HealBrushHardnessSizer->Add(Sld_HealBrushHardness, 1, wxALL, 5);


	VB_HealingBrushSizer->Add(HB_HealBrushHardnessSizer, 0, wxEXPAND, 5);

	SplitterHealHardnessOpacity = new wxStaticLine(WP_HealingBrushP7Panel, wxID_SPLITTERHEALHARDNESSOPACITY, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_HealingBrushSizer->Add(SplitterHealHardnessOpacity, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_HealBrushOpacity;
	HB_HealBrushOpacity = new wxBoxSizer(wxHORIZONTAL);

	Txt_HealOpacityTitle = new wxStaticText(WP_HealingBrushP7Panel, wxID_TXTHAELOPACITYTITLE, _("Krytí (%):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_HealOpacityTitle->Wrap(-1);
	HB_HealBrushOpacity->Add(Txt_HealOpacityTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	Sld_HealOpacity = new wxSlider(WP_HealingBrushP7Panel, wxID_SLDHEALOPACITY, 100, 1, 100, wxDefaultPosition, wxDefaultSize, wxSL_HORIZONTAL | wxSL_MIN_MAX_LABELS);
	HB_HealBrushOpacity->Add(Sld_HealOpacity, 1, wxALL, 5);


	VB_HealingBrushSizer->Add(HB_HealBrushOpacity, 0, wxEXPAND, 5);


	WP_HealingBrushP7Panel->SetSizer(VB_HealingBrushSizer);
	WP_HealingBrushP7Panel->Layout();
	VB_HealingBrushSizer->Fit(WP_HealingBrushP7Panel);
	SB_ToolsNotebook->AddPage(WP_HealingBrushP7Panel, _("a page"), false);
	WP_CloneStampP8Page = new wxPanel(SB_ToolsNotebook, wxID_WPCLONESTAMPP8PAGE, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_CloneStampSizer;
	VB_CloneStampSizer = new wxBoxSizer(wxVERTICAL);

	wxBoxSizer* HB_CloneBrushType;
	HB_CloneBrushType = new wxBoxSizer(wxHORIZONTAL);

	Txt_CloneBrushTypeTitle = new wxStaticText(WP_CloneStampP8Page, wxID_TXTCLONEBRUSHTYPETITLE, _("Tvar štětce:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_CloneBrushTypeTitle->Wrap(-1);
	HB_CloneBrushType->Add(Txt_CloneBrushTypeTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxArrayString ChC_CloneBrushTypeChoices;
	ChC_CloneBrushType = new wxChoice(WP_CloneStampP8Page, wxID_CHCCLONEBRUSHTYPE, wxDefaultPosition, wxDefaultSize, ChC_CloneBrushTypeChoices, 0);
	ChC_CloneBrushType->SetSelection(0);
	HB_CloneBrushType->Add(ChC_CloneBrushType, 1, wxALL, 5);


	VB_CloneStampSizer->Add(HB_CloneBrushType, 0, wxEXPAND, 5);

	SplitterCloneTypeSize = new wxStaticLine(WP_CloneStampP8Page, wxID_SPLITTERCLONETYPESIZE, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_CloneStampSizer->Add(SplitterCloneTypeSize, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_CloneBrushSize;
	HB_CloneBrushSize = new wxBoxSizer(wxHORIZONTAL);

	Txt_CloneSizeTitle = new wxStaticText(WP_CloneStampP8Page, wxID_TXTCLONESIZETITLE, _("Velikost štětce (px):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_CloneSizeTitle->Wrap(-1);
	HB_CloneBrushSize->Add(Txt_CloneSizeTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	Sld_CloneBrushSize = new wxSlider(WP_CloneStampP8Page, wxID_SLDCLONEBRUSHSIZE, 5, 1, 100, wxDefaultPosition, wxDefaultSize, wxSL_HORIZONTAL | wxSL_MIN_MAX_LABELS);
	HB_CloneBrushSize->Add(Sld_CloneBrushSize, 1, wxALL, 5);


	VB_CloneStampSizer->Add(HB_CloneBrushSize, 0, wxEXPAND, 5);

	SplitterCloneBrushSizeHardness = new wxStaticLine(WP_CloneStampP8Page, wxID_SPLITTERCLONEBRUSHSIZEHARDNESS, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_CloneStampSizer->Add(SplitterCloneBrushSizeHardness, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_CloneBrushHardness;
	HB_CloneBrushHardness = new wxBoxSizer(wxHORIZONTAL);

	Txt_CloneBrushHardnessTitle = new wxStaticText(WP_CloneStampP8Page, wxID_TXTCLONEBRUSHHARDNESSTITLE, _("Tvrdost (%):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_CloneBrushHardnessTitle->Wrap(-1);
	HB_CloneBrushHardness->Add(Txt_CloneBrushHardnessTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	Sld_CloneBrushHardness = new wxSlider(WP_CloneStampP8Page, wxID_SLDCLONEBRUSHHARDNESS, 100, 1, 100, wxDefaultPosition, wxDefaultSize, wxSL_HORIZONTAL | wxSL_MIN_MAX_LABELS);
	HB_CloneBrushHardness->Add(Sld_CloneBrushHardness, 1, wxALL, 5);


	VB_CloneStampSizer->Add(HB_CloneBrushHardness, 0, wxEXPAND, 5);

	SplitterCloneBrushHardnessOpacity = new wxStaticLine(WP_CloneStampP8Page, wxID_SPLITTERCLONEBRUSHHARDNESSOPACITY, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_CloneStampSizer->Add(SplitterCloneBrushHardnessOpacity, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_CloneBrushOpacity;
	HB_CloneBrushOpacity = new wxBoxSizer(wxHORIZONTAL);

	Txt_CloneBrushOpacityTitle = new wxStaticText(WP_CloneStampP8Page, wxID_TXTCLONEBRUSHOPACITYTITLE, _("Krytí (%):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_CloneBrushOpacityTitle->Wrap(-1);
	HB_CloneBrushOpacity->Add(Txt_CloneBrushOpacityTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	Sld_CloneBrushOpacity = new wxSlider(WP_CloneStampP8Page, wxID_SLDCLONEBRUSHOPACITY, 100, 1, 100, wxDefaultPosition, wxDefaultSize, wxSL_HORIZONTAL | wxSL_MIN_MAX_LABELS);
	HB_CloneBrushOpacity->Add(Sld_CloneBrushOpacity, 1, wxALL, 5);


	VB_CloneStampSizer->Add(HB_CloneBrushOpacity, 0, wxEXPAND, 5);


	WP_CloneStampP8Page->SetSizer(VB_CloneStampSizer);
	WP_CloneStampP8Page->Layout();
	VB_CloneStampSizer->Fit(WP_CloneStampP8Page);
	SB_ToolsNotebook->AddPage(WP_CloneStampP8Page, _("a page"), false);
	WP_EyeDropperP9Page = new wxPanel(SB_ToolsNotebook, wxID_WPEXEDROPPERP9PAGE, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_EyeDropperSizer;
	VB_EyeDropperSizer = new wxBoxSizer(wxVERTICAL);

	wxBoxSizer* HB_MatrixSizer;
	HB_MatrixSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_MatrixTitle = new wxStaticText(WP_EyeDropperP9Page, wxID_TXTMATRIXTITLE, _("Bodový vzorek:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_MatrixTitle->Wrap(-1);
	HB_MatrixSizer->Add(Txt_MatrixTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxString ChC_MatrixChoices[] = { _("Bodový 1x1"), _("Průměr 3x3"), _("Průměr 5x5") };
	int ChC_MatrixNChoices = sizeof(ChC_MatrixChoices) / sizeof(wxString);
	ChC_Matrix = new wxChoice(WP_EyeDropperP9Page, wxID_CHCMATRIX, wxDefaultPosition, wxDefaultSize, ChC_MatrixNChoices, ChC_MatrixChoices, 0);
	ChC_Matrix->SetSelection(0);
	HB_MatrixSizer->Add(ChC_Matrix, 1, wxALL, 5);


	VB_EyeDropperSizer->Add(HB_MatrixSizer, 0, wxEXPAND, 5);


	WP_EyeDropperP9Page->SetSizer(VB_EyeDropperSizer);
	WP_EyeDropperP9Page->Layout();
	VB_EyeDropperSizer->Fit(WP_EyeDropperP9Page);
	SB_ToolsNotebook->AddPage(WP_EyeDropperP9Page, _("a page"), false);
	WP_FloodFillP10Page = new wxPanel(SB_ToolsNotebook, wxID_FLOODFILLP10PAGE, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_FloodFillSizer;
	VB_FloodFillSizer = new wxBoxSizer(wxVERTICAL);

	wxBoxSizer* HB_FloodToleranceSizer;
	HB_FloodToleranceSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_FloodToleranceTitle = new wxStaticText(WP_FloodFillP10Page, wxID_TXTFLOODTOLERANCETITLE, _("Tolerance:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_FloodToleranceTitle->Wrap(-1);
	HB_FloodToleranceSizer->Add(Txt_FloodToleranceTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	Sld_FloodTolerance = new wxSlider(WP_FloodFillP10Page, wxID_SLDFLOODTOLERANCE, 255, 0, 255, wxDefaultPosition, wxDefaultSize, wxSL_HORIZONTAL | wxSL_MIN_MAX_LABELS);
	HB_FloodToleranceSizer->Add(Sld_FloodTolerance, 1, wxALL, 5);


	VB_FloodFillSizer->Add(HB_FloodToleranceSizer, 0, wxEXPAND, 5);

	SplitterFloodToleranceSimilar = new wxStaticLine(WP_FloodFillP10Page, wxID_SPLITTERFLOODTOLERANCESIZER, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_FloodFillSizer->Add(SplitterFloodToleranceSimilar, 0, wxEXPAND | wxALL, 5);

	ChB_Similar = new wxCheckBox(WP_FloodFillP10Page, wxID_CHBSIMILAR, _("Pouze sousedící pixely:"), wxDefaultPosition, wxDefaultSize, wxALIGN_RIGHT);
	VB_FloodFillSizer->Add(ChB_Similar, 0, wxALL, 5);


	WP_FloodFillP10Page->SetSizer(VB_FloodFillSizer);
	WP_FloodFillP10Page->Layout();
	VB_FloodFillSizer->Fit(WP_FloodFillP10Page);
	SB_ToolsNotebook->AddPage(WP_FloodFillP10Page, _("a page"), false);
	WP_EmptyP11Page = new wxPanel(SB_ToolsNotebook, wxID_WPEMPTYP11PAGE, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_P8Sizer;
	VB_P8Sizer = new wxBoxSizer(wxVERTICAL);

	wxBoxSizer* HB_EmptySizer;
	HB_EmptySizer = new wxBoxSizer(wxHORIZONTAL);


	HB_EmptySizer->Add(0, 0, 1, wxEXPAND, 5);

	Txt_EmptyText = new wxStaticText(WP_EmptyP11Page, wxID_TXTEMPTYTEXT, _("Tento nástroj nemá žádná další nastavení."), wxDefaultPosition, wxDefaultSize, 0);
	Txt_EmptyText->Wrap(-1);
	HB_EmptySizer->Add(Txt_EmptyText, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);


	HB_EmptySizer->Add(0, 0, 1, wxEXPAND, 5);


	VB_P8Sizer->Add(HB_EmptySizer, 1, wxEXPAND, 5);


	WP_EmptyP11Page->SetSizer(VB_P8Sizer);
	WP_EmptyP11Page->Layout();
	VB_P8Sizer->Fit(WP_EmptyP11Page);
	SB_ToolsNotebook->AddPage(WP_EmptyP11Page, _("a page"), false);

	VSB_ToolsSizer->Add(SB_ToolsNotebook, 0, wxEXPAND | wxALL, 5);


	VB_MainPanelSizer->Add(VSB_ToolsSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_Color;
	VSB_Color = new wxStaticBoxSizer(new wxStaticBox(this, wxID_VSBCOLOR, _("Barevná paleta")), wxVERTICAL);

	wxBoxSizer* VB_ColorSizer;
	VB_ColorSizer = new wxBoxSizer(wxVERTICAL);

	WP_Color = new wxPanel(VSB_Color->GetStaticBox(), wxID_WPCOLOR, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	VB_ColorSizer->Add(WP_Color, 1, wxEXPAND | wxALL, 5);


	VSB_Color->Add(VB_ColorSizer, 1, wxEXPAND, 5);


	VB_MainPanelSizer->Add(VSB_Color, 1, wxEXPAND, 5);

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

P_GfxToolsPanel::~P_GfxToolsPanel()
{}
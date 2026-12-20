#include "VideoToolsPage.h"

///////////////////////////////////////////////////////////////////////////

P_VideoToolsPanel::P_VideoToolsPanel(wxWindow* parent, wxWindowID id, const wxPoint& pos, const wxSize& size, long style, const wxString& name) : wxPanel(parent, id, pos, size, style, name)
{
	wxBoxSizer* VB_MainSizer;
	VB_MainSizer = new wxBoxSizer(wxVERTICAL);

	WP_MainPanel = new wxPanel(this, wxID_WPMAINPANEL, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_MainPanelSizer;
	VB_MainPanelSizer = new wxBoxSizer(wxVERTICAL);

	wxStaticBoxSizer* VSB_Clips;
	VSB_Clips = new wxStaticBoxSizer(new wxStaticBox(WP_MainPanel, wxID_VSBCLIPS, _("Stopy a klipy")), wxVERTICAL);

	LstCtrl_Clips = new wxListCtrl(VSB_Clips->GetStaticBox(), wxID_LSTCTRLCLIPS, wxDefaultPosition, wxDefaultSize, wxLC_REPORT | wxLC_SINGLE_SEL);
	LstCtrl_Clips->SetMinSize(wxSize(-1, 150));

	VSB_Clips->Add(LstCtrl_Clips, 1, wxALL | wxEXPAND, 5);

	wxBoxSizer* HB_ClipAdd;
	HB_ClipAdd = new wxBoxSizer(wxHORIZONTAL);


	HB_ClipAdd->Add(0, 0, 1, wxEXPAND, 5);

	Btn_AddVideoTrack = new wxButton(VSB_Clips->GetStaticBox(), wxID_BTNADDVIDEOTRACK, _("Přidat Video"), wxDefaultPosition, wxDefaultSize, 0);
	HB_ClipAdd->Add(Btn_AddVideoTrack, 0, wxALL, 5);

	Btn_AddAudioTrack = new wxButton(VSB_Clips->GetStaticBox(), wxID_BTNADDAUDIOTRACK, _("Přidat Audio"), wxDefaultPosition, wxDefaultSize, 0);
	HB_ClipAdd->Add(Btn_AddAudioTrack, 0, wxALL, 5);

	Btn_AddEffectTrack = new wxButton(VSB_Clips->GetStaticBox(), wxID_BTNADDEFFECTTRACK, _("Přidat effekt"), wxDefaultPosition, wxDefaultSize, 0);
	HB_ClipAdd->Add(Btn_AddEffectTrack, 0, wxALL, 5);

	SplitterAddRemoveClip = new wxStaticLine(VSB_Clips->GetStaticBox(), wxID_ANY, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_ClipAdd->Add(SplitterAddRemoveClip, 0, wxEXPAND | wxALL, 5);

	Btn_RemoveClip = new wxButton(VSB_Clips->GetStaticBox(), wxID_BTNREMOVECLIP, _("Smazat stopu"), wxDefaultPosition, wxDefaultSize, 0);
	HB_ClipAdd->Add(Btn_RemoveClip, 0, wxALL, 5);


	HB_ClipAdd->Add(0, 0, 1, wxEXPAND, 5);


	VSB_Clips->Add(HB_ClipAdd, 0, wxEXPAND, 5);

	SplitterAddMoveClip = new wxStaticLine(VSB_Clips->GetStaticBox(), wxID_SPLITTERADDMOVECLIP, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Clips->Add(SplitterAddMoveClip, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_MoveClip;
	HB_MoveClip = new wxBoxSizer(wxHORIZONTAL);


	HB_MoveClip->Add(0, 0, 1, wxEXPAND, 5);

	Btn_MoveClipUp = new wxButton(VSB_Clips->GetStaticBox(), wxID_BTNMOVECLIPUP, _("Posunout nahoru"), wxDefaultPosition, wxDefaultSize, 0);
	HB_MoveClip->Add(Btn_MoveClipUp, 0, wxALL, 5);

	Btn_MoveClipDown = new wxButton(VSB_Clips->GetStaticBox(), wxID_BTNMOVECLIPDOWN, _("Posunout dolů"), wxDefaultPosition, wxDefaultSize, 0);
	HB_MoveClip->Add(Btn_MoveClipDown, 0, wxALL, 5);

	SplitterMoveAddTrack = new wxStaticLine(VSB_Clips->GetStaticBox(), wxID_SPLITTERMOVEADDTRACK, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_MoveClip->Add(SplitterMoveAddTrack, 0, wxEXPAND | wxALL, 5);

	Btn_AddTrack = new wxButton(VSB_Clips->GetStaticBox(), wxID_BTNADDTRACK, _("Přidat klip do stopy"), wxDefaultPosition, wxDefaultSize, 0);
	HB_MoveClip->Add(Btn_AddTrack, 0, wxALL, 5);


	HB_MoveClip->Add(0, 0, 1, wxEXPAND, 5);


	VSB_Clips->Add(HB_MoveClip, 0, wxEXPAND, 5);


	VB_MainPanelSizer->Add(VSB_Clips, 0, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_ClipProperties;
	VSB_ClipProperties = new wxStaticBoxSizer(new wxStaticBox(WP_MainPanel, wxID_VSBCLIPPROPERTIES, _("Vlastnosti klipu")), wxVERTICAL);

	wxBoxSizer* HB_ClipName;
	HB_ClipName = new wxBoxSizer(wxHORIZONTAL);

	Txt_ClipName = new wxStaticText(VSB_ClipProperties->GetStaticBox(), wxID_TXTCLIPNAME, _("Název klipu:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ClipName->Wrap(-1);
	HB_ClipName->Add(Txt_ClipName, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	TxtCtrl_ClipName = new wxTextCtrl(VSB_ClipProperties->GetStaticBox(), wxID_TXTCTRLCLIPNAME, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_READONLY | wxTE_RICH | wxTE_RICH2);
	HB_ClipName->Add(TxtCtrl_ClipName, 1, wxALL, 5);


	VSB_ClipProperties->Add(HB_ClipName, 0, wxEXPAND, 5);

	SplitterClipNamePos = new wxStaticLine(VSB_ClipProperties->GetStaticBox(), wxID_SPLITTERCLIPNAMEPOS, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_ClipProperties->Add(SplitterClipNamePos, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_ClipPosTime;
	HB_ClipPosTime = new wxBoxSizer(wxHORIZONTAL);

	Txt_ClipPos = new wxStaticText(VSB_ClipProperties->GetStaticBox(), wxID_TXTCLIPPOS, _("Pozice na Timeline:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ClipPos->Wrap(-1);
	HB_ClipPosTime->Add(Txt_ClipPos, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrlD_ClipPos = new wxSpinCtrlDouble(VSB_ClipProperties->GetStaticBox(), wxID_SPNCTRLDCLIPPOS, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999999, 0, 0.01);
	SpnCtrlD_ClipPos->SetDigits(2);
	HB_ClipPosTime->Add(SpnCtrlD_ClipPos, 1, wxALL, 5);

	SplitterClipPosTime = new wxStaticLine(VSB_ClipProperties->GetStaticBox(), wxID_SPLITTERCLIPPOSTIME, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_ClipPosTime->Add(SplitterClipPosTime, 0, wxEXPAND | wxALL, 5);

	Txt_ClipTime = new wxStaticText(VSB_ClipProperties->GetStaticBox(), wxID_TXTCLIPTIME, _("Délka klipu:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ClipTime->Wrap(-1);
	HB_ClipPosTime->Add(Txt_ClipTime, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrlD_ClipTime = new wxSpinCtrlDouble(VSB_ClipProperties->GetStaticBox(), wxID_SPNCTRLDCLIPTIME, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999999, 0, 0.01);
	SpnCtrlD_ClipTime->SetDigits(2);
	HB_ClipPosTime->Add(SpnCtrlD_ClipTime, 1, wxALL, 5);


	VSB_ClipProperties->Add(HB_ClipPosTime, 1, wxEXPAND, 5);

	SplitterClipPosPlay = new wxStaticLine(VSB_ClipProperties->GetStaticBox(), wxID_SPLITTERCLIPPOSPLAY, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_ClipProperties->Add(SplitterClipPosPlay, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_ClipSpeed;
	HB_ClipSpeed = new wxBoxSizer(wxHORIZONTAL);

	Txt_ClipSpeed = new wxStaticText(VSB_ClipProperties->GetStaticBox(), wxID_TXTCLIPSPEED, _("Rychlost přehrávání:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ClipSpeed->Wrap(-1);
	HB_ClipSpeed->Add(Txt_ClipSpeed, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_ClipSpeed = new wxSpinCtrl(VSB_ClipProperties->GetStaticBox(), wxID_SPNCTRLCLIPSPEED, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 1, 800, 100);
	HB_ClipSpeed->Add(SpnCtrl_ClipSpeed, 1, wxALL, 5);

	Txt_ClipSpeedPercent = new wxStaticText(VSB_ClipProperties->GetStaticBox(), wxID_TXTCLIPSPEEDPERCENT, _("%"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ClipSpeedPercent->Wrap(-1);
	HB_ClipSpeed->Add(Txt_ClipSpeedPercent, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SplitterTxtSpeedReverse = new wxStaticLine(VSB_ClipProperties->GetStaticBox(), wxID_SPLITTERTXTSPEEDREVERSE, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_ClipSpeed->Add(SplitterTxtSpeedReverse, 0, wxEXPAND | wxALL, 5);

	ChcB_PlayReverse = new wxCheckBox(VSB_ClipProperties->GetStaticBox(), wxID_CHCBPLAYREVERSE, _("Přehrát pozpátku: "), wxDefaultPosition, wxDefaultSize, wxALIGN_RIGHT);
	HB_ClipSpeed->Add(ChcB_PlayReverse, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);


	VSB_ClipProperties->Add(HB_ClipSpeed, 1, wxEXPAND, 5);

	SplitterPlaySpeedBlendMode = new wxStaticLine(VSB_ClipProperties->GetStaticBox(), wxID_SPLITTERPLAYSPEEDBLENDMODE, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_ClipProperties->Add(SplitterPlaySpeedBlendMode, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_BlendSpeed;
	HB_BlendSpeed = new wxBoxSizer(wxHORIZONTAL);

	Txt_BlendSpeed = new wxStaticText(VSB_ClipProperties->GetStaticBox(), wxID_TXTBLEDNSPEED, _("Režim prolnutí:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_BlendSpeed->Wrap(-1);
	HB_BlendSpeed->Add(Txt_BlendSpeed, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxString ChC_BlendModeChoices[] = { _("Normal"), _("Add"), _("Multiply"), _("Screen"), _("Overlay"), _("Substract"), _("Divide"), _("Difference"), _("Dodge") };
	int ChC_BlendModeNChoices = sizeof(ChC_BlendModeChoices) / sizeof(wxString);
	ChC_BlendMode = new wxChoice(VSB_ClipProperties->GetStaticBox(), wxID_CHCBLENDMODE, wxDefaultPosition, wxDefaultSize, ChC_BlendModeNChoices, ChC_BlendModeChoices, 0);
	ChC_BlendMode->SetSelection(0);
	HB_BlendSpeed->Add(ChC_BlendMode, 1, wxALL, 5);


	VSB_ClipProperties->Add(HB_BlendSpeed, 1, wxEXPAND, 5);


	VB_MainPanelSizer->Add(VSB_ClipProperties, 0, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_Transforms;
	VSB_Transforms = new wxStaticBoxSizer(new wxStaticBox(WP_MainPanel, wxID_VSBTRANSFORMS, _("Transformace")), wxVERTICAL);

	wxBoxSizer* HB_XPos;
	HB_XPos = new wxBoxSizer(wxHORIZONTAL);

	Txt_XPos = new wxStaticText(VSB_Transforms->GetStaticBox(), wxID_TXTXPOS, _("X pozice:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_XPos->Wrap(-1);
	HB_XPos->Add(Txt_XPos, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	Sld_XPos = new wxSlider(VSB_Transforms->GetStaticBox(), wxID_SLDXPOS, 50, 0, 100, wxDefaultPosition, wxDefaultSize, wxSL_HORIZONTAL);
	HB_XPos->Add(Sld_XPos, 1, wxALL, 5);


	VSB_Transforms->Add(HB_XPos, 0, wxEXPAND, 5);

	SplitterXYPos = new wxStaticLine(VSB_Transforms->GetStaticBox(), wxID_SPLITTERXYPOS, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Transforms->Add(SplitterXYPos, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_YPos;
	HB_YPos = new wxBoxSizer(wxHORIZONTAL);

	Txt_YPos = new wxStaticText(VSB_Transforms->GetStaticBox(), wxID_TXTYPOS, _("Y pozice:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_YPos->Wrap(-1);
	HB_YPos->Add(Txt_YPos, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	Sld_YPos = new wxSlider(VSB_Transforms->GetStaticBox(), wxID_SLDYPOS, 50, 0, 100, wxDefaultPosition, wxDefaultSize, wxSL_HORIZONTAL);
	HB_YPos->Add(Sld_YPos, 1, wxALL, 5);


	VSB_Transforms->Add(HB_YPos, 0, wxEXPAND, 5);

	SplitterYPosXSize = new wxStaticLine(VSB_Transforms->GetStaticBox(), wxID_SPLITTERYPOSXSIZE, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Transforms->Add(SplitterYPosXSize, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_XScale;
	HB_XScale = new wxBoxSizer(wxHORIZONTAL);

	Txt_XSize = new wxStaticText(VSB_Transforms->GetStaticBox(), wxID_TXTXSIZE, _("X velikost:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_XSize->Wrap(-1);
	HB_XScale->Add(Txt_XSize, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	Sld_XSize = new wxSlider(VSB_Transforms->GetStaticBox(), wxID_SLDXSIZE, 50, 0, 100, wxDefaultPosition, wxDefaultSize, wxSL_HORIZONTAL);
	HB_XScale->Add(Sld_XSize, 1, wxALL, 5);


	VSB_Transforms->Add(HB_XScale, 0, wxEXPAND, 5);

	SplitterXYSize = new wxStaticLine(VSB_Transforms->GetStaticBox(), wxID_SPLITTERXYSIZE, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Transforms->Add(SplitterXYSize, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_YScale;
	HB_YScale = new wxBoxSizer(wxHORIZONTAL);

	Txt_YSize = new wxStaticText(VSB_Transforms->GetStaticBox(), wxID_TXTYSIZE, _("Y velikost:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_YSize->Wrap(-1);
	HB_YScale->Add(Txt_YSize, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	Sld_YSize = new wxSlider(VSB_Transforms->GetStaticBox(), wxID_SLDYSIZE, 50, 0, 100, wxDefaultPosition, wxDefaultSize, wxSL_HORIZONTAL);
	HB_YScale->Add(Sld_YSize, 1, wxALL, 5);


	VSB_Transforms->Add(HB_YScale, 0, wxEXPAND, 5);

	SplitterYPosRotation = new wxStaticLine(VSB_Transforms->GetStaticBox(), wxID_SPLITTERYPOSROTATION, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Transforms->Add(SplitterYPosRotation, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_Rotations;
	HB_Rotations = new wxBoxSizer(wxHORIZONTAL);

	Txt_Rotation = new wxStaticText(VSB_Transforms->GetStaticBox(), wxID_TXTROTATION, _("Rotace:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_Rotation->Wrap(-1);
	HB_Rotations->Add(Txt_Rotation, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_Rotation = new wxSpinCtrl(VSB_Transforms->GetStaticBox(), wxID_SPNCTRLROTATION, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, -360, 360, 0);
	HB_Rotations->Add(SpnCtrl_Rotation, 1, wxALL, 5);

	SplitterRotationConstrains = new wxStaticLine(VSB_Transforms->GetStaticBox(), wxID_SPLITTEROTATIONCONSTRAINS, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL | wxLI_VERTICAL);
	HB_Rotations->Add(SplitterRotationConstrains, 0, wxEXPAND | wxALL, 5);

	ChcB_Rotation = new wxCheckBox(VSB_Transforms->GetStaticBox(), wxID_CHCBROTATION, _("Zachovat poměr stran"), wxDefaultPosition, wxDefaultSize, wxALIGN_RIGHT);
	HB_Rotations->Add(ChcB_Rotation, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);


	VSB_Transforms->Add(HB_Rotations, 0, wxEXPAND, 5);

	SplitterRotationControls = new wxStaticLine(VSB_Transforms->GetStaticBox(), wxID_SPLITTEROTATIONCONTROLS, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Transforms->Add(SplitterRotationControls, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_ResetTransforms;
	HB_ResetTransforms = new wxBoxSizer(wxHORIZONTAL);


	HB_ResetTransforms->Add(0, 0, 1, wxEXPAND, 5);

	Btn_ResetTransforms = new wxButton(VSB_Transforms->GetStaticBox(), wxID_BTNRESETTRANSFORMS, _("Resetovat transformace"), wxDefaultPosition, wxDefaultSize, 0);
	HB_ResetTransforms->Add(Btn_ResetTransforms, 0, wxALL, 5);


	HB_ResetTransforms->Add(0, 0, 1, wxEXPAND, 5);


	VSB_Transforms->Add(HB_ResetTransforms, 0, wxEXPAND, 5);


	VB_MainPanelSizer->Add(VSB_Transforms, 0, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_ColorGrading;
	VSB_ColorGrading = new wxStaticBoxSizer(new wxStaticBox(WP_MainPanel, wxID_VSBCOLORGRADING, _("Barvení")), wxVERTICAL);

	wxBoxSizer* HB_Exposure;
	HB_Exposure = new wxBoxSizer(wxHORIZONTAL);

	Txt_Exposure = new wxStaticText(VSB_ColorGrading->GetStaticBox(), wxID_TXTEXPOSURE, _("Expozice:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_Exposure->Wrap(-1);
	HB_Exposure->Add(Txt_Exposure, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	Sld_Exposure = new wxSlider(VSB_ColorGrading->GetStaticBox(), wxID_SLDEXPOSURE, 0, -100, 100, wxDefaultPosition, wxDefaultSize, wxSL_BOTH | wxSL_HORIZONTAL | wxSL_LABELS);
	HB_Exposure->Add(Sld_Exposure, 1, wxALL, 5);


	VSB_ColorGrading->Add(HB_Exposure, 0, wxEXPAND, 5);

	SplitterExpCon = new wxStaticLine(VSB_ColorGrading->GetStaticBox(), wxID_SPLITTEREXPCON, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_ColorGrading->Add(SplitterExpCon, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_Contrast;
	HB_Contrast = new wxBoxSizer(wxHORIZONTAL);

	Txt_Contrast = new wxStaticText(VSB_ColorGrading->GetStaticBox(), wxID_TXTCONTRAST, _("Kontrast:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_Contrast->Wrap(-1);
	HB_Contrast->Add(Txt_Contrast, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	Sld_Contrast = new wxSlider(VSB_ColorGrading->GetStaticBox(), wxID_SLDCONTRAST, 100, 0, 200, wxDefaultPosition, wxDefaultSize, wxSL_BOTH | wxSL_HORIZONTAL | wxSL_LABELS);
	HB_Contrast->Add(Sld_Contrast, 1, wxALL, 5);


	VSB_ColorGrading->Add(HB_Contrast, 0, wxEXPAND, 5);

	SplitterConSat = new wxStaticLine(VSB_ColorGrading->GetStaticBox(), wxID_SPLITTERCONSAT, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_ColorGrading->Add(SplitterConSat, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_Saturation;
	HB_Saturation = new wxBoxSizer(wxHORIZONTAL);

	Txt_Saturation = new wxStaticText(VSB_ColorGrading->GetStaticBox(), wxID_TXTSATURATION, _("Saturace:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_Saturation->Wrap(-1);
	HB_Saturation->Add(Txt_Saturation, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	Sld_Saturation = new wxSlider(VSB_ColorGrading->GetStaticBox(), wxID_SLDSATURATION, 100, 0, 200, wxDefaultPosition, wxDefaultSize, wxSL_BOTH | wxSL_HORIZONTAL | wxSL_LABELS);
	HB_Saturation->Add(Sld_Saturation, 1, wxALL, 5);


	VSB_ColorGrading->Add(HB_Saturation, 0, wxEXPAND, 5);

	SplitterSatGam = new wxStaticLine(VSB_ColorGrading->GetStaticBox(), wxID_SPLITTERSATGAM, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_ColorGrading->Add(SplitterSatGam, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_Gamma;
	HB_Gamma = new wxBoxSizer(wxHORIZONTAL);

	Txt_Gamma = new wxStaticText(VSB_ColorGrading->GetStaticBox(), wxID_TXTGAMMA, _("Gamma:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_Gamma->Wrap(-1);
	HB_Gamma->Add(Txt_Gamma, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	Sld_Gamma = new wxSlider(VSB_ColorGrading->GetStaticBox(), wxID_SLDGAMMA, 100, 10, 300, wxDefaultPosition, wxDefaultSize, wxSL_BOTH | wxSL_HORIZONTAL | wxSL_LABELS);
	HB_Gamma->Add(Sld_Gamma, 1, wxALL, 5);


	VSB_ColorGrading->Add(HB_Gamma, 0, wxEXPAND, 5);

	SplitterGamTem = new wxStaticLine(VSB_ColorGrading->GetStaticBox(), wxID_SPLITTERGAMTEM, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_ColorGrading->Add(SplitterGamTem, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_Temp;
	HB_Temp = new wxBoxSizer(wxHORIZONTAL);

	Txt_Temp = new wxStaticText(VSB_ColorGrading->GetStaticBox(), wxID_TXTTEMP, _("Teplota:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_Temp->Wrap(-1);
	HB_Temp->Add(Txt_Temp, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	Sld_Temp = new wxSlider(VSB_ColorGrading->GetStaticBox(), wxID_SLDTEMP, 0, -100, 100, wxDefaultPosition, wxDefaultSize, wxSL_BOTH | wxSL_HORIZONTAL | wxSL_LABELS);
	HB_Temp->Add(Sld_Temp, 1, wxALL, 5);


	VSB_ColorGrading->Add(HB_Temp, 0, wxEXPAND, 5);

	SplitterTemTin = new wxStaticLine(VSB_ColorGrading->GetStaticBox(), wxID_SPLITTERTEMTIN, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_ColorGrading->Add(SplitterTemTin, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_Tint;
	HB_Tint = new wxBoxSizer(wxHORIZONTAL);

	Txt_Tint = new wxStaticText(VSB_ColorGrading->GetStaticBox(), wxID_TXTTINT, _("Odstín:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_Tint->Wrap(-1);
	HB_Tint->Add(Txt_Tint, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	Sld_Tint = new wxSlider(VSB_ColorGrading->GetStaticBox(), wxID_SLDTINT, 0, -100, 100, wxDefaultPosition, wxDefaultSize, wxSL_BOTH | wxSL_HORIZONTAL | wxSL_LABELS);
	HB_Tint->Add(Sld_Tint, 1, wxALL, 5);


	VSB_ColorGrading->Add(HB_Tint, 0, wxEXPAND, 5);

	SplitterTinControls = new wxStaticLine(VSB_ColorGrading->GetStaticBox(), wxID_SPLITTERTINCONTROLS, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_ColorGrading->Add(SplitterTinControls, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_ResetColor;
	HB_ResetColor = new wxBoxSizer(wxHORIZONTAL);


	HB_ResetColor->Add(0, 0, 1, wxEXPAND, 5);

	Btn_ResetColors = new wxButton(VSB_ColorGrading->GetStaticBox(), wxID_BTNRESETCOLORS, _("Resetovat barvy"), wxDefaultPosition, wxDefaultSize, 0);
	HB_ResetColor->Add(Btn_ResetColors, 0, wxALL, 5);


	HB_ResetColor->Add(0, 0, 1, wxEXPAND, 5);


	VSB_ColorGrading->Add(HB_ResetColor, 0, wxEXPAND, 5);


	VB_MainPanelSizer->Add(VSB_ColorGrading, 0, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_Effects;
	VSB_Effects = new wxStaticBoxSizer(new wxStaticBox(WP_MainPanel, wxID_VSBEFFECTS, _("Efekty")), wxVERTICAL);

	wxBoxSizer* HB_FadeIn;
	HB_FadeIn = new wxBoxSizer(wxHORIZONTAL);

	Txt_FadeIn = new wxStaticText(VSB_Effects->GetStaticBox(), wxID_TXTFADEIN, _("FadeIn:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_FadeIn->Wrap(-1);
	HB_FadeIn->Add(Txt_FadeIn, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrlD_FadeIn = new wxSpinCtrlDouble(VSB_Effects->GetStaticBox(), wxID_SPNCTRLDFADEIN, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 10, 0, 0.1);
	SpnCtrlD_FadeIn->SetDigits(1);
	HB_FadeIn->Add(SpnCtrlD_FadeIn, 1, wxALL, 5);


	VSB_Effects->Add(HB_FadeIn, 0, wxEXPAND, 5);

	SplitterFadeInOut = new wxStaticLine(VSB_Effects->GetStaticBox(), wxID_SPLITTERFADEINOUT, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Effects->Add(SplitterFadeInOut, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_FadeOut;
	HB_FadeOut = new wxBoxSizer(wxHORIZONTAL);

	Txt_FadeOut = new wxStaticText(VSB_Effects->GetStaticBox(), wxID_TXTFADEOUT, _("FadeOut:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_FadeOut->Wrap(-1);
	HB_FadeOut->Add(Txt_FadeOut, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrlD_FadeOut = new wxSpinCtrlDouble(VSB_Effects->GetStaticBox(), wxID_SPNCTRLDFADEOUT, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 10, 0, 0.1);
	SpnCtrlD_FadeOut->SetDigits(1);
	HB_FadeOut->Add(SpnCtrlD_FadeOut, 1, wxALL, 5);


	VSB_Effects->Add(HB_FadeOut, 0, wxEXPAND, 5);

	SplitterFadeOutTransform = new wxStaticLine(VSB_Effects->GetStaticBox(), wxID_SPLITTERFADEOUTTRANSFORM, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Effects->Add(SplitterFadeOutTransform, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_Transitions;
	HB_Transitions = new wxBoxSizer(wxHORIZONTAL);

	Txt_Transitions = new wxStaticText(VSB_Effects->GetStaticBox(), wxID_TXTTRANSITIONS, _("Přechody:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_Transitions->Wrap(-1);
	HB_Transitions->Add(Txt_Transitions, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxString ChC_TransitionsChoices[] = { _("Žádný"), _("Cross Dissolve"), _("Dip to Black"), _("Dip to White") };
	int ChC_TransitionsNChoices = sizeof(ChC_TransitionsChoices) / sizeof(wxString);
	ChC_Transitions = new wxChoice(VSB_Effects->GetStaticBox(), wxID_CHCTRANSITIONS, wxDefaultPosition, wxDefaultSize, ChC_TransitionsNChoices, ChC_TransitionsChoices, 0);
	ChC_Transitions->SetSelection(0);
	HB_Transitions->Add(ChC_Transitions, 1, wxALL, 5);


	VSB_Effects->Add(HB_Transitions, 0, wxEXPAND, 5);

	SplitterTransformAddEffect = new wxStaticLine(VSB_Effects->GetStaticBox(), wxID_SPLITTERTRANSFORMADDEFFECT, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Effects->Add(SplitterTransformAddEffect, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_AddEffect;
	HB_AddEffect = new wxBoxSizer(wxHORIZONTAL);


	HB_AddEffect->Add(0, 0, 1, wxEXPAND, 5);

	Btn_AddEffect = new wxButton(VSB_Effects->GetStaticBox(), wxID_BTNADDEFFECT, _("Nový efekt"), wxDefaultPosition, wxDefaultSize, 0);
	HB_AddEffect->Add(Btn_AddEffect, 0, wxALL, 5);


	HB_AddEffect->Add(0, 0, 1, wxEXPAND, 5);


	VSB_Effects->Add(HB_AddEffect, 0, wxEXPAND, 5);


	VB_MainPanelSizer->Add(VSB_Effects, 0, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_Audio;
	VSB_Audio = new wxStaticBoxSizer(new wxStaticBox(WP_MainPanel, wxID_VSBAUDIO, _("Zvuk")), wxVERTICAL);

	wxBoxSizer* HB_Volume;
	HB_Volume = new wxBoxSizer(wxHORIZONTAL);

	Txt_Volume = new wxStaticText(VSB_Audio->GetStaticBox(), wxID_TXTVOLUME, _("Hlasitost:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_Volume->Wrap(-1);
	HB_Volume->Add(Txt_Volume, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	Sld_Volume = new wxSlider(VSB_Audio->GetStaticBox(), wxID_SLDVOLUME, 100, 0, 200, wxDefaultPosition, wxDefaultSize, wxSL_BOTH | wxSL_HORIZONTAL | wxSL_LABELS);
	HB_Volume->Add(Sld_Volume, 1, wxALL, 5);


	VSB_Audio->Add(HB_Volume, 0, wxEXPAND, 5);

	SplitterVolumeBalance = new wxStaticLine(VSB_Audio->GetStaticBox(), wxID_SPLITTERVOLUMEBALANCE, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Audio->Add(SplitterVolumeBalance, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_Balance;
	HB_Balance = new wxBoxSizer(wxHORIZONTAL);

	Txt_Balance = new wxStaticText(VSB_Audio->GetStaticBox(), wxID_TXTBALANCE, _("Vyvážení:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_Balance->Wrap(-1);
	HB_Balance->Add(Txt_Balance, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	Sld_Balance = new wxSlider(VSB_Audio->GetStaticBox(), wxID_SLDBALANCE, 0, -100, 100, wxDefaultPosition, wxDefaultSize, wxSL_BOTH | wxSL_HORIZONTAL | wxSL_LABELS);
	HB_Balance->Add(Sld_Balance, 1, wxALL, 5);


	VSB_Audio->Add(HB_Balance, 0, wxEXPAND, 5);

	SplitterBalanceMute = new wxStaticLine(VSB_Audio->GetStaticBox(), wxID_SPLITTERBALANCEMUTE, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Audio->Add(SplitterBalanceMute, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_MuteTrack;
	HB_MuteTrack = new wxBoxSizer(wxHORIZONTAL);

	ChcB_MuteTrack = new wxCheckBox(VSB_Audio->GetStaticBox(), wxID_CHCBMUTETRACK, _("Ztlumit stopu: "), wxDefaultPosition, wxDefaultSize, wxALIGN_RIGHT);
	HB_MuteTrack->Add(ChcB_MuteTrack, 0, wxALL, 5);


	VSB_Audio->Add(HB_MuteTrack, 0, wxEXPAND, 5);

	SplitterMuteReplaceSound = new wxStaticLine(VSB_Audio->GetStaticBox(), wxID_SPLITTERMUTEREPLACESOUND, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Audio->Add(SplitterMuteReplaceSound, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_AudioControls;
	HB_AudioControls = new wxBoxSizer(wxHORIZONTAL);


	HB_AudioControls->Add(0, 0, 1, wxEXPAND, 5);

	Btn_ReplaceSound = new wxButton(VSB_Audio->GetStaticBox(), wxID_BTNREPLACESOUND, _("Nahradit zvuk"), wxDefaultPosition, wxDefaultSize, 0);
	HB_AudioControls->Add(Btn_ReplaceSound, 0, wxALL, 5);

	SplitterReplaceSplitAudio = new wxStaticLine(VSB_Audio->GetStaticBox(), wxID_SPLITTERREPLACESPLITAUDIO, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_AudioControls->Add(SplitterReplaceSplitAudio, 0, wxEXPAND | wxALL, 5);

	Btn_SplitSoundFromVid = new wxButton(VSB_Audio->GetStaticBox(), wxID_BTNSPLITSOUNDFROMVID, _("Oddělit zvuk od videa"), wxDefaultPosition, wxDefaultSize, 0);
	HB_AudioControls->Add(Btn_SplitSoundFromVid, 0, wxALL, 5);


	HB_AudioControls->Add(0, 0, 1, wxEXPAND, 5);


	VSB_Audio->Add(HB_AudioControls, 0, wxEXPAND, 5);


	VB_MainPanelSizer->Add(VSB_Audio, 0, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_Export;
	VSB_Export = new wxStaticBoxSizer(new wxStaticBox(WP_MainPanel, wxID_VSBEXPORT, _("Export")), wxVERTICAL);

	wxBoxSizer* HB_Resolution;
	HB_Resolution = new wxBoxSizer(wxHORIZONTAL);

	Txt_Resolution = new wxStaticText(VSB_Export->GetStaticBox(), wxID_TXTRESOLUTION, _("Rozlišení:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_Resolution->Wrap(-1);
	HB_Resolution->Add(Txt_Resolution, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxString ChC_ResolutionChoices[] = { _("Původní"), _("800x600 (CPal2D)"), _("640x480 (Legacy)"), _("1280x720 (HD)"), _("1920x1080 (FullHD)"), _("3840x2160 (UHD/4K)") };
	int ChC_ResolutionNChoices = sizeof(ChC_ResolutionChoices) / sizeof(wxString);
	ChC_Resolution = new wxChoice(VSB_Export->GetStaticBox(), wxID_CHCRESOLUTION, wxDefaultPosition, wxDefaultSize, ChC_ResolutionNChoices, ChC_ResolutionChoices, 0);
	ChC_Resolution->SetSelection(0);
	HB_Resolution->Add(ChC_Resolution, 1, wxALL, 5);


	VSB_Export->Add(HB_Resolution, 0, wxEXPAND, 5);

	SplitterResolutionFPS = new wxStaticLine(VSB_Export->GetStaticBox(), wxID_SPLITTERRESOLUTIONFPS, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Export->Add(SplitterResolutionFPS, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_FrameRate;
	HB_FrameRate = new wxBoxSizer(wxHORIZONTAL);

	Txt_Fps = new wxStaticText(VSB_Export->GetStaticBox(), wxID_TXTFPS, _("Snímková frekvence:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_Fps->Wrap(-1);
	HB_FrameRate->Add(Txt_Fps, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxString ChC_FpsChoices[] = { _("15 fps"), _("24 fps"), _("30 fps"), _("60 fps") };
	int ChC_FpsNChoices = sizeof(ChC_FpsChoices) / sizeof(wxString);
	ChC_Fps = new wxChoice(VSB_Export->GetStaticBox(), wxID_CHCFPS, wxDefaultPosition, wxDefaultSize, ChC_FpsNChoices, ChC_FpsChoices, 0);
	ChC_Fps->SetSelection(2);
	HB_FrameRate->Add(ChC_Fps, 1, wxALL, 5);


	VSB_Export->Add(HB_FrameRate, 0, wxEXPAND, 5);

	SplitterFPSCodec = new wxStaticLine(VSB_Export->GetStaticBox(), wxID_SPLITTERFPSCODEC, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Export->Add(SplitterFPSCodec, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_Codec;
	HB_Codec = new wxBoxSizer(wxHORIZONTAL);

	Txt_Codec = new wxStaticText(VSB_Export->GetStaticBox(), wxID_TXTCODEC, _("Kodek:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_Codec->Wrap(-1);
	HB_Codec->Add(Txt_Codec, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxString ChC_CodecChoices[] = { _("AVI (MJPEG - Legacy)"), _("AVI (MPEG4)"), _("MP4 (H.264)") };
	int ChC_CodecNChoices = sizeof(ChC_CodecChoices) / sizeof(wxString);
	ChC_Codec = new wxChoice(VSB_Export->GetStaticBox(), wxID_CHCCODEC, wxDefaultPosition, wxDefaultSize, ChC_CodecNChoices, ChC_CodecChoices, 0);
	ChC_Codec->SetSelection(0);
	HB_Codec->Add(ChC_Codec, 1, wxALL, 5);


	VSB_Export->Add(HB_Codec, 0, wxEXPAND, 5);

	SplitterCodecQuality = new wxStaticLine(VSB_Export->GetStaticBox(), wxID_SPLITTERCODECQUALITY, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Export->Add(SplitterCodecQuality, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_Quality;
	HB_Quality = new wxBoxSizer(wxHORIZONTAL);

	Txt_Quality = new wxStaticText(VSB_Export->GetStaticBox(), wxID_TXTQUALITY, _("Kvalita:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_Quality->Wrap(-1);
	HB_Quality->Add(Txt_Quality, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	Sld_Quality = new wxSlider(VSB_Export->GetStaticBox(), wxID_SLDQUALITY, 85, 0, 100, wxDefaultPosition, wxDefaultSize, wxSL_BOTH | wxSL_HORIZONTAL | wxSL_LABELS);
	HB_Quality->Add(Sld_Quality, 1, wxALL, 5);


	VSB_Export->Add(HB_Quality, 0, wxEXPAND, 5);

	SplitterQualityExport = new wxStaticLine(VSB_Export->GetStaticBox(), wxID_SPLITTERQUALITYEXPORT, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Export->Add(SplitterQualityExport, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_ExportControls;
	HB_ExportControls = new wxBoxSizer(wxHORIZONTAL);


	HB_ExportControls->Add(0, 0, 1, wxEXPAND, 5);

	Btn_Export = new wxButton(VSB_Export->GetStaticBox(), wxID_BTNEXPORT, _("Exportovat"), wxDefaultPosition, wxDefaultSize, 0);
	HB_ExportControls->Add(Btn_Export, 0, wxALL, 5);


	HB_ExportControls->Add(0, 0, 1, wxEXPAND, 5);


	VSB_Export->Add(HB_ExportControls, 0, wxEXPAND, 5);


	VB_MainPanelSizer->Add(VSB_Export, 0, wxEXPAND, 5);


	WP_MainPanel->SetSizer(VB_MainPanelSizer);
	WP_MainPanel->Layout();
	VB_MainPanelSizer->Fit(WP_MainPanel);
	VB_MainSizer->Add(WP_MainPanel, 1, wxEXPAND | wxALL, 5);


	this->SetSizer(VB_MainSizer);
	this->Layout();
	VB_MainSizer->Fit(this);
}

P_VideoToolsPanel::~P_VideoToolsPanel()
{}
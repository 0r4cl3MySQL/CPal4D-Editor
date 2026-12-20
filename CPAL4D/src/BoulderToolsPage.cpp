#include "BoulderToolsPage.h"

///////////////////////////////////////////////////////////////////////////

P_MiniGameBoulderPanel::P_MiniGameBoulderPanel(wxWindow* parent, wxWindowID id, const wxPoint& pos, const wxSize& size, long style, const wxString& name) : wxPanel(parent, id, pos, size, style, name)
{
	wxBoxSizer* VB_MainPanelSizer;
	VB_MainPanelSizer = new wxBoxSizer(wxVERTICAL);

	wxStaticBoxSizer* VSB_LevelManagementSizer;
	VSB_LevelManagementSizer = new wxStaticBoxSizer(new wxStaticBox(this, wxID_VSBLEVELMANAGEMENTSIZER, _("Správa úrovně")), wxVERTICAL);

	Txt_ActiveFileTitle = new wxStaticText(VSB_LevelManagementSizer->GetStaticBox(), wxID_TXTACTIVEFILETITLE, _("Aktivní soubor:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ActiveFileTitle->Wrap(-1);
	VSB_LevelManagementSizer->Add(Txt_ActiveFileTitle, 0, wxALL, 5);

	SplitterActiveFileLevel = new wxStaticLine(VSB_LevelManagementSizer->GetStaticBox(), wxID_SPLITTERACTIVEFILELEVEL, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_LevelManagementSizer->Add(SplitterActiveFileLevel, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* VB_LevelToolsSizer;
	VB_LevelToolsSizer = new wxBoxSizer(wxVERTICAL);

	wxBoxSizer* HB_ActiveLevelSizer;
	HB_ActiveLevelSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_ActiveLevelTitle = new wxStaticText(VSB_LevelManagementSizer->GetStaticBox(), wxID_TXTACTIVELEVELTITLE, _("Aktivní level:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ActiveLevelTitle->Wrap(-1);
	HB_ActiveLevelSizer->Add(Txt_ActiveLevelTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxArrayString ChC_LevelSelectChoices;
	ChC_LevelSelect = new wxChoice(VSB_LevelManagementSizer->GetStaticBox(), wxID_CHCLEVELSELECT, wxDefaultPosition, wxDefaultSize, ChC_LevelSelectChoices, 0);
	ChC_LevelSelect->SetSelection(0);
	HB_ActiveLevelSizer->Add(ChC_LevelSelect, 1, wxALL, 5);


	VB_LevelToolsSizer->Add(HB_ActiveLevelSizer, 0, wxEXPAND, 5);

	SplitterLevelControls = new wxStaticLine(VSB_LevelManagementSizer->GetStaticBox(), wxID_SPLITTERLEVELCONTROLS, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_LevelToolsSizer->Add(SplitterLevelControls, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_LevelControlsSizer;
	HB_LevelControlsSizer = new wxBoxSizer(wxHORIZONTAL);


	HB_LevelControlsSizer->Add(0, 0, 1, wxEXPAND, 5);

	Btn_AddLevel = new wxButton(VSB_LevelManagementSizer->GetStaticBox(), wxID_BTNADDLEVEL, _("Přidat úroveň"), wxDefaultPosition, wxDefaultSize, 0);
	HB_LevelControlsSizer->Add(Btn_AddLevel, 0, wxALL, 5);

	SplitterAddDuplicateLayer = new wxStaticLine(VSB_LevelManagementSizer->GetStaticBox(), wxID_SPLITTERADDDUPLICATELAYER, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_LevelControlsSizer->Add(SplitterAddDuplicateLayer, 0, wxEXPAND | wxALL, 5);

	Btn_DuplicateLevel = new wxButton(VSB_LevelManagementSizer->GetStaticBox(), wxID_BTNDUPLICATELEVEL, _("Duplikovat"), wxDefaultPosition, wxDefaultSize, 0);
	HB_LevelControlsSizer->Add(Btn_DuplicateLevel, 0, wxALL, 5);

	SplitterDuplicateRemoveLevel = new wxStaticLine(VSB_LevelManagementSizer->GetStaticBox(), wxID_SPLITTERDUPLICATEREMOVELAYER, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_LevelControlsSizer->Add(SplitterDuplicateRemoveLevel, 0, wxEXPAND | wxALL, 5);

	Btn_RemoveLevel = new wxButton(VSB_LevelManagementSizer->GetStaticBox(), wxID_BTNREMOVELEVEL, _("Smazat úroveň"), wxDefaultPosition, wxDefaultSize, 0);
	HB_LevelControlsSizer->Add(Btn_RemoveLevel, 0, wxALL, 5);


	HB_LevelControlsSizer->Add(0, 0, 1, wxEXPAND, 5);


	VB_LevelToolsSizer->Add(HB_LevelControlsSizer, 0, wxEXPAND, 5);

	HB_LevelTargetMolecule = new wxStaticLine(VSB_LevelManagementSizer->GetStaticBox(), wxID_HBLEVELTARGETMOLECULE, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_LevelToolsSizer->Add(HB_LevelTargetMolecule, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_TargetMolecule;
	HB_TargetMolecule = new wxBoxSizer(wxHORIZONTAL);

	Txt_TimeLimitTitle = new wxStaticText(VSB_LevelManagementSizer->GetStaticBox(), wxID_TXTTIMELIMITITLE, _("Časový limit:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_TimeLimitTitle->Wrap(-1);
	HB_TargetMolecule->Add(Txt_TimeLimitTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_TimeLimit = new wxSpinCtrl(VSB_LevelManagementSizer->GetStaticBox(), wxID_SPNCTRLTIMELIMIT, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999999, 0);
	HB_TargetMolecule->Add(SpnCtrl_TimeLimit, 1, wxALL, 5);


	VB_LevelToolsSizer->Add(HB_TargetMolecule, 1, wxEXPAND, 5);

	SplitterControlsTime = new wxStaticLine(VSB_LevelManagementSizer->GetStaticBox(), wxID_SPLITTERCONTROLSTIME, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_LevelToolsSizer->Add(SplitterControlsTime, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* VB_TimeGridSizer;
	VB_TimeGridSizer = new wxBoxSizer(wxVERTICAL);

	wxBoxSizer* VB_DeleteLevelSizer;
	VB_DeleteLevelSizer = new wxBoxSizer(wxVERTICAL);

	Btn_DeleteLevel = new wxButton(VSB_LevelManagementSizer->GetStaticBox(), wxID_ANY, _("Smazat mapu"), wxDefaultPosition, wxDefaultSize, 0);
	VB_DeleteLevelSizer->Add(Btn_DeleteLevel, 0, wxALL | wxALIGN_CENTER_HORIZONTAL, 5);


	VB_TimeGridSizer->Add(VB_DeleteLevelSizer, 0, wxEXPAND, 5);


	VB_LevelToolsSizer->Add(VB_TimeGridSizer, 0, wxEXPAND, 5);


	VSB_LevelManagementSizer->Add(VB_LevelToolsSizer, 1, wxEXPAND, 5);


	VB_MainPanelSizer->Add(VSB_LevelManagementSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_DrawSizer;
	VSB_DrawSizer = new wxStaticBoxSizer(new wxStaticBox(this, wxID_VSBDRAWSIZER, _("Kreslení")), wxVERTICAL);

	wxBoxSizer* HB_IniSizer;
	HB_IniSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_IniTitle = new wxStaticText(VSB_DrawSizer->GetStaticBox(), wxID_TXTINITITLE, _("Znak v INI:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_IniTitle->Wrap(-1);
	HB_IniSizer->Add(Txt_IniTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	TxtCtrl_Ini = new wxTextCtrl(VSB_DrawSizer->GetStaticBox(), wxID_TXTCTRLINI, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_READONLY | wxTE_RICH | wxTE_RICH2);
	HB_IniSizer->Add(TxtCtrl_Ini, 1, wxALL, 5);


	VSB_DrawSizer->Add(HB_IniSizer, 1, wxEXPAND, 5);

	SplitterIniEdge = new wxStaticLine(VSB_DrawSizer->GetStaticBox(), wxID_SPLITTERINIEDGE, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_DrawSizer->Add(SplitterIniEdge, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_BrushSizer;
	HB_BrushSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_BrushSizeTitle = new wxStaticText(VSB_DrawSizer->GetStaticBox(), wxID_TXTBRUSHSIZETITLE, _("Velikost štětce:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_BrushSizeTitle->Wrap(-1);
	HB_BrushSizer->Add(Txt_BrushSizeTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_XSizeBrush = new wxSpinCtrl(VSB_DrawSizer->GetStaticBox(), wxID_SPNCTRLXSIZEBRUSH, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 7);
	HB_BrushSizer->Add(SpnCtrl_XSizeBrush, 1, wxALL, 5);

	SplitterXYBrushSize = new wxStaticLine(VSB_DrawSizer->GetStaticBox(), wxID_SPLITTERXYBRUSHSIZE, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL | wxLI_VERTICAL);
	HB_BrushSizer->Add(SplitterXYBrushSize, 0, wxEXPAND | wxALL, 5);

	SpnCtrl_YSizeBrush = new wxSpinCtrl(VSB_DrawSizer->GetStaticBox(), wxID_SPNCTRLYSIZEBRUSH, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_BrushSizer->Add(SpnCtrl_YSizeBrush, 1, wxALL, 5);


	VSB_DrawSizer->Add(HB_BrushSizer, 1, wxEXPAND, 5);

	wxBoxSizer* VB_LayerControlsSizer;
	VB_LayerControlsSizer = new wxBoxSizer(wxVERTICAL);

	wxBoxSizer* HB_MainOnTopLayerSizer;
	HB_MainOnTopLayerSizer = new wxBoxSizer(wxHORIZONTAL);


	HB_MainOnTopLayerSizer->Add(0, 0, 1, wxEXPAND, 5);

	Txt_MainLayerTitle = new wxStaticText(VSB_DrawSizer->GetStaticBox(), wxID_TXTMAINLAYERTITLE, _("Zobrazit pozadí:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_MainLayerTitle->Wrap(-1);
	HB_MainOnTopLayerSizer->Add(Txt_MainLayerTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	ChB_MainLayer = new wxCheckBox(VSB_DrawSizer->GetStaticBox(), wxID_CHBMAINLAYER, wxEmptyString, wxDefaultPosition, wxDefaultSize, 0);
	HB_MainOnTopLayerSizer->Add(ChB_MainLayer, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SplitterMainFood = new wxStaticLine(VSB_DrawSizer->GetStaticBox(), wxID_SPLITTERMAINFOOD, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_MainOnTopLayerSizer->Add(SplitterMainFood, 0, wxEXPAND | wxALL, 5);

	Txt_ShowFood = new wxStaticText(VSB_DrawSizer->GetStaticBox(), wxID_TXTSHOWFOOD, _("Zobrazit bublaninu:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ShowFood->Wrap(-1);
	HB_MainOnTopLayerSizer->Add(Txt_ShowFood, 0, wxALL, 5);

	ChB_ShowFood = new wxCheckBox(VSB_DrawSizer->GetStaticBox(), wxID_CHBSHOWFOOD, wxEmptyString, wxDefaultPosition, wxDefaultSize, 0);
	HB_MainOnTopLayerSizer->Add(ChB_ShowFood, 0, wxALL, 5);

	SplitterFoodGrid = new wxStaticLine(VSB_DrawSizer->GetStaticBox(), wxID_SPLITTERFOODGRID, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_MainOnTopLayerSizer->Add(SplitterFoodGrid, 0, wxEXPAND | wxALL, 5);

	Txt_OnTopLayerTitle = new wxStaticText(VSB_DrawSizer->GetStaticBox(), wxID_TXTONTOPLAYERTITLE, _("Zobrazit mřížku:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_OnTopLayerTitle->Wrap(-1);
	HB_MainOnTopLayerSizer->Add(Txt_OnTopLayerTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	ChB_OnTopLayer = new wxCheckBox(VSB_DrawSizer->GetStaticBox(), wxID_CHBONTOPLAYER, wxEmptyString, wxDefaultPosition, wxDefaultSize, 0);
	HB_MainOnTopLayerSizer->Add(ChB_OnTopLayer, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);


	HB_MainOnTopLayerSizer->Add(0, 0, 1, wxEXPAND, 5);


	VB_LayerControlsSizer->Add(HB_MainOnTopLayerSizer, 0, wxEXPAND, 5);


	VSB_DrawSizer->Add(VB_LayerControlsSizer, 0, wxEXPAND, 5);


	VB_MainPanelSizer->Add(VSB_DrawSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_ToolsPanelSizer;
	VSB_ToolsPanelSizer = new wxStaticBoxSizer(new wxStaticBox(this, wxID_VSBTOOLSPANELSIZER, _("Panel nástrojů")), wxVERTICAL);

	SB_ToolsPage = new wxSimplebook(VSB_ToolsPanelSizer->GetStaticBox(), wxID_SBTOOLSPAGE, wxDefaultPosition, wxDefaultSize, 0);
	WP_Page1Panel = new wxPanel(SB_ToolsPage, wxID_WPPAGE1PANEL, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxStaticBoxSizer* VSB_CellPropertiesSizer;
	VSB_CellPropertiesSizer = new wxStaticBoxSizer(new wxStaticBox(WP_Page1Panel, wxID_VSBCELLPROPERTIESSIZER, _("Vlastnosti dlaždic")), wxVERTICAL);

	Txt_PaintTitle = new wxStaticText(VSB_CellPropertiesSizer->GetStaticBox(), wxID_TXTPAINTTITLE, _("Vyberte nebo přetáhněte dlaždici z Content Browseru"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_PaintTitle->Wrap(-1);
	VSB_CellPropertiesSizer->Add(Txt_PaintTitle, 0, wxALL, 5);


	WP_Page1Panel->SetSizer(VSB_CellPropertiesSizer);
	WP_Page1Panel->Layout();
	VSB_CellPropertiesSizer->Fit(WP_Page1Panel);
	SB_ToolsPage->AddPage(WP_Page1Panel, _("a page"), false);
	WP_Page2Panel = new wxPanel(SB_ToolsPage, wxID_WPPAGE2PANEL, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxStaticBoxSizer* VSB_EntitiesSizer;
	VSB_EntitiesSizer = new wxStaticBoxSizer(new wxStaticBox(WP_Page2Panel, wxID_VSBENTITESSIZER, _("Inspektor a Vkládání entit")), wxVERTICAL);

	wxBoxSizer* HB_EntitTypeSizer;
	HB_EntitTypeSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_EntitTypeTitle = new wxStaticText(VSB_EntitiesSizer->GetStaticBox(), wxID_TXTENTITTYPETITLE, _("Typ entity:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_EntitTypeTitle->Wrap(-1);
	HB_EntitTypeSizer->Add(Txt_EntitTypeTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxString ChC_EntitTypeChoices[] = { _("Hráč (plr_pos)") };
	int ChC_EntitTypeNChoices = sizeof(ChC_EntitTypeChoices) / sizeof(wxString);
	ChC_EntitType = new wxChoice(VSB_EntitiesSizer->GetStaticBox(), wxID_CHCENTITTYPE, wxDefaultPosition, wxDefaultSize, ChC_EntitTypeNChoices, ChC_EntitTypeChoices, 0);
	ChC_EntitType->SetSelection(0);
	HB_EntitTypeSizer->Add(ChC_EntitType, 1, wxALL, 5);


	VSB_EntitiesSizer->Add(HB_EntitTypeSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_PositionSizer;
	VSB_PositionSizer = new wxStaticBoxSizer(new wxStaticBox(VSB_EntitiesSizer->GetStaticBox(), wxID_VSBPOSITIONSIZER, _("Pozice entit")), wxVERTICAL);

	wxBoxSizer* HB_XPosSizer;
	HB_XPosSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_XPosTitle = new wxStaticText(VSB_PositionSizer->GetStaticBox(), wxID_TXTXPOSTITLE, _("Pozice X:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_XPosTitle->Wrap(-1);
	HB_XPosSizer->Add(Txt_XPosTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_XPos = new wxSpinCtrl(VSB_PositionSizer->GetStaticBox(), wxID_SPNCTRLXPOS, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_XPosSizer->Add(SpnCtrl_XPos, 1, wxALL, 5);


	VSB_PositionSizer->Add(HB_XPosSizer, 0, wxEXPAND, 5);

	SplitterXYPos = new wxStaticLine(VSB_PositionSizer->GetStaticBox(), wxID_SPLITTEREYPOS, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_PositionSizer->Add(SplitterXYPos, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_YPosSizer;
	HB_YPosSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_YPosTitle = new wxStaticText(VSB_PositionSizer->GetStaticBox(), wxID_TXTYPOSTITLE, _("Pozice Y:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_YPosTitle->Wrap(-1);
	HB_YPosSizer->Add(Txt_YPosTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_YPos = new wxSpinCtrl(VSB_PositionSizer->GetStaticBox(), wxID_SPNCTRLYPOS, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 10, 0);
	HB_YPosSizer->Add(SpnCtrl_YPos, 1, wxALL, 5);


	VSB_PositionSizer->Add(HB_YPosSizer, 0, wxEXPAND, 5);

	wxBoxSizer* HB_EntitSpeedSizer;
	HB_EntitSpeedSizer = new wxBoxSizer(wxHORIZONTAL);


	VSB_PositionSizer->Add(HB_EntitSpeedSizer, 1, wxEXPAND, 5);


	VSB_EntitiesSizer->Add(VSB_PositionSizer, 0, wxEXPAND, 5);


	WP_Page2Panel->SetSizer(VSB_EntitiesSizer);
	WP_Page2Panel->Layout();
	VSB_EntitiesSizer->Fit(WP_Page2Panel);
	SB_ToolsPage->AddPage(WP_Page2Panel, _("a page"), false);

	VSB_ToolsPanelSizer->Add(SB_ToolsPage, 1, wxEXPAND | wxALL, 5);


	VB_MainPanelSizer->Add(VSB_ToolsPanelSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_FileAndProperties;
	VSB_FileAndProperties = new wxStaticBoxSizer(new wxStaticBox(this, wxID_VSBFILEANDPROPERTIES, _("Soubory a vlastnosti")), wxVERTICAL);

	PG_FilesAndProperties = new wxPropertyGrid(VSB_FileAndProperties->GetStaticBox(), wxID_PGFILESANDPROPERTIES, wxDefaultPosition, wxDefaultSize, wxPG_BOLD_MODIFIED | wxPG_DEFAULT_STYLE | wxPG_SPLITTER_AUTO_CENTER);
	PG_FilesAndProperties->SetMinSize(wxSize(-1, 175));

	VSB_FileAndProperties->Add(PG_FilesAndProperties, 1, wxALL | wxEXPAND, 5);


	VB_MainPanelSizer->Add(VSB_FileAndProperties, 1, wxEXPAND, 5);

	Btn_BackToRom = new wxButton(this, wxID_BTNBACKTOROM, _("Zpět do ROM editoru"), wxDefaultPosition, wxDefaultSize, 0);
	VB_MainPanelSizer->Add(Btn_BackToRom, 0, wxALL | wxALIGN_CENTER_HORIZONTAL, 5);


	this->SetSizer(VB_MainPanelSizer);
	this->Layout();
	VB_MainPanelSizer->Fit(this);
}

P_MiniGameBoulderPanel::~P_MiniGameBoulderPanel()
{}
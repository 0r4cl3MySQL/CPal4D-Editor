#include "UghToolsPage.h"

///////////////////////////////////////////////////////////////////////////

P_MiniGameUghPanel::P_MiniGameUghPanel(wxWindow* parent, wxWindowID id, const wxPoint& pos, const wxSize& size, long style, const wxString& name) : wxPanel(parent, id, pos, size, style, name)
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

	HB_LevelColor = new wxStaticLine(VSB_LevelManagementSizer->GetStaticBox(), wxID_HBLEVELCOLOR, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_LevelToolsSizer->Add(HB_LevelColor, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* VB_Color;
	VB_Color = new wxBoxSizer(wxVERTICAL);

	wxBoxSizer* HB_BackgroundColor;
	HB_BackgroundColor = new wxBoxSizer(wxHORIZONTAL);

	Txt_BackgroundColor = new wxStaticText(VSB_LevelManagementSizer->GetStaticBox(), wxID_TXTBACKGROUNDCOLOR, _("Barva pozadí:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_BackgroundColor->Wrap(-1);
	HB_BackgroundColor->Add(Txt_BackgroundColor, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxArrayString ChC_BackgroundColorChoices;
	ChC_BackgroundColor = new wxChoice(VSB_LevelManagementSizer->GetStaticBox(), wxID_CHCBACKGROUNDCOLOR, wxDefaultPosition, wxDefaultSize, ChC_BackgroundColorChoices, 0);
	ChC_BackgroundColor->SetSelection(0);
	HB_BackgroundColor->Add(ChC_BackgroundColor, 1, wxALL, 5);


	VB_Color->Add(HB_BackgroundColor, 1, wxEXPAND, 5);

	SplitterBackgroundRockColor = new wxStaticLine(VSB_LevelManagementSizer->GetStaticBox(), wxID_SPLITTERBACKGROUNDROCKCOLOR, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_Color->Add(SplitterBackgroundRockColor, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_RockColor;
	HB_RockColor = new wxBoxSizer(wxHORIZONTAL);

	Txt_RockColor = new wxStaticText(VSB_LevelManagementSizer->GetStaticBox(), wxID_TXTROCKCOLOR, _("Barva skal:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_RockColor->Wrap(-1);
	HB_RockColor->Add(Txt_RockColor, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxArrayString ChC_RockColorChoices;
	ChC_RockColor = new wxChoice(VSB_LevelManagementSizer->GetStaticBox(), wxID_CHCROCKCOLOR, wxDefaultPosition, wxDefaultSize, ChC_RockColorChoices, 0);
	ChC_RockColor->SetSelection(0);
	HB_RockColor->Add(ChC_RockColor, 1, wxALL, 5);


	VB_Color->Add(HB_RockColor, 1, wxEXPAND, 5);


	VB_LevelToolsSizer->Add(VB_Color, 1, wxEXPAND, 5);

	SplitterColorTime = new wxStaticLine(VSB_LevelManagementSizer->GetStaticBox(), wxID_SPLITTERCOLORTIME, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_LevelToolsSizer->Add(SplitterColorTime, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_TargetMolecule;
	HB_TargetMolecule = new wxBoxSizer(wxHORIZONTAL);

	Txt_TimeLimitTitle = new wxStaticText(VSB_LevelManagementSizer->GetStaticBox(), wxID_TXTTIMELIMITITLE, _("Časový limit:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_TimeLimitTitle->Wrap(-1);
	HB_TargetMolecule->Add(Txt_TimeLimitTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_TimeLimit = new wxSpinCtrl(VSB_LevelManagementSizer->GetStaticBox(), wxID_SPNCTRLTIMELIMIT, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999999, 0);
	HB_TargetMolecule->Add(SpnCtrl_TimeLimit, 1, wxALL, 5);


	VB_LevelToolsSizer->Add(HB_TargetMolecule, 0, wxEXPAND, 5);

	SplitterTimeTransportLimit = new wxStaticLine(VSB_LevelManagementSizer->GetStaticBox(), wxID_SPLITTERTIMETRANSPORTLIMIT, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_LevelToolsSizer->Add(SplitterTimeTransportLimit, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_Transports;
	HB_Transports = new wxBoxSizer(wxHORIZONTAL);

	Txt_TransportLimit = new wxStaticText(VSB_LevelManagementSizer->GetStaticBox(), wxID_TXTTRANSPORTLIMIT, _("Počet přesunů:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_TransportLimit->Wrap(-1);
	HB_Transports->Add(Txt_TransportLimit, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_TransportLimit = new wxSpinCtrl(VSB_LevelManagementSizer->GetStaticBox(), wxID_SPNCTRLTRANSPORTLIMIT, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 99, 0);
	HB_Transports->Add(SpnCtrl_TransportLimit, 1, wxALL, 5);


	VB_LevelToolsSizer->Add(HB_Transports, 0, wxEXPAND, 5);

	SplitterControlsTime = new wxStaticLine(VSB_LevelManagementSizer->GetStaticBox(), wxID_SPLITTERCONTROLSTIME, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_LevelToolsSizer->Add(SplitterControlsTime, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* VB_TimeGridSizer;
	VB_TimeGridSizer = new wxBoxSizer(wxVERTICAL);

	wxBoxSizer* HB_MedalsAfter;
	HB_MedalsAfter = new wxBoxSizer(wxHORIZONTAL);

	Txt_MedalsAfterTitle = new wxStaticText(VSB_LevelManagementSizer->GetStaticBox(), wxID_TXTMEDALSAFTERTITLE, _("Medaile po:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_MedalsAfterTitle->Wrap(-1);
	HB_MedalsAfter->Add(Txt_MedalsAfterTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	Txt_BronzeMedal = new wxStaticText(VSB_LevelManagementSizer->GetStaticBox(), wxID_TXTBRONZEMEDAL, _("Bronzová:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_BronzeMedal->Wrap(-1);
	HB_MedalsAfter->Add(Txt_BronzeMedal, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_BronzeMedal = new wxSpinCtrl(VSB_LevelManagementSizer->GetStaticBox(), wxID_SPNCTRLBRONZEMEDAL, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 99, 0);
	HB_MedalsAfter->Add(SpnCtrl_BronzeMedal, 1, wxALL, 5);

	Splitter_BronzeSilver = new wxStaticLine(VSB_LevelManagementSizer->GetStaticBox(), wxID_SPLITTERBRONZESILVER, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_MedalsAfter->Add(Splitter_BronzeSilver, 0, wxEXPAND | wxALL, 5);

	Txt_SilverMedal = new wxStaticText(VSB_LevelManagementSizer->GetStaticBox(), wxID_TXTSILVERMEDAL, _("Stříbrná:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_SilverMedal->Wrap(-1);
	HB_MedalsAfter->Add(Txt_SilverMedal, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_SilverMedal = new wxSpinCtrl(VSB_LevelManagementSizer->GetStaticBox(), wxID_SPNCTRLSILVERMEDAL, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 99, 0);
	HB_MedalsAfter->Add(SpnCtrl_SilverMedal, 1, wxALL, 5);

	Splitter_SilverGold = new wxStaticLine(VSB_LevelManagementSizer->GetStaticBox(), wxID_SPLITTERSILVERGOLD, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_MedalsAfter->Add(Splitter_SilverGold, 0, wxEXPAND | wxALL, 5);

	Txt_GoldMedal = new wxStaticText(VSB_LevelManagementSizer->GetStaticBox(), wxID_TXTGOLDMEDAL, _("Zlatá"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_GoldMedal->Wrap(-1);
	HB_MedalsAfter->Add(Txt_GoldMedal, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_GoldMedal = new wxSpinCtrl(VSB_LevelManagementSizer->GetStaticBox(), wxID_SPNCTRLGOLDMEDAL, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 99, 0);
	HB_MedalsAfter->Add(SpnCtrl_GoldMedal, 1, wxALL, 5);


	VB_TimeGridSizer->Add(HB_MedalsAfter, 1, wxEXPAND, 5);

	Splitter_MedalsAfterDelete = new wxStaticLine(VSB_LevelManagementSizer->GetStaticBox(), wxID_SPLITTERMEDALSAFTERDELETE, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_TimeGridSizer->Add(Splitter_MedalsAfterDelete, 0, wxEXPAND | wxALL, 5);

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

	wxBoxSizer* HB_LayerTypeSizer;
	HB_LayerTypeSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_LayerType = new wxStaticText(VSB_DrawSizer->GetStaticBox(), wxID_TXTLAYERTYPE, _("Typ vrstvy:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_LayerType->Wrap(-1);
	HB_LayerTypeSizer->Add(Txt_LayerType, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxString ChC_LayerTypeChoices[] = { _("Vrstva 1: Podlaha(lineXX > mainGfx)"), _("Vrstva 2: Entity (Hráč, perXX)"), _("Vrstva 3: Bubliny (bsXX)") };
	int ChC_LayerTypeNChoices = sizeof(ChC_LayerTypeChoices) / sizeof(wxString);
	ChC_LayerType = new wxChoice(VSB_DrawSizer->GetStaticBox(), wxID_CHCLAYERTYPE, wxDefaultPosition, wxDefaultSize, ChC_LayerTypeNChoices, ChC_LayerTypeChoices, 0);
	ChC_LayerType->SetSelection(0);
	HB_LayerTypeSizer->Add(ChC_LayerType, 1, wxALL, 5);


	VSB_DrawSizer->Add(HB_LayerTypeSizer, 1, wxEXPAND, 5);

	SplitterLayerTypeIniSizer = new wxStaticLine(VSB_DrawSizer->GetStaticBox(), wxID_SPLITTERLAYERTYPEINISIZER, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_DrawSizer->Add(SplitterLayerTypeIniSizer, 0, wxEXPAND | wxALL, 5);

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

	SpnCtrl_XSizeBrush = new wxSpinCtrl(VSB_DrawSizer->GetStaticBox(), wxID_SPNCTRLXSIZEBRUSH, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_BrushSizer->Add(SpnCtrl_XSizeBrush, 1, wxALL, 5);

	SplitterXYBrushSize = new wxStaticLine(VSB_DrawSizer->GetStaticBox(), wxID_SPLITTERXYBRUSHSIZE, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL | wxLI_VERTICAL);
	HB_BrushSizer->Add(SplitterXYBrushSize, 0, wxEXPAND | wxALL, 5);

	SpnCtrl_YSizeBrush = new wxSpinCtrl(VSB_DrawSizer->GetStaticBox(), wxID_SPNCTRLYSIZEBRUSH, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_BrushSizer->Add(SpnCtrl_YSizeBrush, 1, wxALL, 5);


	VSB_DrawSizer->Add(HB_BrushSizer, 1, wxEXPAND, 5);

	SplitterBrushControls = new wxStaticLine(VSB_DrawSizer->GetStaticBox(), wxID_SPLITTERBRUSHCONTROLS, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_DrawSizer->Add(SplitterBrushControls, 0, wxEXPAND | wxALL, 5);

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

	SplitterMainRockLayer = new wxStaticLine(VSB_DrawSizer->GetStaticBox(), wxID_SPLITTERMAINROCKLAYER, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_MainOnTopLayerSizer->Add(SplitterMainRockLayer, 0, wxEXPAND | wxALL, 5);

	Txt_RockLayer = new wxStaticText(VSB_DrawSizer->GetStaticBox(), wxID_ANY, _("Zobrazit skály:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_RockLayer->Wrap(-1);
	HB_MainOnTopLayerSizer->Add(Txt_RockLayer, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	ChB_RockLayer = new wxCheckBox(VSB_DrawSizer->GetStaticBox(), wxID_CHBROCKLAYER, wxEmptyString, wxDefaultPosition, wxDefaultSize, 0);
	HB_MainOnTopLayerSizer->Add(ChB_RockLayer, 0, wxALL, 5);

	SplitterRockLayerGrid = new wxStaticLine(VSB_DrawSizer->GetStaticBox(), wxID_SPLITTERROCKLAYERGRID, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_MainOnTopLayerSizer->Add(SplitterRockLayerGrid, 0, wxEXPAND | wxALL, 5);

	Txt_Grid = new wxStaticText(VSB_DrawSizer->GetStaticBox(), wxID_TXTGRID, _("Zobrazit mřížku:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_Grid->Wrap(-1);
	HB_MainOnTopLayerSizer->Add(Txt_Grid, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	ChB_Grid = new wxCheckBox(VSB_DrawSizer->GetStaticBox(), wxID_CHBGRID, wxEmptyString, wxDefaultPosition, wxDefaultSize, 0);
	HB_MainOnTopLayerSizer->Add(ChB_Grid, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);


	HB_MainOnTopLayerSizer->Add(0, 0, 1, wxEXPAND, 5);


	VB_LayerControlsSizer->Add(HB_MainOnTopLayerSizer, 0, wxEXPAND, 5);


	VSB_DrawSizer->Add(VB_LayerControlsSizer, 0, wxEXPAND, 5);


	VB_MainPanelSizer->Add(VSB_DrawSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_ToolsPanelSizer;
	VSB_ToolsPanelSizer = new wxStaticBoxSizer(new wxStaticBox(this, wxID_VSBTOOLSPANELSIZER, _("Panel nástrojů")), wxVERTICAL);

	SB_ToolsBook = new wxSimplebook(VSB_ToolsPanelSizer->GetStaticBox(), wxID_SBTOOLSBOOK, wxDefaultPosition, wxDefaultSize, 0);
	WP_Page1Panel = new wxPanel(SB_ToolsBook, wxID_WPPAGE1PANEL, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxStaticBoxSizer* VSB_CellPropertiesSizer;
	VSB_CellPropertiesSizer = new wxStaticBoxSizer(new wxStaticBox(WP_Page1Panel, wxID_VSBCELLPROPERTIESSIZER, _("Vlastnosti dlaždic")), wxVERTICAL);

	Txt_PaintTitle = new wxStaticText(VSB_CellPropertiesSizer->GetStaticBox(), wxID_TXTPAINTTITLE, _("Vyberte nebo přetáhněte dlaždici z Content Browseru"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_PaintTitle->Wrap(-1);
	VSB_CellPropertiesSizer->Add(Txt_PaintTitle, 0, wxALL, 5);


	WP_Page1Panel->SetSizer(VSB_CellPropertiesSizer);
	WP_Page1Panel->Layout();
	VSB_CellPropertiesSizer->Fit(WP_Page1Panel);
	SB_ToolsBook->AddPage(WP_Page1Panel, _("a page"), false);
	WP_Page2Panel = new wxPanel(SB_ToolsBook, wxID_WPPAGE2PANEL, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxStaticBoxSizer* VSB_EntitiesSizer;
	VSB_EntitiesSizer = new wxStaticBoxSizer(new wxStaticBox(WP_Page2Panel, wxID_VSBENTITESSIZER, _("Inspektor a Vkládání entit")), wxVERTICAL);

	wxBoxSizer* HB_EntitTypeSizer;
	HB_EntitTypeSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_EntitTypeTitle = new wxStaticText(VSB_EntitiesSizer->GetStaticBox(), wxID_TXTENTITTYPETITLE, _("Typ entity:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_EntitTypeTitle->Wrap(-1);
	HB_EntitTypeSizer->Add(Txt_EntitTypeTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxString ChC_EntitTypeChoices[] = { _("Hráč (plr_pos)"), _("Osoby (perX)") };
	int ChC_EntitTypeNChoices = sizeof(ChC_EntitTypeChoices) / sizeof(wxString);
	ChC_EntitType = new wxChoice(VSB_EntitiesSizer->GetStaticBox(), wxID_CHCENTITTYPE, wxDefaultPosition, wxDefaultSize, ChC_EntitTypeNChoices, ChC_EntitTypeChoices, 0);
	ChC_EntitType->SetSelection(0);
	HB_EntitTypeSizer->Add(ChC_EntitType, 1, wxALL, 5);


	VSB_EntitiesSizer->Add(HB_EntitTypeSizer, 0, wxEXPAND, 5);

	SplitterEntitTypeEntit = new wxStaticLine(VSB_EntitiesSizer->GetStaticBox(), wxID_SPLITTERENTITTYPEENTIT, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_EntitiesSizer->Add(SplitterEntitTypeEntit, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_EntitSizer;
	HB_EntitSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_EntitTitle = new wxStaticText(VSB_EntitiesSizer->GetStaticBox(), wxID_TXTENTITTITLE, _("Entita:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_EntitTitle->Wrap(-1);
	HB_EntitSizer->Add(Txt_EntitTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxArrayString ChC_EntitChoices;
	ChC_Entit = new wxChoice(VSB_EntitiesSizer->GetStaticBox(), wxID_CHCENTIT, wxDefaultPosition, wxDefaultSize, ChC_EntitChoices, 0);
	ChC_Entit->SetSelection(0);
	HB_EntitSizer->Add(ChC_Entit, 1, wxALL, 5);


	VSB_EntitiesSizer->Add(HB_EntitSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_PositionSizer;
	VSB_PositionSizer = new wxStaticBoxSizer(new wxStaticBox(VSB_EntitiesSizer->GetStaticBox(), wxID_VSBPOSITIONSIZER, _("Pozice entit")), wxVERTICAL);

	SB_PlayerPersons = new wxSimplebook(VSB_PositionSizer->GetStaticBox(), wxID_SBPLAYERPERSONS, wxDefaultPosition, wxDefaultSize, 0);
	WP_PlayerPanel = new wxPanel(SB_PlayerPersons, wxID_WPLAYERPANEL, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_PlayerSizer;
	VB_PlayerSizer = new wxBoxSizer(wxVERTICAL);

	wxBoxSizer* HB_XPosSizer;
	HB_XPosSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_XPosTitle = new wxStaticText(WP_PlayerPanel, wxID_TXTXPOSTITLE, _("Pozice X:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_XPosTitle->Wrap(-1);
	HB_XPosSizer->Add(Txt_XPosTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_XPos = new wxSpinCtrl(WP_PlayerPanel, wxID_SPNCTRLXPOS, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_XPosSizer->Add(SpnCtrl_XPos, 1, wxALL, 5);


	VB_PlayerSizer->Add(HB_XPosSizer, 0, wxEXPAND, 5);

	SplitterXYPos = new wxStaticLine(WP_PlayerPanel, wxID_SPLITTEREYPOS, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_PlayerSizer->Add(SplitterXYPos, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_YPosSizer;
	HB_YPosSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_YPosTitle = new wxStaticText(WP_PlayerPanel, wxID_TXTYPOSTITLE, _("Pozice Y:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_YPosTitle->Wrap(-1);
	HB_YPosSizer->Add(Txt_YPosTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_YPos = new wxSpinCtrl(WP_PlayerPanel, wxID_SPNCTRLYPOS, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 10, 0);
	HB_YPosSizer->Add(SpnCtrl_YPos, 1, wxALL, 5);


	VB_PlayerSizer->Add(HB_YPosSizer, 0, wxEXPAND, 5);

	SplitterYPosPlayerOrient = new wxStaticLine(WP_PlayerPanel, wxID_SPLITTERYPOSPLAYERORIENT, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_PlayerSizer->Add(SplitterYPosPlayerOrient, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_EntitSpeedSizer;
	HB_EntitSpeedSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_EntitSpeed = new wxStaticText(WP_PlayerPanel, wxID_TXTENTITSPEED, _("Rychlost:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_EntitSpeed->Wrap(-1);
	HB_EntitSpeedSizer->Add(Txt_EntitSpeed, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_EntitSpeed = new wxSpinCtrl(WP_PlayerPanel, wxID_SPNCTRLENTITSPEED, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_EntitSpeedSizer->Add(SpnCtrl_EntitSpeed, 1, wxALL, 5);


	VB_PlayerSizer->Add(HB_EntitSpeedSizer, 1, wxEXPAND, 5);


	WP_PlayerPanel->SetSizer(VB_PlayerSizer);
	WP_PlayerPanel->Layout();
	VB_PlayerSizer->Fit(WP_PlayerPanel);
	SB_PlayerPersons->AddPage(WP_PlayerPanel, _("a page"), false);
	WP_PersonsPanel = new wxPanel(SB_PlayerPersons, wxID_WPPERSONSPANEL, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_PersonsSizer;
	VB_PersonsSizer = new wxBoxSizer(wxVERTICAL);

	wxBoxSizer* HB_PersonType;
	HB_PersonType = new wxBoxSizer(wxHORIZONTAL);

	Txt_PersonType = new wxStaticText(WP_PersonsPanel, wxID_TXTPERSONTYPE, _("Typ osoby:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_PersonType->Wrap(-1);
	HB_PersonType->Add(Txt_PersonType, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxString ChC_PersonTypeChoices[] = { _("0 - Bobík"), _("1 - Fifinka"), _("2 - Pinďa") };
	int ChC_PersonTypeNChoices = sizeof(ChC_PersonTypeChoices) / sizeof(wxString);
	ChC_PersonType = new wxChoice(WP_PersonsPanel, wxID_ANY, wxDefaultPosition, wxDefaultSize, ChC_PersonTypeNChoices, ChC_PersonTypeChoices, 0);
	ChC_PersonType->SetSelection(0);
	HB_PersonType->Add(ChC_PersonType, 1, wxALL, 5);


	VB_PersonsSizer->Add(HB_PersonType, 0, wxEXPAND, 5);

	SplitterPersonTypeCaves = new wxStaticLine(WP_PersonsPanel, wxID_SPLITTERPERSONTYPECAVES, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_PersonsSizer->Add(SplitterPersonTypeCaves, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_PersonCaves;
	HB_PersonCaves = new wxBoxSizer(wxHORIZONTAL);

	Txt_PersonCaves = new wxStaticText(WP_PersonsPanel, wxID_ANY, _("Počáteční a cílová jeskyně:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_PersonCaves->Wrap(-1);
	HB_PersonCaves->Add(Txt_PersonCaves, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	TxtCtrl_PersonCaves = new wxTextCtrl(WP_PersonsPanel, wxID_TXTCTRLPRESONCAVES, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER | wxTE_RICH | wxTE_RICH2);
	HB_PersonCaves->Add(TxtCtrl_PersonCaves, 1, wxALL, 5);


	VB_PersonsSizer->Add(HB_PersonCaves, 0, wxEXPAND, 5);

	SplitterPersonCavesWait = new wxStaticLine(WP_PersonsPanel, wxID_SPLITTERPERSONCAVESWAIT, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_PersonsSizer->Add(SplitterPersonCavesWait, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_PersonWaitTime;
	HB_PersonWaitTime = new wxBoxSizer(wxHORIZONTAL);

	Txt_PersonWaitTime = new wxStaticText(WP_PersonsPanel, wxID_TXTPERSONWAITTIME, _("Čas čekání:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_PersonWaitTime->Wrap(-1);
	HB_PersonWaitTime->Add(Txt_PersonWaitTime, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	TxtCtrl_PersonsWaitTime = new wxTextCtrl(WP_PersonsPanel, wxID_TXTCTRLPERSONSWAITTIME, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER | wxTE_RICH | wxTE_RICH2);
	HB_PersonWaitTime->Add(TxtCtrl_PersonsWaitTime, 1, wxALL, 5);


	VB_PersonsSizer->Add(HB_PersonWaitTime, 0, wxEXPAND, 5);


	WP_PersonsPanel->SetSizer(VB_PersonsSizer);
	WP_PersonsPanel->Layout();
	VB_PersonsSizer->Fit(WP_PersonsPanel);
	SB_PlayerPersons->AddPage(WP_PersonsPanel, _("a page"), false);

	VSB_PositionSizer->Add(SB_PlayerPersons, 1, wxEXPAND | wxALL, 5);


	VSB_EntitiesSizer->Add(VSB_PositionSizer, 0, wxEXPAND, 5);

	wxBoxSizer* VB_RemoveEntitSizer;
	VB_RemoveEntitSizer = new wxBoxSizer(wxVERTICAL);

	Btn_DeleteEntit = new wxButton(VSB_EntitiesSizer->GetStaticBox(), wxID_BTNDELETEENTIT, _("Smazat vybranou entitu"), wxDefaultPosition, wxDefaultSize, 0);
	VB_RemoveEntitSizer->Add(Btn_DeleteEntit, 0, wxALL | wxALIGN_CENTER_HORIZONTAL, 5);


	VSB_EntitiesSizer->Add(VB_RemoveEntitSizer, 0, wxEXPAND, 5);


	WP_Page2Panel->SetSizer(VSB_EntitiesSizer);
	WP_Page2Panel->Layout();
	VSB_EntitiesSizer->Fit(WP_Page2Panel);
	SB_ToolsBook->AddPage(WP_Page2Panel, _("a page"), false);
	WP_Page3Panel = new wxPanel(SB_ToolsBook, wxID_WPPAGE3PANEL, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxStaticBoxSizer* VB_BublesSizer;
	VB_BublesSizer = new wxStaticBoxSizer(new wxStaticBox(WP_Page3Panel, wxID_VBBUBBLESSIZER, _("Bubliny")), wxVERTICAL);

	wxBoxSizer* HB_BublesNumber;
	HB_BublesNumber = new wxBoxSizer(wxHORIZONTAL);

	Txt_BublesNumberTitle = new wxStaticText(VB_BublesSizer->GetStaticBox(), wxID_TXTBUBLESNUMBERTITLE, _("Počet emiterů:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_BublesNumberTitle->Wrap(-1);
	HB_BublesNumber->Add(Txt_BublesNumberTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_BublesNumber = new wxSpinCtrl(VB_BublesSizer->GetStaticBox(), wxID_SPNCTRLBUBLESNUMBER, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 99, 0);
	HB_BublesNumber->Add(SpnCtrl_BublesNumber, 1, wxALL, 5);


	VB_BublesSizer->Add(HB_BublesNumber, 0, wxEXPAND, 5);

	SplitterBubleNumberSize = new wxStaticLine(VB_BublesSizer->GetStaticBox(), wxID_SPLITTERBUBLESNUMBERSIZE, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_BublesSizer->Add(SplitterBubleNumberSize, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_BublesWH;
	HB_BublesWH = new wxBoxSizer(wxHORIZONTAL);

	Txt_SizeXTitle = new wxStaticText(VB_BublesSizer->GetStaticBox(), wxID_TXTSIZEXTITLE, _("Velikost X:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_SizeXTitle->Wrap(-1);
	HB_BublesWH->Add(Txt_SizeXTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_SizeX = new wxSpinCtrl(VB_BublesSizer->GetStaticBox(), wxID_SPNCTRLSIZEZ, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 9999, 0);
	HB_BublesWH->Add(SpnCtrl_SizeX, 1, wxALL, 5);

	SplitterBubleSizeXY = new wxStaticLine(VB_BublesSizer->GetStaticBox(), wxID_SPLITTERBUBLESIZEXY, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_BublesWH->Add(SplitterBubleSizeXY, 0, wxEXPAND | wxALL, 5);

	Txt_SizeYTitle = new wxStaticText(VB_BublesSizer->GetStaticBox(), wxID_TXTSIZEYTITLE, _("Velikost Y:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_SizeYTitle->Wrap(-1);
	HB_BublesWH->Add(Txt_SizeYTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_SizeY = new wxSpinCtrl(VB_BublesSizer->GetStaticBox(), wxID_SPNCTRLSIZEY, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 9999, 0);
	HB_BublesWH->Add(SpnCtrl_SizeY, 1, wxALL, 5);


	VB_BublesSizer->Add(HB_BublesWH, 0, wxEXPAND, 5);

	SplitterSizeForce = new wxStaticLine(VB_BublesSizer->GetStaticBox(), wxID_SPLITTERSIZEFORCE, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_BublesSizer->Add(SplitterSizeForce, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_BublesForce;
	HB_BublesForce = new wxBoxSizer(wxHORIZONTAL);

	Txt_BubleForceTitle = new wxStaticText(VB_BublesSizer->GetStaticBox(), wxID_TXTBUBLEFORCETITLE, _("Síla vztlaku:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_BubleForceTitle->Wrap(-1);
	HB_BublesForce->Add(Txt_BubleForceTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrlD_BubleForce = new wxSpinCtrlDouble(VB_BublesSizer->GetStaticBox(), wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 1, 0, 1e-06);
	SpnCtrlD_BubleForce->SetDigits(6);
	HB_BublesForce->Add(SpnCtrlD_BubleForce, 1, wxALL, 5);


	VB_BublesSizer->Add(HB_BublesForce, 0, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_BubleLocation;
	VSB_BubleLocation = new wxStaticBoxSizer(new wxStaticBox(VB_BublesSizer->GetStaticBox(), wxID_VSBBUBLELOCATION, _("Pozice emiterů bublin")), wxVERTICAL);

	wxBoxSizer* HB_BubleEmitorSizer;
	HB_BubleEmitorSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_BubleEmitorTitle = new wxStaticText(VSB_BubleLocation->GetStaticBox(), wxID_TXTBUBLEEMITORTITLE, _("Emitor bublin:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_BubleEmitorTitle->Wrap(-1);
	HB_BubleEmitorSizer->Add(Txt_BubleEmitorTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxArrayString ChC_BubleEmitorChoices;
	ChC_BubleEmitor = new wxChoice(VSB_BubleLocation->GetStaticBox(), wxID_CHCBUBLEEMITOR, wxDefaultPosition, wxDefaultSize, ChC_BubleEmitorChoices, 0);
	ChC_BubleEmitor->SetSelection(0);
	HB_BubleEmitorSizer->Add(ChC_BubleEmitor, 1, wxALL, 5);


	VSB_BubleLocation->Add(HB_BubleEmitorSizer, 0, wxEXPAND, 5);

	SplitterBubleEmitorPos = new wxStaticLine(VSB_BubleLocation->GetStaticBox(), wxID_SPLITTERBUBLEEMITORPOS, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_BubleLocation->Add(SplitterBubleEmitorPos, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_BubleEmitorPosition;
	HB_BubleEmitorPosition = new wxBoxSizer(wxHORIZONTAL);

	Txt_EmitorXPos = new wxStaticText(VSB_BubleLocation->GetStaticBox(), wxID_TXTEMITORXPOS, _("X pozice:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_EmitorXPos->Wrap(-1);
	HB_BubleEmitorPosition->Add(Txt_EmitorXPos, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_EmitorXPos = new wxSpinCtrl(VSB_BubleLocation->GetStaticBox(), wxID_SPNCTRLEMITORXPOS, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 9999, 0);
	HB_BubleEmitorPosition->Add(SpnCtrl_EmitorXPos, 1, wxALL, 5);

	SplitterEmitorXYPos = new wxStaticLine(VSB_BubleLocation->GetStaticBox(), wxID_SPLITTEREMITORXYPOS, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_BubleEmitorPosition->Add(SplitterEmitorXYPos, 0, wxEXPAND | wxALL, 5);

	Txt_EmitorYPos = new wxStaticText(VSB_BubleLocation->GetStaticBox(), wxID_TXTEMITORYPOS, _("Y pozice:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_EmitorYPos->Wrap(-1);
	HB_BubleEmitorPosition->Add(Txt_EmitorYPos, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_EmitorYPos = new wxSpinCtrl(VSB_BubleLocation->GetStaticBox(), wxID_SPNCTRLEMITORYPOS, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 9999, 0);
	HB_BubleEmitorPosition->Add(SpnCtrl_EmitorYPos, 1, wxALL, 5);


	VSB_BubleLocation->Add(HB_BubleEmitorPosition, 0, wxEXPAND, 5);


	VB_BublesSizer->Add(VSB_BubleLocation, 0, wxEXPAND, 5);


	WP_Page3Panel->SetSizer(VB_BublesSizer);
	WP_Page3Panel->Layout();
	VB_BublesSizer->Fit(WP_Page3Panel);
	SB_ToolsBook->AddPage(WP_Page3Panel, _("a page"), false);

	VSB_ToolsPanelSizer->Add(SB_ToolsBook, 1, wxEXPAND | wxALL, 5);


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

P_MiniGameUghPanel::~P_MiniGameUghPanel()
{}
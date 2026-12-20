#include "TapperToolsPage.h"

///////////////////////////////////////////////////////////////////////////

P_MiniGameTapperPanel::P_MiniGameTapperPanel(wxWindow* parent, wxWindowID id, const wxPoint& pos, const wxSize& size, long style, const wxString& name) : wxPanel(parent, id, pos, size, style, name)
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

	SpnCtrl_BronzeMedal = new wxSpinCtrl(VSB_LevelManagementSizer->GetStaticBox(), wxID_SPNCTRLBRONZEMEDAL, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 9999999, 0);
	HB_MedalsAfter->Add(SpnCtrl_BronzeMedal, 1, wxALL, 5);

	Splitter_BronzeSilver = new wxStaticLine(VSB_LevelManagementSizer->GetStaticBox(), wxID_SPLITTERBRONZESILVER, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_MedalsAfter->Add(Splitter_BronzeSilver, 0, wxEXPAND | wxALL, 5);

	Txt_SilverMedal = new wxStaticText(VSB_LevelManagementSizer->GetStaticBox(), wxID_TXTSILVERMEDAL, _("Stříbrná:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_SilverMedal->Wrap(-1);
	HB_MedalsAfter->Add(Txt_SilverMedal, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_SilverMedal = new wxSpinCtrl(VSB_LevelManagementSizer->GetStaticBox(), wxID_SPNCTRLSILVERMEDAL, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 9999999, 0);
	HB_MedalsAfter->Add(SpnCtrl_SilverMedal, 1, wxALL, 5);

	Splitter_SilverGold = new wxStaticLine(VSB_LevelManagementSizer->GetStaticBox(), wxID_SPLITTERSILVERGOLD, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_MedalsAfter->Add(Splitter_SilverGold, 0, wxEXPAND | wxALL, 5);

	Txt_GoldMedal = new wxStaticText(VSB_LevelManagementSizer->GetStaticBox(), wxID_TXTGOLDMEDAL, _("Zlatá"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_GoldMedal->Wrap(-1);
	HB_MedalsAfter->Add(Txt_GoldMedal, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_GoldMedal = new wxSpinCtrl(VSB_LevelManagementSizer->GetStaticBox(), wxID_SPNCTRLGOLDMEDAL, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 9999999, 0);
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

	wxStaticBoxSizer* VSB_LayersDrawSizer;
	VSB_LayersDrawSizer = new wxStaticBoxSizer(new wxStaticBox(this, wxID_VSBLAYERSDRAWSIZER, _("Vrstvy")), wxVERTICAL);

	wxBoxSizer* HB_LayerTypeSizer;
	HB_LayerTypeSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_LayerTypeTitle = new wxStaticText(VSB_LayersDrawSizer->GetStaticBox(), wxID_TXTLAYERTYPETITLE, _("Typ vrstvy:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_LayerTypeTitle->Wrap(-1);
	HB_LayerTypeSizer->Add(Txt_LayerTypeTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxString ChC_LayerTypeChoices[] = { _("Vrstva 1: Úrovně"), _("Vrstva 2: NPC") };
	int ChC_LayerTypeNChoices = sizeof(ChC_LayerTypeChoices) / sizeof(wxString);
	ChC_LayerType = new wxChoice(VSB_LayersDrawSizer->GetStaticBox(), wxID_CHCLAYERTYPE, wxDefaultPosition, wxDefaultSize, ChC_LayerTypeNChoices, ChC_LayerTypeChoices, 0);
	ChC_LayerType->SetSelection(0);
	HB_LayerTypeSizer->Add(ChC_LayerType, 1, wxALL, 5);


	VSB_LayersDrawSizer->Add(HB_LayerTypeSizer, 1, wxEXPAND, 5);


	VB_MainPanelSizer->Add(VSB_LayersDrawSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_ToolsPanelSizer;
	VSB_ToolsPanelSizer = new wxStaticBoxSizer(new wxStaticBox(this, wxID_VSBTOOLSPANELSIZER, _("Panel nástrojů")), wxVERTICAL);

	SB_ToolsNotebook = new wxSimplebook(VSB_ToolsPanelSizer->GetStaticBox(), wxID_SBTOOLSNOTEBOOK, wxDefaultPosition, wxDefaultSize, 0);
	WP_Page1Panel = new wxPanel(SB_ToolsNotebook, wxID_WPPAGE1PANEL, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxStaticBoxSizer* VSB_Levels;
	VSB_Levels = new wxStaticBoxSizer(new wxStaticBox(WP_Page1Panel, wxID_VSBLEVELS, _("Úrovně")), wxVERTICAL);

	wxBoxSizer* HB_LevelBackground;
	HB_LevelBackground = new wxBoxSizer(wxHORIZONTAL);

	Txt_LevelBackground = new wxStaticText(VSB_Levels->GetStaticBox(), wxID_TXTLEVELBACKGROUND, _("Pozadí:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_LevelBackground->Wrap(-1);
	HB_LevelBackground->Add(Txt_LevelBackground, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxArrayString ChC_LevelBackgroundChoices;
	ChC_LevelBackground = new wxChoice(VSB_Levels->GetStaticBox(), wxID_CHCLEVELBACKGROUND, wxDefaultPosition, wxDefaultSize, ChC_LevelBackgroundChoices, 0);
	ChC_LevelBackground->SetSelection(0);
	HB_LevelBackground->Add(ChC_LevelBackground, 1, wxALL, 5);


	VSB_Levels->Add(HB_LevelBackground, 0, wxEXPAND, 5);

	SplitterLevelBackgroundTables = new wxStaticLine(VSB_Levels->GetStaticBox(), wxID_SPLITTERLEVELBACKGROUNDTABLES, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Levels->Add(SplitterLevelBackgroundTables, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_TablesOrientation;
	HB_TablesOrientation = new wxBoxSizer(wxHORIZONTAL);

	Txt_TableOrient = new wxStaticText(VSB_Levels->GetStaticBox(), wxID_TXTTABLEORIENT, _("Pozice stolů:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_TableOrient->Wrap(-1);
	HB_TablesOrientation->Add(Txt_TableOrient, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	TxtCtrl_TableOrient = new wxTextCtrl(VSB_Levels->GetStaticBox(), wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER | wxTE_RICH | wxTE_RICH2);
	HB_TablesOrientation->Add(TxtCtrl_TableOrient, 1, wxALL, 5);


	VSB_Levels->Add(HB_TablesOrientation, 0, wxEXPAND, 5);

	SplitterTablesNpcType = new wxStaticLine(VSB_Levels->GetStaticBox(), wxID_SPLITTERTABLESNPCTYPE, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Levels->Add(SplitterTablesNpcType, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_NpcNumTypes;
	HB_NpcNumTypes = new wxBoxSizer(wxHORIZONTAL);

	Txt_NpcNumType = new wxStaticText(VSB_Levels->GetStaticBox(), wxID_TXTNPCNUMTYPE, _("Počet typů NPC:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_NpcNumType->Wrap(-1);
	HB_NpcNumTypes->Add(Txt_NpcNumType, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_NpcNumType = new wxSpinCtrl(VSB_Levels->GetStaticBox(), wxID_SPNCTRLNPCNUMTYPE, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 10, 0);
	HB_NpcNumTypes->Add(SpnCtrl_NpcNumType, 1, wxALL, 5);


	VSB_Levels->Add(HB_NpcNumTypes, 0, wxEXPAND, 5);

	SplitterNpcNumTypeTypes = new wxStaticLine(VSB_Levels->GetStaticBox(), wxID_SPLITTERNPCNUMTYPETYPES, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Levels->Add(SplitterNpcNumTypeTypes, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_NpcTypes;
	HB_NpcTypes = new wxBoxSizer(wxHORIZONTAL);

	Txt_NpcTypes = new wxStaticText(VSB_Levels->GetStaticBox(), wxID_TXTNPCTYPES, _("Typy NPC:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_NpcTypes->Wrap(-1);
	HB_NpcTypes->Add(Txt_NpcTypes, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	TxtCtrl_NpcTypes = new wxTextCtrl(VSB_Levels->GetStaticBox(), wxID_TXTCTRLNPCTYPES, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER | wxTE_RICH | wxTE_RICH2);
	HB_NpcTypes->Add(TxtCtrl_NpcTypes, 1, wxALL, 5);


	VSB_Levels->Add(HB_NpcTypes, 0, wxEXPAND, 5);

	SplitterNpcTypeMax = new wxStaticLine(VSB_Levels->GetStaticBox(), wxID_SPLITTERNPCTYPEMAX, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Levels->Add(SplitterNpcTypeMax, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_NpcMax;
	HB_NpcMax = new wxBoxSizer(wxHORIZONTAL);

	Txt_NpcMax = new wxStaticText(VSB_Levels->GetStaticBox(), wxID_TXTNPCMAX, _("Maximum NPC:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_NpcMax->Wrap(-1);
	HB_NpcMax->Add(Txt_NpcMax, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	TxtCtrl_NpcMax = new wxTextCtrl(VSB_Levels->GetStaticBox(), wxID_TXTCTRLNPCMAX, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER | wxTE_RICH | wxTE_RICH2);
	HB_NpcMax->Add(TxtCtrl_NpcMax, 1, wxALL, 5);


	VSB_Levels->Add(HB_NpcMax, 1, wxEXPAND, 5);

	SplitterNpcMaxWait = new wxStaticLine(VSB_Levels->GetStaticBox(), wxID_SPLITTERNPCMAXWAIT, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Levels->Add(SplitterNpcMaxWait, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_NpcWait;
	HB_NpcWait = new wxBoxSizer(wxHORIZONTAL);

	Txt_NpcWait = new wxStaticText(VSB_Levels->GetStaticBox(), wxID_TXTNPCWAIT, _("Vyčkání NPC:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_NpcWait->Wrap(-1);
	HB_NpcWait->Add(Txt_NpcWait, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	TxtCtrl_NpcWait = new wxTextCtrl(VSB_Levels->GetStaticBox(), wxID_TXTCTRLNPCWAIT, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER | wxTE_RICH | wxTE_RICH2);
	HB_NpcWait->Add(TxtCtrl_NpcWait, 1, wxALL, 5);


	VSB_Levels->Add(HB_NpcWait, 1, wxEXPAND, 5);

	SplitterNpcWaitRnd = new wxStaticLine(VSB_Levels->GetStaticBox(), wxID_SPLITTERNPCWAITRND, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Levels->Add(SplitterNpcWaitRnd, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_NpcWaitRnd;
	HB_NpcWaitRnd = new wxBoxSizer(wxHORIZONTAL);

	Txt_NpcWaitRnd = new wxStaticText(VSB_Levels->GetStaticBox(), wxID_TXTNPCWAITRND, _("Náhodnost vyčkání NPC:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_NpcWaitRnd->Wrap(-1);
	HB_NpcWaitRnd->Add(Txt_NpcWaitRnd, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	TxtCtrl_NpcWaitRnd = new wxTextCtrl(VSB_Levels->GetStaticBox(), wxID_TXTCTRLNPCWAITRND, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER | wxTE_RICH | wxTE_RICH2);
	HB_NpcWaitRnd->Add(TxtCtrl_NpcWaitRnd, 1, wxALL, 5);


	VSB_Levels->Add(HB_NpcWaitRnd, 1, wxEXPAND, 5);


	WP_Page1Panel->SetSizer(VSB_Levels);
	WP_Page1Panel->Layout();
	VSB_Levels->Fit(WP_Page1Panel);
	SB_ToolsNotebook->AddPage(WP_Page1Panel, _("a page"), false);
	WP_Page2Panel = new wxPanel(SB_ToolsNotebook, wxID_WPPAGE2PANEL, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxStaticBoxSizer* VSB_NPC;
	VSB_NPC = new wxStaticBoxSizer(new wxStaticBox(WP_Page2Panel, wxID_VSBNPC, _("NPC")), wxVERTICAL);

	wxBoxSizer* HB_NpcSelect;
	HB_NpcSelect = new wxBoxSizer(wxHORIZONTAL);

	Txt_NpcSelect = new wxStaticText(VSB_NPC->GetStaticBox(), wxID_TXTNPCSELECT, _("Výběr NPC:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_NpcSelect->Wrap(-1);
	HB_NpcSelect->Add(Txt_NpcSelect, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxArrayString ChC_NpcSelectChoices;
	ChC_NpcSelect = new wxChoice(VSB_NPC->GetStaticBox(), wxID_CHCNPCSELECT, wxDefaultPosition, wxDefaultSize, ChC_NpcSelectChoices, 0);
	ChC_NpcSelect->SetSelection(0);
	HB_NpcSelect->Add(ChC_NpcSelect, 1, wxALL, 5);


	VSB_NPC->Add(HB_NpcSelect, 0, wxEXPAND, 5);

	SpliterNpcGFX = new wxStaticLine(VSB_NPC->GetStaticBox(), wxID_SPLITTERNPCGFX, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_NPC->Add(SpliterNpcGFX, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_NpcGFX;
	HB_NpcGFX = new wxBoxSizer(wxHORIZONTAL);

	Txt_NpcGFX = new wxStaticText(VSB_NPC->GetStaticBox(), wxID_TXTNPCGFX, _("GFX NPC:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_NpcGFX->Wrap(-1);
	HB_NpcGFX->Add(Txt_NpcGFX, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxArrayString ChC_NpcGFXChoices;
	ChC_NpcGFX = new wxChoice(VSB_NPC->GetStaticBox(), wxID_CHCNPCGFX, wxDefaultPosition, wxDefaultSize, ChC_NpcGFXChoices, 0);
	ChC_NpcGFX->SetSelection(0);
	HB_NpcGFX->Add(ChC_NpcGFX, 1, wxALL, 5);


	VSB_NPC->Add(HB_NpcGFX, 0, wxEXPAND, 5);

	SplitterNpcGfxTint = new wxStaticLine(VSB_NPC->GetStaticBox(), wxID_SPLITTERNPCGFXTINT, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_NPC->Add(SplitterNpcGfxTint, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_NpcTint;
	HB_NpcTint = new wxBoxSizer(wxHORIZONTAL);

	Txt_NpcTint = new wxStaticText(VSB_NPC->GetStaticBox(), wxID_TXTNPCTINT, _("Obarvení NPC:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_NpcTint->Wrap(-1);
	HB_NpcTint->Add(Txt_NpcTint, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	ClrP_NpcTint = new wxColourPickerCtrl(VSB_NPC->GetStaticBox(), wxID_CLRPNPCTINT, *wxBLACK, wxDefaultPosition, wxDefaultSize, wxCLRP_USE_TEXTCTRL);
	HB_NpcTint->Add(ClrP_NpcTint, 1, wxALL, 5);


	VSB_NPC->Add(HB_NpcTint, 0, wxEXPAND, 5);

	SplitterNpcTintSpeed = new wxStaticLine(VSB_NPC->GetStaticBox(), wxID_SPLITTERNPCTINTSPEED, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_NPC->Add(SplitterNpcTintSpeed, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_NpcSpeed;
	HB_NpcSpeed = new wxBoxSizer(wxHORIZONTAL);

	Txt_NpcSpeed = new wxStaticText(VSB_NPC->GetStaticBox(), wxID_TXTNPCSPEED, _("Rychlost NPC:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_NpcSpeed->Wrap(-1);
	HB_NpcSpeed->Add(Txt_NpcSpeed, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_NpcSpeed = new wxSpinCtrl(VSB_NPC->GetStaticBox(), wxID_SPNCTRLNPCSPEED, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_NpcSpeed->Add(SpnCtrl_NpcSpeed, 1, wxALL, 5);


	VSB_NPC->Add(HB_NpcSpeed, 0, wxEXPAND, 5);


	WP_Page2Panel->SetSizer(VSB_NPC);
	WP_Page2Panel->Layout();
	VSB_NPC->Fit(WP_Page2Panel);
	SB_ToolsNotebook->AddPage(WP_Page2Panel, _("a page"), false);

	VSB_ToolsPanelSizer->Add(SB_ToolsNotebook, 1, wxEXPAND | wxALL, 5);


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

P_MiniGameTapperPanel::~P_MiniGameTapperPanel()
{}

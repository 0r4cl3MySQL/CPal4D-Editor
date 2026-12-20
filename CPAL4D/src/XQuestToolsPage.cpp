#include "XQuestToolsPage.h"

///////////////////////////////////////////////////////////////////////////

P_MiniGameXQuestPanel::P_MiniGameXQuestPanel(wxWindow* parent, wxWindowID id, const wxPoint& pos, const wxSize& size, long style, const wxString& name) : wxPanel(parent, id, pos, size, style, name)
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

	wxString ChC_LayerTypeChoices[] = { _("Vrstva 0: Nastavení úrovní"), _("Vrstva 1: Globální pravidla (general)"), _("Vrstva 2: Hráč (player)"), _("Vrstva 3: Entity (level)"), _("Vrstva 4: PowerUps (level)"), _("Vrstva 5: Nepřátelé (enemy)") };
	int ChC_LayerTypeNChoices = sizeof(ChC_LayerTypeChoices) / sizeof(wxString);
	ChC_LayerType = new wxChoice(VSB_LayersDrawSizer->GetStaticBox(), wxID_CHCLAYERTYPE, wxDefaultPosition, wxDefaultSize, ChC_LayerTypeNChoices, ChC_LayerTypeChoices, 0);
	ChC_LayerType->SetSelection(0);
	HB_LayerTypeSizer->Add(ChC_LayerType, 1, wxALL, 5);


	VSB_LayersDrawSizer->Add(HB_LayerTypeSizer, 1, wxEXPAND, 5);


	VB_MainPanelSizer->Add(VSB_LayersDrawSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_ToolsPanelSizer;
	VSB_ToolsPanelSizer = new wxStaticBoxSizer(new wxStaticBox(this, wxID_VSBTOOLSPANELSIZER, _("Panel nástrojů")), wxVERTICAL);

	SB_ToolsNotebook = new wxSimplebook(VSB_ToolsPanelSizer->GetStaticBox(), wxID_SBTOOLSNOTEBOOK, wxDefaultPosition, wxDefaultSize, 0);
	WP_Page0Panel = new wxPanel(SB_ToolsNotebook, wxID_WPPAGE0PANEL, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxStaticBoxSizer* VSB_LevelSettings;
	VSB_LevelSettings = new wxStaticBoxSizer(new wxStaticBox(WP_Page0Panel, wxID_VSBLEVELSETTINGS, _("Nastavení úrovní")), wxVERTICAL);

	wxBoxSizer* HB_NumEnemies;
	HB_NumEnemies = new wxBoxSizer(wxHORIZONTAL);

	Txt_NumEnemies = new wxStaticText(VSB_LevelSettings->GetStaticBox(), wxID_TXTNUMENEMIES, _("Počet nepřátel:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_NumEnemies->Wrap(-1);
	HB_NumEnemies->Add(Txt_NumEnemies, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_NumEnemies = new wxSpinCtrl(VSB_LevelSettings->GetStaticBox(), wxID_SPNCTRLNUMENEMIES, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 99, 0);
	HB_NumEnemies->Add(SpnCtrl_NumEnemies, 1, wxALL, 5);


	VSB_LevelSettings->Add(HB_NumEnemies, 0, wxEXPAND, 5);

	SplitterEnemiesEnemy = new wxStaticLine(VSB_LevelSettings->GetStaticBox(), wxID_SPLITTERENEMIESENEMY, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_LevelSettings->Add(SplitterEnemiesEnemy, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_Enemies;
	HB_Enemies = new wxBoxSizer(wxHORIZONTAL);

	Txt_Enemies = new wxStaticText(VSB_LevelSettings->GetStaticBox(), wxID_TXTENEMIES, _("Nepřátelé:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_Enemies->Wrap(-1);
	HB_Enemies->Add(Txt_Enemies, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_Enemies = new wxSpinCtrl(VSB_LevelSettings->GetStaticBox(), wxID_SPNCTRLENEMIES, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 99, 0);
	HB_Enemies->Add(SpnCtrl_Enemies, 1, wxALL, 5);


	VSB_LevelSettings->Add(HB_Enemies, 0, wxEXPAND, 5);

	SplitterEnemiesGems = new wxStaticLine(VSB_LevelSettings->GetStaticBox(), wxID_SPLITTERENEMIESGEMS, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_LevelSettings->Add(SplitterEnemiesGems, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_Gems;
	HB_Gems = new wxBoxSizer(wxHORIZONTAL);

	Txt_Gems = new wxStaticText(VSB_LevelSettings->GetStaticBox(), wxID_TXTGEMS, _("Gemy:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_Gems->Wrap(-1);
	HB_Gems->Add(Txt_Gems, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_Gems = new wxSpinCtrl(VSB_LevelSettings->GetStaticBox(), wxID_SPNCTRLGEMS, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 99, 0);
	HB_Gems->Add(SpnCtrl_Gems, 1, wxALL, 5);


	VSB_LevelSettings->Add(HB_Gems, 0, wxEXPAND, 5);

	SplitterGemsMines = new wxStaticLine(VSB_LevelSettings->GetStaticBox(), wxID_SPLITTERGEMSMINES, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_LevelSettings->Add(SplitterGemsMines, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_Mines;
	HB_Mines = new wxBoxSizer(wxHORIZONTAL);

	Txt_Mines = new wxStaticText(VSB_LevelSettings->GetStaticBox(), wxID_TXTMINES, _("Miny:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_Mines->Wrap(-1);
	HB_Mines->Add(Txt_Mines, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_Mines = new wxSpinCtrl(VSB_LevelSettings->GetStaticBox(), wxID_SPNCTRLMINES, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 99, 0);
	HB_Mines->Add(SpnCtrl_Mines, 1, wxALL, 5);


	VSB_LevelSettings->Add(HB_Mines, 0, wxEXPAND, 5);

	SplitterMinesTime = new wxStaticLine(VSB_LevelSettings->GetStaticBox(), wxID_SPLITTERMINESTIME, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_LevelSettings->Add(SplitterMinesTime, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_Time;
	HB_Time = new wxBoxSizer(wxHORIZONTAL);

	Txt_Time = new wxStaticText(VSB_LevelSettings->GetStaticBox(), wxID_TXTTIME, _("Čas:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_Time->Wrap(-1);
	HB_Time->Add(Txt_Time, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_Time = new wxSpinCtrl(VSB_LevelSettings->GetStaticBox(), wxID_SPNCTRLTIME, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_Time->Add(SpnCtrl_Time, 1, wxALL, 5);


	VSB_LevelSettings->Add(HB_Time, 0, wxEXPAND, 5);


	WP_Page0Panel->SetSizer(VSB_LevelSettings);
	WP_Page0Panel->Layout();
	VSB_LevelSettings->Fit(WP_Page0Panel);
	SB_ToolsNotebook->AddPage(WP_Page0Panel, _("a page"), false);
	WP_Page1Panel = new wxPanel(SB_ToolsNotebook, wxID_WPPAGE1PANEL, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxStaticBoxSizer* VSB_Global;
	VSB_Global = new wxStaticBoxSizer(new wxStaticBox(WP_Page1Panel, wxID_VSBGLOBAL, _("Globální nastavení")), wxVERTICAL);

	wxBoxSizer* HB_StartLivesGeneral;
	HB_StartLivesGeneral = new wxBoxSizer(wxHORIZONTAL);

	Txt_StartLivesGeneral = new wxStaticText(VSB_Global->GetStaticBox(), wxID_TXTSTARTLIVESGENERAL, _("Počáteční počet životů:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_StartLivesGeneral->Wrap(-1);
	HB_StartLivesGeneral->Add(Txt_StartLivesGeneral, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_StartLivesGeneral = new wxSpinCtrl(VSB_Global->GetStaticBox(), wxID_SPNCTRLSTARTLIVESGENERAL, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 99, 0);
	HB_StartLivesGeneral->Add(SpnCtrl_StartLivesGeneral, 1, wxALL, 5);


	VSB_Global->Add(HB_StartLivesGeneral, 0, wxEXPAND, 5);

	SplitterStartLivesMines = new wxStaticLine(VSB_Global->GetStaticBox(), wxID_SPLITTERSTARTLIVESMINES, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Global->Add(SplitterStartLivesMines, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_StartMinesGeneral;
	HB_StartMinesGeneral = new wxBoxSizer(wxHORIZONTAL);

	Txt_StartMinesGeneral = new wxStaticText(VSB_Global->GetStaticBox(), wxID_TXTSTARTMINESGENERAL, _("Počáteční počet min:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_StartMinesGeneral->Wrap(-1);
	HB_StartMinesGeneral->Add(Txt_StartMinesGeneral, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_StartMinesGeneral = new wxSpinCtrl(VSB_Global->GetStaticBox(), wxID_SPNCTRLSTARTMINESGENERAL, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 99, 0);
	HB_StartMinesGeneral->Add(SpnCtrl_StartMinesGeneral, 1, wxALL, 5);


	VSB_Global->Add(HB_StartMinesGeneral, 0, wxEXPAND, 5);

	SplitterStartMinesGFXGeneral = new wxStaticLine(VSB_Global->GetStaticBox(), wxID_SPLITTERSTARTMINESGFXGENERAL, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Global->Add(SplitterStartMinesGFXGeneral, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_GFXGeneral;
	HB_GFXGeneral = new wxBoxSizer(wxHORIZONTAL);

	Txt_GFXGeneral = new wxStaticText(VSB_Global->GetStaticBox(), wxID_TXTGFXGENERAL, _("GFX soubory:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_GFXGeneral->Wrap(-1);
	HB_GFXGeneral->Add(Txt_GFXGeneral, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	TxtCtrl_GFXGeneral = new wxTextCtrl(VSB_Global->GetStaticBox(), wxID_TXTCTRLGFXGENERAL, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER | wxTE_RICH | wxTE_RICH2);
	HB_GFXGeneral->Add(TxtCtrl_GFXGeneral, 1, wxALL, 5);


	VSB_Global->Add(HB_GFXGeneral, 0, wxEXPAND, 5);

	SplitterGFXObjectsGeneral = new wxStaticLine(VSB_Global->GetStaticBox(), wxID_SPLITTERGFXOBJECTSGENERAL, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Global->Add(SplitterGFXObjectsGeneral, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_ObjectsGeneral;
	HB_ObjectsGeneral = new wxBoxSizer(wxHORIZONTAL);

	Txt_ObjectsGeneral = new wxStaticText(VSB_Global->GetStaticBox(), wxID_TXTOBJECTGENERAL, _("Počet objektů:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ObjectsGeneral->Wrap(-1);
	HB_ObjectsGeneral->Add(Txt_ObjectsGeneral, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_ObjectsGeneral = new wxSpinCtrl(VSB_Global->GetStaticBox(), wxID_SPNCTRLOBJECTSGENERAL, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 99, 0);
	HB_ObjectsGeneral->Add(SpnCtrl_ObjectsGeneral, 1, wxALL, 5);


	VSB_Global->Add(HB_ObjectsGeneral, 0, wxEXPAND, 5);

	SplitterObjectsPlayerGeneral = new wxStaticLine(VSB_Global->GetStaticBox(), wxID_SPLITTEROBJECTSPLAYERGENERAL, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Global->Add(SplitterObjectsPlayerGeneral, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_PlayerGeneral;
	HB_PlayerGeneral = new wxBoxSizer(wxHORIZONTAL);

	Txt_PlayerGeneral = new wxStaticText(VSB_Global->GetStaticBox(), wxID_TXTPLAYERGENERAL, _("ID objektu - Hráč:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_PlayerGeneral->Wrap(-1);
	HB_PlayerGeneral->Add(Txt_PlayerGeneral, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_PlayerGeneral = new wxSpinCtrl(VSB_Global->GetStaticBox(), wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 99, 0);
	HB_PlayerGeneral->Add(SpnCtrl_PlayerGeneral, 1, wxALL, 5);


	VSB_Global->Add(HB_PlayerGeneral, 0, wxEXPAND, 5);

	SplitterPlayerGemGeneral = new wxStaticLine(VSB_Global->GetStaticBox(), wxID_SPLITTERPLAYERGEMGENERAL, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Global->Add(SplitterPlayerGemGeneral, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_GemGeneral;
	HB_GemGeneral = new wxBoxSizer(wxHORIZONTAL);

	Txt_GemGeneral = new wxStaticText(VSB_Global->GetStaticBox(), wxID_TXTGEMGENERAL, _("ID objektu - Gem:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_GemGeneral->Wrap(-1);
	HB_GemGeneral->Add(Txt_GemGeneral, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_GemGeneral = new wxSpinCtrl(VSB_Global->GetStaticBox(), wxID_SPNCTRLGEMGENERAL, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 99, 0);
	HB_GemGeneral->Add(SpnCtrl_GemGeneral, 1, wxALL, 5);


	VSB_Global->Add(HB_GemGeneral, 0, wxEXPAND, 5);

	SplitterGemMineGeneral = new wxStaticLine(VSB_Global->GetStaticBox(), wxID_SPLITTERGEMMINEGENERAl, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Global->Add(SplitterGemMineGeneral, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_MineGeneral;
	HB_MineGeneral = new wxBoxSizer(wxHORIZONTAL);

	Txt_MineGeneral = new wxStaticText(VSB_Global->GetStaticBox(), wxID_TXTMINEGENERAL, _("ID objektu - Mina:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_MineGeneral->Wrap(-1);
	HB_MineGeneral->Add(Txt_MineGeneral, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_MineGeneral = new wxSpinCtrl(VSB_Global->GetStaticBox(), wxID_SPNCTRLMINEGENERAL, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 99, 0);
	HB_MineGeneral->Add(SpnCtrl_MineGeneral, 1, wxALL, 5);


	VSB_Global->Add(HB_MineGeneral, 0, wxEXPAND, 5);

	SplitterMineEmineGeneral = new wxStaticLine(VSB_Global->GetStaticBox(), wxID_SPLITTERMINEEMINEGENERAL, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Global->Add(SplitterMineEmineGeneral, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_EmineGeneral;
	HB_EmineGeneral = new wxBoxSizer(wxHORIZONTAL);

	Txt_EmineGeneral = new wxStaticText(VSB_Global->GetStaticBox(), wxID_TXTEMINEGENERAL, _("ID objektu - E-Mina:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_EmineGeneral->Wrap(-1);
	HB_EmineGeneral->Add(Txt_EmineGeneral, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_EmineGeneral = new wxSpinCtrl(VSB_Global->GetStaticBox(), wxID_SPNCTRLEMINEGENERAL, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 99, 0);
	HB_EmineGeneral->Add(SpnCtrl_EmineGeneral, 1, wxALL, 5);


	VSB_Global->Add(HB_EmineGeneral, 0, wxEXPAND, 5);

	SplitterEmineSmartMineGeneral = new wxStaticLine(VSB_Global->GetStaticBox(), wxID_SPLITTEREMINESMARTMINEGENERAL, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Global->Add(SplitterEmineSmartMineGeneral, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_SmartMineGeneral;
	HB_SmartMineGeneral = new wxBoxSizer(wxHORIZONTAL);

	Txt_SmartMineGeneral = new wxStaticText(VSB_Global->GetStaticBox(), wxID_TXTSMARTMINEGENERAL, _("ID objektu - Smart Mina:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_SmartMineGeneral->Wrap(-1);
	HB_SmartMineGeneral->Add(Txt_SmartMineGeneral, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_SmartMineGeneral = new wxSpinCtrl(VSB_Global->GetStaticBox(), wxID_SPNCTRLSMARTMINEGENERAL, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 99, 0);
	HB_SmartMineGeneral->Add(SpnCtrl_SmartMineGeneral, 1, wxALL, 5);


	VSB_Global->Add(HB_SmartMineGeneral, 0, wxEXPAND, 5);

	SplitterEmineRndSmartMineGeneral = new wxStaticLine(VSB_Global->GetStaticBox(), wxID_SPLITTEREMINERNDSMARTMINEGENERAL, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Global->Add(SplitterEmineRndSmartMineGeneral, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_RndSmartMineGeneral;
	HB_RndSmartMineGeneral = new wxBoxSizer(wxHORIZONTAL);

	Txt_RndSmartMineGeneral = new wxStaticText(VSB_Global->GetStaticBox(), wxID_TXTRNDSMARTMINEGENERAL, _("ID objektu - Náhodná Smart Mina:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_RndSmartMineGeneral->Wrap(-1);
	HB_RndSmartMineGeneral->Add(Txt_RndSmartMineGeneral, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_RndSmartMineGeneral = new wxSpinCtrl(VSB_Global->GetStaticBox(), wxID_SPNCTRLRNDSMARTMINEGENERAL, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 99, 0);
	HB_RndSmartMineGeneral->Add(SpnCtrl_RndSmartMineGeneral, 1, wxALL, 5);


	VSB_Global->Add(HB_RndSmartMineGeneral, 0, wxEXPAND, 5);

	SplitterRndSmartMinePCGeneral = new wxStaticLine(VSB_Global->GetStaticBox(), wxID_SPLITTERRNDSMARTMINEPCGENERAL, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Global->Add(SplitterRndSmartMinePCGeneral, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_PCGeneral;
	HB_PCGeneral = new wxBoxSizer(wxHORIZONTAL);

	Txt_PCGeneral = new wxStaticText(VSB_Global->GetStaticBox(), wxID_TXTPCGENERAL, _("ID objektu - PC:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_PCGeneral->Wrap(-1);
	HB_PCGeneral->Add(Txt_PCGeneral, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_PCGeneral = new wxSpinCtrl(VSB_Global->GetStaticBox(), wxID_SPNCTRLPCGENERAL, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 99, 0);
	HB_PCGeneral->Add(SpnCtrl_PCGeneral, 1, wxALL, 5);


	VSB_Global->Add(HB_PCGeneral, 0, wxEXPAND, 5);

	SplitterPCLive = new wxStaticLine(VSB_Global->GetStaticBox(), wxID_SPLITTERPCLIVE, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Global->Add(SplitterPCLive, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_PCLive;
	HB_PCLive = new wxBoxSizer(wxHORIZONTAL);

	Txt_PCLive = new wxStaticText(VSB_Global->GetStaticBox(), wxID_TXTPCLIVE, _("PC životnost:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_PCLive->Wrap(-1);
	HB_PCLive->Add(Txt_PCLive, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	TxtCtrl_PCLive = new wxTextCtrl(VSB_Global->GetStaticBox(), wxID_TXTCTRLPCLIVE, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER | wxTE_RICH | wxTE_RICH2);
	HB_PCLive->Add(TxtCtrl_PCLive, 1, wxALL, 5);


	VSB_Global->Add(HB_PCLive, 0, wxEXPAND, 5);

	SplitterPCLiveExplosionGeneral = new wxStaticLine(VSB_Global->GetStaticBox(), wxID_SPLITTERPCLIVEEXPLOSIONGENERAL, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Global->Add(SplitterPCLiveExplosionGeneral, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_ExplosionGeneral;
	HB_ExplosionGeneral = new wxBoxSizer(wxHORIZONTAL);

	Txt_ExplosionGeneral = new wxStaticText(VSB_Global->GetStaticBox(), wxID_TXTEXPLOSIONGENERAL, _("ID objektu - Exploze:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ExplosionGeneral->Wrap(-1);
	HB_ExplosionGeneral->Add(Txt_ExplosionGeneral, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_ExplosionGeneral = new wxSpinCtrl(VSB_Global->GetStaticBox(), wxID_SPNCTRLEXPLOSIONGENERAL, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 99, 0);
	HB_ExplosionGeneral->Add(SpnCtrl_ExplosionGeneral, 1, wxALL, 5);


	VSB_Global->Add(HB_ExplosionGeneral, 0, wxEXPAND, 5);

	SplitterExplosionShotGeneral = new wxStaticLine(VSB_Global->GetStaticBox(), wxID_SPLITTEREXPLOSIONSHOTGENERAL, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Global->Add(SplitterExplosionShotGeneral, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_ShotGeneral;
	HB_ShotGeneral = new wxBoxSizer(wxHORIZONTAL);

	Txt_ShotGeneral = new wxStaticText(VSB_Global->GetStaticBox(), wxID_TXTSHOTGENERAL, _("ID objektu - Střely:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ShotGeneral->Wrap(-1);
	HB_ShotGeneral->Add(Txt_ShotGeneral, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_ShotGeneral = new wxSpinCtrl(VSB_Global->GetStaticBox(), wxID_SPNCTRLSHOTGENERAL, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 99, 0);
	HB_ShotGeneral->Add(SpnCtrl_ShotGeneral, 1, wxALL, 5);


	VSB_Global->Add(HB_ShotGeneral, 0, wxEXPAND, 5);

	SplitterShotEnemyShotGeneral = new wxStaticLine(VSB_Global->GetStaticBox(), wxID_SPLITTERSHOTENEMYSHOTGENERAL, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Global->Add(SplitterShotEnemyShotGeneral, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_EnemyShotGeneral;
	HB_EnemyShotGeneral = new wxBoxSizer(wxHORIZONTAL);

	Txt_EnemyShotGeneral = new wxStaticText(VSB_Global->GetStaticBox(), wxID_TXTENEMYSHOTGENERAL, _("ID objektu - Nepřátelská střela:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_EnemyShotGeneral->Wrap(-1);
	HB_EnemyShotGeneral->Add(Txt_EnemyShotGeneral, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_EnemyShotGeneral = new wxSpinCtrl(VSB_Global->GetStaticBox(), wxID_SPNCTRLENEMYSHOTGENERAL, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 99, 0);
	HB_EnemyShotGeneral->Add(SpnCtrl_EnemyShotGeneral, 1, wxALL, 5);


	VSB_Global->Add(HB_EnemyShotGeneral, 0, wxEXPAND, 5);

	SplitterEnemyShotNextLiveGeneral = new wxStaticLine(VSB_Global->GetStaticBox(), wxID_SPLITTERENEMYSHOTNEXTLIVEGENERAL, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Global->Add(SplitterEnemyShotNextLiveGeneral, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_NextLiveGeneral;
	HB_NextLiveGeneral = new wxBoxSizer(wxHORIZONTAL);

	Txt_NextLiveGeneral = new wxStaticText(VSB_Global->GetStaticBox(), wxID_TXTNEXTLIVEGENERAL, _("Score pro další život:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_NextLiveGeneral->Wrap(-1);
	HB_NextLiveGeneral->Add(Txt_NextLiveGeneral, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_NextLiveGeneral = new wxSpinCtrl(VSB_Global->GetStaticBox(), wxID_TXTNEXTLIVEGENERAL, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999999, 0);
	HB_NextLiveGeneral->Add(SpnCtrl_NextLiveGeneral, 1, wxALL, 5);


	VSB_Global->Add(HB_NextLiveGeneral, 0, wxEXPAND, 5);

	SplitterNextLiveBonusGeneral = new wxStaticLine(VSB_Global->GetStaticBox(), wxID_SPLITTERNEXTLIVEBONUSGENERAL, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Global->Add(SplitterNextLiveBonusGeneral, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_BonusGeneral;
	HB_BonusGeneral = new wxBoxSizer(wxHORIZONTAL);

	Txt_BonusGeneral = new wxStaticText(VSB_Global->GetStaticBox(), wxID_TXTBONUSGENERAL, _("Score bonus:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_BonusGeneral->Wrap(-1);
	HB_BonusGeneral->Add(Txt_BonusGeneral, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_BonusGeneral = new wxSpinCtrl(VSB_Global->GetStaticBox(), wxID_SPNCTRLBONUSGENERAL, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_BonusGeneral->Add(SpnCtrl_BonusGeneral, 1, wxALL, 5);


	VSB_Global->Add(HB_BonusGeneral, 0, wxEXPAND, 5);

	SplitterBonusGem1General = new wxStaticLine(VSB_Global->GetStaticBox(), wxID_SPLITTERBONUSGEM1GENERAL, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Global->Add(SplitterBonusGem1General, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_Gem1General;
	HB_Gem1General = new wxBoxSizer(wxHORIZONTAL);

	Txt_Gem1General = new wxStaticText(VSB_Global->GetStaticBox(), wxID_TXTGEM1GENERAL, _("Score Gem 1:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_Gem1General->Wrap(-1);
	HB_Gem1General->Add(Txt_Gem1General, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_Gem1General = new wxSpinCtrl(VSB_Global->GetStaticBox(), wxID_SPNCTRLGEM1GENERAL, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_Gem1General->Add(SpnCtrl_Gem1General, 1, wxALL, 5);


	VSB_Global->Add(HB_Gem1General, 0, wxEXPAND, 5);

	SplitterGem12General = new wxStaticLine(VSB_Global->GetStaticBox(), wxID_SPLITTERGEM12GENERAL, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Global->Add(SplitterGem12General, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_Gem2General;
	HB_Gem2General = new wxBoxSizer(wxHORIZONTAL);

	Txt_Gem2General = new wxStaticText(VSB_Global->GetStaticBox(), wxID_TXTGEM2GENERAL, _("Score Gem 2:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_Gem2General->Wrap(-1);
	HB_Gem2General->Add(Txt_Gem2General, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_Gem2General = new wxSpinCtrl(VSB_Global->GetStaticBox(), wxID_SPNCTRLGEM2GENERAL, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_Gem2General->Add(SpnCtrl_Gem2General, 1, wxALL, 5);


	VSB_Global->Add(HB_Gem2General, 0, wxEXPAND, 5);

	SplitterGem2NextShotGeneral = new wxStaticLine(VSB_Global->GetStaticBox(), wxID_SPLITTERGEM2NEXTSHOTGENERAL, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Global->Add(SplitterGem2NextShotGeneral, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_NextShotGeneral;
	HB_NextShotGeneral = new wxBoxSizer(wxHORIZONTAL);

	Txt_NextShotGeneral = new wxStaticText(VSB_Global->GetStaticBox(), wxID_TXTNEXTSHOTGENERAL, _("Následující střela za (ms):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_NextShotGeneral->Wrap(-1);
	HB_NextShotGeneral->Add(Txt_NextShotGeneral, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_NextShotGeneral = new wxSpinCtrl(VSB_Global->GetStaticBox(), wxID_SPNCTRLNEXTSHOTGENERAL, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_NextShotGeneral->Add(SpnCtrl_NextShotGeneral, 1, wxALL, 5);


	VSB_Global->Add(HB_NextShotGeneral, 0, wxEXPAND, 5);

	SplitterNextShotEnemyTimeGeneral = new wxStaticLine(VSB_Global->GetStaticBox(), wxID_SPLITTERNEXTSHOTENEMYTIMEGENERAL, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Global->Add(SplitterNextShotEnemyTimeGeneral, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_EnemyTimeGeneral;
	HB_EnemyTimeGeneral = new wxBoxSizer(wxHORIZONTAL);

	Txt_EnemyTimeGeneral = new wxStaticText(VSB_Global->GetStaticBox(), wxID_TXTENEMYTIMEGENERAL, _("Čas nepřátel:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_EnemyTimeGeneral->Wrap(-1);
	HB_EnemyTimeGeneral->Add(Txt_EnemyTimeGeneral, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	TxtCTRL_EnemyTimeGeneral = new wxTextCtrl(VSB_Global->GetStaticBox(), wxID_TXTCTRLENEMYTIMEGENERAL, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER | wxTE_RICH | wxTE_RICH2);
	HB_EnemyTimeGeneral->Add(TxtCTRL_EnemyTimeGeneral, 1, wxALL, 5);


	VSB_Global->Add(HB_EnemyTimeGeneral, 0, wxEXPAND, 5);

	SplitterEnemyPCTimeGeneral = new wxStaticLine(VSB_Global->GetStaticBox(), wxID_SPLITTERENEMYPCTIMEGENERAL, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Global->Add(SplitterEnemyPCTimeGeneral, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_PCTimeGeneral;
	HB_PCTimeGeneral = new wxBoxSizer(wxHORIZONTAL);

	Txt_PCTimeGeneral = new wxStaticText(VSB_Global->GetStaticBox(), wxID_TXTPCTIMEGENERAL, _("Čas PC:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_PCTimeGeneral->Wrap(-1);
	HB_PCTimeGeneral->Add(Txt_PCTimeGeneral, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	TxtCtrl_PCTimeGeneral = new wxTextCtrl(VSB_Global->GetStaticBox(), wxID_TXTCTRLPCTIMEGENERAL, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER | wxTE_RICH | wxTE_RICH2);
	HB_PCTimeGeneral->Add(TxtCtrl_PCTimeGeneral, 1, wxALL, 5);


	VSB_Global->Add(HB_PCTimeGeneral, 0, wxEXPAND, 5);


	WP_Page1Panel->SetSizer(VSB_Global);
	WP_Page1Panel->Layout();
	VSB_Global->Fit(WP_Page1Panel);
	SB_ToolsNotebook->AddPage(WP_Page1Panel, _("a page"), false);
	WP_Page2Panel = new wxPanel(SB_ToolsNotebook, wxID_WPPAGE2PANEL, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxStaticBoxSizer* VSB_Player;
	VSB_Player = new wxStaticBoxSizer(new wxStaticBox(WP_Page2Panel, wxID_VSBPLAYER, _("Hráč")), wxVERTICAL);

	wxBoxSizer* HB_SpeedPlayer;
	HB_SpeedPlayer = new wxBoxSizer(wxHORIZONTAL);

	Txt_SpeedPlayer = new wxStaticText(VSB_Player->GetStaticBox(), wxID_TXTSPEEDPLAYER, _("Rychlost:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_SpeedPlayer->Wrap(-1);
	HB_SpeedPlayer->Add(Txt_SpeedPlayer, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrlD_SpeedPlayer = new wxSpinCtrlDouble(VSB_Player->GetStaticBox(), wxID_SPNCTRLDSPEEDPLAYER, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 100, 0, 0.01);
	SpnCtrlD_SpeedPlayer->SetDigits(2);
	HB_SpeedPlayer->Add(SpnCtrlD_SpeedPlayer, 1, wxALL, 5);


	VSB_Player->Add(HB_SpeedPlayer, 0, wxEXPAND, 5);

	SplitterSpeedAniSpeedPlayer = new wxStaticLine(VSB_Player->GetStaticBox(), wxID_SPLITTERSPEEDANISPEEDPLAYER, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Player->Add(SplitterSpeedAniSpeedPlayer, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_AniSpeedPlayer;
	HB_AniSpeedPlayer = new wxBoxSizer(wxHORIZONTAL);

	Txt_AniSpeedPlayer = new wxStaticText(VSB_Player->GetStaticBox(), wxID_TXTANISPEEDPLAYER, _("Rychlost animace:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_AniSpeedPlayer->Wrap(-1);
	HB_AniSpeedPlayer->Add(Txt_AniSpeedPlayer, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_AniSpeedPlayer = new wxSpinCtrl(VSB_Player->GetStaticBox(), wxID_SPNCTRLANISPEEDPLAYER, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 100, 0);
	HB_AniSpeedPlayer->Add(SpnCtrl_AniSpeedPlayer, 1, wxALL, 5);


	VSB_Player->Add(HB_AniSpeedPlayer, 0, wxEXPAND, 5);

	SplitterAniSpeedGFXPlayer = new wxStaticLine(VSB_Player->GetStaticBox(), wxID_SPLITTERANISPEEDGFXPLAYER, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Player->Add(SplitterAniSpeedGFXPlayer, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_GFXPlayer;
	HB_GFXPlayer = new wxBoxSizer(wxHORIZONTAL);

	Txt_GFXPlayer = new wxStaticText(VSB_Player->GetStaticBox(), wxID_TXTGFXPLAYER, _("GFX ID:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_GFXPlayer->Wrap(-1);
	HB_GFXPlayer->Add(Txt_GFXPlayer, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	TxtCtrl_GFXPlayer = new wxTextCtrl(VSB_Player->GetStaticBox(), wxID_TXTCTRLGFXPLAYER, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER | wxTE_RICH | wxTE_RICH2);
	HB_GFXPlayer->Add(TxtCtrl_GFXPlayer, 1, wxALL, 5);


	VSB_Player->Add(HB_GFXPlayer, 0, wxEXPAND, 5);

	SplitterGFXTypePlayer = new wxStaticLine(VSB_Player->GetStaticBox(), wxID_SPLITTERGFXTYPEPLAYER, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Player->Add(SplitterGFXTypePlayer, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_ShotTypePlayer;
	HB_ShotTypePlayer = new wxBoxSizer(wxHORIZONTAL);

	Txt_ShotTypePlayer = new wxStaticText(VSB_Player->GetStaticBox(), wxID_TXTSHOTTYPEPLAYER, _("Typ střely:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ShotTypePlayer->Wrap(-1);
	HB_ShotTypePlayer->Add(Txt_ShotTypePlayer, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_ShotTypePlayer = new wxSpinCtrl(VSB_Player->GetStaticBox(), wxID_SPNCTRLSHOTTYPEPLAYER, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 2, 0);
	HB_ShotTypePlayer->Add(SpnCtrl_ShotTypePlayer, 1, wxALL, 5);


	VSB_Player->Add(HB_ShotTypePlayer, 0, wxEXPAND, 5);

	SplitterTypeSpeedKoefPlayer = new wxStaticLine(VSB_Player->GetStaticBox(), wxID_SPLITTERTYPESPEEDKOEFPLAYER, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Player->Add(SplitterTypeSpeedKoefPlayer, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_ShotSpeedKoefPlayer;
	HB_ShotSpeedKoefPlayer = new wxBoxSizer(wxHORIZONTAL);

	Txt_ShotTypeKoefPlayer = new wxStaticText(VSB_Player->GetStaticBox(), wxID_TXTSHOTTYPEKOEFPLAYER, _("Rychlost střely:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ShotTypeKoefPlayer->Wrap(-1);
	HB_ShotSpeedKoefPlayer->Add(Txt_ShotTypeKoefPlayer, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrlD_ShotSpeedKoefPlayer = new wxSpinCtrlDouble(VSB_Player->GetStaticBox(), wxID_SPNCTRLDSHOTSPEEDKOEFPLAYER, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 10, 0, 0.1);
	SpnCtrlD_ShotSpeedKoefPlayer->SetDigits(1);
	HB_ShotSpeedKoefPlayer->Add(SpnCtrlD_ShotSpeedKoefPlayer, 1, wxALL, 5);


	VSB_Player->Add(HB_ShotSpeedKoefPlayer, 0, wxEXPAND, 5);

	SplitterSpeedKoefRatePlayer = new wxStaticLine(VSB_Player->GetStaticBox(), wxID_SPLITTERSPEEDKOEFRATEPLAYER, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Player->Add(SplitterSpeedKoefRatePlayer, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_ShotRatePlayer;
	HB_ShotRatePlayer = new wxBoxSizer(wxHORIZONTAL);

	Txt_ShotRatePlayer = new wxStaticText(VSB_Player->GetStaticBox(), wxID_TXTSHOTRATEPLAYER, _("Kadence:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ShotRatePlayer->Wrap(-1);
	HB_ShotRatePlayer->Add(Txt_ShotRatePlayer, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	TxtCtrl_ShotRatePlayer = new wxTextCtrl(VSB_Player->GetStaticBox(), wxID_TXTCTRLSHOTRATEPLAYER, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER | wxTE_RICH | wxTE_RICH2);
	HB_ShotRatePlayer->Add(TxtCtrl_ShotRatePlayer, 1, wxALL, 5);


	VSB_Player->Add(HB_ShotRatePlayer, 0, wxEXPAND, 5);

	SplitterRateReturnPlayer = new wxStaticLine(VSB_Player->GetStaticBox(), wxID_SPLITTERRATERETURNPLAYER, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Player->Add(SplitterRateReturnPlayer, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_ShotReturnPlayer;
	HB_ShotReturnPlayer = new wxBoxSizer(wxHORIZONTAL);

	Txt_ShotReturnPlayer = new wxStaticText(VSB_Player->GetStaticBox(), wxID_TXTSHOTRETURNPLAYER, _("Zpětná střela:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ShotReturnPlayer->Wrap(-1);
	HB_ShotReturnPlayer->Add(Txt_ShotReturnPlayer, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_ShotReturnPlayer = new wxSpinCtrl(VSB_Player->GetStaticBox(), wxID_SPNCTRLSHOTRETURNPLAYER, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 1, 0);
	HB_ShotReturnPlayer->Add(SpnCtrl_ShotReturnPlayer, 1, wxALL, 5);


	VSB_Player->Add(HB_ShotReturnPlayer, 0, wxEXPAND, 5);

	SplitterReturnDestructPlayer = new wxStaticLine(VSB_Player->GetStaticBox(), wxID_SPLITTERRETURNDESTRUCTPLAYER, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Player->Add(SplitterReturnDestructPlayer, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_DestructPlayer;
	HB_DestructPlayer = new wxBoxSizer(wxHORIZONTAL);

	Txt_DestructPlayer = new wxStaticText(VSB_Player->GetStaticBox(), wxID_TXTDESCTRUCTPLAYER, _("Zničetelnost :"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_DestructPlayer->Wrap(-1);
	HB_DestructPlayer->Add(Txt_DestructPlayer, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_DesctructPlayer = new wxSpinCtrl(VSB_Player->GetStaticBox(), wxID_SPNCTRLDESTRUCTPLAYER, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 1, 0);
	HB_DestructPlayer->Add(SpnCtrl_DesctructPlayer, 1, wxALL, 5);


	VSB_Player->Add(HB_DestructPlayer, 0, wxEXPAND, 5);

	SplitterDestrucMovePlayer = new wxStaticLine(VSB_Player->GetStaticBox(), wxID_SPLITTERDESTRUCMOVEPLAYER, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Player->Add(SplitterDestrucMovePlayer, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_MoveStylePlayer;
	HB_MoveStylePlayer = new wxBoxSizer(wxHORIZONTAL);

	Txt_MoveStylePlayer = new wxStaticText(VSB_Player->GetStaticBox(), wxID_TXTMOVESTYLEPLAYER, _("Způsob pohybu:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_MoveStylePlayer->Wrap(-1);
	HB_MoveStylePlayer->Add(Txt_MoveStylePlayer, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_MoveStalyPlayer = new wxSpinCtrl(VSB_Player->GetStaticBox(), wxID_SPNCTRLMOVESTYLEPLAYER, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 2, 0);
	HB_MoveStylePlayer->Add(SpnCtrl_MoveStalyPlayer, 1, wxALL, 5);


	VSB_Player->Add(HB_MoveStylePlayer, 0, wxEXPAND, 5);

	SplitterMoveGFXPlayer = new wxStaticLine(VSB_Player->GetStaticBox(), wxID_SPLITTERMOVEGFXPLAYER, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Player->Add(SplitterMoveGFXPlayer, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_GFXDistPlayer;
	HB_GFXDistPlayer = new wxBoxSizer(wxHORIZONTAL);

	Txt_GFXDistPlayer = new wxStaticText(VSB_Player->GetStaticBox(), wxID_TXTGFXDISTPLAYER, _("GFX Dist:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_GFXDistPlayer->Wrap(-1);
	HB_GFXDistPlayer->Add(Txt_GFXDistPlayer, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_GFXDistPlayer = new wxSpinCtrl(VSB_Player->GetStaticBox(), wxID_SPNCTRLGFXDISTPLAYER, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 99, 0);
	HB_GFXDistPlayer->Add(SpnCtrl_GFXDistPlayer, 1, wxALL, 5);


	VSB_Player->Add(HB_GFXDistPlayer, 0, wxEXPAND, 5);

	SplitterGFXCollisionPlayer = new wxStaticLine(VSB_Player->GetStaticBox(), wxID_SPLITTERGFXCOLLISIONPLAYER, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Player->Add(SplitterGFXCollisionPlayer, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_CollisionPlayer;
	HB_CollisionPlayer = new wxBoxSizer(wxHORIZONTAL);

	Txt_CollisionPlayer = new wxStaticText(VSB_Player->GetStaticBox(), wxID_TXTCOLLISIONPLAYER, _("Kolize:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_CollisionPlayer->Wrap(-1);
	HB_CollisionPlayer->Add(Txt_CollisionPlayer, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	TxtCtrl_CollisionPlayer = new wxTextCtrl(VSB_Player->GetStaticBox(), wxID_TXTCTRLCOLLISIONPLAYER, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER | wxTE_RICH | wxTE_RICH2);
	HB_CollisionPlayer->Add(TxtCtrl_CollisionPlayer, 1, wxALL, 5);


	VSB_Player->Add(HB_CollisionPlayer, 0, wxEXPAND, 5);


	WP_Page2Panel->SetSizer(VSB_Player);
	WP_Page2Panel->Layout();
	VSB_Player->Fit(WP_Page2Panel);
	SB_ToolsNotebook->AddPage(WP_Page2Panel, _("a page"), false);
	WP_Page3Panel = new wxPanel(SB_ToolsNotebook, wxID_WPPAGE3PANEL, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxStaticBoxSizer* VSB_Entites;
	VSB_Entites = new wxStaticBoxSizer(new wxStaticBox(WP_Page3Panel, wxID_VSBENTITES, _("Entity")), wxVERTICAL);

	wxBoxSizer* HB_EntiteSelect;
	HB_EntiteSelect = new wxBoxSizer(wxHORIZONTAL);

	Txt_EntiteSelectEntite = new wxStaticText(VSB_Entites->GetStaticBox(), wxID_TXTENTITESELECT, _("Výběr entit:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_EntiteSelectEntite->Wrap(-1);
	HB_EntiteSelect->Add(Txt_EntiteSelectEntite, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxArrayString ChC_EntiteSelectChoices;
	ChC_EntiteSelect = new wxChoice(VSB_Entites->GetStaticBox(), wxID_CHCENTITESELECT, wxDefaultPosition, wxDefaultSize, ChC_EntiteSelectChoices, 0);
	ChC_EntiteSelect->SetSelection(0);
	HB_EntiteSelect->Add(ChC_EntiteSelect, 1, wxALL, 5);


	VSB_Entites->Add(HB_EntiteSelect, 0, wxEXPAND, 5);

	SplitterEntiteSelectSpeed = new wxStaticLine(VSB_Entites->GetStaticBox(), wxID_SPLITTERENTITESELECTSPEED, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Entites->Add(SplitterEntiteSelectSpeed, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_SpeedEntite;
	HB_SpeedEntite = new wxBoxSizer(wxHORIZONTAL);

	Txt_SpeedEntite = new wxStaticText(VSB_Entites->GetStaticBox(), wxID_TXTSPEEDENTITE, _("Rychlost:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_SpeedEntite->Wrap(-1);
	HB_SpeedEntite->Add(Txt_SpeedEntite, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrlD_SpeedEntite = new wxSpinCtrlDouble(VSB_Entites->GetStaticBox(), wxID_SPNCTRLDSPEEDENTITE, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 100, 0, 0.01);
	SpnCtrlD_SpeedEntite->SetDigits(2);
	HB_SpeedEntite->Add(SpnCtrlD_SpeedEntite, 1, wxALL, 5);


	VSB_Entites->Add(HB_SpeedEntite, 0, wxEXPAND, 5);

	SplitterSpeedAniSpeedEntite = new wxStaticLine(VSB_Entites->GetStaticBox(), wxID_SPLITTERSPEEDANISPEEDENTITE, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Entites->Add(SplitterSpeedAniSpeedEntite, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_AniSpeedEntite;
	HB_AniSpeedEntite = new wxBoxSizer(wxHORIZONTAL);

	Txt_AniSpeedEntite = new wxStaticText(VSB_Entites->GetStaticBox(), wxID_TXTANISPEEDENTITE, _("Rychlost animace:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_AniSpeedEntite->Wrap(-1);
	HB_AniSpeedEntite->Add(Txt_AniSpeedEntite, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_AniSpeedEntite = new wxSpinCtrl(VSB_Entites->GetStaticBox(), wxID_SPNCTRLANISPEEDENTITE, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 100, 0);
	HB_AniSpeedEntite->Add(SpnCtrl_AniSpeedEntite, 1, wxALL, 5);


	VSB_Entites->Add(HB_AniSpeedEntite, 0, wxEXPAND, 5);

	SplitterAniSpeedGFXEntite = new wxStaticLine(VSB_Entites->GetStaticBox(), wxID_SPLITTERANISPEEDGFXENTITE, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Entites->Add(SplitterAniSpeedGFXEntite, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_GFXEntite;
	HB_GFXEntite = new wxBoxSizer(wxHORIZONTAL);

	Txt_GFXEntite = new wxStaticText(VSB_Entites->GetStaticBox(), wxID_TXTGFXENTITE, _("GFX ID:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_GFXEntite->Wrap(-1);
	HB_GFXEntite->Add(Txt_GFXEntite, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	TxtCtrl_GFXEntite = new wxTextCtrl(VSB_Entites->GetStaticBox(), wxID_TXTCTRLGFXENTITE, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER | wxTE_RICH | wxTE_RICH2);
	HB_GFXEntite->Add(TxtCtrl_GFXEntite, 1, wxALL, 5);


	VSB_Entites->Add(HB_GFXEntite, 0, wxEXPAND, 5);

	SplitterGFXTypeEntite = new wxStaticLine(VSB_Entites->GetStaticBox(), wxID_SPLITTERGFXTYPEENTITE, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Entites->Add(SplitterGFXTypeEntite, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_ShotTypeEntite;
	HB_ShotTypeEntite = new wxBoxSizer(wxHORIZONTAL);

	Txt_ShotTypeEntite = new wxStaticText(VSB_Entites->GetStaticBox(), wxID_TXTSHOTTYPEENTITE, _("Typ střely:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ShotTypeEntite->Wrap(-1);
	HB_ShotTypeEntite->Add(Txt_ShotTypeEntite, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_ShotTypeEntite = new wxSpinCtrl(VSB_Entites->GetStaticBox(), wxID_SPNCTRLSHOTTYPEENTITE, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 2, 0);
	HB_ShotTypeEntite->Add(SpnCtrl_ShotTypeEntite, 1, wxALL, 5);


	VSB_Entites->Add(HB_ShotTypeEntite, 0, wxEXPAND, 5);

	SplitterTypeSpeedKoefEntite = new wxStaticLine(VSB_Entites->GetStaticBox(), wxID_SPLITTERTYPESPEEDKOEFENTITE, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Entites->Add(SplitterTypeSpeedKoefEntite, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_ShotSpeedKoefEntite;
	HB_ShotSpeedKoefEntite = new wxBoxSizer(wxHORIZONTAL);

	Txt_ShotTypeKoefEntite = new wxStaticText(VSB_Entites->GetStaticBox(), wxID_TXTSHOTTYPEKOEFENTITE, _("Rychlost střely:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ShotTypeKoefEntite->Wrap(-1);
	HB_ShotSpeedKoefEntite->Add(Txt_ShotTypeKoefEntite, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrlD_ShotSpeedKoefEntite = new wxSpinCtrlDouble(VSB_Entites->GetStaticBox(), wxID_SPNCTRLDSHOTSPEEDKOEFENTITE, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 10, 0, 0.1);
	SpnCtrlD_ShotSpeedKoefEntite->SetDigits(1);
	HB_ShotSpeedKoefEntite->Add(SpnCtrlD_ShotSpeedKoefEntite, 1, wxALL, 5);


	VSB_Entites->Add(HB_ShotSpeedKoefEntite, 0, wxEXPAND, 5);

	SplitterSpeedKoefRateEntite = new wxStaticLine(VSB_Entites->GetStaticBox(), wxID_SPLITTERSPEEDKOEFRATEENTITE, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Entites->Add(SplitterSpeedKoefRateEntite, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_ShotRateEntite;
	HB_ShotRateEntite = new wxBoxSizer(wxHORIZONTAL);

	Txt_ShotRateEntite = new wxStaticText(VSB_Entites->GetStaticBox(), wxID_TXTSHOTRATEENTITE, _("Kadence:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ShotRateEntite->Wrap(-1);
	HB_ShotRateEntite->Add(Txt_ShotRateEntite, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	TxtCtrl_ShotRateEntite = new wxTextCtrl(VSB_Entites->GetStaticBox(), wxID_TXTCTRLSHOTRATEENTITE, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER | wxTE_RICH | wxTE_RICH2);
	HB_ShotRateEntite->Add(TxtCtrl_ShotRateEntite, 1, wxALL, 5);


	VSB_Entites->Add(HB_ShotRateEntite, 0, wxEXPAND, 5);

	SplitterRateReturnEntite = new wxStaticLine(VSB_Entites->GetStaticBox(), wxID_SPLITTERRATERETURNENTITE, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Entites->Add(SplitterRateReturnEntite, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_ShotReturnEntite;
	HB_ShotReturnEntite = new wxBoxSizer(wxHORIZONTAL);

	Txt_ShotReturnEntite = new wxStaticText(VSB_Entites->GetStaticBox(), wxID_TXTSHOTRETURNENTITE, _("Zpětná střela:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ShotReturnEntite->Wrap(-1);
	HB_ShotReturnEntite->Add(Txt_ShotReturnEntite, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_ShotReturnEntite = new wxSpinCtrl(VSB_Entites->GetStaticBox(), wxID_SPNCTRLSHOTRETURNENTITE, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 1, 0);
	HB_ShotReturnEntite->Add(SpnCtrl_ShotReturnEntite, 1, wxALL, 5);


	VSB_Entites->Add(HB_ShotReturnEntite, 0, wxEXPAND, 5);

	SplitterReturnDestructEntite = new wxStaticLine(VSB_Entites->GetStaticBox(), wxID_SPLITTERRETURNDESTRUCTENTITE, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Entites->Add(SplitterReturnDestructEntite, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_DestructEntite;
	HB_DestructEntite = new wxBoxSizer(wxHORIZONTAL);

	Txt_DestructEntite = new wxStaticText(VSB_Entites->GetStaticBox(), wxID_TXTDESCTRUCTENTITE, _("Zničetelnost :"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_DestructEntite->Wrap(-1);
	HB_DestructEntite->Add(Txt_DestructEntite, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_DesctructEntite = new wxSpinCtrl(VSB_Entites->GetStaticBox(), wxID_SPNCTRLDESTRUCTENTITE, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 1, 0);
	HB_DestructEntite->Add(SpnCtrl_DesctructEntite, 1, wxALL, 5);


	VSB_Entites->Add(HB_DestructEntite, 0, wxEXPAND, 5);

	SplitterDestrucMoveEntite = new wxStaticLine(VSB_Entites->GetStaticBox(), wxID_SPLITTERDESTRUCMOVEENTITE, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Entites->Add(SplitterDestrucMoveEntite, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_MoveStyleEntite;
	HB_MoveStyleEntite = new wxBoxSizer(wxHORIZONTAL);

	Txt_MoveStyleEntite = new wxStaticText(VSB_Entites->GetStaticBox(), wxID_TXTMOVESTYLEENTITE, _("Způsob pohybu:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_MoveStyleEntite->Wrap(-1);
	HB_MoveStyleEntite->Add(Txt_MoveStyleEntite, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_MoveStalyEntite = new wxSpinCtrl(VSB_Entites->GetStaticBox(), wxID_SPNCTRLMOVESTYLEENTITE, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 2, 0);
	HB_MoveStyleEntite->Add(SpnCtrl_MoveStalyEntite, 1, wxALL, 5);


	VSB_Entites->Add(HB_MoveStyleEntite, 0, wxEXPAND, 5);

	SplitterMoveGFXEntite = new wxStaticLine(VSB_Entites->GetStaticBox(), wxID_SPLITTERMOVEGFXENTITE, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Entites->Add(SplitterMoveGFXEntite, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_GFXDistEntite;
	HB_GFXDistEntite = new wxBoxSizer(wxHORIZONTAL);

	Txt_GFXDistEntite = new wxStaticText(VSB_Entites->GetStaticBox(), wxID_TXTGFXDISTENTITE, _("GFX Dist:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_GFXDistEntite->Wrap(-1);
	HB_GFXDistEntite->Add(Txt_GFXDistEntite, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_GFXDistEntite = new wxSpinCtrl(VSB_Entites->GetStaticBox(), wxID_SPNCTRLGFXDISTENTITE, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 99, 0);
	HB_GFXDistEntite->Add(SpnCtrl_GFXDistEntite, 1, wxALL, 5);


	VSB_Entites->Add(HB_GFXDistEntite, 0, wxEXPAND, 5);

	SplitterGFXPointCollisionEntite = new wxStaticLine(VSB_Entites->GetStaticBox(), wxID_SPLITTERGFXCOLLISIONENTITE, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Entites->Add(SplitterGFXPointCollisionEntite, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_CollisionEntite;
	HB_CollisionEntite = new wxBoxSizer(wxHORIZONTAL);

	Txt_CollisionEntite = new wxStaticText(VSB_Entites->GetStaticBox(), wxID_TXTCOLLISIONENTITE, _("Kolize:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_CollisionEntite->Wrap(-1);
	HB_CollisionEntite->Add(Txt_CollisionEntite, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	TxtCtrl_CollisionEntite = new wxTextCtrl(VSB_Entites->GetStaticBox(), wxID_TXTCTRLCOLLISIONENTITE, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER | wxTE_RICH | wxTE_RICH2);
	HB_CollisionEntite->Add(TxtCtrl_CollisionEntite, 1, wxALL, 5);


	VSB_Entites->Add(HB_CollisionEntite, 0, wxEXPAND, 5);


	WP_Page3Panel->SetSizer(VSB_Entites);
	WP_Page3Panel->Layout();
	VSB_Entites->Fit(WP_Page3Panel);
	SB_ToolsNotebook->AddPage(WP_Page3Panel, _("a page"), false);
	WP_Page4Panel = new wxPanel(SB_ToolsNotebook, wxID_WPPAGE4PANEL, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxStaticBoxSizer* VSB_PwrUp;
	VSB_PwrUp = new wxStaticBoxSizer(new wxStaticBox(WP_Page4Panel, wxID_VSBPWRUP, _("PowerUp")), wxVERTICAL);

	wxBoxSizer* HB_PwrUpSelect;
	HB_PwrUpSelect = new wxBoxSizer(wxHORIZONTAL);

	Txt_PrwUpSelect = new wxStaticText(VSB_PwrUp->GetStaticBox(), wxID_TXTPRWUPSELECT, _("Výběr PowerUpu:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_PrwUpSelect->Wrap(-1);
	HB_PwrUpSelect->Add(Txt_PrwUpSelect, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxArrayString ChC_PowerUpSelectChoices;
	ChC_PowerUpSelect = new wxChoice(VSB_PwrUp->GetStaticBox(), wxID_CHCPOWERUPSELECT, wxDefaultPosition, wxDefaultSize, ChC_PowerUpSelectChoices, 0);
	ChC_PowerUpSelect->SetSelection(0);
	HB_PwrUpSelect->Add(ChC_PowerUpSelect, 1, wxALL, 5);


	VSB_PwrUp->Add(HB_PwrUpSelect, 0, wxEXPAND, 5);

	SplitterPrwUpSelectSpeed = new wxStaticLine(VSB_PwrUp->GetStaticBox(), wxID_SPLITTERPWRUPSELECTSPEED, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_PwrUp->Add(SplitterPrwUpSelectSpeed, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_SpeedPwrUp;
	HB_SpeedPwrUp = new wxBoxSizer(wxHORIZONTAL);

	Txt_SpeedPwrUp = new wxStaticText(VSB_PwrUp->GetStaticBox(), wxID_TXTSPEEDPWRUP, _("Rychlost:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_SpeedPwrUp->Wrap(-1);
	HB_SpeedPwrUp->Add(Txt_SpeedPwrUp, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrlD_SpeedPwrUp = new wxSpinCtrlDouble(VSB_PwrUp->GetStaticBox(), wxID_SPNCTRLDSPEEDPWRUP, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 100, 0, 0.01);
	SpnCtrlD_SpeedPwrUp->SetDigits(2);
	HB_SpeedPwrUp->Add(SpnCtrlD_SpeedPwrUp, 1, wxALL, 5);


	VSB_PwrUp->Add(HB_SpeedPwrUp, 0, wxEXPAND, 5);

	SplitterSpeedAniSpeedPwrUp = new wxStaticLine(VSB_PwrUp->GetStaticBox(), wxID_SPLITTERSPEEDANISPEEDPWRUP, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_PwrUp->Add(SplitterSpeedAniSpeedPwrUp, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_AniSpeedPwrUp;
	HB_AniSpeedPwrUp = new wxBoxSizer(wxHORIZONTAL);

	Txt_AniSpeedPwrUp = new wxStaticText(VSB_PwrUp->GetStaticBox(), wxID_TXTANISPEEDPWRUP, _("Rychlost animace:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_AniSpeedPwrUp->Wrap(-1);
	HB_AniSpeedPwrUp->Add(Txt_AniSpeedPwrUp, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_AniSpeedPwrUp = new wxSpinCtrl(VSB_PwrUp->GetStaticBox(), wxID_SPNCTRLANISPEEDPWRUP, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 100, 0);
	HB_AniSpeedPwrUp->Add(SpnCtrl_AniSpeedPwrUp, 1, wxALL, 5);


	VSB_PwrUp->Add(HB_AniSpeedPwrUp, 0, wxEXPAND, 5);

	SplitterAniSpeedGFXPwrUp = new wxStaticLine(VSB_PwrUp->GetStaticBox(), wxID_SPLITTERANISPEEDGFXPWRUP, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_PwrUp->Add(SplitterAniSpeedGFXPwrUp, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_GFXPwrUp;
	HB_GFXPwrUp = new wxBoxSizer(wxHORIZONTAL);

	Txt_GFXPwrUp = new wxStaticText(VSB_PwrUp->GetStaticBox(), wxID_TXTGFXPwrUp, _("GFX ID:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_GFXPwrUp->Wrap(-1);
	HB_GFXPwrUp->Add(Txt_GFXPwrUp, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	TxtCtrl_GFXPwrUp = new wxTextCtrl(VSB_PwrUp->GetStaticBox(), wxID_TXTCTRLGFXPWRUP, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER | wxTE_RICH | wxTE_RICH2);
	HB_GFXPwrUp->Add(TxtCtrl_GFXPwrUp, 1, wxALL, 5);


	VSB_PwrUp->Add(HB_GFXPwrUp, 0, wxEXPAND, 5);

	SplitterGFXTypePwrUp = new wxStaticLine(VSB_PwrUp->GetStaticBox(), wxID_SPLITTERGFXTYPEPWRUP, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_PwrUp->Add(SplitterGFXTypePwrUp, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_ShotTypePwrUp;
	HB_ShotTypePwrUp = new wxBoxSizer(wxHORIZONTAL);

	Txt_ShotTypePwrUp = new wxStaticText(VSB_PwrUp->GetStaticBox(), wxID_TXTSHOTTYPEPWRUP, _("Typ střely:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ShotTypePwrUp->Wrap(-1);
	HB_ShotTypePwrUp->Add(Txt_ShotTypePwrUp, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_ShotTypePwrUp = new wxSpinCtrl(VSB_PwrUp->GetStaticBox(), wxID_SPNCTRLSHOTTYPEPWRUP, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 2, 0);
	HB_ShotTypePwrUp->Add(SpnCtrl_ShotTypePwrUp, 1, wxALL, 5);


	VSB_PwrUp->Add(HB_ShotTypePwrUp, 0, wxEXPAND, 5);

	SplitterTypeSpeedKoefPwrUp = new wxStaticLine(VSB_PwrUp->GetStaticBox(), wxID_SPLITTERTYPESPEEDKOEFPWRUP, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_PwrUp->Add(SplitterTypeSpeedKoefPwrUp, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_ShotSpeedKoefPwrUp;
	HB_ShotSpeedKoefPwrUp = new wxBoxSizer(wxHORIZONTAL);

	Txt_ShotTypeKoefPwrUp = new wxStaticText(VSB_PwrUp->GetStaticBox(), wxID_TXTSHOTTYPEKOEFPWRUP, _("Rychlost střely:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ShotTypeKoefPwrUp->Wrap(-1);
	HB_ShotSpeedKoefPwrUp->Add(Txt_ShotTypeKoefPwrUp, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrlD_ShotSpeedKoefPwrUp = new wxSpinCtrlDouble(VSB_PwrUp->GetStaticBox(), wxID_SPNCTRLDSHOTSPEEDKOEFPWRUP, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 10, 0, 0.1);
	SpnCtrlD_ShotSpeedKoefPwrUp->SetDigits(1);
	HB_ShotSpeedKoefPwrUp->Add(SpnCtrlD_ShotSpeedKoefPwrUp, 1, wxALL, 5);


	VSB_PwrUp->Add(HB_ShotSpeedKoefPwrUp, 0, wxEXPAND, 5);

	SplitterSpeedKoefRatePwrUp = new wxStaticLine(VSB_PwrUp->GetStaticBox(), wxID_SPLITTERSPEEDKOEFRATEPWRUP, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_PwrUp->Add(SplitterSpeedKoefRatePwrUp, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_ShotRatePwrUp;
	HB_ShotRatePwrUp = new wxBoxSizer(wxHORIZONTAL);

	Txt_ShotRatePwrUp = new wxStaticText(VSB_PwrUp->GetStaticBox(), wxID_TXTSHOTRATEPWRUP, _("Kadence:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ShotRatePwrUp->Wrap(-1);
	HB_ShotRatePwrUp->Add(Txt_ShotRatePwrUp, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	TxtCtrl_ShotRatePwrUp = new wxTextCtrl(VSB_PwrUp->GetStaticBox(), wxID_TXTCTRLSHOTRATEPWRUP, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER | wxTE_RICH | wxTE_RICH2);
	HB_ShotRatePwrUp->Add(TxtCtrl_ShotRatePwrUp, 1, wxALL, 5);


	VSB_PwrUp->Add(HB_ShotRatePwrUp, 0, wxEXPAND, 5);

	SplitterRateReturnPwrUp = new wxStaticLine(VSB_PwrUp->GetStaticBox(), wxID_SPLITTERRATERETURNPWRUP, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_PwrUp->Add(SplitterRateReturnPwrUp, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_ShotReturnPwrUp;
	HB_ShotReturnPwrUp = new wxBoxSizer(wxHORIZONTAL);

	Txt_ShotReturnPwrUp = new wxStaticText(VSB_PwrUp->GetStaticBox(), wxID_TXTSHOTRETURNPWRUP, _("Zpětná střela:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ShotReturnPwrUp->Wrap(-1);
	HB_ShotReturnPwrUp->Add(Txt_ShotReturnPwrUp, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_ShotReturnPwrUp = new wxSpinCtrl(VSB_PwrUp->GetStaticBox(), wxID_SPNCTRLSHOTRETURNPWRUP, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 1, 0);
	HB_ShotReturnPwrUp->Add(SpnCtrl_ShotReturnPwrUp, 1, wxALL, 5);


	VSB_PwrUp->Add(HB_ShotReturnPwrUp, 0, wxEXPAND, 5);

	SplitterReturnDestructPwrUp = new wxStaticLine(VSB_PwrUp->GetStaticBox(), wxID_SPLITTERRETURNDESTRUCTPWRUP, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_PwrUp->Add(SplitterReturnDestructPwrUp, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_DestructPwrUp;
	HB_DestructPwrUp = new wxBoxSizer(wxHORIZONTAL);

	Txt_DestructPwrUp = new wxStaticText(VSB_PwrUp->GetStaticBox(), wxID_TXTDESCTRUCTPWRUP, _("Zničetelnost :"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_DestructPwrUp->Wrap(-1);
	HB_DestructPwrUp->Add(Txt_DestructPwrUp, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_DesctructPwrUp = new wxSpinCtrl(VSB_PwrUp->GetStaticBox(), wxID_SPNCTRLDESTRUCTPWRUP, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 1, 0);
	HB_DestructPwrUp->Add(SpnCtrl_DesctructPwrUp, 1, wxALL, 5);


	VSB_PwrUp->Add(HB_DestructPwrUp, 0, wxEXPAND, 5);

	SplitterDestrucMovePwrUp = new wxStaticLine(VSB_PwrUp->GetStaticBox(), wxID_SPLITTERDESTRUCMOVEPWRUP, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_PwrUp->Add(SplitterDestrucMovePwrUp, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_MoveStylePwrUp;
	HB_MoveStylePwrUp = new wxBoxSizer(wxHORIZONTAL);

	Txt_MoveStylePwrUp = new wxStaticText(VSB_PwrUp->GetStaticBox(), wxID_TXTMOVESTYLEPWRUP, _("Způsob pohybu:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_MoveStylePwrUp->Wrap(-1);
	HB_MoveStylePwrUp->Add(Txt_MoveStylePwrUp, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_MoveStalyPwrUp = new wxSpinCtrl(VSB_PwrUp->GetStaticBox(), wxID_SPNCTRLMOVESTYLEPWRUP, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 2, 0);
	HB_MoveStylePwrUp->Add(SpnCtrl_MoveStalyPwrUp, 1, wxALL, 5);


	VSB_PwrUp->Add(HB_MoveStylePwrUp, 0, wxEXPAND, 5);

	SplitterMoveGFXPwrUp = new wxStaticLine(VSB_PwrUp->GetStaticBox(), wxID_SPLITTERMOVEGFXPWRUP, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_PwrUp->Add(SplitterMoveGFXPwrUp, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_GFXDistPwrUp;
	HB_GFXDistPwrUp = new wxBoxSizer(wxHORIZONTAL);

	Txt_GFXDistPwrUp = new wxStaticText(VSB_PwrUp->GetStaticBox(), wxID_TXTGFXDISTPWRUP, _("GFX Dist:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_GFXDistPwrUp->Wrap(-1);
	HB_GFXDistPwrUp->Add(Txt_GFXDistPwrUp, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_GFXDistPwrUp = new wxSpinCtrl(VSB_PwrUp->GetStaticBox(), wxID_SPNCTRLGFXDISTPWRUP, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 99, 0);
	HB_GFXDistPwrUp->Add(SpnCtrl_GFXDistPwrUp, 1, wxALL, 5);


	VSB_PwrUp->Add(HB_GFXDistPwrUp, 0, wxEXPAND, 5);

	SplitterGFXCollisionPwrUp = new wxStaticLine(VSB_PwrUp->GetStaticBox(), wxID_SPLITTERGFXCOLLISIONPWRUP, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_PwrUp->Add(SplitterGFXCollisionPwrUp, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_CollisionPwrUp;
	HB_CollisionPwrUp = new wxBoxSizer(wxHORIZONTAL);

	Txt_CollisionPwrUp = new wxStaticText(VSB_PwrUp->GetStaticBox(), wxID_TXTCOLLISIONPWRUP, _("Kolize:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_CollisionPwrUp->Wrap(-1);
	HB_CollisionPwrUp->Add(Txt_CollisionPwrUp, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	TxtCtrl_CollisionPwrUp = new wxTextCtrl(VSB_PwrUp->GetStaticBox(), wxID_TXTCTRLCOLLISIONPWRUP, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER | wxTE_RICH | wxTE_RICH2);
	HB_CollisionPwrUp->Add(TxtCtrl_CollisionPwrUp, 1, wxALL, 5);


	VSB_PwrUp->Add(HB_CollisionPwrUp, 0, wxEXPAND, 5);

	SplitterPointColColPwrUp = new wxStaticLine(VSB_PwrUp->GetStaticBox(), wxID_SPLITTERPOINTCOLCOLPWRUP, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_PwrUp->Add(SplitterPointColColPwrUp, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_PointColPwrUp;
	HB_PointColPwrUp = new wxBoxSizer(wxHORIZONTAL);

	Txt_PointColPwrUp = new wxStaticText(VSB_PwrUp->GetStaticBox(), wxID_TXTPOINTCOLPWRUP, _("Bodová kolize:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_PointColPwrUp->Wrap(-1);
	HB_PointColPwrUp->Add(Txt_PointColPwrUp, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_PointColPwrUp = new wxSpinCtrl(VSB_PwrUp->GetStaticBox(), wxID_SPNCTRLPOINTCOLPWRUP, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 1, 0);
	HB_PointColPwrUp->Add(SpnCtrl_PointColPwrUp, 1, wxALL, 5);


	VSB_PwrUp->Add(HB_PointColPwrUp, 0, wxEXPAND, 5);

	SplitterPointColGFXRndPwrUp = new wxStaticLine(VSB_PwrUp->GetStaticBox(), wxID_SPLITTERPOINTCOLGFXRNDPWRUP, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_PwrUp->Add(SplitterPointColGFXRndPwrUp, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_GFXRndPwrUp;
	HB_GFXRndPwrUp = new wxBoxSizer(wxHORIZONTAL);

	Txt_GFXRndPwrUp = new wxStaticText(VSB_PwrUp->GetStaticBox(), wxID_TXTGFXRNDPWRUP, _("Náhodné GFX:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_GFXRndPwrUp->Wrap(-1);
	HB_GFXRndPwrUp->Add(Txt_GFXRndPwrUp, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_GFXRndPwrUp = new wxSpinCtrl(VSB_PwrUp->GetStaticBox(), wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 1, 0);
	HB_GFXRndPwrUp->Add(SpnCtrl_GFXRndPwrUp, 1, wxALL, 5);


	VSB_PwrUp->Add(HB_GFXRndPwrUp, 0, wxEXPAND, 5);


	WP_Page4Panel->SetSizer(VSB_PwrUp);
	WP_Page4Panel->Layout();
	VSB_PwrUp->Fit(WP_Page4Panel);
	SB_ToolsNotebook->AddPage(WP_Page4Panel, _("a page"), false);
	WP_Page5Panel = new wxPanel(SB_ToolsNotebook, wxID_WPPAGE5PANEL, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxStaticBoxSizer* VSB_Enemies;
	VSB_Enemies = new wxStaticBoxSizer(new wxStaticBox(WP_Page5Panel, wxID_VSBENEMIES, _("Nepřátelé")), wxVERTICAL);

	wxBoxSizer* HB_EnemiesSelect;
	HB_EnemiesSelect = new wxBoxSizer(wxHORIZONTAL);

	Txt_EnemiesSelect = new wxStaticText(VSB_Enemies->GetStaticBox(), wxID_TXTENEMIESSELECT, _("Výběr nepřítele:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_EnemiesSelect->Wrap(-1);
	HB_EnemiesSelect->Add(Txt_EnemiesSelect, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxArrayString ChC_EnemieSelectChoices;
	ChC_EnemieSelect = new wxChoice(VSB_Enemies->GetStaticBox(), wxID_CHCENEMIESELECT, wxDefaultPosition, wxDefaultSize, ChC_EnemieSelectChoices, 0);
	ChC_EnemieSelect->SetSelection(0);
	HB_EnemiesSelect->Add(ChC_EnemieSelect, 1, wxALL, 5);


	VSB_Enemies->Add(HB_EnemiesSelect, 0, wxEXPAND, 5);

	SplitterEnemiesSelectSpeed = new wxStaticLine(VSB_Enemies->GetStaticBox(), wxID_SPLITTERENEIESSELECTSPEED, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Enemies->Add(SplitterEnemiesSelectSpeed, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_SpeedEnemies;
	HB_SpeedEnemies = new wxBoxSizer(wxHORIZONTAL);

	Txt_SpeedEnemies = new wxStaticText(VSB_Enemies->GetStaticBox(), wxID_TXTSPEEDENEMIES, _("Rychlost:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_SpeedEnemies->Wrap(-1);
	HB_SpeedEnemies->Add(Txt_SpeedEnemies, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrlD_SpeedEnemies = new wxSpinCtrlDouble(VSB_Enemies->GetStaticBox(), wxID_SPNCTRLDSPEEDENEMIES, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 100, 0, 0.01);
	SpnCtrlD_SpeedEnemies->SetDigits(2);
	HB_SpeedEnemies->Add(SpnCtrlD_SpeedEnemies, 1, wxALL, 5);


	VSB_Enemies->Add(HB_SpeedEnemies, 0, wxEXPAND, 5);

	SplitterSpeedAniSpeedEnemies = new wxStaticLine(VSB_Enemies->GetStaticBox(), wxID_SPLITTERSPEEDANISPEEDENEMIES, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Enemies->Add(SplitterSpeedAniSpeedEnemies, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_AniSpeedEnemies;
	HB_AniSpeedEnemies = new wxBoxSizer(wxHORIZONTAL);

	Txt_AniSpeedEnemies = new wxStaticText(VSB_Enemies->GetStaticBox(), wxID_TXTANISPEEDENEMIES, _("Rychlost animace:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_AniSpeedEnemies->Wrap(-1);
	HB_AniSpeedEnemies->Add(Txt_AniSpeedEnemies, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_AniSpeedEnemies = new wxSpinCtrl(VSB_Enemies->GetStaticBox(), wxID_SPNCTRLANISPEEDENEMIES, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 100, 0);
	HB_AniSpeedEnemies->Add(SpnCtrl_AniSpeedEnemies, 1, wxALL, 5);


	VSB_Enemies->Add(HB_AniSpeedEnemies, 0, wxEXPAND, 5);

	SplitterAniSpeedTypeEnemies = new wxStaticLine(VSB_Enemies->GetStaticBox(), wxID_SPLITTERANISPEEDTYPEENEMIES, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Enemies->Add(SplitterAniSpeedTypeEnemies, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_ShotTypeEnemies;
	HB_ShotTypeEnemies = new wxBoxSizer(wxHORIZONTAL);

	Txt_ShotTypeEnemies = new wxStaticText(VSB_Enemies->GetStaticBox(), wxID_TXTSHOTTYPEENEMIES, _("Typ střely:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ShotTypeEnemies->Wrap(-1);
	HB_ShotTypeEnemies->Add(Txt_ShotTypeEnemies, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_ShotTypeEnemies = new wxSpinCtrl(VSB_Enemies->GetStaticBox(), wxID_SPNCTRLSHOTTYPEENEMIES, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 2, 0);
	HB_ShotTypeEnemies->Add(SpnCtrl_ShotTypeEnemies, 1, wxALL, 5);


	VSB_Enemies->Add(HB_ShotTypeEnemies, 0, wxEXPAND, 5);

	SplitterTypeSpeedKoefEnemies = new wxStaticLine(VSB_Enemies->GetStaticBox(), wxID_SPLITTERTYPESPEEDKOEFENEMIES, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Enemies->Add(SplitterTypeSpeedKoefEnemies, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_ShotSpeedKoefEnemies;
	HB_ShotSpeedKoefEnemies = new wxBoxSizer(wxHORIZONTAL);

	Txt_ShotTypeKoefEnemies = new wxStaticText(VSB_Enemies->GetStaticBox(), wxID_TXTSHOTTYPEKOEFENEMIES, _("Rychlost střely:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ShotTypeKoefEnemies->Wrap(-1);
	HB_ShotSpeedKoefEnemies->Add(Txt_ShotTypeKoefEnemies, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrlD_ShotSpeedKoefEnemies = new wxSpinCtrlDouble(VSB_Enemies->GetStaticBox(), wxID_SPNCTRLDSHOTSPEEDKOEFENEMIES, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 10, 0, 0.1);
	SpnCtrlD_ShotSpeedKoefEnemies->SetDigits(1);
	HB_ShotSpeedKoefEnemies->Add(SpnCtrlD_ShotSpeedKoefEnemies, 1, wxALL, 5);


	VSB_Enemies->Add(HB_ShotSpeedKoefEnemies, 0, wxEXPAND, 5);

	SplitterSpeedKoefRateEnemies = new wxStaticLine(VSB_Enemies->GetStaticBox(), wxID_SPLITTERSPEEDKOEFRATEENEMIES, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Enemies->Add(SplitterSpeedKoefRateEnemies, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_ShotRateEnemies;
	HB_ShotRateEnemies = new wxBoxSizer(wxHORIZONTAL);

	Txt_ShotRateEnemies = new wxStaticText(VSB_Enemies->GetStaticBox(), wxID_TXTSHOTRATEENEMIES, _("Kadence:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ShotRateEnemies->Wrap(-1);
	HB_ShotRateEnemies->Add(Txt_ShotRateEnemies, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	TxtCtrl_ShotRateEnemies = new wxTextCtrl(VSB_Enemies->GetStaticBox(), wxID_TXTCTRLSHOTRATEENEMIES, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER | wxTE_RICH | wxTE_RICH2);
	HB_ShotRateEnemies->Add(TxtCtrl_ShotRateEnemies, 1, wxALL, 5);


	VSB_Enemies->Add(HB_ShotRateEnemies, 0, wxEXPAND, 5);

	SplitterRateReturnEnemies = new wxStaticLine(VSB_Enemies->GetStaticBox(), wxID_SPLITTERRATERETURNENEMIES, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Enemies->Add(SplitterRateReturnEnemies, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_ShotReturnEnemies;
	HB_ShotReturnEnemies = new wxBoxSizer(wxHORIZONTAL);

	Txt_ShotReturnEnemies = new wxStaticText(VSB_Enemies->GetStaticBox(), wxID_TXTSHOTRETURNENEMIES, _("Zpětná střela:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ShotReturnEnemies->Wrap(-1);
	HB_ShotReturnEnemies->Add(Txt_ShotReturnEnemies, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_ShotReturnEnemies = new wxSpinCtrl(VSB_Enemies->GetStaticBox(), wxID_SPNCTRLSHOTRETURNENEMIES, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 1, 0);
	HB_ShotReturnEnemies->Add(SpnCtrl_ShotReturnEnemies, 1, wxALL, 5);


	VSB_Enemies->Add(HB_ShotReturnEnemies, 0, wxEXPAND, 5);

	SplitterReturnDestructEnemies = new wxStaticLine(VSB_Enemies->GetStaticBox(), wxID_SPLITTERRETURNDESTRUCTENEMIES, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Enemies->Add(SplitterReturnDestructEnemies, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_DestructEnemies;
	HB_DestructEnemies = new wxBoxSizer(wxHORIZONTAL);

	Txt_DestructEnemies = new wxStaticText(VSB_Enemies->GetStaticBox(), wxID_TXTDESCTRUCTENEMIES, _("Zničetelnost :"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_DestructEnemies->Wrap(-1);
	HB_DestructEnemies->Add(Txt_DestructEnemies, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_DesctructEnemies = new wxSpinCtrl(VSB_Enemies->GetStaticBox(), wxID_SPNCTRLDESTRUCTENEMIES, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 1, 0);
	HB_DestructEnemies->Add(SpnCtrl_DesctructEnemies, 1, wxALL, 5);


	VSB_Enemies->Add(HB_DestructEnemies, 0, wxEXPAND, 5);

	SplitterDestrucMineRateEnemies = new wxStaticLine(VSB_Enemies->GetStaticBox(), wxID_SPLITTERDESTRUCMINERATEENEMIES, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Enemies->Add(SplitterDestrucMineRateEnemies, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_MineRateEnemies;
	HB_MineRateEnemies = new wxBoxSizer(wxHORIZONTAL);

	Txt_MineRateEnemies = new wxStaticText(VSB_Enemies->GetStaticBox(), wxID_TXTMINERATEENEMIES, _("Kadence min:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_MineRateEnemies->Wrap(-1);
	HB_MineRateEnemies->Add(Txt_MineRateEnemies, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	TxtCtrl_MineRateEnemies = new wxTextCtrl(VSB_Enemies->GetStaticBox(), wxID_TXTCTRLMINERATEENEMIES, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER | wxTE_RICH | wxTE_RICH2);
	HB_MineRateEnemies->Add(TxtCtrl_MineRateEnemies, 1, wxALL, 5);


	VSB_Enemies->Add(HB_MineRateEnemies, 0, wxEXPAND, 5);

	SplitterMineRateMoveEnemies = new wxStaticLine(VSB_Enemies->GetStaticBox(), wxID_SPLITTERMINERATEMOVEENEMIES, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Enemies->Add(SplitterMineRateMoveEnemies, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_MoveStyleEnemies;
	HB_MoveStyleEnemies = new wxBoxSizer(wxHORIZONTAL);

	Txt_MoveStyleEnemies = new wxStaticText(VSB_Enemies->GetStaticBox(), wxID_TXTMOVESTYLEENEMIES, _("Způsob pohybu:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_MoveStyleEnemies->Wrap(-1);
	HB_MoveStyleEnemies->Add(Txt_MoveStyleEnemies, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_MoveStalyEnemies = new wxSpinCtrl(VSB_Enemies->GetStaticBox(), wxID_SPNCTRLMOVESTYLEENEMIES, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 2, 0);
	HB_MoveStyleEnemies->Add(SpnCtrl_MoveStalyEnemies, 1, wxALL, 5);


	VSB_Enemies->Add(HB_MoveStyleEnemies, 0, wxEXPAND, 5);

	SplitterMoveGFXEnemies = new wxStaticLine(VSB_Enemies->GetStaticBox(), wxID_SPLITTERMOVEGFXENEMIES, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Enemies->Add(SplitterMoveGFXEnemies, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_MoveDirChangeEnemies;
	HB_MoveDirChangeEnemies = new wxBoxSizer(wxHORIZONTAL);

	Txt_MoveDirChangeEnemies = new wxStaticText(VSB_Enemies->GetStaticBox(), wxID_TXTMOVEDIRCHANGEENEMIES, _("Změna směru:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_MoveDirChangeEnemies->Wrap(-1);
	HB_MoveDirChangeEnemies->Add(Txt_MoveDirChangeEnemies, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	TxtCtrl_MoveDirChangeEnemies = new wxTextCtrl(VSB_Enemies->GetStaticBox(), wxID_TXTCTRLMOVEDIRCHANGEENEMIES, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER | wxTE_RICH | wxTE_RICH2);
	HB_MoveDirChangeEnemies->Add(TxtCtrl_MoveDirChangeEnemies, 1, wxALL, 5);


	VSB_Enemies->Add(HB_MoveDirChangeEnemies, 0, wxEXPAND, 5);

	SplitterMoveDirChangeSpeedEnemies = new wxStaticLine(VSB_Enemies->GetStaticBox(), wxID_SPLITTERMOVEDIRCHANGESPEEDENEMIES, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Enemies->Add(SplitterMoveDirChangeSpeedEnemies, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_MoveDirChangeSpeedEnemies;
	HB_MoveDirChangeSpeedEnemies = new wxBoxSizer(wxHORIZONTAL);

	Txt_MoveDirChangeSpeedEnemies = new wxStaticText(VSB_Enemies->GetStaticBox(), wxID_TXTMOVEDIRCHANGESPEEDENEMIES, _("Rychlost změny směru:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_MoveDirChangeSpeedEnemies->Wrap(-1);
	HB_MoveDirChangeSpeedEnemies->Add(Txt_MoveDirChangeSpeedEnemies, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	TxtCtrl_MoveDirChangeSpeedEnemies = new wxTextCtrl(VSB_Enemies->GetStaticBox(), wxID_TXTCTRLMOVEDIRCHANGESPEEDENEMIES, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER | wxTE_RICH | wxTE_RICH2);
	HB_MoveDirChangeSpeedEnemies->Add(TxtCtrl_MoveDirChangeSpeedEnemies, 1, wxALL, 5);


	VSB_Enemies->Add(HB_MoveDirChangeSpeedEnemies, 0, wxEXPAND, 5);

	SplitterMoveDirChangeGFXEnemies = new wxStaticLine(VSB_Enemies->GetStaticBox(), wxID_SPLITTERMOVEDIRCHANGEGFXENEMIES, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Enemies->Add(SplitterMoveDirChangeGFXEnemies, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_GFXEnemies;
	HB_GFXEnemies = new wxBoxSizer(wxHORIZONTAL);

	Txt_GFXEnemies = new wxStaticText(VSB_Enemies->GetStaticBox(), wxID_TXTGFXENEMIES, _("GFX ID:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_GFXEnemies->Wrap(-1);
	HB_GFXEnemies->Add(Txt_GFXEnemies, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	TxtCtrl_GFXEnemies = new wxTextCtrl(VSB_Enemies->GetStaticBox(), wxID_TXTCTRLGFXENEMIES, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER | wxTE_RICH | wxTE_RICH2);
	HB_GFXEnemies->Add(TxtCtrl_GFXEnemies, 1, wxALL, 5);


	VSB_Enemies->Add(HB_GFXEnemies, 0, wxEXPAND, 5);

	SplitterGfxDistEnemies = new wxStaticLine(VSB_Enemies->GetStaticBox(), wxID_SPLITTERGFXDISTENEMIES, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Enemies->Add(SplitterGfxDistEnemies, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_GFXDistEnemies;
	HB_GFXDistEnemies = new wxBoxSizer(wxHORIZONTAL);

	Txt_GFXDistEnemies = new wxStaticText(VSB_Enemies->GetStaticBox(), wxID_TXTGFXDISTENEMIES, _("GFX Dist:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_GFXDistEnemies->Wrap(-1);
	HB_GFXDistEnemies->Add(Txt_GFXDistEnemies, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_GFXDistEnemies = new wxSpinCtrl(VSB_Enemies->GetStaticBox(), wxID_SPNCTRLGFXDISTENEMIES, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 99, 0);
	HB_GFXDistEnemies->Add(SpnCtrl_GFXDistEnemies, 1, wxALL, 5);


	VSB_Enemies->Add(HB_GFXDistEnemies, 0, wxEXPAND, 5);

	SplitterGFXCollisionEnemies = new wxStaticLine(VSB_Enemies->GetStaticBox(), wxID_SPLITTERGFXCOLLISIONENEMIES, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Enemies->Add(SplitterGFXCollisionEnemies, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_CollisionEnemies;
	HB_CollisionEnemies = new wxBoxSizer(wxHORIZONTAL);

	Txt_CollisionEnemies = new wxStaticText(VSB_Enemies->GetStaticBox(), wxID_TXTCOLLISIONENEMIES, _("Kolize:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_CollisionEnemies->Wrap(-1);
	HB_CollisionEnemies->Add(Txt_CollisionEnemies, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	TxtCtrl_CollisionEnemies = new wxTextCtrl(VSB_Enemies->GetStaticBox(), wxID_TXTCTRLCOLLISIONENEMIES, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER | wxTE_RICH | wxTE_RICH2);
	HB_CollisionEnemies->Add(TxtCtrl_CollisionEnemies, 1, wxALL, 5);


	VSB_Enemies->Add(HB_CollisionEnemies, 0, wxEXPAND, 5);

	SplitterPointColColEnemies = new wxStaticLine(VSB_Enemies->GetStaticBox(), wxID_SPLITTERPOINTCOLCOLENEMIES, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Enemies->Add(SplitterPointColColEnemies, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_PointColEnemies;
	HB_PointColEnemies = new wxBoxSizer(wxHORIZONTAL);

	Txt_PointColEnemies = new wxStaticText(VSB_Enemies->GetStaticBox(), wxID_TXTPOINTCOLENEMIES, _("Bodová kolize:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_PointColEnemies->Wrap(-1);
	HB_PointColEnemies->Add(Txt_PointColEnemies, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_PointColEnemies = new wxSpinCtrl(VSB_Enemies->GetStaticBox(), wxID_SPNCTRLPOINTCOLENEMIES, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 1, 0);
	HB_PointColEnemies->Add(SpnCtrl_PointColEnemies, 1, wxALL, 5);


	VSB_Enemies->Add(HB_PointColEnemies, 0, wxEXPAND, 5);

	SplitterPointColGFXRndEnemies = new wxStaticLine(VSB_Enemies->GetStaticBox(), wxID_SPLITTERPOINTCOLGFXRNDENEMIES, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Enemies->Add(SplitterPointColGFXRndEnemies, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_GFXRndEnemies;
	HB_GFXRndEnemies = new wxBoxSizer(wxHORIZONTAL);

	Txt_GFXRndEnemies = new wxStaticText(VSB_Enemies->GetStaticBox(), wxID_TXTGFXRNDENEMIES, _("Náhodné GFX:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_GFXRndEnemies->Wrap(-1);
	HB_GFXRndEnemies->Add(Txt_GFXRndEnemies, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_GFXRndEnemies = new wxSpinCtrl(VSB_Enemies->GetStaticBox(), wxID_SPNCTRLGFXRNDENEMIES, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 1, 0);
	HB_GFXRndEnemies->Add(SpnCtrl_GFXRndEnemies, 1, wxALL, 5);


	VSB_Enemies->Add(HB_GFXRndEnemies, 0, wxEXPAND, 5);

	SplitterGfxRndScore = new wxStaticLine(VSB_Enemies->GetStaticBox(), wxID_SPLITTERGFXRNDSCORE, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Enemies->Add(SplitterGfxRndScore, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_ScoreEnemies;
	HB_ScoreEnemies = new wxBoxSizer(wxHORIZONTAL);

	Txt_ScoreEnemies = new wxStaticText(VSB_Enemies->GetStaticBox(), wxID_TXTSCOREENEMIES, _("Score:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ScoreEnemies->Wrap(-1);
	HB_ScoreEnemies->Add(Txt_ScoreEnemies, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_ScoreEnemies = new wxSpinCtrl(VSB_Enemies->GetStaticBox(), wxID_SPNCTRLSCOREENEMIES, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 9999, 0);
	HB_ScoreEnemies->Add(SpnCtrl_ScoreEnemies, 1, wxALL, 5);


	VSB_Enemies->Add(HB_ScoreEnemies, 0, wxEXPAND, 5);


	WP_Page5Panel->SetSizer(VSB_Enemies);
	WP_Page5Panel->Layout();
	VSB_Enemies->Fit(WP_Page5Panel);
	SB_ToolsNotebook->AddPage(WP_Page5Panel, _("a page"), false);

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

P_MiniGameXQuestPanel::~P_MiniGameXQuestPanel()
{}
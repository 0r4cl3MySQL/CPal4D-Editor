#include "AstroToolsPage.h"

///////////////////////////////////////////////////////////////////////////

P_MiniGameAstroPanel::P_MiniGameAstroPanel(wxWindow* parent, wxWindowID id, const wxPoint& pos, const wxSize& size, long style, const wxString& name) : wxPanel(parent, id, pos, size, style, name)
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

	wxString ChC_LayerTypeChoices[] = { _("Vrstva 1: Globální pravidla (global)"), _("Vrstva 2: Meteority a Bonus (level)"), _("Vrstva 3: UFO (level)") };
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
	wxStaticBoxSizer* VSB_GeneralSizer;
	VSB_GeneralSizer = new wxStaticBoxSizer(new wxStaticBox(WP_Page1Panel, wxID_VSBGENERALSSIZER, _("Vlastnosti")), wxVERTICAL);

	wxBoxSizer* HB_GeneralLives;
	HB_GeneralLives = new wxBoxSizer(wxHORIZONTAL);

	Txt_Lifes = new wxStaticText(VSB_GeneralSizer->GetStaticBox(), wxID_TXTLIFES, _("Počet životů:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_Lifes->Wrap(-1);
	HB_GeneralLives->Add(Txt_Lifes, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_Lifes = new wxSpinCtrl(VSB_GeneralSizer->GetStaticBox(), wxID_SPNCTRLLIFES, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 99, 0);
	HB_GeneralLives->Add(SpnCtrl_Lifes, 1, wxALL, 5);


	VSB_GeneralSizer->Add(HB_GeneralLives, 0, wxEXPAND, 5);

	SplitterLivesMeteor = new wxStaticLine(VSB_GeneralSizer->GetStaticBox(), wxID_SPLITTERLIVESMETEOR, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_GeneralSizer->Add(SplitterLivesMeteor, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_GeneralMeteorDamage;
	HB_GeneralMeteorDamage = new wxBoxSizer(wxHORIZONTAL);

	Txt_MeteorDamage = new wxStaticText(VSB_GeneralSizer->GetStaticBox(), wxID_TXTMETEORDAMAGE, _("Zranění meteor:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_MeteorDamage->Wrap(-1);
	HB_GeneralMeteorDamage->Add(Txt_MeteorDamage, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_MeteorDamage = new wxSpinCtrl(VSB_GeneralSizer->GetStaticBox(), wxID_SPNCTRLMETEORDAMAGE, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 99, 0);
	HB_GeneralMeteorDamage->Add(SpnCtrl_MeteorDamage, 1, wxALL, 5);


	VSB_GeneralSizer->Add(HB_GeneralMeteorDamage, 0, wxEXPAND, 5);

	SplitterMeteorShoot = new wxStaticLine(VSB_GeneralSizer->GetStaticBox(), wxID_SPLITTERMETEORSHOOT, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_GeneralSizer->Add(SplitterMeteorShoot, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_GeneralShootDamage;
	HB_GeneralShootDamage = new wxBoxSizer(wxHORIZONTAL);

	Txt_UfoShootDam = new wxStaticText(VSB_GeneralSizer->GetStaticBox(), wxID_TXTUFOSHOOTDAM, _("Zranění střela UFO:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_UfoShootDam->Wrap(-1);
	HB_GeneralShootDamage->Add(Txt_UfoShootDam, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_ShootDamage = new wxSpinCtrl(VSB_GeneralSizer->GetStaticBox(), wxID_SPNCTRLSHOOTDAMAGE, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 99, 0);
	HB_GeneralShootDamage->Add(SpnCtrl_ShootDamage, 1, wxALL, 5);


	VSB_GeneralSizer->Add(HB_GeneralShootDamage, 0, wxEXPAND, 5);

	SplitterShootUfo = new wxStaticLine(VSB_GeneralSizer->GetStaticBox(), wxID_SPLITTERSHOOTUFO, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_GeneralSizer->Add(SplitterShootUfo, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_GeneralUfoDamage;
	HB_GeneralUfoDamage = new wxBoxSizer(wxHORIZONTAL);

	Txt_UfoDamage = new wxStaticText(VSB_GeneralSizer->GetStaticBox(), wxID_TXTUFODAMAGE, _("Zranění UFO:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_UfoDamage->Wrap(-1);
	HB_GeneralUfoDamage->Add(Txt_UfoDamage, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_UfoDamage = new wxSpinCtrl(VSB_GeneralSizer->GetStaticBox(), wxID_SPNCTRLUFODAMAGE, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 99, 0);
	HB_GeneralUfoDamage->Add(SpnCtrl_UfoDamage, 1, wxALL, 5);


	VSB_GeneralSizer->Add(HB_GeneralUfoDamage, 0, wxEXPAND, 5);

	SplitterUfoMeteor = new wxStaticLine(VSB_GeneralSizer->GetStaticBox(), wxID_SPLITTERUFOMETEOR, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_GeneralSizer->Add(SplitterUfoMeteor, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_GeneralPointsForMeteor;
	HB_GeneralPointsForMeteor = new wxBoxSizer(wxHORIZONTAL);

	Txt_PointsForMeteor = new wxStaticText(VSB_GeneralSizer->GetStaticBox(), wxID_TXTPOINTSFORMETEOR, _("Body za meteor:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_PointsForMeteor->Wrap(-1);
	HB_GeneralPointsForMeteor->Add(Txt_PointsForMeteor, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_PointsForMeteor = new wxSpinCtrl(VSB_GeneralSizer->GetStaticBox(), wxID_SPNCTRLPOINTSFORMETEOR, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_GeneralPointsForMeteor->Add(SpnCtrl_PointsForMeteor, 1, wxALL, 5);


	VSB_GeneralSizer->Add(HB_GeneralPointsForMeteor, 0, wxEXPAND, 5);

	SplitterMeteorUfoDam = new wxStaticLine(VSB_GeneralSizer->GetStaticBox(), wxID_SPLITTERMETEORUFODAM, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_GeneralSizer->Add(SplitterMeteorUfoDam, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_GeneralPointsForUfo;
	HB_GeneralPointsForUfo = new wxBoxSizer(wxHORIZONTAL);

	Txt_PointsForUfo = new wxStaticText(VSB_GeneralSizer->GetStaticBox(), wxID_TXTPOINTSFORUFO, _("Body za UFO:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_PointsForUfo->Wrap(-1);
	HB_GeneralPointsForUfo->Add(Txt_PointsForUfo, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_PointsForUfo = new wxSpinCtrl(VSB_GeneralSizer->GetStaticBox(), wxID_SPNCTRLPOINTSFORUFO, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_GeneralPointsForUfo->Add(SpnCtrl_PointsForUfo, 1, wxALL, 5);


	VSB_GeneralSizer->Add(HB_GeneralPointsForUfo, 0, wxEXPAND, 5);

	SplitterUfoDamExtraLife = new wxStaticLine(VSB_GeneralSizer->GetStaticBox(), wxID_SPLITTERUFODAMEXTRALIFE, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_GeneralSizer->Add(SplitterUfoDamExtraLife, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_GeneralExtraLifeScore;
	HB_GeneralExtraLifeScore = new wxBoxSizer(wxHORIZONTAL);

	Txt_ExtraLifeScore = new wxStaticText(VSB_GeneralSizer->GetStaticBox(), wxID_TXTEXTRALIFESCORE, _("Extra život za score:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ExtraLifeScore->Wrap(-1);
	HB_GeneralExtraLifeScore->Add(Txt_ExtraLifeScore, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_ExtraLifeScore = new wxSpinCtrl(VSB_GeneralSizer->GetStaticBox(), wxID_SPNCTRLEXTRALIFESCORE, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 99999, 0);
	HB_GeneralExtraLifeScore->Add(SpnCtrl_ExtraLifeScore, 1, wxALL, 5);


	VSB_GeneralSizer->Add(HB_GeneralExtraLifeScore, 0, wxEXPAND, 5);

	SplitterExtraLifeMultiply = new wxStaticLine(VSB_GeneralSizer->GetStaticBox(), wxID_SPLITTEREXTRALIFEMULTIPLY, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_GeneralSizer->Add(SplitterExtraLifeMultiply, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_GeneralFinalMultiplier;
	HB_GeneralFinalMultiplier = new wxBoxSizer(wxHORIZONTAL);

	Txt_FinalMultiplie = new wxStaticText(VSB_GeneralSizer->GetStaticBox(), wxID_TXTFINALMULTIPLIE, _("Konečný násobič bonusu (po konci bonusu):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_FinalMultiplie->Wrap(-1);
	HB_GeneralFinalMultiplier->Add(Txt_FinalMultiplie, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_FinalMultiplier = new wxSpinCtrl(VSB_GeneralSizer->GetStaticBox(), wxID_SPNCTRLFINALMULTIPLIER, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 10, 0);
	HB_GeneralFinalMultiplier->Add(SpnCtrl_FinalMultiplier, 1, wxALL, 5);


	VSB_GeneralSizer->Add(HB_GeneralFinalMultiplier, 1, wxEXPAND, 5);


	WP_Page1Panel->SetSizer(VSB_GeneralSizer);
	WP_Page1Panel->Layout();
	VSB_GeneralSizer->Fit(WP_Page1Panel);
	SB_ToolsNotebook->AddPage(WP_Page1Panel, _("a page"), false);
	WP_Page2Panel = new wxPanel(SB_ToolsNotebook, wxID_WPPAGE2PANEL, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxStaticBoxSizer* VSB_Meteor;
	VSB_Meteor = new wxStaticBoxSizer(new wxStaticBox(WP_Page2Panel, wxID_VSBMETEOR, _("Meteority a Bonus")), wxVERTICAL);

	wxBoxSizer* HB_LevelBonus;
	HB_LevelBonus = new wxBoxSizer(wxHORIZONTAL);

	Txt_LevelBonus = new wxStaticText(VSB_Meteor->GetStaticBox(), wxID_TXTLEVELBONUS, _("Bonus úrovně:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_LevelBonus->Wrap(-1);
	HB_LevelBonus->Add(Txt_LevelBonus, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_LevelBonus = new wxSpinCtrl(VSB_Meteor->GetStaticBox(), wxID_SPNCTRLLEVELBONUS, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 9999, 0);
	HB_LevelBonus->Add(SpnCtrl_LevelBonus, 1, wxALL, 5);


	VSB_Meteor->Add(HB_LevelBonus, 0, wxEXPAND, 5);

	SplitterBonusMeteorCount = new wxStaticLine(VSB_Meteor->GetStaticBox(), wxID_SPLITTERBONUSMETEORCOUNT, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Meteor->Add(SplitterBonusMeteorCount, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_StartMeteor;
	HB_StartMeteor = new wxBoxSizer(wxHORIZONTAL);

	Txt_MeteorStartCount = new wxStaticText(VSB_Meteor->GetStaticBox(), wxID_TXTMETEORSTARTCOUNT, _("Počáteční počet meteoritu:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_MeteorStartCount->Wrap(-1);
	HB_StartMeteor->Add(Txt_MeteorStartCount, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_MeteorStartCount = new wxSpinCtrl(VSB_Meteor->GetStaticBox(), wxID_SPNCTRLMETEORSTARTCOUNT, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 99, 0);
	HB_StartMeteor->Add(SpnCtrl_MeteorStartCount, 1, wxALL, 5);


	VSB_Meteor->Add(HB_StartMeteor, 0, wxEXPAND, 5);

	SplitterMeteorCountSize = new wxStaticLine(VSB_Meteor->GetStaticBox(), wxID_SPLITTERMETEORCOUNTSIZE, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Meteor->Add(SplitterMeteorCountSize, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_StartMeteorSize;
	HB_StartMeteorSize = new wxBoxSizer(wxHORIZONTAL);

	Txt_MeteorStartSize = new wxStaticText(VSB_Meteor->GetStaticBox(), wxID_TXTMETEORSTARTSIZE, _("Počáteční velikost meteoritu:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_MeteorStartSize->Wrap(-1);
	HB_StartMeteorSize->Add(Txt_MeteorStartSize, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_MeteorStartSize = new wxSpinCtrl(VSB_Meteor->GetStaticBox(), wxID_SPNCTRLMETEORSTARTSIZE, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 4, 0);
	HB_StartMeteorSize->Add(SpnCtrl_MeteorStartSize, 1, wxALL, 5);


	VSB_Meteor->Add(HB_StartMeteorSize, 0, wxEXPAND, 5);

	SplitterMeteorSizeStartFinal = new wxStaticLine(VSB_Meteor->GetStaticBox(), wxID_SPLITTERMETEORSIZESTARTFINAL, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Meteor->Add(SplitterMeteorSizeStartFinal, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_FinalMeteorSize;
	HB_FinalMeteorSize = new wxBoxSizer(wxHORIZONTAL);

	Txt_FinalMeteorSize = new wxStaticText(VSB_Meteor->GetStaticBox(), wxID_TXTFINALMETEORSIZE, _("Konečná velikost meteoritu:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_FinalMeteorSize->Wrap(-1);
	HB_FinalMeteorSize->Add(Txt_FinalMeteorSize, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_FinaLMeteorSize = new wxSpinCtrl(VSB_Meteor->GetStaticBox(), wxID_SPNCTRLFINALMETEORSIZE, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 4, 0);
	HB_FinalMeteorSize->Add(SpnCtrl_FinaLMeteorSize, 1, wxALL, 5);


	VSB_Meteor->Add(HB_FinalMeteorSize, 0, wxEXPAND, 5);

	SplitterMeteorFinalSizeSteps = new wxStaticLine(VSB_Meteor->GetStaticBox(), wxID_SPLITTERMETEORFINALSIZESTEPS, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Meteor->Add(SplitterMeteorFinalSizeSteps, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_MeteorSteps;
	HB_MeteorSteps = new wxBoxSizer(wxHORIZONTAL);

	Txt_MeteorStepSize = new wxStaticText(VSB_Meteor->GetStaticBox(), wxID_TXTMETEORSTEPSIZE, _("Krok stavu po nárazu:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_MeteorStepSize->Wrap(-1);
	HB_MeteorSteps->Add(Txt_MeteorStepSize, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_MeteorSteps = new wxSpinCtrl(VSB_Meteor->GetStaticBox(), wxID_SPNCTRLMETEORSTEPS, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 4, 0);
	HB_MeteorSteps->Add(SpnCtrl_MeteorSteps, 1, wxALL, 5);


	VSB_Meteor->Add(HB_MeteorSteps, 0, wxEXPAND, 5);


	WP_Page2Panel->SetSizer(VSB_Meteor);
	WP_Page2Panel->Layout();
	VSB_Meteor->Fit(WP_Page2Panel);
	SB_ToolsNotebook->AddPage(WP_Page2Panel, _("a page"), false);
	WP_Page3Panel = new wxPanel(SB_ToolsNotebook, wxID_WPPAGE3PANEL, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxStaticBoxSizer* VSB_Ufo;
	VSB_Ufo = new wxStaticBoxSizer(new wxStaticBox(WP_Page3Panel, wxID_VSBUFO, _("UFO")), wxVERTICAL);

	wxBoxSizer* HB_UfoCount;
	HB_UfoCount = new wxBoxSizer(wxHORIZONTAL);

	Txt_MaxUfo = new wxStaticText(VSB_Ufo->GetStaticBox(), wxID_TXTMAXUFO, _("Maximální počet UFO:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_MaxUfo->Wrap(-1);
	HB_UfoCount->Add(Txt_MaxUfo, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_MaxUfo = new wxSpinCtrl(VSB_Ufo->GetStaticBox(), wxID_SPNCTRLMAXUFO, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 99, 0);
	HB_UfoCount->Add(SpnCtrl_MaxUfo, 1, wxALL, 5);


	VSB_Ufo->Add(HB_UfoCount, 0, wxEXPAND, 5);

	SplitterUfoCountShowMin = new wxStaticLine(VSB_Ufo->GetStaticBox(), wxID_SPLITTERUFOCOUNTSHOWMIN, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Ufo->Add(SplitterUfoCountShowMin, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_UfoShowMin;
	HB_UfoShowMin = new wxBoxSizer(wxHORIZONTAL);

	Txt_UfoShowMin = new wxStaticText(VSB_Ufo->GetStaticBox(), wxID_TXTUFOSHOWMIN, _("Pravděpodobnost objevení (minimální):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_UfoShowMin->Wrap(-1);
	HB_UfoShowMin->Add(Txt_UfoShowMin, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_UfoShowMin = new wxSpinCtrl(VSB_Ufo->GetStaticBox(), wxID_SPNCTRLUFOSHOWMIN, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 99, 0);
	HB_UfoShowMin->Add(SpnCtrl_UfoShowMin, 1, wxALL, 5);


	VSB_Ufo->Add(HB_UfoShowMin, 0, wxEXPAND, 5);

	SplitterUfoShowMinKoef = new wxStaticLine(VSB_Ufo->GetStaticBox(), wxID_SPLITTERUFOSHOWMINKOEF, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Ufo->Add(SplitterUfoShowMinKoef, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_UfoShowKoef;
	HB_UfoShowKoef = new wxBoxSizer(wxHORIZONTAL);

	Txt_UfoShowKoef = new wxStaticText(VSB_Ufo->GetStaticBox(), wxID_TXTUFOSHOWKOEF, _("Pravděpodobnost objevení koeficient:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_UfoShowKoef->Wrap(-1);
	HB_UfoShowKoef->Add(Txt_UfoShowKoef, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_UfoShowKoef = new wxSpinCtrl(VSB_Ufo->GetStaticBox(), wxID_SPNCTRLUFOSHOWKOEF, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_UfoShowKoef->Add(SpnCtrl_UfoShowKoef, 1, wxALL, 5);


	VSB_Ufo->Add(HB_UfoShowKoef, 0, wxEXPAND, 5);

	SplitterUfoShowKoefAttackMin = new wxStaticLine(VSB_Ufo->GetStaticBox(), wxID_SPLITTERUFOSHOWKOEFATTACKMIN, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Ufo->Add(SplitterUfoShowKoefAttackMin, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_UfoAtackMin;
	HB_UfoAtackMin = new wxBoxSizer(wxHORIZONTAL);

	Txt_UfoAttackMin = new wxStaticText(VSB_Ufo->GetStaticBox(), wxID_TXTUFOATTACKMIN, _("Pravděpodobnost útoku minimální:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_UfoAttackMin->Wrap(-1);
	HB_UfoAtackMin->Add(Txt_UfoAttackMin, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_UfoAttackMin = new wxSpinCtrl(VSB_Ufo->GetStaticBox(), wxID_SPNCTRLUFOATTACKMIN, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 99, 0);
	HB_UfoAtackMin->Add(SpnCtrl_UfoAttackMin, 1, wxALL, 5);


	VSB_Ufo->Add(HB_UfoAtackMin, 0, wxEXPAND, 5);

	SplitterUfoAttackMinKoef = new wxStaticLine(VSB_Ufo->GetStaticBox(), wxID_SPLITTERUFOATTACKMINKOEF, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Ufo->Add(SplitterUfoAttackMinKoef, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_UfoAttackKoef;
	HB_UfoAttackKoef = new wxBoxSizer(wxHORIZONTAL);

	Txt_UfoAttackKoef = new wxStaticText(VSB_Ufo->GetStaticBox(), wxID_UFOATTACKKKOEF, _("Pravděpodobnost útoku koeficient:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_UfoAttackKoef->Wrap(-1);
	HB_UfoAttackKoef->Add(Txt_UfoAttackKoef, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_UfoAttackKoef = new wxSpinCtrl(VSB_Ufo->GetStaticBox(), wxID_SPNCTRLUFOATTACKKOEF, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_UfoAttackKoef->Add(SpnCtrl_UfoAttackKoef, 1, wxALL, 5);


	VSB_Ufo->Add(HB_UfoAttackKoef, 0, wxEXPAND, 5);


	WP_Page3Panel->SetSizer(VSB_Ufo);
	WP_Page3Panel->Layout();
	VSB_Ufo->Fit(WP_Page3Panel);
	SB_ToolsNotebook->AddPage(WP_Page3Panel, _("a page"), false);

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

P_MiniGameAstroPanel::~P_MiniGameAstroPanel()
{}
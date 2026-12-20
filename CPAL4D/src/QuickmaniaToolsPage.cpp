#include "QuickmaniaToolsPage.h"

///////////////////////////////////////////////////////////////////////////

P_MiniGameQuickmaniaPanel::P_MiniGameQuickmaniaPanel(wxWindow* parent, wxWindowID id, const wxPoint& pos, const wxSize& size, long style, const wxString& name) : wxPanel(parent, id, pos, size, style, name)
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

	wxString ChC_LayerTypeChoices[] = { _("Vrstva 1: Úrovně"), _("Vrstva 2: Bonusy"), _("Vrstva 3: Body") };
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
	wxStaticBoxSizer* VSB_Level;
	VSB_Level = new wxStaticBoxSizer(new wxStaticBox(WP_Page1Panel, wxID_VSBLEVEL, _("Nastavení úrovně")), wxVERTICAL);

	wxBoxSizer* HB_LevelShowMin;
	HB_LevelShowMin = new wxBoxSizer(wxHORIZONTAL);

	Txt_LevelShowMin = new wxStaticText(VSB_Level->GetStaticBox(), wxID_TXTLEVELSHOWMIN, _("Bonus zobrazení minimum:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_LevelShowMin->Wrap(-1);
	HB_LevelShowMin->Add(Txt_LevelShowMin, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_LevelShowMin = new wxSpinCtrl(VSB_Level->GetStaticBox(), wxID_SPNCTRLLEVELSHOWMIN, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_LevelShowMin->Add(SpnCtrl_LevelShowMin, 1, wxALL, 5);


	VSB_Level->Add(HB_LevelShowMin, 0, wxEXPAND, 5);

	SplitterShowMinRnd = new wxStaticLine(VSB_Level->GetStaticBox(), wxID_SPLITTERSHOWMINRND, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Level->Add(SplitterShowMinRnd, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_ShowRnd;
	HB_ShowRnd = new wxBoxSizer(wxHORIZONTAL);

	Txt_ShowRnd = new wxStaticText(VSB_Level->GetStaticBox(), wxID_TXTSHOWRND, _("Náhodnost zobrazení bonusu:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ShowRnd->Wrap(-1);
	HB_ShowRnd->Add(Txt_ShowRnd, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_ShowRnd = new wxSpinCtrl(VSB_Level->GetStaticBox(), wxID_SPNCTRLSHOWRND, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 9999, 0);
	HB_ShowRnd->Add(SpnCtrl_ShowRnd, 1, wxALL, 5);


	VSB_Level->Add(HB_ShowRnd, 0, wxEXPAND, 5);

	SplitterShowRndAni = new wxStaticLine(VSB_Level->GetStaticBox(), wxID_SPLITTERSHOWRNDANI, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Level->Add(SplitterShowRndAni, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_SnekAni;
	HB_SnekAni = new wxBoxSizer(wxHORIZONTAL);

	Txt_SnekAni = new wxStaticText(VSB_Level->GetStaticBox(), wxID_TXTSNEKANI, _("Animace nepřátel:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_SnekAni->Wrap(-1);
	HB_SnekAni->Add(Txt_SnekAni, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	TxtCtrl_SnekAni = new wxTextCtrl(VSB_Level->GetStaticBox(), wxID_TXTCTRLSNEKANI, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER | wxTE_RICH | wxTE_RICH2);
	HB_SnekAni->Add(TxtCtrl_SnekAni, 1, wxALL, 5);


	VSB_Level->Add(HB_SnekAni, 0, wxEXPAND, 5);

	SplitterSnekAniDeath = new wxStaticLine(VSB_Level->GetStaticBox(), wxID_SPLITTERSNEKANIDEATH, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Level->Add(SplitterSnekAniDeath, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_SnekDeathAni;
	HB_SnekDeathAni = new wxBoxSizer(wxHORIZONTAL);

	Txt_SnekDeathAni = new wxStaticText(VSB_Level->GetStaticBox(), wxID_TXTSNEKDEATHANI, _("Animace smrti nepřátel:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_SnekDeathAni->Wrap(-1);
	HB_SnekDeathAni->Add(Txt_SnekDeathAni, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	TxtCtrl_SnekDeathAni = new wxTextCtrl(VSB_Level->GetStaticBox(), wxID_TXTCTRLSNEKDEATHANI, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER | wxTE_RICH | wxTE_RICH2);
	HB_SnekDeathAni->Add(TxtCtrl_SnekDeathAni, 1, wxALL, 5);


	VSB_Level->Add(HB_SnekDeathAni, 0, wxEXPAND, 5);

	SplitterSnekDeathWeight = new wxStaticLine(VSB_Level->GetStaticBox(), wxID_SPLITTERSNEKDEATHWEIGHT, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Level->Add(SplitterSnekDeathWeight, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_SnekWeight;
	HB_SnekWeight = new wxBoxSizer(wxHORIZONTAL);

	Txt_SnekWeight = new wxStaticText(VSB_Level->GetStaticBox(), wxID_TXTSNEKWEIGHT, _("Vzájemná váha nepřátel:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_SnekWeight->Wrap(-1);
	HB_SnekWeight->Add(Txt_SnekWeight, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	TxtCtrl_SnekWeight = new wxTextCtrl(VSB_Level->GetStaticBox(), wxID_TXTCTRLSNEKWEIGHT, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER | wxTE_RICH | wxTE_RICH2);
	HB_SnekWeight->Add(TxtCtrl_SnekWeight, 1, wxALL, 5);


	VSB_Level->Add(HB_SnekWeight, 0, wxEXPAND, 5);

	SplitterSnekWeightKilled = new wxStaticLine(VSB_Level->GetStaticBox(), wxID_SPLITTERSNEKWEIGHTKILLED, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Level->Add(SplitterSnekWeightKilled, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_SnekKilled;
	HB_SnekKilled = new wxBoxSizer(wxHORIZONTAL);

	Txt_SnekKilled = new wxStaticText(VSB_Level->GetStaticBox(), wxID_TXTSNEKKILLED, _("Zabití nepřátel:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_SnekKilled->Wrap(-1);
	HB_SnekKilled->Add(Txt_SnekKilled, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	TxtCtrl_SnekKilled = new wxTextCtrl(VSB_Level->GetStaticBox(), wxID_TXTCTRLSNEKKILLED, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER | wxTE_RICH | wxTE_RICH2);
	HB_SnekKilled->Add(TxtCtrl_SnekKilled, 1, wxALL, 5);


	VSB_Level->Add(HB_SnekKilled, 0, wxEXPAND, 5);

	SplitterSnekKilledPoints = new wxStaticLine(VSB_Level->GetStaticBox(), wxID_SplitterSnekKilledPoints, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Level->Add(SplitterSnekKilledPoints, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_SnekPoints;
	HB_SnekPoints = new wxBoxSizer(wxHORIZONTAL);

	Txt_SnekPoints = new wxStaticText(VSB_Level->GetStaticBox(), wxID_TXTSNEKPOINTS, _("Body za zabití nepřítele:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_SnekPoints->Wrap(-1);
	HB_SnekPoints->Add(Txt_SnekPoints, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	TxtCtrl_SnekPoints = new wxTextCtrl(VSB_Level->GetStaticBox(), wxID_TXTCTRLSNEKPOINTS, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER | wxTE_RICH | wxTE_RICH2);
	HB_SnekPoints->Add(TxtCtrl_SnekPoints, 1, wxALL, 5);


	VSB_Level->Add(HB_SnekPoints, 0, wxEXPAND, 5);

	SplitterSnekPointsMax = new wxStaticLine(VSB_Level->GetStaticBox(), wxID_SPLITTERSNEKPOINTSMAX, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Level->Add(SplitterSnekPointsMax, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_MaxSneks;
	HB_MaxSneks = new wxBoxSizer(wxHORIZONTAL);

	Txt_MaxSneks = new wxStaticText(VSB_Level->GetStaticBox(), wxID_TXTMAXSNEKS, _("Maximální počet nepřítel:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_MaxSneks->Wrap(-1);
	HB_MaxSneks->Add(Txt_MaxSneks, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_MaxSneks = new wxSpinCtrl(VSB_Level->GetStaticBox(), wxID_SPNCTRLMAXSNEKS, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 10, 0);
	HB_MaxSneks->Add(SpnCtrl_MaxSneks, 1, wxALL, 5);


	VSB_Level->Add(HB_MaxSneks, 0, wxEXPAND, 5);

	SplitterSnekMaxTime = new wxStaticLine(VSB_Level->GetStaticBox(), wxID_SPLITTERSNEKMAXTIME, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Level->Add(SplitterSnekMaxTime, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_Time;
	HB_Time = new wxBoxSizer(wxHORIZONTAL);

	Txt_Time = new wxStaticText(VSB_Level->GetStaticBox(), wxID_TXTTIME, _("Čas:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_Time->Wrap(-1);
	HB_Time->Add(Txt_Time, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_Time = new wxSpinCtrl(VSB_Level->GetStaticBox(), wxID_SPNCTRLTIME, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_Time->Add(SpnCtrl_Time, 1, wxALL, 5);


	VSB_Level->Add(HB_Time, 0, wxEXPAND, 5);

	SplitterTimeSnails = new wxStaticLine(VSB_Level->GetStaticBox(), wxID_SPLITTERTIMESNAILS, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Level->Add(SplitterTimeSnails, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_Snails;
	HB_Snails = new wxBoxSizer(wxHORIZONTAL);

	Txt_Snails = new wxStaticText(VSB_Level->GetStaticBox(), wxID_TXTSNAILS, _("Nutno zabít:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_Snails->Wrap(-1);
	HB_Snails->Add(Txt_Snails, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_Snails = new wxSpinCtrl(VSB_Level->GetStaticBox(), wxID_SPNCTRLSNAILS, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 99, 0);
	HB_Snails->Add(SpnCtrl_Snails, 1, wxALL, 5);


	VSB_Level->Add(HB_Snails, 0, wxEXPAND, 5);


	WP_Page1Panel->SetSizer(VSB_Level);
	WP_Page1Panel->Layout();
	VSB_Level->Fit(WP_Page1Panel);
	SB_ToolsNotebook->AddPage(WP_Page1Panel, _("a page"), false);
	WP_Page2Panel = new wxPanel(SB_ToolsNotebook, wxID_WPPAGE2PANEL, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxStaticBoxSizer* VSB_Bonus;
	VSB_Bonus = new wxStaticBoxSizer(new wxStaticBox(WP_Page2Panel, wxID_VSBBONUS, _("Bonusy")), wxVERTICAL);

	wxBoxSizer* HB_ShowMinBonus;
	HB_ShowMinBonus = new wxBoxSizer(wxHORIZONTAL);

	Txt_BonusMin = new wxStaticText(VSB_Bonus->GetStaticBox(), wxID_TXTBONUSMIN, _("Bonus zobrazení minimum:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_BonusMin->Wrap(-1);
	HB_ShowMinBonus->Add(Txt_BonusMin, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_BonusMin = new wxSpinCtrl(VSB_Bonus->GetStaticBox(), wxID_SPNCTRLBONUSMIN, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 9999, 0);
	HB_ShowMinBonus->Add(SpnCtrl_BonusMin, 1, wxALL, 5);


	VSB_Bonus->Add(HB_ShowMinBonus, 0, wxEXPAND, 5);

	SplitterBonusMinRnd = new wxStaticLine(VSB_Bonus->GetStaticBox(), wxID_SPLITTERBONUSMINRND, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Bonus->Add(SplitterBonusMinRnd, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_ShowRndBonus;
	HB_ShowRndBonus = new wxBoxSizer(wxHORIZONTAL);

	Txt_BonusShowRnd = new wxStaticText(VSB_Bonus->GetStaticBox(), wxID_TXTBONUSHOWRND, _("Náhodnost zobrazení bonusu:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_BonusShowRnd->Wrap(-1);
	HB_ShowRndBonus->Add(Txt_BonusShowRnd, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_BonusShowRnd = new wxSpinCtrl(VSB_Bonus->GetStaticBox(), wxID_SPNCTRLBONUSSHOWRND, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 9999, 0);
	HB_ShowRndBonus->Add(SpnCtrl_BonusShowRnd, 1, wxALL, 5);


	VSB_Bonus->Add(HB_ShowRndBonus, 0, wxEXPAND, 5);

	SplitterBonusRndAnim = new wxStaticLine(VSB_Bonus->GetStaticBox(), wxID_SPLITTERBONUSRNDANIM, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Bonus->Add(SplitterBonusRndAnim, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_BonusAnims;
	HB_BonusAnims = new wxBoxSizer(wxHORIZONTAL);

	Txt_BonusAni = new wxStaticText(VSB_Bonus->GetStaticBox(), wxID_TXTBONUSANI, _("Animaci bonusů:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_BonusAni->Wrap(-1);
	HB_BonusAnims->Add(Txt_BonusAni, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	TxtCtrl_BonusAni = new wxTextCtrl(VSB_Bonus->GetStaticBox(), wxID_TXTCTRLBONUSANI, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER | wxTE_RICH2 | wxTE_RIGHT);
	HB_BonusAnims->Add(TxtCtrl_BonusAni, 1, wxALL, 5);


	VSB_Bonus->Add(HB_BonusAnims, 0, wxEXPAND, 5);

	SplitterBonusAnimWeight = new wxStaticLine(VSB_Bonus->GetStaticBox(), wxID_SPLITTERBONUSANIMWEIGHT, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Bonus->Add(SplitterBonusAnimWeight, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_BonusWeights;
	HB_BonusWeights = new wxBoxSizer(wxHORIZONTAL);

	Txt_BonusWeight = new wxStaticText(VSB_Bonus->GetStaticBox(), wxID_TXTBONUSWEIGHT, _("Váhy bonusů:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_BonusWeight->Wrap(-1);
	HB_BonusWeights->Add(Txt_BonusWeight, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	TxtCtrl_BonusWeight = new wxTextCtrl(VSB_Bonus->GetStaticBox(), wxID_TXTCTRLBONUSWEIGHT, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER | wxTE_RICH | wxTE_RICH2);
	HB_BonusWeights->Add(TxtCtrl_BonusWeight, 1, wxALL, 5);


	VSB_Bonus->Add(HB_BonusWeights, 0, wxEXPAND, 5);

	SplitterBonusWeightPoints = new wxStaticLine(VSB_Bonus->GetStaticBox(), wxID_SPLITTERBONUSWEIGHTPOINTS, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Bonus->Add(SplitterBonusWeightPoints, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_BonusPoints;
	HB_BonusPoints = new wxBoxSizer(wxHORIZONTAL);

	Txt_BonusPoints = new wxStaticText(VSB_Bonus->GetStaticBox(), wxID_TXTBONUSPOINTS, _("Body za bonusy:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_BonusPoints->Wrap(-1);
	HB_BonusPoints->Add(Txt_BonusPoints, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	TxtCtrl_BonusPoints = new wxTextCtrl(VSB_Bonus->GetStaticBox(), wxID_TXTCTRLBONUSPOINTS, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER | wxTE_RICH | wxTE_RICH2);
	HB_BonusPoints->Add(TxtCtrl_BonusPoints, 1, wxALL, 5);


	VSB_Bonus->Add(HB_BonusPoints, 0, wxEXPAND, 5);

	SplitterBonusPointsExtraTime = new wxStaticLine(VSB_Bonus->GetStaticBox(), wxID_SPLITTERBONUSPOINTSEXTRATIME, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Bonus->Add(SplitterBonusPointsExtraTime, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_BonusExtraTime;
	HB_BonusExtraTime = new wxBoxSizer(wxHORIZONTAL);

	Txt_ExtraTime = new wxStaticText(VSB_Bonus->GetStaticBox(), wxID_TXTEXTRATIME, _("Čas navíc:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ExtraTime->Wrap(-1);
	HB_BonusExtraTime->Add(Txt_ExtraTime, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_ExtraTime = new wxSpinCtrl(VSB_Bonus->GetStaticBox(), wxID_SPNCTRLEXTRATIME, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 99, 0);
	HB_BonusExtraTime->Add(SpnCtrl_ExtraTime, 1, wxALL, 5);


	VSB_Bonus->Add(HB_BonusExtraTime, 0, wxEXPAND, 5);


	WP_Page2Panel->SetSizer(VSB_Bonus);
	WP_Page2Panel->Layout();
	VSB_Bonus->Fit(WP_Page2Panel);
	SB_ToolsNotebook->AddPage(WP_Page2Panel, _("a page"), false);
	WP_Page3Panel = new wxPanel(SB_ToolsNotebook, wxID_WPPAGE3PANEL, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxStaticBoxSizer* VSB_Points;
	VSB_Points = new wxStaticBoxSizer(new wxStaticBox(WP_Page3Panel, wxID_VSBPOINTS, _("Body")), wxVERTICAL);

	wxBoxSizer* HB_QBonus;
	HB_QBonus = new wxBoxSizer(wxHORIZONTAL);

	Txt_QBonus = new wxStaticText(VSB_Points->GetStaticBox(), wxID_TXTQBONUS, _("Bonusové body za rychlost:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_QBonus->Wrap(-1);
	HB_QBonus->Add(Txt_QBonus, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_QBonus = new wxSpinCtrl(VSB_Points->GetStaticBox(), wxID_SPNCTRLQBONUS, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 9999, 0);
	HB_QBonus->Add(SpnCtrl_QBonus, 1, wxALL, 5);


	VSB_Points->Add(HB_QBonus, 0, wxEXPAND, 5);

	SplitterQLevelBonus = new wxStaticLine(VSB_Points->GetStaticBox(), wxID_SPLITTERQLEVELBONUS, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Points->Add(SplitterQLevelBonus, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_LevelBonus;
	HB_LevelBonus = new wxBoxSizer(wxHORIZONTAL);

	Txt_LevelBonus = new wxStaticText(VSB_Points->GetStaticBox(), wxID_TXTLEVELBONUS, _("Bonusové body úrovně:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_LevelBonus->Wrap(-1);
	HB_LevelBonus->Add(Txt_LevelBonus, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_LevelBonus = new wxSpinCtrl(VSB_Points->GetStaticBox(), wxID_SPNCTRLLEVELBONUS, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 9999, 0);
	HB_LevelBonus->Add(SpnCtrl_LevelBonus, 1, wxALL, 5);


	VSB_Points->Add(HB_LevelBonus, 0, wxEXPAND, 5);

	SplitterLevelTimeBonus = new wxStaticLine(VSB_Points->GetStaticBox(), wxID_SPLITTERLEVELTIMEBONUS, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Points->Add(SplitterLevelTimeBonus, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_TimeBonus;
	HB_TimeBonus = new wxBoxSizer(wxHORIZONTAL);

	Txt_TimeBonus = new wxStaticText(VSB_Points->GetStaticBox(), wxID_TXTTIMEBONUS, _("Bonusové body za čas:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_TimeBonus->Wrap(-1);
	HB_TimeBonus->Add(Txt_TimeBonus, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_TimeBonus = new wxSpinCtrl(VSB_Points->GetStaticBox(), wxID_SPNCTRLTIMEBONUS, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_TimeBonus->Add(SpnCtrl_TimeBonus, 1, wxALL, 5);


	VSB_Points->Add(HB_TimeBonus, 0, wxEXPAND, 5);


	WP_Page3Panel->SetSizer(VSB_Points);
	WP_Page3Panel->Layout();
	VSB_Points->Fit(WP_Page3Panel);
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

P_MiniGameQuickmaniaPanel::~P_MiniGameQuickmaniaPanel()
{}
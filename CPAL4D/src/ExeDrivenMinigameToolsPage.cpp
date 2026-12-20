#include "ExeDrivenMinigameToolsPage.h"

///////////////////////////////////////////////////////////////////////////

P_ExeMiniGamePanel::P_ExeMiniGamePanel(wxWindow* parent, wxWindowID id, const wxPoint& pos, const wxSize& size, long style, const wxString& name) : wxPanel(parent, id, pos, size, style, name)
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

	Txt_IniSection = new wxStaticText(VSB_LevelManagementSizer->GetStaticBox(), wxID_TXTINISECTION, _("Sekce INI:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_IniSection->Wrap(-1);
	HB_ActiveLevelSizer->Add(Txt_IniSection, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);


	VB_LevelToolsSizer->Add(HB_ActiveLevelSizer, 0, wxEXPAND, 5);

	SplitterLevelControls = new wxStaticLine(VSB_LevelManagementSizer->GetStaticBox(), wxID_SPLITTERLEVELCONTROLS, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_LevelToolsSizer->Add(SplitterLevelControls, 0, wxEXPAND | wxALL, 5);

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

	wxBoxSizer* HB_HighScore;
	HB_HighScore = new wxBoxSizer(wxHORIZONTAL);

	Txt_HighScore = new wxStaticText(VSB_LevelManagementSizer->GetStaticBox(), wxID_TXTHIGHSCORE, _("Nejvyšší score:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_HighScore->Wrap(-1);
	HB_HighScore->Add(Txt_HighScore, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_HighScore = new wxSpinCtrl(VSB_LevelManagementSizer->GetStaticBox(), wxID_SPNCTRLHIGHSCORE, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999999, 0);
	HB_HighScore->Add(SpnCtrl_HighScore, 1, wxALL, 5);


	VB_TimeGridSizer->Add(HB_HighScore, 1, wxEXPAND, 5);


	VB_LevelToolsSizer->Add(VB_TimeGridSizer, 0, wxEXPAND, 5);


	VSB_LevelManagementSizer->Add(VB_LevelToolsSizer, 1, wxEXPAND, 5);


	VB_MainPanelSizer->Add(VSB_LevelManagementSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_LayersDrawSizer;
	VSB_LayersDrawSizer = new wxStaticBoxSizer(new wxStaticBox(this, wxID_VSBLAYERSDRAWSIZER, _("Specifická nastavení her")), wxVERTICAL);

	wxBoxSizer* HB_LayerTypeSizer;
	HB_LayerTypeSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_LayerTypeTitle = new wxStaticText(VSB_LayersDrawSizer->GetStaticBox(), wxID_TXTLAYERTYPETITLE, _("Hra:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_LayerTypeTitle->Wrap(-1);
	HB_LayerTypeSizer->Add(Txt_LayerTypeTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxString ChC_LayerTypeChoices[] = { _("1. Raketky - Galao: Obrazovky"), _("2. Písař - KeyKill: Počet animací"), _("3. Pamatovák - Memorize: Karty GFX"), _("4. Dáma - Checkers: Malá dáma/Zisk medaile") };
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
	wxStaticBoxSizer* VSB_Galao;
	VSB_Galao = new wxStaticBoxSizer(new wxStaticBox(WP_Page1Panel, wxID_VSBGALAO, _("Raketky - Galao")), wxVERTICAL);

	wxBoxSizer* HB_GalaoScreens;
	HB_GalaoScreens = new wxBoxSizer(wxHORIZONTAL);

	Txt_GalaoScreens = new wxStaticText(VSB_Galao->GetStaticBox(), wxID_TXTGALAOSCREENS, _("Obrazovky:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_GalaoScreens->Wrap(-1);
	HB_GalaoScreens->Add(Txt_GalaoScreens, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	TxtCtrl_GalaoScreens = new wxTextCtrl(VSB_Galao->GetStaticBox(), wxID_TXTCTRLGALAOSCREENS, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER | wxTE_RICH | wxTE_RICH2);
	HB_GalaoScreens->Add(TxtCtrl_GalaoScreens, 1, wxALL, 5);


	VSB_Galao->Add(HB_GalaoScreens, 0, wxEXPAND, 5);


	WP_Page1Panel->SetSizer(VSB_Galao);
	WP_Page1Panel->Layout();
	VSB_Galao->Fit(WP_Page1Panel);
	SB_ToolsNotebook->AddPage(WP_Page1Panel, _("a page"), false);
	WP_Page2Panel = new wxPanel(SB_ToolsNotebook, wxID_WPPAGE2PANEL, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxStaticBoxSizer* VSB_KeyKill;
	VSB_KeyKill = new wxStaticBoxSizer(new wxStaticBox(WP_Page2Panel, wxID_VSBKEYKILL, _("Písař - KeyKill")), wxVERTICAL);

	wxBoxSizer* HB_KeyKill;
	HB_KeyKill = new wxBoxSizer(wxHORIZONTAL);

	Txt_KeyKillAnims = new wxStaticText(VSB_KeyKill->GetStaticBox(), wxID_TXTKEYKILLANIMS, _("Počet animací:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_KeyKillAnims->Wrap(-1);
	HB_KeyKill->Add(Txt_KeyKillAnims, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_KeyKillAnims = new wxSpinCtrl(VSB_KeyKill->GetStaticBox(), wxID_SPNCTRLKEYKILLANIMS, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_KeyKill->Add(SpnCtrl_KeyKillAnims, 1, wxALL, 5);


	VSB_KeyKill->Add(HB_KeyKill, 0, wxEXPAND, 5);


	WP_Page2Panel->SetSizer(VSB_KeyKill);
	WP_Page2Panel->Layout();
	VSB_KeyKill->Fit(WP_Page2Panel);
	SB_ToolsNotebook->AddPage(WP_Page2Panel, _("a page"), false);
	WP_Page3Panel = new wxPanel(SB_ToolsNotebook, wxID_WPPAGE3PANEL, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxStaticBoxSizer* VSB_Memorize;
	VSB_Memorize = new wxStaticBoxSizer(new wxStaticBox(WP_Page3Panel, wxID_VSBMEMORIZE, _("Pamatovák - Memorize")), wxVERTICAL);

	wxBoxSizer* HB_Memorize;
	HB_Memorize = new wxBoxSizer(wxHORIZONTAL);

	Txt_MemorizeGFX = new wxStaticText(VSB_Memorize->GetStaticBox(), wxID_TXTMEMORIZEGFX, _("Karty GFX:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_MemorizeGFX->Wrap(-1);
	HB_Memorize->Add(Txt_MemorizeGFX, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	TxtCtrl_MemorizeGFX = new wxTextCtrl(VSB_Memorize->GetStaticBox(), wxID_TXTCTRLMEMORIZEGFX, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER | wxTE_RICH | wxTE_RICH2);
	HB_Memorize->Add(TxtCtrl_MemorizeGFX, 1, wxALL, 5);


	VSB_Memorize->Add(HB_Memorize, 0, wxEXPAND, 5);


	WP_Page3Panel->SetSizer(VSB_Memorize);
	WP_Page3Panel->Layout();
	VSB_Memorize->Fit(WP_Page3Panel);
	SB_ToolsNotebook->AddPage(WP_Page3Panel, _("a page"), false);
	WP_Page4Panel = new wxPanel(SB_ToolsNotebook, wxID_WPPAGE4PANEL, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxStaticBoxSizer* VSB_Checkers;
	VSB_Checkers = new wxStaticBoxSizer(new wxStaticBox(WP_Page4Panel, wxID_VSBCHECKERS, _("Dáma - Checkers")), wxVERTICAL);

	wxBoxSizer* HB_Checkers;
	HB_Checkers = new wxBoxSizer(wxHORIZONTAL);


	HB_Checkers->Add(0, 0, 1, wxEXPAND, 5);

	ChcB_SmallChecker = new wxCheckBox(VSB_Checkers->GetStaticBox(), wxID_CHCBSMALLCHECKER, _("Malá Dáma: "), wxDefaultPosition, wxDefaultSize, wxALIGN_RIGHT);
	HB_Checkers->Add(ChcB_SmallChecker, 0, wxALL, 5);

	SplitterSmallCheckerMedals = new wxStaticLine(VSB_Checkers->GetStaticBox(), wxID_SPLITTERSMALLCHECKERMEDALS, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_Checkers->Add(SplitterSmallCheckerMedals, 0, wxEXPAND | wxALL, 5);

	ChcB_CheckerMedals = new wxCheckBox(VSB_Checkers->GetStaticBox(), wxID_CHCBCHECKERMEDALS, _("Získávat medaile: "), wxDefaultPosition, wxDefaultSize, wxALIGN_RIGHT);
	HB_Checkers->Add(ChcB_CheckerMedals, 0, wxALL, 5);


	HB_Checkers->Add(0, 0, 1, wxEXPAND, 5);


	VSB_Checkers->Add(HB_Checkers, 0, wxEXPAND, 5);


	WP_Page4Panel->SetSizer(VSB_Checkers);
	WP_Page4Panel->Layout();
	VSB_Checkers->Fit(WP_Page4Panel);
	SB_ToolsNotebook->AddPage(WP_Page4Panel, _("a page"), false);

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

P_ExeMiniGamePanel::~P_ExeMiniGamePanel()
{}

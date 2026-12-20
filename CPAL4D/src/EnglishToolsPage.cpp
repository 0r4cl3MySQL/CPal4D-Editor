#include "EnglishToolsPage.h"

///////////////////////////////////////////////////////////////////////////

P_MiniGameEnglishPanel::P_MiniGameEnglishPanel(wxWindow* parent, wxWindowID id, const wxPoint& pos, const wxSize& size, long style, const wxString& name) : wxPanel(parent, id, pos, size, style, name)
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

	wxBoxSizer* HB_GameType;
	HB_GameType = new wxBoxSizer(wxHORIZONTAL);

	Txt_GameType = new wxStaticText(VSB_LevelManagementSizer->GetStaticBox(), wxID_TXTGAMETYPE, _("Typ hry:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_GameType->Wrap(-1);
	HB_GameType->Add(Txt_GameType, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxString ChC_GameTypeChoices[] = { _("Výuka"), _("Zkoušení") };
	int ChC_GameTypeNChoices = sizeof(ChC_GameTypeChoices) / sizeof(wxString);
	ChC_GameType = new wxChoice(VSB_LevelManagementSizer->GetStaticBox(), wxID_CHCGAMETYPE, wxDefaultPosition, wxDefaultSize, ChC_GameTypeNChoices, ChC_GameTypeChoices, 0);
	ChC_GameType->SetSelection(0);
	HB_GameType->Add(ChC_GameType, 1, wxALL, 5);


	VB_LevelToolsSizer->Add(HB_GameType, 0, wxEXPAND, 5);

	SplitterTypGame = new wxStaticLine(VSB_LevelManagementSizer->GetStaticBox(), wxID_SPLITTERTYPEGAME, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_LevelToolsSizer->Add(SplitterTypGame, 0, wxEXPAND | wxALL, 5);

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


	VB_LevelToolsSizer->Add(VB_TimeGridSizer, 0, wxEXPAND, 5);


	VSB_LevelManagementSizer->Add(VB_LevelToolsSizer, 1, wxEXPAND, 5);


	VB_MainPanelSizer->Add(VSB_LevelManagementSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_ToolsPanelSizer;
	VSB_ToolsPanelSizer = new wxStaticBoxSizer(new wxStaticBox(this, wxID_VSBTOOLSPANELSIZER, _("Panel nástrojů")), wxVERTICAL);

	LstB_Items = new wxListBox(VSB_ToolsPanelSizer->GetStaticBox(), wxID_LSTBITEMS, wxDefaultPosition, wxDefaultSize, 0, NULL, wxLB_ALWAYS_SB);
	LstB_Items->SetMinSize(wxSize(-1, 180));

	VSB_ToolsPanelSizer->Add(LstB_Items, 1, wxALL | wxEXPAND, 5);

	wxBoxSizer* HB_TajenkaControls;
	HB_TajenkaControls = new wxBoxSizer(wxHORIZONTAL);

	Btn_Add = new wxButton(VSB_ToolsPanelSizer->GetStaticBox(), wxID_BTNADD, _("Přidat"), wxDefaultPosition, wxDefaultSize, 0);
	HB_TajenkaControls->Add(Btn_Add, 1, wxALL, 5);

	SplitterAddRemove = new wxStaticLine(VSB_ToolsPanelSizer->GetStaticBox(), wxID_SPLITTERADDREMOVE, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_TajenkaControls->Add(SplitterAddRemove, 0, wxEXPAND | wxALL, 5);

	Btn_Remove = new wxButton(VSB_ToolsPanelSizer->GetStaticBox(), wxID_BTNREMOVE, _("Odebrat"), wxDefaultPosition, wxDefaultSize, 0);
	HB_TajenkaControls->Add(Btn_Remove, 1, wxALL, 5);


	VSB_ToolsPanelSizer->Add(HB_TajenkaControls, 0, wxEXPAND, 5);

	SplitterControlID = new wxStaticLine(VSB_ToolsPanelSizer->GetStaticBox(), wxID_SPLITTERCONTROLSID, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_ToolsPanelSizer->Add(SplitterControlID, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_TextLine;
	HB_TextLine = new wxBoxSizer(wxHORIZONTAL);

	Txt_En = new wxStaticText(VSB_ToolsPanelSizer->GetStaticBox(), wxID_TXTEN, _("Text Anglicky:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_En->Wrap(-1);
	HB_TextLine->Add(Txt_En, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	TxtCtrl_TXTEN = new wxTextCtrl(VSB_ToolsPanelSizer->GetStaticBox(), wxID_TXTCTRLTXTEN, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER | wxTE_RICH | wxTE_RICH2);
	HB_TextLine->Add(TxtCtrl_TXTEN, 1, wxALL, 5);

	Txt_EnId = new wxStaticText(VSB_ToolsPanelSizer->GetStaticBox(), wxID_TXTENID, _("ID:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_EnId->Wrap(-1);
	HB_TextLine->Add(Txt_EnId, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_EnId = new wxSpinCtrl(VSB_ToolsPanelSizer->GetStaticBox(), wxID_SPNCTRLENID, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 9999, 0);
	HB_TextLine->Add(SpnCtrl_EnId, 0, wxALL, 5);

	SplitterTxtLineId = new wxStaticLine(VSB_ToolsPanelSizer->GetStaticBox(), wxID_SPLITTERTXTLINEID, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_TextLine->Add(SplitterTxtLineId, 0, wxEXPAND | wxALL, 5);

	Txt_Cz = new wxStaticText(VSB_ToolsPanelSizer->GetStaticBox(), wxID_TXTCZ, _("Text Česky:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_Cz->Wrap(-1);
	HB_TextLine->Add(Txt_Cz, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	TxtCtrl_TXTCZ = new wxTextCtrl(VSB_ToolsPanelSizer->GetStaticBox(), wxID_TXTCTRLTXTCZ, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER | wxTE_RICH | wxTE_RICH2);
	HB_TextLine->Add(TxtCtrl_TXTCZ, 1, wxALL, 5);

	Txt_CzId = new wxStaticText(VSB_ToolsPanelSizer->GetStaticBox(), wxID_TXTCZID, _("ID:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_CzId->Wrap(-1);
	HB_TextLine->Add(Txt_CzId, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_CzId = new wxSpinCtrl(VSB_ToolsPanelSizer->GetStaticBox(), wxID_SPNCTRLCZID, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 9999, 0);
	HB_TextLine->Add(SpnCtrl_CzId, 0, wxALL, 5);


	VSB_ToolsPanelSizer->Add(HB_TextLine, 0, wxEXPAND, 5);

	SplitterTxtLinks = new wxStaticLine(VSB_ToolsPanelSizer->GetStaticBox(), wxID_SPLITTERTXTLINKS, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_ToolsPanelSizer->Add(SplitterTxtLinks, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_Links;
	HB_Links = new wxBoxSizer(wxHORIZONTAL);

	Txt_CbxLink = new wxStaticText(VSB_ToolsPanelSizer->GetStaticBox(), wxID_TXTCBXLINK, _("Vazby kolize:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_CbxLink->Wrap(-1);
	HB_Links->Add(Txt_CbxLink, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_CbxLink = new wxSpinCtrl(VSB_ToolsPanelSizer->GetStaticBox(), wxID_SPNCTRLCBXLINK, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_Links->Add(SpnCtrl_CbxLink, 1, wxALL, 5);

	SplitterCbxAns = new wxStaticLine(VSB_ToolsPanelSizer->GetStaticBox(), wxID_SPLITTERCBXANS, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_Links->Add(SplitterCbxAns, 0, wxEXPAND | wxALL, 5);

	Txt_AnsLink = new wxStaticText(VSB_ToolsPanelSizer->GetStaticBox(), wxID_TXTANSLINK, _("Vazba ANS:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_AnsLink->Wrap(-1);
	HB_Links->Add(Txt_AnsLink, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_AnsLink = new wxSpinCtrl(VSB_ToolsPanelSizer->GetStaticBox(), wxID_SPNCTRLANSLINK, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_Links->Add(SpnCtrl_AnsLink, 1, wxALL, 5);

	SplitterAnsDs = new wxStaticLine(VSB_ToolsPanelSizer->GetStaticBox(), wxID_SPLITTERANSDS, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_Links->Add(SplitterAnsDs, 0, wxEXPAND | wxALL, 5);

	Txt_DsLink = new wxStaticText(VSB_ToolsPanelSizer->GetStaticBox(), wxID_TXTDSLINK, _("Vazba DS:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_DsLink->Wrap(-1);
	HB_Links->Add(Txt_DsLink, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_DsLink = new wxSpinCtrl(VSB_ToolsPanelSizer->GetStaticBox(), wxID_SPNCTRLDSLINK, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_Links->Add(SpnCtrl_DsLink, 0, wxALL, 5);

	SplitterDsIcon = new wxStaticLine(VSB_ToolsPanelSizer->GetStaticBox(), wxID_SPLITTERDSICON, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_Links->Add(SplitterDsIcon, 0, wxEXPAND | wxALL, 5);

	Txt_IconLink = new wxStaticText(VSB_ToolsPanelSizer->GetStaticBox(), wxID_TXTICONLINK, _("Vazba Ikona:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_IconLink->Wrap(-1);
	HB_Links->Add(Txt_IconLink, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_IconLink = new wxSpinCtrl(VSB_ToolsPanelSizer->GetStaticBox(), wxID_SPNCTRLICONLINK, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_Links->Add(SpnCtrl_IconLink, 0, wxALL, 5);


	VSB_ToolsPanelSizer->Add(HB_Links, 0, wxEXPAND, 5);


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

P_MiniGameEnglishPanel::~P_MiniGameEnglishPanel()
{}
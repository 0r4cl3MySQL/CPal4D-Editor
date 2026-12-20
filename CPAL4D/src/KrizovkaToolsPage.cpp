#include "KrizovkaToolsPage.h"

///////////////////////////////////////////////////////////////////////////

P_MiniGameKrizovkaPanel::P_MiniGameKrizovkaPanel(wxWindow* parent, wxWindowID id, const wxPoint& pos, const wxSize& size, long style, const wxString& name) : wxPanel(parent, id, pos, size, style, name)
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

	SplittterEnableKrizovka = new wxStaticLine(VSB_LevelManagementSizer->GetStaticBox(), wxID_SPLITTERENABLEKRIZOVKA, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_ActiveLevelSizer->Add(SplittterEnableKrizovka, 0, wxEXPAND | wxALL, 5);

	ChcB_EnableKrizovka = new wxCheckBox(VSB_LevelManagementSizer->GetStaticBox(), wxID_CHCBENABLEKRIZOVKA, _("Povolit Křížovku: "), wxDefaultPosition, wxDefaultSize, wxALIGN_RIGHT);
	HB_ActiveLevelSizer->Add(ChcB_EnableKrizovka, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);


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

	wxStaticBoxSizer* VSB_ToolsPanelSizer;
	VSB_ToolsPanelSizer = new wxStaticBoxSizer(new wxStaticBox(this, wxID_VSBTOOLSPANELSIZER, _("Panel nástrojů")), wxVERTICAL);

	wxBoxSizer* HB_Tajenka;
	HB_Tajenka = new wxBoxSizer(wxHORIZONTAL);

	Txt_Tajenka = new wxStaticText(VSB_ToolsPanelSizer->GetStaticBox(), wxID_TXTTAJENKA, _("Tajenka:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_Tajenka->Wrap(-1);
	HB_Tajenka->Add(Txt_Tajenka, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	TxtCtrl_Tajenka = new wxTextCtrl(VSB_ToolsPanelSizer->GetStaticBox(), wxID_TXTCTRLTAJENKA, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_READONLY | wxTE_RICH | wxTE_RICH2);
	HB_Tajenka->Add(TxtCtrl_Tajenka, 1, wxALL, 5);


	VSB_ToolsPanelSizer->Add(HB_Tajenka, 0, wxEXPAND, 5);

	LstB_Tajenka = new wxListBox(VSB_ToolsPanelSizer->GetStaticBox(), wxID_LSTBTAJENKA, wxDefaultPosition, wxDefaultSize, 0, NULL, wxLB_ALWAYS_SB);
	LstB_Tajenka->SetMinSize(wxSize(-1, 180));

	VSB_ToolsPanelSizer->Add(LstB_Tajenka, 1, wxALL | wxEXPAND, 5);

	wxBoxSizer* HB_TajenkaControls;
	HB_TajenkaControls = new wxBoxSizer(wxHORIZONTAL);

	Btn_AddWord = new wxButton(VSB_ToolsPanelSizer->GetStaticBox(), wxID_BTNADDWORD, _("Přidat slovo"), wxDefaultPosition, wxDefaultSize, 0);
	HB_TajenkaControls->Add(Btn_AddWord, 1, wxALL, 5);

	SplitterAddRemove = new wxStaticLine(VSB_ToolsPanelSizer->GetStaticBox(), wxID_SPLITTERADDREMOVE, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_TajenkaControls->Add(SplitterAddRemove, 0, wxEXPAND | wxALL, 5);

	Btn_RemoveWord = new wxButton(VSB_ToolsPanelSizer->GetStaticBox(), wxID_BTNREMOVEWORD, _("Odebrat slovo"), wxDefaultPosition, wxDefaultSize, 0);
	HB_TajenkaControls->Add(Btn_RemoveWord, 1, wxALL, 5);

	SplitterRemoveMoveUp = new wxStaticLine(VSB_ToolsPanelSizer->GetStaticBox(), wxID_SPLITTEREMOVEMOVEUP, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_TajenkaControls->Add(SplitterRemoveMoveUp, 0, wxEXPAND | wxALL, 5);

	Btn_MoveUp = new wxButton(VSB_ToolsPanelSizer->GetStaticBox(), wxID_BTNMOVEUP, _("Posunout nahoru"), wxDefaultPosition, wxDefaultSize, 0);
	HB_TajenkaControls->Add(Btn_MoveUp, 1, wxALL, 5);

	SplitterMoveUpDown = new wxStaticLine(VSB_ToolsPanelSizer->GetStaticBox(), wxID_SPLITTERMOVEUPDOWN, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_TajenkaControls->Add(SplitterMoveUpDown, 0, wxEXPAND | wxALL, 5);

	Btn_MoveDown = new wxButton(VSB_ToolsPanelSizer->GetStaticBox(), wxID_BTNMOVEDOWN, _("Posunout dolů"), wxDefaultPosition, wxDefaultSize, 0);
	HB_TajenkaControls->Add(Btn_MoveDown, 1, wxALL, 5);


	VSB_ToolsPanelSizer->Add(HB_TajenkaControls, 0, wxEXPAND, 5);

	SplitterControlID = new wxStaticLine(VSB_ToolsPanelSizer->GetStaticBox(), wxID_SPLITTERCONTROLSID, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_ToolsPanelSizer->Add(SplitterControlID, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_TextLine;
	HB_TextLine = new wxBoxSizer(wxHORIZONTAL);

	Txt_LineText = new wxStaticText(VSB_ToolsPanelSizer->GetStaticBox(), wxID_TXTLINETEXT, _("Text řádku:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_LineText->Wrap(-1);
	HB_TextLine->Add(Txt_LineText, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	TxtCtrl_LineText = new wxTextCtrl(VSB_ToolsPanelSizer->GetStaticBox(), wxID_TXTCTRLLINETEXT, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER | wxTE_RICH | wxTE_RICH2);
	HB_TextLine->Add(TxtCtrl_LineText, 1, wxALL, 5);

	SplitterTxtLineId = new wxStaticLine(VSB_ToolsPanelSizer->GetStaticBox(), wxID_SPLITTERTXTLINEID, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_TextLine->Add(SplitterTxtLineId, 0, wxEXPAND | wxALL, 5);

	Txt_TxfID = new wxStaticText(VSB_ToolsPanelSizer->GetStaticBox(), wxID_TXTTXFID, _("TXF ID:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_TxfID->Wrap(-1);
	HB_TextLine->Add(Txt_TxfID, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_TxfId = new wxSpinCtrl(VSB_ToolsPanelSizer->GetStaticBox(), wxID_SPNCTRLTXFID, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 9999, 0);
	HB_TextLine->Add(SpnCtrl_TxfId, 0, wxALL, 5);


	VSB_ToolsPanelSizer->Add(HB_TextLine, 0, wxEXPAND, 5);

	SplitterTextLinks = new wxStaticLine(VSB_ToolsPanelSizer->GetStaticBox(), wxID_SPLITTERTEXTLINKS, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_ToolsPanelSizer->Add(SplitterTextLinks, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_Links;
	HB_Links = new wxBoxSizer(wxHORIZONTAL);

	Txt_HitPlace = new wxStaticText(VSB_ToolsPanelSizer->GetStaticBox(), wxID_TXTHITPLACE, _("Pozice protnutí:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_HitPlace->Wrap(-1);
	HB_Links->Add(Txt_HitPlace, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_HitPlace = new wxSpinCtrl(VSB_ToolsPanelSizer->GetStaticBox(), wxID_SPNCTRLHITPLACE, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_Links->Add(SpnCtrl_HitPlace, 1, wxALL, 5);

	SplitterHitPlaceID = new wxStaticLine(VSB_ToolsPanelSizer->GetStaticBox(), wxID_SPLITTERHITPLACEID, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_Links->Add(SplitterHitPlaceID, 0, wxEXPAND | wxALL, 5);

	Txt_IconId = new wxStaticText(VSB_ToolsPanelSizer->GetStaticBox(), wxID_TXTICONID, _("ID Ikony:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_IconId->Wrap(-1);
	HB_Links->Add(Txt_IconId, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_IconId = new wxSpinCtrl(VSB_ToolsPanelSizer->GetStaticBox(), wxID_SPNCTRLICONID, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_Links->Add(SpnCtrl_IconId, 1, wxALL, 5);


	VSB_ToolsPanelSizer->Add(HB_Links, 0, wxEXPAND, 5);

	SplitterLinksGfx = new wxStaticLine(VSB_ToolsPanelSizer->GetStaticBox(), wxID_SPLITTERLINKSGFX, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_ToolsPanelSizer->Add(SplitterLinksGfx, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_GFXIcon;
	HB_GFXIcon = new wxBoxSizer(wxHORIZONTAL);

	Txt_GfxIcon = new wxStaticText(VSB_ToolsPanelSizer->GetStaticBox(), wxID_TXTGFXICON, _("GFX soubor ikon:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_GfxIcon->Wrap(-1);
	HB_GFXIcon->Add(Txt_GfxIcon, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	TxtCtrl_GfxIcon = new wxTextCtrl(VSB_ToolsPanelSizer->GetStaticBox(), wxID_TXTCTRLGFXICON, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER | wxTE_RICH | wxTE_RICH2);
	HB_GFXIcon->Add(TxtCtrl_GfxIcon, 1, wxALL, 5);


	VSB_ToolsPanelSizer->Add(HB_GFXIcon, 0, wxEXPAND, 5);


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

P_MiniGameKrizovkaPanel::~P_MiniGameKrizovkaPanel()
{}
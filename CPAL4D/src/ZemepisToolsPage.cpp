#include "ZemepisToolsPage.h"

///////////////////////////////////////////////////////////////////////////

P_MiniGameZemepisPanel::P_MiniGameZemepisPanel(wxWindow* parent, wxWindowID id, const wxPoint& pos, const wxSize& size, long style, const wxString& name) : wxPanel(parent, id, pos, size, style, name)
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

	Txt_ActiveLevelTitle = new wxStaticText(VSB_LevelManagementSizer->GetStaticBox(), wxID_TXTACTIVELEVELTITLE, _("Vybraná mapa:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ActiveLevelTitle->Wrap(-1);
	HB_ActiveLevelSizer->Add(Txt_ActiveLevelTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxArrayString ChC_LevelSelectChoices;
	ChC_LevelSelect = new wxChoice(VSB_LevelManagementSizer->GetStaticBox(), wxID_CHCLEVELSELECT, wxDefaultPosition, wxDefaultSize, ChC_LevelSelectChoices, 0);
	ChC_LevelSelect->SetSelection(0);
	HB_ActiveLevelSizer->Add(ChC_LevelSelect, 1, wxALL, 5);


	VB_LevelToolsSizer->Add(HB_ActiveLevelSizer, 0, wxEXPAND, 5);

	SplitterLevelGFX = new wxStaticLine(VSB_LevelManagementSizer->GetStaticBox(), wxID_SPLITTERLEVELGFX, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_LevelToolsSizer->Add(SplitterLevelGFX, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_GFXFrame;
	HB_GFXFrame = new wxBoxSizer(wxHORIZONTAL);

	Txt_GFXFrame = new wxStaticText(VSB_LevelManagementSizer->GetStaticBox(), wxID_TXTGFXFRAME, _("GFX Frame mapy:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_GFXFrame->Wrap(-1);
	HB_GFXFrame->Add(Txt_GFXFrame, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_GFXFrame = new wxSpinCtrl(VSB_LevelManagementSizer->GetStaticBox(), wxID_SPNCTRLGFXFRAME, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 99, 0);
	HB_GFXFrame->Add(SpnCtrl_GFXFrame, 1, wxALL, 5);


	VB_LevelToolsSizer->Add(HB_GFXFrame, 1, wxEXPAND, 5);

	SplitterLevelControls = new wxStaticLine(VSB_LevelManagementSizer->GetStaticBox(), wxID_SPLITTERLEVELCONTROLS, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_LevelToolsSizer->Add(SplitterLevelControls, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_LevelControlsSizer;
	HB_LevelControlsSizer = new wxBoxSizer(wxHORIZONTAL);


	HB_LevelControlsSizer->Add(0, 0, 1, wxEXPAND, 5);

	Btn_AddLevel = new wxButton(VSB_LevelManagementSizer->GetStaticBox(), wxID_BTNADDLEVEL, _("Přidat mapu"), wxDefaultPosition, wxDefaultSize, 0);
	HB_LevelControlsSizer->Add(Btn_AddLevel, 0, wxALL, 5);

	SplitterAddDuplicateLayer = new wxStaticLine(VSB_LevelManagementSizer->GetStaticBox(), wxID_SPLITTERADDDUPLICATELAYER, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_LevelControlsSizer->Add(SplitterAddDuplicateLayer, 0, wxEXPAND | wxALL, 5);

	Btn_DuplicateLevel = new wxButton(VSB_LevelManagementSizer->GetStaticBox(), wxID_BTNDUPLICATELEVEL, _("Duplikovat"), wxDefaultPosition, wxDefaultSize, 0);
	HB_LevelControlsSizer->Add(Btn_DuplicateLevel, 0, wxALL, 5);

	SplitterDuplicateRemoveLevel = new wxStaticLine(VSB_LevelManagementSizer->GetStaticBox(), wxID_SPLITTERDUPLICATEREMOVELAYER, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_LevelControlsSizer->Add(SplitterDuplicateRemoveLevel, 0, wxEXPAND | wxALL, 5);

	Btn_RemoveLevel = new wxButton(VSB_LevelManagementSizer->GetStaticBox(), wxID_BTNREMOVELEVEL, _("Smazat mapu"), wxDefaultPosition, wxDefaultSize, 0);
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


	VB_LevelToolsSizer->Add(VB_TimeGridSizer, 0, wxEXPAND, 5);


	VSB_LevelManagementSizer->Add(VB_LevelToolsSizer, 1, wxEXPAND, 5);


	VB_MainPanelSizer->Add(VSB_LevelManagementSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_ToolsPanelSizer;
	VSB_ToolsPanelSizer = new wxStaticBoxSizer(new wxStaticBox(this, wxID_VSBTOOLSPANELSIZER, _("Nastavení mapy")), wxVERTICAL);

	WP_MapsPanel = new wxPanel(VSB_ToolsPanelSizer->GetStaticBox(), wxID_WPMAPSPANEL, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_Panel1Sizer;
	VB_Panel1Sizer = new wxBoxSizer(wxVERTICAL);

	LstB_PointsList = new wxListBox(WP_MapsPanel, wxID_LSTBPOINTSLIST, wxDefaultPosition, wxSize(-1, 150), 0, NULL, wxLB_ALWAYS_SB);
	VB_Panel1Sizer->Add(LstB_PointsList, 1, wxALL | wxEXPAND, 5);

	wxBoxSizer* HB_MapText;
	HB_MapText = new wxBoxSizer(wxHORIZONTAL);

	Txt_MapText = new wxStaticText(WP_MapsPanel, wxID_TXTMAPTEXT, _("Text na mapě:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_MapText->Wrap(-1);
	HB_MapText->Add(Txt_MapText, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	TxtCtrl_MapText = new wxTextCtrl(WP_MapsPanel, wxID_TXTMAPTEXT, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_READONLY | wxTE_RICH | wxTE_RICH2);
	HB_MapText->Add(TxtCtrl_MapText, 1, wxALL, 5);

	SplitterMapTextChange = new wxStaticLine(WP_MapsPanel, wxID_SPLITTERMAPTEXTCHANGE, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_MapText->Add(SplitterMapTextChange, 0, wxEXPAND | wxALL, 5);

	wxArrayString ChC_MapTextChangeChoices;
	ChC_MapTextChange = new wxChoice(WP_MapsPanel, wxID_CHCMAPTEXTCHANGE, wxDefaultPosition, wxDefaultSize, ChC_MapTextChangeChoices, 0);
	ChC_MapTextChange->SetSelection(0);
	HB_MapText->Add(ChC_MapTextChange, 0, wxALL, 5);

	Btn_MapTextChange = new wxButton(WP_MapsPanel, wxID_CHCMAPTEXTCHANGE, _("Změnit"), wxDefaultPosition, wxDefaultSize, 0);
	HB_MapText->Add(Btn_MapTextChange, 0, wxALL, 5);


	VB_Panel1Sizer->Add(HB_MapText, 0, wxEXPAND, 5);

	SplitterMapTextPos = new wxStaticLine(WP_MapsPanel, wxID_SPLITTERMAPTEXTPOS, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_Panel1Sizer->Add(SplitterMapTextPos, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_TextPos;
	HB_TextPos = new wxBoxSizer(wxHORIZONTAL);

	Txt_XPos = new wxStaticText(WP_MapsPanel, wxID_TXTXPOS, _("Pozice X:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_XPos->Wrap(-1);
	HB_TextPos->Add(Txt_XPos, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_Xpos = new wxSpinCtrl(WP_MapsPanel, wxID_SPNCTRLXPOS, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 9999, 0);
	HB_TextPos->Add(SpnCtrl_Xpos, 1, wxALL, 5);

	SplitterXYPos = new wxStaticLine(WP_MapsPanel, wxID_SPLITTERXYPOS, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_TextPos->Add(SplitterXYPos, 0, wxEXPAND | wxALL, 5);

	Txt_YPos = new wxStaticText(WP_MapsPanel, wxID_TXTYPOS, _("Pozice Y:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_YPos->Wrap(-1);
	HB_TextPos->Add(Txt_YPos, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_YPos = new wxSpinCtrl(WP_MapsPanel, wxID_SPNCTRLYPOS, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 9999, 0);
	HB_TextPos->Add(SpnCtrl_YPos, 1, wxALL, 5);


	VB_Panel1Sizer->Add(HB_TextPos, 0, wxEXPAND, 5);

	SplitterMapTextPosAdd = new wxStaticLine(WP_MapsPanel, wxID_SPLITTERMAPTEXTPOSADD, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_Panel1Sizer->Add(SplitterMapTextPosAdd, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_AddText;
	HB_AddText = new wxBoxSizer(wxHORIZONTAL);

	Txt_AddText = new wxStaticText(WP_MapsPanel, wxID_TXTADDTEXT, _("Přidat text:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_AddText->Wrap(-1);
	HB_AddText->Add(Txt_AddText, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	TxtCtrl_AddText = new wxTextCtrl(WP_MapsPanel, wxID_TXTCTRLADDTEXT, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER | wxTE_RICH | wxTE_RICH2);
	HB_AddText->Add(TxtCtrl_AddText, 1, wxALL, 5);

	SplitterAddTextAdd = new wxStaticLine(WP_MapsPanel, wxID_SPLITTERADDTEXTADD, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_AddText->Add(SplitterAddTextAdd, 0, wxEXPAND | wxALL, 5);

	Btn_AddText = new wxButton(WP_MapsPanel, wxID_BTNADDTEXT, _("Přidat"), wxDefaultPosition, wxDefaultSize, 0);
	HB_AddText->Add(Btn_AddText, 0, wxALL, 5);


	VB_Panel1Sizer->Add(HB_AddText, 0, wxEXPAND, 5);


	WP_MapsPanel->SetSizer(VB_Panel1Sizer);
	WP_MapsPanel->Layout();
	VB_Panel1Sizer->Fit(WP_MapsPanel);
	VSB_ToolsPanelSizer->Add(WP_MapsPanel, 1, wxEXPAND | wxALL, 5);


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

P_MiniGameZemepisPanel::~P_MiniGameZemepisPanel()
{}
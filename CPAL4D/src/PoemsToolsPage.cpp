#include "PoemsToolsPage.h"

///////////////////////////////////////////////////////////////////////////


P_MiniGamePoemsPanel::P_MiniGamePoemsPanel(wxWindow* parent, wxWindowID id, const wxPoint& pos, const wxSize& size, long style, const wxString& name) : wxPanel(parent, id, pos, size, style, name)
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

	Txt_ActiveLevelTitle = new wxStaticText(VSB_LevelManagementSizer->GetStaticBox(), wxID_TXTACTIVELEVELTITLE, _("Vybraná básnička:"), wxDefaultPosition, wxDefaultSize, 0);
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

	Btn_AddLevel = new wxButton(VSB_LevelManagementSizer->GetStaticBox(), wxID_BTNADDLEVEL, _("Přidat básničku"), wxDefaultPosition, wxDefaultSize, 0);
	HB_LevelControlsSizer->Add(Btn_AddLevel, 0, wxALL, 5);

	SplitterAddDuplicateLayer = new wxStaticLine(VSB_LevelManagementSizer->GetStaticBox(), wxID_SPLITTERADDDUPLICATELAYER, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_LevelControlsSizer->Add(SplitterAddDuplicateLayer, 0, wxEXPAND | wxALL, 5);

	Btn_DuplicateLevel = new wxButton(VSB_LevelManagementSizer->GetStaticBox(), wxID_BTNDUPLICATELEVEL, _("Duplikovat"), wxDefaultPosition, wxDefaultSize, 0);
	HB_LevelControlsSizer->Add(Btn_DuplicateLevel, 0, wxALL, 5);

	SplitterDuplicateRemoveLevel = new wxStaticLine(VSB_LevelManagementSizer->GetStaticBox(), wxID_SPLITTERDUPLICATEREMOVELAYER, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_LevelControlsSizer->Add(SplitterDuplicateRemoveLevel, 0, wxEXPAND | wxALL, 5);

	Btn_RemoveLevel = new wxButton(VSB_LevelManagementSizer->GetStaticBox(), wxID_BTNREMOVELEVEL, _("Smazat básničku"), wxDefaultPosition, wxDefaultSize, 0);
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
	VSB_ToolsPanelSizer = new wxStaticBoxSizer(new wxStaticBox(this, wxID_VSBTOOLSPANELSIZER, _("Básničky a texty")), wxVERTICAL);

	WP_PoemsPanel = new wxPanel(VSB_ToolsPanelSizer->GetStaticBox(), wxID_WPPOEMSPANEL, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_Panel1Sizer;
	VB_Panel1Sizer = new wxBoxSizer(wxVERTICAL);

	wxStaticBoxSizer* VSB_PoemsSizer;
	VSB_PoemsSizer = new wxStaticBoxSizer(new wxStaticBox(WP_PoemsPanel, wxID_VSBPOEMSSIZER, _("Básničky")), wxVERTICAL);

	wxBoxSizer* HB_PoemsText;
	HB_PoemsText = new wxBoxSizer(wxHORIZONTAL);

	Txt_PoemText = new wxStaticText(VSB_PoemsSizer->GetStaticBox(), wxID_TXTPOEMTEXT, _("Text básničky:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_PoemText->Wrap(-1);
	HB_PoemsText->Add(Txt_PoemText, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	TxtCtrl_PoemText = new wxTextCtrl(VSB_PoemsSizer->GetStaticBox(), wxID_TXTCTRLPOEMTEXT, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_MULTILINE | wxTE_READONLY | wxTE_RICH | wxTE_RICH2);
	HB_PoemsText->Add(TxtCtrl_PoemText, 1, wxALL, 5);

	SplitterPoemTextID = new wxStaticLine(VSB_PoemsSizer->GetStaticBox(), wxID_SPLITTERPOEMTEXTID, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_PoemsText->Add(SplitterPoemTextID, 0, wxEXPAND | wxALL, 5);

	Txt_PoemID = new wxStaticText(VSB_PoemsSizer->GetStaticBox(), wxID_TXTPOEMID, _("ID Textu:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_PoemID->Wrap(-1);
	HB_PoemsText->Add(Txt_PoemID, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_PoemID = new wxSpinCtrl(VSB_PoemsSizer->GetStaticBox(), wxID_SPNCTRLPOEMID, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 9999, 0);
	HB_PoemsText->Add(SpnCtrl_PoemID, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);


	VSB_PoemsSizer->Add(HB_PoemsText, 0, wxEXPAND, 5);

	SplitterPoemTxtAnswer = new wxStaticLine(VSB_PoemsSizer->GetStaticBox(), wxID_SPLITTERPOEMTXTANSWER, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_PoemsSizer->Add(SplitterPoemTxtAnswer, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_AnswerText;
	HB_AnswerText = new wxBoxSizer(wxHORIZONTAL);

	Txt_AnswerText = new wxStaticText(VSB_PoemsSizer->GetStaticBox(), wxID_TXTANSWERTEXT, _("Text odpovědi:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_AnswerText->Wrap(-1);
	HB_AnswerText->Add(Txt_AnswerText, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	TxtCtrl_AnswerText = new wxTextCtrl(VSB_PoemsSizer->GetStaticBox(), wxID_TXTCTRLANSWERTEXT, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_READONLY | wxTE_RICH | wxTE_RICH2);
	HB_AnswerText->Add(TxtCtrl_AnswerText, 1, wxALL, 5);

	SplitterAnswerTextID = new wxStaticLine(VSB_PoemsSizer->GetStaticBox(), wxID_SPLITTERANSWERTEXTID, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_AnswerText->Add(SplitterAnswerTextID, 0, wxEXPAND | wxALL, 5);

	Txt_AnswerID = new wxStaticText(VSB_PoemsSizer->GetStaticBox(), wxID_TXTANSWERID, _("ID Textu:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_AnswerID->Wrap(-1);
	HB_AnswerText->Add(Txt_AnswerID, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_AnswerID = new wxSpinCtrl(VSB_PoemsSizer->GetStaticBox(), wxID_SPNCTRLANSWERID, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 9999, 0);
	HB_AnswerText->Add(SpnCtrl_AnswerID, 0, wxALL, 5);


	VSB_PoemsSizer->Add(HB_AnswerText, 0, wxEXPAND, 5);

	SplitterAnswerExtra = new wxStaticLine(VSB_PoemsSizer->GetStaticBox(), wxID_SPLITTERANSWEREXTRA, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_PoemsSizer->Add(SplitterAnswerExtra, 0, wxEXPAND | wxALL, 5);


	VB_Panel1Sizer->Add(VSB_PoemsSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_ExtraText;
	VSB_ExtraText = new wxStaticBoxSizer(new wxStaticBox(WP_PoemsPanel, wxID_VSBEXTRATEXT, _("Rušivé texty")), wxVERTICAL);

	wxBoxSizer* HB_ExtraTextSelection;
	HB_ExtraTextSelection = new wxBoxSizer(wxHORIZONTAL);

	Txt_ExtraTextSelection = new wxStaticText(VSB_ExtraText->GetStaticBox(), wxID_TXTEXTRATEXTSELECTION, _("Výběr rušivého textu:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ExtraTextSelection->Wrap(-1);
	HB_ExtraTextSelection->Add(Txt_ExtraTextSelection, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxArrayString ChC_ExtraTextSelectionChoices;
	ChC_ExtraTextSelection = new wxChoice(VSB_ExtraText->GetStaticBox(), wxID_CHCEXTRATEXTSELECTION, wxDefaultPosition, wxDefaultSize, ChC_ExtraTextSelectionChoices, 0);
	ChC_ExtraTextSelection->SetSelection(0);
	HB_ExtraTextSelection->Add(ChC_ExtraTextSelection, 1, wxALL, 5);


	VSB_ExtraText->Add(HB_ExtraTextSelection, 1, wxEXPAND, 5);

	SplitterExtraTextSelection = new wxStaticLine(VSB_ExtraText->GetStaticBox(), wxID_SPLITTEREXTRATEXTSELECTION, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_ExtraText->Add(SplitterExtraTextSelection, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_ExtraText;
	HB_ExtraText = new wxBoxSizer(wxHORIZONTAL);

	Txt_ExtraText = new wxStaticText(VSB_ExtraText->GetStaticBox(), wxID_TXTEXTRATEXT, _("Rušivý text:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ExtraText->Wrap(-1);
	HB_ExtraText->Add(Txt_ExtraText, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	TxtCtrl_ExtraText = new wxTextCtrl(VSB_ExtraText->GetStaticBox(), wxID_TXTCTRLEXTRATEXT, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER | wxTE_RICH | wxTE_RICH2);
	HB_ExtraText->Add(TxtCtrl_ExtraText, 1, wxALL, 5);

	SplitterExtraID = new wxStaticLine(VSB_ExtraText->GetStaticBox(), wxID_SPLITTEREXTRAID, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_ExtraText->Add(SplitterExtraID, 0, wxEXPAND | wxALL, 5);

	Txt_ExtraTextID = new wxStaticText(VSB_ExtraText->GetStaticBox(), wxID_TXTEXTRATEXTID, _("ID Textu:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ExtraTextID->Wrap(-1);
	HB_ExtraText->Add(Txt_ExtraTextID, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_ExtraTextID = new wxSpinCtrl(VSB_ExtraText->GetStaticBox(), wxID_SPNCTRLEXTRATEXTID, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 9999, 0);
	HB_ExtraText->Add(SpnCtrl_ExtraTextID, 0, wxALL, 5);


	VSB_ExtraText->Add(HB_ExtraText, 1, wxEXPAND, 5);


	VB_Panel1Sizer->Add(VSB_ExtraText, 1, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_TextSizer;
	VSB_TextSizer = new wxStaticBoxSizer(new wxStaticBox(WP_PoemsPanel, wxID_VSBTEXTSIZER, _("Texty")), wxVERTICAL);

	VSB_TextSizer->SetMinSize(wxSize(-1, 300));
	LstB_WordsList = new wxListBox(VSB_TextSizer->GetStaticBox(), wxID_LSTBWORDSLIST, wxDefaultPosition, wxDefaultSize, 0, NULL, wxLB_ALWAYS_SB);
	VSB_TextSizer->Add(LstB_WordsList, 1, wxALL | wxEXPAND, 5);

	wxBoxSizer* HB_PoemTextType;
	HB_PoemTextType = new wxBoxSizer(wxHORIZONTAL);

	Txt_PoemType = new wxStaticText(VSB_TextSizer->GetStaticBox(), wxID_TXTPOEMTYPE, _("Typ textu:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_PoemType->Wrap(-1);
	HB_PoemTextType->Add(Txt_PoemType, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxString ChC_TextPoemTypeChoices[] = { _("Básnička"), _("Odpověď"), _("Rušivý element") };
	int ChC_TextPoemTypeNChoices = sizeof(ChC_TextPoemTypeChoices) / sizeof(wxString);
	ChC_TextPoemType = new wxChoice(VSB_TextSizer->GetStaticBox(), wxID_CHCTEXTPOEMTYPE, wxDefaultPosition, wxDefaultSize, ChC_TextPoemTypeNChoices, ChC_TextPoemTypeChoices, 0);
	ChC_TextPoemType->SetSelection(0);
	HB_PoemTextType->Add(ChC_TextPoemType, 1, wxALL, 5);


	VSB_TextSizer->Add(HB_PoemTextType, 0, wxEXPAND, 5);

	wxStaticBoxSizer* HSB_AddText;
	HSB_AddText = new wxStaticBoxSizer(new wxStaticBox(VSB_TextSizer->GetStaticBox(), wxID_HSBADDTEXT, _("Básnička/odpověď")), wxHORIZONTAL);

	Txt_NewText = new wxStaticText(HSB_AddText->GetStaticBox(), wxID_TXTNEWTEXT, _("Text básničky/odpovědi:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_NewText->Wrap(-1);
	HSB_AddText->Add(Txt_NewText, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	TxtCtrl_NewText = new wxTextCtrl(HSB_AddText->GetStaticBox(), wxID_TXTCTRLNEWTEXT, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_MULTILINE | wxTE_PROCESS_ENTER | wxTE_RICH | wxTE_RICH2);
	HSB_AddText->Add(TxtCtrl_NewText, 1, wxALL | wxEXPAND, 5);


	VSB_TextSizer->Add(HSB_AddText, 0, wxEXPAND, 5);

	wxBoxSizer* HB_AddTextControls;
	HB_AddTextControls = new wxBoxSizer(wxHORIZONTAL);


	HB_AddTextControls->Add(0, 0, 1, wxEXPAND, 5);

	Btn_AddText = new wxButton(VSB_TextSizer->GetStaticBox(), wxID_BTNADDTEXT, _("Přidat"), wxDefaultPosition, wxDefaultSize, 0);
	HB_AddTextControls->Add(Btn_AddText, 0, wxALL, 5);

	SplitterAddRemoveText = new wxStaticLine(VSB_TextSizer->GetStaticBox(), wxID_SPLITTERADDREMOVETEXT, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_AddTextControls->Add(SplitterAddRemoveText, 0, wxEXPAND | wxALL, 5);

	Btn_RemoveText = new wxButton(VSB_TextSizer->GetStaticBox(), wxID_BTNREMOVETEXT, _("Odebrat"), wxDefaultPosition, wxDefaultSize, 0);
	HB_AddTextControls->Add(Btn_RemoveText, 0, wxALL, 5);


	HB_AddTextControls->Add(0, 0, 1, wxEXPAND, 5);


	VSB_TextSizer->Add(HB_AddTextControls, 0, wxEXPAND, 5);


	VB_Panel1Sizer->Add(VSB_TextSizer, 0, wxEXPAND, 5);


	WP_PoemsPanel->SetSizer(VB_Panel1Sizer);
	WP_PoemsPanel->Layout();
	VB_Panel1Sizer->Fit(WP_PoemsPanel);
	VSB_ToolsPanelSizer->Add(WP_PoemsPanel, 1, wxEXPAND | wxALL, 5);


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

P_MiniGamePoemsPanel::~P_MiniGamePoemsPanel()
{}

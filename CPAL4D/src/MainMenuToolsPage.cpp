#include "MainMenuToolsPage.h"

///////////////////////////////////////////////////////////////////////////

P_MiniGameMainMenuPanel::P_MiniGameMainMenuPanel(wxWindow* parent, wxWindowID id, const wxPoint& pos, const wxSize& size, long style, const wxString& name) : wxPanel(parent, id, pos, size, style, name)
{
	wxBoxSizer* VB_MainPanelSizer;
	VB_MainPanelSizer = new wxBoxSizer(wxVERTICAL);

	wxStaticBoxSizer* VSB_LevelManagementSizer;
	VSB_LevelManagementSizer = new wxStaticBoxSizer(new wxStaticBox(this, wxID_VSBLEVELMANAGEMENTSIZER, _("Správa Hlavního menu")), wxVERTICAL);

	Txt_ActiveFileTitle = new wxStaticText(VSB_LevelManagementSizer->GetStaticBox(), wxID_TXTACTIVEFILETITLE, _("Aktivní soubor:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ActiveFileTitle->Wrap(-1);
	VSB_LevelManagementSizer->Add(Txt_ActiveFileTitle, 0, wxALL, 5);

	wxBoxSizer* VB_LevelToolsSizer;
	VB_LevelToolsSizer = new wxBoxSizer(wxVERTICAL);

	wxBoxSizer* HB_ActiveLevelSizer;
	HB_ActiveLevelSizer = new wxBoxSizer(wxHORIZONTAL);

	LstB_IconsList = new wxListBox(VSB_LevelManagementSizer->GetStaticBox(), wxID_LSTBICONSLIST, wxDefaultPosition, wxDefaultSize, 0, NULL, wxLB_ALWAYS_SB);
	LstB_IconsList->SetMinSize(wxSize(-1, 180));

	HB_ActiveLevelSizer->Add(LstB_IconsList, 1, wxALL | wxEXPAND, 5);


	VB_LevelToolsSizer->Add(HB_ActiveLevelSizer, 0, wxEXPAND, 5);

	wxBoxSizer* HB_LevelControlsSizer;
	HB_LevelControlsSizer = new wxBoxSizer(wxHORIZONTAL);


	HB_LevelControlsSizer->Add(0, 0, 1, wxEXPAND, 5);

	Btn_AddIcon = new wxButton(VSB_LevelManagementSizer->GetStaticBox(), wxID_BTNADDICON, _("Přidat ikonu"), wxDefaultPosition, wxDefaultSize, 0);
	HB_LevelControlsSizer->Add(Btn_AddIcon, 0, wxALL, 5);

	SplitterAddDuplicateLayer = new wxStaticLine(VSB_LevelManagementSizer->GetStaticBox(), wxID_SPLITTERADDDUPLICATELAYER, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_LevelControlsSizer->Add(SplitterAddDuplicateLayer, 0, wxEXPAND | wxALL, 5);

	Btn_RemoveIcon = new wxButton(VSB_LevelManagementSizer->GetStaticBox(), wxID_BTNREMOVEICON, _("Smazat ikonu"), wxDefaultPosition, wxDefaultSize, 0);
	HB_LevelControlsSizer->Add(Btn_RemoveIcon, 0, wxALL, 5);


	HB_LevelControlsSizer->Add(0, 0, 1, wxEXPAND, 5);


	VB_LevelToolsSizer->Add(HB_LevelControlsSizer, 0, wxEXPAND, 5);

	HB_LevelTargetMolecule = new wxStaticLine(VSB_LevelManagementSizer->GetStaticBox(), wxID_HBLEVELTARGETMOLECULE, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_LevelToolsSizer->Add(HB_LevelTargetMolecule, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* VB_TimeGridSizer;
	VB_TimeGridSizer = new wxBoxSizer(wxVERTICAL);

	wxBoxSizer* VB_DeleteLevelSizer;
	VB_DeleteLevelSizer = new wxBoxSizer(wxVERTICAL);

	Btn_DeleteIcons = new wxButton(VSB_LevelManagementSizer->GetStaticBox(), wxID_BTNDELETEICONS, _("Smazat všechny ikony"), wxDefaultPosition, wxDefaultSize, 0);
	VB_DeleteLevelSizer->Add(Btn_DeleteIcons, 0, wxALL | wxALIGN_CENTER_HORIZONTAL, 5);


	VB_TimeGridSizer->Add(VB_DeleteLevelSizer, 0, wxEXPAND, 5);


	VB_LevelToolsSizer->Add(VB_TimeGridSizer, 0, wxEXPAND, 5);


	VSB_LevelManagementSizer->Add(VB_LevelToolsSizer, 1, wxEXPAND, 5);


	VB_MainPanelSizer->Add(VSB_LevelManagementSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_IconProperties;
	VSB_IconProperties = new wxStaticBoxSizer(new wxStaticBox(this, wxID_VSBICONPROPERTIES, _("Vlastnosti ikon")), wxVERTICAL);

	wxBoxSizer* HB_IconId;
	HB_IconId = new wxBoxSizer(wxHORIZONTAL);

	Txt_IconId = new wxStaticText(VSB_IconProperties->GetStaticBox(), wxID_TXTICONID, _("ID Ikony:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_IconId->Wrap(-1);
	HB_IconId->Add(Txt_IconId, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_IconId = new wxSpinCtrl(VSB_IconProperties->GetStaticBox(), wxID_SPNCTRLICONID, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 1, 99, 0);
	HB_IconId->Add(SpnCtrl_IconId, 1, wxALL, 5);


	VSB_IconProperties->Add(HB_IconId, 0, wxEXPAND, 5);

	SplitterIconGfxId = new wxStaticLine(VSB_IconProperties->GetStaticBox(), wxID_SPLITTERICONGFXID, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_IconProperties->Add(SplitterIconGfxId, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_GfxId;
	HB_GfxId = new wxBoxSizer(wxHORIZONTAL);

	Txt_GfxId = new wxStaticText(VSB_IconProperties->GetStaticBox(), wxID_TXTGFXID, _("GFX ID:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_GfxId->Wrap(-1);
	HB_GfxId->Add(Txt_GfxId, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_GfxId = new wxSpinCtrl(VSB_IconProperties->GetStaticBox(), wxID_SPNCTRLGFXID, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_GfxId->Add(SpnCtrl_GfxId, 1, wxALL, 5);


	VSB_IconProperties->Add(HB_GfxId, 0, wxEXPAND, 5);

	SplitterGfxPos = new wxStaticLine(VSB_IconProperties->GetStaticBox(), wxID_SPLITTERGFXPOS, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_IconProperties->Add(SplitterGfxPos, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_Position;
	HB_Position = new wxBoxSizer(wxHORIZONTAL);

	Txt_XPos = new wxStaticText(VSB_IconProperties->GetStaticBox(), wxID_TXTXPOS, _("Pozice X:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_XPos->Wrap(-1);
	HB_Position->Add(Txt_XPos, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_XPos = new wxSpinCtrl(VSB_IconProperties->GetStaticBox(), wxID_SPNCTRLXPOS, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 9999, 0);
	HB_Position->Add(SpnCtrl_XPos, 1, wxALL, 5);

	SplitterXYPos = new wxStaticLine(VSB_IconProperties->GetStaticBox(), wxID_SPLITTERXYPOS, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_Position->Add(SplitterXYPos, 0, wxEXPAND | wxALL, 5);

	Txt_YPos = new wxStaticText(VSB_IconProperties->GetStaticBox(), wxID_TXTYPOS, _("Pozice Y:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_YPos->Wrap(-1);
	HB_Position->Add(Txt_YPos, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_YPos = new wxSpinCtrl(VSB_IconProperties->GetStaticBox(), wxID_SPNCTRLYPOS, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 9999, 0);
	HB_Position->Add(SpnCtrl_YPos, 1, wxALL, 5);


	VSB_IconProperties->Add(HB_Position, 0, wxEXPAND, 5);

	SplitterXYPosIcon = new wxStaticLine(VSB_IconProperties->GetStaticBox(), wxID_SPLITTERXYPOSICON, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_IconProperties->Add(SplitterXYPosIcon, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_IconTxt;
	HB_IconTxt = new wxBoxSizer(wxHORIZONTAL);

	Txt_IconText = new wxStaticText(VSB_IconProperties->GetStaticBox(), wxID_TXTICONTEXT, _("Text ikony:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_IconText->Wrap(-1);
	HB_IconTxt->Add(Txt_IconText, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	TxtCtrl_IconText = new wxTextCtrl(VSB_IconProperties->GetStaticBox(), wxID_TXTCTRLICONTEXT, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER | wxTE_RICH | wxTE_RICH2);
	HB_IconTxt->Add(TxtCtrl_IconText, 1, wxALL, 5);

	SplitterIconTxtId = new wxStaticLine(VSB_IconProperties->GetStaticBox(), wxID_SPLITTERICONTXTID, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_IconTxt->Add(SplitterIconTxtId, 0, wxEXPAND | wxALL, 5);

	Txt_TextId = new wxStaticText(VSB_IconProperties->GetStaticBox(), wxID_TXTTEXTID, _("ID:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_TextId->Wrap(-1);
	HB_IconTxt->Add(Txt_TextId, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_TextId = new wxSpinCtrl(VSB_IconProperties->GetStaticBox(), wxID_SPNCTRLTEXTID, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 9999, 0);
	HB_IconTxt->Add(SpnCtrl_TextId, 0, wxALL, 5);

	SplitterIconIdAdd = new wxStaticLine(VSB_IconProperties->GetStaticBox(), wxID_SPLITTERICONIDADD, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_IconTxt->Add(SplitterIconIdAdd, 0, wxEXPAND | wxALL, 5);

	Btn_AddText = new wxButton(VSB_IconProperties->GetStaticBox(), wxID_BTNADDTEXT, _("Přidat název"), wxDefaultPosition, wxDefaultSize, 0);
	HB_IconTxt->Add(Btn_AddText, 0, wxALL, 5);


	VSB_IconProperties->Add(HB_IconTxt, 0, wxEXPAND, 5);

	SplitterIconTxtType = new wxStaticLine(VSB_IconProperties->GetStaticBox(), wxID_SPLITTERICONTXTTYPE, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_IconProperties->Add(SplitterIconTxtType, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_GameType;
	HB_GameType = new wxBoxSizer(wxHORIZONTAL);

	Txt_GameType = new wxStaticText(VSB_IconProperties->GetStaticBox(), wxID_TXTGAMETYPE, _("Typ hry:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_GameType->Wrap(-1);
	HB_GameType->Add(Txt_GameType, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxArrayString ChC_GameTypeChoices;
	ChC_GameType = new wxChoice(VSB_IconProperties->GetStaticBox(), wxID_CHCGAMETYPE, wxDefaultPosition, wxDefaultSize, ChC_GameTypeChoices, 0);
	ChC_GameType->SetSelection(0);
	HB_GameType->Add(ChC_GameType, 1, wxALL, 5);


	VSB_IconProperties->Add(HB_GameType, 0, wxEXPAND, 5);

	SplitterTypeScale = new wxStaticLine(VSB_IconProperties->GetStaticBox(), wxID_SPLITTERTYPESCALE, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_IconProperties->Add(SplitterTypeScale, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_Section;
	HB_Section = new wxBoxSizer(wxHORIZONTAL);

	Txt_Section = new wxStaticText(VSB_IconProperties->GetStaticBox(), wxID_TXTSECTION, _("Sekce:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_Section->Wrap(-1);
	HB_Section->Add(Txt_Section, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxArrayString ChC_SectionChoices;
	ChC_Section = new wxChoice(VSB_IconProperties->GetStaticBox(), wxID_CHCSECTION, wxDefaultPosition, wxDefaultSize, ChC_SectionChoices, 0);
	ChC_Section->SetSelection(0);
	HB_Section->Add(ChC_Section, 1, wxALL, 5);


	VSB_IconProperties->Add(HB_Section, 0, wxEXPAND, 5);


	VB_MainPanelSizer->Add(VSB_IconProperties, 0, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_IconPreview;
	VSB_IconPreview = new wxStaticBoxSizer(new wxStaticBox(this, wxID_VSBICONPREVIEW, _("Náhled ikony")), wxVERTICAL);

	wxBoxSizer* VB_IconMainSizer;
	VB_IconMainSizer = new wxBoxSizer(wxVERTICAL);

	WP_IconPanel = new wxPanel(VSB_IconPreview->GetStaticBox(), wxID_WPICONPANEL, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_IconPanelSizer;
	VB_IconPanelSizer = new wxBoxSizer(wxVERTICAL);

	VB_IconPanelSizer->SetMinSize(wxSize(-1, 300));
	Bmp_IconPreview = new wxStaticBitmap(WP_IconPanel, wxID_BMPICONPREVIEW, wxNullBitmap, wxDefaultPosition, wxDefaultSize, 0);
	VB_IconPanelSizer->Add(Bmp_IconPreview, 1, wxALL | wxEXPAND, 5);


	WP_IconPanel->SetSizer(VB_IconPanelSizer);
	WP_IconPanel->Layout();
	VB_IconPanelSizer->Fit(WP_IconPanel);
	VB_IconMainSizer->Add(WP_IconPanel, 1, wxEXPAND | wxALL, 5);


	VSB_IconPreview->Add(VB_IconMainSizer, 1, wxEXPAND, 5);


	VB_MainPanelSizer->Add(VSB_IconPreview, 1, wxEXPAND, 5);

	Btn_BackToRom = new wxButton(this, wxID_BTNBACKTOROM, _("Zpět do ROM editoru"), wxDefaultPosition, wxDefaultSize, 0);
	VB_MainPanelSizer->Add(Btn_BackToRom, 0, wxALL | wxALIGN_CENTER_HORIZONTAL, 5);


	this->SetSizer(VB_MainPanelSizer);
	this->Layout();
	VB_MainPanelSizer->Fit(this);
}

P_MiniGameMainMenuPanel::~P_MiniGameMainMenuPanel()
{}
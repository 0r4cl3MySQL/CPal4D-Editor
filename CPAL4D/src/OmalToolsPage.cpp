#include "OmalToolsPage.h"

///////////////////////////////////////////////////////////////////////////

P_MiniGameOmalPanel::P_MiniGameOmalPanel(wxWindow* parent, wxWindowID id, const wxPoint& pos, const wxSize& size, long style, const wxString& name) : wxPanel(parent, id, pos, size, style, name)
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

	Txt_ActiveLevelTitle = new wxStaticText(VSB_LevelManagementSizer->GetStaticBox(), wxID_TXTACTIVELEVELTITLE, _("Aktivní obrázek:"), wxDefaultPosition, wxDefaultSize, 0);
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

	Btn_AddLevel = new wxButton(VSB_LevelManagementSizer->GetStaticBox(), wxID_BTNADDLEVEL, _("Přidat obrázek"), wxDefaultPosition, wxDefaultSize, 0);
	HB_LevelControlsSizer->Add(Btn_AddLevel, 0, wxALL, 5);

	SplitterAddDuplicateLayer = new wxStaticLine(VSB_LevelManagementSizer->GetStaticBox(), wxID_SPLITTERADDDUPLICATELAYER, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_LevelControlsSizer->Add(SplitterAddDuplicateLayer, 0, wxEXPAND | wxALL, 5);

	Btn_DuplicateLevel = new wxButton(VSB_LevelManagementSizer->GetStaticBox(), wxID_BTNDUPLICATELEVEL, _("Duplikovat"), wxDefaultPosition, wxDefaultSize, 0);
	HB_LevelControlsSizer->Add(Btn_DuplicateLevel, 0, wxALL, 5);

	SplitterDuplicateRemoveLevel = new wxStaticLine(VSB_LevelManagementSizer->GetStaticBox(), wxID_SPLITTERDUPLICATEREMOVELAYER, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_LevelControlsSizer->Add(SplitterDuplicateRemoveLevel, 0, wxEXPAND | wxALL, 5);

	Btn_RemoveLevel = new wxButton(VSB_LevelManagementSizer->GetStaticBox(), wxID_BTNREMOVELEVEL, _("Smazat obrázek"), wxDefaultPosition, wxDefaultSize, 0);
	HB_LevelControlsSizer->Add(Btn_RemoveLevel, 0, wxALL, 5);


	HB_LevelControlsSizer->Add(0, 0, 1, wxEXPAND, 5);


	VB_LevelToolsSizer->Add(HB_LevelControlsSizer, 0, wxEXPAND, 5);

	HB_LevelTargetMolecule = new wxStaticLine(VSB_LevelManagementSizer->GetStaticBox(), wxID_HBLEVELTARGETMOLECULE, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_LevelToolsSizer->Add(HB_LevelTargetMolecule, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* VB_TimeGridSizer;
	VB_TimeGridSizer = new wxBoxSizer(wxVERTICAL);

	wxBoxSizer* VB_DeleteLevelSizer;
	VB_DeleteLevelSizer = new wxBoxSizer(wxVERTICAL);

	Btn_DeleteLevel = new wxButton(VSB_LevelManagementSizer->GetStaticBox(), wxID_ANY, _("Smazat mapu"), wxDefaultPosition, wxDefaultSize, 0);
	VB_DeleteLevelSizer->Add(Btn_DeleteLevel, 0, wxALL | wxALIGN_CENTER_HORIZONTAL, 5);


	VB_TimeGridSizer->Add(VB_DeleteLevelSizer, 0, wxEXPAND, 5);


	VB_LevelToolsSizer->Add(VB_TimeGridSizer, 0, wxEXPAND, 5);


	VSB_LevelManagementSizer->Add(VB_LevelToolsSizer, 1, wxEXPAND, 5);


	VB_MainPanelSizer->Add(VSB_LevelManagementSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_SoundsSizer;
	VSB_SoundsSizer = new wxStaticBoxSizer(new wxStaticBox(this, wxID_VSBSOUNDSSIZER, _("Zvuk při kreslení")), wxVERTICAL);

	wxBoxSizer* HB_LayerTypeSizer;
	HB_LayerTypeSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_LayerTypeTitle = new wxStaticText(VSB_SoundsSizer->GetStaticBox(), wxID_TXTLAYERTYPETITLE, _("Zvuk:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_LayerTypeTitle->Wrap(-1);
	HB_LayerTypeSizer->Add(Txt_LayerTypeTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	TxtCtrl_Sounds = new wxTextCtrl(VSB_SoundsSizer->GetStaticBox(), wxID_TXTCTRLSOUNDS, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER | wxTE_RICH | wxTE_RICH2);
	HB_LayerTypeSizer->Add(TxtCtrl_Sounds, 1, wxALL, 5);


	VSB_SoundsSizer->Add(HB_LayerTypeSizer, 1, wxEXPAND, 5);


	VB_MainPanelSizer->Add(VSB_SoundsSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_ToolsPanelSizer;
	VSB_ToolsPanelSizer = new wxStaticBoxSizer(new wxStaticBox(this, wxID_VSBTOOLSPANELSIZER, _("Paleta a segmenty")), wxVERTICAL);

	SB_ToolsNotebook = new wxSimplebook(VSB_ToolsPanelSizer->GetStaticBox(), wxID_SBTOOLSNOTEBOOK, wxDefaultPosition, wxDefaultSize, 0);
	WP_Page1Panel = new wxPanel(SB_ToolsNotebook, wxID_WPPAGE1PANEL, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_Page1Sizer;
	VB_Page1Sizer = new wxBoxSizer(wxVERTICAL);

	wxBoxSizer* HB_ColorFill;
	HB_ColorFill = new wxBoxSizer(wxHORIZONTAL);

	Txt_ColorPallet = new wxStaticText(WP_Page1Panel, wxID_TXTCOLORPALLET, _("Paleta barev:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ColorPallet->Wrap(-1);
	HB_ColorFill->Add(Txt_ColorPallet, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxString ChC_ColorPalletChoices[] = { _("Bílá"), _("Žlutá"), _("Růžová"), _("Oranžová"), _("Tmavě Oranžová"), _("Světle Červená"), _("Červená"), _("Fialová"), _("Tmavě Modrá"), _("Modrá"), _("Světle Modrá"), _("Zelená"), _("Hnědá"), _("Šedá"), wxEmptyString };
	int ChC_ColorPalletNChoices = sizeof(ChC_ColorPalletChoices) / sizeof(wxString);
	ChC_ColorPallet = new wxChoice(WP_Page1Panel, wxID_CHCCOLORPALLET, wxDefaultPosition, wxDefaultSize, ChC_ColorPalletNChoices, ChC_ColorPalletChoices, 0);
	ChC_ColorPallet->SetSelection(0);
	HB_ColorFill->Add(ChC_ColorPallet, 1, wxALL, 5);


	VB_Page1Sizer->Add(HB_ColorFill, 0, wxEXPAND, 5);

	SplitterColorSegments = new wxStaticLine(WP_Page1Panel, wxID_SPLITTERCOLORSEGMENTS, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_Page1Sizer->Add(SplitterColorSegments, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_SegmentsList;
	HB_SegmentsList = new wxBoxSizer(wxHORIZONTAL);

	LstB_Segments = new wxListBox(WP_Page1Panel, wxID_LSTBSEGMENTS, wxDefaultPosition, wxSize(-1, 150), 0, NULL, wxLB_ALWAYS_SB);
	HB_SegmentsList->Add(LstB_Segments, 1, wxALL | wxEXPAND, 5);


	VB_Page1Sizer->Add(HB_SegmentsList, 0, wxEXPAND, 5);

	SplitterSegmentsWhite = new wxStaticLine(WP_Page1Panel, wxID_SPLITTERSEGMENTSWHITE, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_Page1Sizer->Add(SplitterSegmentsWhite, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_FillWhite;
	HB_FillWhite = new wxBoxSizer(wxHORIZONTAL);


	HB_FillWhite->Add(0, 0, 1, wxEXPAND, 5);

	Btn_FillWhite = new wxButton(WP_Page1Panel, wxID_BTNFILLWHITE, _("Vyčistit barvy"), wxDefaultPosition, wxDefaultSize, 0);
	HB_FillWhite->Add(Btn_FillWhite, 0, wxALL, 5);


	HB_FillWhite->Add(0, 0, 1, wxEXPAND, 5);


	VB_Page1Sizer->Add(HB_FillWhite, 0, wxEXPAND, 5);


	WP_Page1Panel->SetSizer(VB_Page1Sizer);
	WP_Page1Panel->Layout();
	VB_Page1Sizer->Fit(WP_Page1Panel);
	SB_ToolsNotebook->AddPage(WP_Page1Panel, _("a page"), false);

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

P_MiniGameOmalPanel::~P_MiniGameOmalPanel()
{}
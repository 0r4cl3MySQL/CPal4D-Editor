#include "PexesoToolsPage.h"

///////////////////////////////////////////////////////////////////////////

P_MiniGamePexesoPanel::P_MiniGamePexesoPanel(wxWindow* parent, wxWindowID id, const wxPoint& pos, const wxSize& size, long style, const wxString& name) : wxPanel(parent, id, pos, size, style, name)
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

	Txt_ActiveLevelTitle = new wxStaticText(VSB_LevelManagementSizer->GetStaticBox(), wxID_TXTACTIVELEVELTITLE, _("Varianta Pexesa:"), wxDefaultPosition, wxDefaultSize, 0);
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

	Txt_PexesoType = new wxStaticText(VSB_LayersDrawSizer->GetStaticBox(), wxID_TXTPEXESOTYPE, _("Typ Pexesa:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_PexesoType->Wrap(-1);
	HB_LayerTypeSizer->Add(Txt_PexesoType, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxString ChC_PexesoTypeChoices[] = { _("Klasické - 6x6"), _("Malé - 4x4") };
	int ChC_PexesoTypeNChoices = sizeof(ChC_PexesoTypeChoices) / sizeof(wxString);
	ChC_PexesoType = new wxChoice(VSB_LayersDrawSizer->GetStaticBox(), wxID_CHCPEXESOTYPE, wxDefaultPosition, wxDefaultSize, ChC_PexesoTypeNChoices, ChC_PexesoTypeChoices, 0);
	ChC_PexesoType->SetSelection(0);
	HB_LayerTypeSizer->Add(ChC_PexesoType, 1, wxALL, 5);


	VSB_LayersDrawSizer->Add(HB_LayerTypeSizer, 1, wxEXPAND, 5);


	VB_MainPanelSizer->Add(VSB_LayersDrawSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_ToolsPanelSizer;
	VSB_ToolsPanelSizer = new wxStaticBoxSizer(new wxStaticBox(this, wxID_VSBTOOLSPANELSIZER, _("Páry karet")), wxVERTICAL);

	wxBoxSizer* HB_Pairs;
	HB_Pairs = new wxBoxSizer(wxHORIZONTAL);

	LstB_Pairs = new wxListBox(VSB_ToolsPanelSizer->GetStaticBox(), wxID_LSTBPAIRS, wxDefaultPosition, wxDefaultSize, 0, NULL, wxLB_ALWAYS_SB);
	LstB_Pairs->SetMinSize(wxSize(-1, 150));

	HB_Pairs->Add(LstB_Pairs, 1, wxALL | wxEXPAND, 5);


	VSB_ToolsPanelSizer->Add(HB_Pairs, 0, wxEXPAND, 5);

	SplitterPairsFrames = new wxStaticLine(VSB_ToolsPanelSizer->GetStaticBox(), wxID_SPLITTERPAIRSFRAMES, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_ToolsPanelSizer->Add(SplitterPairsFrames, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* VB_Frames;
	VB_Frames = new wxBoxSizer(wxVERTICAL);

	wxBoxSizer* HB_OddFrames;
	HB_OddFrames = new wxBoxSizer(wxHORIZONTAL);

	Txt_OddPex = new wxStaticText(VSB_ToolsPanelSizer->GetStaticBox(), wxID_TXTODDPEX, _("Liché snímky"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_OddPex->Wrap(-1);
	HB_OddFrames->Add(Txt_OddPex, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_OddPex = new wxSpinCtrl(VSB_ToolsPanelSizer->GetStaticBox(), wxID_SPNCTRLODDPEX, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_OddFrames->Add(SpnCtrl_OddPex, 1, wxALL, 5);


	VB_Frames->Add(HB_OddFrames, 1, wxEXPAND, 5);

	SplitterOddEvenFrames = new wxStaticLine(VSB_ToolsPanelSizer->GetStaticBox(), wxID_SPLITTERODDEVENFRAMES, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_Frames->Add(SplitterOddEvenFrames, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_EvenFrames;
	HB_EvenFrames = new wxBoxSizer(wxHORIZONTAL);

	Txt_EvenPex = new wxStaticText(VSB_ToolsPanelSizer->GetStaticBox(), wxID_TXTEVENPEX, _("Sudé snímky:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_EvenPex->Wrap(-1);
	HB_EvenFrames->Add(Txt_EvenPex, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_EvenPex = new wxSpinCtrl(VSB_ToolsPanelSizer->GetStaticBox(), wxID_SPNCTRLEVENPEX, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_EvenFrames->Add(SpnCtrl_EvenPex, 1, wxALL, 5);


	VB_Frames->Add(HB_EvenFrames, 1, wxEXPAND, 5);


	VSB_ToolsPanelSizer->Add(VB_Frames, 0, wxEXPAND, 5);

	SplitterFramesSounds = new wxStaticLine(VSB_ToolsPanelSizer->GetStaticBox(), wxID_SPLITTERFRAMESSOUNDS, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_ToolsPanelSizer->Add(SplitterFramesSounds, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_Sounds;
	HB_Sounds = new wxBoxSizer(wxHORIZONTAL);

	ChB_SoundPex = new wxCheckBox(VSB_ToolsPanelSizer->GetStaticBox(), wxID_CHBSOUNDPEX, _("Zvukové pexeso? "), wxDefaultPosition, wxDefaultSize, wxALIGN_RIGHT);
	HB_Sounds->Add(ChB_SoundPex, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SplitterSoundPex = new wxStaticLine(VSB_ToolsPanelSizer->GetStaticBox(), wxID_SPLITTERSOUNDPEX, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_Sounds->Add(SplitterSoundPex, 0, wxEXPAND | wxALL, 5);

	Txt_SoundsPath = new wxStaticText(VSB_ToolsPanelSizer->GetStaticBox(), wxID_TXTSOUNDSPATH, _("Cesta ke zvukům:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_SoundsPath->Wrap(-1);
	HB_Sounds->Add(Txt_SoundsPath, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	TxtCtrl_SoundsPath = new wxTextCtrl(VSB_ToolsPanelSizer->GetStaticBox(), wxID_TXTCTRLSOUNDSPATH, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER | wxTE_RICH | wxTE_RICH2);
	HB_Sounds->Add(TxtCtrl_SoundsPath, 1, wxALL, 5);


	VSB_ToolsPanelSizer->Add(HB_Sounds, 1, wxEXPAND, 5);

	SplitterSoundsPreview = new wxStaticLine(VSB_ToolsPanelSizer->GetStaticBox(), wxID_SPLITTERSOUNDSPREVIEW, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_ToolsPanelSizer->Add(SplitterSoundsPreview, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* VB_PreviewPanel;
	VB_PreviewPanel = new wxBoxSizer(wxVERTICAL);

	WP_PreviewPanel = new wxPanel(VSB_ToolsPanelSizer->GetStaticBox(), wxID_WPPREVIEWPANEL, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	WP_PreviewPanel->SetMinSize(wxSize(-1, 100));

	VB_PreviewPanel->Add(WP_PreviewPanel, 1, wxEXPAND | wxALL, 5);


	VSB_ToolsPanelSizer->Add(VB_PreviewPanel, 0, wxEXPAND, 5);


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

P_MiniGamePexesoPanel::~P_MiniGamePexesoPanel()
{}
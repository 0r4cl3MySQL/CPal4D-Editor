#include "Puzzle3dToolsPage.h"

///////////////////////////////////////////////////////////////////////////

P_MiniGamePuzzle3dPanel::P_MiniGamePuzzle3dPanel(wxWindow* parent, wxWindowID id, const wxPoint& pos, const wxSize& size, long style, const wxString& name) : wxPanel(parent, id, pos, size, style, name)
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


	VSB_LevelManagementSizer->Add(VB_LevelToolsSizer, 1, wxEXPAND, 5);


	VB_MainPanelSizer->Add(VSB_LevelManagementSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_ToolsPanelSizer;
	VSB_ToolsPanelSizer = new wxStaticBoxSizer(new wxStaticBox(this, wxID_VSBTOOLSPANELSIZER, _("Panel nástrojů")), wxVERTICAL);

	wxBoxSizer* VB_BoxList;
	VB_BoxList = new wxBoxSizer(wxVERTICAL);

	wxBoxSizer* HB_CameraAngle;
	HB_CameraAngle = new wxBoxSizer(wxHORIZONTAL);

	PBTN_BitmapRotateLeft = new wxBitmapButton(VSB_ToolsPanelSizer->GetStaticBox(), wxID_PBTNBITMAPROTATELEFT, wxNullBitmap, wxDefaultPosition, wxDefaultSize, wxBU_AUTODRAW | wxBORDER_NONE);
	HB_CameraAngle->Add(PBTN_BitmapRotateLeft, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxString ChC_RotationChoices[] = { _("Přední pohled (0°)"), _("Pravý bok (90°)"), _("Zadní pohled (180°)"), _("Levý bok (270°)") };
	int ChC_RotationNChoices = sizeof(ChC_RotationChoices) / sizeof(wxString);
	ChC_Rotation = new wxChoice(VSB_ToolsPanelSizer->GetStaticBox(), wxID_CHCROTATION, wxDefaultPosition, wxDefaultSize, ChC_RotationNChoices, ChC_RotationChoices, 0);
	ChC_Rotation->SetSelection(0);
	HB_CameraAngle->Add(ChC_Rotation, 1, wxALL | wxEXPAND, 5);

	PBTN_BitmapRotateRight = new wxBitmapButton(VSB_ToolsPanelSizer->GetStaticBox(), wxID_PBTNBITMAPROTATERIGHT, wxNullBitmap, wxDefaultPosition, wxDefaultSize, wxBU_AUTODRAW | wxBORDER_NONE);
	HB_CameraAngle->Add(PBTN_BitmapRotateRight, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);


	VB_BoxList->Add(HB_CameraAngle, 0, wxEXPAND, 5);

	LstB_Pieces = new wxListBox(VSB_ToolsPanelSizer->GetStaticBox(), wxID_LSTBPIECES, wxDefaultPosition, wxDefaultSize, 0, NULL, wxLB_ALWAYS_SB);
	LstB_Pieces->SetMinSize(wxSize(-1, 200));

	VB_BoxList->Add(LstB_Pieces, 1, wxALL | wxEXPAND, 5);


	VSB_ToolsPanelSizer->Add(VB_BoxList, 0, wxEXPAND, 5);

	wxBoxSizer* HB_Filters;
	HB_Filters = new wxBoxSizer(wxHORIZONTAL);

	Txt_Filter = new wxStaticText(VSB_ToolsPanelSizer->GetStaticBox(), wxID_TXTFILTER, _("Patra:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_Filter->Wrap(-1);
	HB_Filters->Add(Txt_Filter, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxString ChC_FilterChoices[] = { _("Všechna patra"), _("Patro 1 (0-8)"), _("Patro 2 (9-17)"), _("Patro 3 (18-26)") };
	int ChC_FilterNChoices = sizeof(ChC_FilterChoices) / sizeof(wxString);
	ChC_Filter = new wxChoice(VSB_ToolsPanelSizer->GetStaticBox(), wxID_CHCFILTER, wxDefaultPosition, wxDefaultSize, ChC_FilterNChoices, ChC_FilterChoices, 0);
	ChC_Filter->SetSelection(0);
	HB_Filters->Add(ChC_Filter, 1, wxALL, 5);


	VSB_ToolsPanelSizer->Add(HB_Filters, 1, wxEXPAND, 5);

	SplitterFilterControls = new wxStaticLine(VSB_ToolsPanelSizer->GetStaticBox(), wxID_SPLITTERFILTERCONTROLS, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_ToolsPanelSizer->Add(SplitterFilterControls, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_Controls;
	HB_Controls = new wxBoxSizer(wxHORIZONTAL);

	Btn_ClearSlot = new wxButton(VSB_ToolsPanelSizer->GetStaticBox(), wxID_BTNCLEARSLOT, _("Vyprázdnit slot"), wxDefaultPosition, wxDefaultSize, 0);
	HB_Controls->Add(Btn_ClearSlot, 1, wxALL, 5);

	m_staticline784 = new wxStaticLine(VSB_ToolsPanelSizer->GetStaticBox(), wxID_ANY, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_Controls->Add(m_staticline784, 0, wxEXPAND | wxALL, 5);

	Btn_FillDefault = new wxButton(VSB_ToolsPanelSizer->GetStaticBox(), wxID_BTNFILLDEFAULT, _("Obnovit původní stav"), wxDefaultPosition, wxDefaultSize, 0);
	HB_Controls->Add(Btn_FillDefault, 1, wxALL, 5);

	m_staticline785 = new wxStaticLine(VSB_ToolsPanelSizer->GetStaticBox(), wxID_ANY, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_Controls->Add(m_staticline785, 0, wxEXPAND | wxALL, 5);

	Btn_ClearAll = new wxButton(VSB_ToolsPanelSizer->GetStaticBox(), wxID_BTNCLEARALL, _("Vyprázdnit vše"), wxDefaultPosition, wxDefaultSize, 0);
	HB_Controls->Add(Btn_ClearAll, 1, wxALL, 5);


	VSB_ToolsPanelSizer->Add(HB_Controls, 1, wxEXPAND, 5);

	HB_ControlsGFX = new wxStaticLine(VSB_ToolsPanelSizer->GetStaticBox(), wxID_HBCONTROLSGFX, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_ToolsPanelSizer->Add(HB_ControlsGFX, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_GFX;
	HB_GFX = new wxBoxSizer(wxHORIZONTAL);

	Txt_GfxSlot = new wxStaticText(VSB_ToolsPanelSizer->GetStaticBox(), wxID_TXTGFXSLOT, _("Slot:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_GfxSlot->Wrap(-1);
	HB_GFX->Add(Txt_GfxSlot, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_GfxSlot = new wxSpinCtrl(VSB_ToolsPanelSizer->GetStaticBox(), wxID_SPNCTRLGFXSLOT, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, -1, 999, 0);
	HB_GFX->Add(SpnCtrl_GfxSlot, 1, wxALL, 5);


	VSB_ToolsPanelSizer->Add(HB_GFX, 0, wxEXPAND, 5);

	SplitterGFXVideo = new wxStaticLine(VSB_ToolsPanelSizer->GetStaticBox(), wxID_SPLITTERGFXVIDEO, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_ToolsPanelSizer->Add(SplitterGFXVideo, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_NumGFX;
	HB_NumGFX = new wxBoxSizer(wxHORIZONTAL);

	Txt_GFXFile = new wxStaticText(VSB_ToolsPanelSizer->GetStaticBox(), wxID_TXTGFXFILE, _("Soubor GFX:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_GFXFile->Wrap(-1);
	HB_NumGFX->Add(Txt_GFXFile, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	TxtCtrl_GFXFile = new wxTextCtrl(VSB_ToolsPanelSizer->GetStaticBox(), wxID_TXTCTRLGFXFILE, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER | wxTE_RICH | wxTE_RICH2);
	HB_NumGFX->Add(TxtCtrl_GFXFile, 1, wxALL, 5);


	VSB_ToolsPanelSizer->Add(HB_NumGFX, 0, wxEXPAND, 5);

	SplitterNumGFXVideo = new wxStaticLine(VSB_ToolsPanelSizer->GetStaticBox(), wxID_SPLITTERNUMGFXVIDEO, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_ToolsPanelSizer->Add(SplitterNumGFXVideo, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_VideoFile;
	HB_VideoFile = new wxBoxSizer(wxHORIZONTAL);

	Txt_VideoFile = new wxStaticText(VSB_ToolsPanelSizer->GetStaticBox(), wxID_TXTVIDEOFILE, _("Video soubor:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_VideoFile->Wrap(-1);
	HB_VideoFile->Add(Txt_VideoFile, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	TxtCtrl_VideoFile = new wxTextCtrl(VSB_ToolsPanelSizer->GetStaticBox(), wxID_TXTCTRLVIDEOFILE, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER | wxTE_RICH | wxTE_RICH2);
	HB_VideoFile->Add(TxtCtrl_VideoFile, 1, wxALL, 5);


	VSB_ToolsPanelSizer->Add(HB_VideoFile, 0, wxEXPAND, 5);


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

P_MiniGamePuzzle3dPanel::~P_MiniGamePuzzle3dPanel()
{}
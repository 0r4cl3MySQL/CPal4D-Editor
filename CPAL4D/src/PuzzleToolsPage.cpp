#include "PuzzleToolsPage.h"

///////////////////////////////////////////////////////////////////////////

P_MiniGamePuzzlePanel::P_MiniGamePuzzlePanel(wxWindow* parent, wxWindowID id, const wxPoint& pos, const wxSize& size, long style, const wxString& name) : wxPanel(parent, id, pos, size, style, name)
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

	wxBoxSizer* VB_DeleteLevelSizer;
	VB_DeleteLevelSizer = new wxBoxSizer(wxVERTICAL);

	Btn_DeleteLevel = new wxButton(VSB_LevelManagementSizer->GetStaticBox(), wxID_ANY, _("Smazat řezy"), wxDefaultPosition, wxDefaultSize, 0);
	VB_DeleteLevelSizer->Add(Btn_DeleteLevel, 0, wxALL | wxALIGN_CENTER_HORIZONTAL, 5);


	VB_TimeGridSizer->Add(VB_DeleteLevelSizer, 0, wxEXPAND, 5);


	VB_LevelToolsSizer->Add(VB_TimeGridSizer, 0, wxEXPAND, 5);


	VSB_LevelManagementSizer->Add(VB_LevelToolsSizer, 1, wxEXPAND, 5);


	VB_MainPanelSizer->Add(VSB_LevelManagementSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_ToolsPanelSizer;
	VSB_ToolsPanelSizer = new wxStaticBoxSizer(new wxStaticBox(this, wxID_VSBTOOLSPANELSIZER, _("Panel nástrojů")), wxVERTICAL);

	wxBoxSizer* VB_BoxList;
	VB_BoxList = new wxBoxSizer(wxVERTICAL);

	LstB_Boxes = new wxListBox(VSB_ToolsPanelSizer->GetStaticBox(), wxID_LSTBBOXES, wxDefaultPosition, wxDefaultSize, 0, NULL, wxLB_ALWAYS_SB);
	LstB_Boxes->SetMinSize(wxSize(-1, 150));

	VB_BoxList->Add(LstB_Boxes, 1, wxALL | wxEXPAND, 5);


	VSB_ToolsPanelSizer->Add(VB_BoxList, 0, wxEXPAND, 5);

	wxBoxSizer* VB_PositionControls;
	VB_PositionControls = new wxBoxSizer(wxVERTICAL);

	wxBoxSizer* HB_Pos1;
	HB_Pos1 = new wxBoxSizer(wxHORIZONTAL);

	Txt_PosX1 = new wxStaticText(VSB_ToolsPanelSizer->GetStaticBox(), wxID_TXTPOSX1, _("Pozice X1:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_PosX1->Wrap(-1);
	HB_Pos1->Add(Txt_PosX1, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_PosX1 = new wxSpinCtrl(VSB_ToolsPanelSizer->GetStaticBox(), wxID_SPNCTRLPOSX1, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 9999, 0);
	HB_Pos1->Add(SpnCtrl_PosX1, 1, wxALL, 5);

	SplitterPosXY1 = new wxStaticLine(VSB_ToolsPanelSizer->GetStaticBox(), wxID_SPLITTERPOXY1, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_Pos1->Add(SplitterPosXY1, 0, wxEXPAND | wxALL, 5);

	Txt_PosY1 = new wxStaticText(VSB_ToolsPanelSizer->GetStaticBox(), wxID_TXTPOSY1, _("Pozice Y1:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_PosY1->Wrap(-1);
	HB_Pos1->Add(Txt_PosY1, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_PosY1 = new wxSpinCtrl(VSB_ToolsPanelSizer->GetStaticBox(), wxID_SPNCTRLPOSY1, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 9999, 0);
	HB_Pos1->Add(SpnCtrl_PosY1, 1, wxALL, 5);


	VB_PositionControls->Add(HB_Pos1, 1, wxEXPAND, 5);

	SplitterPos12 = new wxStaticLine(VSB_ToolsPanelSizer->GetStaticBox(), wxID_SPLITTERPOS12, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_PositionControls->Add(SplitterPos12, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_Pos2;
	HB_Pos2 = new wxBoxSizer(wxHORIZONTAL);

	Txt_PosX2 = new wxStaticText(VSB_ToolsPanelSizer->GetStaticBox(), wxID_TXTPOSX2, _("Pozice X2:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_PosX2->Wrap(-1);
	HB_Pos2->Add(Txt_PosX2, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_PosX2 = new wxSpinCtrl(VSB_ToolsPanelSizer->GetStaticBox(), wxID_SPNCTRLPOSX2, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 9999, 0);
	HB_Pos2->Add(SpnCtrl_PosX2, 1, wxALL, 5);

	SplitterPosXY2 = new wxStaticLine(VSB_ToolsPanelSizer->GetStaticBox(), wxID_SPLITTERPOXY2, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_Pos2->Add(SplitterPosXY2, 0, wxEXPAND | wxALL, 5);

	Txt_PosY2 = new wxStaticText(VSB_ToolsPanelSizer->GetStaticBox(), wxID_TXTPOSY2, _("Pozice Y2:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_PosY2->Wrap(-1);
	HB_Pos2->Add(Txt_PosY2, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_PosY2 = new wxSpinCtrl(VSB_ToolsPanelSizer->GetStaticBox(), wxID_SPNCTRLPOSY2, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 9999, 0);
	HB_Pos2->Add(SpnCtrl_PosY2, 1, wxALL, 5);


	VB_PositionControls->Add(HB_Pos2, 1, wxEXPAND, 5);


	VSB_ToolsPanelSizer->Add(VB_PositionControls, 0, wxEXPAND, 5);

	SplitterPosGFX = new wxStaticLine(VSB_ToolsPanelSizer->GetStaticBox(), wxID_SPLITTERPOSGFX, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_ToolsPanelSizer->Add(SplitterPosGFX, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_GFX;
	HB_GFX = new wxBoxSizer(wxHORIZONTAL);

	Txt_GfxFile = new wxStaticText(VSB_ToolsPanelSizer->GetStaticBox(), wxID_TXTGFXFILE, _("GFX soubor:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_GfxFile->Wrap(-1);
	HB_GFX->Add(Txt_GfxFile, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	TxtCtrl_GfxFile = new wxTextCtrl(VSB_ToolsPanelSizer->GetStaticBox(), wxID_TXTCTRLGFXFILE, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER | wxTE_RICH | wxTE_RICH2);
	HB_GFX->Add(TxtCtrl_GfxFile, 1, wxALL, 5);

	SplitterGFXID = new wxStaticLine(VSB_ToolsPanelSizer->GetStaticBox(), wxID_SPLITTERGFXID, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_GFX->Add(SplitterGFXID, 0, wxEXPAND | wxALL, 5);

	Txt_GfxId = new wxStaticText(VSB_ToolsPanelSizer->GetStaticBox(), wxID_TXTGFXID, _("GXF ID:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_GfxId->Wrap(-1);
	HB_GFX->Add(Txt_GfxId, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_GfxId = new wxSpinCtrl(VSB_ToolsPanelSizer->GetStaticBox(), wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 99, 0);
	HB_GFX->Add(SpnCtrl_GfxId, 0, wxALL, 5);


	VSB_ToolsPanelSizer->Add(HB_GFX, 0, wxEXPAND, 5);

	SplitterGFXVideo = new wxStaticLine(VSB_ToolsPanelSizer->GetStaticBox(), wxID_SPLITTERGFXVIDEO, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_ToolsPanelSizer->Add(SplitterGFXVideo, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_VideoFile;
	HB_VideoFile = new wxBoxSizer(wxHORIZONTAL);

	Txt_VideoFile = new wxStaticText(VSB_ToolsPanelSizer->GetStaticBox(), wxID_TXTVIDEOFILE, _("Video soubor:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_VideoFile->Wrap(-1);
	HB_VideoFile->Add(Txt_VideoFile, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	TxtCtrl_VideoFile = new wxTextCtrl(VSB_ToolsPanelSizer->GetStaticBox(), wxID_TXTCTRLVIDEOFILE, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER | wxTE_RICH | wxTE_RICH2);
	HB_VideoFile->Add(TxtCtrl_VideoFile, 1, wxALL, 5);


	VSB_ToolsPanelSizer->Add(HB_VideoFile, 0, wxEXPAND, 5);

	SplitterVideoPiece = new wxStaticLine(VSB_ToolsPanelSizer->GetStaticBox(), wxID_SPLITTERVIDEOPIECE, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_ToolsPanelSizer->Add(SplitterVideoPiece, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_RemovePiece;
	HB_RemovePiece = new wxBoxSizer(wxHORIZONTAL);


	HB_RemovePiece->Add(0, 0, 1, wxEXPAND, 5);

	Btn_RemovePiece = new wxButton(VSB_ToolsPanelSizer->GetStaticBox(), wxID_BTNREMOVEPIECE, _("Smazat vybraný dílek"), wxDefaultPosition, wxDefaultSize, 0);
	HB_RemovePiece->Add(Btn_RemovePiece, 0, wxALL, 5);


	HB_RemovePiece->Add(0, 0, 1, wxEXPAND, 5);


	VSB_ToolsPanelSizer->Add(HB_RemovePiece, 1, wxEXPAND, 5);


	VB_MainPanelSizer->Add(VSB_ToolsPanelSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_AutoGenerate;
	VSB_AutoGenerate = new wxStaticBoxSizer(new wxStaticBox(this, wxID_VSBAUTOGENERATE, _("Automatické generování")), wxVERTICAL);

	wxBoxSizer* HB_GenerateSets;
	HB_GenerateSets = new wxBoxSizer(wxHORIZONTAL);

	Txt_GenerateX = new wxStaticText(VSB_AutoGenerate->GetStaticBox(), wxID_ANY, _("Generátor X:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_GenerateX->Wrap(-1);
	HB_GenerateSets->Add(Txt_GenerateX, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_GenerateX = new wxSpinCtrl(VSB_AutoGenerate->GetStaticBox(), wxID_SPNCTRLGENERATEX, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 99, 0);
	HB_GenerateSets->Add(SpnCtrl_GenerateX, 1, wxALL, 5);

	SplitterGenerateXY = new wxStaticLine(VSB_AutoGenerate->GetStaticBox(), wxID_SPLITTERGENERATEXY, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_GenerateSets->Add(SplitterGenerateXY, 0, wxEXPAND | wxALL, 5);

	Txt_GenerateY = new wxStaticText(VSB_AutoGenerate->GetStaticBox(), wxID_TXTGENERATEY, _("Generátor Y:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_GenerateY->Wrap(-1);
	HB_GenerateSets->Add(Txt_GenerateY, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_GenerateY = new wxSpinCtrl(VSB_AutoGenerate->GetStaticBox(), wxID_SPNCTRLGENERATEY, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 99, 0);
	HB_GenerateSets->Add(SpnCtrl_GenerateY, 1, wxALL, 5);

	SplitterXYRand = new wxStaticLine(VSB_AutoGenerate->GetStaticBox(), wxID_SPLITTERXYRAND, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_GenerateSets->Add(SplitterXYRand, 0, wxEXPAND | wxALL, 5);

	Btn_RandGenerate = new wxButton(VSB_AutoGenerate->GetStaticBox(), wxID_BTNRANDGENERATE, _("Náhodná čísla"), wxDefaultPosition, wxDefaultSize, 0);
	HB_GenerateSets->Add(Btn_RandGenerate, 0, wxALL, 5);


	VSB_AutoGenerate->Add(HB_GenerateSets, 1, wxEXPAND, 5);

	SplitterGenerateTools = new wxStaticLine(VSB_AutoGenerate->GetStaticBox(), wxID_SPLITTERGENERATETOOLS, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_AutoGenerate->Add(SplitterGenerateTools, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_Generate;
	HB_Generate = new wxBoxSizer(wxHORIZONTAL);


	HB_Generate->Add(0, 0, 1, wxEXPAND, 5);

	Btn_Generate = new wxButton(VSB_AutoGenerate->GetStaticBox(), wxID_BTNGENERATE, _("Generovat"), wxDefaultPosition, wxDefaultSize, 0);
	HB_Generate->Add(Btn_Generate, 0, wxALL, 5);


	HB_Generate->Add(0, 0, 1, wxEXPAND, 5);


	VSB_AutoGenerate->Add(HB_Generate, 1, wxEXPAND, 5);


	VB_MainPanelSizer->Add(VSB_AutoGenerate, 0, wxEXPAND, 5);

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

P_MiniGamePuzzlePanel::~P_MiniGamePuzzlePanel()
{}
#include "Puzzle2ToolsPage.h"

///////////////////////////////////////////////////////////////////////////

P_MiniGamePuzzle2Panel::P_MiniGamePuzzle2Panel(wxWindow* parent, wxWindowID id, const wxPoint& pos, const wxSize& size, long style, const wxString& name) : wxPanel(parent, id, pos, size, style, name)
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

	LstB_Pieces = new wxListBox(VSB_ToolsPanelSizer->GetStaticBox(), wxID_LSTBPIECES, wxDefaultPosition, wxDefaultSize, 0, NULL, wxLB_ALWAYS_SB);
	LstB_Pieces->SetMinSize(wxSize(-1, 150));

	VB_BoxList->Add(LstB_Pieces, 1, wxALL | wxEXPAND, 5);


	VSB_ToolsPanelSizer->Add(VB_BoxList, 0, wxEXPAND, 5);

	wxBoxSizer* HB_GFX;
	HB_GFX = new wxBoxSizer(wxHORIZONTAL);

	Txt_GfxFile = new wxStaticText(VSB_ToolsPanelSizer->GetStaticBox(), wxID_TXTGFXFILE, _("Cesta k obrázku:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_GfxFile->Wrap(-1);
	HB_GFX->Add(Txt_GfxFile, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	TxtCtrl_GfxFile = new wxTextCtrl(VSB_ToolsPanelSizer->GetStaticBox(), wxID_TXTCTRLGFXFILE, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER | wxTE_RICH | wxTE_RICH2);
	HB_GFX->Add(TxtCtrl_GfxFile, 1, wxALL, 5);

	SplitterGFXID = new wxStaticLine(VSB_ToolsPanelSizer->GetStaticBox(), wxID_SPLITTERGFXID, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_GFX->Add(SplitterGFXID, 0, wxEXPAND | wxALL, 5);

	Txt_GfxId = new wxStaticText(VSB_ToolsPanelSizer->GetStaticBox(), wxID_TXTGFXID, _("ID prvního dílku:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_GfxId->Wrap(-1);
	HB_GFX->Add(Txt_GfxId, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_GfxId = new wxSpinCtrl(VSB_ToolsPanelSizer->GetStaticBox(), wxID_SPNCTRLGFXID, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_GFX->Add(SpnCtrl_GfxId, 0, wxALL, 5);


	VSB_ToolsPanelSizer->Add(HB_GFX, 0, wxEXPAND, 5);

	SplitterGFXVideo = new wxStaticLine(VSB_ToolsPanelSizer->GetStaticBox(), wxID_SPLITTERGFXVIDEO, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_ToolsPanelSizer->Add(SplitterGFXVideo, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_NumGFX;
	HB_NumGFX = new wxBoxSizer(wxHORIZONTAL);

	Txt_FirstPieceGFX = new wxStaticText(VSB_ToolsPanelSizer->GetStaticBox(), wxID_TXTFIRSTPIECEGFX, _("Počet dílků:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_FirstPieceGFX->Wrap(-1);
	HB_NumGFX->Add(Txt_FirstPieceGFX, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_FirstPieceGFX = new wxSpinCtrl(VSB_ToolsPanelSizer->GetStaticBox(), wxID_SPNCTRLFIRSTPIECEGFX, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_NumGFX->Add(SpnCtrl_FirstPieceGFX, 1, wxALL, 5);


	VSB_ToolsPanelSizer->Add(HB_NumGFX, 1, wxEXPAND, 5);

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

	SplitterVideoPieceOff = new wxStaticLine(VSB_ToolsPanelSizer->GetStaticBox(), wxID_SPLITTERVIDEOPIECEOFF, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_ToolsPanelSizer->Add(SplitterVideoPieceOff, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_PieceOfsets;
	HB_PieceOfsets = new wxBoxSizer(wxHORIZONTAL);

	Txt_XOffset = new wxStaticText(VSB_ToolsPanelSizer->GetStaticBox(), wxID_TXTOFFSETX, _("Posun dílku X:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_XOffset->Wrap(-1);
	HB_PieceOfsets->Add(Txt_XOffset, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_OffsetX = new wxSpinCtrl(VSB_ToolsPanelSizer->GetStaticBox(), wxID_SPNCTRLOFFSETX, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_PieceOfsets->Add(SpnCtrl_OffsetX, 1, wxALL, 5);

	SplitterOffsetXY = new wxStaticLine(VSB_ToolsPanelSizer->GetStaticBox(), wxID_SPLITTEROFFSETXY, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_PieceOfsets->Add(SplitterOffsetXY, 0, wxEXPAND | wxALL, 5);

	Txt_OffsetY = new wxStaticText(VSB_ToolsPanelSizer->GetStaticBox(), wxID_TXTOfFSETY, _("Posun dílku Y:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_OffsetY->Wrap(-1);
	HB_PieceOfsets->Add(Txt_OffsetY, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_OffsetY = new wxSpinCtrl(VSB_ToolsPanelSizer->GetStaticBox(), wxID_SPNCTRLOFFSETY, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_PieceOfsets->Add(SpnCtrl_OffsetY, 1, wxALL, 5);


	VSB_ToolsPanelSizer->Add(HB_PieceOfsets, 1, wxEXPAND, 5);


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

P_MiniGamePuzzle2Panel::~P_MiniGamePuzzle2Panel()
{}
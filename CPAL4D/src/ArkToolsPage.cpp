#include "ArkToolsPage.h"

///////////////////////////////////////////////////////////////////////////

P_MiniGameArkPanel::P_MiniGameArkPanel(wxWindow* parent, wxWindowID id, const wxPoint& pos, const wxSize& size, long style, const wxString& name) : wxPanel(parent, id, pos, size, style, name)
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

	SplitterLevelLives = new wxStaticLine(VSB_LevelManagementSizer->GetStaticBox(), wxID_SPLITTERLEVELLIVES, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_LevelToolsSizer->Add(SplitterLevelLives, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_StartLivesSizer;
	HB_StartLivesSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_StartLivesTitle = new wxStaticText(VSB_LevelManagementSizer->GetStaticBox(), wxID_TXTSTARTLIVESTITLE, _("Počet životů na začátku:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_StartLivesTitle->Wrap(-1);
	HB_StartLivesSizer->Add(Txt_StartLivesTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_StartLives = new wxSpinCtrl(VSB_LevelManagementSizer->GetStaticBox(), wxID_SPNCTRLSTARTLIVES, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 99, 0);
	HB_StartLivesSizer->Add(SpnCtrl_StartLives, 1, wxALL, 5);


	VB_LevelToolsSizer->Add(HB_StartLivesSizer, 1, wxEXPAND, 5);

	SplitterLivesMedals = new wxStaticLine(VSB_LevelManagementSizer->GetStaticBox(), wxID_SPLITTERLIVESMEDALS, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_LevelToolsSizer->Add(SplitterLivesMedals, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* VB_GFXFile;
	VB_GFXFile = new wxBoxSizer(wxVERTICAL);

	wxBoxSizer* HB_BrickGfx;
	HB_BrickGfx = new wxBoxSizer(wxHORIZONTAL);

	Txt_GFXBricks = new wxStaticText(VSB_LevelManagementSizer->GetStaticBox(), wxID_TXTSTARTLIVESTITLE, _("GFX Cihliček:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_GFXBricks->Wrap(-1);
	HB_BrickGfx->Add(Txt_GFXBricks, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxArrayString ChC_BrickGFXChoices;
	ChC_BrickGFX = new wxChoice(VSB_LevelManagementSizer->GetStaticBox(), wxID_CHCBRICKGFX, wxDefaultPosition, wxDefaultSize, ChC_BrickGFXChoices, 0);
	ChC_BrickGFX->SetSelection(0);
	HB_BrickGfx->Add(ChC_BrickGFX, 1, wxALL, 5);


	VB_GFXFile->Add(HB_BrickGfx, 0, wxEXPAND, 5);

	SplitterBrickGameGFX = new wxStaticLine(VSB_LevelManagementSizer->GetStaticBox(), wxID_SPLITTERBRICKGAMEGFX, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	VB_GFXFile->Add(SplitterBrickGameGFX, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_GameGfx;
	HB_GameGfx = new wxBoxSizer(wxHORIZONTAL);

	Txt_GameGFX = new wxStaticText(VSB_LevelManagementSizer->GetStaticBox(), wxID_TXTGAMEGFX, _("GFX Hry:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_GameGFX->Wrap(-1);
	HB_GameGfx->Add(Txt_GameGFX, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxArrayString ChC_GameGFXChoices;
	ChC_GameGFX = new wxChoice(VSB_LevelManagementSizer->GetStaticBox(), wxID_CHCGAMEGFX, wxDefaultPosition, wxDefaultSize, ChC_GameGFXChoices, 0);
	ChC_GameGFX->SetSelection(0);
	HB_GameGfx->Add(ChC_GameGFX, 1, wxALL, 5);


	VB_GFXFile->Add(HB_GameGfx, 1, wxEXPAND, 5);


	VB_LevelToolsSizer->Add(VB_GFXFile, 0, wxEXPAND, 5);

	SplitterBrickMedals = new wxStaticLine(VSB_LevelManagementSizer->GetStaticBox(), wxID_SPLITTERBRICKMEDALS, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_LevelToolsSizer->Add(SplitterBrickMedals, 0, wxEXPAND | wxALL, 5);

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

	wxStaticBoxSizer* VSB_DrawSizer;
	VSB_DrawSizer = new wxStaticBoxSizer(new wxStaticBox(this, wxID_VSBDRAWSIZER, _("Kreslení")), wxVERTICAL);

	wxBoxSizer* HB_LayerTypeSizer;
	HB_LayerTypeSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_LayerTypeTitle = new wxStaticText(VSB_DrawSizer->GetStaticBox(), wxID_TXTLAYERTYPETITLE, _("Typ vrstvy:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_LayerTypeTitle->Wrap(-1);
	HB_LayerTypeSizer->Add(Txt_LayerTypeTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxString ChC_LayerTypeChoices[] = { _("Vrstva 1: Cihličky (lineXX > mainGfx)"), _("Vrstva 2: Vlastnosti cihliček (brickX)"), _("Vrstva 3: Míček a Loď (BallXX)"), _("Vrstva 4: Bonusy (bonusX)") };
	int ChC_LayerTypeNChoices = sizeof(ChC_LayerTypeChoices) / sizeof(wxString);
	ChC_LayerType = new wxChoice(VSB_DrawSizer->GetStaticBox(), wxID_CHCLAYERTYPE, wxDefaultPosition, wxDefaultSize, ChC_LayerTypeNChoices, ChC_LayerTypeChoices, 0);
	ChC_LayerType->SetSelection(2);
	HB_LayerTypeSizer->Add(ChC_LayerType, 1, wxALL, 5);


	VSB_DrawSizer->Add(HB_LayerTypeSizer, 1, wxEXPAND, 5);

	SplitterIniLayer = new wxStaticLine(VSB_DrawSizer->GetStaticBox(), wxID_SPLITTERINILAYER, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_DrawSizer->Add(SplitterIniLayer, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_IniSizer;
	HB_IniSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_IniTitle = new wxStaticText(VSB_DrawSizer->GetStaticBox(), wxID_TXTINITITLE, _("Znak v INI:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_IniTitle->Wrap(-1);
	HB_IniSizer->Add(Txt_IniTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	TxtCtrl_Ini = new wxTextCtrl(VSB_DrawSizer->GetStaticBox(), wxID_TXTCTRLINI, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_READONLY | wxTE_RICH | wxTE_RICH2);
	HB_IniSizer->Add(TxtCtrl_Ini, 1, wxALL, 5);


	VSB_DrawSizer->Add(HB_IniSizer, 1, wxEXPAND, 5);

	SplitterIniEdge = new wxStaticLine(VSB_DrawSizer->GetStaticBox(), wxID_SPLITTERINIEDGE, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_DrawSizer->Add(SplitterIniEdge, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_BrushSizer;
	HB_BrushSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_BrushSizeTitle = new wxStaticText(VSB_DrawSizer->GetStaticBox(), wxID_TXTBRUSHSIZETITLE, _("Velikost štětce:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_BrushSizeTitle->Wrap(-1);
	HB_BrushSizer->Add(Txt_BrushSizeTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_XSizeBrush = new wxSpinCtrl(VSB_DrawSizer->GetStaticBox(), wxID_SPNCTRLXSIZEBRUSH, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_BrushSizer->Add(SpnCtrl_XSizeBrush, 1, wxALL, 5);

	SplitterXYBrushSize = new wxStaticLine(VSB_DrawSizer->GetStaticBox(), wxID_SPLITTERXYBRUSHSIZE, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL | wxLI_VERTICAL);
	HB_BrushSizer->Add(SplitterXYBrushSize, 0, wxEXPAND | wxALL, 5);

	SpnCtrl_YSizeBrush = new wxSpinCtrl(VSB_DrawSizer->GetStaticBox(), wxID_SPNCTRLYSIZEBRUSH, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_BrushSizer->Add(SpnCtrl_YSizeBrush, 1, wxALL, 5);


	VSB_DrawSizer->Add(HB_BrushSizer, 1, wxEXPAND, 5);

	SplitterBrushControls = new wxStaticLine(VSB_DrawSizer->GetStaticBox(), wxID_SPLITTERBRUSHCONTROLS, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_DrawSizer->Add(SplitterBrushControls, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* VB_LayerControlsSizer;
	VB_LayerControlsSizer = new wxBoxSizer(wxVERTICAL);

	wxBoxSizer* HB_MainOnTopLayerSizer;
	HB_MainOnTopLayerSizer = new wxBoxSizer(wxHORIZONTAL);


	HB_MainOnTopLayerSizer->Add(0, 0, 1, wxEXPAND, 5);

	Txt_MainLayerTitle = new wxStaticText(VSB_DrawSizer->GetStaticBox(), wxID_TXTMAINLAYERTITLE, _("Zobrazit pozadí:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_MainLayerTitle->Wrap(-1);
	HB_MainOnTopLayerSizer->Add(Txt_MainLayerTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	ChB_MainLayer = new wxCheckBox(VSB_DrawSizer->GetStaticBox(), wxID_CHBMAINLAYER, wxEmptyString, wxDefaultPosition, wxDefaultSize, 0);
	HB_MainOnTopLayerSizer->Add(ChB_MainLayer, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SplitterMainBricks = new wxStaticLine(VSB_DrawSizer->GetStaticBox(), wxID_SPLITTERMAINBRICKS, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_MainOnTopLayerSizer->Add(SplitterMainBricks, 0, wxEXPAND | wxALL, 5);

	Txt_ShowBricks = new wxStaticText(VSB_DrawSizer->GetStaticBox(), wxID_TXTSHOWBRICKS, _("Zobrazit cihličky:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ShowBricks->Wrap(-1);
	HB_MainOnTopLayerSizer->Add(Txt_ShowBricks, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	ChB_ShowBricks = new wxCheckBox(VSB_DrawSizer->GetStaticBox(), wxID_CHBSHOWBRICKS, wxEmptyString, wxDefaultPosition, wxDefaultSize, 0);
	HB_MainOnTopLayerSizer->Add(ChB_ShowBricks, 0, wxALL, 5);

	SplitterBricksGrid = new wxStaticLine(VSB_DrawSizer->GetStaticBox(), wxID_SPLITTERBRICKSGRID, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_MainOnTopLayerSizer->Add(SplitterBricksGrid, 0, wxEXPAND | wxALL, 5);

	Txt_GridTitle = new wxStaticText(VSB_DrawSizer->GetStaticBox(), wxID_TXTGRIDTITLE, _("Zobrazit mřížku:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_GridTitle->Wrap(-1);
	HB_MainOnTopLayerSizer->Add(Txt_GridTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	ChB_Grid = new wxCheckBox(VSB_DrawSizer->GetStaticBox(), wxID_CHBGRID, wxEmptyString, wxDefaultPosition, wxDefaultSize, 0);
	HB_MainOnTopLayerSizer->Add(ChB_Grid, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);


	HB_MainOnTopLayerSizer->Add(0, 0, 1, wxEXPAND, 5);


	VB_LayerControlsSizer->Add(HB_MainOnTopLayerSizer, 0, wxEXPAND, 5);


	VSB_DrawSizer->Add(VB_LayerControlsSizer, 0, wxEXPAND, 5);


	VB_MainPanelSizer->Add(VSB_DrawSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_ToolsPanelSizer;
	VSB_ToolsPanelSizer = new wxStaticBoxSizer(new wxStaticBox(this, wxID_VSBTOOLSPANELSIZER, _("Panel nástrojů")), wxVERTICAL);

	SB_PagesBook = new wxSimplebook(VSB_ToolsPanelSizer->GetStaticBox(), wxID_SBPAGESBOOK, wxDefaultPosition, wxDefaultSize, 0);
	WP_Page1Panel = new wxPanel(SB_PagesBook, wxID_WPPAGE1PANEL, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxStaticBoxSizer* VSB_CellPropertiesSizer;
	VSB_CellPropertiesSizer = new wxStaticBoxSizer(new wxStaticBox(WP_Page1Panel, wxID_VSBCELLPROPERTIESSIZER, _("Vlastnosti dlaždic")), wxVERTICAL);

	Txt_PaintTitle = new wxStaticText(VSB_CellPropertiesSizer->GetStaticBox(), wxID_TXTPAINTTITLE, _("Vyberte nebo přetáhněte dlaždici z Content Browseru"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_PaintTitle->Wrap(-1);
	VSB_CellPropertiesSizer->Add(Txt_PaintTitle, 0, wxALL, 5);


	WP_Page1Panel->SetSizer(VSB_CellPropertiesSizer);
	WP_Page1Panel->Layout();
	VSB_CellPropertiesSizer->Fit(WP_Page1Panel);
	SB_PagesBook->AddPage(WP_Page1Panel, _("a page"), false);
	WP_Page2Panel = new wxPanel(SB_PagesBook, wxID_WPPAGE2PANEL, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_BrickProperties;
	VB_BrickProperties = new wxBoxSizer(wxVERTICAL);

	wxBoxSizer* HB_BrickSelect;
	HB_BrickSelect = new wxBoxSizer(wxHORIZONTAL);

	Txt_BrickSelect = new wxStaticText(WP_Page2Panel, wxID_TXTBRICKSELECT, _("Cihlička:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_BrickSelect->Wrap(-1);
	HB_BrickSelect->Add(Txt_BrickSelect, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxString ChC_BrickSelectChoices[] = { _("Cihlička 0"), _("Cihlička 1"), _("Cihlička 2"), _("Cihlička 3"), _("Cihlička 4"), _("Cihlička 5"), _("Cihlička 6"), _("Cihlička 7"), _("Cihlička 8"), _("Cihlička 9"), _("Cihlička 10"), wxEmptyString };
	int ChC_BrickSelectNChoices = sizeof(ChC_BrickSelectChoices) / sizeof(wxString);
	ChC_BrickSelect = new wxChoice(WP_Page2Panel, wxID_CHCBRICKSELECT, wxDefaultPosition, wxDefaultSize, ChC_BrickSelectNChoices, ChC_BrickSelectChoices, 0);
	ChC_BrickSelect->SetSelection(0);
	HB_BrickSelect->Add(ChC_BrickSelect, 1, wxALL, 5);

	SplitterBrickIcon = new wxStaticLine(WP_Page2Panel, wxID_SPLITTERBRICKICON, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_BrickSelect->Add(SplitterBrickIcon, 0, wxEXPAND | wxALL, 5);

	Bmp_BrickPreview = new wxStaticBitmap(WP_Page2Panel, wxID_BMPBRICKPREVIEW, wxNullBitmap, wxDefaultPosition, wxDefaultSize, 0);
	HB_BrickSelect->Add(Bmp_BrickPreview, 0, wxALL, 5);


	VB_BrickProperties->Add(HB_BrickSelect, 0, wxEXPAND, 5);

	SplitterBrickOptions = new wxStaticLine(WP_Page2Panel, wxID_SPLITTERBRICKOPTIONS, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_BrickProperties->Add(SplitterBrickOptions, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_BrickFileNr;
	HB_BrickFileNr = new wxBoxSizer(wxHORIZONTAL);

	Txt_BrickFrameNr = new wxStaticText(WP_Page2Panel, wxID_TXTBRICKFRAMENR, _("Soubor cihličky:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_BrickFrameNr->Wrap(-1);
	HB_BrickFileNr->Add(Txt_BrickFrameNr, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_BrickFrameNr = new wxSpinCtrl(WP_Page2Panel, wxID_SPNCTRLBRICKFRAMENR, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 10, 0);
	HB_BrickFileNr->Add(SpnCtrl_BrickFrameNr, 1, wxALL, 5);


	VB_BrickProperties->Add(HB_BrickFileNr, 0, wxEXPAND, 5);

	SplitterBrickFrameNrFrame = new wxStaticLine(WP_Page2Panel, wxID_SPLITTERBRICKFRAMENRFRAME, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_BrickProperties->Add(SplitterBrickFrameNrFrame, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_Brick1stFrame;
	HB_Brick1stFrame = new wxBoxSizer(wxHORIZONTAL);

	Txt_Brick1sFrame = new wxStaticText(WP_Page2Panel, wxID_TXTBRICK1STFRAME, _("Počáteční frame:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_Brick1sFrame->Wrap(-1);
	HB_Brick1stFrame->Add(Txt_Brick1sFrame, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_Brick1stFrame = new wxSpinCtrl(WP_Page2Panel, wxID_SPNCTRLBRICK1STFRAME, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_Brick1stFrame->Add(SpnCtrl_Brick1stFrame, 1, wxALL, 5);


	VB_BrickProperties->Add(HB_Brick1stFrame, 0, wxEXPAND, 5);

	SplitterBrick1stFrameNumFrame = new wxStaticLine(WP_Page2Panel, wxID_SPLITTERBRICK1STFRAMENUMFRAME, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_BrickProperties->Add(SplitterBrick1stFrameNumFrame, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_BrickFrames;
	HB_BrickFrames = new wxBoxSizer(wxHORIZONTAL);

	Txt_BrickNumFrame = new wxStaticText(WP_Page2Panel, wxID_TXTBRICKNUMFRAME, _("Počet framu:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_BrickNumFrame->Wrap(-1);
	HB_BrickFrames->Add(Txt_BrickNumFrame, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_BrickNumFrame = new wxSpinCtrl(WP_Page2Panel, wxID_SPNCTRLBRICKNUMFRAME, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 99, 0);
	HB_BrickFrames->Add(SpnCtrl_BrickNumFrame, 1, wxALL, 5);


	VB_BrickProperties->Add(HB_BrickFrames, 0, wxEXPAND, 5);

	SplitterBrickNumFrameSize = new wxStaticLine(WP_Page2Panel, wxID_SPLITTERBRICKNUMFRAMESIZE, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_BrickProperties->Add(SplitterBrickNumFrameSize, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_BrickXYSize;
	HB_BrickXYSize = new wxBoxSizer(wxHORIZONTAL);

	Txt_BrickXSize = new wxStaticText(WP_Page2Panel, wxID_TXTBRICKXSIZE, _("Velikost X:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_BrickXSize->Wrap(-1);
	HB_BrickXYSize->Add(Txt_BrickXSize, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_BrickXSize = new wxSpinCtrl(WP_Page2Panel, wxID_SPNCTRLBRICKXSIZE, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 10, 0);
	HB_BrickXYSize->Add(SpnCtrl_BrickXSize, 1, wxALL, 5);

	SplitterBrickXYSize = new wxStaticLine(WP_Page2Panel, wxID_SPLITTERBRICKXYSIZE, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_BrickXYSize->Add(SplitterBrickXYSize, 0, wxEXPAND | wxALL, 5);

	Txt_BrickYSize = new wxStaticText(WP_Page2Panel, wxID_TXTBRICKYSIZE, _("Velikost Y:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_BrickYSize->Wrap(-1);
	HB_BrickXYSize->Add(Txt_BrickYSize, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_BrickYSize = new wxSpinCtrl(WP_Page2Panel, wxID_SPNCTRLBRICKYSIZE, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 10, 0);
	HB_BrickXYSize->Add(SpnCtrl_BrickYSize, 1, wxALL, 5);


	VB_BrickProperties->Add(HB_BrickXYSize, 0, wxEXPAND, 5);

	SplitterBrickXYSizeType = new wxStaticLine(WP_Page2Panel, wxID_SPLITTERBRICKXYSIZETYPE, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_BrickProperties->Add(SplitterBrickXYSizeType, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_BrickType;
	HB_BrickType = new wxBoxSizer(wxHORIZONTAL);

	Txt_BrickType = new wxStaticText(WP_Page2Panel, wxID_TXTBRICKTYPE, _("Typ:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_BrickType->Wrap(-1);
	HB_BrickType->Add(Txt_BrickType, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxString ChC_BrickTypeChoices[] = { _("0 - Normální cihlička"), _("1 - Změna na cihličku"), _("2 - Nezničitelná cihlička") };
	int ChC_BrickTypeNChoices = sizeof(ChC_BrickTypeChoices) / sizeof(wxString);
	ChC_BrickType = new wxChoice(WP_Page2Panel, wxID_ANY, wxDefaultPosition, wxDefaultSize, ChC_BrickTypeNChoices, ChC_BrickTypeChoices, 0);
	ChC_BrickType->SetSelection(0);
	HB_BrickType->Add(ChC_BrickType, 1, wxALL, 5);


	VB_BrickProperties->Add(HB_BrickType, 0, wxEXPAND, 5);

	SplitterBrickTypeData = new wxStaticLine(WP_Page2Panel, wxID_SPLITTERBRICKTYPEDATA, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_BrickProperties->Add(SplitterBrickTypeData, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_BrickData;
	HB_BrickData = new wxBoxSizer(wxHORIZONTAL);

	Txt_BrickData = new wxStaticText(WP_Page2Panel, wxID_TXTBRICKDATA, _("Data:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_BrickData->Wrap(-1);
	HB_BrickData->Add(Txt_BrickData, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_BrickData = new wxSpinCtrl(WP_Page2Panel, wxID_SPNCTRLBRICKDATA, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 99, 0);
	HB_BrickData->Add(SpnCtrl_BrickData, 1, wxALL, 5);


	VB_BrickProperties->Add(HB_BrickData, 0, wxEXPAND, 5);

	SplitterBrickDataScore = new wxStaticLine(WP_Page2Panel, wxID_SPLITTERBRICKDATASCORE, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_BrickProperties->Add(SplitterBrickDataScore, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_BrickScore;
	HB_BrickScore = new wxBoxSizer(wxHORIZONTAL);

	Txt_BrickScore = new wxStaticText(WP_Page2Panel, wxID_TXTBRICKSCORE, _("Score:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_BrickScore->Wrap(-1);
	HB_BrickScore->Add(Txt_BrickScore, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_BrickScore = new wxSpinCtrl(WP_Page2Panel, wxID_SPNCTRLBRICKSCORE, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 9999, 0);
	HB_BrickScore->Add(SpnCtrl_BrickScore, 1, wxALL, 5);


	VB_BrickProperties->Add(HB_BrickScore, 0, wxEXPAND, 5);


	WP_Page2Panel->SetSizer(VB_BrickProperties);
	WP_Page2Panel->Layout();
	VB_BrickProperties->Fit(WP_Page2Panel);
	SB_PagesBook->AddPage(WP_Page2Panel, _("a page"), false);
	WP_Page3Panel = new wxPanel(SB_PagesBook, wxID_WPPAGE3PANEL, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_BallShipProperties;
	VB_BallShipProperties = new wxBoxSizer(wxVERTICAL);

	wxBoxSizer* HB_BallStartSpeed;
	HB_BallStartSpeed = new wxBoxSizer(wxHORIZONTAL);

	Txt_BallStartSpeed = new wxStaticText(WP_Page3Panel, wxID_TXTBALLSTARTSPEED, _("Počáteční rychlost míčku:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_BallStartSpeed->Wrap(-1);
	HB_BallStartSpeed->Add(Txt_BallStartSpeed, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrlD_BallStartSpeed = new wxSpinCtrlDouble(WP_Page3Panel, wxID_SPNCTRLBALLSTARTPSEED, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 100, 0, 0.01);
	SpnCtrlD_BallStartSpeed->SetDigits(2);
	HB_BallStartSpeed->Add(SpnCtrlD_BallStartSpeed, 1, wxALL, 5);


	VB_BallShipProperties->Add(HB_BallStartSpeed, 0, wxEXPAND, 5);

	SplitterBallStartMaxSpeed = new wxStaticLine(WP_Page3Panel, wxID_SPLITTERBALLSTARTMAXSPEED, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_BallShipProperties->Add(SplitterBallStartMaxSpeed, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_BallMaxSpeed;
	HB_BallMaxSpeed = new wxBoxSizer(wxHORIZONTAL);

	Txt_BallMaxSpeed = new wxStaticText(WP_Page3Panel, wxID_TXTBALLMAXSPEED, _("Maximální rychlost míčku:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_BallMaxSpeed->Wrap(-1);
	HB_BallMaxSpeed->Add(Txt_BallMaxSpeed, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrlD_BallMaxSpeed = new wxSpinCtrlDouble(WP_Page3Panel, wxID_SPNCTRLDBALLMAXSPEED, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 100, 0, 0.01);
	SpnCtrlD_BallMaxSpeed->SetDigits(2);
	HB_BallMaxSpeed->Add(SpnCtrlD_BallMaxSpeed, 1, wxALL, 5);


	VB_BallShipProperties->Add(HB_BallMaxSpeed, 0, wxEXPAND, 5);

	SplitterBallMaxSpeedAdd = new wxStaticLine(WP_Page3Panel, wxID_SPLITTERBALLMAXSPEEDADD, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_BallShipProperties->Add(SplitterBallMaxSpeedAdd, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_BallSpeedAdd;
	HB_BallSpeedAdd = new wxBoxSizer(wxHORIZONTAL);

	Txt_BallSpeedAdd = new wxStaticText(WP_Page3Panel, wxID_TXTBALLSPEEDADD, _("Přidání rychlosti při každém odrazu:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_BallSpeedAdd->Wrap(-1);
	HB_BallSpeedAdd->Add(Txt_BallSpeedAdd, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrlD_BallSpeedAdd = new wxSpinCtrlDouble(WP_Page3Panel, wxID_SPNCTRLBALLSPEEDADD, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 1, 0, 0.001);
	SpnCtrlD_BallSpeedAdd->SetDigits(3);
	HB_BallSpeedAdd->Add(SpnCtrlD_BallSpeedAdd, 1, wxALL, 5);


	VB_BallShipProperties->Add(HB_BallSpeedAdd, 0, wxEXPAND, 5);

	SplitterBallSpeedAddShipSpeed = new wxStaticLine(WP_Page3Panel, wxID_SPLITTERBALLSPEEDADDSHIPSPEED, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_BallShipProperties->Add(SplitterBallSpeedAddShipSpeed, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_ShipSpeed;
	HB_ShipSpeed = new wxBoxSizer(wxHORIZONTAL);

	Txt_ShipSpeed = new wxStaticText(WP_Page3Panel, wxID_TXTSHIPSPEED, _("Rychlost rakety:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ShipSpeed->Wrap(-1);
	HB_ShipSpeed->Add(Txt_ShipSpeed, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_ShipSpeed = new wxSpinCtrl(WP_Page3Panel, wxID_SPNCTRLSHIPSPEED, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 99, 0);
	HB_ShipSpeed->Add(SpnCtrl_ShipSpeed, 1, wxALL, 5);


	VB_BallShipProperties->Add(HB_ShipSpeed, 0, wxEXPAND, 5);

	SplitterShipSpeedAngle = new wxStaticLine(WP_Page3Panel, wxID_SPLITTERSHIPSPEEDANHGLE, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_BallShipProperties->Add(SplitterShipSpeedAngle, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_AngleShip;
	HB_AngleShip = new wxBoxSizer(wxHORIZONTAL);

	Txt_AngleShip = new wxStaticText(WP_Page3Panel, wxID_TXTANGLESHIP, _("Úhel odrazu lodě (PI/číslo):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_AngleShip->Wrap(-1);
	HB_AngleShip->Add(Txt_AngleShip, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_AngleShip = new wxSpinCtrl(WP_Page3Panel, wxID_SPNCTRLANGLESHIP, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 360, 0);
	HB_AngleShip->Add(SpnCtrl_AngleShip, 1, wxALL, 5);


	VB_BallShipProperties->Add(HB_AngleShip, 0, wxEXPAND, 5);

	SplitterAngleShipBrick = new wxStaticLine(WP_Page3Panel, wxID_SPLITTERANGLESHIPBRICK, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_BallShipProperties->Add(SplitterAngleShipBrick, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_AngleBrick;
	HB_AngleBrick = new wxBoxSizer(wxHORIZONTAL);

	Txt_AngleBrick = new wxStaticText(WP_Page3Panel, wxID_TXTANGLEBRICK, _("Úhel odrazu kostky (PI/číslo):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_AngleBrick->Wrap(-1);
	HB_AngleBrick->Add(Txt_AngleBrick, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_AngleBrick = new wxSpinCtrl(WP_Page3Panel, wxID_SPNCTRLANGLEBRUCK, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 360, 0);
	HB_AngleBrick->Add(SpnCtrl_AngleBrick, 1, wxALL, 5);


	VB_BallShipProperties->Add(HB_AngleBrick, 0, wxEXPAND, 5);


	WP_Page3Panel->SetSizer(VB_BallShipProperties);
	WP_Page3Panel->Layout();
	VB_BallShipProperties->Fit(WP_Page3Panel);
	SB_PagesBook->AddPage(WP_Page3Panel, _("a page"), false);
	WP_Page4Panel = new wxPanel(SB_PagesBook, wxID_WPPAGE3PANEL, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_Bonus;
	VB_Bonus = new wxBoxSizer(wxVERTICAL);

	wxBoxSizer* HB_BonusSpeed;
	HB_BonusSpeed = new wxBoxSizer(wxHORIZONTAL);

	Txt_BonusSpeed = new wxStaticText(WP_Page4Panel, wxID_TXTBONUSSPEED, _("Bonusová rychlost:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_BonusSpeed->Wrap(-1);
	HB_BonusSpeed->Add(Txt_BonusSpeed, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_BonusSpeed = new wxSpinCtrl(WP_Page4Panel, wxID_SPNCTRLBONUSSPEED, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 10, 0);
	HB_BonusSpeed->Add(SpnCtrl_BonusSpeed, 1, wxALL, 5);


	VB_Bonus->Add(HB_BonusSpeed, 0, wxEXPAND, 5);

	SplitterBonusSpeedRnd = new wxStaticLine(WP_Page4Panel, wxID_SPLITTERBONUSSPEEDRND, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_Bonus->Add(SplitterBonusSpeedRnd, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_BonusRnd;
	HB_BonusRnd = new wxBoxSizer(wxHORIZONTAL);

	Txt_BonusRnd = new wxStaticText(WP_Page4Panel, wxID_TXTBONUSRND, _("Náhodnost bonusu (%*10):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_BonusRnd->Wrap(-1);
	HB_BonusRnd->Add(Txt_BonusRnd, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_BonusRnd = new wxSpinCtrl(WP_Page4Panel, wxID_SPNCTRLBONUSRND, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 9999, 0);
	HB_BonusRnd->Add(SpnCtrl_BonusRnd, 1, wxALL, 5);


	VB_Bonus->Add(HB_BonusRnd, 0, wxEXPAND, 5);

	SplitterBonusRndType = new wxStaticLine(WP_Page4Panel, wxID_SPLITTERBONUSRNDTYPE, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_Bonus->Add(SplitterBonusRndType, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_BonusSelect;
	HB_BonusSelect = new wxBoxSizer(wxHORIZONTAL);

	Txt_BonusSelect = new wxStaticText(WP_Page4Panel, wxID_TXTBONUSSELECT, _("Bonus:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_BonusSelect->Wrap(-1);
	HB_BonusSelect->Add(Txt_BonusSelect, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxString ChC_BonusSelectChoices[] = { _("Bonus 0 - Rozšíření lodě"), _("Bonus 1 - Extra míčky (počet v data)"), _("Bonus 2 - Zpomalení míčku (data o kolik)"), _("Bonus 3 - Další úroveň"), _("Bonus 4 - Odebrání života (data - počet)"), _("Bonus 5 - Extra život (data - počet)"), _("Bonus 6 - Zrychlení míčku"), _("Bonus 7 - Přichytávač míčku") };
	int ChC_BonusSelectNChoices = sizeof(ChC_BonusSelectChoices) / sizeof(wxString);
	ChC_BonusSelect = new wxChoice(WP_Page4Panel, wxID_CHCBONUSSELECT, wxDefaultPosition, wxDefaultSize, ChC_BonusSelectNChoices, ChC_BonusSelectChoices, 0);
	ChC_BonusSelect->SetSelection(0);
	HB_BonusSelect->Add(ChC_BonusSelect, 1, wxALL, 5);

	SplitterBonusSelectBmp = new wxStaticLine(WP_Page4Panel, wxID_SPLITTERBONUSSELECTBMP, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_BonusSelect->Add(SplitterBonusSelectBmp, 0, wxEXPAND | wxALL, 5);

	Bmp_Bonus = new wxStaticBitmap(WP_Page4Panel, wxID_BMPBONUS, wxNullBitmap, wxDefaultPosition, wxDefaultSize, 0);
	HB_BonusSelect->Add(Bmp_Bonus, 0, wxALL, 5);


	VB_Bonus->Add(HB_BonusSelect, 0, wxEXPAND, 5);

	SplitterBonusTypeFile = new wxStaticLine(WP_Page4Panel, wxID_SPLITTERBONUSTYPEFILE, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_Bonus->Add(SplitterBonusTypeFile, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_BonusFile;
	HB_BonusFile = new wxBoxSizer(wxHORIZONTAL);

	Txt_BonusFile = new wxStaticText(WP_Page4Panel, wxID_TXTBONUSFILE, _("Soubor bonusu:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_BonusFile->Wrap(-1);
	HB_BonusFile->Add(Txt_BonusFile, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_BonusFile = new wxSpinCtrl(WP_Page4Panel, wxID_SPNCTRLBONUSFILE, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 10, 0);
	HB_BonusFile->Add(SpnCtrl_BonusFile, 1, wxALL, 5);


	VB_Bonus->Add(HB_BonusFile, 0, wxEXPAND, 5);

	SplitterBonusFile1stFrame = new wxStaticLine(WP_Page4Panel, wxID_SPLITTERBONUSFILE1STFRAME, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_Bonus->Add(SplitterBonusFile1stFrame, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_Bonus1stFrame;
	HB_Bonus1stFrame = new wxBoxSizer(wxHORIZONTAL);

	Txt_Bonus1stFrame = new wxStaticText(WP_Page4Panel, wxID_TXTBONUS1STFRAME, _("Počáteční frame:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_Bonus1stFrame->Wrap(-1);
	HB_Bonus1stFrame->Add(Txt_Bonus1stFrame, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_Bonus1stFrame = new wxSpinCtrl(WP_Page4Panel, wxID_SPNCTRLBONUS1STFRAME, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_Bonus1stFrame->Add(SpnCtrl_Bonus1stFrame, 1, wxALL, 5);


	VB_Bonus->Add(HB_Bonus1stFrame, 0, wxEXPAND, 5);

	SplitterBonus1stFrameFrames = new wxStaticLine(WP_Page4Panel, wxID_SPLITTERBONUS1STFRAMEFRAMES, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_Bonus->Add(SplitterBonus1stFrameFrames, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_BonusFrames;
	HB_BonusFrames = new wxBoxSizer(wxHORIZONTAL);

	Txt_BonusFrames = new wxStaticText(WP_Page4Panel, wxID_TXTBONUSFRAMES, _("Počet framu:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_BonusFrames->Wrap(-1);
	HB_BonusFrames->Add(Txt_BonusFrames, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_BonusFrames = new wxSpinCtrl(WP_Page4Panel, wxID_SPNCTRLBONUSFRAMES, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 99, 0);
	HB_BonusFrames->Add(SpnCtrl_BonusFrames, 1, wxALL, 5);


	VB_Bonus->Add(HB_BonusFrames, 0, wxEXPAND, 5);

	SplitterBonusFramesBonusRnd = new wxStaticLine(WP_Page4Panel, wxID_SPLITTERBONUSFRAMEBONUSRND, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_Bonus->Add(SplitterBonusFramesBonusRnd, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_BonusRndSpawn;
	HB_BonusRndSpawn = new wxBoxSizer(wxHORIZONTAL);

	Txt_BonusRndSpawn = new wxStaticText(WP_Page4Panel, wxID_TXTBONUSRNDSPAWN, _("Šance zisku bonusu:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_BonusRndSpawn->Wrap(-1);
	HB_BonusRndSpawn->Add(Txt_BonusRndSpawn, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_BonusRndSpawn = new wxSpinCtrl(WP_Page4Panel, wxID_SPNCTRLBONUSRNDSPAWN, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 99, 0);
	HB_BonusRndSpawn->Add(SpnCtrl_BonusRndSpawn, 1, wxALL, 5);


	VB_Bonus->Add(HB_BonusRndSpawn, 0, wxEXPAND, 5);

	SplitterBonusSpawnRndBonusType = new wxStaticLine(WP_Page4Panel, wxID_SPLITTERBONUSSPAWNRNDBONUSTYPE, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_Bonus->Add(SplitterBonusSpawnRndBonusType, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_BonusType;
	HB_BonusType = new wxBoxSizer(wxHORIZONTAL);

	Txt_BonusType = new wxStaticText(WP_Page4Panel, wxID_TXTBONUSTYPE, _("Typ bonusu:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_BonusType->Wrap(-1);
	HB_BonusType->Add(Txt_BonusType, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_BonusType = new wxSpinCtrl(WP_Page4Panel, wxID_SPNCTRLBONUSTYPE, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 10, 0);
	HB_BonusType->Add(SpnCtrl_BonusType, 1, wxALL, 5);


	VB_Bonus->Add(HB_BonusType, 0, wxEXPAND, 5);

	SplitterBonusTypeData = new wxStaticLine(WP_Page4Panel, wxID_SPLITTERBONUSTYPEDATA, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_Bonus->Add(SplitterBonusTypeData, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_BonusData;
	HB_BonusData = new wxBoxSizer(wxHORIZONTAL);

	Txt_BonusData = new wxStaticText(WP_Page4Panel, wxID_TXTBONUSDATA, _("Data bonusu:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_BonusData->Wrap(-1);
	HB_BonusData->Add(Txt_BonusData, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_BonusData = new wxSpinCtrl(WP_Page4Panel, wxID_SPNCTRLBONUSDATA, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 10, 0);
	HB_BonusData->Add(SpnCtrl_BonusData, 1, wxALL, 5);


	VB_Bonus->Add(HB_BonusData, 0, wxEXPAND, 5);

	SplitterBonusDataNums = new wxStaticLine(WP_Page4Panel, wxID_SPLITTERBONUSDATANUMS, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_Bonus->Add(SplitterBonusDataNums, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_BonusNums;
	HB_BonusNums = new wxBoxSizer(wxHORIZONTAL);

	Txt_BonusNumsBonus = new wxStaticText(WP_Page4Panel, wxID_TXTBONUSNUMSBONUS, _("Počet bodů za bonus:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_BonusNumsBonus->Wrap(-1);
	HB_BonusNums->Add(Txt_BonusNumsBonus, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_BonusNumsBonus = new wxSpinCtrl(WP_Page4Panel, wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_BonusNums->Add(SpnCtrl_BonusNumsBonus, 1, wxALL, 5);

	SplitterBonusNumBallBonus = new wxStaticLine(WP_Page4Panel, wxID_SPLITTERBONUSNUMBALLBONUS, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_BonusNums->Add(SplitterBonusNumBallBonus, 0, wxEXPAND | wxALL, 5);

	Txt_BonusBall = new wxStaticText(WP_Page4Panel, wxID_TXTBONUSBALL, _("Počet bodů za míček:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_BonusBall->Wrap(-1);
	HB_BonusNums->Add(Txt_BonusBall, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_BonusBall = new wxSpinCtrl(WP_Page4Panel, wxID_SPNCTRLBONUSBALL, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_BonusNums->Add(SpnCtrl_BonusBall, 1, wxALL, 5);


	VB_Bonus->Add(HB_BonusNums, 0, wxEXPAND, 5);


	WP_Page4Panel->SetSizer(VB_Bonus);
	WP_Page4Panel->Layout();
	VB_Bonus->Fit(WP_Page4Panel);
	SB_PagesBook->AddPage(WP_Page4Panel, _("a page"), false);

	VSB_ToolsPanelSizer->Add(SB_PagesBook, 1, wxEXPAND | wxALL, 5);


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

P_MiniGameArkPanel::~P_MiniGameArkPanel()
{}
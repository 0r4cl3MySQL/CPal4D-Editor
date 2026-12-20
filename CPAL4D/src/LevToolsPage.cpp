#include "LevToolsPage.h"

///////////////////////////////////////////////////////////////////////////

P_LevToolsPage::P_LevToolsPage(wxWindow* parent, wxWindowID id, const wxPoint& pos, const wxSize& size, long style, const wxString& name) : wxPanel(parent, id, pos, size, style, name)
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

	wxStaticBoxSizer* VSB_LayersDrawSizer;
	VSB_LayersDrawSizer = new wxStaticBoxSizer(new wxStaticBox(this, wxID_VSBLAYERSDRAWSIZER, _("Vrstvy a kreslení")), wxVERTICAL);

	wxBoxSizer* HB_LayerTypeSizer;
	HB_LayerTypeSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_LayerTypeTitle = new wxStaticText(VSB_LayersDrawSizer->GetStaticBox(), wxID_TXTLAYERTYPETITLE, _("Typ vrstvy:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_LayerTypeTitle->Wrap(-1);
	HB_LayerTypeSizer->Add(Txt_LayerTypeTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxString ChC_LayerTypeChoices[] = { _("Vrstva 1: Zdi (mainGfx)"), _("Vrstva 2: Entity (Hráč, Potvory, Koule)") };
	int ChC_LayerTypeNChoices = sizeof(ChC_LayerTypeChoices) / sizeof(wxString);
	ChC_LayerType = new wxChoice(VSB_LayersDrawSizer->GetStaticBox(), wxID_CHCLAYERTYPE, wxDefaultPosition, wxDefaultSize, ChC_LayerTypeNChoices, ChC_LayerTypeChoices, 0);
	ChC_LayerType->SetSelection(0);
	HB_LayerTypeSizer->Add(ChC_LayerType, 1, wxALL, 5);


	VSB_LayersDrawSizer->Add(HB_LayerTypeSizer, 1, wxEXPAND, 5);

	SplitterAutoEdgeIni = new wxStaticLine(VSB_LayersDrawSizer->GetStaticBox(), wxID_SPLITTERAUTOEDGEINI, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_LayersDrawSizer->Add(SplitterAutoEdgeIni, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_IniSizer;
	HB_IniSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_IniTitle = new wxStaticText(VSB_LayersDrawSizer->GetStaticBox(), wxID_TXTINITITLE, _("GFX ID:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_IniTitle->Wrap(-1);
	HB_IniSizer->Add(Txt_IniTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	TxtCtrl_Ini = new wxTextCtrl(VSB_LayersDrawSizer->GetStaticBox(), wxID_TXTCTRLINI, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_READONLY | wxTE_RICH | wxTE_RICH2);
	HB_IniSizer->Add(TxtCtrl_Ini, 1, wxALL, 5);


	VSB_LayersDrawSizer->Add(HB_IniSizer, 1, wxEXPAND, 5);

	SplitterIniBrush = new wxStaticLine(VSB_LayersDrawSizer->GetStaticBox(), wxID_SPLITTERINIBRUSH, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_LayersDrawSizer->Add(SplitterIniBrush, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_BrushSizer;
	HB_BrushSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_BrushSizeTitle = new wxStaticText(VSB_LayersDrawSizer->GetStaticBox(), wxID_TXTBRUSHSIZETITLE, _("Velikost štětce:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_BrushSizeTitle->Wrap(-1);
	HB_BrushSizer->Add(Txt_BrushSizeTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_XSizeBrush = new wxSpinCtrl(VSB_LayersDrawSizer->GetStaticBox(), wxID_SPNCTRLXSIZEBRUSH, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_BrushSizer->Add(SpnCtrl_XSizeBrush, 1, wxALL, 5);

	SplitterXYBrushSize = new wxStaticLine(VSB_LayersDrawSizer->GetStaticBox(), wxID_SPLITTERXYBRUSHSIZE, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL | wxLI_VERTICAL);
	HB_BrushSizer->Add(SplitterXYBrushSize, 0, wxEXPAND | wxALL, 5);

	SpnCtrl_YSizeBrush = new wxSpinCtrl(VSB_LayersDrawSizer->GetStaticBox(), wxID_SPNCTRLYSIZEBRUSH, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_BrushSizer->Add(SpnCtrl_YSizeBrush, 1, wxALL, 5);


	VSB_LayersDrawSizer->Add(HB_BrushSizer, 1, wxEXPAND, 5);

	wxBoxSizer* VB_LayerControlsSizer;
	VB_LayerControlsSizer = new wxBoxSizer(wxVERTICAL);

	wxBoxSizer* HB_MainOnTopLayerSizer;
	HB_MainOnTopLayerSizer = new wxBoxSizer(wxHORIZONTAL);


	HB_MainOnTopLayerSizer->Add(0, 0, 1, wxEXPAND, 5);

	Txt_MainLayerTitle = new wxStaticText(VSB_LayersDrawSizer->GetStaticBox(), wxID_TXTMAINLAYERTITLE, _("Zobrazit pozadí:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_MainLayerTitle->Wrap(-1);
	HB_MainOnTopLayerSizer->Add(Txt_MainLayerTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	ChB_MainLayer = new wxCheckBox(VSB_LayersDrawSizer->GetStaticBox(), wxID_CHBMAINLAYER, wxEmptyString, wxDefaultPosition, wxDefaultSize, 0);
	HB_MainOnTopLayerSizer->Add(ChB_MainLayer, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SplitterMainOnTopLayer = new wxStaticLine(VSB_LayersDrawSizer->GetStaticBox(), wxID_SPLITTERMAINONTOPLAYER, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_MainOnTopLayerSizer->Add(SplitterMainOnTopLayer, 0, wxEXPAND | wxALL, 5);

	Txt_WallsTitle = new wxStaticText(VSB_LayersDrawSizer->GetStaticBox(), wxID_TXTWALLSTITLE, _("Zobrazit zdi:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_WallsTitle->Wrap(-1);
	HB_MainOnTopLayerSizer->Add(Txt_WallsTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	ChB_OnTopLayer = new wxCheckBox(VSB_LayersDrawSizer->GetStaticBox(), wxID_CHBONTOPLAYER, wxEmptyString, wxDefaultPosition, wxDefaultSize, 0);
	HB_MainOnTopLayerSizer->Add(ChB_OnTopLayer, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SplitterWallsEntites = new wxStaticLine(VSB_LayersDrawSizer->GetStaticBox(), wxID_SPLITTERWALLSENTITES, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_MainOnTopLayerSizer->Add(SplitterWallsEntites, 0, wxEXPAND | wxALL, 5);

	Txt_ShowEntites = new wxStaticText(VSB_LayersDrawSizer->GetStaticBox(), wxID_TXTSHOWENTITES, _("Zobrazit entity:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ShowEntites->Wrap(-1);
	HB_MainOnTopLayerSizer->Add(Txt_ShowEntites, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	ChcB_ShowLinks = new wxCheckBox(VSB_LayersDrawSizer->GetStaticBox(), wxID_CHCBSHOWLINKS, wxEmptyString, wxDefaultPosition, wxDefaultSize, 0);
	HB_MainOnTopLayerSizer->Add(ChcB_ShowLinks, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);


	HB_MainOnTopLayerSizer->Add(0, 0, 1, wxEXPAND, 5);


	VB_LayerControlsSizer->Add(HB_MainOnTopLayerSizer, 0, wxEXPAND, 5);


	VSB_LayersDrawSizer->Add(VB_LayerControlsSizer, 0, wxEXPAND, 5);


	VB_MainPanelSizer->Add(VSB_LayersDrawSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_ToolsPanelSizer;
	VSB_ToolsPanelSizer = new wxStaticBoxSizer(new wxStaticBox(this, wxID_VSBTOOLSPANELSIZER, _("Panel nástrojů")), wxVERTICAL);

	SB_ToolsNotebook = new wxSimplebook(VSB_ToolsPanelSizer->GetStaticBox(), wxID_SBTOOLSNOTEBOOK, wxDefaultPosition, wxDefaultSize, 0);
	WP_Page1Panel = new wxPanel(SB_ToolsNotebook, wxID_WPPAGE1PANEL, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxStaticBoxSizer* VSB_CellPropertiesSizer;
	VSB_CellPropertiesSizer = new wxStaticBoxSizer(new wxStaticBox(WP_Page1Panel, wxID_VSBCELLPROPERTIESSIZER, _("Vlastnosti dlaždic")), wxVERTICAL);

	Txt_PaintTitle = new wxStaticText(VSB_CellPropertiesSizer->GetStaticBox(), wxID_TXTPAINTTITLE, _("Vyberte nebo přetáhněte dlaždici z Content Browseru"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_PaintTitle->Wrap(-1);
	VSB_CellPropertiesSizer->Add(Txt_PaintTitle, 0, wxALL, 5);


	WP_Page1Panel->SetSizer(VSB_CellPropertiesSizer);
	WP_Page1Panel->Layout();
	VSB_CellPropertiesSizer->Fit(WP_Page1Panel);
	SB_ToolsNotebook->AddPage(WP_Page1Panel, _("a page"), false);
	WP_Page2Panel = new wxPanel(SB_ToolsNotebook, wxID_WPPAGE2PANEL, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxStaticBoxSizer* VSB_EntitiesSizer;
	VSB_EntitiesSizer = new wxStaticBoxSizer(new wxStaticBox(WP_Page2Panel, wxID_VSBENTITESSIZER, _("Inspektor a Vkládání entit")), wxVERTICAL);

	wxBoxSizer* HB_EntitTypeSizer;
	HB_EntitTypeSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_EntitTypeTitle = new wxStaticText(VSB_EntitiesSizer->GetStaticBox(), wxID_TXTENTITTYPETITLE, _("Typ entity:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_EntitTypeTitle->Wrap(-1);
	HB_EntitTypeSizer->Add(Txt_EntitTypeTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxString ChC_EntitTypeChoices[] = { _("Entita (crXX)") };
	int ChC_EntitTypeNChoices = sizeof(ChC_EntitTypeChoices) / sizeof(wxString);
	ChC_EntitType = new wxChoice(VSB_EntitiesSizer->GetStaticBox(), wxID_CHCENTITTYPE, wxDefaultPosition, wxDefaultSize, ChC_EntitTypeNChoices, ChC_EntitTypeChoices, 0);
	ChC_EntitType->SetSelection(0);
	HB_EntitTypeSizer->Add(ChC_EntitType, 1, wxALL, 5);


	VSB_EntitiesSizer->Add(HB_EntitTypeSizer, 0, wxEXPAND, 5);

	SplitterEntitTypeEntit = new wxStaticLine(VSB_EntitiesSizer->GetStaticBox(), wxID_SPLITTERENTITTYPEENTIT, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_EntitiesSizer->Add(SplitterEntitTypeEntit, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_EntitSizer;
	HB_EntitSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_EntitTitle = new wxStaticText(VSB_EntitiesSizer->GetStaticBox(), wxID_TXTENTITTITLE, _("Entita:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_EntitTitle->Wrap(-1);
	HB_EntitSizer->Add(Txt_EntitTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxArrayString ChC_EntitChoices;
	ChC_Entit = new wxChoice(VSB_EntitiesSizer->GetStaticBox(), wxID_CHCENTIT, wxDefaultPosition, wxDefaultSize, ChC_EntitChoices, 0);
	ChC_Entit->SetSelection(0);
	HB_EntitSizer->Add(ChC_Entit, 1, wxALL, 5);


	VSB_EntitiesSizer->Add(HB_EntitSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_PositionSizer;
	VSB_PositionSizer = new wxStaticBoxSizer(new wxStaticBox(VSB_EntitiesSizer->GetStaticBox(), wxID_VSBPOSITIONSIZER, _("Pozice entit")), wxVERTICAL);

	wxBoxSizer* HB_XPosSizer;
	HB_XPosSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_XPosTitle = new wxStaticText(VSB_PositionSizer->GetStaticBox(), wxID_TXTXPOSTITLE, _("Pozice X:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_XPosTitle->Wrap(-1);
	HB_XPosSizer->Add(Txt_XPosTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_XPos = new wxSpinCtrl(VSB_PositionSizer->GetStaticBox(), wxID_SPNCTRLXPOS, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_XPosSizer->Add(SpnCtrl_XPos, 1, wxALL, 5);


	VSB_PositionSizer->Add(HB_XPosSizer, 0, wxEXPAND, 5);

	SplitterXYPos = new wxStaticLine(VSB_PositionSizer->GetStaticBox(), wxID_SPLITTEREYPOS, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_PositionSizer->Add(SplitterXYPos, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_YPosSizer;
	HB_YPosSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_YPosTitle = new wxStaticText(VSB_PositionSizer->GetStaticBox(), wxID_TXTYPOSTITLE, _("Pozice Y:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_YPosTitle->Wrap(-1);
	HB_YPosSizer->Add(Txt_YPosTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_YPos = new wxSpinCtrl(VSB_PositionSizer->GetStaticBox(), wxID_SPNCTRLYPOS, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 10, 0);
	HB_YPosSizer->Add(SpnCtrl_YPos, 1, wxALL, 5);


	VSB_PositionSizer->Add(HB_YPosSizer, 0, wxEXPAND, 5);


	VSB_EntitiesSizer->Add(VSB_PositionSizer, 0, wxEXPAND, 5);

	wxBoxSizer* VB_RemoveEntitSizer;
	VB_RemoveEntitSizer = new wxBoxSizer(wxVERTICAL);

	Btn_DeleteEntit = new wxButton(VSB_EntitiesSizer->GetStaticBox(), wxID_BTNDELETEENTIT, _("Smazat vybranou entitu"), wxDefaultPosition, wxDefaultSize, 0);
	VB_RemoveEntitSizer->Add(Btn_DeleteEntit, 0, wxALL | wxALIGN_CENTER_HORIZONTAL, 5);


	VSB_EntitiesSizer->Add(VB_RemoveEntitSizer, 0, wxEXPAND, 5);


	WP_Page2Panel->SetSizer(VSB_EntitiesSizer);
	WP_Page2Panel->Layout();
	VSB_EntitiesSizer->Fit(WP_Page2Panel);
	SB_ToolsNotebook->AddPage(WP_Page2Panel, _("a page"), false);

	VSB_ToolsPanelSizer->Add(SB_ToolsNotebook, 1, wxEXPAND | wxALL, 5);


	VB_MainPanelSizer->Add(VSB_ToolsPanelSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_FileAndProperties;
	VSB_FileAndProperties = new wxStaticBoxSizer(new wxStaticBox(this, wxID_VSBFILEANDPROPERTIES, _("Soubory a vlastnosti entit")), wxVERTICAL);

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

P_LevToolsPage::~P_LevToolsPage()
{}
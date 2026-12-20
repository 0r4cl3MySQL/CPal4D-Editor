#include "MiniGameAssembly3ToolsPage.h"

///////////////////////////////////////////////////////////////////////////

P_MiniGameAssembly3Panel::P_MiniGameAssembly3Panel(wxWindow* parent, wxWindowID id, const wxPoint& pos, const wxSize& size, long style, const wxString& name) : wxPanel(parent, id, pos, size, style, name)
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

	SplitterControlsTime = new wxStaticLine(VSB_LevelManagementSizer->GetStaticBox(), wxID_SPLITTERCONTROLSTIME, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_LevelToolsSizer->Add(SplitterControlsTime, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* VB_TimeGridSizer;
	VB_TimeGridSizer = new wxBoxSizer(wxVERTICAL);

	wxBoxSizer* HB_TimeLimitSizer;
	HB_TimeLimitSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_TimeLimitTitle = new wxStaticText(VSB_LevelManagementSizer->GetStaticBox(), wxID_TXTTIMELIMITTITLE, _("Časový limit:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_TimeLimitTitle->Wrap(-1);
	HB_TimeLimitSizer->Add(Txt_TimeLimitTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_TimeLimit = new wxSpinCtrl(VSB_LevelManagementSizer->GetStaticBox(), wxID_SPNCTRLTIMELIMIT, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 9999999, 0);
	HB_TimeLimitSizer->Add(SpnCtrl_TimeLimit, 1, wxALL, 5);


	VB_TimeGridSizer->Add(HB_TimeLimitSizer, 0, wxEXPAND, 5);

	SplitterTimeGrid = new wxStaticLine(VSB_LevelManagementSizer->GetStaticBox(), wxID_SPLITTERTIMEGRID, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_TimeGridSizer->Add(SplitterTimeGrid, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_GridSizer;
	HB_GridSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_GridTitle = new wxStaticText(VSB_LevelManagementSizer->GetStaticBox(), wxID_TXTGRIDTITLE, _("Rozměr mřížky:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_GridTitle->Wrap(-1);
	HB_GridSizer->Add(Txt_GridTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_XGrid = new wxSpinCtrl(VSB_LevelManagementSizer->GetStaticBox(), wxID_SPNCTRLXGRID, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_GridSizer->Add(SpnCtrl_XGrid, 1, wxALL, 5);

	SplitterXYGrid = new wxStaticLine(VSB_LevelManagementSizer->GetStaticBox(), wxID_SPLITTERXYGRID, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_GridSizer->Add(SplitterXYGrid, 0, wxEXPAND | wxALL, 5);

	SpnCtrl_YGrid = new wxSpinCtrl(VSB_LevelManagementSizer->GetStaticBox(), wxID_SPNCTRLYGRID, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_GridSizer->Add(SpnCtrl_YGrid, 1, wxALL, 5);


	VB_TimeGridSizer->Add(HB_GridSizer, 0, wxEXPAND, 5);

	SplitterGridDeleteLevel = new wxStaticLine(VSB_LevelManagementSizer->GetStaticBox(), wxID_SPLITTERGRIDDELETELEVEL, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_TimeGridSizer->Add(SplitterGridDeleteLevel, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_MusicDir;
	HB_MusicDir = new wxBoxSizer(wxHORIZONTAL);

	Txt_MusicFile = new wxStaticText(VSB_LevelManagementSizer->GetStaticBox(), wxID_TXTMUSICFILE, _("Hudba:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_MusicFile->Wrap(-1);
	HB_MusicDir->Add(Txt_MusicFile, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxArrayString ChC_MusicFileChoices;
	ChC_MusicFile = new wxChoice(VSB_LevelManagementSizer->GetStaticBox(), wxID_CHCMUSICFILE, wxDefaultPosition, wxDefaultSize, ChC_MusicFileChoices, 0);
	ChC_MusicFile->SetSelection(0);
	HB_MusicDir->Add(ChC_MusicFile, 1, wxALL, 5);


	VB_TimeGridSizer->Add(HB_MusicDir, 1, wxEXPAND, 5);

	Splitter_MusicMedalsAfter = new wxStaticLine(VSB_LevelManagementSizer->GetStaticBox(), wxID_SPLITTERMUSICMEDALSAFTER, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_TimeGridSizer->Add(Splitter_MusicMedalsAfter, 0, wxEXPAND | wxALL, 5);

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

	wxString ChC_LayerTypeChoices[] = { _("Vrstva 1: Podlaha, Zdi a Světla(lineXX > mainGfx)"), _("Vrstva 2: Objekty a Logika (ontopXX > ontopGfx)"), _("Vrstva 3: Entity (Hráč, Potvory, Klíče, Zámky)"), _("Vrstva 4: Cesty a Vazby (wayXX a ontop_data2_X)") };
	int ChC_LayerTypeNChoices = sizeof(ChC_LayerTypeChoices) / sizeof(wxString);
	ChC_LayerType = new wxChoice(VSB_LayersDrawSizer->GetStaticBox(), wxID_CHCLAYERTYPE, wxDefaultPosition, wxDefaultSize, ChC_LayerTypeNChoices, ChC_LayerTypeChoices, 0);
	ChC_LayerType->SetSelection(0);
	HB_LayerTypeSizer->Add(ChC_LayerType, 1, wxALL, 5);


	VSB_LayersDrawSizer->Add(HB_LayerTypeSizer, 1, wxEXPAND, 5);

	SplitterLayerTypeAutoEdge = new wxStaticLine(VSB_LayersDrawSizer->GetStaticBox(), wxID_SPLITTERLAYERTYPEAUTOEDGE, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_LayersDrawSizer->Add(SplitterLayerTypeAutoEdge, 0, wxEXPAND | wxALL, 5);

	ChcB_AutoEdge = new wxCheckBox(VSB_LayersDrawSizer->GetStaticBox(), wxID_CHCBAUTOEDGE, _("Automatické stíny a okraje:"), wxDefaultPosition, wxDefaultSize, wxALIGN_RIGHT);
	VSB_LayersDrawSizer->Add(ChcB_AutoEdge, 0, wxALL, 5);

	SplitterAutoEdgeIni = new wxStaticLine(VSB_LayersDrawSizer->GetStaticBox(), wxID_SPLITTERAUTOEDGEINI, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_LayersDrawSizer->Add(SplitterAutoEdgeIni, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_IniSizer;
	HB_IniSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_IniTitle = new wxStaticText(VSB_LayersDrawSizer->GetStaticBox(), wxID_TXTINITITLE, _("Znak v INI:"), wxDefaultPosition, wxDefaultSize, 0);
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

	Txt_OnTopLayerTitle = new wxStaticText(VSB_LayersDrawSizer->GetStaticBox(), wxID_TXTONTOPLAYERTITLE, _("Zobrazit objekty:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_OnTopLayerTitle->Wrap(-1);
	HB_MainOnTopLayerSizer->Add(Txt_OnTopLayerTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	ChB_OnTopLayer = new wxCheckBox(VSB_LayersDrawSizer->GetStaticBox(), wxID_CHBONTOPLAYER, wxEmptyString, wxDefaultPosition, wxDefaultSize, 0);
	HB_MainOnTopLayerSizer->Add(ChB_OnTopLayer, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);


	HB_MainOnTopLayerSizer->Add(0, 0, 1, wxEXPAND, 5);


	VB_LayerControlsSizer->Add(HB_MainOnTopLayerSizer, 0, wxEXPAND, 5);

	Splitter_MainLogic = new wxStaticLine(VSB_LayersDrawSizer->GetStaticBox(), wxID_SPLITTERMAINLOGIC, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_LayerControlsSizer->Add(Splitter_MainLogic, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_LogicPathLayerSizer;
	HB_LogicPathLayerSizer = new wxBoxSizer(wxHORIZONTAL);


	HB_LogicPathLayerSizer->Add(0, 0, 1, wxEXPAND, 5);

	Txt_ShowLogic = new wxStaticText(VSB_LayersDrawSizer->GetStaticBox(), wxID_TXTSHOWLOGIC, _("Zobrazit logiku:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ShowLogic->Wrap(-1);
	HB_LogicPathLayerSizer->Add(Txt_ShowLogic, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	ChcB_ShowLogic = new wxCheckBox(VSB_LayersDrawSizer->GetStaticBox(), wxID_CHCBSHOWLOGIC, wxEmptyString, wxDefaultPosition, wxDefaultSize, 0);
	HB_LogicPathLayerSizer->Add(ChcB_ShowLogic, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	Splitter_LogicLinks = new wxStaticLine(VSB_LayersDrawSizer->GetStaticBox(), wxID_SPLITTERLOGICLINKS, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_LogicPathLayerSizer->Add(Splitter_LogicLinks, 0, wxEXPAND | wxALL, 5);

	Txt_ShowLinks = new wxStaticText(VSB_LayersDrawSizer->GetStaticBox(), wxID_TXTSHOWLINKS, _("Zobrazit vazby/cesty:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ShowLinks->Wrap(-1);
	HB_LogicPathLayerSizer->Add(Txt_ShowLinks, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	ChcB_ShowLinks = new wxCheckBox(VSB_LayersDrawSizer->GetStaticBox(), wxID_CHCBSHOWLINKS, wxEmptyString, wxDefaultPosition, wxDefaultSize, 0);
	HB_LogicPathLayerSizer->Add(ChcB_ShowLinks, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);


	HB_LogicPathLayerSizer->Add(0, 0, 1, wxEXPAND, 5);


	VB_LayerControlsSizer->Add(HB_LogicPathLayerSizer, 1, wxEXPAND, 5);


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

	SplitterPainTitleCellType = new wxStaticLine(VSB_CellPropertiesSizer->GetStaticBox(), wxID_SPLITTERPAINTITLECELLTYPE, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_CellPropertiesSizer->Add(SplitterPainTitleCellType, 0, wxEXPAND | wxALL, 5);

	Txt_OnTopTitle = new wxStaticText(VSB_CellPropertiesSizer->GetStaticBox(), wxID_TXTONTOPTITLE, _("Informace o ONTOPFX"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_OnTopTitle->Wrap(-1);
	VSB_CellPropertiesSizer->Add(Txt_OnTopTitle, 0, wxALL, 5);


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

	wxString ChC_EntitTypeChoices[] = { _("Hráč (plr_pos)"), _("Klíče a Zámky (keyXX)") };
	int ChC_EntitTypeNChoices = sizeof(ChC_EntitTypeChoices) / sizeof(wxString);
	ChC_EntitType = new wxChoice(VSB_EntitiesSizer->GetStaticBox(), wxID_CHCENTITTYPE, wxDefaultPosition, wxDefaultSize, ChC_EntitTypeNChoices, ChC_EntitTypeChoices, 0);
	ChC_EntitType->SetSelection(0);
	HB_EntitTypeSizer->Add(ChC_EntitType, 1, wxALL, 5);

	SplitterTypePlayerOrient = new wxStaticLine(VSB_EntitiesSizer->GetStaticBox(), wxID_SPLITTERTYPEPLAYERORIENT, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_EntitTypeSizer->Add(SplitterTypePlayerOrient, 0, wxEXPAND | wxALL, 5);

	Txt_PlayerOrientTitle = new wxStaticText(VSB_EntitiesSizer->GetStaticBox(), wxID_TXTPLAYERORIENTTITLE, _("Směr hráče:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_PlayerOrientTitle->Wrap(-1);
	HB_EntitTypeSizer->Add(Txt_PlayerOrientTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxString ChC_PlayerOrientChoices[] = { _("0 - Doprava"), _("1 - Dolů"), _("2 - Doleva"), _("3 - Nahoru") };
	int ChC_PlayerOrientNChoices = sizeof(ChC_PlayerOrientChoices) / sizeof(wxString);
	ChC_PlayerOrient = new wxChoice(VSB_EntitiesSizer->GetStaticBox(), wxID_CHCPLAYERORIENT, wxDefaultPosition, wxDefaultSize, ChC_PlayerOrientNChoices, ChC_PlayerOrientChoices, 0);
	ChC_PlayerOrient->SetSelection(1);
	HB_EntitTypeSizer->Add(ChC_PlayerOrient, 0, wxALL, 5);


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

	SplitterYPosPlayerOrient = new wxStaticLine(VSB_PositionSizer->GetStaticBox(), wxID_SPLITTERYPOSPLAYERORIENT, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_PositionSizer->Add(SplitterYPosPlayerOrient, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_EntitSpeedSizer;
	HB_EntitSpeedSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_EntitSpeed = new wxStaticText(VSB_PositionSizer->GetStaticBox(), wxID_TXTENTITSPEED, _("Rychlost:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_EntitSpeed->Wrap(-1);
	HB_EntitSpeedSizer->Add(Txt_EntitSpeed, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_EntitSpeed = new wxSpinCtrl(VSB_PositionSizer->GetStaticBox(), wxID_SPNCTRLENTITSPEED, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_EntitSpeedSizer->Add(SpnCtrl_EntitSpeed, 1, wxALL, 5);


	VSB_PositionSizer->Add(HB_EntitSpeedSizer, 1, wxEXPAND, 5);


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
	WP_Page3Panel = new wxPanel(SB_ToolsNotebook, wxID_WPPAGE3PANEL, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxStaticBoxSizer* VSB_PathsSizer;
	VSB_PathsSizer = new wxStaticBoxSizer(new wxStaticBox(WP_Page3Panel, wxID_VSBPATHSSIZER, _("Navigace a Logické vazby")), wxVERTICAL);

	wxBoxSizer* VB_LinksSizer;
	VB_LinksSizer = new wxBoxSizer(wxVERTICAL);

	wxBoxSizer* HB_LinkModeSizer;
	HB_LinkModeSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_LinkModeTitle = new wxStaticText(VSB_PathsSizer->GetStaticBox(), wxID_TXTLINKMODETITLE, _("Logické vazby:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_LinkModeTitle->Wrap(-1);
	HB_LinkModeSizer->Add(Txt_LinkModeTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxString ChC_LinkModeChoices[] = { _("Vazba (ontop_data2-X)") };
	int ChC_LinkModeNChoices = sizeof(ChC_LinkModeChoices) / sizeof(wxString);
	ChC_LinkMode = new wxChoice(VSB_PathsSizer->GetStaticBox(), wxID_CHCLINKMODE, wxDefaultPosition, wxDefaultSize, ChC_LinkModeNChoices, ChC_LinkModeChoices, 0);
	ChC_LinkMode->SetSelection(0);
	HB_LinkModeSizer->Add(ChC_LinkMode, 1, wxALL, 5);


	VB_LinksSizer->Add(HB_LinkModeSizer, 0, wxEXPAND, 5);

	Splitter_LinkModeLinks = new wxStaticLine(VSB_PathsSizer->GetStaticBox(), wxID_SPLITTERLINKMODELINKS, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_LinksSizer->Add(Splitter_LinkModeLinks, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_ActiveLinksSizer;
	HB_ActiveLinksSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_ActiveEntiteTitle = new wxStaticText(VSB_PathsSizer->GetStaticBox(), wxID_TXTACTIVELINKSTITLE, _("Aktivní entita:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ActiveEntiteTitle->Wrap(-1);
	HB_ActiveLinksSizer->Add(Txt_ActiveEntiteTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxArrayString ChC_ActiveEntiteChoices;
	ChC_ActiveEntite = new wxChoice(VSB_PathsSizer->GetStaticBox(), wxID_CHCACTIVEENTITE, wxDefaultPosition, wxDefaultSize, ChC_ActiveEntiteChoices, 0);
	ChC_ActiveEntite->SetSelection(0);
	HB_ActiveLinksSizer->Add(ChC_ActiveEntite, 1, wxALL, 5);


	VB_LinksSizer->Add(HB_ActiveLinksSizer, 0, wxEXPAND, 5);

	Splitter_ActiveLinksList = new wxStaticLine(VSB_PathsSizer->GetStaticBox(), wxID_SPLITTERACTIVELINKSLIST, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_LinksSizer->Add(Splitter_ActiveLinksList, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_LinkModesSizer;
	HB_LinkModesSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_LinkModesTitle = new wxStaticText(VSB_PathsSizer->GetStaticBox(), wxID_TXTLINKMODESTITLE, _("Režim vazeb:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_LinkModesTitle->Wrap(-1);
	HB_LinkModesSizer->Add(Txt_LinkModesTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxString ChC_LinkModesChoices[] = { _("Vazba Entita > Entita (Cíl > Dveře/Laser)"), _("Vazba Entit > AND (Cíl > AND)"), _("Vazba AND > Entitě (AND > Dveře/Laser)") };
	int ChC_LinkModesNChoices = sizeof(ChC_LinkModesChoices) / sizeof(wxString);
	ChC_LinkModes = new wxChoice(VSB_PathsSizer->GetStaticBox(), wxID_CHCLINKMODES, wxDefaultPosition, wxDefaultSize, ChC_LinkModesNChoices, ChC_LinkModesChoices, 0);
	ChC_LinkModes->SetSelection(0);
	HB_LinkModesSizer->Add(ChC_LinkModes, 1, wxALL, 5);


	VB_LinksSizer->Add(HB_LinkModesSizer, 0, wxEXPAND, 5);

	SplitterLinkModeLinkList = new wxStaticLine(VSB_PathsSizer->GetStaticBox(), wxID_SPLITTERLINKMODELINKLIST, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_LinksSizer->Add(SplitterLinkModeLinkList, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* VB_LinkListSizer;
	VB_LinkListSizer = new wxBoxSizer(wxVERTICAL);

	VB_LinkListSizer->SetMinSize(wxSize(-1, 175));
	Txt_LinkPointList = new wxStaticText(VSB_PathsSizer->GetStaticBox(), wxID_TXTLINKPOINTLIST, _("Seznam bodů vazeb"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_LinkPointList->Wrap(-1);
	VB_LinkListSizer->Add(Txt_LinkPointList, 0, wxALL | wxALIGN_CENTER_HORIZONTAL, 5);

	LstB_LinksPointsList = new wxListBox(VSB_PathsSizer->GetStaticBox(), wxID_LSTBLINKSPOINTSLIST, wxDefaultPosition, wxDefaultSize, 0, NULL, wxLB_ALWAYS_SB | wxLB_HSCROLL | wxLB_SINGLE);
	VB_LinkListSizer->Add(LstB_LinksPointsList, 1, wxALL | wxEXPAND, 5);


	VB_LinksSizer->Add(VB_LinkListSizer, 1, wxEXPAND, 5);

	Splitter_LinkListLocation = new wxStaticLine(VSB_PathsSizer->GetStaticBox(), wxID_SPLITTERLINKLISTLOCATION, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_LinksSizer->Add(Splitter_LinkListLocation, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_TargetLinkSizer;
	HB_TargetLinkSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_TargetXTitle = new wxStaticText(VSB_PathsSizer->GetStaticBox(), wxID_TXTTARGETXTITLE, _("pozice X:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_TargetXTitle->Wrap(-1);
	HB_TargetLinkSizer->Add(Txt_TargetXTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_TargetX = new wxSpinCtrl(VSB_PathsSizer->GetStaticBox(), wxID_SPNCTRLTARGETX, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 9999, 0);
	HB_TargetLinkSizer->Add(SpnCtrl_TargetX, 1, wxALL, 5);

	Splitter_XYPoint = new wxStaticLine(VSB_PathsSizer->GetStaticBox(), wxID_SPLITTERXYPOINT, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_TargetLinkSizer->Add(Splitter_XYPoint, 0, wxEXPAND | wxALL, 5);

	Txt_TargetYTitle = new wxStaticText(VSB_PathsSizer->GetStaticBox(), wxID_TXTTARGETYTITLE, _("Pozice Y:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_TargetYTitle->Wrap(-1);
	HB_TargetLinkSizer->Add(Txt_TargetYTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_TargetY = new wxSpinCtrl(VSB_PathsSizer->GetStaticBox(), wxID_SPNCTRLTARGETY, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 9999, 0);
	HB_TargetLinkSizer->Add(SpnCtrl_TargetY, 1, wxALL, 5);


	VB_LinksSizer->Add(HB_TargetLinkSizer, 0, wxEXPAND, 5);


	VSB_PathsSizer->Add(VB_LinksSizer, 1, wxEXPAND, 5);

	SplitterPointsListControls = new wxStaticLine(VSB_PathsSizer->GetStaticBox(), wxID_SPLITTERPOINTSLISTCONTROLS, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_PathsSizer->Add(SplitterPointsListControls, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_PathControlsSizer;
	HB_PathControlsSizer = new wxBoxSizer(wxHORIZONTAL);


	HB_PathControlsSizer->Add(0, 0, 1, wxEXPAND, 5);

	Btn_AddLinkOrWay = new wxButton(VSB_PathsSizer->GetStaticBox(), wxID_BTNADDLINKORWAY, _("Přidat vazbu"), wxDefaultPosition, wxDefaultSize, 0);
	HB_PathControlsSizer->Add(Btn_AddLinkOrWay, 0, wxALL, 5);

	SplitterAddRemovePoint = new wxStaticLine(VSB_PathsSizer->GetStaticBox(), wxID_SPLITTERADDREMOVEPOINT, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_PathControlsSizer->Add(SplitterAddRemovePoint, 0, wxEXPAND | wxALL, 5);

	Btn_DeleteLinkOrWay = new wxButton(VSB_PathsSizer->GetStaticBox(), wxID_BTNDELETELINKORWAY, _("Smazat vazbu / bod"), wxDefaultPosition, wxDefaultSize, 0);
	HB_PathControlsSizer->Add(Btn_DeleteLinkOrWay, 0, wxALL, 5);

	SplitterRemovePointPath = new wxStaticLine(VSB_PathsSizer->GetStaticBox(), wxID_SPPLITTERREMOVEPOINTPATH, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_PathControlsSizer->Add(SplitterRemovePointPath, 0, wxEXPAND | wxALL, 5);

	Btn_RemovePath = new wxButton(VSB_PathsSizer->GetStaticBox(), wxID_BTNREMOVEPATH, _("Smazat vazbu"), wxDefaultPosition, wxDefaultSize, 0);
	HB_PathControlsSizer->Add(Btn_RemovePath, 0, wxALL, 5);


	HB_PathControlsSizer->Add(0, 0, 1, wxEXPAND, 5);


	VSB_PathsSizer->Add(HB_PathControlsSizer, 0, wxEXPAND, 5);


	WP_Page3Panel->SetSizer(VSB_PathsSizer);
	WP_Page3Panel->Layout();
	VSB_PathsSizer->Fit(WP_Page3Panel);
	SB_ToolsNotebook->AddPage(WP_Page3Panel, _("a page"), false);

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

P_MiniGameAssembly3Panel::~P_MiniGameAssembly3Panel()
{}

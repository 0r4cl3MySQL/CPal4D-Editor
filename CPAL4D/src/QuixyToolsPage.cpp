#include "QuixyToolsPage.h"

///////////////////////////////////////////////////////////////////////////

P_MiniGameQuixyPanel::P_MiniGameQuixyPanel(wxWindow* parent, wxWindowID id, const wxPoint& pos, const wxSize& size, long style, const wxString& name) : wxPanel(parent, id, pos, size, style, name)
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

	wxBoxSizer* HB_TargetMolecule;
	HB_TargetMolecule = new wxBoxSizer(wxHORIZONTAL);

	Txt_HighScore = new wxStaticText(VSB_LevelManagementSizer->GetStaticBox(), wxID_TXTHIGHSCORE, _("Počáteční nejvyšší score:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_HighScore->Wrap(-1);
	HB_TargetMolecule->Add(Txt_HighScore, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_HighScore = new wxSpinCtrl(VSB_LevelManagementSizer->GetStaticBox(), wxID_SPNCTRLHIGHSCORE, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 9999999, 0);
	HB_TargetMolecule->Add(SpnCtrl_HighScore, 1, wxALL, 5);


	VB_LevelToolsSizer->Add(HB_TargetMolecule, 1, wxEXPAND, 5);

	SplitteHiScoreTxf = new wxStaticLine(VSB_LevelManagementSizer->GetStaticBox(), wxID_SPLITTERHISCORETXF, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_LevelToolsSizer->Add(SplitteHiScoreTxf, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_TectSizer;
	HB_TectSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_TextTXF = new wxStaticText(VSB_LevelManagementSizer->GetStaticBox(), wxID_TXTTEXTTXF, _("Text v .txf:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_TextTXF->Wrap(-1);
	HB_TectSizer->Add(Txt_TextTXF, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	TxtCtrl_LevelText = new wxTextCtrl(VSB_LevelManagementSizer->GetStaticBox(), wxID_TXTCTRLLEVELTEXT, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_READONLY | wxTE_RICH | wxTE_RICH2);
	HB_TectSizer->Add(TxtCtrl_LevelText, 1, wxALL, 5);

	SplitterTextChange = new wxStaticLine(VSB_LevelManagementSizer->GetStaticBox(), wxID_SPLITTERTEXTCHANGE, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_TectSizer->Add(SplitterTextChange, 0, wxEXPAND | wxALL, 5);

	wxArrayString ChC_ChangeTextChoices;
	ChC_ChangeText = new wxChoice(VSB_LevelManagementSizer->GetStaticBox(), wxID_CHCCHANGETEXT, wxDefaultPosition, wxDefaultSize, ChC_ChangeTextChoices, 0);
	ChC_ChangeText->SetSelection(0);
	ChC_ChangeText->SetMaxSize(wxSize(200, -1));

	HB_TectSizer->Add(ChC_ChangeText, 0, wxALL, 5);

	Btn_ChangeText = new wxButton(VSB_LevelManagementSizer->GetStaticBox(), wxID_BTNCHANGETEXT, _("Změnit"), wxDefaultPosition, wxDefaultSize, 0);
	HB_TectSizer->Add(Btn_ChangeText, 0, wxALL, 5);


	VB_LevelToolsSizer->Add(HB_TectSizer, 1, wxEXPAND, 5);

	SplitterTxfMedals = new wxStaticLine(VSB_LevelManagementSizer->GetStaticBox(), wxID_SPLITTERTXFMEDALS, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_LevelToolsSizer->Add(SplitterTxfMedals, 0, wxEXPAND | wxALL, 5);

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

	Txt_LayerTypeTitle = new wxStaticText(VSB_LayersDrawSizer->GetStaticBox(), wxID_TXTLAYERTYPETITLE, _("Typ vrstvy:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_LayerTypeTitle->Wrap(-1);
	HB_LayerTypeSizer->Add(Txt_LayerTypeTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxString ChC_LayerTypeChoices[] = { _("Vrstva 1: Bloky (blockXbox)"), _("Vrstva 2: Cíl a pozadí (tofill, back)"), _("Vrstva 3: Nepřátelé (creatX)"), _("Vrstva 4: Bonusy (bonus)") };
	int ChC_LayerTypeNChoices = sizeof(ChC_LayerTypeChoices) / sizeof(wxString);
	ChC_LayerType = new wxChoice(VSB_LayersDrawSizer->GetStaticBox(), wxID_CHCLAYERTYPE, wxDefaultPosition, wxDefaultSize, ChC_LayerTypeNChoices, ChC_LayerTypeChoices, 0);
	ChC_LayerType->SetSelection(0);
	HB_LayerTypeSizer->Add(ChC_LayerType, 1, wxALL, 5);


	VSB_LayersDrawSizer->Add(HB_LayerTypeSizer, 1, wxEXPAND, 5);

	SplitterLayerTypeAutoEdge = new wxStaticLine(VSB_LayersDrawSizer->GetStaticBox(), wxID_SPLITTERLAYERTYPEAUTOEDGE, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_LayersDrawSizer->Add(SplitterLayerTypeAutoEdge, 0, wxEXPAND | wxALL, 5);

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

	Txt_ShowBlocks = new wxStaticText(VSB_LayersDrawSizer->GetStaticBox(), wxID_TXTONTSHOWBLOCKS, _("Zobrazit bloky:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ShowBlocks->Wrap(-1);
	HB_MainOnTopLayerSizer->Add(Txt_ShowBlocks, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	ChB_ShowBlocks = new wxCheckBox(VSB_LayersDrawSizer->GetStaticBox(), wxID_CHBSHOWBLOCKS, wxEmptyString, wxDefaultPosition, wxDefaultSize, 0);
	HB_MainOnTopLayerSizer->Add(ChB_ShowBlocks, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);


	HB_MainOnTopLayerSizer->Add(0, 0, 1, wxEXPAND, 5);


	VB_LayerControlsSizer->Add(HB_MainOnTopLayerSizer, 0, wxEXPAND, 5);


	VSB_LayersDrawSizer->Add(VB_LayerControlsSizer, 0, wxEXPAND, 5);


	VB_MainPanelSizer->Add(VSB_LayersDrawSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_ToolsPanelSizer;
	VSB_ToolsPanelSizer = new wxStaticBoxSizer(new wxStaticBox(this, wxID_VSBTOOLSPANELSIZER, _("Panel nástrojů")), wxVERTICAL);

	SB_ToolsNotebook = new wxSimplebook(VSB_ToolsPanelSizer->GetStaticBox(), wxID_SBTOOLSNOTEBOOK, wxDefaultPosition, wxDefaultSize, 0);
	WP_Page1Panel = new wxPanel(SB_ToolsNotebook, wxID_WPPAGE1PANEL, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxStaticBoxSizer* VSB_BlocksSizer;
	VSB_BlocksSizer = new wxStaticBoxSizer(new wxStaticBox(WP_Page1Panel, wxID_VSBBLOCKSSIZER, _("Vlastnosti bloků")), wxVERTICAL);

	wxBoxSizer* HB_BlockSelect;
	HB_BlockSelect = new wxBoxSizer(wxHORIZONTAL);

	Txt_BlockSelect = new wxStaticText(VSB_BlocksSizer->GetStaticBox(), wxID_TXTBLOCKSELECT, _("Výběr bloků:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_BlockSelect->Wrap(-1);
	HB_BlockSelect->Add(Txt_BlockSelect, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxArrayString ChC_BlockSelectChoices;
	ChC_BlockSelect = new wxChoice(VSB_BlocksSizer->GetStaticBox(), wxID_CHCBLOCKSELECT, wxDefaultPosition, wxDefaultSize, ChC_BlockSelectChoices, 0);
	ChC_BlockSelect->SetSelection(0);
	HB_BlockSelect->Add(ChC_BlockSelect, 1, wxALL, 5);


	VSB_BlocksSizer->Add(HB_BlockSelect, 0, wxEXPAND, 5);

	SplitterBlockSelectPos = new wxStaticLine(VSB_BlocksSizer->GetStaticBox(), wxID_SPLITTERBLOCKSELECTPOS, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_BlocksSizer->Add(SplitterBlockSelectPos, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* VB_BlockSize;
	VB_BlockSize = new wxBoxSizer(wxVERTICAL);

	wxBoxSizer* HB_BlockXY;
	HB_BlockXY = new wxBoxSizer(wxHORIZONTAL);

	Txt_BlockXPos = new wxStaticText(VSB_BlocksSizer->GetStaticBox(), wxID_TXTBLOCKXPOS, _("Pozice X:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_BlockXPos->Wrap(-1);
	HB_BlockXY->Add(Txt_BlockXPos, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_BlockXPos = new wxSpinCtrl(VSB_BlocksSizer->GetStaticBox(), wxID_SPNCTRLBLOCKXPOS, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 9999, 0);
	HB_BlockXY->Add(SpnCtrl_BlockXPos, 1, wxALL, 5);

	SplitterXYPos = new wxStaticLine(VSB_BlocksSizer->GetStaticBox(), wxID_SPLITTERXYPOS, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_BlockXY->Add(SplitterXYPos, 0, wxEXPAND | wxALL, 5);

	Txt_BlockYPos = new wxStaticText(VSB_BlocksSizer->GetStaticBox(), wxID_TXTBLOCKYPOS, _("Pozice Y:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_BlockYPos->Wrap(-1);
	HB_BlockXY->Add(Txt_BlockYPos, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_BlockYPos = new wxSpinCtrl(VSB_BlocksSizer->GetStaticBox(), wxID_SPNCTRLBLOCKYPOS, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 9999, 0);
	HB_BlockXY->Add(SpnCtrl_BlockYPos, 1, wxALL, 5);


	VB_BlockSize->Add(HB_BlockXY, 0, wxEXPAND, 5);

	SplitterBlocksPosSize = new wxStaticLine(VSB_BlocksSizer->GetStaticBox(), wxID_SPNCTRLBLOCKSPOSSIZE, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_BlockSize->Add(SplitterBlocksPosSize, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_BlockWH;
	HB_BlockWH = new wxBoxSizer(wxHORIZONTAL);

	Txt_BlockWidth = new wxStaticText(VSB_BlocksSizer->GetStaticBox(), wxID_TXTBLOCKWIDTH, _("Šířka:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_BlockWidth->Wrap(-1);
	HB_BlockWH->Add(Txt_BlockWidth, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_BlockWidth = new wxSpinCtrl(VSB_BlocksSizer->GetStaticBox(), wxID_SPNCTRLBLOCKWIDTH, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 9999, 0);
	HB_BlockWH->Add(SpnCtrl_BlockWidth, 1, wxALL, 5);

	SplitterXYSize = new wxStaticLine(VSB_BlocksSizer->GetStaticBox(), wxID_SPLITTERXYSIZE, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_BlockWH->Add(SplitterXYSize, 0, wxEXPAND | wxALL, 5);

	Txt_BlockHeight = new wxStaticText(VSB_BlocksSizer->GetStaticBox(), wxID_TXTBLOCKHEIGHT, _("Výška:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_BlockHeight->Wrap(-1);
	HB_BlockWH->Add(Txt_BlockHeight, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_BlockHeight = new wxSpinCtrl(VSB_BlocksSizer->GetStaticBox(), wxID_SPNCTRLBLOCKHEIGHT, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 9999, 0);
	HB_BlockWH->Add(SpnCtrl_BlockHeight, 1, wxALL, 5);


	VB_BlockSize->Add(HB_BlockWH, 0, wxEXPAND, 5);


	VSB_BlocksSizer->Add(VB_BlockSize, 0, wxEXPAND, 5);

	SplitterSizeBound = new wxStaticLine(VSB_BlocksSizer->GetStaticBox(), wxID_SPLITTERSIZEBOUND, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_BlocksSizer->Add(SplitterSizeBound, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_BlockBound;
	HB_BlockBound = new wxBoxSizer(wxHORIZONTAL);

	Txt_BlockBound = new wxStaticText(VSB_BlocksSizer->GetStaticBox(), wxID_TXTBLOCKBOUND, _("Napojení bloku:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_BlockBound->Wrap(-1);
	HB_BlockBound->Add(Txt_BlockBound, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_BlockBound = new wxSpinCtrl(VSB_BlocksSizer->GetStaticBox(), wxID_SPNCTRLBLOCKBOUND, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 99, 0);
	HB_BlockBound->Add(SpnCtrl_BlockBound, 1, wxALL, 5);


	VSB_BlocksSizer->Add(HB_BlockBound, 0, wxEXPAND, 5);

	SplitterBoundControls = new wxStaticLine(VSB_BlocksSizer->GetStaticBox(), wxID_SPLITTERBOUNDCONTROLS, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_BlocksSizer->Add(SplitterBoundControls, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_AddRemoveBlock;
	HB_AddRemoveBlock = new wxBoxSizer(wxHORIZONTAL);


	HB_AddRemoveBlock->Add(0, 0, 1, wxEXPAND, 5);

	Btn_AddBlock = new wxButton(VSB_BlocksSizer->GetStaticBox(), wxID_BTNADDBLOCK, _("Přidat blok"), wxDefaultPosition, wxDefaultSize, 0);
	HB_AddRemoveBlock->Add(Btn_AddBlock, 0, wxALL, 5);

	SplitterAddRemoveBlock = new wxStaticLine(VSB_BlocksSizer->GetStaticBox(), wxID_SPLITTERADDREMOVEBLOCK, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_AddRemoveBlock->Add(SplitterAddRemoveBlock, 0, wxEXPAND | wxALL, 5);

	Btn_RemoveBlock = new wxButton(VSB_BlocksSizer->GetStaticBox(), wxID_BTNREMOVEBLOCK, _("Smazat blok"), wxDefaultPosition, wxDefaultSize, 0);
	HB_AddRemoveBlock->Add(Btn_RemoveBlock, 0, wxALL, 5);


	HB_AddRemoveBlock->Add(0, 0, 1, wxEXPAND, 5);


	VSB_BlocksSizer->Add(HB_AddRemoveBlock, 0, wxEXPAND, 5);


	WP_Page1Panel->SetSizer(VSB_BlocksSizer);
	WP_Page1Panel->Layout();
	VSB_BlocksSizer->Fit(WP_Page1Panel);
	SB_ToolsNotebook->AddPage(WP_Page1Panel, _("a page"), false);
	WP_Page2Panel = new wxPanel(SB_ToolsNotebook, wxID_WPPAGE2PANEL, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxStaticBoxSizer* VSB_Target;
	VSB_Target = new wxStaticBoxSizer(new wxStaticBox(WP_Page2Panel, wxID_VSBTARGET, _("Cíl a Pozadí")), wxVERTICAL);

	wxBoxSizer* HB_ToFill;
	HB_ToFill = new wxBoxSizer(wxHORIZONTAL);

	Txt_ToFill = new wxStaticText(VSB_Target->GetStaticBox(), wxID_TXTTOFILL, _("Vyplnit:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ToFill->Wrap(-1);
	HB_ToFill->Add(Txt_ToFill, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_ToFill = new wxSpinCtrl(VSB_Target->GetStaticBox(), wxID_SPNCTRLTOFILL, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 99999, 0);
	HB_ToFill->Add(SpnCtrl_ToFill, 1, wxALL, 5);


	VSB_Target->Add(HB_ToFill, 0, wxEXPAND, 5);

	SplitterToFillBack = new wxStaticLine(VSB_Target->GetStaticBox(), wxID_SPLITTERETOFILLBACK, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Target->Add(SplitterToFillBack, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_BackFrame;
	HB_BackFrame = new wxBoxSizer(wxHORIZONTAL);

	Txt_BackFrame = new wxStaticText(VSB_Target->GetStaticBox(), wxID_TXTBACKFRAME, _("Pozadí:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_BackFrame->Wrap(-1);
	HB_BackFrame->Add(Txt_BackFrame, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_BackFrame = new wxSpinCtrl(VSB_Target->GetStaticBox(), wxID_SPNCTRLBACKFRAME, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 99, 0);
	HB_BackFrame->Add(SpnCtrl_BackFrame, 1, wxALL, 5);


	VSB_Target->Add(HB_BackFrame, 0, wxEXPAND, 5);


	WP_Page2Panel->SetSizer(VSB_Target);
	WP_Page2Panel->Layout();
	VSB_Target->Fit(WP_Page2Panel);
	SB_ToolsNotebook->AddPage(WP_Page2Panel, _("a page"), false);
	WP_Page3Panel = new wxPanel(SB_ToolsNotebook, wxID_WPPAGE3PANEL, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxStaticBoxSizer* VSB_PathsSizer;
	VSB_PathsSizer = new wxStaticBoxSizer(new wxStaticBox(WP_Page3Panel, wxID_VSBPATHSSIZER, _("Nepřátelé")), wxVERTICAL);

	wxStaticBoxSizer* VSB_Creat1;
	VSB_Creat1 = new wxStaticBoxSizer(new wxStaticBox(VSB_PathsSizer->GetStaticBox(), wxID_VSBCREAT1, _("Nepřítel 1")), wxVERTICAL);

	wxBoxSizer* HB_Creat1Start;
	HB_Creat1Start = new wxBoxSizer(wxHORIZONTAL);

	Txt_Creat1Start = new wxStaticText(VSB_Creat1->GetStaticBox(), wxID_TXTCRREAT1START, _("Počáteční stav:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_Creat1Start->Wrap(-1);
	HB_Creat1Start->Add(Txt_Creat1Start, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_Creat1Start = new wxSpinCtrl(VSB_Creat1->GetStaticBox(), wxID_SPNCTRLCREAT1START, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 99, 0);
	HB_Creat1Start->Add(SpnCtrl_Creat1Start, 1, wxALL, 5);


	VSB_Creat1->Add(HB_Creat1Start, 0, wxEXPAND, 5);

	SplitterCreat1StartMax = new wxStaticLine(VSB_Creat1->GetStaticBox(), wxID_SPLITTERCREAT1STARTMAX, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Creat1->Add(SplitterCreat1StartMax, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_Creat1Max;
	HB_Creat1Max = new wxBoxSizer(wxHORIZONTAL);

	Txt_Creat1Max = new wxStaticText(VSB_Creat1->GetStaticBox(), wxID_TXTCREAT1MAX, _("Maximální počet:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_Creat1Max->Wrap(-1);
	HB_Creat1Max->Add(Txt_Creat1Max, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_Creat1Max = new wxSpinCtrl(VSB_Creat1->GetStaticBox(), wxID_SPNCTRLCREAT1MAX, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 99, 0);
	HB_Creat1Max->Add(SpnCtrl_Creat1Max, 1, wxALL, 5);


	VSB_Creat1->Add(HB_Creat1Max, 0, wxEXPAND, 5);

	SplitterCreat1MaxDelay = new wxStaticLine(VSB_Creat1->GetStaticBox(), wxID_SPLITTERCREAT1MAXDELAY, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Creat1->Add(SplitterCreat1MaxDelay, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_Creat1Delay;
	HB_Creat1Delay = new wxBoxSizer(wxHORIZONTAL);

	Txt_Creat1Delay = new wxStaticText(VSB_Creat1->GetStaticBox(), wxID_TXTCREAT1DELAY, _("Zpoždění:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_Creat1Delay->Wrap(-1);
	HB_Creat1Delay->Add(Txt_Creat1Delay, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_Creat1Delay = new wxSpinCtrl(VSB_Creat1->GetStaticBox(), wxID_SPNCTRLCREAT1DELAY, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 99999, 0);
	HB_Creat1Delay->Add(SpnCtrl_Creat1Delay, 1, wxALL, 5);


	VSB_Creat1->Add(HB_Creat1Delay, 0, wxEXPAND, 5);

	SplitterCreat1DelaySpeed = new wxStaticLine(VSB_Creat1->GetStaticBox(), wxID_SPLITTERCREAT1DELAYSPEED, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Creat1->Add(SplitterCreat1DelaySpeed, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_Creat1Speed;
	HB_Creat1Speed = new wxBoxSizer(wxHORIZONTAL);

	Txt_Creat1Speed = new wxStaticText(VSB_Creat1->GetStaticBox(), wxID_TXTCREAT1SPEED, _("Rychlost:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_Creat1Speed->Wrap(-1);
	HB_Creat1Speed->Add(Txt_Creat1Speed, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_Creat1Speed = new wxSpinCtrl(VSB_Creat1->GetStaticBox(), wxID_SPNCTRLCREAT1SPEED, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_Creat1Speed->Add(SpnCtrl_Creat1Speed, 1, wxALL, 5);


	VSB_Creat1->Add(HB_Creat1Speed, 0, wxEXPAND, 5);

	SplitterCreat1SpeedAdd = new wxStaticLine(VSB_Creat1->GetStaticBox(), wxID_SPLITTERCREAT1SPEEDADD, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Creat1->Add(SplitterCreat1SpeedAdd, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_Creat1SpeedAdd;
	HB_Creat1SpeedAdd = new wxBoxSizer(wxHORIZONTAL);

	Txt_Creat1SpeedAdd = new wxStaticText(VSB_Creat1->GetStaticBox(), wxID_SPNCTRLCREAT1SPEEDADD, _("Přidání rychlosti (zrychlení):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_Creat1SpeedAdd->Wrap(-1);
	HB_Creat1SpeedAdd->Add(Txt_Creat1SpeedAdd, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_Creat1SpeedAdd = new wxSpinCtrl(VSB_Creat1->GetStaticBox(), wxID_SPNCTRLCREAT1SPEEDADD, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 99, 0);
	HB_Creat1SpeedAdd->Add(SpnCtrl_Creat1SpeedAdd, 1, wxALL, 5);


	VSB_Creat1->Add(HB_Creat1SpeedAdd, 0, wxEXPAND, 5);

	SplitterCreat1SpeedAddMax = new wxStaticLine(VSB_Creat1->GetStaticBox(), wxID_SPLITTERCREAT1SPEEDADDMAX, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Creat1->Add(SplitterCreat1SpeedAddMax, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_Creat1MaxSpeed;
	HB_Creat1MaxSpeed = new wxBoxSizer(wxHORIZONTAL);

	Txt_Creat1MaxSPeed = new wxStaticText(VSB_Creat1->GetStaticBox(), wxID_TXTCREAT1MAXSPEED, _("Maximální rychlost:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_Creat1MaxSPeed->Wrap(-1);
	HB_Creat1MaxSpeed->Add(Txt_Creat1MaxSPeed, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_Creat1MaxSpeed = new wxSpinCtrl(VSB_Creat1->GetStaticBox(), wxID_SPNCTRLCREAT1MAXSPEED, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_Creat1MaxSpeed->Add(SpnCtrl_Creat1MaxSpeed, 1, wxALL, 5);


	VSB_Creat1->Add(HB_Creat1MaxSpeed, 0, wxEXPAND, 5);

	SplitterCreat1MaxFreq = new wxStaticLine(VSB_Creat1->GetStaticBox(), wxID_SPLITTERCREAT1MAXFREQ, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Creat1->Add(SplitterCreat1MaxFreq, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_Creat1SpeedFreq;
	HB_Creat1SpeedFreq = new wxBoxSizer(wxHORIZONTAL);

	Txt_Creat1SpeedFreq = new wxStaticText(VSB_Creat1->GetStaticBox(), wxID_TXTCREAT1SPEEDFREQ, _("Frekvence rychlosti:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_Creat1SpeedFreq->Wrap(-1);
	HB_Creat1SpeedFreq->Add(Txt_Creat1SpeedFreq, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_Creat1SpeedFreq = new wxSpinCtrl(VSB_Creat1->GetStaticBox(), wxID_SPNCTRLCREAT1SPEEDFREQ, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 99, 0);
	HB_Creat1SpeedFreq->Add(SpnCtrl_Creat1SpeedFreq, 1, wxALL, 5);


	VSB_Creat1->Add(HB_Creat1SpeedFreq, 0, wxEXPAND, 5);

	SplitterCreat1FreqSize = new wxStaticLine(VSB_Creat1->GetStaticBox(), wxID_SPLITTERCREAT1FREQSIZE, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Creat1->Add(SplitterCreat1FreqSize, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_Creat1SizeDelay;
	HB_Creat1SizeDelay = new wxBoxSizer(wxHORIZONTAL);

	Txt_Creat1SizeDelay = new wxStaticText(VSB_Creat1->GetStaticBox(), wxID_TXTCREAT1SIZEDELAY, _("Zpoždění zvětšení:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_Creat1SizeDelay->Wrap(-1);
	HB_Creat1SizeDelay->Add(Txt_Creat1SizeDelay, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_Creat1SizeDelay = new wxSpinCtrl(VSB_Creat1->GetStaticBox(), wxID_SPNCTRLCREAT1SIZEDELAY, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 99999, 0);
	HB_Creat1SizeDelay->Add(SpnCtrl_Creat1SizeDelay, 1, wxALL, 5);


	VSB_Creat1->Add(HB_Creat1SizeDelay, 0, wxEXPAND, 5);


	VSB_PathsSizer->Add(VSB_Creat1, 0, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_Creat2;
	VSB_Creat2 = new wxStaticBoxSizer(new wxStaticBox(VSB_PathsSizer->GetStaticBox(), wxID_VSBCREAT2, _("Nepřítel 2")), wxVERTICAL);

	wxBoxSizer* HB_Creat2Start;
	HB_Creat2Start = new wxBoxSizer(wxHORIZONTAL);

	Txt_Creat2Start = new wxStaticText(VSB_Creat2->GetStaticBox(), wxID_TXTCREAT2START, _("Počáteční stav:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_Creat2Start->Wrap(-1);
	HB_Creat2Start->Add(Txt_Creat2Start, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_Creat2Start = new wxSpinCtrl(VSB_Creat2->GetStaticBox(), wxID_SPNCTRLCREAT2START, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 99, 0);
	HB_Creat2Start->Add(SpnCtrl_Creat2Start, 1, wxALL, 5);


	VSB_Creat2->Add(HB_Creat2Start, 0, wxEXPAND, 5);

	SplitterC2StartMax = new wxStaticLine(VSB_Creat2->GetStaticBox(), wxID_SPLITTERC2MAXSTART, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Creat2->Add(SplitterC2StartMax, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_Creat2Max;
	HB_Creat2Max = new wxBoxSizer(wxHORIZONTAL);

	Txt_Creat2Max = new wxStaticText(VSB_Creat2->GetStaticBox(), wxID_TXTCREAT2MAX, _("Maximální počet:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_Creat2Max->Wrap(-1);
	HB_Creat2Max->Add(Txt_Creat2Max, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_Creat2Max = new wxSpinCtrl(VSB_Creat2->GetStaticBox(), wxID_SPNCTRLCREAT2MAX, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 99, 0);
	HB_Creat2Max->Add(SpnCtrl_Creat2Max, 1, wxALL, 5);


	VSB_Creat2->Add(HB_Creat2Max, 0, wxEXPAND, 5);

	SplitterC2MaxDelay = new wxStaticLine(VSB_Creat2->GetStaticBox(), wxID_SPLITTERC2MAXDELAY, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Creat2->Add(SplitterC2MaxDelay, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_Creat2Delay;
	HB_Creat2Delay = new wxBoxSizer(wxHORIZONTAL);

	Txt_Creat2Delay = new wxStaticText(VSB_Creat2->GetStaticBox(), wxID_TXTCREAT2DELAY, _("Zpoždění:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_Creat2Delay->Wrap(-1);
	HB_Creat2Delay->Add(Txt_Creat2Delay, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_Creat2Delay = new wxSpinCtrl(VSB_Creat2->GetStaticBox(), wxID_SPNCTRLCREAT2DELAY, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 99999, 0);
	HB_Creat2Delay->Add(SpnCtrl_Creat2Delay, 1, wxALL, 5);


	VSB_Creat2->Add(HB_Creat2Delay, 0, wxEXPAND, 5);

	SplitterC2DelaySpeed = new wxStaticLine(VSB_Creat2->GetStaticBox(), wxID_SPLITTER2DELAYSPEED, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Creat2->Add(SplitterC2DelaySpeed, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_Creat2Speed;
	HB_Creat2Speed = new wxBoxSizer(wxHORIZONTAL);

	Txt_Creat2Speed = new wxStaticText(VSB_Creat2->GetStaticBox(), wxID_TXTCREAT2SPEED, _("Rychlost:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_Creat2Speed->Wrap(-1);
	HB_Creat2Speed->Add(Txt_Creat2Speed, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_Creat2Speed = new wxSpinCtrl(VSB_Creat2->GetStaticBox(), wxID_SPNCTRLCREAT2SPEED, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_Creat2Speed->Add(SpnCtrl_Creat2Speed, 1, wxALL, 5);


	VSB_Creat2->Add(HB_Creat2Speed, 0, wxEXPAND, 5);


	VSB_PathsSizer->Add(VSB_Creat2, 0, wxEXPAND, 5);


	WP_Page3Panel->SetSizer(VSB_PathsSizer);
	WP_Page3Panel->Layout();
	VSB_PathsSizer->Fit(WP_Page3Panel);
	SB_ToolsNotebook->AddPage(WP_Page3Panel, _("a page"), false);
	WP_Page4Panel = new wxPanel(SB_ToolsNotebook, wxID_WPPAGE4PANEL, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_BonusSizer;
	VB_BonusSizer = new wxBoxSizer(wxVERTICAL);

	wxBoxSizer* HB_BonusStart;
	HB_BonusStart = new wxBoxSizer(wxHORIZONTAL);

	Txt_BonusStart = new wxStaticText(WP_Page4Panel, wxID_TXTBONUSSTART, _("Počáteční stav bonusových kamenů:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_BonusStart->Wrap(-1);
	HB_BonusStart->Add(Txt_BonusStart, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_BonusStart = new wxSpinCtrl(WP_Page4Panel, wxID_SPNCTRLBONUSSTART, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 10, 0);
	HB_BonusStart->Add(SpnCtrl_BonusStart, 1, wxALL, 5);


	VB_BonusSizer->Add(HB_BonusStart, 0, wxEXPAND, 5);

	SplitterBonusStartMax = new wxStaticLine(WP_Page4Panel, wxID_SPLITTERBONUSSTARTMAX, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_BonusSizer->Add(SplitterBonusStartMax, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_BonusMax;
	HB_BonusMax = new wxBoxSizer(wxHORIZONTAL);

	Txt_BonusMax = new wxStaticText(WP_Page4Panel, wxID_TXTBONUSMAX, _("Maximální stav bonusových kamenů:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_BonusMax->Wrap(-1);
	HB_BonusMax->Add(Txt_BonusMax, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_BonusMax = new wxSpinCtrl(WP_Page4Panel, wxID_SPNCTRLBONUSMAX, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 10, 0);
	HB_BonusMax->Add(SpnCtrl_BonusMax, 1, wxALL, 5);


	VB_BonusSizer->Add(HB_BonusMax, 0, wxEXPAND, 5);

	SplitterBonusMaxDelay = new wxStaticLine(WP_Page4Panel, wxID_SPLITTERBONUSMAXDELAY, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_BonusSizer->Add(SplitterBonusMaxDelay, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_BonusDelay;
	HB_BonusDelay = new wxBoxSizer(wxHORIZONTAL);

	Txt_BonusDelay = new wxStaticText(WP_Page4Panel, wxID_TXTBONUSDELAY, _("Zpoždění nového bonusu:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_BonusDelay->Wrap(-1);
	HB_BonusDelay->Add(Txt_BonusDelay, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_BonusDelay = new wxSpinCtrl(WP_Page4Panel, wxID_SPNCTRLBONUSDELAY, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 9999, 0);
	HB_BonusDelay->Add(SpnCtrl_BonusDelay, 1, wxALL, 5);


	VB_BonusSizer->Add(HB_BonusDelay, 0, wxEXPAND, 5);


	WP_Page4Panel->SetSizer(VB_BonusSizer);
	WP_Page4Panel->Layout();
	VB_BonusSizer->Fit(WP_Page4Panel);
	SB_ToolsNotebook->AddPage(WP_Page4Panel, _("a page"), false);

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

P_MiniGameQuixyPanel::~P_MiniGameQuixyPanel()
{}
#include "SprToolsPage.h"

///////////////////////////////////////////////////////////////////////////

P_SprToolsPanel::P_SprToolsPanel(wxWindow* parent, wxWindowID id, const wxPoint& pos, const wxSize& size, long style, const wxString& name) : wxPanel(parent, id, pos, size, style, name)
{
	wxBoxSizer* VB_MainPanelSizer;
	VB_MainPanelSizer = new wxBoxSizer(wxVERTICAL);

	wxStaticBoxSizer* VB_ControlsSizer;
	VB_ControlsSizer = new wxStaticBoxSizer(new wxStaticBox(this, wxID_VBCONTROLSSIZER, _("Aktivní nástroj")), wxVERTICAL);

	RdBtn_SelectSprite = new wxRadioButton(VB_ControlsSizer->GetStaticBox(), wxID_RDBTNSELECTSPRITE, _("Výběr a posun spritu"), wxDefaultPosition, wxDefaultSize, 0);
	VB_ControlsSizer->Add(RdBtn_SelectSprite, 0, wxALL, 5);

	wxStaticBoxSizer* VSB_CreateSpriteSizer;
	VSB_CreateSpriteSizer = new wxStaticBoxSizer(new wxStaticBox(VB_ControlsSizer->GetStaticBox(), wxID_VSBCREATESPRITESIZER, _("Tvorba spritu")), wxVERTICAL);

	RdBtn_CreateSprite = new wxRadioButton(VSB_CreateSpriteSizer->GetStaticBox(), wxID_RDBTNCREATESPRITE, _("Vytvořit nový sprite"), wxDefaultPosition, wxDefaultSize, 0);
	VSB_CreateSpriteSizer->Add(RdBtn_CreateSprite, 0, wxALL, 5);


	VB_ControlsSizer->Add(VSB_CreateSpriteSizer, 1, wxEXPAND, 5);


	VB_MainPanelSizer->Add(VB_ControlsSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_LayersSizer;
	VSB_LayersSizer = new wxStaticBoxSizer(new wxStaticBox(this, wxID_VSBLAYERSSIZER, _("Sprity")), wxVERTICAL);

	LsB_Layers = new wxListBox(VSB_LayersSizer->GetStaticBox(), wxID_LSBLAYERS, wxDefaultPosition, wxDefaultSize, 0, NULL, wxLB_ALWAYS_SB);
	VSB_LayersSizer->Add(LsB_Layers, 1, wxALL | wxEXPAND, 5);

	wxBoxSizer* VB_DeleteSpriteSizer;
	VB_DeleteSpriteSizer = new wxBoxSizer(wxVERTICAL);

	wxBoxSizer* HB_MoveUpDownSizer;
	HB_MoveUpDownSizer = new wxBoxSizer(wxHORIZONTAL);


	HB_MoveUpDownSizer->Add(0, 0, 1, wxEXPAND, 5);

	Btn_MoveUp = new wxButton(VSB_LayersSizer->GetStaticBox(), wxID_BTNMOVEUP, _("Posunout výš"), wxDefaultPosition, wxDefaultSize, 0);
	HB_MoveUpDownSizer->Add(Btn_MoveUp, 0, wxALL, 5);

	SplitterMoveUpDown = new wxStaticLine(VSB_LayersSizer->GetStaticBox(), wxID_ANY, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_MoveUpDownSizer->Add(SplitterMoveUpDown, 0, wxEXPAND | wxALL, 5);

	Btn_MoveDown = new wxButton(VSB_LayersSizer->GetStaticBox(), wxID_BTNMOVEDOWN, _("Posunout níž"), wxDefaultPosition, wxDefaultSize, 0);
	HB_MoveUpDownSizer->Add(Btn_MoveDown, 0, wxALL, 5);


	HB_MoveUpDownSizer->Add(0, 0, 1, wxEXPAND, 5);


	VB_DeleteSpriteSizer->Add(HB_MoveUpDownSizer, 1, wxEXPAND, 5);

	SplitterMoveUpDownRemove = new wxStaticLine(VSB_LayersSizer->GetStaticBox(), wxID_SPLITTERMOVEUPDOWNDELETE, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_DeleteSpriteSizer->Add(SplitterMoveUpDownRemove, 0, wxEXPAND | wxALL, 5);

	Btn_DeleteSprite = new wxButton(VSB_LayersSizer->GetStaticBox(), wxID_BTNDELETESPRITE, _("Smazat sprite"), wxDefaultPosition, wxDefaultSize, 0);
	VB_DeleteSpriteSizer->Add(Btn_DeleteSprite, 0, wxALL | wxALIGN_CENTER_HORIZONTAL, 5);


	VSB_LayersSizer->Add(VB_DeleteSpriteSizer, 0, wxEXPAND, 5);


	VB_MainPanelSizer->Add(VSB_LayersSizer, 1, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_SpriteOptionsSizer;
	VSB_SpriteOptionsSizer = new wxStaticBoxSizer(new wxStaticBox(this, wxID_VSBSPRITEOPTIONSSIZER, _("Vlastnosti spritu")), wxVERTICAL);

	wxBoxSizer* HB_SpriteIdSizer;
	HB_SpriteIdSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_SpriteIdTitle = new wxStaticText(VSB_SpriteOptionsSizer->GetStaticBox(), wxID_TXTCOLLISIONIDTITLE, _("ID spritu:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_SpriteIdTitle->Wrap(-1);
	HB_SpriteIdSizer->Add(Txt_SpriteIdTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_SpriteId = new wxSpinCtrl(VSB_SpriteOptionsSizer->GetStaticBox(), wxID_SPNCTRLSPRITEID, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 9999, 2);
	HB_SpriteIdSizer->Add(SpnCtrl_SpriteId, 1, wxALL, 5);


	VSB_SpriteOptionsSizer->Add(HB_SpriteIdSizer, 1, wxEXPAND, 5);

	SplitterIDFlagColl = new wxStaticLine(VSB_SpriteOptionsSizer->GetStaticBox(), wxID_SPLITTERIDFLAGCOLL, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_SpriteOptionsSizer->Add(SplitterIDFlagColl, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_ZOrderSizer;
	HB_ZOrderSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_ZOrderTitle = new wxStaticText(VSB_SpriteOptionsSizer->GetStaticBox(), wxID_TXTZORDERTITLE, _("Z-Order:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ZOrderTitle->Wrap(-1);
	HB_ZOrderSizer->Add(Txt_ZOrderTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_ZOrder = new wxSpinCtrl(VSB_SpriteOptionsSizer->GetStaticBox(), wxID_SPNCTRLZORDER, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, -9999, 9999, 1);
	HB_ZOrderSizer->Add(SpnCtrl_ZOrder, 1, wxALL | wxALIGN_CENTER_VERTICAL, 5);


	VSB_SpriteOptionsSizer->Add(HB_ZOrderSizer, 1, wxEXPAND, 5);

	SplitterZOrderVisibility = new wxStaticLine(VSB_SpriteOptionsSizer->GetStaticBox(), wxID_SPLITTERTORDERVISIBILITY, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_SpriteOptionsSizer->Add(SplitterZOrderVisibility, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_VisiblityIndex;
	HB_VisiblityIndex = new wxBoxSizer(wxHORIZONTAL);

	Txt_VisibilityTitle = new wxStaticText(VSB_SpriteOptionsSizer->GetStaticBox(), wxID_TXTVISIBILITYTITLE, _("Viditelnost:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_VisibilityTitle->Wrap(-1);
	HB_VisiblityIndex->Add(Txt_VisibilityTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_Visibility = new wxSpinCtrl(VSB_SpriteOptionsSizer->GetStaticBox(), wxID_SPNTCTRLVISIBILITY, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 1, 1);
	HB_VisiblityIndex->Add(SpnCtrl_Visibility, 1, wxALL, 5);


	VSB_SpriteOptionsSizer->Add(HB_VisiblityIndex, 1, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_GFXSizer;
	VSB_GFXSizer = new wxStaticBoxSizer(new wxStaticBox(VSB_SpriteOptionsSizer->GetStaticBox(), wxID_VSBGFXSIZER, _("GFX")), wxVERTICAL);

	wxBoxSizer* HB_GFXIndex;
	HB_GFXIndex = new wxBoxSizer(wxHORIZONTAL);

	Txt_GFXIDTitle = new wxStaticText(VSB_GFXSizer->GetStaticBox(), wxID_TXTGFXIDTITLE, _("ID snímku v GFX:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_GFXIDTitle->Wrap(-1);
	HB_GFXIndex->Add(Txt_GFXIDTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_GFXID = new wxSpinCtrl(VSB_GFXSizer->GetStaticBox(), wxID_SPNCTRLGFXID, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 9999, 0);
	HB_GFXIndex->Add(SpnCtrl_GFXID, 1, wxALL, 5);


	VSB_GFXSizer->Add(HB_GFXIndex, 1, wxEXPAND, 5);

	SplitterGFX = new wxStaticLine(VSB_GFXSizer->GetStaticBox(), wxID_SPLITTERGFX, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_GFXSizer->Add(SplitterGFX, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_GFXFile;
	HB_GFXFile = new wxBoxSizer(wxHORIZONTAL);

	Txt_GFXFileTitle = new wxStaticText(VSB_GFXSizer->GetStaticBox(), wxID_TXTGFXFILETITLE, _("GFX soubor:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_GFXFileTitle->Wrap(-1);
	HB_GFXFile->Add(Txt_GFXFileTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxArrayString ChC_GFXFileChoices;
	ChC_GFXFile = new wxChoice(VSB_GFXSizer->GetStaticBox(), wxID_CHCGFXFILE, wxDefaultPosition, wxDefaultSize, ChC_GFXFileChoices, 0);
	ChC_GFXFile->SetSelection(0);
	HB_GFXFile->Add(ChC_GFXFile, 1, wxALL, 5);


	VSB_GFXSizer->Add(HB_GFXFile, 1, wxEXPAND, 5);


	VSB_SpriteOptionsSizer->Add(VSB_GFXSizer, 0, wxEXPAND, 5);

	wxBoxSizer* HB_XPivot;
	HB_XPivot = new wxBoxSizer(wxHORIZONTAL);

	Txt_XLocationTitle = new wxStaticText(VSB_SpriteOptionsSizer->GetStaticBox(), wxID_TXTXLOCATIONTITLE, _("Lokace X na plátně:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_XLocationTitle->Wrap(-1);
	HB_XPivot->Add(Txt_XLocationTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_XLocation = new wxSpinCtrl(VSB_SpriteOptionsSizer->GetStaticBox(), wxID_SPNCTRLXLOCATION, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, -9999, 9999, 4);
	HB_XPivot->Add(SpnCtrl_XLocation, 1, wxALL, 5);


	VSB_SpriteOptionsSizer->Add(HB_XPivot, 1, wxEXPAND, 5);

	SplitterXYPivot = new wxStaticLine(VSB_SpriteOptionsSizer->GetStaticBox(), wxID_SPLITTERXYPIVOT, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_SpriteOptionsSizer->Add(SplitterXYPivot, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_YPivot;
	HB_YPivot = new wxBoxSizer(wxHORIZONTAL);

	Txt_YLocationTitle = new wxStaticText(VSB_SpriteOptionsSizer->GetStaticBox(), wxID_TXTYLOCATIONTITLE, _("Lokace Y na plátně:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_YLocationTitle->Wrap(-1);
	HB_YPivot->Add(Txt_YLocationTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_YLocation = new wxSpinCtrl(VSB_SpriteOptionsSizer->GetStaticBox(), wxID_SPNCTRLYLOCATION, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, -9999, 9999, 0);
	HB_YPivot->Add(SpnCtrl_YLocation, 1, wxALL, 5);


	VSB_SpriteOptionsSizer->Add(HB_YPivot, 1, wxEXPAND, 5);


	VB_MainPanelSizer->Add(VSB_SpriteOptionsSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_SourceFile;
	VSB_SourceFile = new wxStaticBoxSizer(new wxStaticBox(this, wxID_VSBSOURCEGFX, _("Zdrojový GFX soubor")), wxVERTICAL);

	TxtCtrl_GFXFilePath = new wxTextCtrl(VSB_SourceFile->GetStaticBox(), wxID_TXTCTRLGFXFILEPATH, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_DONTWRAP | wxTE_READONLY | wxTE_RICH | wxTE_RICH2);
	VSB_SourceFile->Add(TxtCtrl_GFXFilePath, 0, wxALL | wxEXPAND, 5);

	SplitterFilePathGFXFile = new wxStaticLine(VSB_SourceFile->GetStaticBox(), wxID_SPLITTERFILEPATHGFXFILE, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_SourceFile->Add(SplitterFilePathGFXFile, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_GFXSelect;
	HB_GFXSelect = new wxBoxSizer(wxHORIZONTAL);

	Txt_GFXSelect = new wxStaticText(VSB_SourceFile->GetStaticBox(), wxID_TXTGFXSELECT, _("GFX soubor:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_GFXSelect->Wrap(-1);
	HB_GFXSelect->Add(Txt_GFXSelect, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxArrayString ChC_GFXSelectChoices;
	ChC_GFXSelect = new wxChoice(VSB_SourceFile->GetStaticBox(), wxID_CHCGFXSELECT, wxDefaultPosition, wxDefaultSize, ChC_GFXSelectChoices, 0);
	ChC_GFXSelect->SetSelection(0);
	HB_GFXSelect->Add(ChC_GFXSelect, 1, wxALL, 5);


	VSB_SourceFile->Add(HB_GFXSelect, 1, wxEXPAND, 5);

	SplitterGFXAdd = new wxStaticLine(VSB_SourceFile->GetStaticBox(), wxID_SPLITTERGFXADD, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_SourceFile->Add(SplitterGFXAdd, 0, wxEXPAND | wxALL, 5);

	Btn_AddGFX = new wxButton(VSB_SourceFile->GetStaticBox(), wxID_BTNADDGFX, _("Přidat GFX soubor"), wxDefaultPosition, wxDefaultSize, 0);
	VSB_SourceFile->Add(Btn_AddGFX, 0, wxALL | wxALIGN_CENTER_HORIZONTAL, 5);


	VB_MainPanelSizer->Add(VSB_SourceFile, 0, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_GridSizer;
	VSB_GridSizer = new wxStaticBoxSizer(new wxStaticBox(this, wxID_VSBGRIDSIZER, _("Mřížka")), wxVERTICAL);

	wxBoxSizer* HB_ShowGridSizer;
	HB_ShowGridSizer = new wxBoxSizer(wxHORIZONTAL);

	ChcB_ShowGridSpr = new wxCheckBox(VSB_GridSizer->GetStaticBox(), wxID_CHCBSHOWGRIDSPR, _("Zobrazit mřížku:"), wxDefaultPosition, wxDefaultSize, wxALIGN_RIGHT);
	HB_ShowGridSizer->Add(ChcB_ShowGridSpr, 0, wxALL, 5);


	VSB_GridSizer->Add(HB_ShowGridSizer, 0, wxEXPAND, 5);

	wxBoxSizer* HB_SnapGridSizer;
	HB_SnapGridSizer = new wxBoxSizer(wxHORIZONTAL);

	ChcB_SnapGridSpr = new wxCheckBox(VSB_GridSizer->GetStaticBox(), wxID_CHCBSNAPGRIDSPR, _("Přichytávat k mřížce:"), wxDefaultPosition, wxDefaultSize, wxALIGN_RIGHT);
	HB_SnapGridSizer->Add(ChcB_SnapGridSpr, 0, wxALL, 5);


	VSB_GridSizer->Add(HB_SnapGridSizer, 0, wxEXPAND, 5);

	SplitterSnapGridSize = new wxStaticLine(VSB_GridSizer->GetStaticBox(), wxID_SPLITTERSNAPGRIDSIZE, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_GridSizer->Add(SplitterSnapGridSize, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_GridSizeSizer;
	HB_GridSizeSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_GridSizeTitle = new wxStaticText(VSB_GridSizer->GetStaticBox(), wxID_TXTGRIDSIZETITLE, _("Velikost mřížky (px):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_GridSizeTitle->Wrap(-1);
	HB_GridSizeSizer->Add(Txt_GridSizeTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	Sld_GridSizeSpr = new wxSlider(VSB_GridSizer->GetStaticBox(), wxID_SLDGRIDSIZESPR, 10, 4, 50, wxDefaultPosition, wxDefaultSize, wxSL_HORIZONTAL | wxSL_LABELS);
	HB_GridSizeSizer->Add(Sld_GridSizeSpr, 1, wxALL, 5);


	VSB_GridSizer->Add(HB_GridSizeSizer, 0, wxEXPAND, 5);


	VB_MainPanelSizer->Add(VSB_GridSizer, 0, wxEXPAND, 5);


	this->SetSizer(VB_MainPanelSizer);
	this->Layout();
	VB_MainPanelSizer->Fit(this);
}

P_SprToolsPanel::~P_SprToolsPanel()
{}

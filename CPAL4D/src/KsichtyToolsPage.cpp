#include "KsichtyToolsPage.h"

///////////////////////////////////////////////////////////////////////////

P_MiniGameKsichtyPanel::P_MiniGameKsichtyPanel(wxWindow* parent, wxWindowID id, const wxPoint& pos, const wxSize& size, long style, const wxString& name) : wxPanel(parent, id, pos, size, style, name)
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


	VB_LevelToolsSizer->Add(VB_TimeGridSizer, 0, wxEXPAND, 5);


	VSB_LevelManagementSizer->Add(VB_LevelToolsSizer, 1, wxEXPAND, 5);


	VB_MainPanelSizer->Add(VSB_LevelManagementSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_FacePartsSizer;
	VSB_FacePartsSizer = new wxStaticBoxSizer(new wxStaticBox(this, wxID_VSBFACEPARTSSIZER, _("Části obličeje")), wxVERTICAL);

	wxBoxSizer* HB_LayerTypeSizer;
	HB_LayerTypeSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_FaceTypeTitle = new wxStaticText(VSB_FacePartsSizer->GetStaticBox(), wxID_TXTFACETYPETITLE, _("Obličej:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_FaceTypeTitle->Wrap(-1);
	HB_LayerTypeSizer->Add(Txt_FaceTypeTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxString ChC_FaceTypeChoices[] = { _("Hlava"), _("Nos"), _("Oči"), _("Ústa"), _("Uši"), _("Vlasy"), _("Vousy"), _("Brýle") };
	int ChC_FaceTypeNChoices = sizeof(ChC_FaceTypeChoices) / sizeof(wxString);
	ChC_FaceType = new wxChoice(VSB_FacePartsSizer->GetStaticBox(), wxID_CHCFACETYPE, wxDefaultPosition, wxDefaultSize, ChC_FaceTypeNChoices, ChC_FaceTypeChoices, 0);
	ChC_FaceType->SetSelection(0);
	HB_LayerTypeSizer->Add(ChC_FaceType, 1, wxALL, 5);


	VSB_FacePartsSizer->Add(HB_LayerTypeSizer, 1, wxEXPAND, 5);


	VB_MainPanelSizer->Add(VSB_FacePartsSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_ToolsPanelSizer;
	VSB_ToolsPanelSizer = new wxStaticBoxSizer(new wxStaticBox(this, wxID_VSBTOOLSPANELSIZER, _("Nastavení části obličeje")), wxVERTICAL);

	WP_FaceSets = new wxPanel(VSB_ToolsPanelSizer->GetStaticBox(), wxID_WPFACESETS, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_FaceSets;
	VB_FaceSets = new wxBoxSizer(wxVERTICAL);

	wxBoxSizer* HB_StartGFX;
	HB_StartGFX = new wxBoxSizer(wxHORIZONTAL);

	Txt_StartGfx = new wxStaticText(WP_FaceSets, wxID_TXTSTARTGFX, _("Počáteční GFX:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_StartGfx->Wrap(-1);
	HB_StartGFX->Add(Txt_StartGfx, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_StartGfx = new wxSpinCtrl(WP_FaceSets, wxID_SPNCTRLSTARTGFX, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_StartGFX->Add(SpnCtrl_StartGfx, 1, wxALL, 5);


	VB_FaceSets->Add(HB_StartGFX, 0, wxEXPAND, 5);

	SplitterStartNumGfx = new wxStaticLine(WP_FaceSets, wxID_SPLITTERSTARTNUMGFX, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_FaceSets->Add(SplitterStartNumGfx, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_NumGFX;
	HB_NumGFX = new wxBoxSizer(wxHORIZONTAL);

	Txt_NumSprites = new wxStaticText(WP_FaceSets, wxID_TXTNUMSPRITES, _("Počet snímků GFX:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_NumSprites->Wrap(-1);
	HB_NumGFX->Add(Txt_NumSprites, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_NumSprites = new wxSpinCtrl(WP_FaceSets, wxID_SPNCTRLNUMSPRITES, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 99, 0);
	HB_NumGFX->Add(SpnCtrl_NumSprites, 1, wxALL, 5);


	VB_FaceSets->Add(HB_NumGFX, 0, wxEXPAND, 5);

	SplitterNumDef = new wxStaticLine(WP_FaceSets, wxID_SPLITTERNUMDEF, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_FaceSets->Add(SplitterNumDef, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_DefSprites;
	HB_DefSprites = new wxBoxSizer(wxHORIZONTAL);

	Txt_DefSprites = new wxStaticText(WP_FaceSets, wxID_TXTDEFSPRITES, _("Definice spritů:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_DefSprites->Wrap(-1);
	HB_DefSprites->Add(Txt_DefSprites, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_DefSprites = new wxSpinCtrl(WP_FaceSets, wxID_SPNCTRLDEFSPRITES, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, -1, 99, 0);
	HB_DefSprites->Add(SpnCtrl_DefSprites, 1, wxALL, 5);


	VB_FaceSets->Add(HB_DefSprites, 0, wxEXPAND, 5);

	SplitterDefPreview = new wxStaticLine(WP_FaceSets, wxID_SPLITTERDEFPREVIEW, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_FaceSets->Add(SplitterDefPreview, 0, wxEXPAND | wxALL, 5);

	wxStaticBoxSizer* VSB_Preview;
	VSB_Preview = new wxStaticBoxSizer(new wxStaticBox(WP_FaceSets, wxID_VSBPREVIEW, _("Náhled")), wxVERTICAL);

	wxBoxSizer* HB_VariantChoice;
	HB_VariantChoice = new wxBoxSizer(wxHORIZONTAL);

	Txt_Variant = new wxStaticText(VSB_Preview->GetStaticBox(), wxID_TXTVARIANT, _("Náhled varianty:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_Variant->Wrap(-1);
	HB_VariantChoice->Add(Txt_Variant, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxArrayString ChC_VariantChoices;
	ChC_Variant = new wxChoice(VSB_Preview->GetStaticBox(), wxID_CHCVARIANT, wxDefaultPosition, wxDefaultSize, ChC_VariantChoices, 0);
	ChC_Variant->SetSelection(0);
	HB_VariantChoice->Add(ChC_Variant, 1, wxALL, 5);


	VSB_Preview->Add(HB_VariantChoice, 0, wxEXPAND, 5);

	SplitterVariantPreview = new wxStaticLine(VSB_Preview->GetStaticBox(), wxID_SPLITTERVARIANTPREVIEW, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Preview->Add(SplitterVariantPreview, 0, wxEXPAND | wxALL, 5);

	WP_PreviewPanel = new wxPanel(VSB_Preview->GetStaticBox(), wxID_WPPREVIEWPANEL, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_Preview;
	VB_Preview = new wxBoxSizer(wxVERTICAL);


	WP_PreviewPanel->SetSizer(VB_Preview);
	WP_PreviewPanel->Layout();
	VB_Preview->Fit(WP_PreviewPanel);
	VSB_Preview->Add(WP_PreviewPanel, 0, wxEXPAND | wxALL, 5);


	VB_FaceSets->Add(VSB_Preview, 0, wxEXPAND, 5);


	WP_FaceSets->SetSizer(VB_FaceSets);
	WP_FaceSets->Layout();
	VB_FaceSets->Fit(WP_FaceSets);
	VSB_ToolsPanelSizer->Add(WP_FaceSets, 1, wxEXPAND | wxALL, 5);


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

P_MiniGameKsichtyPanel::~P_MiniGameKsichtyPanel()
{}
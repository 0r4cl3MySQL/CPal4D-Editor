#include "DG_AddEditDef.h"

///////////////////////////////////////////////////////////////////////////

DG_AddEditDef::DG_AddEditDef(wxWindow* parent, wxWindowID id, const wxString& title, const wxPoint& pos, const wxSize& size, long style) : wxDialog(parent, id, title, pos, size, style)
{
	this->SetSizeHints(wxSize(390, 785), wxDefaultSize);

	wxBoxSizer* VB_MainSizerasd;
	VB_MainSizerasd = new wxBoxSizer(wxVERTICAL);

	WP_MainPanel = new wxPanel(this, wxID_WPMAINPANEL, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_MainPanelSizer;
	VB_MainPanelSizer = new wxBoxSizer(wxVERTICAL);

	wxStaticBoxSizer* VSB_FileSizer;
	VSB_FileSizer = new wxStaticBoxSizer(new wxStaticBox(WP_MainPanel, wxID_VSBFILESIZER, _("Soubor")), wxVERTICAL);

	wxBoxSizer* HB_FilePathSizer;
	HB_FilePathSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_FilePath = new wxStaticText(VSB_FileSizer->GetStaticBox(), wxID_TXTFILEPATH, _("Cesta k souboru:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_FilePath->Wrap(-1);
	HB_FilePathSizer->Add(Txt_FilePath, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	TxtCtrl_FilePath = new wxTextCtrl(VSB_FileSizer->GetStaticBox(), wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER | wxTE_RICH | wxTE_RICH2);
	HB_FilePathSizer->Add(TxtCtrl_FilePath, 1, wxALL, 5);


	VSB_FileSizer->Add(HB_FilePathSizer, 1, wxEXPAND, 5);

	SplitterFilePathExisting = new wxStaticLine(VSB_FileSizer->GetStaticBox(), wxID_SPLITTERFILEPATHEXISTING, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_FileSizer->Add(SplitterFilePathExisting, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_ExistingFileSizer;
	HB_ExistingFileSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_UseExisting = new wxStaticText(VSB_FileSizer->GetStaticBox(), wxID_TXTUSEEXISTING, _("Použít existující:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_UseExisting->Wrap(-1);
	HB_ExistingFileSizer->Add(Txt_UseExisting, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	ChcB_UseExisting = new wxCheckBox(VSB_FileSizer->GetStaticBox(), wxID_CHCBUSEEXISTING, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxALIGN_RIGHT);
	HB_ExistingFileSizer->Add(ChcB_UseExisting, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SplitterUseExistingFile = new wxStaticLine(VSB_FileSizer->GetStaticBox(), wxID_SPLITTERUSEEXISTINGFILE, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL | wxLI_VERTICAL);
	HB_ExistingFileSizer->Add(SplitterUseExistingFile, 0, wxEXPAND | wxALL, 5);

	wxArrayString ChC_UseExistingFileChoices;
	ChC_UseExistingFile = new wxChoice(VSB_FileSizer->GetStaticBox(), wxID_CHCUSEEXISTING, wxDefaultPosition, wxDefaultSize, ChC_UseExistingFileChoices, 0);
	ChC_UseExistingFile->SetSelection(0);
	HB_ExistingFileSizer->Add(ChC_UseExistingFile, 1, wxALL, 5);


	VSB_FileSizer->Add(HB_ExistingFileSizer, 1, wxEXPAND, 5);

	SplitterUseExistingFileType = new wxStaticLine(VSB_FileSizer->GetStaticBox(), wxID_SPLITTERUSEEXISTINGFILE, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_FileSizer->Add(SplitterUseExistingFileType, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_FileTypeSizer;
	HB_FileTypeSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_FileType = new wxStaticText(VSB_FileSizer->GetStaticBox(), wxID_TXTFILETYPE, _("Typ souboru:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_FileType->Wrap(-1);
	HB_FileTypeSizer->Add(Txt_FileType, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxArrayString ChC_FileTypeChoices;
	ChC_FileType = new wxChoice(VSB_FileSizer->GetStaticBox(), wxID_CHCFILETYPE, wxDefaultPosition, wxDefaultSize, ChC_FileTypeChoices, 0);
	ChC_FileType->SetSelection(0);
	HB_FileTypeSizer->Add(ChC_FileType, 1, wxALL, 5);


	VSB_FileSizer->Add(HB_FileTypeSizer, 1, wxEXPAND, 5);

	SplitterFileTypeLoad = new wxStaticLine(VSB_FileSizer->GetStaticBox(), wxID_SPLITTERFILETYPELOAD, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_FileSizer->Add(SplitterFileTypeLoad, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_LoadSizer;
	HB_LoadSizer = new wxBoxSizer(wxHORIZONTAL);


	HB_LoadSizer->Add(0, 0, 1, wxEXPAND, 5);

	Btn_LoadVerify = new wxButton(VSB_FileSizer->GetStaticBox(), wxID_ANY, _("Načíst/Ověřit"), wxDefaultPosition, wxDefaultSize, 0);
	HB_LoadSizer->Add(Btn_LoadVerify, 0, wxALL, 5);


	HB_LoadSizer->Add(0, 0, 1, wxEXPAND, 5);


	VSB_FileSizer->Add(HB_LoadSizer, 1, wxEXPAND, 5);


	VB_MainPanelSizer->Add(VSB_FileSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_EmotionSizer;
	VSB_EmotionSizer = new wxStaticBoxSizer(new wxStaticBox(WP_MainPanel, wxID_EMOTIONSIZER, _("Emoce")), wxVERTICAL);

	NB_Emotions = new wxNotebook(VSB_EmotionSizer->GetStaticBox(), wxID_ANY, wxDefaultPosition, wxDefaultSize, 0);
	WP_Emotion1Panel = new wxPanel(NB_Emotions, wxID_WPEMOTION1PANEL, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_PanelSizerE1;
	VB_PanelSizerE1 = new wxBoxSizer(wxVERTICAL);

	wxBoxSizer* VB_SelectionSizerE1;
	VB_SelectionSizerE1 = new wxBoxSizer(wxVERTICAL);

	wxBoxSizer* HB_TitleSizerE1;
	HB_TitleSizerE1 = new wxBoxSizer(wxHORIZONTAL);

	Txt_GFXSelectionE1 = new wxStaticText(WP_Emotion1Panel, wxID_TXTGFXSELECTIONE1, _("Výběr ID emoce v GFX"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_GFXSelectionE1->Wrap(-1);
	HB_TitleSizerE1->Add(Txt_GFXSelectionE1, 1, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SplitterTitleNoEmotionE1 = new wxStaticLine(WP_Emotion1Panel, wxID_SPLITTERTITLENOEMOTIONE1, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_TitleSizerE1->Add(SplitterTitleNoEmotionE1, 0, wxEXPAND | wxALL, 5);

	ChcB_NoEmotionE1 = new wxCheckBox(WP_Emotion1Panel, wxID_CHCBNOEMOUTIONE1, _("Žádná emoce:"), wxDefaultPosition, wxDefaultSize, wxALIGN_RIGHT);
	HB_TitleSizerE1->Add(ChcB_NoEmotionE1, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);


	VB_SelectionSizerE1->Add(HB_TitleSizerE1, 1, wxEXPAND, 5);

	SplitterTitleEditE1 = new wxStaticLine(WP_Emotion1Panel, wxID_SPLITTERTITLEEDITE1, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_SelectionSizerE1->Add(SplitterTitleEditE1, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_PhonemePSizerE1;
	HB_PhonemePSizerE1 = new wxBoxSizer(wxHORIZONTAL);

	Txt_PhonemePE1 = new wxStaticText(WP_Emotion1Panel, wxID_TXTPHONEMEPE1, _("Hláska P (zavřený):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_PhonemePE1->Wrap(-1);
	HB_PhonemePSizerE1->Add(Txt_PhonemePE1, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_PPGFXSelectionE1 = new wxSpinCtrl(WP_Emotion1Panel, wxID_SPNCTRLPPGFXSELECTIONE1, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_PhonemePSizerE1->Add(SpnCtrl_PPGFXSelectionE1, 1, wxALL, 5);

	SplitterPPReviewE1 = new wxStaticLine(WP_Emotion1Panel, wxID_SPLITTERPPREVIEWE1, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_PhonemePSizerE1->Add(SplitterPPReviewE1, 0, wxEXPAND | wxALL, 5);

	Btn_PPreviewE1 = new wxButton(WP_Emotion1Panel, wxID_BTNPPREVIEWE1, _("Náhled \"P\" GFX"), wxDefaultPosition, wxDefaultSize, 0);
	HB_PhonemePSizerE1->Add(Btn_PPreviewE1, 0, wxALL, 5);


	VB_SelectionSizerE1->Add(HB_PhonemePSizerE1, 1, wxEXPAND, 5);

	SplitterPME1 = new wxStaticLine(WP_Emotion1Panel, wxID_SPLITTERPME1, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_SelectionSizerE1->Add(SplitterPME1, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_PhonemeMSizerE1;
	HB_PhonemeMSizerE1 = new wxBoxSizer(wxHORIZONTAL);

	Txt_PhonemeME1 = new wxStaticText(WP_Emotion1Panel, wxID_TXTPHONEMEME1, _("Hláska M (lehce otevřený):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_PhonemeME1->Wrap(-1);
	HB_PhonemeMSizerE1->Add(Txt_PhonemeME1, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_PMGFXSelectionE1 = new wxSpinCtrl(WP_Emotion1Panel, wxID_SPNCTRLPNGFXSELECTIONE1, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_PhonemeMSizerE1->Add(SpnCtrl_PMGFXSelectionE1, 1, wxALL, 5);

	SplitterMPreviewE1 = new wxStaticLine(WP_Emotion1Panel, wxID_SPLITTERMPREVEIWE1, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_PhonemeMSizerE1->Add(SplitterMPreviewE1, 0, wxEXPAND | wxALL, 5);

	Btn_MPreviewE1 = new wxButton(WP_Emotion1Panel, wxID_BTNMPREVIEWE1, _("Náhled \"M\" GFX"), wxDefaultPosition, wxDefaultSize, 0);
	HB_PhonemeMSizerE1->Add(Btn_MPreviewE1, 0, wxALL, 5);


	VB_SelectionSizerE1->Add(HB_PhonemeMSizerE1, 1, wxEXPAND, 5);

	SplitterMBE1 = new wxStaticLine(WP_Emotion1Panel, wxID_SPLITTERMBE1, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_SelectionSizerE1->Add(SplitterMBE1, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_PhonemeBSizerE1;
	HB_PhonemeBSizerE1 = new wxBoxSizer(wxHORIZONTAL);

	Txt_PhonemeBE1 = new wxStaticText(WP_Emotion1Panel, wxID_TXTPHONEMEBE1, _("Hláska B (středně otevřený):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_PhonemeBE1->Wrap(-1);
	HB_PhonemeBSizerE1->Add(Txt_PhonemeBE1, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_PBGFXSelectionE1 = new wxSpinCtrl(WP_Emotion1Panel, wxID_SPNCTRLPBGFXSELECTIONE1, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_PhonemeBSizerE1->Add(SpnCtrl_PBGFXSelectionE1, 1, wxALL, 5);

	SplitterBPreveiwE1 = new wxStaticLine(WP_Emotion1Panel, wxID_SPLITTERBPREVIEWE1, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_PhonemeBSizerE1->Add(SplitterBPreveiwE1, 0, wxEXPAND | wxALL, 5);

	Btn_BPreviewE1 = new wxButton(WP_Emotion1Panel, wxID_BTNBPREVIEWE1, _("Náhled \"B\" GFX"), wxDefaultPosition, wxDefaultSize, 0);
	HB_PhonemeBSizerE1->Add(Btn_BPreviewE1, 0, wxALL, 5);


	VB_SelectionSizerE1->Add(HB_PhonemeBSizerE1, 1, wxEXPAND, 5);

	SplitterBAE1 = new wxStaticLine(WP_Emotion1Panel, wxID_SPLITTERBAE1, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_SelectionSizerE1->Add(SplitterBAE1, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_PhonemeASizerE1;
	HB_PhonemeASizerE1 = new wxBoxSizer(wxHORIZONTAL);

	Txt_PhonemeAE1 = new wxStaticText(WP_Emotion1Panel, wxID_TXTPHONEMEAE1, _("Hláska A (otevřený):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_PhonemeAE1->Wrap(-1);
	HB_PhonemeASizerE1->Add(Txt_PhonemeAE1, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_PAGFXSelectionE1 = new wxSpinCtrl(WP_Emotion1Panel, wxID_SPNCTRLPAGFXSELECTIONE1, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_PhonemeASizerE1->Add(SpnCtrl_PAGFXSelectionE1, 1, wxALL, 5);

	SplitterAPreviewE1 = new wxStaticLine(WP_Emotion1Panel, wxID_SPLITTERAPREVIEWE1, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_PhonemeASizerE1->Add(SplitterAPreviewE1, 0, wxEXPAND | wxALL, 5);

	Btn_APreviewE1 = new wxButton(WP_Emotion1Panel, wxID_BTNAPREVIEWE1, _("Náhled \"A\" GFX"), wxDefaultPosition, wxDefaultSize, 0);
	HB_PhonemeASizerE1->Add(Btn_APreviewE1, 0, wxALL, 5);


	VB_SelectionSizerE1->Add(HB_PhonemeASizerE1, 1, wxEXPAND, 5);

	SplitterAEE1 = new wxStaticLine(WP_Emotion1Panel, wxID_SPLITTERAE, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_SelectionSizerE1->Add(SplitterAEE1, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_PhonemeESizerE1;
	HB_PhonemeESizerE1 = new wxBoxSizer(wxHORIZONTAL);

	Txt_PhonemeE1 = new wxStaticText(WP_Emotion1Panel, wxID_TXTPHONEMEE1, _("Hláska E (široký):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_PhonemeE1->Wrap(-1);
	HB_PhonemeESizerE1->Add(Txt_PhonemeE1, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_PEGFXSelectionE1 = new wxSpinCtrl(WP_Emotion1Panel, wxID_SPNCTRLPEGFXSELECTIONE1, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_PhonemeESizerE1->Add(SpnCtrl_PEGFXSelectionE1, 1, wxALL, 5);

	SplitterEPreviewE1 = new wxStaticLine(WP_Emotion1Panel, wxID_SPLITTEREPREVIEWE1, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_PhonemeESizerE1->Add(SplitterEPreviewE1, 0, wxEXPAND | wxALL, 5);

	Btn_EPreviewE1 = new wxButton(WP_Emotion1Panel, wxID_BTNEPREVIEWE1, _("Náhled \"E\" GFX"), wxDefaultPosition, wxDefaultSize, 0);
	HB_PhonemeESizerE1->Add(Btn_EPreviewE1, 0, wxALL, 5);


	VB_SelectionSizerE1->Add(HB_PhonemeESizerE1, 1, wxEXPAND, 5);

	SplitterEIE1 = new wxStaticLine(WP_Emotion1Panel, wxID_SPLITTEREI, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_SelectionSizerE1->Add(SplitterEIE1, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_PhonemeISizerE1;
	HB_PhonemeISizerE1 = new wxBoxSizer(wxHORIZONTAL);

	Txt_PhonemeIE1 = new wxStaticText(WP_Emotion1Panel, wxID_TXTPHONEMEIE1, _("Hláska I (úzký):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_PhonemeIE1->Wrap(-1);
	HB_PhonemeISizerE1->Add(Txt_PhonemeIE1, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_PIGFXSelectionE1 = new wxSpinCtrl(WP_Emotion1Panel, wxID_SPNCTRLPIGFXSELECTIONE1, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_PhonemeISizerE1->Add(SpnCtrl_PIGFXSelectionE1, 1, wxALL, 5);

	SplitterIPreviewE1 = new wxStaticLine(WP_Emotion1Panel, wxID_SPLITTERIPREVIEWE1, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_PhonemeISizerE1->Add(SplitterIPreviewE1, 0, wxEXPAND | wxALL, 5);

	Btn_IPreviewE1 = new wxButton(WP_Emotion1Panel, wxID_BTNIPREVIEWE1, _("Náhled \"I\" GFX"), wxDefaultPosition, wxDefaultSize, 0);
	HB_PhonemeISizerE1->Add(Btn_IPreviewE1, 0, wxALL, 5);


	VB_SelectionSizerE1->Add(HB_PhonemeISizerE1, 1, wxEXPAND, 5);

	SplitterIOE1 = new wxStaticLine(WP_Emotion1Panel, wxID_SPLITTERIOE1, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_SelectionSizerE1->Add(SplitterIOE1, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_PhonemeOSizerE1;
	HB_PhonemeOSizerE1 = new wxBoxSizer(wxHORIZONTAL);

	Txt_PhonemeOE1 = new wxStaticText(WP_Emotion1Panel, wxID_TXTPHONEMEOE1, _("Hláska O (kulatý):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_PhonemeOE1->Wrap(-1);
	HB_PhonemeOSizerE1->Add(Txt_PhonemeOE1, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_POGFXSelectionE1 = new wxSpinCtrl(WP_Emotion1Panel, wxID_SPNCTRLPOGFXSLECTIONE1, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_PhonemeOSizerE1->Add(SpnCtrl_POGFXSelectionE1, 1, wxALL, 5);

	SplitterOPreviewE1 = new wxStaticLine(WP_Emotion1Panel, wxID_SPLITTEROPREVIEWE1, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_PhonemeOSizerE1->Add(SplitterOPreviewE1, 0, wxEXPAND | wxALL, 5);

	Btn_OPreviewE1 = new wxButton(WP_Emotion1Panel, wxID_BTNOPREVIEWE1, _("Náhled \"O\" GFX"), wxDefaultPosition, wxDefaultSize, 0);
	HB_PhonemeOSizerE1->Add(Btn_OPreviewE1, 0, wxALL, 5);


	VB_SelectionSizerE1->Add(HB_PhonemeOSizerE1, 1, wxEXPAND, 5);


	VB_PanelSizerE1->Add(VB_SelectionSizerE1, 0, wxEXPAND, 5);


	WP_Emotion1Panel->SetSizer(VB_PanelSizerE1);
	WP_Emotion1Panel->Layout();
	VB_PanelSizerE1->Fit(WP_Emotion1Panel);
	NB_Emotions->AddPage(WP_Emotion1Panel, _("a page"), false);
	WP_Emotion2Panel = new wxPanel(NB_Emotions, wxID_WPEMOTION2PANEL, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_PanelSizerE2;
	VB_PanelSizerE2 = new wxBoxSizer(wxVERTICAL);

	wxBoxSizer* VB_SelectionSizerE2;
	VB_SelectionSizerE2 = new wxBoxSizer(wxVERTICAL);

	wxBoxSizer* HB_TitleSizerE2;
	HB_TitleSizerE2 = new wxBoxSizer(wxHORIZONTAL);

	Txt_GFXSelectionE2 = new wxStaticText(WP_Emotion2Panel, wxID_TXTGFXSELECTIONE2, _("Výběr ID emoce v GFX"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_GFXSelectionE2->Wrap(-1);
	HB_TitleSizerE2->Add(Txt_GFXSelectionE2, 1, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SplitterTitleNoEmotionE2 = new wxStaticLine(WP_Emotion2Panel, wxID_SPLITTERTITLENOEMOTIONE2, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_TitleSizerE2->Add(SplitterTitleNoEmotionE2, 0, wxEXPAND | wxALL, 5);

	ChcB_NoEmotionE2 = new wxCheckBox(WP_Emotion2Panel, wxID_CHCBNOEMOTIONE2, _("Žádná emoce"), wxDefaultPosition, wxDefaultSize, wxALIGN_RIGHT);
	HB_TitleSizerE2->Add(ChcB_NoEmotionE2, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);


	VB_SelectionSizerE2->Add(HB_TitleSizerE2, 1, wxEXPAND, 5);

	SplitterTitleEditE2 = new wxStaticLine(WP_Emotion2Panel, wxID_SPLITTERTITLEEDITE2, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_SelectionSizerE2->Add(SplitterTitleEditE2, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_PhonemePSizerE2;
	HB_PhonemePSizerE2 = new wxBoxSizer(wxHORIZONTAL);

	Txt_PhonemePE2 = new wxStaticText(WP_Emotion2Panel, wxID_TXTPHONEMEPE2, _("Hláska P (zavřený):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_PhonemePE2->Wrap(-1);
	HB_PhonemePSizerE2->Add(Txt_PhonemePE2, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_PPGFXSelectionE2 = new wxSpinCtrl(WP_Emotion2Panel, wxID_SPNCTRLPPGFXSELECTIONE2, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_PhonemePSizerE2->Add(SpnCtrl_PPGFXSelectionE2, 1, wxALL, 5);

	SplitterPPReviewE2 = new wxStaticLine(WP_Emotion2Panel, wxID_SPLITTERPPREVIEWE2, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_PhonemePSizerE2->Add(SplitterPPReviewE2, 0, wxEXPAND | wxALL, 5);

	Btn_PPreviewE2 = new wxButton(WP_Emotion2Panel, wxID_BTNPPREVIEWE2, _("Náhled \"P\" GFX"), wxDefaultPosition, wxDefaultSize, 0);
	HB_PhonemePSizerE2->Add(Btn_PPreviewE2, 0, wxALL, 5);


	VB_SelectionSizerE2->Add(HB_PhonemePSizerE2, 1, wxEXPAND, 5);

	SplitterPME2 = new wxStaticLine(WP_Emotion2Panel, wxID_SPLITTERPME2, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_SelectionSizerE2->Add(SplitterPME2, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_PhonemeMSizerE2;
	HB_PhonemeMSizerE2 = new wxBoxSizer(wxHORIZONTAL);

	Txt_PhonemeME2 = new wxStaticText(WP_Emotion2Panel, wxID_TXTPHONEMEME2, _("Hláska M (lehce otevřený):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_PhonemeME2->Wrap(-1);
	HB_PhonemeMSizerE2->Add(Txt_PhonemeME2, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_PMGFXSelectionE2 = new wxSpinCtrl(WP_Emotion2Panel, wxID_SPNCTRLPMGFXSELECTIONE2, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_PhonemeMSizerE2->Add(SpnCtrl_PMGFXSelectionE2, 1, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SplitterMPReviewE2 = new wxStaticLine(WP_Emotion2Panel, wxID_SPLITTERMPREVEIWE2, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_PhonemeMSizerE2->Add(SplitterMPReviewE2, 0, wxEXPAND | wxALL, 5);

	Btn_MPreviewE2 = new wxButton(WP_Emotion2Panel, wxID_BTNMPREVIEWE2, _("Náhled \"M\" GFX"), wxDefaultPosition, wxDefaultSize, 0);
	HB_PhonemeMSizerE2->Add(Btn_MPreviewE2, 0, wxALL, 5);


	VB_SelectionSizerE2->Add(HB_PhonemeMSizerE2, 1, wxEXPAND, 5);

	SplitterMBE2 = new wxStaticLine(WP_Emotion2Panel, wxID_SPLITTERMBE2, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_SelectionSizerE2->Add(SplitterMBE2, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_PhonemeBSizerE2;
	HB_PhonemeBSizerE2 = new wxBoxSizer(wxHORIZONTAL);

	Txt_PhonemeBE2 = new wxStaticText(WP_Emotion2Panel, wxID_TXTPHONEMEBE2, _("Hláska B (středně otevřený):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_PhonemeBE2->Wrap(-1);
	HB_PhonemeBSizerE2->Add(Txt_PhonemeBE2, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_PBGFXSelectionE2 = new wxSpinCtrl(WP_Emotion2Panel, wxID_SPNCTRLPBGFXSELECTIONE2, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_PhonemeBSizerE2->Add(SpnCtrl_PBGFXSelectionE2, 1, wxALL, 5);

	SplitterBPReviewE2 = new wxStaticLine(WP_Emotion2Panel, wxID_SPLITTERBPREVEIWE2, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_PhonemeBSizerE2->Add(SplitterBPReviewE2, 0, wxEXPAND | wxALL, 5);

	Btn_BPreviewE2 = new wxButton(WP_Emotion2Panel, wxID_BTNBPREVIEWE2, _("Náhled \"B\" GFX"), wxDefaultPosition, wxDefaultSize, 0);
	HB_PhonemeBSizerE2->Add(Btn_BPreviewE2, 0, wxALL, 5);


	VB_SelectionSizerE2->Add(HB_PhonemeBSizerE2, 1, wxEXPAND, 5);

	SplitterBAE2 = new wxStaticLine(WP_Emotion2Panel, wxID_SPLITTERBAE2, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_SelectionSizerE2->Add(SplitterBAE2, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_PhonemeASizerE2;
	HB_PhonemeASizerE2 = new wxBoxSizer(wxHORIZONTAL);

	Txt_PhonemeAE2 = new wxStaticText(WP_Emotion2Panel, wxID_TXTPHONEMEAE2, _("Hláska A (otevřený):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_PhonemeAE2->Wrap(-1);
	HB_PhonemeASizerE2->Add(Txt_PhonemeAE2, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_PAGFXSelectionE2 = new wxSpinCtrl(WP_Emotion2Panel, wxID_SPNCTRLPAGFXSELECTIONE2, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_PhonemeASizerE2->Add(SpnCtrl_PAGFXSelectionE2, 1, wxALL, 5);

	SplitterAPReviewE2 = new wxStaticLine(WP_Emotion2Panel, wxID_SPLITTERAPREVEIWE2, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_PhonemeASizerE2->Add(SplitterAPReviewE2, 0, wxEXPAND | wxALL, 5);

	Btn_APreviewE2 = new wxButton(WP_Emotion2Panel, wxID_BTNAPREVIEWE2, _("Náhled \"A\" GFX"), wxDefaultPosition, wxDefaultSize, 0);
	HB_PhonemeASizerE2->Add(Btn_APreviewE2, 0, wxALL, 5);


	VB_SelectionSizerE2->Add(HB_PhonemeASizerE2, 1, wxEXPAND, 5);

	SplitterAEE2 = new wxStaticLine(WP_Emotion2Panel, wxID_SPLITTERPAEE2, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_SelectionSizerE2->Add(SplitterAEE2, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_PhonemeESizerE2;
	HB_PhonemeESizerE2 = new wxBoxSizer(wxHORIZONTAL);

	Txt_PhonemeEE2 = new wxStaticText(WP_Emotion2Panel, wxID_TXTPHONEMEEE2, _("Hláska E (široký):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_PhonemeEE2->Wrap(-1);
	HB_PhonemeESizerE2->Add(Txt_PhonemeEE2, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_PEGFXSelectionE2 = new wxSpinCtrl(WP_Emotion2Panel, wxID_SPNCTRLPEGFXSELECTIONE2, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_PhonemeESizerE2->Add(SpnCtrl_PEGFXSelectionE2, 1, wxALL, 5);

	SplitterEPReviewE2 = new wxStaticLine(WP_Emotion2Panel, wxID_SPLITTEREPREVEIWE2, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL | wxLI_VERTICAL);
	HB_PhonemeESizerE2->Add(SplitterEPReviewE2, 0, wxEXPAND | wxALL, 5);

	Btn_EPreviewE2 = new wxButton(WP_Emotion2Panel, wxID_BTNEPREVIEWE2, _("Náhled \"E\" GFX"), wxDefaultPosition, wxDefaultSize, 0);
	HB_PhonemeESizerE2->Add(Btn_EPreviewE2, 0, wxALL, 5);


	VB_SelectionSizerE2->Add(HB_PhonemeESizerE2, 1, wxEXPAND, 5);

	SplitterEIE2 = new wxStaticLine(WP_Emotion2Panel, wxID_SPLITTEREIE2, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_SelectionSizerE2->Add(SplitterEIE2, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_PhonemeISizerE2;
	HB_PhonemeISizerE2 = new wxBoxSizer(wxHORIZONTAL);

	Txt_PhonemeIE2 = new wxStaticText(WP_Emotion2Panel, wxID_TXTPHONEMEIE2, _("Hláska I (úzký):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_PhonemeIE2->Wrap(-1);
	HB_PhonemeISizerE2->Add(Txt_PhonemeIE2, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_PIGFXSelectionE2 = new wxSpinCtrl(WP_Emotion2Panel, wxID_SPNCTRLPIGFXSELECTIONE2, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_PhonemeISizerE2->Add(SpnCtrl_PIGFXSelectionE2, 1, wxALL, 5);

	SplitterIPReviewE2 = new wxStaticLine(WP_Emotion2Panel, wxID_SPLITTERIPREVEIWE2, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_PhonemeISizerE2->Add(SplitterIPReviewE2, 0, wxEXPAND | wxALL, 5);

	Btn_IPreviewE2 = new wxButton(WP_Emotion2Panel, wxID_BTNIPREVIEWE2, _("Náhled \"I\" GFX"), wxDefaultPosition, wxDefaultSize, 0);
	HB_PhonemeISizerE2->Add(Btn_IPreviewE2, 0, wxALL, 5);


	VB_SelectionSizerE2->Add(HB_PhonemeISizerE2, 1, wxEXPAND, 5);

	SplitterIOE2 = new wxStaticLine(WP_Emotion2Panel, wxID_SPLITTERIOE2, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_SelectionSizerE2->Add(SplitterIOE2, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_PhonemeOSizerE2;
	HB_PhonemeOSizerE2 = new wxBoxSizer(wxHORIZONTAL);

	Txt_PhonemeOE2 = new wxStaticText(WP_Emotion2Panel, wxID_TXTPHONEMEOE2, _("Hláska O (kulatý):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_PhonemeOE2->Wrap(-1);
	HB_PhonemeOSizerE2->Add(Txt_PhonemeOE2, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_POGFXSelectionE2 = new wxSpinCtrl(WP_Emotion2Panel, wxID_SPNCTRLPOGFXSELECTIONE2, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_PhonemeOSizerE2->Add(SpnCtrl_POGFXSelectionE2, 1, wxALL, 5);

	SplitterOPReviewE2 = new wxStaticLine(WP_Emotion2Panel, wxID_SPLITTEROPREVEIWE2, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_PhonemeOSizerE2->Add(SplitterOPReviewE2, 0, wxEXPAND | wxALL, 5);

	Btn_OPreviewE2 = new wxButton(WP_Emotion2Panel, wxID_BTNOPREVIEWE2, _("Náhled \"O\" GFX"), wxDefaultPosition, wxDefaultSize, 0);
	HB_PhonemeOSizerE2->Add(Btn_OPreviewE2, 0, wxALL, 5);


	VB_SelectionSizerE2->Add(HB_PhonemeOSizerE2, 1, wxEXPAND, 5);


	VB_PanelSizerE2->Add(VB_SelectionSizerE2, 0, wxEXPAND, 5);


	WP_Emotion2Panel->SetSizer(VB_PanelSizerE2);
	WP_Emotion2Panel->Layout();
	VB_PanelSizerE2->Fit(WP_Emotion2Panel);
	NB_Emotions->AddPage(WP_Emotion2Panel, _("a page"), false);
	WP_Emotion3Panel = new wxPanel(NB_Emotions, wxID_WPEMOTION3PANEL, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_PanelSizerE3;
	VB_PanelSizerE3 = new wxBoxSizer(wxVERTICAL);

	wxBoxSizer* VB_SelectionSizerE3;
	VB_SelectionSizerE3 = new wxBoxSizer(wxVERTICAL);

	wxBoxSizer* HB_TitleSizerE3;
	HB_TitleSizerE3 = new wxBoxSizer(wxHORIZONTAL);

	Txt_GFXSelectionE3 = new wxStaticText(WP_Emotion3Panel, wxID_TXTGFXSELECTIONE3, _("Výběr ID emoce v GFX"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_GFXSelectionE3->Wrap(-1);
	HB_TitleSizerE3->Add(Txt_GFXSelectionE3, 1, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SplitterTitleNoEmotionE3 = new wxStaticLine(WP_Emotion3Panel, wxID_SPLITTERTITLENOEMOTIONE3, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_TitleSizerE3->Add(SplitterTitleNoEmotionE3, 0, wxEXPAND | wxALL, 5);

	ChcB_NoEmotionE3 = new wxCheckBox(WP_Emotion3Panel, wxID_CHCBNOEMOTIONE3, _("Žádná emoce"), wxDefaultPosition, wxDefaultSize, wxALIGN_RIGHT);
	HB_TitleSizerE3->Add(ChcB_NoEmotionE3, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);


	VB_SelectionSizerE3->Add(HB_TitleSizerE3, 1, wxEXPAND, 5);

	SplitterTitleEditE3 = new wxStaticLine(WP_Emotion3Panel, wxID_SPLITTERTITLEEDITE3, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_SelectionSizerE3->Add(SplitterTitleEditE3, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_PhonemePSizerE3;
	HB_PhonemePSizerE3 = new wxBoxSizer(wxHORIZONTAL);

	Txt_PhonemePE3 = new wxStaticText(WP_Emotion3Panel, wxID_TXTPHONEMEPE3, _("Hláska P (zavřený):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_PhonemePE3->Wrap(-1);
	HB_PhonemePSizerE3->Add(Txt_PhonemePE3, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_PPGFXSelectionE3 = new wxSpinCtrl(WP_Emotion3Panel, wxID_SPNCTRLPPGFXSELECTIONE3, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_PhonemePSizerE3->Add(SpnCtrl_PPGFXSelectionE3, 1, wxALL, 5);

	SplitterPPReviewE3 = new wxStaticLine(WP_Emotion3Panel, wxID_SPLITTERPPREVIEWE3, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_PhonemePSizerE3->Add(SplitterPPReviewE3, 0, wxEXPAND | wxALL, 5);

	Btn_PPreviewE3 = new wxButton(WP_Emotion3Panel, wxID_BTNPPREVIEWE3, _("Náhled \"P\" GFX"), wxDefaultPosition, wxDefaultSize, 0);
	HB_PhonemePSizerE3->Add(Btn_PPreviewE3, 0, wxALL, 5);


	VB_SelectionSizerE3->Add(HB_PhonemePSizerE3, 1, wxEXPAND, 5);

	SplitterPME3 = new wxStaticLine(WP_Emotion3Panel, wxID_SPLITTERPME3, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_SelectionSizerE3->Add(SplitterPME3, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_PhonemeMSizerE3;
	HB_PhonemeMSizerE3 = new wxBoxSizer(wxHORIZONTAL);

	Txt_PhonemeME3 = new wxStaticText(WP_Emotion3Panel, wxID_TXTPHONEMEME3, _("Hláska M (lehce otevřený):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_PhonemeME3->Wrap(-1);
	HB_PhonemeMSizerE3->Add(Txt_PhonemeME3, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_PMGFXSelectionE3 = new wxSpinCtrl(WP_Emotion3Panel, wxID_SPNCTRLPMGFXSELECTIONE3, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_PhonemeMSizerE3->Add(SpnCtrl_PMGFXSelectionE3, 1, wxALL, 5);

	SplitterMPReviewE3 = new wxStaticLine(WP_Emotion3Panel, wxID_SPLITTERMPREVEIWE3, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_PhonemeMSizerE3->Add(SplitterMPReviewE3, 0, wxEXPAND | wxALL, 5);

	Btn_MPreviewE3 = new wxButton(WP_Emotion3Panel, wxID_BTNMPREVIEWE3, _("Náhled \"M\" GFX"), wxDefaultPosition, wxDefaultSize, 0);
	HB_PhonemeMSizerE3->Add(Btn_MPreviewE3, 0, wxALL, 5);


	VB_SelectionSizerE3->Add(HB_PhonemeMSizerE3, 1, wxEXPAND, 5);

	SplitterMBE3 = new wxStaticLine(WP_Emotion3Panel, wxID_SPLITTERMBE3, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_SelectionSizerE3->Add(SplitterMBE3, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_PhonemeBSizerE3;
	HB_PhonemeBSizerE3 = new wxBoxSizer(wxHORIZONTAL);

	Txt_PhonemeBE3 = new wxStaticText(WP_Emotion3Panel, wxID_TXTPHONEMEBE3, _("Hláska B (středně otevřený):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_PhonemeBE3->Wrap(-1);
	HB_PhonemeBSizerE3->Add(Txt_PhonemeBE3, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_PBGFXSelectionE3 = new wxSpinCtrl(WP_Emotion3Panel, wxID_SPNCTRLPBGFXSELECTIONE3, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_PhonemeBSizerE3->Add(SpnCtrl_PBGFXSelectionE3, 1, wxALL, 5);

	SplitterBPReviewE3 = new wxStaticLine(WP_Emotion3Panel, wxID_SPLITTERBPREVEIWE3, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_PhonemeBSizerE3->Add(SplitterBPReviewE3, 0, wxEXPAND | wxALL, 5);

	Btn_BPreviewE3 = new wxButton(WP_Emotion3Panel, wxID_BTNBPREVIEWE3, _("Náhled \"B\" GFX"), wxDefaultPosition, wxDefaultSize, 0);
	HB_PhonemeBSizerE3->Add(Btn_BPreviewE3, 0, wxALL, 5);


	VB_SelectionSizerE3->Add(HB_PhonemeBSizerE3, 1, wxEXPAND, 5);

	SplitterBAE3 = new wxStaticLine(WP_Emotion3Panel, wxID_SPLITTERBAE3, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_SelectionSizerE3->Add(SplitterBAE3, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_PhonemeASizerE3;
	HB_PhonemeASizerE3 = new wxBoxSizer(wxHORIZONTAL);

	Txt_PhonemeAE3 = new wxStaticText(WP_Emotion3Panel, wxID_TXTPHONEMEAE3, _("Hláska A (otevřený):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_PhonemeAE3->Wrap(-1);
	HB_PhonemeASizerE3->Add(Txt_PhonemeAE3, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_PAGFXSelectionE3 = new wxSpinCtrl(WP_Emotion3Panel, wxID_SPNCTRLPAGFXSELECTIONE3, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_PhonemeASizerE3->Add(SpnCtrl_PAGFXSelectionE3, 1, wxALL, 5);

	SplitterAPReviewE3 = new wxStaticLine(WP_Emotion3Panel, wxID_SPLITTERAPREVEIWE3, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL | wxLI_VERTICAL);
	HB_PhonemeASizerE3->Add(SplitterAPReviewE3, 0, wxEXPAND | wxALL, 5);

	Btn_APreviewE3 = new wxButton(WP_Emotion3Panel, wxID_BTNAPREVIEWE3, _("Náhled \"A\" GFX"), wxDefaultPosition, wxDefaultSize, 0);
	HB_PhonemeASizerE3->Add(Btn_APreviewE3, 0, wxALL, 5);


	VB_SelectionSizerE3->Add(HB_PhonemeASizerE3, 1, wxEXPAND, 5);

	SplitterAEE3 = new wxStaticLine(WP_Emotion3Panel, wxID_SPLITTERPAEE3, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_SelectionSizerE3->Add(SplitterAEE3, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_PhonemeESizerE3;
	HB_PhonemeESizerE3 = new wxBoxSizer(wxHORIZONTAL);

	Txt_PhonemeEE3 = new wxStaticText(WP_Emotion3Panel, wxID_TXTPHONEMEEE3, _("Hláska E (široký):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_PhonemeEE3->Wrap(-1);
	HB_PhonemeESizerE3->Add(Txt_PhonemeEE3, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_PEGFXSelectionE3 = new wxSpinCtrl(WP_Emotion3Panel, wxID_SPNCTRLPEGFXSELECTIONE3, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_PhonemeESizerE3->Add(SpnCtrl_PEGFXSelectionE3, 1, wxALL, 5);

	SplitterEPReviewE3 = new wxStaticLine(WP_Emotion3Panel, wxID_SPLITTEREPREVEIWE3, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL | wxLI_VERTICAL);
	HB_PhonemeESizerE3->Add(SplitterEPReviewE3, 0, wxEXPAND | wxALL, 5);

	Btn_EPreviewE3 = new wxButton(WP_Emotion3Panel, wxID_BTNEPREVIEWE3, _("Náhled \"E\" GFX"), wxDefaultPosition, wxDefaultSize, 0);
	HB_PhonemeESizerE3->Add(Btn_EPreviewE3, 0, wxALL, 5);


	VB_SelectionSizerE3->Add(HB_PhonemeESizerE3, 1, wxEXPAND, 5);

	SplitterEIE3 = new wxStaticLine(WP_Emotion3Panel, wxID_SPLITTEREIE3, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_SelectionSizerE3->Add(SplitterEIE3, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_PhonemeISizerE3;
	HB_PhonemeISizerE3 = new wxBoxSizer(wxHORIZONTAL);

	Txt_PhonemeIE3 = new wxStaticText(WP_Emotion3Panel, wxID_TXTPHONEMEIE3, _("Hláska I (úzký):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_PhonemeIE3->Wrap(-1);
	HB_PhonemeISizerE3->Add(Txt_PhonemeIE3, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_PIGFXSelectionE3 = new wxSpinCtrl(WP_Emotion3Panel, wxID_SPNCTRLPIGFXSELECTIONE3, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_PhonemeISizerE3->Add(SpnCtrl_PIGFXSelectionE3, 1, wxALL, 5);

	SplitterIPReviewE3 = new wxStaticLine(WP_Emotion3Panel, wxID_SPLITTERIPREVEIWE3, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL | wxLI_VERTICAL);
	HB_PhonemeISizerE3->Add(SplitterIPReviewE3, 0, wxEXPAND | wxALL, 5);

	Btn_IPreviewE3 = new wxButton(WP_Emotion3Panel, wxID_BTNIPREVIEWE3, _("Náhled \"I\" GFX"), wxDefaultPosition, wxDefaultSize, 0);
	HB_PhonemeISizerE3->Add(Btn_IPreviewE3, 0, wxALL, 5);


	VB_SelectionSizerE3->Add(HB_PhonemeISizerE3, 1, wxEXPAND, 5);

	SplitterIOE3 = new wxStaticLine(WP_Emotion3Panel, wxID_SPLITTERIOE3, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_SelectionSizerE3->Add(SplitterIOE3, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_PhonemeOSizerE3;
	HB_PhonemeOSizerE3 = new wxBoxSizer(wxHORIZONTAL);

	Txt_PhonemeOE3 = new wxStaticText(WP_Emotion3Panel, wxID_TXTPHONEMEOE3, _("Hláska O (kulatý):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_PhonemeOE3->Wrap(-1);
	HB_PhonemeOSizerE3->Add(Txt_PhonemeOE3, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_POGFXSelectionE3 = new wxSpinCtrl(WP_Emotion3Panel, wxID_SPNCTRLPOGFXSELECTIONE3, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_PhonemeOSizerE3->Add(SpnCtrl_POGFXSelectionE3, 1, wxALL, 5);

	SplitterOPReviewE3 = new wxStaticLine(WP_Emotion3Panel, wxID_SPLITTEROPREVEIWE3, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL | wxLI_VERTICAL);
	HB_PhonemeOSizerE3->Add(SplitterOPReviewE3, 0, wxEXPAND | wxALL, 5);

	Btn_OPreviewE3 = new wxButton(WP_Emotion3Panel, wxID_BTNOPREVIEWE3, _("Náhled \"O\" GFX"), wxDefaultPosition, wxDefaultSize, 0);
	HB_PhonemeOSizerE3->Add(Btn_OPreviewE3, 0, wxALL, 5);


	VB_SelectionSizerE3->Add(HB_PhonemeOSizerE3, 1, wxEXPAND, 5);


	VB_PanelSizerE3->Add(VB_SelectionSizerE3, 0, wxEXPAND, 5);


	WP_Emotion3Panel->SetSizer(VB_PanelSizerE3);
	WP_Emotion3Panel->Layout();
	VB_PanelSizerE3->Fit(WP_Emotion3Panel);
	NB_Emotions->AddPage(WP_Emotion3Panel, _("a page"), false);
	WP_Emotion4Panel = new wxPanel(NB_Emotions, wxID_WPEMOTION4PANEL, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_PanelSizerE4;
	VB_PanelSizerE4 = new wxBoxSizer(wxVERTICAL);

	wxBoxSizer* VB_SelectionSizerE4;
	VB_SelectionSizerE4 = new wxBoxSizer(wxVERTICAL);

	wxBoxSizer* HB_TitleSizerE4;
	HB_TitleSizerE4 = new wxBoxSizer(wxHORIZONTAL);

	Txt_GFXSelectionE4 = new wxStaticText(WP_Emotion4Panel, wxID_TXTGFXSELECTIONE4, _("Výběr ID emoce v GFX"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_GFXSelectionE4->Wrap(-1);
	HB_TitleSizerE4->Add(Txt_GFXSelectionE4, 1, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SplitterTitleNoEmotionE4 = new wxStaticLine(WP_Emotion4Panel, wxID_SPLITTERTITLENOEMOTIONE4, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_TitleSizerE4->Add(SplitterTitleNoEmotionE4, 0, wxEXPAND | wxALL, 5);

	ChcB_NoEmotionE4 = new wxCheckBox(WP_Emotion4Panel, wxID_CHCBNOEMOTIONE4, _("Žádná emoce"), wxDefaultPosition, wxDefaultSize, wxALIGN_RIGHT);
	HB_TitleSizerE4->Add(ChcB_NoEmotionE4, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);


	VB_SelectionSizerE4->Add(HB_TitleSizerE4, 1, wxEXPAND, 5);

	SplitterTitleEditE4 = new wxStaticLine(WP_Emotion4Panel, wxID_SPLITTERTITLEEDITE4, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_SelectionSizerE4->Add(SplitterTitleEditE4, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_PhonemePSizerE4;
	HB_PhonemePSizerE4 = new wxBoxSizer(wxHORIZONTAL);

	Txt_PhonemePE4 = new wxStaticText(WP_Emotion4Panel, wxID_TXTPHONEMEPE4, _("Hláska P (zavřený):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_PhonemePE4->Wrap(-1);
	HB_PhonemePSizerE4->Add(Txt_PhonemePE4, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_PPGFXSelectionE4 = new wxSpinCtrl(WP_Emotion4Panel, wxID_SPNCTRLPPGFXSELECTIONE4, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_PhonemePSizerE4->Add(SpnCtrl_PPGFXSelectionE4, 1, wxALL, 5);

	SplitterPPReviewE4 = new wxStaticLine(WP_Emotion4Panel, wxID_SPLITTERPPREVIEWE4, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL | wxLI_VERTICAL);
	HB_PhonemePSizerE4->Add(SplitterPPReviewE4, 0, wxEXPAND | wxALL, 5);

	Btn_PPreviewE4 = new wxButton(WP_Emotion4Panel, wxID_BTNPPREVIEWE4, _("Náhled \"P\" GFX"), wxDefaultPosition, wxDefaultSize, 0);
	HB_PhonemePSizerE4->Add(Btn_PPreviewE4, 0, wxALL, 5);


	VB_SelectionSizerE4->Add(HB_PhonemePSizerE4, 1, wxEXPAND, 5);

	SplitterPME4 = new wxStaticLine(WP_Emotion4Panel, wxID_SPLITTERPME4, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_SelectionSizerE4->Add(SplitterPME4, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_PhonemeMSizerE4;
	HB_PhonemeMSizerE4 = new wxBoxSizer(wxHORIZONTAL);

	Txt_PhonemeME4 = new wxStaticText(WP_Emotion4Panel, wxID_TXTPHONEMEME4, _("Hláska M (lehce otevřený):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_PhonemeME4->Wrap(-1);
	HB_PhonemeMSizerE4->Add(Txt_PhonemeME4, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_PMGFXSelectionE4 = new wxSpinCtrl(WP_Emotion4Panel, wxID_SPNCTRLPMGFXSELECTIONE4, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_PhonemeMSizerE4->Add(SpnCtrl_PMGFXSelectionE4, 1, wxALL, 5);

	SplitterMPReviewE4 = new wxStaticLine(WP_Emotion4Panel, wxID_SPLITTERMPREVEIWE4, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_PhonemeMSizerE4->Add(SplitterMPReviewE4, 0, wxEXPAND | wxALL, 5);

	Btn_MPreviewE4 = new wxButton(WP_Emotion4Panel, wxID_BTNMPREVIEWE4, _("Náhled \"M\" GFX"), wxDefaultPosition, wxDefaultSize, 0);
	HB_PhonemeMSizerE4->Add(Btn_MPreviewE4, 0, wxALL, 5);


	VB_SelectionSizerE4->Add(HB_PhonemeMSizerE4, 1, wxEXPAND, 5);

	SplitterMBE4 = new wxStaticLine(WP_Emotion4Panel, wxID_SPLITTERMBE4, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_SelectionSizerE4->Add(SplitterMBE4, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_PhonemeBSizerE4;
	HB_PhonemeBSizerE4 = new wxBoxSizer(wxHORIZONTAL);

	Txt_PhonemeBE4 = new wxStaticText(WP_Emotion4Panel, wxID_TXTPHONEMEBE4, _("Hláska B (středně otevřený):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_PhonemeBE4->Wrap(-1);
	HB_PhonemeBSizerE4->Add(Txt_PhonemeBE4, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_PBGFXSelectionE4 = new wxSpinCtrl(WP_Emotion4Panel, wxID_SPNCTRLPBGFXSELECTIONE4, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_PhonemeBSizerE4->Add(SpnCtrl_PBGFXSelectionE4, 1, wxALL, 5);

	SplitterBPReviewE4 = new wxStaticLine(WP_Emotion4Panel, wxID_SPLITTERBPREVEIWE4, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_PhonemeBSizerE4->Add(SplitterBPReviewE4, 0, wxEXPAND | wxALL, 5);

	Btn_BPreviewE4 = new wxButton(WP_Emotion4Panel, wxID_BTNBPREVIEWE4, _("Náhled \"B\" GFX"), wxDefaultPosition, wxDefaultSize, 0);
	HB_PhonemeBSizerE4->Add(Btn_BPreviewE4, 0, wxALL, 5);


	VB_SelectionSizerE4->Add(HB_PhonemeBSizerE4, 1, wxEXPAND, 5);

	SplitterBAE4 = new wxStaticLine(WP_Emotion4Panel, wxID_SPLITTERBAE4, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_SelectionSizerE4->Add(SplitterBAE4, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_PhonemeASizerE4;
	HB_PhonemeASizerE4 = new wxBoxSizer(wxHORIZONTAL);

	Txt_PhonemeAE4 = new wxStaticText(WP_Emotion4Panel, wxID_TXTPHONEMEAE4, _("Hláska A (otevřený):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_PhonemeAE4->Wrap(-1);
	HB_PhonemeASizerE4->Add(Txt_PhonemeAE4, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_PAGFXSelectionE4 = new wxSpinCtrl(WP_Emotion4Panel, wxID_SPNCTRLPAGFXSELECTIONE4, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_PhonemeASizerE4->Add(SpnCtrl_PAGFXSelectionE4, 1, wxALL, 5);

	SplitterAPReviewE4 = new wxStaticLine(WP_Emotion4Panel, wxID_SPLITTERAPREVEIWE4, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL | wxLI_VERTICAL);
	HB_PhonemeASizerE4->Add(SplitterAPReviewE4, 0, wxEXPAND | wxALL, 5);

	Btn_APreviewE4 = new wxButton(WP_Emotion4Panel, wxID_BTNAPREVIEWE4, _("Náhled \"A\" GFX"), wxDefaultPosition, wxDefaultSize, 0);
	HB_PhonemeASizerE4->Add(Btn_APreviewE4, 0, wxALL, 5);


	VB_SelectionSizerE4->Add(HB_PhonemeASizerE4, 1, wxEXPAND, 5);

	SplitterAEE4 = new wxStaticLine(WP_Emotion4Panel, wxID_SPLITTERPAEE4, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_SelectionSizerE4->Add(SplitterAEE4, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_PhonemeESizerE4;
	HB_PhonemeESizerE4 = new wxBoxSizer(wxHORIZONTAL);

	Txt_PhonemeEE4 = new wxStaticText(WP_Emotion4Panel, wxID_TXTPHONEMEEE4, _("Hláska E (široký):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_PhonemeEE4->Wrap(-1);
	HB_PhonemeESizerE4->Add(Txt_PhonemeEE4, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_PEGFXSelectionE4 = new wxSpinCtrl(WP_Emotion4Panel, wxID_SPNCTRLPEGFXSELECTIONE4, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_PhonemeESizerE4->Add(SpnCtrl_PEGFXSelectionE4, 1, wxALL, 5);

	SplitterEPReviewE4 = new wxStaticLine(WP_Emotion4Panel, wxID_SPLITTEREPREVEIWE4, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_PhonemeESizerE4->Add(SplitterEPReviewE4, 0, wxEXPAND | wxALL, 5);

	Btn_EPreviewE4 = new wxButton(WP_Emotion4Panel, wxID_BTNEPREVIEWE4, _("Náhled \"E\" GFX"), wxDefaultPosition, wxDefaultSize, 0);
	HB_PhonemeESizerE4->Add(Btn_EPreviewE4, 0, wxALL, 5);


	VB_SelectionSizerE4->Add(HB_PhonemeESizerE4, 1, wxEXPAND, 5);

	SplitterEIE4 = new wxStaticLine(WP_Emotion4Panel, wxID_SPLITTEREIE4, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_SelectionSizerE4->Add(SplitterEIE4, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_PhonemeISizerE4;
	HB_PhonemeISizerE4 = new wxBoxSizer(wxHORIZONTAL);

	Txt_PhonemeIE4 = new wxStaticText(WP_Emotion4Panel, wxID_TXTPHONEMEIE4, _("Hláska I (úzký):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_PhonemeIE4->Wrap(-1);
	HB_PhonemeISizerE4->Add(Txt_PhonemeIE4, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_PIGFXSelectionE4 = new wxSpinCtrl(WP_Emotion4Panel, wxID_SPNCTRLPIGFXSELECTIONE4, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_PhonemeISizerE4->Add(SpnCtrl_PIGFXSelectionE4, 1, wxALL, 5);

	SplitterIPReviewE4 = new wxStaticLine(WP_Emotion4Panel, wxID_SPLITTERIPREVEIWE4, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL | wxLI_VERTICAL);
	HB_PhonemeISizerE4->Add(SplitterIPReviewE4, 0, wxEXPAND | wxALL, 5);

	Btn_IPreviewE4 = new wxButton(WP_Emotion4Panel, wxID_BTNIPREVIEWE4, _("Náhled \"I\" GFX"), wxDefaultPosition, wxDefaultSize, 0);
	HB_PhonemeISizerE4->Add(Btn_IPreviewE4, 0, wxALL, 5);


	VB_SelectionSizerE4->Add(HB_PhonemeISizerE4, 1, wxEXPAND, 5);

	SplitterIOE4 = new wxStaticLine(WP_Emotion4Panel, wxID_SPLITTERIOE4, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_SelectionSizerE4->Add(SplitterIOE4, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_PhonemeOSizerE4;
	HB_PhonemeOSizerE4 = new wxBoxSizer(wxHORIZONTAL);

	Txt_PhonemeOE4 = new wxStaticText(WP_Emotion4Panel, wxID_TXTPHONEMEOE4, _("Hláska O (kulatý):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_PhonemeOE4->Wrap(-1);
	HB_PhonemeOSizerE4->Add(Txt_PhonemeOE4, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_POGFXSelectionE4 = new wxSpinCtrl(WP_Emotion4Panel, wxID_SPNCTRLPOGFXSELECTIONE4, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_PhonemeOSizerE4->Add(SpnCtrl_POGFXSelectionE4, 1, wxALL, 5);

	SplitterOPReviewE4 = new wxStaticLine(WP_Emotion4Panel, wxID_SPLITTEROPREVEIWE4, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL | wxLI_VERTICAL);
	HB_PhonemeOSizerE4->Add(SplitterOPReviewE4, 0, wxEXPAND | wxALL, 5);

	Btn_OPreviewE4 = new wxButton(WP_Emotion4Panel, wxID_BTNOPREVIEWE4, _("Náhled \"O\" GFX"), wxDefaultPosition, wxDefaultSize, 0);
	HB_PhonemeOSizerE4->Add(Btn_OPreviewE4, 0, wxALL, 5);


	VB_SelectionSizerE4->Add(HB_PhonemeOSizerE4, 1, wxEXPAND, 5);


	VB_PanelSizerE4->Add(VB_SelectionSizerE4, 0, wxEXPAND, 5);


	WP_Emotion4Panel->SetSizer(VB_PanelSizerE4);
	WP_Emotion4Panel->Layout();
	VB_PanelSizerE4->Fit(WP_Emotion4Panel);
	NB_Emotions->AddPage(WP_Emotion4Panel, _("a page"), false);
	WP_Emotion5Panel = new wxPanel(NB_Emotions, wxID_WPEMOTION5PANEL, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_PanelSizerE5;
	VB_PanelSizerE5 = new wxBoxSizer(wxVERTICAL);

	wxBoxSizer* VB_ControlsSizerE5;
	VB_ControlsSizerE5 = new wxBoxSizer(wxVERTICAL);

	wxBoxSizer* HB_TitleSizerE5;
	HB_TitleSizerE5 = new wxBoxSizer(wxHORIZONTAL);

	Txt_GFXSelectionE5 = new wxStaticText(WP_Emotion5Panel, wxID_TXTGFXSELECTIONE5, _("Výběr ID emoce v GFX"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_GFXSelectionE5->Wrap(-1);
	HB_TitleSizerE5->Add(Txt_GFXSelectionE5, 1, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SplitterTitleNoEmotionE5 = new wxStaticLine(WP_Emotion5Panel, wxID_SPLITTERTITLENOEMOTIONE5, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_TitleSizerE5->Add(SplitterTitleNoEmotionE5, 0, wxEXPAND | wxALL, 5);

	ChcB_NoEmotionE5 = new wxCheckBox(WP_Emotion5Panel, wxID_CHCBNOEMOTIONE5, _("Žádná emoce"), wxDefaultPosition, wxDefaultSize, wxALIGN_RIGHT);
	HB_TitleSizerE5->Add(ChcB_NoEmotionE5, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);


	VB_ControlsSizerE5->Add(HB_TitleSizerE5, 1, wxEXPAND, 5);

	SplitterTitleEditE5 = new wxStaticLine(WP_Emotion5Panel, wxID_SPLITTERTITLEEDITE5, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_ControlsSizerE5->Add(SplitterTitleEditE5, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_PhonemePSizerE5;
	HB_PhonemePSizerE5 = new wxBoxSizer(wxHORIZONTAL);

	Txt_PhonemePE5 = new wxStaticText(WP_Emotion5Panel, wxID_TXTPHONEMEPE5, _("Hláska P (zavřený):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_PhonemePE5->Wrap(-1);
	HB_PhonemePSizerE5->Add(Txt_PhonemePE5, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_PPGFXSelectionE5 = new wxSpinCtrl(WP_Emotion5Panel, wxID_SPNCTRLPPGFXSELECTIONE5, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_PhonemePSizerE5->Add(SpnCtrl_PPGFXSelectionE5, 1, wxALL, 5);

	SplitterPPReviewE5 = new wxStaticLine(WP_Emotion5Panel, wxID_SPLITTERPPREVIEWE5, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_PhonemePSizerE5->Add(SplitterPPReviewE5, 0, wxEXPAND | wxALL, 5);

	Btn_PPreviewE5 = new wxButton(WP_Emotion5Panel, wxID_BTNPPREVIEWE5, _("Náhled \"P\" GFX"), wxDefaultPosition, wxDefaultSize, 0);
	HB_PhonemePSizerE5->Add(Btn_PPreviewE5, 0, wxALL, 5);


	VB_ControlsSizerE5->Add(HB_PhonemePSizerE5, 1, wxEXPAND, 5);

	SplitterPME5 = new wxStaticLine(WP_Emotion5Panel, wxID_SPLITTERPME5, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_ControlsSizerE5->Add(SplitterPME5, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_PhonemeMSizerE5;
	HB_PhonemeMSizerE5 = new wxBoxSizer(wxHORIZONTAL);

	Txt_PhonemeME5 = new wxStaticText(WP_Emotion5Panel, wxID_TXTPHONEMEME5, _("Hláska M (lehce otevřený):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_PhonemeME5->Wrap(-1);
	HB_PhonemeMSizerE5->Add(Txt_PhonemeME5, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_PMGFXSelectionE5 = new wxSpinCtrl(WP_Emotion5Panel, wxID_SPNCTRLPMGFXSELECTIONE5, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_PhonemeMSizerE5->Add(SpnCtrl_PMGFXSelectionE5, 1, wxALL, 5);

	SplitterMPReviewE5 = new wxStaticLine(WP_Emotion5Panel, wxID_SPLITTERMPREVEIWE5, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_PhonemeMSizerE5->Add(SplitterMPReviewE5, 0, wxEXPAND | wxALL, 5);

	Btn_MPreviewE5 = new wxButton(WP_Emotion5Panel, wxID_BTNMPREVIEWE5, _("Náhled \"M\" GFX"), wxDefaultPosition, wxDefaultSize, 0);
	HB_PhonemeMSizerE5->Add(Btn_MPreviewE5, 0, wxALL, 5);


	VB_ControlsSizerE5->Add(HB_PhonemeMSizerE5, 1, wxEXPAND, 5);

	SplitterMBE5 = new wxStaticLine(WP_Emotion5Panel, wxID_SPLITTERMBE5, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_ControlsSizerE5->Add(SplitterMBE5, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_PhonemeBSizerE5;
	HB_PhonemeBSizerE5 = new wxBoxSizer(wxHORIZONTAL);

	Txt_PhonemeBE5 = new wxStaticText(WP_Emotion5Panel, wxID_TXTPHONEMEBE5, _("Hláska B (středně otevřený):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_PhonemeBE5->Wrap(-1);
	HB_PhonemeBSizerE5->Add(Txt_PhonemeBE5, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_PBGFXSelectionE5 = new wxSpinCtrl(WP_Emotion5Panel, wxID_SPNCTRLPBGFXSELECTIONE5, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_PhonemeBSizerE5->Add(SpnCtrl_PBGFXSelectionE5, 1, wxALL, 5);

	SplitterBPReviewE5 = new wxStaticLine(WP_Emotion5Panel, wxID_SPLITTERBPREVEIWE5, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_PhonemeBSizerE5->Add(SplitterBPReviewE5, 0, wxEXPAND | wxALL, 5);

	Btn_BPreviewE5 = new wxButton(WP_Emotion5Panel, wxID_BTNBPREVIEWE5, _("Náhled \"B\" GFX"), wxDefaultPosition, wxDefaultSize, 0);
	HB_PhonemeBSizerE5->Add(Btn_BPreviewE5, 0, wxALL, 5);


	VB_ControlsSizerE5->Add(HB_PhonemeBSizerE5, 1, wxEXPAND, 5);

	SplitterBAE5 = new wxStaticLine(WP_Emotion5Panel, wxID_SPLITTERBAE5, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_ControlsSizerE5->Add(SplitterBAE5, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_PhonemeASizerE5;
	HB_PhonemeASizerE5 = new wxBoxSizer(wxHORIZONTAL);

	Txt_PhonemeAE5 = new wxStaticText(WP_Emotion5Panel, wxID_TXTPHONEMEAE5, _("Hláska A (otevřený):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_PhonemeAE5->Wrap(-1);
	HB_PhonemeASizerE5->Add(Txt_PhonemeAE5, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_PAGFXSelectionE5 = new wxSpinCtrl(WP_Emotion5Panel, wxID_SPNCTRLPAGFXSELECTIONE5, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_PhonemeASizerE5->Add(SpnCtrl_PAGFXSelectionE5, 1, wxALL, 5);

	SplitterAPReviewE5 = new wxStaticLine(WP_Emotion5Panel, wxID_SPLITTERAPREVEIWE5, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_PhonemeASizerE5->Add(SplitterAPReviewE5, 0, wxEXPAND | wxALL, 5);

	Btn_APreviewE5 = new wxButton(WP_Emotion5Panel, wxID_BTNAPREVIEWE5, _("Náhled \"A\" GFX"), wxDefaultPosition, wxDefaultSize, 0);
	HB_PhonemeASizerE5->Add(Btn_APreviewE5, 0, wxALL, 5);


	VB_ControlsSizerE5->Add(HB_PhonemeASizerE5, 1, wxEXPAND, 5);

	SplitterAEE5 = new wxStaticLine(WP_Emotion5Panel, wxID_SPLITTERPAEE5, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_ControlsSizerE5->Add(SplitterAEE5, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_PhonemeESizerE5;
	HB_PhonemeESizerE5 = new wxBoxSizer(wxHORIZONTAL);

	Txt_PhonemeEE5 = new wxStaticText(WP_Emotion5Panel, wxID_TXTPHONEMEEE5, _("Hláska E (široký):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_PhonemeEE5->Wrap(-1);
	HB_PhonemeESizerE5->Add(Txt_PhonemeEE5, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_PEGFXSelectionE5 = new wxSpinCtrl(WP_Emotion5Panel, wxID_SPNCTRLPEGFXSELECTIONE5, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_PhonemeESizerE5->Add(SpnCtrl_PEGFXSelectionE5, 1, wxALL, 5);

	SplitterEPReviewE5 = new wxStaticLine(WP_Emotion5Panel, wxID_SPLITTEREPREVEIWE5, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_PhonemeESizerE5->Add(SplitterEPReviewE5, 0, wxEXPAND | wxALL, 5);

	Btn_EPreviewE5 = new wxButton(WP_Emotion5Panel, wxID_BTNEPREVIEWE5, _("Náhled \"E\" GFX"), wxDefaultPosition, wxDefaultSize, 0);
	HB_PhonemeESizerE5->Add(Btn_EPreviewE5, 0, wxALL, 5);


	VB_ControlsSizerE5->Add(HB_PhonemeESizerE5, 1, wxEXPAND, 5);

	SplitterEIE5 = new wxStaticLine(WP_Emotion5Panel, wxID_SPLITTEREIE5, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_ControlsSizerE5->Add(SplitterEIE5, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_PhonemeISizerE5;
	HB_PhonemeISizerE5 = new wxBoxSizer(wxHORIZONTAL);

	Txt_PhonemeIE5 = new wxStaticText(WP_Emotion5Panel, wxID_TXTPHONEMEIE5, _("Hláska I (úzký):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_PhonemeIE5->Wrap(-1);
	HB_PhonemeISizerE5->Add(Txt_PhonemeIE5, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_PIGFXSelectionE5 = new wxSpinCtrl(WP_Emotion5Panel, wxID_SPNCTRLPIGFXSELECTIONE5, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_PhonemeISizerE5->Add(SpnCtrl_PIGFXSelectionE5, 1, wxALL, 5);

	SplitterIPReviewE5 = new wxStaticLine(WP_Emotion5Panel, wxID_SPLITTERIPREVEIWE5, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_PhonemeISizerE5->Add(SplitterIPReviewE5, 0, wxEXPAND | wxALL, 5);

	Btn_IPreviewE5 = new wxButton(WP_Emotion5Panel, wxID_BTNIPREVIEWE5, _("Náhled \"I\" GFX"), wxDefaultPosition, wxDefaultSize, 0);
	HB_PhonemeISizerE5->Add(Btn_IPreviewE5, 0, wxALL, 5);


	VB_ControlsSizerE5->Add(HB_PhonemeISizerE5, 1, wxEXPAND, 5);

	SplitterIOE5 = new wxStaticLine(WP_Emotion5Panel, wxID_SPLITTERIOE5, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_ControlsSizerE5->Add(SplitterIOE5, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_PhonemeOSizerE5;
	HB_PhonemeOSizerE5 = new wxBoxSizer(wxHORIZONTAL);

	Txt_PhonemeOE5 = new wxStaticText(WP_Emotion5Panel, wxID_TXTPHONEMEOE5, _("Hláska O (kulatý):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_PhonemeOE5->Wrap(-1);
	HB_PhonemeOSizerE5->Add(Txt_PhonemeOE5, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_POGFXSelectionE5 = new wxSpinCtrl(WP_Emotion5Panel, wxID_SPNCTRLPOGFXSELECTIONE5, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_PhonemeOSizerE5->Add(SpnCtrl_POGFXSelectionE5, 1, wxALL, 5);

	SplitterOPReviewE5 = new wxStaticLine(WP_Emotion5Panel, wxID_SPLITTEROPREVEIWE5, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL | wxLI_VERTICAL);
	HB_PhonemeOSizerE5->Add(SplitterOPReviewE5, 0, wxEXPAND | wxALL, 5);

	Btn_OPreviewE5 = new wxButton(WP_Emotion5Panel, wxID_BTNOPREVIEWE5, _("Náhled \"O\" GFX"), wxDefaultPosition, wxDefaultSize, 0);
	HB_PhonemeOSizerE5->Add(Btn_OPreviewE5, 0, wxALL, 5);


	VB_ControlsSizerE5->Add(HB_PhonemeOSizerE5, 1, wxEXPAND, 5);


	VB_PanelSizerE5->Add(VB_ControlsSizerE5, 0, wxEXPAND, 5);


	WP_Emotion5Panel->SetSizer(VB_PanelSizerE5);
	WP_Emotion5Panel->Layout();
	VB_PanelSizerE5->Fit(WP_Emotion5Panel);
	NB_Emotions->AddPage(WP_Emotion5Panel, _("a page"), false);

	VSB_EmotionSizer->Add(NB_Emotions, 1, wxEXPAND | wxALL, 5);


	VB_MainPanelSizer->Add(VSB_EmotionSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_OthersSizer;
	VSB_OthersSizer = new wxStaticBoxSizer(new wxStaticBox(WP_MainPanel, wxID_VSBOTHERSSIZER, _("Ostatní")), wxVERTICAL);

	wxBoxSizer* HB_FillGradualltySizer;
	HB_FillGradualltySizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_FillGradually = new wxStaticText(VSB_OthersSizer->GetStaticBox(), wxID_TXTFILLGRADUALLY, _("Vyplnit postupně (1, 2, 3...):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_FillGradually->Wrap(-1);
	HB_FillGradualltySizer->Add(Txt_FillGradually, 1, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	Btn_FillGradually = new wxButton(VSB_OthersSizer->GetStaticBox(), wxID_BTNFILLGRADUALLY, _("Vyplnit"), wxDefaultPosition, wxDefaultSize, 0);
	HB_FillGradualltySizer->Add(Btn_FillGradually, 0, wxALL, 5);


	VSB_OthersSizer->Add(HB_FillGradualltySizer, 1, wxEXPAND, 5);

	SplitterFillCopy = new wxStaticLine(VSB_OthersSizer->GetStaticBox(), wxID_SPLITTERFILLCOPY, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_OthersSizer->Add(SplitterFillCopy, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_CopyFromNormalSizer;
	HB_CopyFromNormalSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_CopyFromNormal = new wxStaticText(VSB_OthersSizer->GetStaticBox(), wxID_TXTCOPYFROMNORMAL, _("Kopírovat z Normální emoce:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_CopyFromNormal->Wrap(-1);
	HB_CopyFromNormalSizer->Add(Txt_CopyFromNormal, 1, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	Btn_Copy = new wxButton(VSB_OthersSizer->GetStaticBox(), wxID_BTNCOPY, _("Kopírovat"), wxDefaultPosition, wxDefaultSize, 0);
	HB_CopyFromNormalSizer->Add(Btn_Copy, 0, wxALL, 5);


	VSB_OthersSizer->Add(HB_CopyFromNormalSizer, 1, wxEXPAND, 5);


	VB_MainPanelSizer->Add(VSB_OthersSizer, 0, wxEXPAND, 5);

	wxBoxSizer* HB_Controls;
	HB_Controls = new wxBoxSizer(wxHORIZONTAL);


	HB_Controls->Add(0, 0, 1, wxEXPAND, 5);

	Btn_Edit = new wxButton(WP_MainPanel, wxID_BTNEDIT, _("Upravit"), wxDefaultPosition, wxDefaultSize, 0);
	HB_Controls->Add(Btn_Edit, 0, wxALL, 5);

	SplitterEditClose = new wxStaticLine(WP_MainPanel, wxID_SPLITTEREDITCLOSE, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_Controls->Add(SplitterEditClose, 0, wxEXPAND | wxALL, 5);

	Btn_Close = new wxButton(WP_MainPanel, wxID_CANCEL, _("Zavřít"), wxDefaultPosition, wxDefaultSize, 0);
	HB_Controls->Add(Btn_Close, 0, wxALL, 5);


	HB_Controls->Add(0, 0, 1, wxEXPAND, 5);


	VB_MainPanelSizer->Add(HB_Controls, 0, wxEXPAND, 5);


	WP_MainPanel->SetSizer(VB_MainPanelSizer);
	WP_MainPanel->Layout();
	VB_MainPanelSizer->Fit(WP_MainPanel);
	VB_MainSizerasd->Add(WP_MainPanel, 1, wxEXPAND | wxALL, 5);


	this->SetSizer(VB_MainSizerasd);
	this->Layout();

	this->Centre(wxBOTH);
}

DG_AddEditDef::~DG_AddEditDef()
{}
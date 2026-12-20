#include "DG_AddFtiFont.h"

///////////////////////////////////////////////////////////////////////////

DG_AddFtiFont::DG_AddFtiFont(wxWindow* parent, wxWindowID id, const wxString& title, const wxPoint& pos, const wxSize& size, long style) : wxDialog(parent, id, title, pos, size, style)
{
	this->SetSizeHints(wxSize(340, 470), wxDefaultSize);

	wxBoxSizer* VB_MainSizer;
	VB_MainSizer = new wxBoxSizer(wxVERTICAL);

	WP_MainPanel = new wxPanel(this, wxID_WPMAINPANEL, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_MainPanelSizer;
	VB_MainPanelSizer = new wxBoxSizer(wxVERTICAL);

	wxStaticBoxSizer* VSB_AutoSelectSizer;
	VSB_AutoSelectSizer = new wxStaticBoxSizer(new wxStaticBox(WP_MainPanel, wxID_VSBAUTOSELECTSIZER, _("Automatický výběr")), wxVERTICAL);

	FntP_AutoFontPicker = new wxFontPickerCtrl(VSB_AutoSelectSizer->GetStaticBox(), wxID_FNTPAUTOFONTPICKER, wxFont(10, wxFONTFAMILY_SWISS, wxFONTSTYLE_NORMAL, wxFONTWEIGHT_NORMAL, false, wxT("Tahoma")), wxDefaultPosition, wxDefaultSize, wxFNTP_DEFAULT_STYLE | wxFNTP_USEFONT_FOR_LABEL);
	FntP_AutoFontPicker->SetMaxPointSize(100);
	VSB_AutoSelectSizer->Add(FntP_AutoFontPicker, 1, wxALL | wxEXPAND, 5);


	VB_MainPanelSizer->Add(VSB_AutoSelectSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_FontSizer;
	VSB_FontSizer = new wxStaticBoxSizer(new wxStaticBox(WP_MainPanel, wxID_VSBFONTSIZER, _("Font")), wxVERTICAL);

	wxBoxSizer* HB_FontIdSizer;
	HB_FontIdSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_FontId = new wxStaticText(VSB_FontSizer->GetStaticBox(), wxID_TXTFONTID, _("ID fontu:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_FontId->Wrap(-1);
	HB_FontIdSizer->Add(Txt_FontId, 1, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_FontId = new wxSpinCtrl(VSB_FontSizer->GetStaticBox(), wxID_SPNCTRLFONTID, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_FontIdSizer->Add(SpnCtrl_FontId, 1, wxALL | wxALIGN_CENTER_VERTICAL, 5);


	VSB_FontSizer->Add(HB_FontIdSizer, 0, wxEXPAND, 5);

	SplitterFontIdCharset = new wxStaticLine(VSB_FontSizer->GetStaticBox(), wxID_SPLITTERFONTIDCHARSET, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_FontSizer->Add(SplitterFontIdCharset, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_CharSetSizer;
	HB_CharSetSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_CharSetTitle = new wxStaticText(VSB_FontSizer->GetStaticBox(), wxID_TXTCHARSETTITLE, _("Znaková sada:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_CharSetTitle->Wrap(-1);
	HB_CharSetSizer->Add(Txt_CharSetTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxArrayString ChC_CharSetChoices;
	ChC_CharSet = new wxChoice(VSB_FontSizer->GetStaticBox(), wxID_CHCCHARSET, wxDefaultPosition, wxDefaultSize, ChC_CharSetChoices, 0);
	ChC_CharSet->SetSelection(0);
	HB_CharSetSizer->Add(ChC_CharSet, 1, wxALL | wxALIGN_CENTER_VERTICAL, 5);


	VSB_FontSizer->Add(HB_CharSetSizer, 0, wxEXPAND, 5);

	SplitterCharSetFontName = new wxStaticLine(VSB_FontSizer->GetStaticBox(), wxID_SPLITTERCHARSETFONTNAME, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_FontSizer->Add(SplitterCharSetFontName, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_FontNameSizer;
	HB_FontNameSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_FontName = new wxStaticText(VSB_FontSizer->GetStaticBox(), wxID_TXTFONTNAME, _("Název fontu:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_FontName->Wrap(-1);
	HB_FontNameSizer->Add(Txt_FontName, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	TxtCtrl_FontName = new wxTextCtrl(VSB_FontSizer->GetStaticBox(), wxID_TXTCTRLFONTNAME, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER | wxTE_RICH | wxTE_RICH2);
	HB_FontNameSizer->Add(TxtCtrl_FontName, 1, wxALL | wxALIGN_CENTER_VERTICAL, 5);


	VSB_FontSizer->Add(HB_FontNameSizer, 0, wxEXPAND, 5);

	SplitterFontNameHeight = new wxStaticLine(VSB_FontSizer->GetStaticBox(), wxID_SPLITTERFONTNAMEHEIGHT, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_FontSizer->Add(SplitterFontNameHeight, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_FontHeightSizer;
	HB_FontHeightSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_FontHeight = new wxStaticText(VSB_FontSizer->GetStaticBox(), wxID_TXTFONTHEIGHT, _("Výška fontu:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_FontHeight->Wrap(-1);
	HB_FontHeightSizer->Add(Txt_FontHeight, 1, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_FontHeight = new wxSpinCtrl(VSB_FontSizer->GetStaticBox(), wxID_SPNCTRLFONTHEIGHT, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_FontHeightSizer->Add(SpnCtrl_FontHeight, 1, wxALL | wxALIGN_CENTER_VERTICAL, 5);


	VSB_FontSizer->Add(HB_FontHeightSizer, 0, wxEXPAND, 5);

	SplitterFontHeightWidth = new wxStaticLine(VSB_FontSizer->GetStaticBox(), wxID_SPLITTERFONTHEIGHTWIDTH, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_FontSizer->Add(SplitterFontHeightWidth, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_FontWidthSizer;
	HB_FontWidthSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_FontWidth = new wxStaticText(VSB_FontSizer->GetStaticBox(), wxID_TXTFONTWIDTH, _("Šířka fontu:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_FontWidth->Wrap(-1);
	HB_FontWidthSizer->Add(Txt_FontWidth, 1, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_FontWidth = new wxSpinCtrl(VSB_FontSizer->GetStaticBox(), wxID_SPNCTRLFONTWIDTH, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_FontWidthSizer->Add(SpnCtrl_FontWidth, 1, wxALL | wxALIGN_CENTER_VERTICAL, 5);


	VSB_FontSizer->Add(HB_FontWidthSizer, 0, wxEXPAND, 5);

	SplitterFontWidthThickness = new wxStaticLine(VSB_FontSizer->GetStaticBox(), wxID_SPLITTERFONTWIDTHTHICKNESS, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_FontSizer->Add(SplitterFontWidthThickness, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_FontThicknessSizer;
	HB_FontThicknessSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_FontThickness = new wxStaticText(VSB_FontSizer->GetStaticBox(), wxID_TXTFONTTHICKNESS, _("Tučnost fontu:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_FontThickness->Wrap(-1);
	HB_FontThicknessSizer->Add(Txt_FontThickness, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxArrayString ChC_FontThicknessChoices;
	ChC_FontThickness = new wxChoice(VSB_FontSizer->GetStaticBox(), wxID_CHCFONTTHICKNESS, wxDefaultPosition, wxDefaultSize, ChC_FontThicknessChoices, 0);
	ChC_FontThickness->SetSelection(0);
	HB_FontThicknessSizer->Add(ChC_FontThickness, 1, wxALL | wxALIGN_CENTER_VERTICAL, 5);


	VSB_FontSizer->Add(HB_FontThicknessSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* HSB_FontStyleSizer;
	HSB_FontStyleSizer = new wxStaticBoxSizer(new wxStaticBox(VSB_FontSizer->GetStaticBox(), wxID_HSBFONTSTYLESIZER, _("Styl")), wxHORIZONTAL);


	HSB_FontStyleSizer->Add(0, 0, 1, wxEXPAND, 5);

	Txt_Italic = new wxStaticText(HSB_FontStyleSizer->GetStaticBox(), wxID_TXTITALIC, _("Kurzíva:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_Italic->Wrap(-1);
	HSB_FontStyleSizer->Add(Txt_Italic, 0, wxALL, 5);

	ChcB_Italic = new wxCheckBox(HSB_FontStyleSizer->GetStaticBox(), wxID_CHCBITALIC, wxEmptyString, wxDefaultPosition, wxDefaultSize, 0);
	HSB_FontStyleSizer->Add(ChcB_Italic, 0, wxALL, 5);

	SplitterItalicUnderline = new wxStaticLine(HSB_FontStyleSizer->GetStaticBox(), wxID_SPLITTERITALICUNDERLINE, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HSB_FontStyleSizer->Add(SplitterItalicUnderline, 0, wxEXPAND | wxALL, 5);

	Txt_Underline = new wxStaticText(HSB_FontStyleSizer->GetStaticBox(), wxID_TXTUNDERLINE, _("Podtržené:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_Underline->Wrap(-1);
	HSB_FontStyleSizer->Add(Txt_Underline, 0, wxALL, 5);

	ChcB_Underline = new wxCheckBox(HSB_FontStyleSizer->GetStaticBox(), wxID_CHCBUNDERLINE, wxEmptyString, wxDefaultPosition, wxDefaultSize, 0);
	HSB_FontStyleSizer->Add(ChcB_Underline, 0, wxALL, 5);

	SplitterUnderlineCross = new wxStaticLine(HSB_FontStyleSizer->GetStaticBox(), wxID_SPLITTERUNDERLINECROSS, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HSB_FontStyleSizer->Add(SplitterUnderlineCross, 0, wxEXPAND | wxALL, 5);

	Txt_Cross = new wxStaticText(HSB_FontStyleSizer->GetStaticBox(), wxID_TXTCROSS, _("Přeškrtnuté:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_Cross->Wrap(-1);
	HSB_FontStyleSizer->Add(Txt_Cross, 0, wxALL, 5);

	ChcB_Cross = new wxCheckBox(HSB_FontStyleSizer->GetStaticBox(), wxID_CHCBCROSS, wxEmptyString, wxDefaultPosition, wxDefaultSize, 0);
	HSB_FontStyleSizer->Add(ChcB_Cross, 0, wxALL, 5);


	HSB_FontStyleSizer->Add(0, 0, 1, wxEXPAND, 5);


	VSB_FontSizer->Add(HSB_FontStyleSizer, 0, wxEXPAND, 5);


	VB_MainPanelSizer->Add(VSB_FontSizer, 1, wxEXPAND, 5);

	wxBoxSizer* HB_Controls;
	HB_Controls = new wxBoxSizer(wxHORIZONTAL);


	HB_Controls->Add(0, 0, 1, wxEXPAND, 5);

	Btn_Create = new wxButton(WP_MainPanel, wxID_BTNCREATE, _("Vytvořit"), wxDefaultPosition, wxDefaultSize, 0);
	HB_Controls->Add(Btn_Create, 0, wxALL, 5);

	SplitterCreateClose = new wxStaticLine(WP_MainPanel, wxID_SPLITTERCREATECLOSE, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_Controls->Add(SplitterCreateClose, 0, wxEXPAND | wxALL, 5);

	Btn_Close = new wxButton(WP_MainPanel, wxID_CANCEL, _("Zrušit"), wxDefaultPosition, wxDefaultSize, 0);
	HB_Controls->Add(Btn_Close, 0, wxALL, 5);


	HB_Controls->Add(0, 0, 1, wxEXPAND, 5);


	VB_MainPanelSizer->Add(HB_Controls, 0, wxEXPAND, 5);


	WP_MainPanel->SetSizer(VB_MainPanelSizer);
	WP_MainPanel->Layout();
	VB_MainPanelSizer->Fit(WP_MainPanel);
	VB_MainSizer->Add(WP_MainPanel, 1, wxEXPAND | wxALL, 5);


	this->SetSizer(VB_MainSizer);
	this->Layout();

	this->Centre(wxBOTH);
}

DG_AddFtiFont::~DG_AddFtiFont()
{}
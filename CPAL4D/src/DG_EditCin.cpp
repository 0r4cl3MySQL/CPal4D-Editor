#include "DG_EditCin.h"

///////////////////////////////////////////////////////////////////////////

DG_EditCin::DG_EditCin(wxWindow* parent, wxWindowID id, const wxString& title, const wxPoint& pos, const wxSize& size, long style) : wxDialog(parent, id, title, pos, size, style)
{
	this->SetSizeHints(wxSize(260, 700), wxDefaultSize);

	wxBoxSizer* VB_MainSizer;
	VB_MainSizer = new wxBoxSizer(wxVERTICAL);

	WP_MainPanel = new wxPanel(this, wxID_WPMAINPANEL, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_MainPanelSizer;
	VB_MainPanelSizer = new wxBoxSizer(wxVERTICAL);

	wxStaticBoxSizer* VSB_RegisterSizer;
	VSB_RegisterSizer = new wxStaticBoxSizer(new wxStaticBox(WP_MainPanel, wxID_VSBREGISTERSIZER, _("Registr")), wxVERTICAL);

	wxBoxSizer* HB_RegisterSizer;
	HB_RegisterSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_RegKeyTitle = new wxStaticText(VSB_RegisterSizer->GetStaticBox(), wxID_TXTREGKEYTITLE, _("Klíč registru (reg):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_RegKeyTitle->Wrap(-1);
	HB_RegisterSizer->Add(Txt_RegKeyTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	TxtCtrl_RegKey = new wxTextCtrl(VSB_RegisterSizer->GetStaticBox(), wxID_TXTCTRLREGKEY, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER | wxTE_RICH | wxTE_RICH2);
	HB_RegisterSizer->Add(TxtCtrl_RegKey, 1, wxALL, 5);


	VSB_RegisterSizer->Add(HB_RegisterSizer, 1, wxEXPAND, 5);


	VB_MainPanelSizer->Add(VSB_RegisterSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_NameSizer;
	VSB_NameSizer = new wxStaticBoxSizer(new wxStaticBox(WP_MainPanel, wxID_VSBNAMESIZER, _("Název")), wxVERTICAL);

	wxBoxSizer* HB_GameNameSizer;
	HB_GameNameSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_GameNameTitle = new wxStaticText(VSB_NameSizer->GetStaticBox(), wxID_TXTGAMENAMETITLE, _("Název hry:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_GameNameTitle->Wrap(-1);
	HB_GameNameSizer->Add(Txt_GameNameTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	m_textCtrl8 = new wxTextCtrl(VSB_NameSizer->GetStaticBox(), wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER | wxTE_RICH | wxTE_RICH2);
	HB_GameNameSizer->Add(m_textCtrl8, 1, wxALL, 5);


	VSB_NameSizer->Add(HB_GameNameSizer, 0, wxEXPAND, 5);

	SplitterGameWindowName = new wxStaticLine(VSB_NameSizer->GetStaticBox(), wxID_SPLITTERGAMEWINDOWNAME, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_NameSizer->Add(SplitterGameWindowName, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_WindowNameSizer;
	HB_WindowNameSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_WindowNameTitle = new wxStaticText(VSB_NameSizer->GetStaticBox(), wxID_TXTWINDOWNAMETITLE, _("Název okna:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_WindowNameTitle->Wrap(-1);
	HB_WindowNameSizer->Add(Txt_WindowNameTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	m_textCtrl9 = new wxTextCtrl(VSB_NameSizer->GetStaticBox(), wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER | wxTE_RICH | wxTE_RICH2);
	HB_WindowNameSizer->Add(m_textCtrl9, 1, wxALL, 5);


	VSB_NameSizer->Add(HB_WindowNameSizer, 0, wxEXPAND, 5);


	VB_MainPanelSizer->Add(VSB_NameSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_ResolutionSizer;
	VSB_ResolutionSizer = new wxStaticBoxSizer(new wxStaticBox(WP_MainPanel, wxID_VSBRESOLUTIONSIZER, _("Rozlišení")), wxVERTICAL);

	wxBoxSizer* HB_ResWidthSizer;
	HB_ResWidthSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_WindowWidthTitle = new wxStaticText(VSB_ResolutionSizer->GetStaticBox(), wxID_TXTWINDOWWIDTHTITLE, _("Šířka okna (px):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_WindowWidthTitle->Wrap(-1);
	HB_ResWidthSizer->Add(Txt_WindowWidthTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_WindowWidth = new wxSpinCtrl(VSB_ResolutionSizer->GetStaticBox(), wxID_SPNCTRLWINDOWWIDTH, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 320, 15360, 800);
	HB_ResWidthSizer->Add(SpnCtrl_WindowWidth, 1, wxALL, 5);


	VSB_ResolutionSizer->Add(HB_ResWidthSizer, 1, wxEXPAND, 5);

	SplitterResolution = new wxStaticLine(VSB_ResolutionSizer->GetStaticBox(), wxID_SPLITTERRESOLUTION, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_ResolutionSizer->Add(SplitterResolution, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_ResHeightTitle;
	HB_ResHeightTitle = new wxBoxSizer(wxHORIZONTAL);

	Txt_WindowHeightTitle = new wxStaticText(VSB_ResolutionSizer->GetStaticBox(), wxID_TXTWINDOWHEIGHTTITLE, _("Výška okna (px):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_WindowHeightTitle->Wrap(-1);
	HB_ResHeightTitle->Add(Txt_WindowHeightTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_WindowHeight = new wxSpinCtrl(VSB_ResolutionSizer->GetStaticBox(), wxID_SPNCTRLWINDOWHEIGHT, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 240, 8640, 600);
	HB_ResHeightTitle->Add(SpnCtrl_WindowHeight, 1, wxALL, 5);


	VSB_ResolutionSizer->Add(HB_ResHeightTitle, 1, wxEXPAND, 5);


	VB_MainPanelSizer->Add(VSB_ResolutionSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_ColorsSizer;
	VSB_ColorsSizer = new wxStaticBoxSizer(new wxStaticBox(WP_MainPanel, wxID_VSBCOLORSSIZER, _("Barvy")), wxVERTICAL);

	wxBoxSizer* HB_ColorDepthSizer;
	HB_ColorDepthSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_ColorDepthTitle = new wxStaticText(VSB_ColorsSizer->GetStaticBox(), wxID_TXTCOLORDEPTHTITLE, _("Barevná hloubka (bitů):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ColorDepthTitle->Wrap(-1);
	HB_ColorDepthSizer->Add(Txt_ColorDepthTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_ColorDepth = new wxSpinCtrl(VSB_ColorsSizer->GetStaticBox(), wxID_SPNCTRLCOLORDEPTH, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 8, 32, 8);
	HB_ColorDepthSizer->Add(SpnCtrl_ColorDepth, 1, wxALL, 5);


	VSB_ColorsSizer->Add(HB_ColorDepthSizer, 1, wxEXPAND, 5);


	VB_MainPanelSizer->Add(VSB_ColorsSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_AudioSizer;
	VSB_AudioSizer = new wxStaticBoxSizer(new wxStaticBox(WP_MainPanel, wxID_VSBAUDIOSIZER, _("Audio")), wxVERTICAL);

	wxBoxSizer* HB_AudioChannelsSizer;
	HB_AudioChannelsSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_AudioChannelsTitle = new wxStaticText(VSB_AudioSizer->GetStaticBox(), wxID_TXTAUDIOCHANNELSTITLE, _("Audio kanály:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_AudioChannelsTitle->Wrap(-1);
	HB_AudioChannelsSizer->Add(Txt_AudioChannelsTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_AudioChannels = new wxSpinCtrl(VSB_AudioSizer->GetStaticBox(), wxID_SPNCTRLAUDIOCHANNELS, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 1, 2, 2);
	HB_AudioChannelsSizer->Add(SpnCtrl_AudioChannels, 1, wxALL, 5);


	VSB_AudioSizer->Add(HB_AudioChannelsSizer, 1, wxEXPAND, 5);

	wxBoxSizer* HB_AudioSampleRateSizer;
	HB_AudioSampleRateSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_AudioSampleTitle = new wxStaticText(VSB_AudioSizer->GetStaticBox(), wxID_TXTAUDIOSAMPLETITLE, _("Audio frekvence (Hz):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_AudioSampleTitle->Wrap(-1);
	HB_AudioSampleRateSizer->Add(Txt_AudioSampleTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_AudioFreqTitle = new wxSpinCtrl(VSB_AudioSizer->GetStaticBox(), wxID_SPNCTRLAUDIOFREQTITLE, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 8000, 192000, 44100);
	HB_AudioSampleRateSizer->Add(SpnCtrl_AudioFreqTitle, 1, wxALL, 5);


	VSB_AudioSizer->Add(HB_AudioSampleRateSizer, 1, wxEXPAND, 5);

	wxBoxSizer* HB_AudioBitsSizer;
	HB_AudioBitsSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_AudioBitsTitle = new wxStaticText(VSB_AudioSizer->GetStaticBox(), wxID_TXTAUDIOBITSTITLE, _("Audio bity:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_AudioBitsTitle->Wrap(-1);
	HB_AudioBitsSizer->Add(Txt_AudioBitsTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_AudioBits = new wxSpinCtrl(VSB_AudioSizer->GetStaticBox(), wxID_SPNCTRLAUDIOBITS, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 8, 32, 16);
	HB_AudioBitsSizer->Add(SpnCtrl_AudioBits, 1, wxALL, 5);


	VSB_AudioSizer->Add(HB_AudioBitsSizer, 1, wxEXPAND, 5);


	VB_MainPanelSizer->Add(VSB_AudioSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* sbSizer55;
	sbSizer55 = new wxStaticBoxSizer(new wxStaticBox(WP_MainPanel, wxID_ANY, _("Globální závislosti")), wxVERTICAL);

	LstBx_GlobalBinds = new wxListBox(sbSizer55->GetStaticBox(), wxID_LSTBXGLOBALBINDS, wxDefaultPosition, wxDefaultSize, 0, NULL, wxLB_ALWAYS_SB | wxLB_HSCROLL);
	sbSizer55->Add(LstBx_GlobalBinds, 1, wxALL | wxEXPAND, 5);

	wxBoxSizer* HB_GlobalBindControls;
	HB_GlobalBindControls = new wxBoxSizer(wxHORIZONTAL);


	HB_GlobalBindControls->Add(0, 0, 1, wxEXPAND, 5);

	Btn_AddBind = new wxButton(sbSizer55->GetStaticBox(), wxID_BTNADDBIND, _("Přidat"), wxDefaultPosition, wxDefaultSize, 0);
	HB_GlobalBindControls->Add(Btn_AddBind, 0, wxALL, 5);

	m_staticline136 = new wxStaticLine(sbSizer55->GetStaticBox(), wxID_ANY, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_GlobalBindControls->Add(m_staticline136, 0, wxEXPAND | wxALL, 5);

	Btn_RemoveBind = new wxButton(sbSizer55->GetStaticBox(), wxID_BTNREMOVEBIND, _("Odebrat"), wxDefaultPosition, wxDefaultSize, 0);
	HB_GlobalBindControls->Add(Btn_RemoveBind, 0, wxALL, 5);


	HB_GlobalBindControls->Add(0, 0, 1, wxEXPAND, 5);


	sbSizer55->Add(HB_GlobalBindControls, 0, wxEXPAND, 5);


	VB_MainPanelSizer->Add(sbSizer55, 1, wxEXPAND, 5);

	wxBoxSizer* HB_ControlsSizer;
	HB_ControlsSizer = new wxBoxSizer(wxHORIZONTAL);


	HB_ControlsSizer->Add(0, 0, 1, wxEXPAND, 5);

	Btn_Edit = new wxButton(WP_MainPanel, wxID_BTNEDIT, _("Upravit"), wxDefaultPosition, wxDefaultSize, 0);
	HB_ControlsSizer->Add(Btn_Edit, 0, wxALL, 5);

	SplitterEditCancel = new wxStaticLine(WP_MainPanel, wxID_SPLITTEREDITCANCEL, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_ControlsSizer->Add(SplitterEditCancel, 0, wxEXPAND | wxALL, 5);

	Btn_Cancel = new wxButton(WP_MainPanel, wxID_CANCEL, _("Zrušit"), wxDefaultPosition, wxDefaultSize, 0);
	HB_ControlsSizer->Add(Btn_Cancel, 0, wxALL, 5);


	HB_ControlsSizer->Add(0, 0, 1, wxEXPAND, 5);


	VB_MainPanelSizer->Add(HB_ControlsSizer, 0, wxEXPAND, 5);


	WP_MainPanel->SetSizer(VB_MainPanelSizer);
	WP_MainPanel->Layout();
	VB_MainPanelSizer->Fit(WP_MainPanel);
	VB_MainSizer->Add(WP_MainPanel, 1, wxEXPAND | wxALL, 5);


	this->SetSizer(VB_MainSizer);
	this->Layout();

	this->Centre(wxBOTH);
}

DG_EditCin::~DG_EditCin()
{}
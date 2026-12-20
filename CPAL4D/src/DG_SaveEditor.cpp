#include "DG_SaveEditor.h"

///////////////////////////////////////////////////////////////////////////

DG_SaveEditor::DG_SaveEditor(wxWindow* parent, wxWindowID id, const wxString& title, const wxPoint& pos, const wxSize& size, long style) : wxDialog(parent, id, title, pos, size, style)
{
	this->SetSizeHints(wxDefaultSize, wxDefaultSize);

	wxBoxSizer* VB_MainSizer;
	VB_MainSizer = new wxBoxSizer(wxVERTICAL);

	WP_MainPanel = new wxPanel(this, wxID_WPMAINPANEL, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* HB_MainPanelSizer;
	HB_MainPanelSizer = new wxBoxSizer(wxHORIZONTAL);

	wxBoxSizer* VB_RegTree;
	VB_RegTree = new wxBoxSizer(wxVERTICAL);

	Txt_RegTree = new wxStaticText(WP_MainPanel, wxID_TXTREGTREE, _("Strom v registrech"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_RegTree->Wrap(-1);
	VB_RegTree->Add(Txt_RegTree, 0, wxALL | wxALIGN_CENTER_HORIZONTAL, 5);

	LstB_RegTree = new wxListBox(WP_MainPanel, wxID_LSTBREGTREE, wxDefaultPosition, wxDefaultSize, 0, NULL, wxLB_ALWAYS_SB | wxLB_HSCROLL);
	LstB_RegTree->SetMinSize(wxSize(300, -1));

	VB_RegTree->Add(LstB_RegTree, 1, wxALL | wxEXPAND, 5);


	HB_MainPanelSizer->Add(VB_RegTree, 0, wxEXPAND, 5);

	wxBoxSizer* VB_Tools;
	VB_Tools = new wxBoxSizer(wxVERTICAL);

	Txt_Tools = new wxStaticText(WP_MainPanel, wxID_TXTTOOLS, _("Nástroje"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_Tools->Wrap(-1);
	VB_Tools->Add(Txt_Tools, 0, wxALL | wxALIGN_CENTER_HORIZONTAL, 5);

	SplitterToolsGame = new wxStaticLine(WP_MainPanel, wxID_SPLITTERTOOLSGAME, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_Tools->Add(SplitterToolsGame, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_GameType;
	HB_GameType = new wxBoxSizer(wxHORIZONTAL);

	Txt_GameType = new wxStaticText(WP_MainPanel, wxID_TXTGAMETYPE, _("Typ hry:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_GameType->Wrap(-1);
	HB_GameType->Add(Txt_GameType, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxString ChC_GameTypeChoices[] = { _("CD-Romek"), _("Mini4L - Strašidelný hrad") };
	int ChC_GameTypeNChoices = sizeof(ChC_GameTypeChoices) / sizeof(wxString);
	ChC_GameType = new wxChoice(WP_MainPanel, wxID_CHCGAMETYPE, wxDefaultPosition, wxDefaultSize, ChC_GameTypeNChoices, ChC_GameTypeChoices, 0);
	ChC_GameType->SetSelection(0);
	HB_GameType->Add(ChC_GameType, 1, wxALL, 5);


	VB_Tools->Add(HB_GameType, 0, wxEXPAND, 5);

	SplitterGameProfile = new wxStaticLine(WP_MainPanel, wxID_SPLITTERGAMEPROFILE, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_Tools->Add(SplitterGameProfile, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_Profile;
	HB_Profile = new wxBoxSizer(wxHORIZONTAL);

	Txt_Profile = new wxStaticText(WP_MainPanel, wxID_TXTPROFILE, _("Profil:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_Profile->Wrap(-1);
	HB_Profile->Add(Txt_Profile, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxArrayString ChC_ProfileChoices;
	ChC_Profile = new wxChoice(WP_MainPanel, wxID_CHCPROFILE, wxDefaultPosition, wxDefaultSize, ChC_ProfileChoices, 0);
	ChC_Profile->SetSelection(0);
	HB_Profile->Add(ChC_Profile, 1, wxALL, 5);


	VB_Tools->Add(HB_Profile, 0, wxEXPAND, 5);

	SplitterProfileControls = new wxStaticLine(WP_MainPanel, wxID_SPLITTERPROFILECONTROLS, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_Tools->Add(SplitterProfileControls, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_Controls;
	HB_Controls = new wxBoxSizer(wxHORIZONTAL);

	Btn_BackUp = new wxButton(WP_MainPanel, wxID_BTNBACKUP, _("ZÁLOHOVAT"), wxDefaultPosition, wxDefaultSize, 0);
	HB_Controls->Add(Btn_BackUp, 0, wxALL, 5);

	SplitterBackupConvert = new wxStaticLine(WP_MainPanel, wxID_SPLITTERBACKUPCONVERT, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_Controls->Add(SplitterBackupConvert, 0, wxEXPAND | wxALL, 5);

	Btn_ConvertFormat = new wxButton(WP_MainPanel, wxID_BTNCONVERTFORMAT, _("Převést formát"), wxDefaultPosition, wxDefaultSize, 0);
	HB_Controls->Add(Btn_ConvertFormat, 1, wxALL, 5);

	SplitterConvertReload = new wxStaticLine(WP_MainPanel, wxID_SPLITTERCONVERTRELOAD, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_Controls->Add(SplitterConvertReload, 0, wxEXPAND | wxALL, 5);

	Btn_Reload = new wxButton(WP_MainPanel, wxID_BTNRELOAD, _("Načíst znovu"), wxDefaultPosition, wxDefaultSize, 0);
	HB_Controls->Add(Btn_Reload, 0, wxALL, 5);

	SplitterReloadAddKey = new wxStaticLine(WP_MainPanel, wxID_SPLITTERRELOADADDKEY, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_Controls->Add(SplitterReloadAddKey, 0, wxEXPAND | wxALL, 5);

	Btn_AddKey = new wxButton(WP_MainPanel, wxID_BTNADDKEY, _("Přidat hru/klíč"), wxDefaultPosition, wxDefaultSize, 0);
	HB_Controls->Add(Btn_AddKey, 0, wxALL, 5);


	VB_Tools->Add(HB_Controls, 0, wxEXPAND, 5);

	SplitterControlsReg = new wxStaticLine(WP_MainPanel, wxID_SPLITTERCONTROLSREG, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_Tools->Add(SplitterControlsReg, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_RegPath;
	HB_RegPath = new wxBoxSizer(wxHORIZONTAL);

	Txt_RegPath = new wxStaticText(WP_MainPanel, wxID_TXTREGPATH, _("Cesta v registrech:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_RegPath->Wrap(-1);
	HB_RegPath->Add(Txt_RegPath, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	TxtCtrl_RegPath = new wxTextCtrl(WP_MainPanel, wxID_TXTCTRLREGPATH, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_READONLY | wxTE_RICH | wxTE_RICH2);
	HB_RegPath->Add(TxtCtrl_RegPath, 1, wxALL, 5);


	VB_Tools->Add(HB_RegPath, 0, wxEXPAND, 5);

	SplitterRegCheckSum = new wxStaticLine(WP_MainPanel, wxID_SPLITTERREGCHECKSUM, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_Tools->Add(SplitterRegCheckSum, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_CheckSum;
	HB_CheckSum = new wxBoxSizer(wxHORIZONTAL);

	Txt_CheckSum = new wxStaticText(WP_MainPanel, wxID_TXTCHECKSUM, _("Checksum status:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_CheckSum->Wrap(-1);
	HB_CheckSum->Add(Txt_CheckSum, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	TxtCtrl_CheckSum = new wxTextCtrl(WP_MainPanel, wxID_TXTCTRLCHECKSUM, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_READONLY | wxTE_RICH | wxTE_RICH2);
	HB_CheckSum->Add(TxtCtrl_CheckSum, 1, wxALL, 5);


	VB_Tools->Add(HB_CheckSum, 0, wxEXPAND, 5);

	SplitterCheckSumKey = new wxStaticLine(WP_MainPanel, wxID_SPLITTERCHECKSUMKEY, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_Tools->Add(SplitterCheckSumKey, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* VB_KeyPG;
	VB_KeyPG = new wxBoxSizer(wxVERTICAL);

	PG_Keys = new wxPropertyGrid(WP_MainPanel, wxID_PGKEYS, wxDefaultPosition, wxDefaultSize, wxPG_BOLD_MODIFIED | wxPG_DEFAULT_STYLE | wxPG_SPLITTER_AUTO_CENTER);
	VB_KeyPG->Add(PG_Keys, 1, wxALL | wxEXPAND, 5);


	VB_Tools->Add(VB_KeyPG, 1, wxEXPAND, 5);

	wxBoxSizer* HB_RawHex;
	HB_RawHex = new wxBoxSizer(wxHORIZONTAL);

	Txt_RawHex = new wxStaticText(WP_MainPanel, wxID_TXTRAWHEX, _("RAW Hex hodnota:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_RawHex->Wrap(-1);
	HB_RawHex->Add(Txt_RawHex, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	TxtCtrl_RawHex = new wxTextCtrl(WP_MainPanel, wxID_TXTCTRLRAWHEX, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER | wxTE_RICH | wxTE_RICH2);
	HB_RawHex->Add(TxtCtrl_RawHex, 1, wxALL, 5);


	VB_Tools->Add(HB_RawHex, 0, wxEXPAND, 5);

	SplitterRawSave = new wxStaticLine(WP_MainPanel, wxID_SPLITTERAWSAVE, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_Tools->Add(SplitterRawSave, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_SaveReg;
	HB_SaveReg = new wxBoxSizer(wxHORIZONTAL);


	HB_SaveReg->Add(0, 0, 1, wxEXPAND, 5);

	Btn_SaveReg = new wxButton(WP_MainPanel, wxID_BTNSAVEREG, _("Uložit do registrů"), wxDefaultPosition, wxDefaultSize, 0);
	HB_SaveReg->Add(Btn_SaveReg, 0, wxALL, 5);


	HB_SaveReg->Add(0, 0, 1, wxEXPAND, 5);


	VB_Tools->Add(HB_SaveReg, 0, wxEXPAND, 5);


	HB_MainPanelSizer->Add(VB_Tools, 1, wxEXPAND, 5);


	WP_MainPanel->SetSizer(HB_MainPanelSizer);
	WP_MainPanel->Layout();
	HB_MainPanelSizer->Fit(WP_MainPanel);
	VB_MainSizer->Add(WP_MainPanel, 1, wxEXPAND | wxALL, 5);


	this->SetSizer(VB_MainSizer);
	this->Layout();

	this->Centre(wxBOTH);
}

DG_SaveEditor::~DG_SaveEditor()
{}
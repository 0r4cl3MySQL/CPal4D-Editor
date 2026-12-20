#include "DG_Settings.h"

///////////////////////////////////////////////////////////////////////////

DG_Settings::DG_Settings(wxWindow* parent, wxWindowID id, const wxString& title, const wxPoint& pos, const wxSize& size, long style) : wxDialog(parent, id, title, pos, size, style)
{
	this->SetSizeHints(wxSize(400, 325), wxDefaultSize);

	wxBoxSizer* VB_MainSizer;
	VB_MainSizer = new wxBoxSizer(wxVERTICAL);

	LsB_SettingsList = new wxListbook(this, wxID_LSBSETTINGLIST, wxDefaultPosition, wxDefaultSize, wxLB_DEFAULT);
	WP_SettingsPage1Panel = new wxPanel(LsB_SettingsList, wxID_WPSETTINGSPAGE1PANEL, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_MainPanel1Sizer;
	VB_MainPanel1Sizer = new wxBoxSizer(wxVERTICAL);

	wxStaticBoxSizer* HSB_ThemeSizer;
	HSB_ThemeSizer = new wxStaticBoxSizer(new wxStaticBox(WP_SettingsPage1Panel, wxID_HSBTHEMESIZER, _("Vzhled")), wxVERTICAL);

	wxBoxSizer* HB_AppThemeSizer;
	HB_AppThemeSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_Theme = new wxStaticText(HSB_ThemeSizer->GetStaticBox(), wxID_TXTTHEME, _("Motiv aplikace:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_Theme->Wrap(-1);
	HB_AppThemeSizer->Add(Txt_Theme, 0, wxALL | wxALIGN_CENTER_HORIZONTAL | wxALIGN_CENTER_VERTICAL, 5);

	wxString ChC_ThemeChoices[] = { _("Výchozí"), _("Tmavý"), _("Světlý") };
	int ChC_ThemeNChoices = sizeof(ChC_ThemeChoices) / sizeof(wxString);
	ChC_Theme = new wxChoice(HSB_ThemeSizer->GetStaticBox(), wxID_CHCTHEME, wxDefaultPosition, wxDefaultSize, ChC_ThemeNChoices, ChC_ThemeChoices, 0);
	ChC_Theme->SetSelection(0);
	HB_AppThemeSizer->Add(ChC_Theme, 0, wxALL | wxEXPAND, 5);


	HSB_ThemeSizer->Add(HB_AppThemeSizer, 1, wxEXPAND, 5);

	SplitterAppThemeIconColor = new wxStaticLine(HSB_ThemeSizer->GetStaticBox(), wxID_SPLITTERAPPTHEMEICONCOLOR, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	HSB_ThemeSizer->Add(SplitterAppThemeIconColor, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_IconColorSizer;
	HB_IconColorSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_IconColorTitle = new wxStaticText(HSB_ThemeSizer->GetStaticBox(), wxID_TXTICONCOLORTITLE, _("Barva ikon:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_IconColorTitle->Wrap(-1);
	HB_IconColorSizer->Add(Txt_IconColorTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	ClrP_IconColor = new wxColourPickerCtrl(HSB_ThemeSizer->GetStaticBox(), wxID_CLRPICONCOLOR, wxColour(0, 0, 0), wxDefaultPosition, wxDefaultSize, wxCLRP_DEFAULT_STYLE);
	HB_IconColorSizer->Add(ClrP_IconColor, 0, wxALL, 5);


	HSB_ThemeSizer->Add(HB_IconColorSizer, 1, wxEXPAND, 5);


	VB_MainPanel1Sizer->Add(HSB_ThemeSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_BehaviorSizer;
	VSB_BehaviorSizer = new wxStaticBoxSizer(new wxStaticBox(WP_SettingsPage1Panel, wxID_VSBBEHAVIORSIZER, _("Chování")), wxVERTICAL);

	wxBoxSizer* HB_LastProjectSizer;
	HB_LastProjectSizer = new wxBoxSizer(wxHORIZONTAL);

	TxtLastProjectTitle = new wxStaticText(VSB_BehaviorSizer->GetStaticBox(), wxID_TXTLASTPROJECTTITLE, _("Zapamatovat poslední otevřený projekt:"), wxDefaultPosition, wxDefaultSize, 0);
	TxtLastProjectTitle->Wrap(-1);
	HB_LastProjectSizer->Add(TxtLastProjectTitle, 0, wxALL, 5);

	ChB_LastProject = new wxCheckBox(VSB_BehaviorSizer->GetStaticBox(), wxID_CHBLASTPROJECT, wxEmptyString, wxDefaultPosition, wxDefaultSize, 0);
	HB_LastProjectSizer->Add(ChB_LastProject, 0, wxALL, 5);


	VSB_BehaviorSizer->Add(HB_LastProjectSizer, 0, wxEXPAND, 5);

	SplitterLastProjectAutoSave = new wxStaticLine(VSB_BehaviorSizer->GetStaticBox(), wxID_SPLITTERLASTPROJECTAUTOSAVE, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_BehaviorSizer->Add(SplitterLastProjectAutoSave, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_AutoFillCDRNumber;
	HB_AutoFillCDRNumber = new wxBoxSizer(wxHORIZONTAL);

	Txt_AutoFillCDR = new wxStaticText(VSB_BehaviorSizer->GetStaticBox(), wxID_TXTAUTOFILLCDR, _("Automaticky vyplnit číslo CD-Romku:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_AutoFillCDR->Wrap(-1);
	HB_AutoFillCDRNumber->Add(Txt_AutoFillCDR, 0, wxALL, 5);

	ChB_AutoFillCDR = new wxCheckBox(VSB_BehaviorSizer->GetStaticBox(), wxID_CHBAUTOFILLCDR, wxEmptyString, wxDefaultPosition, wxDefaultSize, 0);
	HB_AutoFillCDRNumber->Add(ChB_AutoFillCDR, 0, wxALL, 5);


	VSB_BehaviorSizer->Add(HB_AutoFillCDRNumber, 1, wxEXPAND, 5);


	VB_MainPanel1Sizer->Add(VSB_BehaviorSizer, 0, wxEXPAND, 5);


	WP_SettingsPage1Panel->SetSizer(VB_MainPanel1Sizer);
	WP_SettingsPage1Panel->Layout();
	VB_MainPanel1Sizer->Fit(WP_SettingsPage1Panel);
	LsB_SettingsList->AddPage(WP_SettingsPage1Panel, _("a page"), false);
	WP_SettingsPage2Panel = new wxPanel(LsB_SettingsList, wxID_WPSETTINGSPAGE2PANEL, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_MainPanel2Sizer;
	VB_MainPanel2Sizer = new wxBoxSizer(wxVERTICAL);

	wxStaticBoxSizer* VSB_SavingPanel;
	VSB_SavingPanel = new wxStaticBoxSizer(new wxStaticBox(WP_SettingsPage2Panel, wxID_VSBSAVINGPANEL, _("Ukládání")), wxVERTICAL);

	wxBoxSizer* HB_SaveAndCopySizer;
	HB_SaveAndCopySizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_SaveAndCopy = new wxStaticText(VSB_SavingPanel->GetStaticBox(), wxID_TXTSAVEANDCOPY, _("Automaticky uložit a zkopírovat:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_SaveAndCopy->Wrap(-1);
	HB_SaveAndCopySizer->Add(Txt_SaveAndCopy, 0, wxALL, 5);

	ChcB_SaveCopy = new wxCheckBox(VSB_SavingPanel->GetStaticBox(), wxID_CHCBSAVECOPY, wxEmptyString, wxDefaultPosition, wxDefaultSize, 0);
	ChcB_SaveCopy->SetValue(true);
	HB_SaveAndCopySizer->Add(ChcB_SaveCopy, 0, wxALL, 5);


	VSB_SavingPanel->Add(HB_SaveAndCopySizer, 0, wxEXPAND, 5);

	m_staticline37 = new wxStaticLine(VSB_SavingPanel->GetStaticBox(), wxID_ANY, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_SavingPanel->Add(m_staticline37, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_SaveCopyRunSizer;
	HB_SaveCopyRunSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_SaveCopyRun = new wxStaticText(VSB_SavingPanel->GetStaticBox(), wxID_ANY, _("Automaticky uložit, zkopírovat a spustit:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_SaveCopyRun->Wrap(-1);
	HB_SaveCopyRunSizer->Add(Txt_SaveCopyRun, 0, wxALL, 5);

	ChcB_SaveCopyRun = new wxCheckBox(VSB_SavingPanel->GetStaticBox(), CHCBSAVECOPYRUN, wxEmptyString, wxDefaultPosition, wxDefaultSize, 0);
	ChcB_SaveCopyRun->SetValue(true);
	HB_SaveCopyRunSizer->Add(ChcB_SaveCopyRun, 0, wxALL, 5);


	VSB_SavingPanel->Add(HB_SaveCopyRunSizer, 0, wxEXPAND, 5);


	VB_MainPanel2Sizer->Add(VSB_SavingPanel, 0, wxEXPAND, 5);


	WP_SettingsPage2Panel->SetSizer(VB_MainPanel2Sizer);
	WP_SettingsPage2Panel->Layout();
	VB_MainPanel2Sizer->Fit(WP_SettingsPage2Panel);
	LsB_SettingsList->AddPage(WP_SettingsPage2Panel, _("a page"), false);
	WP_SettingsPage3Panel = new wxPanel(LsB_SettingsList, wxID_WPSTETTINGSPAGE2PANEL, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_MainPanel3Sizer;
	VB_MainPanel3Sizer = new wxBoxSizer(wxVERTICAL);

	wxStaticBoxSizer* VSB_FoldersSizer;
	VSB_FoldersSizer = new wxStaticBoxSizer(new wxStaticBox(WP_SettingsPage3Panel, wxID_VSBFOLDERS, _("Výchozí složky")), wxVERTICAL);

	wxBoxSizer* HB_ProjectFolder;
	HB_ProjectFolder = new wxBoxSizer(wxHORIZONTAL);

	Txt_ProjectFolderTitle = new wxStaticText(VSB_FoldersSizer->GetStaticBox(), wxID_TXTPROJECTFOLDERTITLE, _("Výchozí složka projektů:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ProjectFolderTitle->Wrap(-1);
	HB_ProjectFolder->Add(Txt_ProjectFolderTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	DrP_ProjectFolder = new wxDirPickerCtrl(VSB_FoldersSizer->GetStaticBox(), wxID_DRPPROJECTFOLDER, wxEmptyString, _("Výchozí složka projektů"), wxDefaultPosition, wxDefaultSize, wxDIRP_DEFAULT_STYLE | wxDIRP_DIR_MUST_EXIST | wxDIRP_SMALL);
	HB_ProjectFolder->Add(DrP_ProjectFolder, 1, wxALL, 5);


	VSB_FoldersSizer->Add(HB_ProjectFolder, 0, wxEXPAND, 5);

	SplitterGameProject = new wxStaticLine(VSB_FoldersSizer->GetStaticBox(), wxID_SPLITTERGAMEPROJECT, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_FoldersSizer->Add(SplitterGameProject, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_GameFolderSizer;
	HB_GameFolderSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_GameFolderTitle = new wxStaticText(VSB_FoldersSizer->GetStaticBox(), wxID_TXTGAMEFOLDERTITLE, _("Výchozí složka her:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_GameFolderTitle->Wrap(-1);
	HB_GameFolderSizer->Add(Txt_GameFolderTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	DrP_GameFolder = new wxDirPickerCtrl(VSB_FoldersSizer->GetStaticBox(), wxID_DRPGAMEFOLDER, wxEmptyString, _("Vybrat složku CD-Romků"), wxDefaultPosition, wxDefaultSize, wxDIRP_DEFAULT_STYLE | wxDIRP_SMALL);
	HB_GameFolderSizer->Add(DrP_GameFolder, 1, wxALL, 5);


	VSB_FoldersSizer->Add(HB_GameFolderSizer, 0, wxEXPAND, 5);


	VB_MainPanel3Sizer->Add(VSB_FoldersSizer, 0, wxEXPAND, 5);


	WP_SettingsPage3Panel->SetSizer(VB_MainPanel3Sizer);
	WP_SettingsPage3Panel->Layout();
	VB_MainPanel3Sizer->Fit(WP_SettingsPage3Panel);
	LsB_SettingsList->AddPage(WP_SettingsPage3Panel, _("a page"), false);
	WP_SettingsPage4Panel = new wxPanel(LsB_SettingsList, wxID_WPSETTINGPAGE3PANEL, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_MainPanel4Sizer;
	VB_MainPanel4Sizer = new wxBoxSizer(wxVERTICAL);

	wxStaticBoxSizer* HSB_SoundsExportFormat;
	HSB_SoundsExportFormat = new wxStaticBoxSizer(new wxStaticBox(WP_SettingsPage4Panel, wxID_HSBSOUNDSEXPORTFORMAT, _("Export zvuků")), wxHORIZONTAL);

	Txt_SoundFormatTitle = new wxStaticText(HSB_SoundsExportFormat->GetStaticBox(), wxID_TXTSOUNDSFORMATTITLE, _("Výchozí formát pro export zvuků:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_SoundFormatTitle->Wrap(-1);
	HSB_SoundsExportFormat->Add(Txt_SoundFormatTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	CmbB_SoundFormat = new wxComboBox(HSB_SoundsExportFormat->GetStaticBox(), wxID_CMBBSOUNDFORMAT, wxEmptyString, wxDefaultPosition, wxDefaultSize, 0, NULL, 0);
	CmbB_SoundFormat->Append(_("FLAC"));
	CmbB_SoundFormat->Append(_("WAV"));
	CmbB_SoundFormat->Append(_("OGG"));
	CmbB_SoundFormat->Append(_("MP3"));
	CmbB_SoundFormat->SetSelection(1);
	HSB_SoundsExportFormat->Add(CmbB_SoundFormat, 1, wxALL, 5);


	VB_MainPanel4Sizer->Add(HSB_SoundsExportFormat, 0, wxEXPAND, 5);


	WP_SettingsPage4Panel->SetSizer(VB_MainPanel4Sizer);
	WP_SettingsPage4Panel->Layout();
	VB_MainPanel4Sizer->Fit(WP_SettingsPage4Panel);
	LsB_SettingsList->AddPage(WP_SettingsPage4Panel, _("a page"), false);
	WP_SettingsPage5Panel = new wxPanel(LsB_SettingsList, wxID_WPSETTINGSPAGE5PANEL, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_MainPanel5Sizer;
	VB_MainPanel5Sizer = new wxBoxSizer(wxVERTICAL);

	wxStaticBoxSizer* HSB_GameCatalog;
	HSB_GameCatalog = new wxStaticBoxSizer(new wxStaticBox(WP_SettingsPage5Panel, wxID_HSBGAMECATALOG, _("Katalog her")), wxHORIZONTAL);

	Txt_GameType = new wxStaticText(HSB_GameCatalog->GetStaticBox(), wxID_TXTGAMETYPE, _("Typ hry:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_GameType->Wrap(-1);
	HSB_GameCatalog->Add(Txt_GameType, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxString ChC_GameTypeChoices[] = { _("CD-Romek"), _("Mini4L - Strašidelný hrad") };
	int ChC_GameTypeNChoices = sizeof(ChC_GameTypeChoices) / sizeof(wxString);
	ChC_GameType = new wxChoice(HSB_GameCatalog->GetStaticBox(), wxID_CHCGAMETYPE, wxDefaultPosition, wxDefaultSize, ChC_GameTypeNChoices, ChC_GameTypeChoices, 0);
	ChC_GameType->SetSelection(0);
	HSB_GameCatalog->Add(ChC_GameType, 1, wxALL, 5);


	VB_MainPanel5Sizer->Add(HSB_GameCatalog, 0, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_Release;
	VSB_Release = new wxStaticBoxSizer(new wxStaticBox(WP_SettingsPage5Panel, wxID_VSBRELEASE, _("Vydání")), wxVERTICAL);

	wxBoxSizer* HB_Release;
	HB_Release = new wxBoxSizer(wxHORIZONTAL);

	Txt_Release = new wxStaticText(VSB_Release->GetStaticBox(), wxID_TXTRELEASE, _("Vydání:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_Release->Wrap(-1);
	HB_Release->Add(Txt_Release, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxArrayString ChC_ReleaseChoices;
	ChC_Release = new wxChoice(VSB_Release->GetStaticBox(), wxID_CHCRELEASE, wxDefaultPosition, wxDefaultSize, ChC_ReleaseChoices, 0);
	ChC_Release->SetSelection(0);
	HB_Release->Add(ChC_Release, 1, wxALL, 5);


	VSB_Release->Add(HB_Release, 0, wxEXPAND, 5);

	SplitterReleaseControls = new wxStaticLine(VSB_Release->GetStaticBox(), wxID_SPLITTERRELEASECONTROLS, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_Release->Add(SplitterReleaseControls, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_ControlsP5;
	HB_ControlsP5 = new wxBoxSizer(wxHORIZONTAL);

	Btn_AddIssue = new wxButton(VSB_Release->GetStaticBox(), wxID_BTNADDISSUE, _("Přidat vydání"), wxDefaultPosition, wxDefaultSize, 0);
	HB_ControlsP5->Add(Btn_AddIssue, 1, wxALL, 5);

	SplitterAddRemoveIssue = new wxStaticLine(VSB_Release->GetStaticBox(), wxID_SPLITTERADDREMOVEISSUE, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_ControlsP5->Add(SplitterAddRemoveIssue, 0, wxEXPAND | wxALL, 5);

	Btn_RemoveIssue = new wxButton(VSB_Release->GetStaticBox(), wxID_BTNREMOVEISSUE, _("Smazat vydání"), wxDefaultPosition, wxDefaultSize, 0);
	HB_ControlsP5->Add(Btn_RemoveIssue, 1, wxALL, 5);


	VSB_Release->Add(HB_ControlsP5, 1, wxEXPAND, 5);


	VB_MainPanel5Sizer->Add(VSB_Release, 0, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_GameCatalogue;
	VSB_GameCatalogue = new wxStaticBoxSizer(new wxStaticBox(WP_SettingsPage5Panel, wxID_VSBGAMECATALOGUE, _("Katalog her")), wxVERTICAL);

	TxtCtrl_GameCatalogue = new wxTextCtrl(VSB_GameCatalogue->GetStaticBox(), wxID_TXTCTRLGAMECATALOGUE, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_MULTILINE | wxTE_PROCESS_ENTER | wxTE_RICH | wxTE_RICH2 | wxTE_WORDWRAP);
	VSB_GameCatalogue->Add(TxtCtrl_GameCatalogue, 1, wxALL | wxEXPAND, 5);


	VB_MainPanel5Sizer->Add(VSB_GameCatalogue, 1, wxEXPAND, 5);


	WP_SettingsPage5Panel->SetSizer(VB_MainPanel5Sizer);
	WP_SettingsPage5Panel->Layout();
	VB_MainPanel5Sizer->Fit(WP_SettingsPage5Panel);
	LsB_SettingsList->AddPage(WP_SettingsPage5Panel, _("a page"), true);
#ifdef __WXGTK__ // Small icon style not supported in GTK
	wxListView* LsB_SettingsListListView = LsB_SettingsList->GetListView();
	long LsB_SettingsListFlags = LsB_SettingsListListView->GetWindowStyleFlag();
	if (LsB_SettingsListFlags & wxLC_SMALL_ICON)
	{
		LsB_SettingsListFlags = (LsB_SettingsListFlags & ~wxLC_SMALL_ICON) | wxLC_ICON;
	}
	LsB_SettingsListListView->SetWindowStyleFlag(LsB_SettingsListFlags);
#endif

	VB_MainSizer->Add(LsB_SettingsList, 1, wxEXPAND | wxALL, 5);

	WP_ControlsPanel = new wxPanel(this, wxID_WPCONTROLSPANEL, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* HB_MainControlsSizer;
	HB_MainControlsSizer = new wxBoxSizer(wxHORIZONTAL);

	Btn_Save = new wxButton(WP_ControlsPanel, wxID_BTNSAVE, _("Uložit"), wxDefaultPosition, wxDefaultSize, 0);
	HB_MainControlsSizer->Add(Btn_Save, 1, wxALL, 5);

	Btn_Restore = new wxButton(WP_ControlsPanel, wxID_BTNRESTORE, _("Obnovit"), wxDefaultPosition, wxDefaultSize, 0);
	HB_MainControlsSizer->Add(Btn_Restore, 1, wxALL, 5);

	SplitterRestoreCancel = new wxStaticLine(WP_ControlsPanel, wxID_SPLITTERRESTORECANCEL, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_MainControlsSizer->Add(SplitterRestoreCancel, 0, wxEXPAND | wxALL, 5);

	Btn_Cancel = new wxButton(WP_ControlsPanel, wxID_BTNCANCEL, _("Zrušit"), wxDefaultPosition, wxDefaultSize, 0);
	HB_MainControlsSizer->Add(Btn_Cancel, 1, wxALL, 5);

	SplitterCancelClose = new wxStaticLine(WP_ControlsPanel, wxID_SPLITTERCANCELCLOSE, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_MainControlsSizer->Add(SplitterCancelClose, 0, wxEXPAND | wxALL, 5);

	Btn_Close = new wxButton(WP_ControlsPanel, wxID_CLOSE, _("Zavřít"), wxDefaultPosition, wxDefaultSize, 0);
	HB_MainControlsSizer->Add(Btn_Close, 1, wxALL, 5);


	WP_ControlsPanel->SetSizer(HB_MainControlsSizer);
	WP_ControlsPanel->Layout();
	HB_MainControlsSizer->Fit(WP_ControlsPanel);
	VB_MainSizer->Add(WP_ControlsPanel, 0, wxEXPAND | wxALL, 5);


	this->SetSizer(VB_MainSizer);
	this->Layout();

	this->Centre(wxBOTH);
}

DG_Settings::~DG_Settings()
{}
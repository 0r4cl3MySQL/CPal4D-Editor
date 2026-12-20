#include "MainAppUI.h"
#include "TxfCanvas.h"

///////////////////////////////////////////////////////////////////////////

MainFrame::MainFrame(wxWindow* parent, wxWindowID id, const wxString& title, const wxPoint& pos, const wxSize& size, long style) : wxFrame(parent, id, title, pos, size, style)
{
	this->SetSizeHints(wxSize(1300, 800), wxDefaultSize);

	MM_MainMenuBar = new wxMenuBar(0);
	MM_FileMenu = new wxMenu();
	wxMenuItem* MI_NewProject;
	MI_NewProject = new wxMenuItem(MM_FileMenu, wxID_NEW, wxString(_("Nový projekt")) + wxT('\t') + wxT("CTRL+N"), _("Vytvoří nový projekt"), wxITEM_NORMAL);
	MM_FileMenu->Append(MI_NewProject);

	wxMenuItem* MI_OpenProject;
	MI_OpenProject = new wxMenuItem(MM_FileMenu, wxID_OPEN, wxString(_("Otevřít projekt")) + wxT('\t') + wxT("CTRL+O"), _("Otevře existující projekt"), wxITEM_NORMAL);
	MM_FileMenu->Append(MI_OpenProject);

	MM_FileMenu->AppendSeparator();

	wxMenuItem* MI_Save;
	MI_Save = new wxMenuItem(MM_FileMenu, wxID_SAVE, wxString(_("Uložit")) + wxT('\t') + wxT("CTRL+S"), _("Uloží projekt"), wxITEM_NORMAL);
	MM_FileMenu->Append(MI_Save);

	MM_FileMenu->AppendSeparator();

	wxMenuItem* MI_Quit;
	MI_Quit = new wxMenuItem(MM_FileMenu, wxID_QUIT, wxString(_("Ukončit CPal4D")) + wxT('\t') + wxT("ALT+F4"), _("Ukončí CPal4D Editor"), wxITEM_NORMAL);
	MM_FileMenu->Append(MI_Quit);

	MM_MainMenuBar->Append(MM_FileMenu, _("Soubor"));

	MM_Edit = new wxMenu();
	wxMenuItem* MI_UnpackGameRes;
	MI_UnpackGameRes = new wxMenuItem(MM_Edit, wxID_UNPACKGAMERES, wxString(_("Rozbalit herní .res soubor")) + wxT('\t') + wxT("CTRL+Shift+O"), _("Otevře původní herní .res soubor"), wxITEM_NORMAL);
	MM_Edit->Append(MI_UnpackGameRes);

	wxMenuItem* MI_UnpackSoundRes;
	MI_UnpackSoundRes = new wxMenuItem(MM_Edit, wxID_UNPACKSOUNDRES, wxString(_("Rozbalit zvukový .res soubor")) + wxT('\t') + wxT("CTRL+Alt+O"), _("Rozbalí původní zvukový .res soubor"), wxITEM_NORMAL);
	MM_Edit->Append(MI_UnpackSoundRes);

	MM_Edit->AppendSeparator();

	wxMenuItem* MI_UnpackPatchRes;
	MI_UnpackPatchRes = new wxMenuItem(MM_Edit, wxID_MIUNPACKPATCHRES, wxString(_("Rozbalit herní patch.res soubor")) + wxT('\t') + wxT("CTRL+ALT+SHIFT+O"), wxEmptyString, wxITEM_NORMAL);
	MM_Edit->Append(MI_UnpackPatchRes);

	MM_Edit->AppendSeparator();

	wxMenuItem* MI_PackGameRes;
	MI_PackGameRes = new wxMenuItem(MM_Edit, wxID_EXPORTGAMERES, wxString(_("Zabalit upravený herní .res soubor")) + wxT('\t') + wxT("CTRL+Shift+E"), _("Zabalí upravený .res soubor"), wxITEM_NORMAL);
	MM_Edit->Append(MI_PackGameRes);

	wxMenuItem* MI_PackSoundRes;
	MI_PackSoundRes = new wxMenuItem(MM_Edit, wxID_EXPORTSOUNDRES, wxString(_("Zabalit upravený zvukový .res soubor")) + wxT('\t') + wxT("CTRL+Alt+E"), _("Zabalí upravený zvukový .res soubor"), wxITEM_NORMAL);
	MM_Edit->Append(MI_PackSoundRes);

	MM_Edit->AppendSeparator();

	wxMenuItem* MI_PackPatchRes;
	MI_PackPatchRes = new wxMenuItem(MM_Edit, wxID_MIPACKPATCHRES, wxString(_("Zabalit herní patch.res soubor")) + wxT('\t') + wxT("CTRL+ALT+SHIFT+E"), wxEmptyString, wxITEM_NORMAL);
	MM_Edit->Append(MI_PackPatchRes);

	MM_MainMenuBar->Append(MM_Edit, _("Upravit"));

	MM_Tools = new wxMenu();
	wxMenuItem* MI_ExportSelectedToFile;
	MI_ExportSelectedToFile = new wxMenuItem(MM_Tools, wxID_EXPORTSELECTED, wxString(_("Exportovat vybraný soubor")) + wxT('\t') + wxT("F3"), _("Vyexportuje vybraný soubor mimo .res soubor"), wxITEM_NORMAL);
	MM_Tools->Append(MI_ExportSelectedToFile);

	MM_Tools->AppendSeparator();

	wxMenuItem* MI_PackAndCopy;
	MI_PackAndCopy = new wxMenuItem(MM_Tools, wxID_MIPACKANDCOPY, wxString(_("Zabalit .res a nakopírovat")) + wxT('\t') + wxT("F4"), _("Zabalí upravný .res soubor, nakopíruje jej do složky se hrou"), wxITEM_NORMAL);
	MM_Tools->Append(MI_PackAndCopy);

	wxMenuItem* MI_PackAndPlay;
	MI_PackAndPlay = new wxMenuItem(MM_Tools, wxID_MIPACKANDPLAY, wxString(_("Zabalit .res a spustit hru")) + wxT('\t') + wxT("F5"), _("Zabalí oba .res soubory"), wxITEM_NORMAL);
	MM_Tools->Append(MI_PackAndPlay);

	MM_Tools->AppendSeparator();

	wxMenuItem* MI_Play;
	MI_Play = new wxMenuItem(MM_Tools, wxID_MIPLAY, wxString(_("Spustit hru")) + wxT('\t') + wxT("Shift+F5"), _("Spustí hru bez zabalení a kopírování .res"), wxITEM_NORMAL);
	MM_Tools->Append(MI_Play);

	MM_Tools->AppendSeparator();

	wxMenuItem* MI_InstallWebScore;
	MI_InstallWebScore = new wxMenuItem(MM_Tools, wxID_MIINSTALLWEBSCORE, wxString(_("Opravit odeslání skóre na web")) + wxT('\t') + wxT("F9"), _("Nakopíruje .dll, které zprovozní odesílání výsledků na web"), wxITEM_NORMAL);
	MM_Tools->Append(MI_InstallWebScore);

	MM_Tools->AppendSeparator();

	wxMenuItem* MI_SaveEdit;
	MI_SaveEdit = new wxMenuItem(MM_Tools, wxID_SAVEEDITOR, wxString(_("Editor Savu CPal2D")) + wxT('\t') + wxT("F10"), _("Editor pro úpravu uložených pozic her vytvořených v CPal2D"), wxITEM_NORMAL);
	MM_Tools->Append(MI_SaveEdit);

	MM_Tools->AppendSeparator();

	wxMenuItem* MI_History;
	MI_History = new wxMenuItem(MM_Tools, wxID_HISTORY, wxString(_("Historie")) + wxT('\t') + wxT("F11"), _("Zobrazí okno Historie úprav"), wxITEM_NORMAL);
	MM_Tools->Append(MI_History);

	MM_MainMenuBar->Append(MM_Tools, _("Nástroje"));

	MM_Settings = new wxMenu();
	wxMenuItem* MI_Settings;
	MI_Settings = new wxMenuItem(MM_Settings, wxID_PREFERENCES, wxString(_("Nastavení")) + wxT('\t') + wxT("Ctrl+,"), _("Otevře nastavení CPal4D Editoru"), wxITEM_NORMAL);
	MM_Settings->Append(MI_Settings);

	MM_MainMenuBar->Append(MM_Settings, _("Nastavení"));

	MM_About = new wxMenu();
	wxMenuItem* MI_Help;
	MI_Help = new wxMenuItem(MM_About, wxID_HELP, wxString(_("Nápověda")) + wxT('\t') + wxT("F1"), _("Otevře nápovědu CPal4D Editoru"), wxITEM_NORMAL);
	MM_About->Append(MI_Help);

	wxMenuItem* MI_Curiosites;
	MI_Curiosites = new wxMenuItem(MM_About, wxID_MICURIOSITES, wxString(_("Zajímavosti")) + wxT('\t') + wxT("F2"), _("Otevře okno zajímavostí o CD-Romku"), wxITEM_NORMAL);
	MM_About->Append(MI_Curiosites);

	MM_About->AppendSeparator();

	wxMenuItem* MI_About;
	MI_About = new wxMenuItem(MM_About, wxID_ABOUT, wxString(_("O aplikaci")) + wxT('\t') + wxT("F12"), _("Otevtře informace O aplikaci"), wxITEM_NORMAL);
	MM_About->Append(MI_About);

	MM_MainMenuBar->Append(MM_About, _("Nápověda"));

	this->SetMenuBar(MM_MainMenuBar);

	MT_MainToolbar = this->CreateToolBar(wxTB_FLAT | wxTB_HORIZONTAL, wxID_TOOLBAR);
	MT_UnpackGameRes = MT_MainToolbar->AddTool(wxID_UNPACKGAMERES, _("Rozbalit herní .res soubor"), wxBitmapBundle::FromSVGFile("resource/icons/open_game_res.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Rozbalí herní .res souboru k úpravě"), NULL);

	MT_UnpackSoundRes = MT_MainToolbar->AddTool(wxID_UNPACKSOUNDRES, _("Rozbalit zvukový .res soubor"), wxBitmapBundle::FromSVGFile("resource/icons/open_sound_res.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Rozbalí zvukový .res souboru k úpravě"), NULL);

	MT_UnpackPatchRes = MT_MainToolbar->AddTool(wxID_MTUNPACKPATCHRES, _("Rozbalit patch .res soubor"), wxBitmapBundle::FromSVGFile("resource/icons/patch_open.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Rozbalí patch .res souboru k úpravě"), NULL);

	MT_MainToolbar->AddSeparator();

	MT_PackGameRes = MT_MainToolbar->AddTool(wxID_PACKGAMERES, _("Zabalit upravený herní .res soubor"), wxBitmapBundle::FromSVGFile("resource/icons/pack_game_res.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Zabalí upravený herní .res zpět"), NULL);

	MT_PackSoundRes = MT_MainToolbar->AddTool(wxID_PACKSOUNDRES, _("Zabalit upravený zvukový .res soubor"), wxBitmapBundle::FromSVGFile("resource/icons/pack_sound_res.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Zabalí upravený zvukový .res zpět"), NULL);

	MT_PackPatchRes = MT_MainToolbar->AddTool(wxID_MTPACKPATCHRES, _("Zabalit upravený patch .res soubor"), wxBitmapBundle::FromSVGFile("resource/icons/patch_pack.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Zabalí upravený patch .res zpět"), NULL);

	MT_MainToolbar->AddSeparator();

	MT_PackAndCopy = MT_MainToolbar->AddTool(wxID_MTPACKANDCOPY, _("Zabalí vybraný .res soubor a nakopíruje do složky"), wxBitmapBundle::FromSVGFile("resource/icons/pack_and_copy.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Zabalí upravný .res soubor, nakopíruje jej do složky se hrou"), NULL);

	MT_PackAndPlay = MT_MainToolbar->AddTool(wxID_MTPACKANDPLAY, _("Zabalí .res soubor, nakopíruje do složky a spustí hru"), wxBitmapBundle::FromSVGFile("resource/icons/pack_and_play.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Zabalí upravný .res soubor, nakopíruje jej do složky a spustí hru"), NULL);

	MT_MainToolbar->AddSeparator();

	MT_Play = MT_MainToolbar->AddTool(wxID_MTPLAY, _("Spustí hru"), wxBitmapBundle::FromSVGFile("resource/icons/play.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Spustí hru bez uložení a zabelní res souboru"), NULL);

	MT_MainToolbar->AddSeparator();

	MT_Undo = MT_MainToolbar->AddTool(wxID_MTUNDO, _("Zruší poslední akci"), wxBitmapBundle::FromSVGFile("resource/icons/undo.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Navrátí poslední akci"), NULL);

	MT_Redo = MT_MainToolbar->AddTool(wxID_MTREDO, _("Provede poslední akci"), wxBitmapBundle::FromSVGFile("resource/icons/redo.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Znovu provede poslední akci"), NULL);

	MT_MainToolbar->AddSeparator();

	MT_ExportSelectedToFile = MT_MainToolbar->AddTool(wxID_EXPORTSELECTED, _("Exportuje vybraný soubor"), wxBitmapBundle::FromSVGFile("resource/icons/export_selected.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Vyexportuje vybraný soubor mimo CPal4D Editor"), NULL);

	MT_MainToolbar->AddSeparator();

	MT_InstallWebScore = MT_MainToolbar->AddTool(wxID_MTINSTALLWEBSCORE, _("Zprovozní odesílání výsledků na web"), wxBitmapBundle::FromSVGFile("resource/icons/score.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Nainstaluje .dll, které zprovozní odesální výsledů na web"), NULL);

	MT_SaveEditor = MT_MainToolbar->AddTool(wxID_SAVEEDITOR, _("Editor Savu CPal2D"), wxBitmapBundle::FromSVGFile("resource/icons/save_edit.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Otevře editor uložených pozic CPal2D"), NULL);

	MT_MainToolbar->AddSeparator();

	MT_Settings = MT_MainToolbar->AddTool(wxID_PREFERENCES, _("Nastavení"), wxBitmapBundle::FromSVGFile("resource/icons/settings.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Otevře nastavení CPal4D"), NULL);

	MT_MainToolbar->AddSeparator();

	MT_Help = MT_MainToolbar->AddTool(wxID_HELP, _("Nápověda"), wxBitmapBundle::FromSVGFile("resource/icons/help.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Otevře nápovědu CPal4D"), NULL);

	MT_MainToolbar->Realize();

	wxBoxSizer* VB_MainSizer;
	VB_MainSizer = new wxBoxSizer(wxVERTICAL);

	wxBoxSizer* HB_MainEditorSizer;
	HB_MainEditorSizer = new wxBoxSizer(wxHORIZONTAL);

	VP_RefTree = new wxPanel(this, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_ResTreeSizer;
	VB_ResTreeSizer = new wxBoxSizer(wxVERTICAL);

	VB_ResTreeSizer->SetMinSize(wxSize(250, -1));
	Txt_ResTitle = new wxStaticText(VP_RefTree, wxID_ANY, _("Strom .res souboru"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ResTitle->Wrap(-1);
	VB_ResTreeSizer->Add(Txt_ResTitle, 0, wxALL | wxALIGN_CENTER_HORIZONTAL, 5);

	TCtrl_ResTree = new wxTreeCtrl(VP_RefTree, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxTR_DEFAULT_STYLE);
	VB_ResTreeSizer->Add(TCtrl_ResTree, 1, wxALL | wxEXPAND, 5);


	VP_RefTree->SetSizer(VB_ResTreeSizer);
	VP_RefTree->Layout();
	VB_ResTreeSizer->Fit(VP_RefTree);
	HB_MainEditorSizer->Add(VP_RefTree, 0, wxEXPAND, 5);

	SplitterResFileEditor = new wxStaticLine(this, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_MainEditorSizer->Add(SplitterResFileEditor, 0, wxEXPAND | wxALL, 5);

	VP_Editor = new wxPanel(this, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_EditorTitleSizer;
	VB_EditorTitleSizer = new wxBoxSizer(wxVERTICAL);

	Txt_EditorTitle = new wxStaticText(VP_Editor, wxID_ANY, _("Editor"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_EditorTitle->Wrap(-1);
	VB_EditorTitleSizer->Add(Txt_EditorTitle, 0, wxALL | wxALIGN_CENTER_HORIZONTAL, 5);

	wxBoxSizer* VB_EditorSizer;
	VB_EditorSizer = new wxBoxSizer(wxVERTICAL);


	SB_EditorWindowBook = new wxSimplebook(VP_Editor, wxID_ANY, wxDefaultPosition, wxDefaultSize, 0);
	VP_WelcomeScreen = new wxPanel(SB_EditorWindowBook, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_WelcomeScreen;
	VB_WelcomeScreen = new wxBoxSizer(wxVERTICAL);

	RTxt_WelcomeScreen = new wxRichTextCtrl(VP_WelcomeScreen, wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize, 0 | wxVSCROLL | wxHSCROLL | wxNO_BORDER | wxWANTS_CHARS);
	VB_WelcomeScreen->Add(RTxt_WelcomeScreen, 1, wxEXPAND | wxALL, 5);


	VP_WelcomeScreen->SetSizer(VB_WelcomeScreen);
	VP_WelcomeScreen->Layout();
	VB_WelcomeScreen->Fit(VP_WelcomeScreen);
	SB_EditorWindowBook->AddPage(VP_WelcomeScreen, _("a page"), false);
	VP_RomScreen = new wxPanel(SB_EditorWindowBook, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_RomSizer;
	VB_RomSizer = new wxBoxSizer(wxVERTICAL);

	ROMTB_RomToolbar = new wxToolBar(VP_RomScreen, wxID_ROMTOOLBAR, wxDefaultPosition, wxDefaultSize, wxTB_FLAT | wxTB_HORIZONTAL);

	ROMT_Edit = ROMTB_RomToolbar->AddTool(wxID_ROMTEDIT, _("Zapne režim úprav"), wxBitmapBundle::FromSVGFile("resource/icons/edit.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Spustí režim úprav .rom"), NULL);

	ROMTB_RomToolbar->AddSeparator();

	ROMT_BCK = ROMTB_RomToolbar->AddTool(wxID_ROM_SHOW_BCK, _("Zobrazí pozadí dané scény"), wxBitmapBundle::FromSVGFile("resource/icons/background.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zobrazí statické pozadí scény"), NULL);

	ROMT_SPR = ROMTB_RomToolbar->AddTool(wxID_ROM_SHOW_SPR, _("Zobrazí sprity ve scéně"), wxBitmapBundle::FromSVGFile("resource/icons/sprites.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zobrazí 2D sprity"), NULL);

	ROMT_CBX = ROMTB_RomToolbar->AddTool(wxID_ROM_SHOW_CBX, _("Zobrazí kolize"), wxBitmapBundle::FromSVGFile("resource/icons/collisions.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zobrazí kolizní polygony"), NULL);

	ROMT_PTH = ROMTB_RomToolbar->AddTool(wxID_ROM_SHOW_PTH, _("Zobrazí navigační síť"), wxBitmapBundle::FromSVGFile("resource/icons/paths.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zobrazí navigační polygony"), NULL);

	ROMT_ANS = ROMTB_RomToolbar->AddTool(wxID_ROM_SHOW_ANS, _("Zobrazí kanály textů"), wxBitmapBundle::FromSVGFile("resource/icons/logic.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zobrazí odpovídače - kanály textů"), NULL);

	ROMT_FLT = ROMTB_RomToolbar->AddTool(wxID_ROM_SHOW_FLT, _("Zobrazí filtry"), wxBitmapBundle::FromSVGFile("resource/icons/filters.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zobrazí filtry scény"), NULL);

	ROMT_LAY = ROMTB_RomToolbar->AddTool(wxID_ROM_SHOW_LAY, _("Zobrazí Paralaxní vrstvy"), wxBitmapBundle::FromSVGFile("resource/icons/layers.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zobrazí Paralaxní logiku"), NULL);

	ROMTB_RomToolbar->AddSeparator();

	ROMT_ShowCollPoly = ROMTB_RomToolbar->AddTool(wxID_ROM_SHOW_COLL_LIST, _("Zobrazí seznam kolizí"), wxBitmapBundle::FromSVGFile("resource/icons/list_coll.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zobrazí/skryje postranní panel s výběrem polygonů kolizí"), NULL);

	ROMT_ShowPthPolygons = ROMTB_RomToolbar->AddTool(wxID_SHOW_PTH_POLYGONS, _("Zobrazí navigační polygony"), wxBitmapBundle::FromSVGFile("resource/icons/list_path.svg", wxSize(24,24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zobrazí navigační polygony v okně editoru"), NULL);

	ROMT_ShowSprList = ROMTB_RomToolbar->AddTool(wxID_ROM_SHOW_SPR_LIST, _("Zobrazí seznam spritů"), wxBitmapBundle::FromSVGFile("resource/icons/list_spr.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zobrazí seznam statických spritů ve scéně"), NULL);

	ROMTB_RomToolbar->AddSeparator();

	ROMT_CameraTest = ROMTB_RomToolbar->AddTool(wxID_ROMTCAMERATEST, _("Zapne režim náhledu"), wxBitmapBundle::FromSVGFile("resource/icons/camera_preview.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim náhledu posunu spritů"), NULL);

	ROMTB_RomToolbar->AddSeparator();

	ROMT_RevertChanges = ROMTB_RomToolbar->AddTool(wxID_ROMTREVERTCHANGES, _("Obnoví původní soubor"), wxBitmapBundle::FromSVGFile("resource/icons/revert.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Obnoví původní soubor a smaže veškeré úpravy"), NULL);

	ROMTB_RomToolbar->AddSeparator();

	ROMT_Save = ROMTB_RomToolbar->AddTool(wxID_ROMTSAVE, _("Uloží změny"), wxBitmapBundle::FromSVGFile("resource/icons/save.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Uloží změny do DB a do .rom souboru"), NULL);

	ROMTB_RomToolbar->AddSeparator();

	ROMT_RawView = ROMTB_RomToolbar->AddTool(wxID_ROM_SHOW_RAW, _("Zobrazí ROM v RAW"), wxBitmapBundle::FromSVGFile("resource/icons/raw_view.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Zobrazí ROM soubor v RAW podobě"), NULL);


	ROMTB_RomToolbar->Realize();

	VB_RomSizer->Add(ROMTB_RomToolbar, 0, wxEXPAND, 5);

	MGA0TB_MiniGameAssembly0Toolbar = new wxToolBar(VP_RomScreen, wxID_MGA0TBGMINIGAMEASSEMBLY0TOOLBAR, wxDefaultPosition, wxDefaultSize, wxTB_FLAT | wxTB_HORIZONTAL);
	MGA0TB_MiniGameAssembly0Toolbar->Hide();

	MGA0T_Exit = MGA0TB_MiniGameAssembly0Toolbar->AddTool(wxID_MGA0TEXIT, _("Vrátí se zpět do ROM editoru"), wxBitmapBundle::FromSVGFile("resource/icons/exit.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Zruší úpravy a vrátí se zpět do ROM editoru"), NULL);

	MGA0TB_MiniGameAssembly0Toolbar->AddSeparator();

	MGA0T_Select = MGA0TB_MiniGameAssembly0Toolbar->AddTool(wxID_MGA0TSELECT, _("Spustí režim výběru"), wxBitmapBundle::FromSVGFile("resource/icons/select.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim výběru a posunu entit"), NULL);

	MGA0T_Brush = MGA0TB_MiniGameAssembly0Toolbar->AddTool(wxID_MGA0TBRUSH, _("Spustí režim štětce"), wxBitmapBundle::FromSVGFile("resource/icons/brush.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne malování štětcem"), NULL);

	MGA0T_Erase = MGA0TB_MiniGameAssembly0Toolbar->AddTool(wxID_MGA0TERASE, _("Spustí gumu"), wxBitmapBundle::FromSVGFile("resource/icons/eraser.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim mazání entit (guma)"), NULL);

	MGA0T_Fill = MGA0TB_MiniGameAssembly0Toolbar->AddTool(wxID_MGA0TFILL, _("Spustí nástroj výplně"), wxBitmapBundle::FromSVGFile("resource/icons/flood_fill.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim výplně"), NULL);

	MGA0T_RectangleTool = MGA0TB_MiniGameAssembly0Toolbar->AddTool(wxID_MGA0TRECTANGLETOOL, _("Spustí výplň obdélníku"), wxBitmapBundle::FromSVGFile("resource/icons/marquee_select.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim obdélníkové výplně"), NULL);

	MGA0T_EyeDropper = MGA0TB_MiniGameAssembly0Toolbar->AddTool(wxID_MGA0TEYEDROPPER, _("Spustí kapátko"), wxBitmapBundle::FromSVGFile("resource/icons/eye_dropper.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim kapátka"), NULL);

	MGA0TB_MiniGameAssembly0Toolbar->AddSeparator();

	MGA0T_PlaceEntit = MGA0TB_MiniGameAssembly0Toolbar->AddTool(wxID_MGA0TPLACEENTIT, _("Spustí umísťování entit"), wxBitmapBundle::FromSVGFile("resource/icons/add_person.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim umístění entit"), NULL);

	MGA0T_LinkTeleport = MGA0TB_MiniGameAssembly0Toolbar->AddTool(wxID_MGA0TLINKTELEPORT, _("Spustí propojení objektů"), wxBitmapBundle::FromSVGFile("resource/icons/draw_line.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim propojení objektů"), NULL);

	MGA0TB_MiniGameAssembly0Toolbar->AddSeparator();

	MGA0T_ShowGrid = MGA0TB_MiniGameAssembly0Toolbar->AddTool(wxID_MGA0TSHOWGRID, _("Zobrazí mřížku"), wxBitmapBundle::FromSVGFile("resource/icons/grid.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zobrazí mřížku pro při chytávání"), NULL);

	MGA0T_SnapToGrid = MGA0TB_MiniGameAssembly0Toolbar->AddTool(wxID_MGA0TSNAPTOGRID, _("Zapne přichytávání"), wxBitmapBundle::FromSVGFile("resource/icons/snap_grid.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne přichytávání k mřížce"), NULL);

	MGA0TB_MiniGameAssembly0Toolbar->AddSeparator();

	MGA0T_RevertChanges = MGA0TB_MiniGameAssembly0Toolbar->AddTool(wxID_MGA0TREVERTCHANGES, _("Obnoví původní soubor"), wxBitmapBundle::FromSVGFile("resource/icons/revert.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Obnoví původní soubor a smaže veškeré úpravy"), NULL);

	MGA0TB_MiniGameAssembly0Toolbar->AddSeparator();

	MGA0T_Save = MGA0TB_MiniGameAssembly0Toolbar->AddTool(wxID_MGA0TSAVE, _("Uloží změny"), wxBitmapBundle::FromSVGFile("resource/icons/save.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Uloží změny do DB a do .ini souboru"), NULL);

	MGA0TB_MiniGameAssembly0Toolbar->Realize();

	VB_RomSizer->Add(MGA0TB_MiniGameAssembly0Toolbar, 0, wxEXPAND, 5);

	MGA1TB_MiniGameAssembly1Toolbar = new wxToolBar(VP_RomScreen, wxID_MGA1TBGMINIGAMEASSEMBLY1TOOLBAR, wxDefaultPosition, wxDefaultSize, wxTB_FLAT | wxTB_HORIZONTAL);
	MGA1TB_MiniGameAssembly1Toolbar->Hide();

	MGA1T_Exit = MGA1TB_MiniGameAssembly1Toolbar->AddTool(wxID_MGA1TEXIT, _("Vrátí se zpět do ROM editoru"), wxBitmapBundle::FromSVGFile("resource/icons/exit.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Zruší úpravy a vrátí se zpět do ROM editoru"), NULL);

	MGA1TB_MiniGameAssembly1Toolbar->AddSeparator();

	MGA1T_Select = MGA1TB_MiniGameAssembly1Toolbar->AddTool(wxID_MGA1TSELECT, _("Spustí režim výběru"), wxBitmapBundle::FromSVGFile("resource/icons/select.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim výběru a posunu entit"), NULL);

	MGA1T_Brush = MGA1TB_MiniGameAssembly1Toolbar->AddTool(wxID_MGA1TBRUSH, _("Spustí režim štětce"), wxBitmapBundle::FromSVGFile("resource/icons/brush.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne malování štětcem"), NULL);

	MGA1T_Erase = MGA1TB_MiniGameAssembly1Toolbar->AddTool(wxID_MGA1TERASE, _("Spustí gumu"), wxBitmapBundle::FromSVGFile("resource/icons/eraser.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim mazání entit (guma)"), NULL);

	MGA1T_Fill = MGA1TB_MiniGameAssembly1Toolbar->AddTool(wxID_MGA1TFILL, _("Spustí nástroj výplně"), wxBitmapBundle::FromSVGFile("resource/icons/flood_fill.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim výplně"), NULL);

	MGA1T_RectangleTool = MGA1TB_MiniGameAssembly1Toolbar->AddTool(wxID_MGA1TRECTANGLETOOL, _("Spustí výplň obdélníku"), wxBitmapBundle::FromSVGFile("resource/icons/marquee_select.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim obdélníkové výplně"), NULL);

	MGA1T_EyeDropper = MGA1TB_MiniGameAssembly1Toolbar->AddTool(wxID_MGA1TEYEDROPPER, _("Spustí kapátko"), wxBitmapBundle::FromSVGFile("resource/icons/eye_dropper.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim kapátka"), NULL);

	MGA1TB_MiniGameAssembly1Toolbar->AddSeparator();

	MGA1T_PlaceEntit = MGA1TB_MiniGameAssembly1Toolbar->AddTool(wxID_MGA1TPLACEENTIT, _("Spustí umísťování entit"), wxBitmapBundle::FromSVGFile("resource/icons/add_person.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim umístění entit"), NULL);

	MGA1T_DrawPath = MGA1TB_MiniGameAssembly1Toolbar->AddTool(wxID_MGA1TDRAWPATH, _("Spustí kreslení cest entit"), wxBitmapBundle::FromSVGFile("resource/icons/draw_line.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim tvorby cesta pro entity"), NULL);

	MGA1TB_MiniGameAssembly1Toolbar->AddSeparator();

	MGA1T_ShowGrid = MGA1TB_MiniGameAssembly1Toolbar->AddTool(wxID_MGA1TSHOWGRID, _("Zobrazí mřížku"), wxBitmapBundle::FromSVGFile("resource/icons/grid.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zobrazí mřížku pro při chytávání"), NULL);

	MGA1T_SnapToGrid = MGA1TB_MiniGameAssembly1Toolbar->AddTool(wxID_MGA1TSNAPTOGRID, _("Zapne přichytávání"), wxBitmapBundle::FromSVGFile("resource/icons/snap_grid.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne přichytávání k mřížce"), NULL);

	MGA1TB_MiniGameAssembly1Toolbar->AddSeparator();

	MGA1T_RevertChanges = MGA1TB_MiniGameAssembly1Toolbar->AddTool(wxID_MGA1TREVERTCHANGES, _("Obnoví původní soubor"), wxBitmapBundle::FromSVGFile("resource/icons/revert.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Obnoví původní soubor a smaže veškeré úpravy"), NULL);

	MGA1TB_MiniGameAssembly1Toolbar->AddSeparator();

	MGA1T_Save = MGA1TB_MiniGameAssembly1Toolbar->AddTool(wxID_MGA1TSAVE, _("Uloží změny"), wxBitmapBundle::FromSVGFile("resource/icons/save.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Uloží změny do DB a do .ini souboru"), NULL);

	MGA1TB_MiniGameAssembly1Toolbar->Realize();

	VB_RomSizer->Add(MGA1TB_MiniGameAssembly1Toolbar, 0, wxEXPAND, 5);

	MGA2TB_MiniGameAssembly2Toolbar = new wxToolBar(VP_RomScreen, wxID_MGA2TBGMINIGAMEASSEMBLY2TOOLBAR, wxDefaultPosition, wxDefaultSize, wxTB_FLAT | wxTB_HORIZONTAL);
	MGA2TB_MiniGameAssembly2Toolbar->Hide();

	MGA2T_Exit = MGA2TB_MiniGameAssembly2Toolbar->AddTool(wxID_MGA2TEXIT, _("Vrátí se zpět do ROM editoru"), wxBitmapBundle::FromSVGFile("resource/icons/exit.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Zruší úpravy a vrátí se zpět do ROM editoru"), NULL);

	MGA2TB_MiniGameAssembly2Toolbar->AddSeparator();

	MGA2T_Select = MGA2TB_MiniGameAssembly2Toolbar->AddTool(wxID_MGA2TSELECT, _("Spustí režim výběru"), wxBitmapBundle::FromSVGFile("resource/icons/select.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim výběru a posunu entit"), NULL);

	MGA2T_Brush = MGA2TB_MiniGameAssembly2Toolbar->AddTool(wxID_MGA2TBRUSH, _("Spustí režim štětce"), wxBitmapBundle::FromSVGFile("resource/icons/brush.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne malování štětcem"), NULL);

	MGA2T_Erase = MGA2TB_MiniGameAssembly2Toolbar->AddTool(wxID_MGA2TERASE, _("Spustí gumu"), wxBitmapBundle::FromSVGFile("resource/icons/eraser.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim mazání entit (guma)"), NULL);

	MGA2T_Fill = MGA2TB_MiniGameAssembly2Toolbar->AddTool(wxID_MGA2TFILL, _("Spustí nástroj výplně"), wxBitmapBundle::FromSVGFile("resource/icons/flood_fill.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim výplně"), NULL);

	MGA2T_RectangleTool = MGA2TB_MiniGameAssembly2Toolbar->AddTool(wxID_MGA2TRECTANGLETOOL, _("Spustí výplň obdélníku"), wxBitmapBundle::FromSVGFile("resource/icons/marquee_select.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim obdélníkové výplně"), NULL);

	MGA2T_EyeDropper = MGA2TB_MiniGameAssembly2Toolbar->AddTool(wxID_MGA2TEYEDROPPER, _("Spustí kapátko"), wxBitmapBundle::FromSVGFile("resource/icons/eye_dropper.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim kapátka"), NULL);

	MGA2TB_MiniGameAssembly2Toolbar->AddSeparator();

	MGA2T_PlaceEntit = MGA2TB_MiniGameAssembly2Toolbar->AddTool(wxID_MGA2TPLACEENTIT, _("Spustí umísťování entit"), wxBitmapBundle::FromSVGFile("resource/icons/add_person.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim umístění entit"), NULL);

	MGA2TB_MiniGameAssembly2Toolbar->AddSeparator();

	MGA2T_ShowGrid = MGA2TB_MiniGameAssembly2Toolbar->AddTool(wxID_MGA2TSHOWGRID, _("Zobrazí mřížku"), wxBitmapBundle::FromSVGFile("resource/icons/grid.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zobrazí mřížku pro při chytávání"), NULL);

	MGA2T_SnapToGrid = MGA2TB_MiniGameAssembly2Toolbar->AddTool(wxID_MGA2TSNAPTOGRID, _("Zapne přichytávání"), wxBitmapBundle::FromSVGFile("resource/icons/snap_grid.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne přichytávání k mřížce"), NULL);

	MGA2TB_MiniGameAssembly2Toolbar->AddSeparator();

	MGA2T_RevertChanges = MGA2TB_MiniGameAssembly2Toolbar->AddTool(wxID_MGA2TREVERTCHANGES, _("Obnoví původní soubor"), wxBitmapBundle::FromSVGFile("resource/icons/revert.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Obnoví původní soubor a smaže veškeré úpravy"), NULL);

	MGA2TB_MiniGameAssembly2Toolbar->AddSeparator();

	MGA2T_Save = MGA2TB_MiniGameAssembly2Toolbar->AddTool(wxID_MGA2TSAVE, _("Uloží změny"), wxBitmapBundle::FromSVGFile("resource/icons/save.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Uloží změny do DB a do .ini souboru"), NULL);

	MGA2TB_MiniGameAssembly2Toolbar->Realize();


	VB_RomSizer->Add(MGA2TB_MiniGameAssembly2Toolbar, 0, wxEXPAND, 5);

	MGA3TB_MiniGameAssembly3Toolbar = new wxToolBar(VP_RomScreen, wxID_MGA3TBGMINIGAMEASSEMBLY3TOOLBAR, wxDefaultPosition, wxDefaultSize, wxTB_FLAT | wxTB_HORIZONTAL);
	MGA3TB_MiniGameAssembly3Toolbar->Hide();

	MGA3T_Exit = MGA3TB_MiniGameAssembly3Toolbar->AddTool(wxID_MGA3TEXIT, _("Vrátí se zpět do ROM editoru"), wxBitmapBundle::FromSVGFile("resource/icons/exit.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Zruší úpravy a vrátí se zpět do ROM editoru"), NULL);

	MGA3TB_MiniGameAssembly3Toolbar->AddSeparator();

	MGA3T_Select = MGA3TB_MiniGameAssembly3Toolbar->AddTool(wxID_MGA3TSELECT, _("Spustí režim výběru"), wxBitmapBundle::FromSVGFile("resource/icons/select.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim výběru a posunu entit"), NULL);

	MGA3T_Brush = MGA3TB_MiniGameAssembly3Toolbar->AddTool(wxID_MGA3TBRUSH, _("Spustí režim štětce"), wxBitmapBundle::FromSVGFile("resource/icons/brush.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne malování štětcem"), NULL);

	MGA3T_Erase = MGA3TB_MiniGameAssembly3Toolbar->AddTool(wxID_MGA3TERASE, _("Spustí gumu"), wxBitmapBundle::FromSVGFile("resource/icons/eraser.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim mazání entit (guma)"), NULL);

	MGA3T_Fill = MGA3TB_MiniGameAssembly3Toolbar->AddTool(wxID_MGA3TFILL, _("Spustí nástroj výplně"), wxBitmapBundle::FromSVGFile("resource/icons/flood_fill.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim výplně"), NULL);

	MGA3T_RectangleTool = MGA3TB_MiniGameAssembly3Toolbar->AddTool(wxID_MGA3TRECTANGLETOOL, _("Spustí výplň obdélníku"), wxBitmapBundle::FromSVGFile("resource/icons/marquee_select.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim obdélníkové výplně"), NULL);

	MGA3T_EyeDropper = MGA3TB_MiniGameAssembly3Toolbar->AddTool(wxID_MGA3TEYEDROPPER, _("Spustí kapátko"), wxBitmapBundle::FromSVGFile("resource/icons/eye_dropper.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim kapátka"), NULL);

	MGA3TB_MiniGameAssembly3Toolbar->AddSeparator();

	MGA3T_PlaceEntit = MGA3TB_MiniGameAssembly3Toolbar->AddTool(wxID_MGA3TPLACEENTIT, _("Spustí umísťování entit"), wxBitmapBundle::FromSVGFile("resource/icons/add_person.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim umístění entit"), NULL);

	MGA3T_LinkObjects = MGA3TB_MiniGameAssembly3Toolbar->AddTool(wxID_MGA3TLINKOBJECTS, _("Spustí propojení objektů"), wxBitmapBundle::FromSVGFile("resource/icons/draw_line.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim propojení objektů"), NULL);

	MGA3TB_MiniGameAssembly3Toolbar->AddSeparator();

	MGA3T_LinkEntite = MGA3TB_MiniGameAssembly3Toolbar->AddTool(wxID_MGA3TLINKENTITE, _("Spustí propojení entit"), wxBitmapBundle::FromSVGFile("resource/icons/link_entite.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim spojování entit"), NULL);

	MGA3T_LinkAnds = MGA3TB_MiniGameAssembly3Toolbar->AddTool(wxID_MGA3TLINKANDS, _("Spustí propojení AND bloku"), wxBitmapBundle::FromSVGFile("resource/icons/link_and.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim propojení AND bloků"), NULL);

	MGA3TB_MiniGameAssembly3Toolbar->AddSeparator();

	MGA3T_ShowGrid = MGA3TB_MiniGameAssembly3Toolbar->AddTool(wxID_MGA3TSHOWGRID, _("Zobrazí mřížku"), wxBitmapBundle::FromSVGFile("resource/icons/grid.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zobrazí mřížku pro při chytávání"), NULL);

	MGA3T_SnapToGrid = MGA3TB_MiniGameAssembly3Toolbar->AddTool(wxID_MGA3TSNAPTOGRID, _("Zapne přichytávání"), wxBitmapBundle::FromSVGFile("resource/icons/snap_grid.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne přichytávání k mřížce"), NULL);

	MGA3TB_MiniGameAssembly3Toolbar->AddSeparator();

	MGA3T_RevertChanges = MGA3TB_MiniGameAssembly3Toolbar->AddTool(wxID_MGA3TREVERTCHANGES, _("Obnoví původní soubor"), wxBitmapBundle::FromSVGFile("resource/icons/revert.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Obnoví původní soubor a smaže veškeré úpravy"), NULL);

	MGA3TB_MiniGameAssembly3Toolbar->AddSeparator();

	MGA3T_Save = MGA3TB_MiniGameAssembly3Toolbar->AddTool(wxID_MGA3TSAVE, _("Uloží změny"), wxBitmapBundle::FromSVGFile("resource/icons/save.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Uloží změny do DB a do .ini souboru"), NULL);

	MGA3TB_MiniGameAssembly3Toolbar->Realize();

	VB_RomSizer->Add(MGA3TB_MiniGameAssembly3Toolbar, 0, wxEXPAND, 5);

	ATXTB_AtomixToolbar = new wxToolBar(VP_RomScreen, wxID_ATOMIXTOOLBAR, wxDefaultPosition, wxDefaultSize, wxTB_FLAT | wxTB_HORIZONTAL);
	ATXTB_AtomixToolbar->Hide();

	ATXT_Exit = ATXTB_AtomixToolbar->AddTool(wxID_ATXTEXIT, _("Vrátí se zpět do ROM editoru"), wxBitmapBundle::FromSVGFile("resource/icons/exit.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Zruší úpravy a vrátí se zpět do ROM editoru"), NULL);

	ATXTB_AtomixToolbar->AddSeparator();

	ATXT_Select = ATXTB_AtomixToolbar->AddTool(wxID_ATXTSELECT, _("Spustí režim výběru"), wxBitmapBundle::FromSVGFile("resource/icons/select.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim výběru a posunu entit"), NULL);

	ATXT_Brush = ATXTB_AtomixToolbar->AddTool(wxID_ATXTBRUSH, _("Spustí režim štětce"), wxBitmapBundle::FromSVGFile("resource/icons/brush.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne malování štětcem"), NULL);

	ATXT_Erase = ATXTB_AtomixToolbar->AddTool(wxID_ATXTERASE, _("Spustí gumu"), wxBitmapBundle::FromSVGFile("resource/icons/eraser.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim mazání entit (guma)"), NULL);

	ATXT_Fill = ATXTB_AtomixToolbar->AddTool(wxID_ATXTFILL, _("Spustí nástroj výplně"), wxBitmapBundle::FromSVGFile("resource/icons/flood_fill.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim výplně"), NULL);

	ATXT_RectangleTool = ATXTB_AtomixToolbar->AddTool(wxID_ATXTRECTANGLETOOL, _("Spustí výplň obdélníku"), wxBitmapBundle::FromSVGFile("resource/icons/marquee_select.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim obdélníkové výplně"), NULL);

	ATXT_EyeDropper = ATXTB_AtomixToolbar->AddTool(wxID_ATXTEYEDROPPER, _("Spustí kapátko"), wxBitmapBundle::FromSVGFile("resource/icons/eye_dropper.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim kapátka"), NULL);

	ATXTB_AtomixToolbar->AddSeparator();

	ATXT_PlaceAtom = ATXTB_AtomixToolbar->AddTool(wxID_ATXTPLACEATOM, _("Spustí umísťování atomů"), wxBitmapBundle::FromSVGFile("resource/icons/add_atom.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim umístění atomů"), NULL);

	ATXT_LinkAtoms = ATXTB_AtomixToolbar->AddTool(wxID_ATXTLINKATOMS, _("Spustí propojení atomů"), wxBitmapBundle::FromSVGFile("resource/icons/draw_line.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim propojení atomů"), NULL);

	ATXTB_AtomixToolbar->AddSeparator();

	ATXT_ShowGrid = ATXTB_AtomixToolbar->AddTool(wxID_ATXTSHOWGRID, _("Zobrazí mřížku"), wxBitmapBundle::FromSVGFile("resource/icons/grid.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zobrazí mřížku pro při chytávání"), NULL);

	ATXT_SnapToGrid = ATXTB_AtomixToolbar->AddTool(wxID_ATXTSNAPTOGRID, _("Zapne přichytávání"), wxBitmapBundle::FromSVGFile("resource/icons/snap_grid.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne přichytávání k mřížce"), NULL);

	ATXTB_AtomixToolbar->AddSeparator();

	ATXT_RevertChanges = ATXTB_AtomixToolbar->AddTool(wxID_ATXTREVERTCHANGES, _("Obnoví původní soubor"), wxBitmapBundle::FromSVGFile("resource/icons/revert.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Obnoví původní soubor a smaže veškeré úpravy"), NULL);

	ATXTB_AtomixToolbar->AddSeparator();

	ATXT_Save = ATXTB_AtomixToolbar->AddTool(wxID_ATXTSAVE, _("Uloží změny"), wxBitmapBundle::FromSVGFile("resource/icons/save.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Uloží změny do DB a do .ini souboru"), NULL);

	ATXTB_AtomixToolbar->Realize();

	VB_RomSizer->Add(ATXTB_AtomixToolbar, 0, wxEXPAND, 5);

	LOCTB_LocoToolbar = new wxToolBar(VP_RomScreen, wxID_LOCTBLOCOTOOLBAR, wxDefaultPosition, wxDefaultSize, wxTB_FLAT | wxTB_HORIZONTAL);
	LOCTB_LocoToolbar->Hide();

	LOCT_Exit = LOCTB_LocoToolbar->AddTool(wxID_LOCTEXIT, _("Vrátí se zpět do ROM editoru"), wxBitmapBundle::FromSVGFile("resource/icons/exit.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Zruší úpravy a vrátí se zpět do ROM editoru"), NULL);

	LOCTB_LocoToolbar->AddSeparator();

	LOCT_Select = LOCTB_LocoToolbar->AddTool(wxID_LOCTSELECT, _("Spustí režim výběru"), wxBitmapBundle::FromSVGFile("resource/icons/select.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim výběru a posunu entit"), NULL);

	LOCT_Brush = LOCTB_LocoToolbar->AddTool(wxID_LOCTBRUSH, _("Spustí režim štětce"), wxBitmapBundle::FromSVGFile("resource/icons/brush.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne malování štětcem"), NULL);

	LOCT_Erase = LOCTB_LocoToolbar->AddTool(wxID_LOCTERASE, _("Spustí gumu"), wxBitmapBundle::FromSVGFile("resource/icons/eraser.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim mazání entit (guma)"), NULL);

	LOCT_Fill = LOCTB_LocoToolbar->AddTool(wxID_LOCTFILL, _("Spustí nástroj výplně"), wxBitmapBundle::FromSVGFile("resource/icons/flood_fill.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim výplně"), NULL);

	LOCT_RectangleTool = LOCTB_LocoToolbar->AddTool(wxID_LOCTRECTANGLETOOL, _("Spustí výplň obdélníku"), wxBitmapBundle::FromSVGFile("resource/icons/marquee_select.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim obdélníkové výplně"), NULL);

	LOCT_EyeDropper = LOCTB_LocoToolbar->AddTool(wxID_LOCTEYEDROPPER, _("Spustí kapátko"), wxBitmapBundle::FromSVGFile("resource/icons/eye_dropper.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim kapátka"), NULL);

	LOCTB_LocoToolbar->AddSeparator();

	LOCT_ShowGrid = LOCTB_LocoToolbar->AddTool(wxID_LOCTSHOWGRID, _("Zobrazí mřížku"), wxBitmapBundle::FromSVGFile("resource/icons/grid.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zobrazí mřížku pro při chytávání"), NULL);

	LOCT_SnapToGrid = LOCTB_LocoToolbar->AddTool(wxID_LOCTSNAPTOGRID, _("Zapne přichytávání"), wxBitmapBundle::FromSVGFile("resource/icons/snap_grid.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne přichytávání k mřížce"), NULL);

	LOCTB_LocoToolbar->AddSeparator();

	LOCT_RevertChanges = LOCTB_LocoToolbar->AddTool(wxID_LOCTREVERTCHANGES, _("Obnoví původní soubor"), wxBitmapBundle::FromSVGFile("resource/icons/revert.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Obnoví původní soubor a smaže veškeré úpravy"), NULL);

	LOCTB_LocoToolbar->AddSeparator();

	LOCT_Save = LOCTB_LocoToolbar->AddTool(wxID_LOCTSAVE, _("Uloží změny"), wxBitmapBundle::FromSVGFile("resource/icons/save.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Uloží změny do DB a do .ini souboru"), NULL);

	LOCTB_LocoToolbar->Realize();

	VB_RomSizer->Add(LOCTB_LocoToolbar, 0, wxEXPAND, 5);

	UGHTB_UghToolbar = new wxToolBar(VP_RomScreen, wxID_UGHTBUGHTOOLBAR, wxDefaultPosition, wxDefaultSize, wxTB_FLAT | wxTB_HORIZONTAL);
	UGHTB_UghToolbar->Hide();

	UGHT_Exit = UGHTB_UghToolbar->AddTool(wxID_UGHTEXIT, _("Vrátí se zpět do ROM editoru"), wxBitmapBundle::FromSVGFile("resource/icons/exit.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Zruší úpravy a vrátí se zpět do ROM editoru"), NULL);

	UGHTB_UghToolbar->AddSeparator();

	UGHT_Select = UGHTB_UghToolbar->AddTool(wxID_UGHTSELECT, _("Spustí režim výběru"), wxBitmapBundle::FromSVGFile("resource/icons/select.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim výběru a posunu entit"), NULL);

	UGHT_Brush = UGHTB_UghToolbar->AddTool(wxID_UGHTBRUSH, _("Spustí režim štětce"), wxBitmapBundle::FromSVGFile("resource/icons/brush.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne malování štětcem"), NULL);

	UGHT_Erase = UGHTB_UghToolbar->AddTool(wxID_UGHTERASE, _("Spustí gumu"), wxBitmapBundle::FromSVGFile("resource/icons/eraser.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim mazání entit (guma)"), NULL);

	UGHT_Fill = UGHTB_UghToolbar->AddTool(wxID_UGHTFILL, _("Spustí nástroj výplně"), wxBitmapBundle::FromSVGFile("resource/icons/flood_fill.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim výplně"), NULL);

	UGHT_RectangleTool = UGHTB_UghToolbar->AddTool(wxID_UGHTRECTANGLETOOL, _("Spustí výplň obdélníku"), wxBitmapBundle::FromSVGFile("resource/icons/marquee_select.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim obdélníkové výplně"), NULL);

	UGHT_EyeDropper = UGHTB_UghToolbar->AddTool(wxID_UGHTEYEDROPPER, _("Spustí kapátko"), wxBitmapBundle::FromSVGFile("resource/icons/eye_dropper.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim kapátka"), NULL);

	UGHTB_UghToolbar->AddSeparator();

	UGHT_PersonMode = UGHTB_UghToolbar->AddTool(wxID_UGHTPERSONMODE, _("Spustí umísťování entit"), wxBitmapBundle::FromSVGFile("resource/icons/add_person.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim umístění hráče/postav"), NULL);

	UGHT_DrawBubles = UGHTB_UghToolbar->AddTool(wxID_UGHTDRAWBUBLES, _("Spustí režim kreslení bublin"), wxBitmapBundle::FromSVGFile("resource/icons/draw_bubles.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim kreslení zón bublin"), NULL);

	UGHTB_UghToolbar->AddSeparator();

	UGHT_ShowGrid = UGHTB_UghToolbar->AddTool(wxID_UGHTSHOWGRID, _("Zobrazí mřížku"), wxBitmapBundle::FromSVGFile("resource/icons/grid.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zobrazí mřížku pro při chytávání"), NULL);

	UGHT_SnapToGrid = UGHTB_UghToolbar->AddTool(wxID_UGHTSNAPTOGRID, _("Zapne přichytávání"), wxBitmapBundle::FromSVGFile("resource/icons/snap_grid.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne přichytávání k mřížce"), NULL);

	UGHTB_UghToolbar->AddSeparator();

	UGHT_RevertChanges = UGHTB_UghToolbar->AddTool(wxID_UGHTREVERTCHANGES, _("Obnoví původní soubor"), wxBitmapBundle::FromSVGFile("resource/icons/revert.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Obnoví původní soubor a smaže veškeré úpravy"), NULL);

	UGHTB_UghToolbar->AddSeparator();

	UGHT_Save = UGHTB_UghToolbar->AddTool(wxID_UGHTSAVE, _("Uloží změny"), wxBitmapBundle::FromSVGFile("resource/icons/save.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Uloží změny do DB a do .ini souboru"), NULL);

	UGHTB_UghToolbar->Realize();

	VB_RomSizer->Add(UGHTB_UghToolbar, 0, wxEXPAND, 5);

	BLDTB_BoulderToolbar = new wxToolBar(VP_RomScreen, wxID_BLDTBBOULDERTOOLBAR, wxDefaultPosition, wxDefaultSize, wxTB_FLAT | wxTB_HORIZONTAL);
	BLDTB_BoulderToolbar->Hide();

	BLDT_Exit = BLDTB_BoulderToolbar->AddTool(wxID_BLDTEXIT, _("Vrátí se zpět do ROM editoru"), wxBitmapBundle::FromSVGFile("resource/icons/exit.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Zruší úpravy a vrátí se zpět do ROM editoru"), NULL);

	BLDTB_BoulderToolbar->AddSeparator();

	BLDT_Select = BLDTB_BoulderToolbar->AddTool(wxID_BLDTSELECT, _("Spustí režim výběru"), wxBitmapBundle::FromSVGFile("resource/icons/select.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim výběru a posunu entit"), NULL);

	BLDT_Brush = BLDTB_BoulderToolbar->AddTool(wxID_BLDTBRUSH, _("Spustí režim štětce"), wxBitmapBundle::FromSVGFile("resource/icons/brush.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne malování štětcem"), NULL);

	BLDT_Erase = BLDTB_BoulderToolbar->AddTool(wxID_BLDTERASE, _("Spustí gumu"), wxBitmapBundle::FromSVGFile("resource/icons/eraser.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim mazání entit (guma)"), NULL);

	BLDT_Fill = BLDTB_BoulderToolbar->AddTool(wxID_BLDTFILL, _("Spustí nástroj výplně"), wxBitmapBundle::FromSVGFile("resource/icons/flood_fill.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim výplně"), NULL);

	BLDT_RectangleTool = BLDTB_BoulderToolbar->AddTool(wxID_BLDTRECTANGLETOOL, _("Spustí výplň obdélníku"), wxBitmapBundle::FromSVGFile("resource/icons/marquee_select.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim obdélníkové výplně"), NULL);

	BLDT_EyeDropper = BLDTB_BoulderToolbar->AddTool(wxID_BLDTEYEDROPPER, _("Spustí kapátko"), wxBitmapBundle::FromSVGFile("resource/icons/eye_dropper.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim kapátka"), NULL);

	BLDTB_BoulderToolbar->AddSeparator();

	BLDT_PersonMode = BLDTB_BoulderToolbar->AddTool(wxID_BLDTPERSONMODE, _("Spustí umísťování entit"), wxBitmapBundle::FromSVGFile("resource/icons/add_person.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim umístění hráče"), NULL);

	BLDTB_BoulderToolbar->AddSeparator();

	BLDT_ShowGrid = BLDTB_BoulderToolbar->AddTool(wxID_BLDTSHOWGRID, _("Zobrazí mřížku"), wxBitmapBundle::FromSVGFile("resource/icons/grid.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zobrazí mřížku pro při chytávání"), NULL);

	BLDT_SnapToGrid = BLDTB_BoulderToolbar->AddTool(wxID_BLDTSNAPTOGRID, _("Zapne přichytávání"), wxBitmapBundle::FromSVGFile("resource/icons/snap_grid.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne přichytávání k mřížce"), NULL);

	BLDTB_BoulderToolbar->AddSeparator();

	BLDT_RevertChanges = BLDTB_BoulderToolbar->AddTool(wxID_BLDTREVERTCHANGES, _("Obnoví původní soubor"), wxBitmapBundle::FromSVGFile("resource/icons/revert.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Obnoví původní soubor a smaže veškeré úpravy"), NULL);

	BLDTB_BoulderToolbar->AddSeparator();

	BLDT_Save = BLDTB_BoulderToolbar->AddTool(wxID_BLDTSAVE, _("Uloží změny"), wxBitmapBundle::FromSVGFile("resource/icons/save.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Uloží změny do DB a do .ini souboru"), NULL);

	BLDTB_BoulderToolbar->Realize();

	VB_RomSizer->Add(BLDTB_BoulderToolbar, 0, wxEXPAND, 5);

	ARKTB_ArkToolbar = new wxToolBar(VP_RomScreen, wxID_ARKTBARKTOOLBAR, wxDefaultPosition, wxDefaultSize, wxTB_FLAT | wxTB_HORIZONTAL);
	ARKTB_ArkToolbar->Hide();

	ARKT_Exit = ARKTB_ArkToolbar->AddTool(wxID_ARKTEXIT, _("Vrátí se zpět do ROM editoru"), wxBitmapBundle::FromSVGFile("resource/icons/exit.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Zruší úpravy a vrátí se zpět do ROM editoru"), NULL);

	ARKTB_ArkToolbar->AddSeparator();

	ARKT_Select = ARKTB_ArkToolbar->AddTool(wxID_ARKTSELECT, _("Spustí režim výběru"), wxBitmapBundle::FromSVGFile("resource/icons/select.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim výběru a posunu entit"), NULL);

	ARKT_Brush = ARKTB_ArkToolbar->AddTool(wxID_ARKTBRUSH, _("Spustí režim štětce"), wxBitmapBundle::FromSVGFile("resource/icons/brush.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne malování štětcem"), NULL);

	ARKT_Erase = ARKTB_ArkToolbar->AddTool(wxID_ARKTERASE, _("Spustí gumu"), wxBitmapBundle::FromSVGFile("resource/icons/eraser.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim mazání entit (guma)"), NULL);

	ARKT_Fill = ARKTB_ArkToolbar->AddTool(wxID_ARKTFILL, _("Spustí nástroj výplně"), wxBitmapBundle::FromSVGFile("resource/icons/flood_fill.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim výplně"), NULL);

	ARKT_RectangleTool = ARKTB_ArkToolbar->AddTool(wxID_ARKTRECTANGLETOOL, _("Spustí výplň obdélníku"), wxBitmapBundle::FromSVGFile("resource/icons/marquee_select.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim obdélníkové výplně"), NULL);

	ARKT_EyeDropper = ARKTB_ArkToolbar->AddTool(wxID_ARKTEYEDROPPER, _("Spustí kapátko"), wxBitmapBundle::FromSVGFile("resource/icons/eye_dropper.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim kapátka"), NULL);

	ARKTB_ArkToolbar->AddSeparator();

	ARKT_ShowGrid = ARKTB_ArkToolbar->AddTool(wxID_ARKTSHOWGRID, _("Zobrazí mřížku"), wxBitmapBundle::FromSVGFile("resource/icons/grid.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zobrazí mřížku pro při chytávání"), NULL);

	ARKT_SnapToGrid = ARKTB_ArkToolbar->AddTool(wxID_ARKTSNAPTOGRID, _("Zapne přichytávání"), wxBitmapBundle::FromSVGFile("resource/icons/snap_grid.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne přichytávání k mřížce"), NULL);

	ARKTB_ArkToolbar->AddSeparator();

	ARKT_RevertChanges = ARKTB_ArkToolbar->AddTool(wxID_ARKTREVERTCHANGES, _("Obnoví původní soubor"), wxBitmapBundle::FromSVGFile("resource/icons/revert.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Obnoví původní soubor a smaže veškeré úpravy"), NULL);

	ARKTB_ArkToolbar->AddSeparator();

	ARKT_Save = ARKTB_ArkToolbar->AddTool(wxID_ARKTSAVE, _("Uloží změny"), wxBitmapBundle::FromSVGFile("resource/icons/save.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Uloží změny do DB a do .ini souboru"), NULL);

	ARKTB_ArkToolbar->Realize();

	VB_RomSizer->Add(ARKTB_ArkToolbar, 0, wxEXPAND, 5);

	QXYTB_QuixyToolbar = new wxToolBar(VP_RomScreen, wxID_QXYTBQUIXYTOOLBAR, wxDefaultPosition, wxDefaultSize, wxTB_FLAT | wxTB_HORIZONTAL);
	QXYTB_QuixyToolbar->Hide();

	QXYT_Exit = QXYTB_QuixyToolbar->AddTool(wxID_QXYTEXIT, _("Vrátí se zpět do ROM editoru"), wxBitmapBundle::FromSVGFile("resource/icons/exit.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Zruší úpravy a vrátí se zpět do ROM editoru"), NULL);

	QXYTB_QuixyToolbar->AddSeparator();

	QXYT_Select = QXYTB_QuixyToolbar->AddTool(wxID_QXYTSELECT, _("Spustí režim výběru"), wxBitmapBundle::FromSVGFile("resource/icons/select.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim výběru a posunu entit"), NULL);

	QXYTB_QuixyToolbar->AddSeparator();

	QXYT_DrawBlock = QXYTB_QuixyToolbar->AddTool(wxID_QXYTDRAWBLOCK, _("Spustí kreslení bloků"), wxBitmapBundle::FromSVGFile("resource/icons/brush.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim kreslení plných bloků"), NULL);

	QXYT_DeleteBlock = QXYTB_QuixyToolbar->AddTool(wxID_QXYTDELETEBLOCK, _("Spustí gumu"), wxBitmapBundle::FromSVGFile("resource/icons/eraser.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim mazání bloků (guma)"), NULL);

	QXYTB_QuixyToolbar->AddSeparator();

	QXYT_ShowGrid = QXYTB_QuixyToolbar->AddTool(wxID_QXYTSHOWGRID, _("Zobrazí mřížku"), wxBitmapBundle::FromSVGFile("resource/icons/grid.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zobrazí mřížku pro při chytávání"), NULL);

	QXYT_SnapToGrid = QXYTB_QuixyToolbar->AddTool(wxID_QXYTSNAPTOGRID, _("Zapne přichytávání"), wxBitmapBundle::FromSVGFile("resource/icons/snap_grid.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne přichytávání k mřížce"), NULL);

	QXYTB_QuixyToolbar->AddSeparator();

	QXYT_RevertChanges = QXYTB_QuixyToolbar->AddTool(wxID_QXYTREVERTCHANGES, _("Obnoví původní soubor"), wxBitmapBundle::FromSVGFile("resource/icons/revert.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Obnoví původní soubor a smaže veškeré úpravy"), NULL);

	QXYTB_QuixyToolbar->AddSeparator();

	QXYT_Save = QXYTB_QuixyToolbar->AddTool(wxID_QXYTSAVE, _("Uloží změny"), wxBitmapBundle::FromSVGFile("resource/icons/save.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Uloží změny do DB a do .ini souboru"), NULL);
	
	QXYTB_QuixyToolbar->Realize();

	VB_RomSizer->Add(QXYTB_QuixyToolbar, 0, wxEXPAND, 5);

	ASTTB_AstroToolbar = new wxToolBar(VP_RomScreen, wxID_ASTTBASTROTOOLBAR, wxDefaultPosition, wxDefaultSize, wxTB_FLAT | wxTB_HORIZONTAL);
	ASTTB_AstroToolbar->Hide();

	ASTT_Exit = ASTTB_AstroToolbar->AddTool(wxID_ASTTEXIT, _("Vrátí se zpět do ROM editoru"), wxBitmapBundle::FromSVGFile("resource/icons/exit.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Zruší úpravy a vrátí se zpět do ROM editoru"), NULL);

	ASTTB_AstroToolbar->AddSeparator();

	ASTT_RevertChanges = ASTTB_AstroToolbar->AddTool(wxID_ASTTREVERTCHANGES, _("Obnoví původní soubor"), wxBitmapBundle::FromSVGFile("resource/icons/revert.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Obnoví původní soubor a smaže veškeré úpravy"), NULL);

	ASTTB_AstroToolbar->AddSeparator();

	ASTT_Save = ASTTB_AstroToolbar->AddTool(wxID_ASTTSAVE, _("Uloží změny"), wxBitmapBundle::FromSVGFile("resource/icons/save.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Uloží změny do DB a do .ini souboru"), NULL);

	ASTTB_AstroToolbar->Realize();

	VB_RomSizer->Add(ASTTB_AstroToolbar, 0, wxEXPAND, 5);

	XQSTB_XQuestToolbar = new wxToolBar(VP_RomScreen, wxID_XQSTBXQUESTTOOLBAR, wxDefaultPosition, wxDefaultSize, wxTB_FLAT | wxTB_HORIZONTAL);
	XQSTB_XQuestToolbar->Hide();

	XQST_Exit = XQSTB_XQuestToolbar->AddTool(wxID_XQSTEXIT, _("Vrátí se zpět do ROM editoru"), wxBitmapBundle::FromSVGFile("resource/icons/exit.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Zruší úpravy a vrátí se zpět do ROM editoru"), NULL);

	XQSTB_XQuestToolbar->AddSeparator();

	XQST_RevertChanges = XQSTB_XQuestToolbar->AddTool(wxID_XQSTREVERTCHANGES, _("Obnoví původní soubor"), wxBitmapBundle::FromSVGFile("resource/icons/revert.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Obnoví původní soubor a smaže veškeré úpravy"), NULL);

	XQSTB_XQuestToolbar->AddSeparator();

	XQST_Save = XQSTB_XQuestToolbar->AddTool(wxID_XQSTSAVE, _("Uloží změny"), wxBitmapBundle::FromSVGFile("resource/icons/save.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Uloží změny do DB a do .ini souboru"), NULL);

	XQSTB_XQuestToolbar->Realize();

	VB_RomSizer->Add(XQSTB_XQuestToolbar, 0, wxEXPAND, 5);

	TPRTB_TapperToolbar = new wxToolBar(VP_RomScreen, wxID_TPRTBTAPPERTOOLBAR, wxDefaultPosition, wxDefaultSize, wxTB_FLAT | wxTB_HORIZONTAL);
	TPRTB_TapperToolbar->Hide();

	TPRT_Exit = TPRTB_TapperToolbar->AddTool(wxID_TPRTEXIT, _("Vrátí se zpět do ROM editoru"), wxBitmapBundle::FromSVGFile("resource/icons/exit.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Zruší úpravy a vrátí se zpět do ROM editoru"), NULL);

	TPRTB_TapperToolbar->AddSeparator();

	TPRT_RevertChanges = TPRTB_TapperToolbar->AddTool(wxID_TPRTREVERTCHANGES, _("Obnoví původní soubor"), wxBitmapBundle::FromSVGFile("resource/icons/revert.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Obnoví původní soubor a smaže veškeré úpravy"), NULL);

	TPRTB_TapperToolbar->AddSeparator();

	TPRT_Save = TPRTB_TapperToolbar->AddTool(wxID_TPRTSAVE, _("Uloží změny"), wxBitmapBundle::FromSVGFile("resource/icons/save.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Uloží změny do DB a do .ini souboru"), NULL);

	TPRTB_TapperToolbar->Realize();

	VB_RomSizer->Add(TPRTB_TapperToolbar, 0, wxEXPAND, 5);

	QMTB_QuickmaniaToolbar = new wxToolBar(VP_RomScreen, wxID_QMTBQUICKMANIATOOLBAR, wxDefaultPosition, wxDefaultSize, wxTB_FLAT | wxTB_HORIZONTAL);
	QMTB_QuickmaniaToolbar->Hide();

	QMT_Exit = QMTB_QuickmaniaToolbar->AddTool(wxID_QMTEXIT, _("Vrátí se zpět do ROM editoru"), wxBitmapBundle::FromSVGFile("resource/icons/exit.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Zruší úpravy a vrátí se zpět do ROM editoru"), NULL);

	QMTB_QuickmaniaToolbar->AddSeparator();

	QMT_RevertChanges = QMTB_QuickmaniaToolbar->AddTool(wxID_QMTREVERTCHANGES, _("Obnoví původní soubor"), wxBitmapBundle::FromSVGFile("resource/icons/revert.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Obnoví původní soubor a smaže veškeré úpravy"), NULL);

	QMTB_QuickmaniaToolbar->AddSeparator();

	QMT_Save = QMTB_QuickmaniaToolbar->AddTool(wxID_QMTSAVE, _("Uloží změny"), wxBitmapBundle::FromSVGFile("resource/icons/save.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Uloží změny do DB a do .ini souboru"), NULL);

	QMTB_QuickmaniaToolbar->Realize();

	VB_RomSizer->Add(QMTB_QuickmaniaToolbar, 0, wxEXPAND, 5);

	EXETB_ExeMiniGamesToolbar = new wxToolBar(VP_RomScreen, wxID_EXETBEXEMINIGAMESTOOLBAR, wxDefaultPosition, wxDefaultSize, wxTB_FLAT | wxTB_HORIZONTAL);
	EXETB_ExeMiniGamesToolbar->Hide();

	EXET_Exit = EXETB_ExeMiniGamesToolbar->AddTool(wxID_EXETEXIT, _("Vrátí se zpět do ROM editoru"), wxBitmapBundle::FromSVGFile("resource/icons/exit.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Zruší úpravy a vrátí se zpět do ROM editoru"), NULL);

	EXETB_ExeMiniGamesToolbar->AddSeparator();

	EXET_RevertChanges = EXETB_ExeMiniGamesToolbar->AddTool(wxID_EXETREVERTCHANGES, _("Obnoví původní soubor"), wxBitmapBundle::FromSVGFile("resource/icons/revert.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Obnoví původní soubor a smaže veškeré úpravy"), NULL);

	EXETB_ExeMiniGamesToolbar->AddSeparator();

	EXET_Save = EXETB_ExeMiniGamesToolbar->AddTool(wxID_EXETSAVE, _("Uloží změny"), wxBitmapBundle::FromSVGFile("resource/icons/save.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Uloží změny do DB a do .ini souboru"), NULL);

	EXETB_ExeMiniGamesToolbar->Realize();

	VB_RomSizer->Add(EXETB_ExeMiniGamesToolbar, 0, wxEXPAND, 5);

	MTHTB_MathToolbar = new wxToolBar(VP_RomScreen, wxID_MTHTBMATHTOOLBAR, wxDefaultPosition, wxDefaultSize, wxTB_FLAT | wxTB_HORIZONTAL);
	MTHTB_MathToolbar->Hide();

	MTHT_Exit = MTHTB_MathToolbar->AddTool(wxID_MTHTEXIT, _("Vrátí se zpět do ROM editoru"), wxBitmapBundle::FromSVGFile("resource/icons/exit.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Zruší úpravy a vrátí se zpět do ROM editoru"), NULL);

	MTHTB_MathToolbar->AddSeparator();

	MTHT_RevertChanges = MTHTB_MathToolbar->AddTool(wxID_MTHTREVERTCHANGES, _("Obnoví původní soubor"), wxBitmapBundle::FromSVGFile("resource/icons/revert.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Obnoví původní soubor a smaže veškeré úpravy"), NULL);

	MTHTB_MathToolbar->AddSeparator();

	MTHT_Save = MTHTB_MathToolbar->AddTool(wxID_MTHTSAVE, _("Uloží změny"), wxBitmapBundle::FromSVGFile("resource/icons/save.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Uloží změny do DB a do .ini souboru"), NULL);

	MTHTB_MathToolbar->Realize();

	VB_RomSizer->Add(MTHTB_MathToolbar, 0, wxEXPAND, 5);

	PMSTB_PoemsToolbar = new wxToolBar(VP_RomScreen, wxID_PMSTBPOEMSTOOLBAR, wxDefaultPosition, wxDefaultSize, wxTB_FLAT | wxTB_HORIZONTAL);
	PMSTB_PoemsToolbar->Hide();

	PMST_Exit = PMSTB_PoemsToolbar->AddTool(wxID_PMSTEXIT, _("Vrátí se zpět do ROM editoru"), wxBitmapBundle::FromSVGFile("resource/icons/exit.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Zruší úpravy a vrátí se zpět do ROM editoru"), NULL);

	PMSTB_PoemsToolbar->AddSeparator();

	PMST_RevertChanges = PMSTB_PoemsToolbar->AddTool(wxID_PMSTREVERTCHANGES, _("Obnoví původní soubor"), wxBitmapBundle::FromSVGFile("resource/icons/revert.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Obnoví původní soubor a smaže veškeré úpravy"), NULL);

	PMSTB_PoemsToolbar->AddSeparator();

	PMST_Save = PMSTB_PoemsToolbar->AddTool(wxID_PMSTSAVE, _("Uloží změny"), wxBitmapBundle::FromSVGFile("resource/icons/save.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Uloží změny do DB a do .ini souboru"), NULL);

	PMSTB_PoemsToolbar->Realize();

	VB_RomSizer->Add(PMSTB_PoemsToolbar, 0, wxEXPAND, 5);

	ZEMTB_ZemepisToolbar = new wxToolBar(VP_RomScreen, wxID_ZEMTBZEMEPISTOOLBAR, wxDefaultPosition, wxDefaultSize, wxTB_FLAT | wxTB_HORIZONTAL);
	ZEMTB_ZemepisToolbar->Hide();

	ZEMT_Exit = ZEMTB_ZemepisToolbar->AddTool(wxID_ZEMTEXIT, _("Vrátí se zpět do ROM editoru"), wxBitmapBundle::FromSVGFile("resource/icons/exit.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Zruší úpravy a vrátí se zpět do ROM editoru"), NULL);

	ZEMTB_ZemepisToolbar->AddSeparator();

	ZEMT_Select = ZEMTB_ZemepisToolbar->AddTool(wxID_ZEMTSELECT, _("Spustí režim výběru"), wxBitmapBundle::FromSVGFile("resource/icons/select.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim výběru a posunu entit"), NULL);

	ZEMT_AddPoint = ZEMTB_ZemepisToolbar->AddTool(wxID_ZEMTADDPOINT, _("Spustí režim přidání bodů"), wxBitmapBundle::FromSVGFile("resource/icons/add_point.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim přidání bodu do mapy"), NULL);

	ZEMT_RemovePoint = ZEMTB_ZemepisToolbar->AddTool(wxID_ZEMTREMOVEPOINT, _("Smaže vybraný bod"), wxBitmapBundle::FromSVGFile("resource/icons/remove_point.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Odebere vybraný bod z mapy"), NULL);

	ZEMTB_ZemepisToolbar->AddSeparator();

	ZEMT_ShowGrid = ZEMTB_ZemepisToolbar->AddTool(wxID_ZEMTSHOWGRID, _("Zobrazí mřížku"), wxBitmapBundle::FromSVGFile("resource/icons/grid.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zobrazí mřížku pro při chytávání"), NULL);

	ZEMT_SnapToGrid = ZEMTB_ZemepisToolbar->AddTool(wxID_ZEMTSNAPTOGRID, _("Zapne přichytávání"), wxBitmapBundle::FromSVGFile("resource/icons/snap_grid.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne přichytávání k mřížce"), NULL);

	ZEMTB_ZemepisToolbar->AddSeparator();

	ZEMT_RevertChanges = ZEMTB_ZemepisToolbar->AddTool(wxID_ZEMTREVERTCHANGES, _("Obnoví původní soubor"), wxBitmapBundle::FromSVGFile("resource/icons/revert.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Obnoví původní soubor a smaže veškeré úpravy"), NULL);

	ZEMTB_ZemepisToolbar->AddSeparator();

	ZEMT_Save = ZEMTB_ZemepisToolbar->AddTool(wxID_ZEMTSAVE, _("Uloží změny"), wxBitmapBundle::FromSVGFile("resource/icons/save.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Uloží změny do DB a do .ini souboru"), NULL);

	ZEMTB_ZemepisToolbar->Realize();

	VB_RomSizer->Add(ZEMTB_ZemepisToolbar, 0, wxEXPAND, 5);

	OMLTB_OmalToolbar = new wxToolBar(VP_RomScreen, wxID_OMLTBOMALTOOLBAR, wxDefaultPosition, wxDefaultSize, wxTB_FLAT | wxTB_HORIZONTAL);
	OMLTB_OmalToolbar->Hide();

	OMLT_Exit = OMLTB_OmalToolbar->AddTool(wxID_OMLTEXIT, _("Vrátí se zpět do ROM editoru"), wxBitmapBundle::FromSVGFile("resource/icons/exit.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Zruší úpravy a vrátí se zpět do ROM editoru"), NULL);

	OMLTB_OmalToolbar->AddSeparator();

	OMLT_Select = OMLTB_OmalToolbar->AddTool(wxID_OMLTSELECT, _("Spustí režim výběru"), wxBitmapBundle::FromSVGFile("resource/icons/select.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim výběru segmentů"), NULL);

	OMLT_Paint = OMLTB_OmalToolbar->AddTool(wxID_OMLTPAINT, _("Spustí režim náhledu barvy"), wxBitmapBundle::FromSVGFile("resource/icons/brush.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim náhledu barvy pro daný segment"), NULL);

	OMLT_EyeDropper = OMLTB_OmalToolbar->AddTool(wxID_OMLTEYEDROPPER, _("Spustí kapátko"), wxBitmapBundle::FromSVGFile("resource/icons/eye_dropper.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim kapátka"), NULL);

	OMLTB_OmalToolbar->AddSeparator();

	OMLT_RevertChanges = OMLTB_OmalToolbar->AddTool(wxID_OMLTREVERTCHANGES, _("Obnoví původní soubor"), wxBitmapBundle::FromSVGFile("resource/icons/revert.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Obnoví původní soubor a smaže veškeré úpravy"), NULL);

	OMLTB_OmalToolbar->AddSeparator();

	OMLT_Save = OMLTB_OmalToolbar->AddTool(wxID_OMLTSAVE, _("Uloží změny"), wxBitmapBundle::FromSVGFile("resource/icons/save.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Uloží změny do DB a do .ini souboru"), NULL);

	OMLTB_OmalToolbar->Realize();

	VB_RomSizer->Add(OMLTB_OmalToolbar, 0, wxEXPAND, 5);

	KSTTB_KsichtyToolbar = new wxToolBar(VP_RomScreen, wxID_KSTTBKSICHTYTOOLBAR, wxDefaultPosition, wxDefaultSize, wxTB_FLAT | wxTB_HORIZONTAL);
	KSTTB_KsichtyToolbar->Hide();

	KSTT_Exit = KSTTB_KsichtyToolbar->AddTool(wxID_KSTTEXIT, _("Vrátí se zpět do ROM editoru"), wxBitmapBundle::FromSVGFile("resource/icons/exit.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Zruší úpravy a vrátí se zpět do ROM editoru"), NULL);

	KSTTB_KsichtyToolbar->AddSeparator();

	KSTT_RevertChanges = KSTTB_KsichtyToolbar->AddTool(wxID_KSTTREVERTCHANGES, _("Obnoví původní soubor"), wxBitmapBundle::FromSVGFile("resource/icons/revert.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Obnoví původní soubor a smaže veškeré úpravy"), NULL);

	KSTTB_KsichtyToolbar->AddSeparator();

	KSTT_Save = KSTTB_KsichtyToolbar->AddTool(wxID_KSTTSAVE, _("Uloží změny"), wxBitmapBundle::FromSVGFile("resource/icons/save.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Uloží změny do DB a do .ini souboru"), NULL);

	KSTTB_KsichtyToolbar->Realize();

	VB_RomSizer->Add(KSTTB_KsichtyToolbar, 0, wxEXPAND, 5);

	PEXTB_PexesoToolbar = new wxToolBar(VP_RomScreen, wxID_PEXTBPEXESOTOOLBAR, wxDefaultPosition, wxDefaultSize, wxTB_FLAT | wxTB_HORIZONTAL);
	PEXTB_PexesoToolbar->Hide();

	PEXT_Exit = PEXTB_PexesoToolbar->AddTool(wxID_PEXTEXIT, _("Vrátí se zpět do ROM editoru"), wxBitmapBundle::FromSVGFile("resource/icons/exit.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Zruší úpravy a vrátí se zpět do ROM editoru"), NULL);

	PEXTB_PexesoToolbar->AddSeparator();

	PEXT_Select = PEXTB_PexesoToolbar->AddTool(wxID_PEXTSELECT, _("Spustí režim výběru"), wxBitmapBundle::FromSVGFile("resource/icons/select.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim výběru a posunu entit"), NULL);

	PEXT_ShowPex = PEXTB_PexesoToolbar->AddTool(wxID_PEXTSHOWPEX, _("Zobrazí pexeso"), wxBitmapBundle::FromSVGFile("resource/icons/visibility_on.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zobrazí fotky pexesa"), NULL);

	PEXT_HidePex = PEXTB_PexesoToolbar->AddTool(wxID_PEXTHIDEPEX, _("Skryje pexese"), wxBitmapBundle::FromSVGFile("resource/icons/visibility_off.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Skryje fotky pexesa"), NULL);

	PEXTB_PexesoToolbar->AddSeparator();

	PEXT_RevertChanges = PEXTB_PexesoToolbar->AddTool(wxID_PEXTREVERTCHANGES, _("Obnoví původní soubor"), wxBitmapBundle::FromSVGFile("resource/icons/revert.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Obnoví původní soubor a smaže veškeré úpravy"), NULL);

	PEXTB_PexesoToolbar->AddSeparator();

	PEXT_Save = PEXTB_PexesoToolbar->AddTool(wxID_PEXTSAVE, _("Uloží změny"), wxBitmapBundle::FromSVGFile("resource/icons/save.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Uloží změny do DB a do .ini souboru"), NULL);

	PEXTB_PexesoToolbar->Realize();

	VB_RomSizer->Add(PEXTB_PexesoToolbar, 0, wxEXPAND, 5);

	PUZTB_PuzzleToolbar = new wxToolBar(VP_RomScreen, wxID_PUZTBPUZZLETOOLBAR, wxDefaultPosition, wxDefaultSize, wxTB_FLAT | wxTB_HORIZONTAL);
	PUZTB_PuzzleToolbar->Hide();

	PUZT_Exit = PUZTB_PuzzleToolbar->AddTool(wxID_PUZTEXIT, _("Vrátí se zpět do ROM editoru"), wxBitmapBundle::FromSVGFile("resource/icons/exit.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Zruší úpravy a vrátí se zpět do ROM editoru"), NULL);

	PUZTB_PuzzleToolbar->AddSeparator();

	PUZT_Select = PUZTB_PuzzleToolbar->AddTool(wxID_PUZTSELECT, _("Spustí režim výběru"), wxBitmapBundle::FromSVGFile("resource/icons/select.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim výběru a posunu čar"), NULL);

	PUZT_Cut = PUZTB_PuzzleToolbar->AddTool(wxID_PUZTCUT, _("Spustí režim řezání"), wxBitmapBundle::FromSVGFile("resource/icons/cut.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim řezu obrázku"), NULL);

	PUZT_RectangleCut = PUZTB_PuzzleToolbar->AddTool(wxID_PUZTRECTANGLECUT, _("Spustí režim řezu čtverec/obdélník"), wxBitmapBundle::FromSVGFile("resource/icons/marquee_select.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim řezu tvarem: čtverec/obdálník"), NULL);

	PUZTB_PuzzleToolbar->AddSeparator();

	PUZT_Ruller = PUZTB_PuzzleToolbar->AddTool(wxID_PUZTRULLER, _("Spustí pravítka"), wxBitmapBundle::FromSVGFile("resource/icons/rulers.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne pravítka"), NULL);

	PUZTB_PuzzleToolbar->AddSeparator();

	PUZT_ShowGrid = PUZTB_PuzzleToolbar->AddTool(wxID_PUZTSHOWGRID, _("Zobrazí mřížku"), wxBitmapBundle::FromSVGFile("resource/icons/grid.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zobrazí mřížku pro při chytávání"), NULL);

	PUZT_SnapToGrid = PUZTB_PuzzleToolbar->AddTool(wxID_PUZTSNAPTOGRID, _("Zapne přichytávání"), wxBitmapBundle::FromSVGFile("resource/icons/snap_grid.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne přichytávání k mřížce"), NULL);

	PUZTB_PuzzleToolbar->AddSeparator();

	PUZT_RevertChanges = PUZTB_PuzzleToolbar->AddTool(wxID_PUZTREVERTCHANGES, _("Obnoví původní soubor"), wxBitmapBundle::FromSVGFile("resource/icons/revert.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Obnoví původní soubor a smaže veškeré úpravy"), NULL);

	PUZTB_PuzzleToolbar->AddSeparator();

	PUZT_Save = PUZTB_PuzzleToolbar->AddTool(wxID_PUZTSAVE, _("Uloží změny"), wxBitmapBundle::FromSVGFile("resource/icons/save.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Uloží změny do DB a do .ini souboru"), NULL);

	PUZTB_PuzzleToolbar->Realize();

	VB_RomSizer->Add(PUZTB_PuzzleToolbar, 0, wxEXPAND, 5);

	PUZ2TB_Puzzle2Toolbar = new wxToolBar(VP_RomScreen, wxID_PUZ2TBPUZZLE2TOOLBAR, wxDefaultPosition, wxDefaultSize, wxTB_FLAT | wxTB_HORIZONTAL);
	PUZ2TB_Puzzle2Toolbar->Hide();

	PUZ2T_Exit = PUZ2TB_Puzzle2Toolbar->AddTool(wxID_PUZ2TEXIT, _("Vrátí se zpět do ROM editoru"), wxBitmapBundle::FromSVGFile("resource/icons/exit.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Zruší úpravy a vrátí se zpět do ROM editoru"), NULL);

	PUZ2TB_Puzzle2Toolbar->AddSeparator();

	PUZ2T_Select = PUZ2TB_Puzzle2Toolbar->AddTool(wxID_PUZ2TSELECT, _("Spustí režim výběru"), wxBitmapBundle::FromSVGFile("resource/icons/select.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim výběru"), NULL);

	PUZ2T_Debug = PUZ2TB_Puzzle2Toolbar->AddTool(wxID_PUZ2TDEBUG, _("Spustí režim náhledu souřadnic"), wxBitmapBundle::FromSVGFile("resource/icons/tooltip.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Spustí režim náhledu souřadnic dílků"), NULL);

	PUZ2TB_Puzzle2Toolbar->AddSeparator();

	PUZ2T_AddSpr = PUZ2TB_Puzzle2Toolbar->AddTool(wxID_PUZ2TADDSPR, _("Spustí režim přidávání dílků"), wxBitmapBundle::FromSVGFile("resource/icons/add.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim přidání dílků do okna hry"), NULL);

	PUZ2T_SprOffset = PUZ2TB_Puzzle2Toolbar->AddTool(wxID_PUZ2TSPROFFSET, _("Spustí režim souřadnic dílků"), wxBitmapBundle::FromSVGFile("resource/icons/offset.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim posunu souřadnic dílků"), NULL);

	PUZ2TB_Puzzle2Toolbar->AddSeparator();

	PUZ2T_Ruller = PUZ2TB_Puzzle2Toolbar->AddTool(wxID_PUZ2TRULLER, _("Spustí pravítka"), wxBitmapBundle::FromSVGFile("resource/icons/rulers.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne pravítka"), NULL);

	PUZ2TB_Puzzle2Toolbar->AddSeparator();

	PUZ2T_ShowGrid = PUZ2TB_Puzzle2Toolbar->AddTool(wxID_PUZ2TSHOWGRID, _("Zobrazí mřížku"), wxBitmapBundle::FromSVGFile("resource/icons/grid.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zobrazí mřížku pro při chytávání"), NULL);

	PUZ2T_SnapToGrid = PUZ2TB_Puzzle2Toolbar->AddTool(wxID_PUZ2TSNAPTOGRID, _("Zapne přichytávání"), wxBitmapBundle::FromSVGFile("resource/icons/snap_grid.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne přichytávání k mřížce"), NULL);

	PUZ2TB_Puzzle2Toolbar->AddSeparator();

	PUZ2T_RevertChanges = PUZ2TB_Puzzle2Toolbar->AddTool(wxID_PUZ2TREVERTCHANGES, _("Obnoví původní soubor"), wxBitmapBundle::FromSVGFile("resource/icons/revert.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Obnoví původní soubor a smaže veškeré úpravy"), NULL);

	PUZ2TB_Puzzle2Toolbar->AddSeparator();

	PUZ2T_Save = PUZ2TB_Puzzle2Toolbar->AddTool(wxID_PUZ2TSAVE, _("Uloží změny"), wxBitmapBundle::FromSVGFile("resource/icons/save.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Uloží změny do DB a do .ini souboru"), NULL);

	PUZ2TB_Puzzle2Toolbar->Realize();

	VB_RomSizer->Add(PUZ2TB_Puzzle2Toolbar, 0, wxEXPAND, 5);

	PUZ3DTB_Puzzle3dToolbar = new wxToolBar(VP_RomScreen, wxID_PUZ3DTBPUZZLE3DTOOLBAR, wxDefaultPosition, wxDefaultSize, wxTB_FLAT | wxTB_HORIZONTAL);
	PUZ3DTB_Puzzle3dToolbar->Hide();

	PUZ3DT_Exit = PUZ3DTB_Puzzle3dToolbar->AddTool(wxID_PUZ3DTEXIT, _("Vrátí se zpět do ROM editoru"), wxBitmapBundle::FromSVGFile("resource/icons/exit.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Zruší úpravy a vrátí se zpět do ROM editoru"), NULL);

	PUZ3DTB_Puzzle3dToolbar->AddSeparator();

	PUZ3DT_Select = PUZ3DTB_Puzzle3dToolbar->AddTool(wxID_PUZ3DTSELECT, _("Spustí režim výběru"), wxBitmapBundle::FromSVGFile("resource/icons/select.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim výběru"), NULL);

	PUZ3DT_Brush = PUZ3DTB_Puzzle3dToolbar->AddTool(wxID_PUZ3DTBRUSH, _("Spustí režim štětce"), wxBitmapBundle::FromSVGFile("resource/icons/brush.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim umisťování bloků"), NULL);

	PUZ3DT_Swap = PUZ3DTB_Puzzle3dToolbar->AddTool(wxID_PUZ3DTSWAP, _("Spustí režim výměny bloků"), wxBitmapBundle::FromSVGFile("resource/icons/swap.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim výmění bloků ve slotech mezi sebou"), NULL);

	PUZ3DT_Grid = PUZ3DTB_Puzzle3dToolbar->AddTool(wxID_PUZ3DGRID, _("Spustí decentní mřížku"), wxBitmapBundle::FromSVGFile("resource/icons/grid_small.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne decentní mřízku pro boxy"), NULL);

	PUZ3DT_Erase = PUZ3DTB_Puzzle3dToolbar->AddTool(wxID_PUZ3DTERASE, _("Spustí gumu"), wxBitmapBundle::FromSVGFile("resource/icons/eraser.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim mazání entit (guma)Zapne režim mazání entit (guma)"), NULL);

	PUZ3DT_Debug = PUZ3DTB_Puzzle3dToolbar->AddTool(wxID_PUZ3DTDEBUG, _("Spustí režim náhledu souřadnic"), wxBitmapBundle::FromSVGFile("resource/icons/tooltip.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Spustí režim náhledu souřadnic dílků"), NULL);

	PUZ3DTB_Puzzle3dToolbar->AddSeparator();

	PUZ3DT_RotateLeft = PUZ3DTB_Puzzle3dToolbar->AddTool(wxID_PUZ3DTROTATELEFT, _("Otočí model o 90°"), wxBitmapBundle::FromSVGFile("resource/icons/rotate_left.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Otočí model doleva o 90°"), NULL);

	PUZ3D_RotateRight = PUZ3DTB_Puzzle3dToolbar->AddTool(wxID_PUZ3DTROTATERIGHT, _("Otočí model o 90°"), wxBitmapBundle::FromSVGFile("resource/icons/rotate_right.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Otočí model o 90° doprava"), NULL);

	PUZ3DTB_Puzzle3dToolbar->AddSeparator();

	PUZ3DT_Ruller = PUZ3DTB_Puzzle3dToolbar->AddTool(wxID_PUZ3DTRULLER, _("Spustí pravítka"), wxBitmapBundle::FromSVGFile("resource/icons/rulers.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne pravítka"), NULL);

	PUZ3DTB_Puzzle3dToolbar->AddSeparator();

	PUZ3DT_RevertChanges = PUZ3DTB_Puzzle3dToolbar->AddTool(wxID_PUZ3DTREVERTCHANGES, _("Obnoví původní soubor"), wxBitmapBundle::FromSVGFile("resource/icons/revert.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Obnoví původní soubor a smaže veškeré úpravy"), NULL);

	PUZ3DTB_Puzzle3dToolbar->AddSeparator();

	PUZ3DT_Save = PUZ3DTB_Puzzle3dToolbar->AddTool(wxID_PUZ3DTSAVE, _("Uloží změny"), wxBitmapBundle::FromSVGFile("resource/icons/save.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Uloží změny do DB a do .ini souboru"), NULL);

	PUZ3DTB_Puzzle3dToolbar->Realize();

	VB_RomSizer->Add(PUZ3DTB_Puzzle3dToolbar, 0, wxEXPAND, 5);

	KRZTB_KrizovkaToolbar = new wxToolBar(VP_RomScreen, wxID_KRZTBKRIZOVKATOOLBAR, wxDefaultPosition, wxDefaultSize, wxTB_FLAT | wxTB_HORIZONTAL);
	KRZTB_KrizovkaToolbar->Hide();

	KRZT_Exit = KRZTB_KrizovkaToolbar->AddTool(wxID_KRZTEXIT, _("Vrátí se zpět do ROM editoru"), wxBitmapBundle::FromSVGFile("resource/icons/select.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Zruší úpravy a vrátí se zpět do ROM editoru"), NULL);

	KRZTB_KrizovkaToolbar->AddSeparator();

	KRZT_Select = KRZTB_KrizovkaToolbar->AddTool(wxID_KRZTSELECT, _("Spustí režim výběru"), wxBitmapBundle::FromSVGFile("resource/icons/select.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim výběru"), NULL);

	KRZT_Add = KRZTB_KrizovkaToolbar->AddTool(wxID_KRZTADD, _("Spustí režim přidání slov"), wxBitmapBundle::FromSVGFile("resource/icons/add.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Zapne režim přidání nového slova"), NULL);

	KRZT_Delete = KRZTB_KrizovkaToolbar->AddTool(wxID_KRZTDELETE, _("Spustí režim mazání"), wxBitmapBundle::FromSVGFile("resource/icons/delete.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Zapne režim mazání slov"), NULL);

	KRZTB_KrizovkaToolbar->AddSeparator();

	KRZT_RevertChanges = KRZTB_KrizovkaToolbar->AddTool(wxID_KRZTREVERTCHANGES, _("Obnoví původní soubor"), wxBitmapBundle::FromSVGFile("resource/icons/revert.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Obnoví původní soubor a smaže veškeré úpravy"), NULL);

	KRZTB_KrizovkaToolbar->AddSeparator();

	KRZT_Save = KRZTB_KrizovkaToolbar->AddTool(wxID_KRZTSAVE, _("Uloží změny"), wxBitmapBundle::FromSVGFile("resource/icons/save.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Uloží změny do DB a do .ini souboru"), NULL);

	KRZTB_KrizovkaToolbar->Realize();

	VB_RomSizer->Add(KRZTB_KrizovkaToolbar, 0, wxEXPAND, 5);

	ENGTB_EnglishToolbar = new wxToolBar(VP_RomScreen, wxID_ENGTBENGLISHTOOLBAR, wxDefaultPosition, wxDefaultSize, wxTB_FLAT | wxTB_HORIZONTAL);
	ENGTB_EnglishToolbar->Hide();

	ENGT_Exit = ENGTB_EnglishToolbar->AddTool(wxID_ENGTEXIT, _("Vrátí se zpět do ROM editoru"), wxBitmapBundle::FromSVGFile("resource/icons/select.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Zruší úpravy a vrátí se zpět do ROM editoru"), NULL);

	ENGTB_EnglishToolbar->AddSeparator();

	ENGT_Select = ENGTB_EnglishToolbar->AddTool(wxID_ENGTSELECT, _("Spustí režim výběru"), wxBitmapBundle::FromSVGFile("resource/icons/select.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim výběru"), NULL);

	ENGT_Add = ENGTB_EnglishToolbar->AddTool(wxID_ENGTADD, _("Spustí režim přidání slov"), wxBitmapBundle::FromSVGFile("resource/icons/add.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Zapne režim přidání nového slova"), NULL);

	ENGT_Delete = ENGTB_EnglishToolbar->AddTool(wxID_ENGTDELETE, _("Spustí režim mazání"), wxBitmapBundle::FromSVGFile("resource/icons/delete.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Zapne režim mazání slov"), NULL);

	ENGTB_EnglishToolbar->AddSeparator();

	ENGT_RevertChanges = ENGTB_EnglishToolbar->AddTool(wxID_ENGTREVERTCHANGES, _("Obnoví původní soubor"), wxBitmapBundle::FromSVGFile("resource/icons/revert.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Obnoví původní soubor a smaže veškeré úpravy"), NULL);

	ENGTB_EnglishToolbar->AddSeparator();

	ENGT_Save = ENGTB_EnglishToolbar->AddTool(wxID_ENGTSAVE, _("Uloží změny"), wxBitmapBundle::FromSVGFile("resource/icons/save.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Uloží změny do DB a do .ini souboru"), NULL);

	ENGTB_EnglishToolbar->Realize();

	VB_RomSizer->Add(ENGTB_EnglishToolbar, 0, wxEXPAND, 5);

	MMTB_MainMenuToolbar = new wxToolBar(VP_RomScreen, wxID_MMTBMAINMENUTOOLBAR, wxDefaultPosition, wxDefaultSize, wxTB_FLAT | wxTB_HORIZONTAL);
	MMTB_MainMenuToolbar->Hide();

	MMT_Exit = MMTB_MainMenuToolbar->AddTool(wxID_MMTEXIT, _("Vrátí se zpět do ROM editoru"), wxBitmapBundle::FromSVGFile("resource/icons/select.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Zruší úpravy a vrátí se zpět do ROM editoru"), NULL);

	MMTB_MainMenuToolbar->AddSeparator();

	MMT_Select = MMTB_MainMenuToolbar->AddTool(wxID_MMTSELECT, _("Spustí režim výběru"), wxBitmapBundle::FromSVGFile("resource/icons/select.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim výběru"), NULL);

	MMT_Add = MMTB_MainMenuToolbar->AddTool(wxID_MMTADD, _("Spustí režim přidání ikon"), wxBitmapBundle::FromSVGFile("resource/icons/add.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim přidání nové ikony"), NULL);

	MMT_Delete = MMTB_MainMenuToolbar->AddTool(wxID_MMTDELETE, _("Spustí režim mazání ikon"), wxBitmapBundle::FromSVGFile("resource/icons/delete.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Zapne režim mazání ikon"), NULL);

	MMTB_MainMenuToolbar->AddSeparator();

	MMT_ShowGrid = MMTB_MainMenuToolbar->AddTool(wxID_MMTSHOWGRID, _("Zobrazí mřížku"), wxBitmapBundle::FromSVGFile("resource/icons/grid.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zobrazí mřížku pro při chytávání"), NULL);

	MMT_SnapToGrid = MMTB_MainMenuToolbar->AddTool(wxID_MMTSNAPTOGRID, _("Zapne přichytávání"), wxBitmapBundle::FromSVGFile("resource/icons/snap_grid.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne přichytávání k mřížce"), NULL);

	MMTB_MainMenuToolbar->AddSeparator();

	MMT_RevertChanges = MMTB_MainMenuToolbar->AddTool(wxID_MMTREVERTCHANGES, _("Obnoví původní soubor"), wxBitmapBundle::FromSVGFile("resource/icons/revert.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Obnoví původní soubor a smaže veškeré úpravy"), NULL);

	MMTB_MainMenuToolbar->AddSeparator();

	MMT_Save = MMTB_MainMenuToolbar->AddTool(wxID_MMTSAVE, _("Uloží změny"), wxBitmapBundle::FromSVGFile("resource/icons/save.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Uloží změny do DB a do .ini souboru"), NULL);

	MMTB_MainMenuToolbar->Realize();

	VB_RomSizer->Add(MMTB_MainMenuToolbar, 0, wxEXPAND, 5);

	MM2TB_MainMenuToolbar = new wxToolBar(VP_RomScreen, wxID_MM2TBMAINMENU2TOOLBAR, wxDefaultPosition, wxDefaultSize, wxTB_FLAT | wxTB_HORIZONTAL);
	MM2TB_MainMenuToolbar->Hide();

	MM2T_Exit = MM2TB_MainMenuToolbar->AddTool(wxID_MM2TEXIT, _("Vrátí se zpět do ROM editoru"), wxBitmapBundle::FromSVGFile("resource/icons/select.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Zruší úpravy a vrátí se zpět do ROM editoru"), NULL);

	MM2TB_MainMenuToolbar->AddSeparator();

	MM2T_Select = MM2TB_MainMenuToolbar->AddTool(wxID_MM2TSELECT, _("Spustí režim výběru"), wxBitmapBundle::FromSVGFile("resource/icons/select.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim výběru"), NULL);

	MM2T_Add = MM2TB_MainMenuToolbar->AddTool(wxID_MM2TADD, _("Spustí režim přidání slov"), wxBitmapBundle::FromSVGFile("resource/icons/add.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim přidání nové ikony"), NULL);

	MM2T_Delete = MM2TB_MainMenuToolbar->AddTool(wxID_MM2TDELETE, _("Spustí režim mazání"), wxBitmapBundle::FromSVGFile("resource/icons/delete.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Zapne režim mazání ikony"), NULL);

	MM2TB_MainMenuToolbar->AddSeparator();

	MM2T_RevertChanges = MM2TB_MainMenuToolbar->AddTool(wxID_MM2TREVERTCHANGES, _("Obnoví původní soubor"), wxBitmapBundle::FromSVGFile("resource/icons/revert.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Obnoví původní soubor a smaže veškeré úpravy"), NULL);

	MM2TB_MainMenuToolbar->AddSeparator();

	MM2T_Save = MM2TB_MainMenuToolbar->AddTool(wxID_MM2TSAVE, _("Uloží změny"), wxBitmapBundle::FromSVGFile("resource/icons/save.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Uloží změny do DB a do .ini souboru"), NULL);
	
	MM2TB_MainMenuToolbar->Realize();

	VB_RomSizer->Add(MM2TB_MainMenuToolbar, 0, wxEXPAND, 5);

	GRTTB_GratulaceToolbar = new wxToolBar(VP_RomScreen, wxID_GRTTBGRATULACETOOLBAR, wxDefaultPosition, wxDefaultSize, wxTB_FLAT | wxTB_HORIZONTAL);
	GRTTB_GratulaceToolbar->Hide();

	GRTT_Exit = GRTTB_GratulaceToolbar->AddTool(wxID_GRTTEXIT, _("Vrátí se zpět do ROM editoru"), wxBitmapBundle::FromSVGFile("resource/icons/select.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Zruší úpravy a vrátí se zpět do ROM editoru"), NULL);

	GRTTB_GratulaceToolbar->AddSeparator();

	GRTT_Select = GRTTB_GratulaceToolbar->AddTool(wxID_GRTTSELECT, _("Spustí režim výběru"), wxBitmapBundle::FromSVGFile("resource/icons/select.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim výběru"), NULL);

	GRTT_Add = GRTTB_GratulaceToolbar->AddTool(wxID_GRTTADD, _("Spustí režim přidání ikon"), wxBitmapBundle::FromSVGFile("resource/icons/add.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim přidání nové ikony"), NULL);

	GRTT_Delete = GRTTB_GratulaceToolbar->AddTool(wxID_GRTTDELETE, _("Spustí režim mazání"), wxBitmapBundle::FromSVGFile("resource/icons/delete.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Zapne režim mazání ikon"), NULL);

	GRTTB_GratulaceToolbar->AddSeparator();

	GRTT_RevertChanges = GRTTB_GratulaceToolbar->AddTool(wxID_GRTTREVERTCHANGES, _("Obnoví původní soubor"), wxBitmapBundle::FromSVGFile("resource/icons/revert.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Obnoví původní soubor a smaže veškeré úpravy"), NULL);

	GRTTB_GratulaceToolbar->AddSeparator();

	GRTT_Save = GRTTB_GratulaceToolbar->AddTool(wxID_GRTTSAVE, _("Uloží změny"), wxBitmapBundle::FromSVGFile("resource/icons/save.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Uloží změny do DB a do .ini souboru"), NULL);

	GRTTB_GratulaceToolbar->Realize();

	VB_RomSizer->Add(GRTTB_GratulaceToolbar, 0, wxEXPAND, 5);

	VP_RomScreen->SetSizer(VB_RomSizer);

	VP_RomScreen->SetSizer(VB_RomSizer);
	VP_RomScreen->Layout();
	VB_RomSizer->Fit(VP_RomScreen);
	SB_EditorWindowBook->AddPage(VP_RomScreen, _("a page"), false);
	VP_GfxScreen = new wxPanel(SB_EditorWindowBook, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_GfxSizer;
	VB_GfxSizer = new wxBoxSizer(wxVERTICAL);

	GFXTB_GfxToolbar = new wxToolBar(VP_GfxScreen, wxID_GFXTOOLBAR, wxDefaultPosition, wxDefaultSize, wxTB_FLAT | wxTB_HORIZONTAL);
	GFXT_Edit = GFXTB_GfxToolbar->AddTool(wxID_GFXTEDIT, _("Zapne režim úprav"), wxBitmapBundle::FromSVGFile("resource/icons/edit.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Spustí režim úprav .gfx"), NULL);

	GFXT_Select = GFXTB_GfxToolbar->AddTool(wxID_GFXTSELECT, _("Zapne režim výběru/posunu"), wxBitmapBundle::FromSVGFile("resource/icons/select.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim výběru a posunu vrstev"), NULL);

	GFXTB_GfxToolbar->AddSeparator();

	GFXT_AddNewCanvas = GFXTB_GfxToolbar->AddTool(wxID_GFXTADDNEWCANVAS, _("Přidá nové plátno"), wxBitmapBundle::FromSVGFile("resource/icons/add.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Přidá nové plátno do existujícího GFX souboru"), NULL);

	GFXTB_GfxToolbar->AddSeparator();

	GFXT_NewLayer = GFXTB_GfxToolbar->AddTool(wxID_GFXTNEWLAYER, _("Vytvoří novou vrstvu"), wxBitmapBundle::FromSVGFile("resource/icons/new_layer.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Vytvoří novou vrstvu pro úpravu GFX framu"), NULL);

	GFXT_DeleteLayer = GFXTB_GfxToolbar->AddTool(wxID_GFXTDELETELAYER, _("Smaže vybranou vrstvu"), wxBitmapBundle::FromSVGFile("resource/icons/delete_layer.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Smaže vybranou vrstvu v GFX framu"), NULL);

	GFXTB_GfxToolbar->AddSeparator();

	GFXT_MarqueeSelect = GFXTB_GfxToolbar->AddTool(wxID_GFXTMARQUEESELECT, _("Zapne režim výběru"), wxBitmapBundle::FromSVGFile("resource/icons/marquee_select.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim výběru ve vrstvě"), NULL);

	GTXT_FreeTransform = GFXTB_GfxToolbar->AddTool(wxID_GFXTFREETRANSFORM, _("Zapne volnou úpravu"), wxBitmapBundle::FromSVGFile("resource/icons/free_transform.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim volných úprav"), NULL);

	GFXT_MagicWand = GFXTB_GfxToolbar->AddTool(wxID_GFXTMAGICWAND, _("Zapne Magickou hůlku"), wxBitmapBundle::FromSVGFile("resource/icons/magic_wand.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Spustí nástroj Magická hůlka"), NULL);

	GFXTB_GfxToolbar->AddSeparator();

	GFXT_Brush = GFXTB_GfxToolbar->AddTool(wxID_GFXTBRUSH, _("Zapne Štětec"), wxBitmapBundle::FromSVGFile("resource/icons/brush.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne nástroj Štětce"), NULL);

	GFXT_Eraser = GFXTB_GfxToolbar->AddTool(wxID_GFXTERASER, _("Zapne Gumu"), wxBitmapBundle::FromSVGFile("resource/icons/eraser.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne nástroj Guma"), NULL);

	GFXT_HealingBrush = GFXTB_GfxToolbar->AddTool(wxID_GFXTHEALINGBRUSH, _("Zapne Retušovací štětec"), wxBitmapBundle::FromSVGFile("resource/icons/healing_brush.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne nástroj Retušovací štětec"), NULL);

	GFXT_CloneStamp = GFXTB_GfxToolbar->AddTool(wxID_GFXTCLONESTAMP, _("Zapne klonovací razítko"), wxBitmapBundle::FromSVGFile("resource/icons/clone_stamp.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne nástroj Klonovací razítko"), NULL);

	GFXT_EyeDropper = GFXTB_GfxToolbar->AddTool(wxID_GFXTEYEDROPPER, _("Zapne Kapátko"), wxBitmapBundle::FromSVGFile("resource/icons/eye_dropper.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne nástroj Kapátko"), NULL);

	GFXT_FloodFill = GFXTB_GfxToolbar->AddTool(wxID_GFXTFLOODFILL, _("Zapně Výplň"), wxBitmapBundle::FromSVGFile("resource/icons/flood_fill.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne nástroj Výpně"), NULL);

	GFXTB_GfxToolbar->AddSeparator();

	GFXT_PixelGrid = GFXTB_GfxToolbar->AddTool(wxID_GFXTPIXELGRID, _("Zapne zobrazí mřížku"), wxBitmapBundle::FromSVGFile("resource/icons/pixel_grid.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zobrazí pixelovou mřízku"), NULL);

	GFXT_Rulers = GFXTB_GfxToolbar->AddTool(wxID_GFXTRULERS, _("Zapne Pravítka"), wxBitmapBundle::FromSVGFile("resource/icons/rulers.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zobrazí Pravítka"), NULL);

	GFXTB_GfxToolbar->AddSeparator();

	GFXT_ShowGrid = GFXTB_GfxToolbar->AddTool(wxID_GFXTSHOWGRID, _("Zobrazí mřížku"), wxBitmapBundle::FromSVGFile("resource/icons/grid.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zobrazí mřížku pro při chytávání"), NULL);

	GFXT_SnapToGrid = GFXTB_GfxToolbar->AddTool(wxID_GFXTSNAPTOGRID, _("Zapne přichytávání"), wxBitmapBundle::FromSVGFile("resource/icons/snap_grid.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne přichytávání k mřížce"), NULL);

	GFXTB_GfxToolbar->AddSeparator();

	GFXT_RevertChanges = GFXTB_GfxToolbar->AddTool(wxID_GFXTREVERTCHANGES, _("Obnoví původní soubor"), wxBitmapBundle::FromSVGFile("resource/icons/revert.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Obnoví původní soubor a smaže veškeré úpravy"), NULL);

	GFXTB_GfxToolbar->AddSeparator();

	GFXT_Save = GFXTB_GfxToolbar->AddTool(wxID_GFXTSAVE, _("Uloží změny"), wxBitmapBundle::FromSVGFile("resource/icons/save.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Uloží změny do DB a do .gfx souboru"), NULL);

	GFXTB_GfxToolbar->AddSeparator();

	GFXT_RawView = GFXTB_GfxToolbar->AddTool(wxID_GFX_SHOW_RAW, _("Zobrazí GFX v RAW"), wxBitmapBundle::FromSVGFile("resource/icons/raw_view.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Zobrazí GFX soubor v RAW podobě"), NULL);

	GFXTB_GfxToolbar->Realize();

	VB_GfxSizer->Add(GFXTB_GfxToolbar, 0, wxEXPAND, 5);


	VP_GfxScreen->SetSizer(VB_GfxSizer);
	VP_GfxScreen->Layout();
	VB_GfxSizer->Fit(VP_GfxScreen);
	SB_EditorWindowBook->AddPage(VP_GfxScreen, _("a page"), false);
	VP_CbxScreen = new wxPanel(SB_EditorWindowBook, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_CbxSizer;
	VB_CbxSizer = new wxBoxSizer(wxVERTICAL);

	CBXTB_CbxToolbar = new wxToolBar(VP_CbxScreen, wxID_CBXTOOLBAR, wxDefaultPosition, wxDefaultSize, wxTB_FLAT | wxTB_HORIZONTAL);
	CBXT_Edit = CBXTB_CbxToolbar->AddTool(wxID_CBXTEDIT, _("Zapne režim úprav"), wxBitmapBundle::FromSVGFile("resource/icons/edit.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Spustí režim úprav .cbx"), NULL);

	CBXT_Select = CBXTB_CbxToolbar->AddTool(wxID_CBXTSELECT, _("Zapne režim výběru/posunu"), wxBitmapBundle::FromSVGFile("resource/icons/select.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim výběru a posunu bodů/polygonu"), NULL);

	CBXTB_CbxToolbar->AddSeparator();

	CBXT_CreatePoly = CBXTB_CbxToolbar->AddTool(wxID_CBXTCREATEPOLY, _("Zapne režim kreslení polygonu"), wxBitmapBundle::FromSVGFile("resource/icons/draw_polygon.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim kreslení nového kolizního polygonu"), NULL);

	CBXTB_CbxToolbar->AddSeparator();

	CBXT_DeleteNode = CBXTB_CbxToolbar->AddTool(wxID_CBXTDELETENODE, _("Smaže vybraný bod"), wxBitmapBundle::FromSVGFile("resource/icons/delete.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Smaže vybraný bod z vybraného kolizního polygonu"), NULL);

	CBXTB_CbxToolbar->AddSeparator();

	CBXT_ShowGrid = CBXTB_CbxToolbar->AddTool(wxID_CBXTSHOWGRID, _("Zobrazí mřížku"), wxBitmapBundle::FromSVGFile("resource/icons/grid.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zobrazí mřížku pro při chytávání"), NULL);

	CBXT_SnapToGrid = CBXTB_CbxToolbar->AddTool(wxID_CBXTSNAPTOGRID, _("Zapne přichytávání"), wxBitmapBundle::FromSVGFile("resource/icons/snap_grid.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne přichytávání k mřížce"), NULL);

	CBXTB_CbxToolbar->AddSeparator();

	CBXT_RevertChanges = CBXTB_CbxToolbar->AddTool(wxID_CBXTREVERTCHANGES, _("Obnoví původní soubor"), wxBitmapBundle::FromSVGFile("resource/icons/revert.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Obnoví původní soubor a smaže veškeré úpravy"), NULL);

	CBXTB_CbxToolbar->AddSeparator();

	CBXT_Save = CBXTB_CbxToolbar->AddTool(wxID_CBXTSAVE, _("Uloží změny"), wxBitmapBundle::FromSVGFile("resource/icons/save.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Uloží změny do DB a do .cbx souboru"), NULL);

	CBXTB_CbxToolbar->AddSeparator();

	CBXT_RawView = CBXTB_CbxToolbar->AddTool(wxID_CBX_SHOW_RAW, _("Zobrazí CBX v RAW"), wxBitmapBundle::FromSVGFile("resource/icons/raw_view.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Zobrazí CBX soubor v RAW podobě"), NULL);

	CBXTB_CbxToolbar->Realize();

	VB_CbxSizer->Add(CBXTB_CbxToolbar, 0, wxEXPAND, 5);


	VP_CbxScreen->SetSizer(VB_CbxSizer);
	VP_CbxScreen->Layout();
	VB_CbxSizer->Fit(VP_CbxScreen);
	SB_EditorWindowBook->AddPage(VP_CbxScreen, _("a page"), false);
	VP_AniScreen = new wxPanel(SB_EditorWindowBook, wxID_ANISCREEN, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_AniSizer;
	VB_AniSizer = new wxBoxSizer(wxVERTICAL);

	ANITB_AniToolbar = new wxToolBar(VP_AniScreen, wxID_ANITOOLBAR, wxDefaultPosition, wxDefaultSize, wxTB_FLAT | wxTB_HORIZONTAL);
	ANIT_PlayAni = ANITB_AniToolbar->AddTool(wxID_ANI_PLAY, _("Přehraje vybranou animaci"), wxBitmapBundle::FromSVGFile("resource/icons/play.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Přehraje právě vybranou animaci"), NULL);

	ANIT_PauseAni = ANITB_AniToolbar->AddTool(wxID_ANI_PAUSE, _("Pozastaví přehrání animace"), wxBitmapBundle::FromSVGFile("resource/icons/pause.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Pozastaví právě přehrávanou animaci"), NULL);

	ANITB_AniToolbar->AddSeparator();

	ANIT_AddFrame = ANITB_AniToolbar->AddTool(wxID_ANITADDFRAME, _("Přidá frame do ANI"), wxBitmapBundle::FromSVGFile("resource/icons/add_frame.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Přidá frame do ANI souboru"), NULL);

	ANIT_RemoveFrame = ANITB_AniToolbar->AddTool(wxID_ANITREMOVEFRAME, _("Smaže vybraný frame"), wxBitmapBundle::FromSVGFile("resource/icons/remove_frame.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Smaže vybraný frame z ANI souboru"), NULL);

	ANITB_AniToolbar->AddSeparator();

	ANIT_EditFrames = ANITB_AniToolbar->AddTool(wxID_ANITEDITFRAMES, _("Otevře dialog úpravy ANI"), wxBitmapBundle::FromSVGFile("resource/icons/edit_frames.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Otavře dialog úprav ANI sekvence"), NULL);

	ANIT_BulkEditFrames = ANITB_AniToolbar->AddTool(wxID_ANITBULKEDITFRAMES, _("Otevře dialog hromatných úprav ANI"), wxBitmapBundle::FromSVGFile("resource/icons/bulk_edit_frames.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Otevře dialog hromadné úpravy ANI sekvence"), NULL);

	ANITB_AniToolbar->AddSeparator();

	ANIT_RevertChanges = ANITB_AniToolbar->AddTool(wxID_ANITREVERTCHANGES, _("Obnoví původní soubor"), wxBitmapBundle::FromSVGFile("resource/icons/revert.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Obnoví původní soubor a smaže veškeré úpravy"), NULL);

	ANITB_AniToolbar->AddSeparator();

	ANIT_Save = ANITB_AniToolbar->AddTool(wxID_ANITSAVE, _("Uloží úpravy ANI sekvence"), wxBitmapBundle::FromSVGFile("resource/icons/save.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Uložít úpravy do ANI souboru"), NULL);

	ANITB_AniToolbar->AddSeparator();

	ANIT_RawView = ANITB_AniToolbar->AddTool(wxID_ANI_SHOW_RAW, _("Zobrazí ANI v RAW"), wxBitmapBundle::FromSVGFile("resource/icons/raw_view.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Zobrazí ANI soubor v RAW podobě"), NULL);

	ANITB_AniToolbar->Realize();


	VB_AniSizer->Add(ANITB_AniToolbar, 0, wxEXPAND, 5);


	VP_AniScreen->SetSizer(VB_AniSizer);
	VP_AniScreen->Layout();
	VB_AniSizer->Fit(VP_AniScreen);
	SB_EditorWindowBook->AddPage(VP_AniScreen, _("a page"), false);
	VP_PthScreen = new wxPanel(SB_EditorWindowBook, wxID_PTHSCREEN, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_PthSizer;
	VB_PthSizer = new wxBoxSizer(wxVERTICAL);

	PTHTB_PthToolbar = new wxToolBar(VP_PthScreen, wxID_PTHTOOLBAR, wxDefaultPosition, wxDefaultSize, wxTB_FLAT | wxTB_HORIZONTAL);
	PTHT_Edit = PTHTB_PthToolbar->AddTool(wxID_PTHTEDIT, _("Zapne režim úprav"), wxBitmapBundle::FromSVGFile("resource/icons/edit.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Spustí režim úprav .pth"), NULL);

	PTHT_SelectMove = PTHTB_PthToolbar->AddTool(wxID_PTHTSELECTMOVE, _("Zapne režim výběru/posunu"), wxBitmapBundle::FromSVGFile("resource/icons/select.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim výběru a posunu bodů/polygonu"), NULL);

	PTHTB_PthToolbar->AddSeparator();

	PTHT_DrawPath = PTHTB_PthToolbar->AddTool(wxID_PTHTDRAWPATH, _("Zapne režim kreslení polygonu"), wxBitmapBundle::FromSVGFile("resource/icons/draw_polygon.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim kreslení cesty typu - Polygon"), NULL);

	PTHT_DrawLine = PTHTB_PthToolbar->AddTool(wxID_PTHTDRAWLINE, _("Zapne režim kreslení linky"), wxBitmapBundle::FromSVGFile("resource/icons/draw_line.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim kreslení cesty typu - Linka"), NULL);

	PTHT_DrawHole = PTHTB_PthToolbar->AddTool(wxID_PTHTDRAWHOLE, _("Zapne režim kreslení díry (\"NO GO\")"), wxBitmapBundle::FromSVGFile("resource/icons/draw_hole.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim kreslení cesty typu - díra (\"NO GO\" zóny)"), NULL);

	PTHTB_PthToolbar->AddSeparator();

	PTHT_DummyTest = PTHTB_PthToolbar->AddTool(wxID_PTHTDUMMYTEST, _("Zapne dummy postavu"), wxBitmapBundle::FromSVGFile("resource/icons/dummy_test.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne Dummy postavu pro test poměrů velikosti"), NULL);

	PTHT_AutoBind = PTHTB_PthToolbar->AddTool(wxID_PTHTAUTOBIND, _("Automaticky spojí cesty"), wxBitmapBundle::FromSVGFile("resource/icons/link_path.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Automaticky napojí cestám jejich matrixy"), NULL);

	PTHTB_PthToolbar->AddSeparator();

	PTHT_DeleteNode = PTHTB_PthToolbar->AddTool(wxID_PTHTDELETENODE, _("Smaže vybraný bod"), wxBitmapBundle::FromSVGFile("resource/icons/delete.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Smaže vybraný bod z vybrané cesty"), NULL);

	PTHTB_PthToolbar->AddSeparator();

	PTHT_ShowGrid = PTHTB_PthToolbar->AddTool(wxID_PTHTSHOWGRID, _("Zobrazí mřížku"), wxBitmapBundle::FromSVGFile("resource/icons/grid.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zobrazí mřížku pro při chytávání"), NULL);

	PTHT_SnapToGrid = PTHTB_PthToolbar->AddTool(wxID_PTHTSNAPTOGRID, _("Zapne přichytávání"), wxBitmapBundle::FromSVGFile("resource/icons/snap_grid.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne přichytávání k mřížce"), NULL);

	PTHTB_PthToolbar->AddSeparator();

	PTHT_RevertChanges = PTHTB_PthToolbar->AddTool(wxID_PTHTREVERTCHANGES, _("Obnoví původní soubor"), wxBitmapBundle::FromSVGFile("resource/icons/revert.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Obnoví původní soubor a smaže veškeré úpravy"), NULL);

	PTHTB_PthToolbar->AddSeparator();

	PTHT_Save = PTHTB_PthToolbar->AddTool(wxID_PTHTSAVE, _("Uloží změny"), wxBitmapBundle::FromSVGFile("resource/icons/save.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Uloží změny do DB a do .pth souboru"), NULL);

	PTHTB_PthToolbar->AddSeparator();

	PTHT_RawView = PTHTB_PthToolbar->AddTool(wxID_PTH_SHOW_RAW, _("Zobrazí PTH v RAW"), wxBitmapBundle::FromSVGFile("resource/icons/raw_view.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Zobrazí PTH soubor v RAW podobě"), NULL);

	PTHTB_PthToolbar->Realize();

	VB_PthSizer->Add(PTHTB_PthToolbar, 0, wxEXPAND, 5);


	VP_PthScreen->SetSizer(VB_PthSizer);
	VP_PthScreen->Layout();
	VB_PthSizer->Fit(VP_PthScreen);
	SB_EditorWindowBook->AddPage(VP_PthScreen, _("a page"), false);
	VP_SprScreen = new wxPanel(SB_EditorWindowBook, wxID_SPRSCREEN, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_SprSizer;
	VB_SprSizer = new wxBoxSizer(wxVERTICAL);

	SPRTB_SprToolbar = new wxToolBar(VP_SprScreen, wxID_SPRTOOLBAR, wxDefaultPosition, wxDefaultSize, wxTB_FLAT | wxTB_HORIZONTAL);
	SPRT_Edit = SPRTB_SprToolbar->AddTool(wxID_SPRTEDIT, _("Zapne režim úprav"), wxBitmapBundle::FromSVGFile("resource/icons/edit.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Spustí režim úprav .spr"), NULL);

	SPRT_Select = SPRTB_SprToolbar->AddTool(wxID_SPRTSELECT, _("Zapne režim výběru/posunu"), wxBitmapBundle::FromSVGFile("resource/icons/select.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim výběru a posunu spritů"), NULL);

	SPRTB_SprToolbar->AddSeparator();

	SPRT_AddSpr = SPRTB_SprToolbar->AddTool(wxID_SPRTADDSPR, _("Přidat nový sprite z GFX"), wxBitmapBundle::FromSVGFile("resource/icons/add.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Přidat nový sprite výběrem obrázku z GFX"), NULL);

	SPRTB_SprToolbar->AddSeparator();

	SPRT_DeleteSpr = SPRTB_SprToolbar->AddTool(wxID_SPRTDELETESPR, _("Smaže sprite"), wxBitmapBundle::FromSVGFile("resource/icons/delete.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Smaže vybraný sprite"), NULL);

	SPRTB_SprToolbar->AddSeparator();

	SPRT_ShowGrid = SPRTB_SprToolbar->AddTool(wxID_SPRTSHOWGRID, _("Zobrazí mřížku"), wxBitmapBundle::FromSVGFile("resource/icons/grid.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zobrazí mřížku pro při chytávání"), NULL);

	SPRT_SnadToGrid = SPRTB_SprToolbar->AddTool(wxID_SPRTSNAPTOGRID, _("Zapne přichytávání"), wxBitmapBundle::FromSVGFile("resource/icons/snap_grid.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne přichytávání k mřížce"), NULL);

	SPRTB_SprToolbar->AddSeparator();

	SPRT_RevertChanges = SPRTB_SprToolbar->AddTool(wxID_SPRTREVERTCHANGES, _("Obnoví původní soubor"), wxBitmapBundle::FromSVGFile("resource/icons/revert.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Obnoví původní soubor a smaže veškeré úpravy"), NULL);

	SPRTB_SprToolbar->AddSeparator();

	SPRT_Save = SPRTB_SprToolbar->AddTool(wxID_SPRTSAVE, _("Uloží změny"), wxBitmapBundle::FromSVGFile("resource/icons/save.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Uloží změny do DB a do .spr souboru"), NULL);

	SPRTB_SprToolbar->AddSeparator();

	SPRT_RawView = SPRTB_SprToolbar->AddTool(wxID_SPR_SHOW_RAW, _("Zobrazí SPR v RAW"), wxBitmapBundle::FromSVGFile("resource/icons/raw_view.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Zobrazí SPR soubor v RAW podobě"), NULL);

	SPRTB_SprToolbar->Realize();

	VB_SprSizer->Add(SPRTB_SprToolbar, 0, wxEXPAND, 5);


	VP_SprScreen->SetSizer(VB_SprSizer);
	VP_SprScreen->Layout();
	VB_SprSizer->Fit(VP_SprScreen);
	SB_EditorWindowBook->AddPage(VP_SprScreen, _("a page"), false);
	VP_FltScreen = new wxPanel(SB_EditorWindowBook, wxID_FLTSCREEN, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_FltSizer;
	VB_FltSizer = new wxBoxSizer(wxVERTICAL);

	FLTTB_FltToolbar = new wxToolBar(VP_FltScreen, wxID_FLTTOOLBAR, wxDefaultPosition, wxDefaultSize, wxTB_FLAT | wxTB_HORIZONTAL);
	FLTT_Edit = FLTTB_FltToolbar->AddTool(wxID_FLTTEDIT, _("Zapne režim úprav"), wxBitmapBundle::FromSVGFile("resource/icons/edit.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Spustí režim úprav .flt"), NULL);

	FLTT_Select = FLTTB_FltToolbar->AddTool(wxID_FLTTSELECT, _("Zapne režim výběru/posunu"), wxBitmapBundle::FromSVGFile("resource/icons/select.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim výběru a posunu bodů/polygonu"), NULL);

	FLTTB_FltToolbar->AddSeparator();

	FLTT_CreatePoly = FLTTB_FltToolbar->AddTool(wxID_FLTTCREATEPOLY, _("Zapne režim kreslení polygonu"), wxBitmapBundle::FromSVGFile("resource/icons/draw_polygon.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim kreslení nového polygonu filtrů"), NULL);

	FLTTB_FltToolbar->AddSeparator();

	FLTT_DeleteNode = FLTTB_FltToolbar->AddTool(wxID_FLTTDELETENODE, _("Smaže vybraný bod"), wxBitmapBundle::FromSVGFile("resource/icons/delete.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Smaže vybraný bod z vybraného polygonu filtru"), NULL);

	FLTTB_FltToolbar->AddSeparator();

	FLTT_DummyTest = FLTTB_FltToolbar->AddTool(wxID_FLTTDUMMYTEST, _("Zapne Dummy postavu"), wxBitmapBundle::FromSVGFile("resource/icons/dummy_test.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne Dummy postavu pro otestování filtrů"), NULL);

	FLTT_ShowPaths = FLTTB_FltToolbar->AddTool(wxID_FLTTSHOWPATHS, _("Zobrazí dostupné cesty"), wxBitmapBundle::FromSVGFile("resource/icons/paths.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zobrazí cesty, kde lze s Dummy postavou chodit"), NULL);

	FLTTB_FltToolbar->AddSeparator();

	FLTT_ShowGrid = FLTTB_FltToolbar->AddTool(wxID_FLTTSHOWGRID, _("Zobrazí mřížku"), wxBitmapBundle::FromSVGFile("resource/icons/grid.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zobrazí mřížku pro při chytávání"), NULL);

	FLTT_SnapToGrid = FLTTB_FltToolbar->AddTool(wxID_FLTTSNAPTOGRID, _("Zapne přichytávání"), wxBitmapBundle::FromSVGFile("resource/icons/snap_grid.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne přichytávání k mřížce"), NULL);

	FLTTB_FltToolbar->AddSeparator();

	FLTT_RevertChanges = FLTTB_FltToolbar->AddTool(wxID_FLTTREVERTCHANGES, _("Obnoví původní soubor"), wxBitmapBundle::FromSVGFile("resource/icons/revert.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Obnoví původní soubor a smaže veškeré úpravy"), NULL);

	FLTTB_FltToolbar->AddSeparator();

	FLTT_Save = FLTTB_FltToolbar->AddTool(wxID_FLTTSAVE, _("Uloží změny"), wxBitmapBundle::FromSVGFile("resource/icons/save.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Uloží změny do DB a do .flt souboru"), NULL);
	
	FLTTB_FltToolbar->AddSeparator();

	FLTT_RawView = FLTTB_FltToolbar->AddTool(wxID_FLT_SHOW_RAW, _("Zobrazí FLT v RAW"), wxBitmapBundle::FromSVGFile("resource/icons/raw_view.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Zobrazí FLT soubor v RAW podobě"), NULL);

	FLTTB_FltToolbar->Realize();

	VB_FltSizer->Add(FLTTB_FltToolbar, 0, wxEXPAND, 5);


	VP_FltScreen->SetSizer(VB_FltSizer);
	VP_FltScreen->Layout();
	VB_FltSizer->Fit(VP_FltScreen);
	SB_EditorWindowBook->AddPage(VP_FltScreen, _("a page"), false);
	VP_AnsScreen = new wxPanel(SB_EditorWindowBook, wxID_ANSSCREEN, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_AnsSizer;
	VB_AnsSizer = new wxBoxSizer(wxVERTICAL);

	ANSTB_AnsToolbar = new wxToolBar(VP_AnsScreen, wxID_ANSTOOLBAR, wxDefaultPosition, wxDefaultSize, wxTB_FLAT | wxTB_HORIZONTAL);
	ANST_Edit = ANSTB_AnsToolbar->AddTool(wxID_ANSTEDIT, _("Zapne režim úprav"), wxBitmapBundle::FromSVGFile("resource/icons/edit.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Spustí režim úprav .ans"), NULL);

	ANSTB_AnsToolbar->AddSeparator();

	ANST_NodeGraph = ANSTB_AnsToolbar->AddTool(wxID_ANSTNODEGRAPH, _("Zobrazí graf"), wxBitmapBundle::FromSVGFile("resource/icons/node_graph.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zobrazí ANS v grafu"), NULL);

	ANSTB_AnsToolbar->AddSeparator();

	ANST_ShowGrid = ANSTB_AnsToolbar->AddTool(wxID_ANSTSHOWGRID, _("Zobrazí mřížku"), wxBitmapBundle::FromSVGFile("resource/icons/grid.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zobrazí mřížku pro při chytávání"), NULL);

	ANST_SnapToGrid = ANSTB_AnsToolbar->AddTool(wxID_ANSTSNAPTOGRID, _("Zapne přichytávání"), wxBitmapBundle::FromSVGFile("resource/icons/snap_grid.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne přichytávání k mřížce"), NULL);

	ANSTB_AnsToolbar->AddSeparator();

	ANST_RevertChanges = ANSTB_AnsToolbar->AddTool(wxID_ANSTREVERTCHANGES, _("Obnoví původní soubor"), wxBitmapBundle::FromSVGFile("resource/icons/revert.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Obnoví původní soubor a smaže veškeré úpravy"), NULL);

	ANSTB_AnsToolbar->AddSeparator();

	ANST_Save = ANSTB_AnsToolbar->AddTool(wxID_ANSTSAVE, _("Uloží změny"), wxBitmapBundle::FromSVGFile("resource/icons/save.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Uloží změny do DB a do .ans souboru"), NULL);

	ANSTB_AnsToolbar->AddSeparator();

	ANST_RawView = ANSTB_AnsToolbar->AddTool(wxID_ANS_SHOW_RAW, _("Zobrazí ANS v RAW"), wxBitmapBundle::FromSVGFile("resource/icons/raw_view.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Zobrazí ANS soubor v RAW podobě"), NULL);

	ANSTB_AnsToolbar->Realize();

	VB_AnsSizer->Add(ANSTB_AnsToolbar, 0, wxEXPAND, 5);


	VP_AnsScreen->SetSizer(VB_AnsSizer);
	VP_AnsScreen->Layout();
	VB_AnsSizer->Fit(VP_AnsScreen);
	SB_EditorWindowBook->AddPage(VP_AnsScreen, _("a page"), false);
	VP_PaScreen = new wxPanel(SB_EditorWindowBook, wxID_PASCREEN, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_PaSizer;
	VB_PaSizer = new wxBoxSizer(wxVERTICAL);

	PATB_PaToolbar = new wxToolBar(VP_PaScreen, wxID_PATOOLBAR, wxDefaultPosition, wxDefaultSize, wxTB_FLAT | wxTB_HORIZONTAL);
	PAT_PlayAnim = PATB_PaToolbar->AddTool(wxID_PATPLAYANIM, _("Spustí přehrávání"), wxBitmapBundle::FromSVGFile("resource/icons/play.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Přehraje PA animaci"), NULL);

	PAT_PauseAnim = PATB_PaToolbar->AddTool(wxID_PATPAUSEANIM, _("Pozastaví přehrávání"), wxBitmapBundle::FromSVGFile("resource/icons/pause.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Pozastaví přehrání PA animace"), NULL);

	PATB_PaToolbar->AddSeparator();

	PAT_AddFrame = PATB_PaToolbar->AddTool(wxID_PATADDFRAME, _("Přidá frame do PA"), wxBitmapBundle::FromSVGFile("resource/icons/add_frame.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Přidá frame do PA souboru"), NULL);

	PAT_RemoveFrame = PATB_PaToolbar->AddTool(wxID_PATREMOVEFRAME, _("Smaže vybraný frame"), wxBitmapBundle::FromSVGFile("resource/icons/remove_frame.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Smaže vybraný frame z PA souboru"), NULL);

	PATB_PaToolbar->AddSeparator();

	PAT_EditFrames = PATB_PaToolbar->AddTool(wxID_PATEDITFRAMES, _("Otevře dialog úpravy PA"), wxBitmapBundle::FromSVGFile("resource/icons/edit_frames.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Otavře dialog úprav PA animace"), NULL);

	PAT_BulkEditFrames = PATB_PaToolbar->AddTool(wxID_PATBULKEDITFRAMES, _("Otevře dialog hromatných úprav PA"), wxBitmapBundle::FromSVGFile("resource/icons/bulk_edit_frames.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Otevře dialog hromadné úpravy PA animace"), NULL);

	PATB_PaToolbar->AddSeparator();

	PAT_RevertChanges = PATB_PaToolbar->AddTool(wxID_PATREVERTCHANGES, _("Obnoví původní soubor"), wxBitmapBundle::FromSVGFile("resource/icons/revert.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Obnoví původní soubor a smaže veškeré úpravy"), NULL);

	PATB_PaToolbar->AddSeparator();

	PAT_Save = PATB_PaToolbar->AddTool(wxID_PATSAVE, _("Uloží úpravy PA animace"), wxBitmapBundle::FromSVGFile("resource/icons/save.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Uložít úpravy do PA souboru"), NULL);

	PATB_PaToolbar->AddSeparator();

	PAT_RawView = PATB_PaToolbar->AddTool(wxID_PA_SHOW_RAW, _("Zobrazí PA v RAW"), wxBitmapBundle::FromSVGFile("resource/icons/raw_view.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Zobrazí PA soubor v RAW podobě"), NULL);

	PATB_PaToolbar->Realize();

	VB_PaSizer->Add(PATB_PaToolbar, 0, wxEXPAND, 5);


	VP_PaScreen->SetSizer(VB_PaSizer);
	VP_PaScreen->Layout();
	VB_PaSizer->Fit(VP_PaScreen);
	SB_EditorWindowBook->AddPage(VP_PaScreen, _("a page"), false);
	VP_LevScreen = new wxPanel(SB_EditorWindowBook, wxID_LEVSCREEN, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_LevSizer;
	VB_LevSizer = new wxBoxSizer(wxVERTICAL);

	LEVTB_LevToolbar = new wxToolBar(VP_LevScreen, wxID_LEVTBLEVTOOLBAR, wxDefaultPosition, wxDefaultSize, wxTB_FLAT | wxTB_HORIZONTAL);
	LEVT_Edit = LEVTB_LevToolbar->AddTool(wxID_LEVTEDIT, _("Vrátí se zpět do ROM editoru"), wxBitmapBundle::FromSVGFile("resource/icons/edit.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zruší úpravy a vrátí se zpět do ROM editoru"), NULL);

	LEVTB_LevToolbar->AddSeparator();

	LEVT_Select = LEVTB_LevToolbar->AddTool(wxID_LEVTSELECT, _("Spustí režim výběru"), wxBitmapBundle::FromSVGFile("resource/icons/select.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim výběru a posunu entit"), NULL);

	LEVT_Brush = LEVTB_LevToolbar->AddTool(wxID_LEVTBRUSH, _("Spustí režim štětce"), wxBitmapBundle::FromSVGFile("resource/icons/brush.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne malování štětcem"), NULL);

	LEVT_Erase = LEVTB_LevToolbar->AddTool(wxID_LEVTERASE, _("Spustí gumu"), wxBitmapBundle::FromSVGFile("resource/icons/eraser.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim mazání entit (guma)"), NULL);

	LEVT_Fill = LEVTB_LevToolbar->AddTool(wxID_LEVTFILL, _("Spustí nástroj výplně"), wxBitmapBundle::FromSVGFile("resource/icons/flood_fill.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim výplně"), NULL);

	LEVT_RectangleTool = LEVTB_LevToolbar->AddTool(wxID_LEVTRECTANGLETOOL, _("Spustí výplň obdélníku"), wxBitmapBundle::FromSVGFile("resource/icons/marquee_select.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim obdélníkové výplně"), NULL);

	LEVT_EyeDropper = LEVTB_LevToolbar->AddTool(wxID_LEVTEYEDROPPER, _("Spustí kapátko"), wxBitmapBundle::FromSVGFile("resource/icons/eye_dropper.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim kapátka"), NULL);

	LEVTB_LevToolbar->AddSeparator();

	LEVT_PlaceEntit = LEVTB_LevToolbar->AddTool(wxID_LEVTPLACEENTIT, _("Spustí umísťování entit"), wxBitmapBundle::FromSVGFile("resource/icons/add_person.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim umístění entit"), NULL);

	LEVTB_LevToolbar->AddSeparator();

	LEVT_ShowGrid = LEVTB_LevToolbar->AddTool(wxID_LEVTSHOWGRID, _("Zobrazí mřížku"), wxBitmapBundle::FromSVGFile("resource/icons/grid.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zobrazí mřížku pro při chytávání"), NULL);

	LEVT_SnapToGrid = LEVTB_LevToolbar->AddTool(wxID_LEVTSNAPTOGRID, _("Zapne přichytávání"), wxBitmapBundle::FromSVGFile("resource/icons/snap_grid.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne přichytávání k mřížce"), NULL);

	LEVTB_LevToolbar->AddSeparator();

	LEVT_RevertChanges = LEVTB_LevToolbar->AddTool(wxID_LEVTREVERTCHANGES, _("Obnoví původní soubor"), wxBitmapBundle::FromSVGFile("resource/icons/revert.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Obnoví původní soubor a smaže veškeré úpravy"), NULL);

	LEVTB_LevToolbar->AddSeparator();

	LEVT_Save = LEVTB_LevToolbar->AddTool(wxID_LEVTSAVE, _("Uloží změny"), wxBitmapBundle::FromSVGFile("resource/icons/save.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Uloží změny do DB a do .ini souboru"), NULL);

	LEVTB_LevToolbar->AddSeparator();

	LEVT_RawView = LEVTB_LevToolbar->AddTool(wxID_LEV_SHOW_RAW, _("Zobrazí LEV v RAW"), wxBitmapBundle::FromSVGFile("resource/icons/raw_view.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Zobrazí LEV soubor v RAW podobě"), NULL);

	LEVTB_LevToolbar->Realize();

	VB_LevSizer->Add(LEVTB_LevToolbar, 0, wxEXPAND, 5);


	VP_LevScreen->SetSizer(VB_LevSizer);
	VP_LevScreen->Layout();
	VB_LevSizer->Fit(VP_LevScreen);
	SB_EditorWindowBook->AddPage(VP_LevScreen, _("a page"), false);
	VP_TlkScreen = new wxPanel(SB_EditorWindowBook, wxID_TLKSCREEN, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_TlkSizer;
	VB_TlkSizer = new wxBoxSizer(wxVERTICAL);

	TLKTB_TlkToolbar = new wxToolBar(VP_TlkScreen, wxID_TLKTOOLBAR, wxDefaultPosition, wxDefaultSize, wxTB_FLAT | wxTB_HORIZONTAL);

	TLKT_Edit = TLKTB_TlkToolbar->AddTool(wxID_TLKTEDIT, _("Zapne režim úprav"), wxBitmapBundle::FromSVGFile("resource/icons/edit.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Spustí režim úprav .tlk"), NULL);

	TLKT_Add = TLKTB_TlkToolbar->AddTool(wxID_TLKTADD, _("Otevře dialog přidání nového uzlu"), wxBitmapBundle::FromSVGFile("resource/icons/add.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Otevře dialog pro přidání nového uzlu do .tlk"), NULL);

	TLKTB_TlkToolbar->AddSeparator();

	TLKT_Delete = TLKTB_TlkToolbar->AddTool(wxID_TLKTDELETE, _("Smaže vybraný nod"), wxBitmapBundle::FromSVGFile("resource/icons/delete.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Smaže vybraný nod z grafu"), NULL);

	TLKTB_TlkToolbar->AddSeparator();

	TLKT_PlayDabing = TLKTB_TlkToolbar->AddTool(wxID_TLKTPLAYDABING, _("Přehraje dabing v uzlu"), wxBitmapBundle::FromSVGFile("resource/icons/play.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Přehraje dabing na vybraném uzlu"), NULL);

	TLKTB_TlkToolbar->AddSeparator();

	TLKT_RevertChanges = TLKTB_TlkToolbar->AddTool(wxID_TLKTREVERTCHANGES, _("Obnoví původní soubor"), wxBitmapBundle::FromSVGFile("resource/icons/revert.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Obnoví původní soubor a smaže veškeré úpravy"), NULL);

	TLKTB_TlkToolbar->AddSeparator();

	TLKT_Save = TLKTB_TlkToolbar->AddTool(wxID_TLKTSAVE, _("Uloží změny"), wxBitmapBundle::FromSVGFile("resource/icons/save.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Uloží změny do DB a do .tlk souboru"), NULL);

	TLKTB_TlkToolbar->AddSeparator();

	TLKT_RawView = TLKTB_TlkToolbar->AddTool(wxID_TLK_SHOW_RAW, _("Zobrazí TLK v RAW"), wxBitmapBundle::FromSVGFile("resource/icons/raw_view.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Zobrazí TLK soubor v RAW podobě"), NULL);

	TLKTB_TlkToolbar->Realize();

	VB_TlkSizer->Add(TLKTB_TlkToolbar, 0, wxEXPAND, 5);


	VP_TlkScreen->SetSizer(VB_TlkSizer);
	VP_TlkScreen->Layout();
	VB_TlkSizer->Fit(VP_TlkScreen);
	SB_EditorWindowBook->AddPage(VP_TlkScreen, _("a page"), false);
	VP_LayScreen = new wxPanel(SB_EditorWindowBook, wxID_LAYSCREEN, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_LaySizer;
	VB_LaySizer = new wxBoxSizer(wxVERTICAL);

	LAYTB_LayToolbar = new wxToolBar(VP_LayScreen, wxID_LAYTOOLBAR, wxDefaultPosition, wxDefaultSize, wxTB_FLAT | wxTB_HORIZONTAL);
	LAYT_Edit = LAYTB_LayToolbar->AddTool(wxID_LAYTEDIT, _("Zapne režim úprav"), wxBitmapBundle::FromSVGFile("resource/icons/edit.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Spustí režim úprav .lay"), NULL);

	LAYT_Select = LAYTB_LayToolbar->AddTool(wxID_LAYTSELECT, _("Zapne režim výběru"), wxBitmapBundle::FromSVGFile("resource/icons/select.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim výběru vrstev"), NULL);

	LAYTB_LayToolbar->AddSeparator();

	LAYT_Add = LAYTB_LayToolbar->AddTool(wxID_LAYTADD, _("Přidá novou vrstvu"), wxBitmapBundle::FromSVGFile("resource/icons/add.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Přidá nový vrstvu do .lay souboru"), NULL);

	LAYTB_LayToolbar->AddSeparator();

	LAYT_Delete = LAYTB_LayToolbar->AddTool(wxID_LAYTDELETE, _("Smaže vybranou vrstvu"), wxBitmapBundle::FromSVGFile("resource/icons/delete.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Smaže vybranou vrstvu z .lay souboru"), NULL);

	LAYTB_LayToolbar->AddSeparator();

	LAYT_CameraTest = LAYTB_LayToolbar->AddTool(wxID_LAYTCAMERATEST, _("Zapne režim náhledu"), wxBitmapBundle::FromSVGFile("resource/icons/camera_preview.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim náhledu posunu spritů"), NULL);

	LAYTB_LayToolbar->AddSeparator();

	LAYT_ShowGrid = LAYTB_LayToolbar->AddTool(wxID_LAYTSHOWGRID, _("Zobrazí mřížku"), wxBitmapBundle::FromSVGFile("resource/icons/grid.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zobrazí mřížku pro při chytávání"), NULL);

	LAYT_SnapToGrid = LAYTB_LayToolbar->AddTool(wxID_LAYTSNAPTOGRID, _("Zapne přichytávání"), wxBitmapBundle::FromSVGFile("resource/icons/snap_grid.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne přichytávání k mřížce"), NULL);

	LAYTB_LayToolbar->AddSeparator();

	LAYT_RevertChanges = LAYTB_LayToolbar->AddTool(wxID_LAYTREVERTCHANGES, _("Obnoví původní soubor"), wxBitmapBundle::FromSVGFile("resource/icons/revert.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Obnoví původní soubor a smaže veškeré úpravy"), NULL);

	LAYTB_LayToolbar->AddSeparator();

	LAYT_Save = LAYTB_LayToolbar->AddTool(wxID_LAYTSAVE, _("Uloží změny"), wxBitmapBundle::FromSVGFile("resource/icons/save.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Uloží změny do DB a do .lay souboru"), NULL);

	LAYTB_LayToolbar->AddSeparator();

	LAYT_RawView = LAYTB_LayToolbar->AddTool(wxID_LAY_SHOW_RAW, _("Zobrazí LAY v RAW"), wxBitmapBundle::FromSVGFile("resource/icons/raw_view.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Zobrazí LAY soubor v RAW podobě"), NULL);

	LAYTB_LayToolbar->Realize();

	VB_LaySizer->Add(LAYTB_LayToolbar, 0, wxEXPAND, 5);


	VP_LayScreen->SetSizer(VB_LaySizer);
	VP_LayScreen->Layout();
	VB_LaySizer->Fit(VP_LayScreen);
	SB_EditorWindowBook->AddPage(VP_LayScreen, _("a page"), false);
	VP_DskScreen = new wxPanel(SB_EditorWindowBook, wxID_DSKSCREEN, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_DskSizer;
	VB_DskSizer = new wxBoxSizer(wxVERTICAL);

	DSKTB_DskToolbar = new wxToolBar(VP_DskScreen, wxID_DSKTOOLBAR, wxDefaultPosition, wxDefaultSize, wxTB_FLAT | wxTB_HORIZONTAL);
	DSKT_Edit = DSKTB_DskToolbar->AddTool(wxID_DSKTEDIT, _("Zapne režim úprav"), wxBitmapBundle::FromSVGFile("resource/icons/edit.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Spustí režim úprav .dsk"), NULL);

	DSKTB_DskToolbar->AddSeparator();

	DSKT_FreeTransform = DSKTB_DskToolbar->AddTool(wxID_DSKTFREETRANSFORM, _("Zapne režim volných úprav"), wxBitmapBundle::FromSVGFile("resource/icons/free_transform.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim volných úprav velikostí boxů"), NULL);

	DSKTB_DskToolbar->AddSeparator();

	DSKT_ShowGrid = DSKTB_DskToolbar->AddTool(wxID_DSKTSHOWGRID, _("Zobrazí mřížku"), wxBitmapBundle::FromSVGFile("resource/icons/grid.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zobrazí mřížku pro při chytávání"), NULL);

	DSKT_SnapToGrid = DSKTB_DskToolbar->AddTool(wxID_DSKTSNAPTOGRID, _("Zapne přichytávání"), wxBitmapBundle::FromSVGFile("resource/icons/snap_grid.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne přichytávání k mřížce"), NULL);

	DSKTB_DskToolbar->AddSeparator();

	DSKT_RevertChanges = DSKTB_DskToolbar->AddTool(wxID_DSKTREVERTCHANGES, _("Obnoví původní soubor"), wxBitmapBundle::FromSVGFile("resource/icons/revert.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Obnoví původní soubor a smaže veškeré úpravy"), NULL);

	DSKTB_DskToolbar->AddSeparator();

	DSKT_Save = DSKTB_DskToolbar->AddTool(wxID_DSKTSAVE, _("Uloží změny"), wxBitmapBundle::FromSVGFile("resource/icons/save.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Uloží změny do DB a do .dsk souboru"), NULL);

	DSKTB_DskToolbar->AddSeparator();

	DSKT_RawView = DSKTB_DskToolbar->AddTool(wxID_DSK_SHOW_RAW, _("Zobrazí DSK v RAW"), wxBitmapBundle::FromSVGFile("resource/icons/raw_view.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Zobrazí DSK soubor v RAW podobě"), NULL);

	DSKTB_DskToolbar->Realize();

	VB_DskSizer->Add(DSKTB_DskToolbar, 0, wxEXPAND, 5);


	VP_DskScreen->SetSizer(VB_DskSizer);
	VP_DskScreen->Layout();
	VB_DskSizer->Fit(VP_DskScreen);
	SB_EditorWindowBook->AddPage(VP_DskScreen, _("a page"), false);
	VP_ItmScreen = new wxPanel(SB_EditorWindowBook, wxID_ITMSCREEN, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_ItmSizer;
	VB_ItmSizer = new wxBoxSizer(wxVERTICAL);


	ITMTB_ItmToolbar = new wxToolBar(VP_ItmScreen, wxID_ITMTOOLBAR, wxDefaultPosition, wxDefaultSize, wxTB_FLAT | wxTB_HORIZONTAL);
	ITMT_Edit = ITMTB_ItmToolbar->AddTool(wxID_ITMTEDIT, _("Zapne režim úpravy"), wxBitmapBundle::FromSVGFile("resource/icons/edit.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Přepne do režimu úpravy ITM"), NULL);

	ITMT_Add = ITMTB_ItmToolbar->AddTool(wxID_ITMTADD, _("Přidá nový řádek do ITM"), wxBitmapBundle::FromSVGFile("resource/icons/add.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Vytvoří nový záznam ITM"), NULL);

	ITMTB_ItmToolbar->AddSeparator();

	ITMT_RevertChanges = ITMTB_ItmToolbar->AddTool(wxID_ITMTREVERTCHANGES, _("Obnoví původní soubor"), wxBitmapBundle::FromSVGFile("resource/icons/revert.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Obnoví původní soubor a smaže veškeré úpravy"), NULL);

	ITMTB_ItmToolbar->AddSeparator();

	ITMT_Save = ITMTB_ItmToolbar->AddTool(wxID_ITMTSAVE, _("Uloží upravený .itm soubor"), wxBitmapBundle::FromSVGFile("resource/icons/save.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Uloží upravené texty do finálního .itm souboru"), NULL);

	ITMTB_ItmToolbar->AddSeparator();

	ITMT_RawView = ITMTB_ItmToolbar->AddTool(wxID_ITM_SHOW_RAW, _("Zobrazí ITM v RAW"), wxBitmapBundle::FromSVGFile("resource/icons/raw_view.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Zobrazí ITM soubor v RAW podobě"), NULL);

	ITMTB_ItmToolbar->Realize();


	VB_ItmSizer->Add(ITMTB_ItmToolbar, 0, wxEXPAND, 5);


	VP_ItmScreen->SetSizer(VB_ItmSizer);
	VP_ItmScreen->Layout();
	VB_ItmSizer->Fit(VP_ItmScreen);
	SB_EditorWindowBook->AddPage(VP_ItmScreen, _("a page"), false);
	VP_MnuScreen = new wxPanel(SB_EditorWindowBook, wxID_MNUSCREEN, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_MnuSizer;
	VB_MnuSizer = new wxBoxSizer(wxVERTICAL);

	MNUTB_MnuToolbar = new wxToolBar(VP_MnuScreen, wxID_MNUTOOLBAR, wxDefaultPosition, wxDefaultSize, wxTB_FLAT | wxTB_HORIZONTAL);
	MNUT_Edit = MNUTB_MnuToolbar->AddTool(wxID_MNUTEDIT, _("Zapne režim úprav MNU"), wxBitmapBundle::FromSVGFile("resource/icons/edit.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Přepne do režimu úpravy MNU boxů"), NULL);

	MNUT_Add = MNUTB_MnuToolbar->AddTool(wxID_MNUTADD, _("Přidá nový box MNU"), wxBitmapBundle::FromSVGFile("resource/icons/add.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Vytvoří nový box do MNU"), NULL);

	MNUTB_MnuToolbar->AddSeparator();

	MNUT_FreeTransform = MNUTB_MnuToolbar->AddTool(wxID_MNUTFREETRANSFORM, _("Zapne režim volných úprav"), wxBitmapBundle::FromSVGFile("resource/icons/free_transform.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim volných úprav velikostí boxů"), NULL);

	MNUTB_MnuToolbar->AddSeparator();

	MNUT_ShowGrid = MNUTB_MnuToolbar->AddTool(wxID_MNUTSHOWGRID, _("Zobrazí mřížku"), wxBitmapBundle::FromSVGFile("resource/icons/grid.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zobrazí mřížku pro přichytávání"), NULL);

	MNUT_SnapToGrid = MNUTB_MnuToolbar->AddTool(wxID_MNUTSNAPTOGRID, _("Zapne přichytávání"), wxBitmapBundle::FromSVGFile("resource/icons/snap_grid.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne přichytávání k mřížce"), NULL);

	MNUTB_MnuToolbar->AddSeparator();

	MNUT_RevertChanges = MNUTB_MnuToolbar->AddTool(wxID_MNUTREVERTCHANGES, _("Obnoví původní soubor"), wxBitmapBundle::FromSVGFile("resource/icons/revert.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Obnoví původní soubor a smaže veškeré úpravy"), NULL);

	MNUTB_MnuToolbar->AddSeparator();

	MNUT_Save = MNUTB_MnuToolbar->AddTool(wxID_MNUTSAVE, _("Uloží upravený .mnu soubor"), wxBitmapBundle::FromSVGFile("resource/icons/save.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Uloží upravené texty do finálního .mnu souboru"), NULL);

	MNUTB_MnuToolbar->AddSeparator();

	MNUT_RawView = MNUTB_MnuToolbar->AddTool(wxID_MNU_SHOW_RAW, _("Zobrazí MNU v RAW"), wxBitmapBundle::FromSVGFile("resource/icons/raw_view.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Zobrazí MNU soubor v RAW podobě"), NULL);

	MNUTB_MnuToolbar->Realize();

	VB_MnuSizer->Add(MNUTB_MnuToolbar, 0, wxEXPAND, 5);


	VP_MnuScreen->SetSizer(VB_MnuSizer);
	VP_MnuScreen->Layout();
	VB_MnuSizer->Fit(VP_MnuScreen);
	SB_EditorWindowBook->AddPage(VP_MnuScreen, _("a page"), false);
	VP_DefScreen = new wxPanel(SB_EditorWindowBook, wxID_DEFSCREEN, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_DefSizer;
	VB_DefSizer = new wxBoxSizer(wxVERTICAL);

	DEFTB_DefToolbar = new wxToolBar(VP_DefScreen, wxID_DEFTOOLBAR, wxDefaultPosition, wxDefaultSize, wxTB_FLAT | wxTB_HORIZONTAL);
	DEFT_Edit = DEFTB_DefToolbar->AddTool(wxID_DEFTEDIT, _("Zapne režim úprav"), wxBitmapBundle::FromSVGFile("resource/icons/edit.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim úprav existujících záznamů .def"), NULL);

	DEFT_AddDef = DEFTB_DefToolbar->AddTool(wxID_DEFTADDDEF, _("Otevře dialog přidání nového záznamu"), wxBitmapBundle::FromSVGFile("resource/icons/add_def.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Otevře dialog s přidáním nového záznamu do .def"), NULL);

	DEFTB_DefToolbar->AddSeparator();

	DEFT_RevertChanges = DEFTB_DefToolbar->AddTool(wxID_DEFTREVERTCHANGES, _("Obnoví původní soubor"), wxBitmapBundle::FromSVGFile("resource/icons/revert.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Obnoví původní soubor a smaže veškeré úpravy"), NULL);

	DEFTB_DefToolbar->AddSeparator();

	DEFT_Save = DEFTB_DefToolbar->AddTool(wxID_DEFTSAVE, _("Uloží změny"), wxBitmapBundle::FromSVGFile("resource/icons/save.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Uloží změny a zapíše upravený soubor"), NULL);

	DEFTB_DefToolbar->AddSeparator();

	DEFT_RawView = DEFTB_DefToolbar->AddTool(wxID_DEF_SHOW_RAW, _("Zobrazí DEF v RAW"), wxBitmapBundle::FromSVGFile("resource/icons/raw_view.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Zobrazí DEF soubor v RAW podobě"), NULL);

	DEFTB_DefToolbar->Realize();

	VB_DefSizer->Add(DEFTB_DefToolbar, 0, wxEXPAND, 5);


	VP_DefScreen->SetSizer(VB_DefSizer);
	VP_DefScreen->Layout();
	VB_DefSizer->Fit(VP_DefScreen);
	SB_EditorWindowBook->AddPage(VP_DefScreen, _("a page"), false);
	VP_PidScreen = new wxPanel(SB_EditorWindowBook, wxID_PIDSCREEN, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_PidSizer;
	VB_PidSizer = new wxBoxSizer(wxVERTICAL);

	PIDTB_PidToolbar = new wxToolBar(VP_PidScreen, wxID_PIDTOOLBAR, wxDefaultPosition, wxDefaultSize, wxTB_FLAT | wxTB_HORIZONTAL);
	
	PIDT_Edit = PIDTB_PidToolbar->AddTool(wxID_PIDTEDIT, _("Zapne režim úprav"), wxBitmapBundle::FromSVGFile("resource/icons/edit.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim úprav existujících záznamů .pid"), NULL);

	PIDT_AddPerson = PIDTB_PidToolbar->AddTool(wxID_PIDTADDPERSON, _("Otevře dialog přidání nového záznamu"), wxBitmapBundle::FromSVGFile("resource/icons/add_person.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Otevře dialog s přidáním nového záznamu do .pid"), NULL);

	PIDTB_PidToolbar->AddSeparator();

	PIDT_RevertChanges = PIDTB_PidToolbar->AddTool(wxID_PIDTREVERTCHANGES, _("Obnoví původní soubor"), wxBitmapBundle::FromSVGFile("resource/icons/revert.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Obnoví původní soubor a smaže veškeré úpravy"), NULL);

	PIDTB_PidToolbar->AddSeparator();

	PIDT_Save = PIDTB_PidToolbar->AddTool(wxID_PIDTSAVE, _("Uloží změny"), wxBitmapBundle::FromSVGFile("resource/icons/save.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Uloží změny a zapíše upravený soubor"), NULL);

	PIDTB_PidToolbar->AddSeparator();

	PIDT_RawView = PIDTB_PidToolbar->AddTool(wxID_PID_SHOW_RAW, _("Zobrazí PID v RAW"), wxBitmapBundle::FromSVGFile("resource/icons/raw_view.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Zobrazí PID soubor v RAW podobě"), NULL);

	PIDTB_PidToolbar->Realize();

	VB_PidSizer->Add(PIDTB_PidToolbar, 0, wxEXPAND, 5);


	VP_PidScreen->SetSizer(VB_PidSizer);
	VP_PidScreen->Layout();
	VB_PidSizer->Fit(VP_PidScreen);
	SB_EditorWindowBook->AddPage(VP_PidScreen, _("a page"), false);
	VP_FtiScreen = new wxPanel(SB_EditorWindowBook, wxID_FTISCREEN, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_FtiSizer;
	VB_FtiSizer = new wxBoxSizer(wxVERTICAL);

	FTITB_FtiToolbar = new wxToolBar(VP_FtiScreen, wxID_FTITOOLBAR, wxDefaultPosition, wxDefaultSize, wxTB_FLAT | wxTB_HORIZONTAL);
	
	FTIT_EditFont = FTITB_FtiToolbar->AddTool(wxID_FTITEDITFONT, _("Zapne režim úprav fontů"), wxBitmapBundle::FromSVGFile("resource/icons/edit.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim úpravy fontů"), NULL);

	FTIT_AddFont = FTITB_FtiToolbar->AddTool(wxID_FTITADDFONT, _("Otevře dialog přidání nového fontu"), wxBitmapBundle::FromSVGFile("resource/icons/add_font.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Otevře dialog s přidáním nového fontu"), NULL);

	FTITB_FtiToolbar->AddSeparator();

	FTIF_RevertChanges = FTITB_FtiToolbar->AddTool(wxID_FTITREVERTCHANGES, _("Obnoví původní soubor"), wxBitmapBundle::FromSVGFile("resource/icons/revert.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Obnoví původní soubor a smaže veškeré úpravy"), NULL);

	FTITB_FtiToolbar->AddSeparator();

	FTIT_Save = FTITB_FtiToolbar->AddTool(wxID_FTITSAVE, _("Uložit změny"), wxBitmapBundle::FromSVGFile("resource/icons/save.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Uloží změny do databáze a vytvoří upravený .fti soubor"), NULL);

	FTITB_FtiToolbar->AddSeparator();

	FTIT_RawView = FTITB_FtiToolbar->AddTool(wxID_FTI_SHOW_RAW, _("Zobrazí FTI v RAW"), wxBitmapBundle::FromSVGFile("resource/icons/raw_view.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Zobrazí FTI soubor v RAW podobě"), NULL);

	FTITB_FtiToolbar->Realize();

	VB_FtiSizer->Add(FTITB_FtiToolbar, 0, wxEXPAND, 5);


	VP_FtiScreen->SetSizer(VB_FtiSizer);
	VP_FtiScreen->Layout();
	VB_FtiSizer->Fit(VP_FtiScreen);
	SB_EditorWindowBook->AddPage(VP_FtiScreen, _("a page"), false);
	VP_GidScreen = new wxPanel(SB_EditorWindowBook, wxID_GIDSCREEN, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_GidSizer;
	VB_GidSizer = new wxBoxSizer(wxVERTICAL);

	GIDTB_GidToolbar = new wxToolBar(VP_GidScreen, wxID_GIDTOOLBAR, wxDefaultPosition, wxDefaultSize, wxTB_FLAT | wxTB_HORIZONTAL);
	GIDT_Edit = GIDTB_GidToolbar->AddTool(wxID_GIDEDIT, _("Zapne režim úpravy ID"), wxBitmapBundle::FromSVGFile("resource/icons/edit.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Přepne do režimu úpravy ID"), NULL);

	GIDT_Add = GIDTB_GidToolbar->AddTool(wxID_GIDADD, _("Přidá nový řádek do GID"), wxBitmapBundle::FromSVGFile("resource/icons/add.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Vytvoří nový záznam GID"), NULL);

	GIDTB_GidToolbar->AddSeparator();

	GIDT_PlayDabing = GIDTB_GidToolbar->AddTool(wxID_GIDPLAYDABING, _("Přehraje dabing textu"), wxBitmapBundle::FromSVGFile("resource/icons/play.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Přehraje dabing napojený na text"), NULL);

	GIDTB_GidToolbar->AddSeparator();

	GIDT_RevertChanges = GIDTB_GidToolbar->AddTool(wxID_GIDTREVERTCHANGES, _("Obnoví původní soubor"), wxBitmapBundle::FromSVGFile("resource/icons/revert.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Obnoví původní soubor a smaže veškeré úpravy"), NULL);

	GIDTB_GidToolbar->AddSeparator();

	GIDT_Save = GIDTB_GidToolbar->AddTool(wxID_GIDSAVEEDIT, _("Uloží upravený .gid soubor"), wxBitmapBundle::FromSVGFile("resource/icons/save.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Uloží upravené texty do finálního .gid souboru"), NULL);

	GIDTB_GidToolbar->AddSeparator();

	GIDT_RawView = GIDTB_GidToolbar->AddTool(wxID_GID_SHOW_RAW, _("Zobrazí GID v RAW"), wxBitmapBundle::FromSVGFile("resource/icons/raw_view.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Zobrazí GID soubor v RAW podobě"), NULL);

	GIDTB_GidToolbar->Realize();

	VB_GidSizer->Add(GIDTB_GidToolbar, 0, wxEXPAND, 5);

	VP_GidScreen->SetSizer(VB_GidSizer);
	VP_GidScreen->Layout();
	VB_GidSizer->Fit(VP_GidScreen);
	SB_EditorWindowBook->AddPage(VP_GidScreen, _("a page"), false);

	VP_TxfScreen = new TxfCanvas(SB_EditorWindowBook);

	TXFTB_Toolbar = new wxToolBar(VP_TxfScreen, wxID_TXFTOOLBAR, wxDefaultPosition, wxDefaultSize, wxTB_FLAT | wxTB_HORIZONTAL);

	TXFT_Edit = TXFTB_Toolbar->AddTool(wxID_TXFEDITTEXT, _("Zapne režim úpravy text"), wxBitmapBundle::FromSVGFile("resource/icons/edit.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Přepne do režimu úpravy textů (překladu)"), NULL);
	TXFT_AddString = TXFTB_Toolbar->AddTool(wxID_TXFTADDSTRING, _("Přidá nový záznam"), wxBitmapBundle::FromSVGFile("resource/icons/add.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Přidá nový záznam do .txf souboru"), NULL);
	TXFT_Search = TXFTB_Toolbar->AddTool(wxID_TXFTSEARCH, _("Vyhledat"), wxBitmapBundle::FromSVGFile("resource/icons/search.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Otevře okno pro vyhledávání textu v txf souboru"), NULL);
	TXFTB_Toolbar->AddSeparator();
	TXFT_PlayDabing = TXFTB_Toolbar->AddTool(wxID_TXFPLAYDABING, _("Přehraje dabing textu"), wxBitmapBundle::FromSVGFile("resource/icons/play.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Přehraje dabing napojený na text"), NULL);
	
	TXFTB_Toolbar->AddSeparator();

	TXFT_RevertChanges = TXFTB_Toolbar->AddTool(wxID_TXFTREVERTCHANGES, _("Obnoví původní soubor"), wxBitmapBundle::FromSVGFile("resource/icons/revert.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Obnoví původní soubor a smaže veškeré úpravy"), NULL);

	TXFTB_Toolbar->AddSeparator();
	TXFT_Save = TXFTB_Toolbar->AddTool(wxID_TXFSAVEEDIT, _("Uloží upravený .txf soubor"), wxBitmapBundle::FromSVGFile("resource/icons/save.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Uloží upravené texty do finálního .txf souboru"), NULL);

	TXFTB_Toolbar->AddSeparator();

	TXFT_RawView = TXFTB_Toolbar->AddTool(wxID_TXF_SHOW_RAW, _("Zobrazí TXF v RAW"), wxBitmapBundle::FromSVGFile("resource/icons/raw_view.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Zobrazí TXF soubor v RAW podobě"), NULL);

	TXFTB_Toolbar->Realize();


	VP_TxfScreen->GetSizer()->Insert(0, TXFTB_Toolbar, 0, wxEXPAND, 5);
	VP_TxfScreen->Layout();

	SB_EditorWindowBook->AddPage(VP_TxfScreen, _("a page"), false);

	VP_CinScreen = new wxPanel(SB_EditorWindowBook, wxID_CINSCREEN, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_CinSizer;
	VB_CinSizer = new wxBoxSizer(wxVERTICAL);

	CINTB_CinToolbar = new wxToolBar(VP_CinScreen, wxID_CINTOOLBAR, wxDefaultPosition, wxDefaultSize, wxTB_FLAT | wxTB_HORIZONTAL);
	CINT_Edit = CINTB_CinToolbar->AddTool(wxID_CINTEDIT, _("Zapne režim úprav"), wxBitmapBundle::FromSVGFile("resource/icons/edit.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim úprav .cin souboru"), NULL);

	CINTB_CinToolbar->AddSeparator();

	CINT_RevertChanges = CINTB_CinToolbar->AddTool(wxID_CINTREVERTCHANGES, _("Obnoví původní soubor"), wxBitmapBundle::FromSVGFile("resource/icons/revert.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Obnoví původní soubor a smaže veškeré úpravy"), NULL);

	CINTB_CinToolbar->AddSeparator();

	CINT_Save = CINTB_CinToolbar->AddTool(wxID_CINTSAVE, _("Uloží upravený soubor"), wxBitmapBundle::FromSVGFile("resource/icons/save.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Uloží upravené texty do finálního .cin souboru"), NULL);

	CINTB_CinToolbar->AddSeparator();

	CINT_RawView = CINTB_CinToolbar->AddTool(wxID_CIN_SHOW_RAW, _("Zobrazí CIN v RAW"), wxBitmapBundle::FromSVGFile("resource/icons/raw_view.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Zobrazí CIN soubor v RAW podobě"), NULL);

	CINTB_CinToolbar->Realize();

	VB_CinSizer->Add(CINTB_CinToolbar, 0, wxEXPAND, 5);


	VP_CinScreen->SetSizer(VB_CinSizer);
	VP_CinScreen->Layout();
	VB_CinSizer->Fit(VP_CinScreen);
	SB_EditorWindowBook->AddPage(VP_CinScreen, _("a page"), false);
	VP_IniScreen = new wxPanel(SB_EditorWindowBook, wxID_INISCREEN, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_IniSizer;
	VB_IniSizer = new wxBoxSizer(wxVERTICAL);

	INITB_IniToolbar = new wxToolBar(VP_IniScreen, wxID_INITOOLBAR, wxDefaultPosition, wxDefaultSize, wxTB_FLAT | wxTB_HORIZONTAL);
	INIT_Edit = INITB_IniToolbar->AddTool(wxID_INITEDIT, _("Zapne režim úprav"), wxBitmapBundle::FromSVGFile("resource/icons/edit.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim úprav .ini souboru"), NULL);

	INIT_Search = INITB_IniToolbar->AddTool(wxID_INITSEARCH, _("Vyhledat"), wxBitmapBundle::FromSVGFile("resource/icons/search.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Otevře okno pro vyhledávání textu v .ini souboru"), NULL);

	INITB_IniToolbar->AddSeparator();

	INIT_ShowNode = INITB_IniToolbar->AddTool(wxID_INITSHOWNODE, _("Zobrazí node graf .ini"), wxBitmapBundle::FromSVGFile("resource/icons/node_graph.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zobrazí .ini soubor jako node graf"), NULL);

	INITB_IniToolbar->AddSeparator();

	INIT_RevertChanges = INITB_IniToolbar->AddTool(wxID_INITREVERTCHANGES, _("Obnoví původní soubor"), wxBitmapBundle::FromSVGFile("resource/icons/revert.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Obnoví původní soubor a smaže veškeré úpravy"), NULL);

	INITB_IniToolbar->AddSeparator();

	INIT_Save = INITB_IniToolbar->AddTool(wxID_INITSAVE, _("Uloží upravený soubor"), wxBitmapBundle::FromSVGFile("resource/icons/save.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Uloží upravené texty do finálního .ini souboru"), NULL);

	INITB_IniToolbar->Realize();

	VB_IniSizer->Add(INITB_IniToolbar, 0, wxEXPAND, 5);


	VP_IniScreen->SetSizer(VB_IniSizer);
	VP_IniScreen->Layout();
	VB_IniSizer->Fit(VP_IniScreen);
	SB_EditorWindowBook->AddPage(VP_IniScreen, _("a page"), false);
	VP_CrsScreen = new wxPanel(SB_EditorWindowBook, wxID_CRSSCREEN, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_CrsSizer;
	VB_CrsSizer = new wxBoxSizer(wxVERTICAL);

	CRSTB_CrsToolbar = new wxToolBar(VP_CrsScreen, wxID_CRSTOOLBAR, wxDefaultPosition, wxDefaultSize, wxTB_FLAT | wxTB_HORIZONTAL);
	CRST_Edit = CRSTB_CrsToolbar->AddTool(wxID_CRSTEDIT, _("Zapne režim úpravy"), wxBitmapBundle::FromSVGFile("resource/icons/edit.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Přepne do režimu úpravy .crs"), NULL);

	CRST_Add = CRSTB_CrsToolbar->AddTool(wxID_CRSTADD, _("Přidá nový záznam"), wxBitmapBundle::FromSVGFile("resource/icons/add.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Přidá nový záznam do .crs souboru"), NULL);

	CRSTB_CrsToolbar->AddSeparator();

	CRST_RevertChanges = CRSTB_CrsToolbar->AddTool(wxID_CRSTREVERTCHANGES, _("Obnoví původní soubor"), wxBitmapBundle::FromSVGFile("resource/icons/revert.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Obnoví původní soubor a smaže veškeré úpravy"), NULL);

	CRSTB_CrsToolbar->AddSeparator();

	CRST_Save = CRSTB_CrsToolbar->AddTool(wxID_CRSTSAVE, _("Uloží upravený soubor"), wxBitmapBundle::FromSVGFile("resource/icons/save.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Uloží upravené texty do finálního .crs souboru"), NULL);

	CRSTB_CrsToolbar->AddSeparator();

	CRST_RawView = CRSTB_CrsToolbar->AddTool(wxID_CRS_SHOW_RAW, _("Zobrazí CRS v RAW"), wxBitmapBundle::FromSVGFile("resource/icons/raw_view.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Zobrazí CRS soubor v RAW podobě"), NULL);

	CRSTB_CrsToolbar->Realize();

	VB_CrsSizer->Add(CRSTB_CrsToolbar, 0, wxEXPAND, 5);


	VP_CrsScreen->SetSizer(VB_CrsSizer);
	VP_CrsScreen->Layout();
	VB_CrsSizer->Fit(VP_CrsScreen);
	SB_EditorWindowBook->AddPage(VP_CrsScreen, _("a page"), false);
	VP_SoundScreen = new wxPanel(SB_EditorWindowBook, wxID_SOUNDSCREEN, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_SoundSizer;
	VB_SoundSizer = new wxBoxSizer(wxVERTICAL);

	SNDTB_SoundToolbar = new wxToolBar(VP_SoundScreen, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxTB_FLAT | wxTB_HORIZONTAL);
	SNDT_Play = SNDTB_SoundToolbar->AddTool(wxID_PLAYSND, _("Přehraje zvolený zvukový soubor"), wxBitmapBundle::FromSVGFile("resource/icons/play.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Spustí přehrávání zvoleného zvukového souboru"), NULL);

	SNDT_Pause = SNDTB_SoundToolbar->AddTool(wxID_PAUSESND, _("Pozastavý právě přehrávaný zvukový soubor"), wxBitmapBundle::FromSVGFile("resource/icons/pause.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Pozastaví přehrávání zvoleného zvukového souboru"), NULL);

	SNDT_Stop = SNDTB_SoundToolbar->AddTool(wxID_STOPSND, _("Zastaví aktuálně přehrávaný soubor"), wxBitmapBundle::FromSVGFile("resource/icons/stop.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Zastaví přehrávání aktuálního souboru"), NULL);

	SNDT_BackwardPlay = SNDTB_SoundToolbar->AddTool(wxID_BACKWARDSND, _("Přetočí zvolený zvukový soubor zpět"), wxBitmapBundle::FromSVGFile("resource/icons/rewind.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Přetočí přehrávaný zvuk dozadu"), NULL);

	SNDT_ForwardPlay = SNDTB_SoundToolbar->AddTool(wxID_FORWARDSND, _("Přetočí zvolený zvukový soubor vpřed"), wxBitmapBundle::FromSVGFile("resource/icons/forward.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Přetočí přehrávaný zvuk dopředu"), NULL);

	SNDTB_SoundToolbar->AddSeparator();

	SNDT_AddTrack = SNDTB_SoundToolbar->AddTool(wxID_ADDTRACKSND, _("Přidá novou skladbu do editoru"), wxBitmapBundle::FromSVGFile("resource/icons/add.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Přídá nový řádek skladby do editoru"), NULL);

	SNDT_RemoveTrack = SNDTB_SoundToolbar->AddTool(wxID_REMOVETRACK, _("Odebere vybranou skladbu z editoru"), wxBitmapBundle::FromSVGFile("resource/icons/remove.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Odebere vybraný řádek skladby s editoru"), NULL);
	
	SNDT_Copy = SNDTB_SoundToolbar->AddTool(wxID_COPYSND, _("Zkopíruje výběr zvuku do schránky"), wxBitmapBundle::FromSVGFile("resource/icons/copy.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Zkopíruje vyběr do schránky"), NULL);

	SNDT_Paste = SNDTB_SoundToolbar->AddTool(wxID_PASTESND, _("Vloží vyběr zvuku ze schránky"), wxBitmapBundle::FromSVGFile("resource/icons/paste.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Vloží výběr ze schránky"), NULL);

	SNDTB_SoundToolbar->AddSeparator();

	SNDT_Spectrogram = SNDTB_SoundToolbar->AddTool(wxID_SPECTROGRAMSND, _("Zobrazí Spektogram zvukové stopy"), wxBitmapBundle::FromSVGFile("resource/icons/spectrogram_sound.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Zobrazí Spektrogram vybrané zvukové stopy"), NULL);

	SNDT_InsertVoid = SNDTB_SoundToolbar->AddTool(wxID_VOIDSND, _("Vložít ticho do vybrané zvukové"), wxBitmapBundle::FromSVGFile("resource/icons/insert_void_sound.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Nahradí nebo vloží ticho do vybrané části zvukové stopy"), NULL);

	SNDT_FadeIn = SNDTB_SoundToolbar->AddTool(wxID_FADEINSND, _("Vytvoří na zvukové stopě postupný náběh - FadeIn efekt"), wxBitmapBundle::FromSVGFile("resource/icons/fade_in_sound.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Upraví vybranou zvukovou stupu na postupný náběh hlasitosti efekt - FadeIn"), NULL);

	SNDT_FadeOut = SNDTB_SoundToolbar->AddTool(wxID_FADEOUTSND, _("Vytvoří na zvukové stopě postupné snížení hlasitosti - FadeOut efekt"), wxBitmapBundle::FromSVGFile("resource/icons/fade_out_sound.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Upraví vybranou zvukovou stupu na postupné zeslebaní hlasitosti efekt - FadeOut"), NULL);

	SNDT_Cut = SNDTB_SoundToolbar->AddTool(wxID_CUTAUDIOSND, _("Odebere vybranou část zvukové stopy"), wxBitmapBundle::FromSVGFile("resource/icons/cut_sound.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Vyjme vybranou část zvukové stopy"), NULL);

	SNDTB_SoundToolbar->AddSeparator();

	SNDT_Export = SNDTB_SoundToolbar->AddTool(wxID_EXPORTSND, _("Vyexportuje zvolený zvukový soubor"), wxBitmapBundle::FromSVGFile("resource/icons/export.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Vyexportuje zvolený soubor mimo CPal4D editor"), NULL);

	SNDT_Import = SNDTB_SoundToolbar->AddTool(wxID_IMPORTSND, _("Naimportuje zvolený soubor do CPal4D editoru"), wxBitmapBundle::FromSVGFile("resource/icons/import.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Otevře okno pro import zvuků do CPal4D editoru"), NULL);

	SNDTB_SoundToolbar->AddSeparator();

	SNDT_RevertChanges = SNDTB_SoundToolbar->AddTool(wxID_SNDTREVERTCHANGES, _("Obnoví původní soubor"), wxBitmapBundle::FromSVGFile("resource/icons/revert.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Obnoví původní soubor a smaže veškeré úpravy"), NULL);

	SNDTB_SoundToolbar->AddSeparator();

	SNDT_Save = SNDTB_SoundToolbar->AddTool(wxID_SNDTSAVE, _("Uloží upravený soubor"), wxBitmapBundle::FromSVGFile("resource/icons/save.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Uloží úpravy do finálního zvukového souboru"), NULL);

	SNDTB_SoundToolbar->Realize();

	VB_SoundSizer->Add(SNDTB_SoundToolbar, 0, wxEXPAND, 5);


	VP_SoundScreen->SetSizer(VB_SoundSizer);
	VP_SoundScreen->Layout();
	VB_SoundSizer->Fit(VP_SoundScreen);
	SB_EditorWindowBook->AddPage(VP_SoundScreen, _("a page"), false);
	VP_VideoScreen = new wxPanel(SB_EditorWindowBook, wxID_VIDEOSCREEN, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_VideoSizer;
	VB_VideoSizer = new wxBoxSizer(wxVERTICAL);

	VIDTB_Toolbar = new wxToolBar(VP_VideoScreen, wxID_VIDEOTOOLBAR, wxDefaultPosition, wxDefaultSize, wxTB_FLAT | wxTB_HORIZONTAL);
	VDT_Edit = VIDTB_Toolbar->AddTool(wxID_VDTEDIT, _("Zapne režim úpravy"), wxBitmapBundle::FromSVGFile("resource/icons/edit.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Přepne do režimu úpravy videa"), NULL);
	
	VIDTB_Toolbar->AddSeparator();

	VDT_PlayVideo = VIDTB_Toolbar->AddTool(wxID_PLAYVID, _("Přehraje zvolený video soubor"), wxBitmapBundle::FromSVGFile("resource/icons/play.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Spustí přehrávání zvoleného video souboru"), NULL);

	VDT_PauseVideo = VIDTB_Toolbar->AddTool(wxID_PAUSEVIDEO, _("Pozastavý právě přehrávaný video soubor"), wxBitmapBundle::FromSVGFile("resource/icons/pause.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Pozastaví přehrávání zvoleného video souboru"), NULL);

	VDT_StopVideo = VIDTB_Toolbar->AddTool(wxID_STOPVIDEO, _("Zastaví aktuálně přehrávané video"), wxBitmapBundle::FromSVGFile("resource/icons/stop.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString,  _("Zastaví přehrávání aktuálního videa"), NULL);

	VDT_BackwardPlay = VIDTB_Toolbar->AddTool(wxID_BACKWARDPLAYVIDEO, _("Přetočí zvolený video soubor zpět"), wxBitmapBundle::FromSVGFile("resource/icons/rewind.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Přetočí přehrávané video dozadu"), NULL);

	VDT_ForwardPlay = VIDTB_Toolbar->AddTool(wxID_FORWARDPLAYVIDEO, _("Přetočí zvolený video soubor vpřed"), wxBitmapBundle::FromSVGFile("resource/icons/forward.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Přetočí přehrávané video dopředu"), NULL);

	VIDTB_Toolbar->AddSeparator();

	VDT_Select = VIDTB_Toolbar->AddTool(wxID_VDTSELECT, _("Zapne režim výběru/posunu"), wxBitmapBundle::FromSVGFile("resource/icons/select.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim výběru a posunu klipů"), NULL);

	VDT_Razor = VIDTB_Toolbar->AddTool(wxID_VDTRAZOR, _("Spustí režim \"žiletky\""), wxBitmapBundle::FromSVGFile("resource/icons/razor.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim \"žiletka\" ke stříhání klipů"), NULL);

	VDT_MakrIn = VIDTB_Toolbar->AddTool(wxID_VDTMARKIN, _("Vyznačí vstupní bod"), wxBitmapBundle::FromSVGFile("resource/icons/mark_in.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Vyznační vstupní bod klipu"), NULL);

	VDT_MarkOut = VIDTB_Toolbar->AddTool(wxID_VDTMARKOUT, _("Vyznačí výstupní bod"), wxBitmapBundle::FromSVGFile("resource/icons/mark_out.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Vyznačí výstupní bod klipu"), NULL);

	VIDTB_Toolbar->AddSeparator();

	VDT_AddVidTrack = VIDTB_Toolbar->AddTool(wxID_VDTADDVIDTRACK, _("Přidá video stopu"), wxBitmapBundle::FromSVGFile("resource/icons/add_video.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Přidá novou video stopu"), NULL);

	VDT_AddAudioTrack = VIDTB_Toolbar->AddTool(wxID_VDTADDAUDIOTRACK, _("Přidá zvukovou stopu"), wxBitmapBundle::FromSVGFile("resource/icons/add_audio.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Přidá novou zvukovou stopu"), NULL);

	VDT_RemoveTrack = VIDTB_Toolbar->AddTool(wxID_VDTREMOVETRACK, _("Smaže stopu"), wxBitmapBundle::FromSVGFile("resource/icons/remove_track.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Smaže vybranou stopu"), NULL);

	VDT_DeleteClip = VIDTB_Toolbar->AddTool(wxID_VDTDELETECLIP, _("Smaže klip"), wxBitmapBundle::FromSVGFile("resource/icons/delete_clip.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Smaže vybraný klip"), NULL);

	VDT_Snap = VIDTB_Toolbar->AddTool(wxID_VDTSNAP, _("Zapne přichytávání"), wxBitmapBundle::FromSVGFile("resource/icons/snap_grid.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne přichytávání klipů"), NULL);

	VIDTB_Toolbar->AddSeparator();

	VDT_LinkClips = VIDTB_Toolbar->AddTool(wxID_VDTLINKCLIPS, _("Propojí video a zvuk"), wxBitmapBundle::FromSVGFile("resource/icons/link.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Spojí klip a zvukovou stopu k sobě"), NULL);

	VDT_UnLinkClips = VIDTB_Toolbar->AddTool(wxID_VDTUNLINKCLIPS, _("Rozpojí video a zvuk"), wxBitmapBundle::FromSVGFile("resource/icons/unlink.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Rozpojít video a zvukovou stopu od sebe"), NULL);

	VIDTB_Toolbar->AddSeparator();

	VDT_AddEffect = VIDTB_Toolbar->AddTool(wxID_VDTADDEFFECT, _("Přidá efekt"), wxBitmapBundle::FromSVGFile("resource/icons/effect.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Přidá efekt do videa"), NULL);

	VDT_FadeIn = VIDTB_Toolbar->AddTool(wxID_VDTFADEIN, _("Vytvoří na postupný náběh - FadeIn efekt"), wxBitmapBundle::FromSVGFile("resource/icons/fade_in_sound.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Upraví vybraný klip efektem postupného náběhu - FadeIn"), NULL);

	VDT_FadeOut = VIDTB_Toolbar->AddTool(wxID_VDTFADEOUT, _("Vytvoří na postupné zeslábnutí - FadeOut efekt"), wxBitmapBundle::FromSVGFile("resource/icons/fade_out_sound.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Upraví vybraný klip efektem postupného zeslabení - FadeOut"), NULL);

	VIDTB_Toolbar->AddSeparator();

	VDT_Export = VIDTB_Toolbar->AddTool(wxID_EXPORTVIDEO, _("Vyexportuje zvolený video soubor"), wxBitmapBundle::FromSVGFile("resource/icons/export.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Vyexportuje zvolený soubor mimo CPal4D editor"), NULL);

	VDT_Import = VIDTB_Toolbar->AddTool(wxID_IMPORTVIDEO, _("Naimportuje zvolený soubor do CPal4D editoru"), wxBitmapBundle::FromSVGFile("resource/icons/import.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Otevře okno pro import videí do CPal4D editoru"), NULL);
	
	VIDTB_Toolbar->AddSeparator();

	VDT_RevertChanges = VIDTB_Toolbar->AddTool(wxID_VDTREVERTCHANGES, _("Obnoví původní soubor"), wxBitmapBundle::FromSVGFile("resource/icons/revert.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Obnoví původní soubor a smaže veškeré úpravy"), NULL);

	VIDTB_Toolbar->AddSeparator();

	VDT_Save = VIDTB_Toolbar->AddTool(wxID_VDTSAVE, _("Uloží upravený soubor"), wxBitmapBundle::FromSVGFile("resource/icons/save.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Uloží úpravy do finálního video souboru"), NULL);

	VIDTB_Toolbar->Realize();

	VB_VideoSizer->Add(VIDTB_Toolbar, 0, wxEXPAND, 5);


	VP_VideoScreen->SetSizer(VB_VideoSizer);
	VP_VideoScreen->Layout();
	VB_VideoSizer->Fit(VP_VideoScreen);
	SB_EditorWindowBook->AddPage(VP_VideoScreen, _("a page"), false);
	VP_RawViewerScreen = new wxPanel(SB_EditorWindowBook, wxID_RAWVIEWERSCREEN, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_RawViewerSizer;
	VB_RawViewerSizer = new wxBoxSizer(wxVERTICAL);

	RAWTB_Toolbar = new wxToolBar(VP_RawViewerScreen, wxID_RAWVIEWERTOOLBAR, wxDefaultPosition, wxDefaultSize, wxTB_FLAT | wxTB_HORIZONTAL);
	RAWT_ColorView = RAWTB_Toolbar->AddTool(wxID_RAWCOLORVIEW, _("Zobrazí obarvené dekódované části"), wxBitmapBundle::FromSVGFile("resource/icons/color_view.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zobrazí obarvené části využité při dekódování"), NULL);

	RAWT_Padding = RAWTB_Toolbar->AddTool(wxID_RAWPADDING, _("Odebere odělovací nuly v souboru"), wxBitmapBundle::FromSVGFile("resource/icons/padding.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Odebere nuly použité pro oddělení částí v souboru"), NULL);

	RAWT_TranslatedView = RAWTB_Toolbar->AddTool(wxID_RAWTRANSLATEDVIEW, _("Zobrazí přeložení dekódovaný text"), wxBitmapBundle::FromSVGFile("resource/icons/translated_view.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zobrazí dekódovaný text v souboru"), NULL);

	RAWT_OffsetView = RAWTB_Toolbar->AddTool(wxID_RAWOFFSETVIEW, _("Zobrazí linku složení souboru"), wxBitmapBundle::FromSVGFile("resource/icons/offset_view.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zobrazí obarvenou linku s obashem souboru"), NULL);

	RAWT_HexView = RAWTB_Toolbar->AddTool(wxID_RAWHEXVIEW, _("Zobrazí soubor v HEX podobě"), wxBitmapBundle::FromSVGFile("resource/icons/hex_view.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zobrazí soubor jako HEX hodnoty"), NULL);

	RAWT_RAWView = RAWTB_Toolbar->AddTool(wxID_RAWVIEW, _("Zobrazí soubor v RAW"), wxBitmapBundle::FromSVGFile("resource/icons/raw_view.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zobrazí souboru v surovém RAW stavu"), NULL);

	RAWTB_Toolbar->AddSeparator();

	RAWT_RawOff = RAWTB_Toolbar->AddTool(wxID_RAWOFF, _("Zobrazí soubor v RAW"), wxBitmapBundle::FromSVGFile("resource/icons/raw_off.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Vypne zobrazení souboru v RAW"), NULL);

	
	RAWTB_Toolbar->Realize();

	VB_RawViewerSizer->Add(RAWTB_Toolbar, 0, wxEXPAND, 5);


	VP_RawViewerScreen->SetSizer(VB_RawViewerSizer);
	VP_RawViewerScreen->Layout();
	VB_RawViewerSizer->Fit(VP_RawViewerScreen);
	SB_EditorWindowBook->AddPage(VP_RawViewerScreen, _("a page"), false);
	VP_HScreen = new wxPanel(SB_EditorWindowBook, wxID_VPHSCREEN, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_HSizer;
	VB_HSizer = new wxBoxSizer(wxVERTICAL);

	HTB_HToolbar = new wxToolBar(VP_HScreen, wxID_HTBHTOOLBAR, wxDefaultPosition, wxDefaultSize, wxTB_FLAT | wxTB_HORIZONTAL);
	HT_Edit = HTB_HToolbar->AddTool(wxID_HTEDIT, _("Zapne režim úprav"), wxBitmapBundle::FromSVGFile("resource/icons/edit.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_CHECK, wxEmptyString, _("Zapne režim úprav .h souboru"), NULL);

	HTB_HToolbar->AddSeparator();

	HT_RevertChanges = HTB_HToolbar->AddTool(wxID_HTREVERTCHANGES, _("Obnoví původní soubor"), wxBitmapBundle::FromSVGFile("resource/icons/revert.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Obnoví původní soubor a smaže veškeré úpravy"), NULL);

	HTB_HToolbar->AddSeparator();

	HT_Save = HTB_HToolbar->AddTool(wxID_HTSAVE, _("Uloží upravený soubor"), wxBitmapBundle::FromSVGFile("resource/icons/save.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Uloží upravené texty do finálního .h souboru"), NULL);

	HTB_HToolbar->Realize();

	VB_HSizer->Add(HTB_HToolbar, 0, wxEXPAND, 5);


	VP_HScreen->SetSizer(VB_HSizer);
	VP_HScreen->Layout();
	VB_HSizer->Fit(VP_HScreen);
	SB_EditorWindowBook->AddPage(VP_HScreen, _("a page"), false);

	VB_EditorSizer->Add(SB_EditorWindowBook, 1, wxEXPAND | wxALL, 5);
	VB_EditorTitleSizer->Add(VB_EditorSizer, 1, wxEXPAND, 5);

	VP_Editor->SetSizer(VB_EditorTitleSizer);
	VP_Editor->Layout();
	VB_EditorTitleSizer->Fit(VP_Editor);
	HB_MainEditorSizer->Add(VP_Editor, 1, wxEXPAND, 5);

	SplitterEditorProperties = new wxStaticLine(this, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_MainEditorSizer->Add(SplitterEditorProperties, 0, wxEXPAND | wxALL, 5);

	VP_Properties = new wxPanel(this, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_PropertiesSizer;
	VB_PropertiesSizer = new wxBoxSizer(wxVERTICAL);

	VB_PropertiesSizer->SetMinSize(wxSize(650, -1));
	Txt_PropertiesTitle = new wxStaticText(VP_Properties, wxID_TXTPROPERTIESTITLE, _("Nástroje"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_PropertiesTitle->Wrap(-1);
	VB_PropertiesSizer->Add(Txt_PropertiesTitle, 0, wxALIGN_CENTER_HORIZONTAL | wxALL, 5);

	NB_ToolsNotebook = new wxNotebook(VP_Properties, wxID_NBTOOLSNOTEBOOK, wxDefaultPosition, wxDefaultSize, 0);
	WP_PropertiesPagePanel = new wxPanel(NB_ToolsNotebook, wxID_WPPROPERTIESPAGEPANEL, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_PropertiesPageSizer;
	VB_PropertiesPageSizer = new wxBoxSizer(wxVERTICAL);

	GP_PropertiesGrid = new wxPropertyGrid(WP_PropertiesPagePanel, wxID_GPPROPERTIESGRID, wxDefaultPosition, wxDefaultSize, wxPG_DEFAULT_STYLE | wxPG_SPLITTER_AUTO_CENTER | wxPG_TOOLTIPS);
	VB_PropertiesPageSizer->Add(GP_PropertiesGrid, 1, wxEXPAND | wxALL, 5);


	WP_PropertiesPagePanel->SetSizer(VB_PropertiesPageSizer);
	WP_PropertiesPagePanel->Layout();
	VB_PropertiesPageSizer->Fit(WP_PropertiesPagePanel);
	NB_ToolsNotebook->AddPage(WP_PropertiesPagePanel, _("Vlastnosti"), false);
	WP_ToolPagePanel = new wxPanel(NB_ToolsNotebook, wxID_WPTOOLSPAGEPANEL, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_ToolPageSizer;
	VB_ToolPageSizer = new wxBoxSizer(wxVERTICAL);

	ScrlWin_ToolsPanel = new wxScrolledWindow(WP_ToolPagePanel, wxID_SCRLWINTOOLSPANEL, wxDefaultPosition, wxDefaultSize, wxHSCROLL | wxVSCROLL);
	ScrlWin_ToolsPanel->SetScrollRate(15, 15);
	wxBoxSizer* VB_ScrlWinSizer;
	VB_ScrlWinSizer = new wxBoxSizer(wxVERTICAL);


	ScrlWin_ToolsPanel->SetSizer(VB_ScrlWinSizer);
	ScrlWin_ToolsPanel->Layout();
	VB_ScrlWinSizer->Fit(ScrlWin_ToolsPanel);
	VB_ToolPageSizer->Add(ScrlWin_ToolsPanel, 1, wxEXPAND | wxALL, 5);


	WP_ToolPagePanel->SetSizer(VB_ToolPageSizer);
	WP_ToolPagePanel->Layout();
	VB_ToolPageSizer->Fit(WP_ToolPagePanel);
	NB_ToolsNotebook->AddPage(WP_ToolPagePanel, _("Nástroje"), false);
	WP_HistoryPagePanel = new wxPanel(NB_ToolsNotebook, wxID_WPHISTORYPAGEPANEL, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_HIStoryPageSizer;
	VB_HIStoryPageSizer = new wxBoxSizer(wxVERTICAL);

	LstCtrl_History = new wxListCtrl(WP_HistoryPagePanel, wxID_LSTCTRLHISTORY, wxDefaultPosition, wxDefaultSize, wxLC_HRULES | wxLC_REPORT | wxLC_VRULES);
	VB_HIStoryPageSizer->Add(LstCtrl_History, 1, wxALL | wxEXPAND, 5);

	wxStaticBoxSizer* HSB_FilterModuleHIStory;
	HSB_FilterModuleHIStory = new wxStaticBoxSizer(new wxStaticBox(WP_HistoryPagePanel, wxID_HSBFILTERMODULEHISTORY, _("Filtr historie")), wxHORIZONTAL);

	wxArrayString ChC_HIStoryFilterChoices;
	ChC_HIStoryFilter = new wxChoice(HSB_FilterModuleHIStory->GetStaticBox(), wxID_CHCHISTORYFILTER, wxDefaultPosition, wxDefaultSize, ChC_HIStoryFilterChoices, 0);
	ChC_HIStoryFilter->SetSelection(0);
	HSB_FilterModuleHIStory->Add(ChC_HIStoryFilter, 1, wxALL, 5);


	VB_HIStoryPageSizer->Add(HSB_FilterModuleHIStory, 0, wxEXPAND, 5);


	WP_HistoryPagePanel->SetSizer(VB_HIStoryPageSizer);
	WP_HistoryPagePanel->Layout();
	VB_HIStoryPageSizer->Fit(WP_HistoryPagePanel);
	NB_ToolsNotebook->AddPage(WP_HistoryPagePanel, _("Historie"), true);

	VB_PropertiesSizer->Add(NB_ToolsNotebook, 1, wxEXPAND | wxALL, 5);


	VP_Properties->SetSizer(VB_PropertiesSizer);
	VP_Properties->Layout();
	VB_PropertiesSizer->Fit(VP_Properties);
	HB_MainEditorSizer->Add(VP_Properties, 0, wxEXPAND, 5);


	VB_MainSizer->Add(HB_MainEditorSizer, 1, wxEXPAND, 5);

	wxBoxSizer* VB_ContentBrowserMainSizer;
	VB_ContentBrowserMainSizer = new wxBoxSizer(wxVERTICAL);

	VB_ContentBrowserMainSizer->SetMinSize(wxSize(-1, 250));
	VP_ContentBrowser = new wxPanel(this, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_ContentBrowserSizer;
	VB_ContentBrowserSizer = new wxBoxSizer(wxVERTICAL);

	SplitterEditorContentBrowser = new wxStaticLine(VP_ContentBrowser, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_ContentBrowserSizer->Add(SplitterEditorContentBrowser, 0, wxEXPAND | wxALL, 5);

	Txt_CBTitle = new wxStaticText(VP_ContentBrowser, wxID_ANY, _("Obsah gfx"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_CBTitle->Wrap(-1);
	VB_ContentBrowserSizer->Add(Txt_CBTitle, 0, wxALL | wxALIGN_CENTER_HORIZONTAL, 5);

	CT_MainToolbar = new wxToolBar(VP_ContentBrowser, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxTB_FLAT | wxTB_HORIZONTAL);
	CT_ImportImageGFX = CT_MainToolbar->AddTool(wxID_CTIMPORTIMG, _("Importovat fotku do .gfx souboru"), wxBitmapBundle::FromSVGFile("resource/icons/import_img_gfx.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Otevře okno pro import obrázku do .gfx souboru"), NULL);

	CT_MainToolbar->AddSeparator();

	CT_UnpackImageGFX = CT_MainToolbar->AddTool(wxID_UNPACKGFXIMG, _("Rozbalit vybranou fotku z .gfx souboru"), wxBitmapBundle::FromSVGFile("resource/icons/export_img_gfx.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Vyexportuje vybraný obrázek z .gfx souboru"), NULL);

	CT_UnpackAllGFXImages = CT_MainToolbar->AddTool(wxID_UNPACKALLGFXIMG, _("Rozbalit celý soubor .gfx"), wxBitmapBundle::FromSVGFile("resource/icons/export_all_img_gfx.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Vyexportuje všechny obrázky mimo .gfx soubor"), NULL);

	CT_MainToolbar->AddSeparator();

	CT_DeleteSelectedFrame = CT_MainToolbar->AddTool(wxID_CTDELETESELECTEDFRAME, _("Smaže vybraný obrázek"), wxBitmapBundle::FromSVGFile("resource/icons/delete.svg", wxSize(24, 24)), wxNullBitmap, wxITEM_NORMAL, wxEmptyString, _("Smaže vybraný obrázek z GFX souboru"), NULL);


	CT_MainToolbar->Realize();

	VB_ContentBrowserSizer->Add(CT_MainToolbar, 0, wxEXPAND, 5);

	LCtrl_ContentBrowser = new wxListCtrl(VP_ContentBrowser, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxLC_AUTOARRANGE | wxLC_ICON);
	VB_ContentBrowserSizer->Add(LCtrl_ContentBrowser, 1, wxALL | wxEXPAND, 5);


	VP_ContentBrowser->SetSizer(VB_ContentBrowserSizer);
	VP_ContentBrowser->Layout();
	VB_ContentBrowserSizer->Fit(VP_ContentBrowser);
	VB_ContentBrowserMainSizer->Add(VP_ContentBrowser, 1, wxEXPAND, 5);


	VB_MainSizer->Add(VB_ContentBrowserMainSizer, 0, wxEXPAND, 5);


	this->SetSizer(VB_MainSizer);
	this->Layout();
	MS_StatusBar = this->CreateStatusBar(1, wxSTB_SIZEGRIP, wxID_STATUSBAR);

	this->Centre(wxBOTH);
}

MainFrame::~MainFrame()
{
}


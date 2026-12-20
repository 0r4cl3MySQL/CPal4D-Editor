#pragma once

#include <wx/artprov.h>
#include <wx/xrc/xmlres.h>
#include <wx/intl.h>
#include <wx/string.h>
#include <wx/stattext.h>
#include <wx/gdicmn.h>
#include <wx/font.h>
#include <wx/colour.h>
#include <wx/settings.h>
#include <wx/choice.h>
#include <wx/sizer.h>
#include <wx/statline.h>
#include <wx/clrpicker.h>
#include <wx/statbox.h>
#include <wx/checkbox.h>
#include <wx/panel.h>
#include <wx/bitmap.h>
#include <wx/image.h>
#include <wx/icon.h>
#include <wx/filepicker.h>
#include <wx/combobox.h>
#include <wx/listbook.h>
#include <wx/listctrl.h>
#include <wx/button.h>
#include <wx/dialog.h>

///////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
/// Class DG_Settings
///////////////////////////////////////////////////////////////////////////////
class DG_Settings : public wxDialog
{
private:

protected:
	enum
	{
		wxID_DGSETTINGS = 7450,
		wxID_LSBSETTINGLIST,
		wxID_WPSETTINGSPAGE1PANEL,
		wxID_HSBTHEMESIZER,
		wxID_TXTTHEME,
		wxID_CHCTHEME,
		wxID_SPLITTERAPPTHEMEICONCOLOR,
		wxID_TXTICONCOLORTITLE,
		wxID_CLRPICONCOLOR,
		wxID_VSBBEHAVIORSIZER,
		wxID_TXTLASTPROJECTTITLE,
		wxID_CHBLASTPROJECT,
		wxID_SPLITTERLASTPROJECTAUTOSAVE,
		wxID_TXTAUTOFILLCDR,
		wxID_CHBAUTOFILLCDR,
		wxID_WPSETTINGSPAGE2PANEL,
		wxID_VSBSAVINGPANEL,
		wxID_TXTSAVEANDCOPY,
		wxID_CHCBSAVECOPY,
		CHCBSAVECOPYRUN,
		wxID_WPSTETTINGSPAGE2PANEL,
		wxID_VSBFOLDERS,
		wxID_TXTPROJECTFOLDERTITLE,
		wxID_DRPPROJECTFOLDER,
		wxID_SPLITTERGAMEPROJECT,
		wxID_TXTGAMEFOLDERTITLE,
		wxID_DRPGAMEFOLDER,
		wxID_WPSETTINGPAGE3PANEL,
		wxID_HSBSOUNDSEXPORTFORMAT,
		wxID_TXTSOUNDSFORMATTITLE,
		wxID_CMBBSOUNDFORMAT,
		wxID_WPSETTINGSPAGE5PANEL,
		wxID_HSBGAMECATALOG,
		wxID_TXTGAMETYPE,
		wxID_CHCGAMETYPE,
		wxID_VSBRELEASE,
		wxID_TXTRELEASE,
		wxID_CHCRELEASE,
		wxID_SPLITTERRELEASECONTROLS,
		wxID_BTNADDISSUE,
		wxID_SPLITTERADDREMOVEISSUE,
		wxID_BTNREMOVEISSUE,
		wxID_VSBGAMECATALOGUE,
		wxID_TXTCTRLGAMECATALOGUE,
		wxID_WPCONTROLSPANEL,
		wxID_BTNSAVE,
		wxID_BTNRESTORE,
		wxID_SPLITTERRESTORECANCEL,
		wxID_BTNCANCEL,
		wxID_SPLITTERCANCELCLOSE,
	};

	wxListbook* LsB_SettingsList;
	wxPanel* WP_SettingsPage1Panel;
	wxStaticText* Txt_Theme;
	wxChoice* ChC_Theme;
	wxStaticLine* SplitterAppThemeIconColor;
	wxStaticText* Txt_IconColorTitle;
	wxColourPickerCtrl* ClrP_IconColor;
	wxStaticText* TxtLastProjectTitle;
	wxCheckBox* ChB_LastProject;
	wxStaticLine* SplitterLastProjectAutoSave;
	wxStaticText* Txt_AutoFillCDR;
	wxCheckBox* ChB_AutoFillCDR;
	wxPanel* WP_SettingsPage2Panel;
	wxStaticText* Txt_SaveAndCopy;
	wxCheckBox* ChcB_SaveCopy;
	wxStaticLine* m_staticline37;
	wxStaticText* Txt_SaveCopyRun;
	wxCheckBox* ChcB_SaveCopyRun;
	wxPanel* WP_SettingsPage3Panel;
	wxStaticText* Txt_ProjectFolderTitle;
	wxDirPickerCtrl* DrP_ProjectFolder;
	wxStaticLine* SplitterGameProject;
	wxStaticText* Txt_GameFolderTitle;
	wxDirPickerCtrl* DrP_GameFolder;
	wxPanel* WP_SettingsPage4Panel;
	wxStaticText* Txt_SoundFormatTitle;
	wxComboBox* CmbB_SoundFormat;
	wxPanel* WP_SettingsPage5Panel;
	wxStaticText* Txt_GameType;
	wxChoice* ChC_GameType;
	wxStaticText* Txt_Release;
	wxChoice* ChC_Release;
	wxStaticLine* SplitterReleaseControls;
	wxButton* Btn_AddIssue;
	wxStaticLine* SplitterAddRemoveIssue;
	wxButton* Btn_RemoveIssue;
	wxTextCtrl* TxtCtrl_GameCatalogue;
	wxPanel* WP_ControlsPanel;
	wxButton* Btn_Save;
	wxButton* Btn_Restore;
	wxStaticLine* SplitterRestoreCancel;
	wxButton* Btn_Cancel;
	wxStaticLine* SplitterCancelClose;
	wxButton* Btn_Close;

public:

	DG_Settings(wxWindow* parent, wxWindowID id = wxID_DGSETTINGS, const wxString& title = _("Nastavení"), const wxPoint& pos = wxDefaultPosition, const wxSize& size = wxSize(400, 325), long style = wxDEFAULT_DIALOG_STYLE);

	~DG_Settings();

};
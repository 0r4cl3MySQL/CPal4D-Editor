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
#include <wx/listbox.h>
#include <wx/sizer.h>
#include <wx/statline.h>
#include <wx/choice.h>
#include <wx/button.h>
#include <wx/bitmap.h>
#include <wx/image.h>
#include <wx/icon.h>
#include <wx/textctrl.h>
#include <wx/propgrid/propgrid.h>
#include <wx/propgrid/advprops.h>
#include <wx/panel.h>
#include <wx/dialog.h>

///////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
/// Class DG_SaveEditor
///////////////////////////////////////////////////////////////////////////////
class DG_SaveEditor : public wxDialog
{
private:

protected:
	enum
	{
		wxID_DGSAVEEDITOR = 8950,
		wxID_WPMAINPANEL,
		wxID_TXTREGTREE,
		wxID_LSTBREGTREE,
		wxID_TXTTOOLS,
		wxID_SPLITTERTOOLSGAME,
		wxID_TXTGAMETYPE,
		wxID_CHCGAMETYPE,
		wxID_SPLITTERGAMEPROFILE,
		wxID_TXTPROFILE,
		wxID_CHCPROFILE,
		wxID_SPLITTERPROFILECONTROLS,
		wxID_BTNBACKUP,
		wxID_SPLITTERBACKUPCONVERT,
		wxID_BTNCONVERTFORMAT,
		wxID_SPLITTERCONVERTRELOAD,
		wxID_BTNRELOAD,
		wxID_SPLITTERRELOADADDKEY,
		wxID_BTNADDKEY,
		wxID_SPLITTERCONTROLSREG,
		wxID_TXTREGPATH,
		wxID_TXTCTRLREGPATH,
		wxID_SPLITTERREGCHECKSUM,
		wxID_TXTCHECKSUM,
		wxID_TXTCTRLCHECKSUM,
		wxID_SPLITTERCHECKSUMKEY,
		wxID_PGKEYS,
		wxID_TXTRAWHEX,
		wxID_TXTCTRLRAWHEX,
		wxID_SPLITTERAWSAVE,
		wxID_BTNSAVEREG,
	};

	wxPanel* WP_MainPanel;
	wxStaticText* Txt_RegTree;
	wxListBox* LstB_RegTree;
	wxStaticText* Txt_Tools;
	wxStaticLine* SplitterToolsGame;
	wxStaticText* Txt_GameType;
	wxChoice* ChC_GameType;
	wxStaticLine* SplitterGameProfile;
	wxStaticText* Txt_Profile;
	wxChoice* ChC_Profile;
	wxStaticLine* SplitterProfileControls;
	wxButton* Btn_BackUp;
	wxStaticLine* SplitterBackupConvert;
	wxButton* Btn_ConvertFormat;
	wxStaticLine* SplitterConvertReload;
	wxButton* Btn_Reload;
	wxStaticLine* SplitterReloadAddKey;
	wxButton* Btn_AddKey;
	wxStaticLine* SplitterControlsReg;
	wxStaticText* Txt_RegPath;
	wxTextCtrl* TxtCtrl_RegPath;
	wxStaticLine* SplitterRegCheckSum;
	wxStaticText* Txt_CheckSum;
	wxTextCtrl* TxtCtrl_CheckSum;
	wxStaticLine* SplitterCheckSumKey;
	wxPropertyGrid* PG_Keys;
	wxStaticText* Txt_RawHex;
	wxTextCtrl* TxtCtrl_RawHex;
	wxStaticLine* SplitterRawSave;
	wxButton* Btn_SaveReg;

public:

	DG_SaveEditor(wxWindow* parent, wxWindowID id = wxID_DGSAVEEDITOR, const wxString& title = _("Editor uložených pozic (savů)"), const wxPoint& pos = wxDefaultPosition, const wxSize& size = wxSize(900, 600), long style = wxDEFAULT_DIALOG_STYLE | wxMAXIMIZE_BOX | wxMINIMIZE_BOX);

	~DG_SaveEditor();

};
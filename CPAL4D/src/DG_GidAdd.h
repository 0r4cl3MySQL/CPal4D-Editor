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
#include <wx/spinctrl.h>
#include <wx/sizer.h>
#include <wx/statline.h>
#include <wx/choice.h>
#include <wx/checkbox.h>
#include <wx/button.h>
#include <wx/bitmap.h>
#include <wx/image.h>
#include <wx/icon.h>
#include <wx/statbox.h>
#include <wx/panel.h>
#include <wx/dialog.h>

///////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
/// Class DG_AddGID
///////////////////////////////////////////////////////////////////////////////
class DG_AddGID : public wxDialog
{
private:

protected:
	enum
	{
		wxID_DGADDGID = 7050,
		wxID_WPMAINPANELSIZER,
		wxID_HSBGIDSIZER,
		wxID_TXTGIDIDTITLE,
		wxID_SPNCTRLGIDID,
		wxID_SPLITTERIDEXISTINGID,
		wxID_TXTEXISTINGID,
		wxID_CHCEXISTINGID,
		wxID_SPLITTERCONTROLSID,
		wxID_TXTUNBINDEDONLY,
		wxID_CHBUNBINDEDONLY,
		wxID_SPLITTERUNBINDEDDABING,
		wxID_TXTONLYDABING,
		wxID_CHBDABINGONLY,
		wxID_SPLITTERONLYDABINGCLEAR,
		wxID_HSBPARTSSIZER,
		wxID_TXTPARTSTITLE,
		wxID_SPNCTRLPARTS,
		wxID_TXTPERSONTITLE,
		wxID_CHCPERSON,
		wxID_SPNCTRLEXTRA,
		wxID_BTNCREATE,
		wxID_SPLITTERCREATECANCEL,
	};

	wxPanel* WP_MainSizerPanel;
	wxStaticText* Txt_GidIdTitle;
	wxSpinCtrl* SpnCtrl_GidID;
	wxStaticLine* SplitterIdExistingId;
	wxStaticText* Txt_ExistingId;
	wxChoice* ChC_ExistingId;
	wxStaticLine* SplitterControlsId;
	wxStaticText* Txt_UnbindedOnly;
	wxCheckBox* ChB_UnbindedOnly;
	wxStaticLine* SplitterUnbindedDabing;
	wxStaticText* Txt_OnlyDabing;
	wxCheckBox* ChB_DabingOnly;
	wxStaticLine* SplitterOnlyDabingClear;
	wxButton* Btn_Clear;
	wxStaticText* Txt_PartsTitle;
	wxSpinCtrl* SpnCtrlParts;
	wxStaticText* Txt_PersonTitle;
	wxChoice* ChC_Person;
	wxSpinCtrl* SpnCtrl_Extra;
	wxButton* Btn_Create;
	wxStaticLine* SplitterCreateCancel;
	wxButton* Btn_Cancel;

public:

	DG_AddGID(wxWindow* parent, wxWindowID id = wxID_DGADDGID, const wxString& title = _("Vytvořit nový GID ID"), const wxPoint& pos = wxDefaultPosition, const wxSize& size = wxSize(387, 395), long style = wxDEFAULT_DIALOG_STYLE);

	~DG_AddGID();

};
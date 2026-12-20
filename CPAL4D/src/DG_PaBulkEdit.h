#pragma once

#include <wx/artprov.h>
#include <wx/xrc/xmlres.h>
#include <wx/intl.h>
#include <wx/string.h>
#include <wx/checkbox.h>
#include <wx/gdicmn.h>
#include <wx/font.h>
#include <wx/colour.h>
#include <wx/settings.h>
#include <wx/spinctrl.h>
#include <wx/sizer.h>
#include <wx/statbox.h>
#include <wx/button.h>
#include <wx/bitmap.h>
#include <wx/image.h>
#include <wx/icon.h>
#include <wx/statline.h>
#include <wx/panel.h>
#include <wx/dialog.h>

///////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
/// Class DG_PaBulkEdit
///////////////////////////////////////////////////////////////////////////////
class DG_PaBulkEdit : public wxDialog
{
private:

protected:
	enum
	{
		wxID_DGPABULKEDIT = 7250,
		wxID_WPMAINPANEL,
		wxID_HSBGFXSIZER,
		wxID_CHSBGFXID,
		wxID_SPNCTRLGFXID,
		wxID_HSBDELAYSIZER,
		wxID_CHCBDELAY,
		wxID_SPNCTRLDELAY,
		wxID_HSBSEQUENCEIDSIZER,
		wxID_CHCBACTIONID,
		wxID_SPNCTRLSEQUENCEID,
		wxID_HSBZOFFSETSIZER,
		wxID_CHCBZOFFSET,
		wxID_SPNCTRLZOFFSET,
		wxID_HSBEVENTIDSIZER,
		wxID_CHCBEVENTID,
		wxID_SPNCTRLEVENTID,
		wxID_HSBPARAMETERSIZER,
		wxID_CHCBPARAMETER,
		wxID_SPNCTRLAPRAMETER,
		wxID_BTNEDIT,
		wxID_SPLITTEREDITCLOSE,
	};

	wxPanel* WP_MainPanel;
	wxCheckBox* ChcB_GfxId;
	wxSpinCtrl* SpnCtrl_GfxId;
	wxCheckBox* ChcB_Delay;
	wxSpinCtrl* SpnCtrl_Delay;
	wxCheckBox* ChcB_ActionId;
	wxSpinCtrl* SpnCtrl_SequenceId;
	wxCheckBox* ChcB_ZOffset;
	wxSpinCtrl* SpnCtrl_ZOffset;
	wxCheckBox* ChcB_EventId;
	wxSpinCtrl* SpnCtrl_EventId;
	wxCheckBox* ChcB_Parameter;
	wxSpinCtrl* SpnCtrl_Parameter;
	wxButton* Btn_Edit;
	wxStaticLine* SplitterEditClose;
	wxButton* Btn_Close;

public:

	DG_PaBulkEdit(wxWindow* parent, wxWindowID id = wxID_DGPABULKEDIT, const wxString& title = _("Úprava PA animace"), const wxPoint& pos = wxDefaultPosition, const wxSize& size = wxSize(245, 415), long style = wxDEFAULT_DIALOG_STYLE);

	~DG_PaBulkEdit();

};
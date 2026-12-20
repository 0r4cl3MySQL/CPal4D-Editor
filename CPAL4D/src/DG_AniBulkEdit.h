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
#include <wx/statline.h>
#include <wx/button.h>
#include <wx/bitmap.h>
#include <wx/image.h>
#include <wx/icon.h>
#include <wx/panel.h>
#include <wx/dialog.h>

///////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
/// Class DG_AniBulkEdit
///////////////////////////////////////////////////////////////////////////////
class DG_AniBulkEdit : public wxDialog
{
private:

protected:
	enum
	{
		wxID_DGANIBULKEDIT = 6850,
		wxID_WPMAINPANEL,
		wxID_HSBGFXSIZER,
		wxID_CHSBGFXID,
		wxID_SPNCTRLGFXID,
		wxID_HSBSEQUENCELENGHTSIZER,
		wxID_CHCBSEQUENCELENGHT,
		wxID_SPNCTRLSEQUENCELENGHT,
		wxID_VSBXYPOSITIONSIZER,
		wxID_CHCBXPOSITION,
		wxID_SPNCTRLXPOSITION,
		wxID_SPLITTERXYPOSITION,
		wxID_CHCBYPOSITION,
		wxID_SPNCTRLYPOSITION,
		wxID_HSBZORDERSIZER,
		wxID_CHCBZORDER,
		wxID_SPNCTRLZORDER,
		wxID_BTNEDIT,
		wxID_SPLITTEREDITCLOSE,
	};

	wxPanel* WP_MainPanel;
	wxCheckBox* ChcB_GfxId;
	wxSpinCtrl* SpnCtrl_GfxId;
	wxCheckBox* ChcB_SequenceLenght;
	wxSpinCtrl* SpnCtrl_SequenceLenght;
	wxCheckBox* ChcB_XPosition;
	wxSpinCtrl* SpnCtrl_XPosition;
	wxStaticLine* SplitterXYPosition;
	wxCheckBox* ChcB_YPosition;
	wxSpinCtrl* SpnCtrl_YPosition;
	wxCheckBox* ChcB_ZOrder;
	wxSpinCtrl* SpnCtrl_ZOrder;
	wxButton* Btn_Edit;
	wxStaticLine* SplitterEditClose;
	wxButton* Btn_Close;

public:

	DG_AniBulkEdit(wxWindow* parent, wxWindowID id = wxID_DGANIBULKEDIT, const wxString& title = _("Úprava ANI sekvence"), const wxPoint& pos = wxDefaultPosition, const wxSize& size = wxSize(245, 345), long style = wxDEFAULT_DIALOG_STYLE);

	~DG_AniBulkEdit();

};
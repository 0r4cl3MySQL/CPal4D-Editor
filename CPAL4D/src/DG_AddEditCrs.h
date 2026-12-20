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
#include <wx/button.h>
#include <wx/bitmap.h>
#include <wx/image.h>
#include <wx/icon.h>
#include <wx/statbox.h>
#include <wx/textctrl.h>
#include <wx/panel.h>
#include <wx/dialog.h>

///////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
/// Class DG_AddEditCrs
///////////////////////////////////////////////////////////////////////////////
class DG_AddEditCrs : public wxDialog
{
private:

protected:
	enum
	{
		wxID_DGADDEDITCRS = 5900,
		wxID_WPMAINPANEL,
		wxID_VSBINDERSIZER,
		wxID_TXTCRSINDEXTITLE,
		wxID_SPNCTRLCRSINDEX,
		wxID_SPLITTERCRSGFXINDEX,
		wxID_TXTGFXINDEXTITLE,
		wxID_SPNCTRLGFXINDEX,
		wxID_SPLITTERGFXIDPREVIEW,
		wxID_BTNPREVIEWGFX,
		wxID_VSBPATHSSIZER,
		wxID_TXTANIPATHTITLE,
		wxID_TXTCTRLANIPATH,
		wxID_SPLITTERANIRESPATH,
		wxID_TXTRESPATHTITLE,
		wxID_TXTCTRLRESPATH,
		wxID_BTNEDIT,
		wxID_SPLITTEREDITCANCEL,
	};

	wxPanel* WP_MainPanel;
	wxStaticText* Txt_CrsIndexTitle;
	wxSpinCtrl* SpnCtrl_CrsIndex;
	wxStaticLine* SplitterCrsGfxIndex;
	wxStaticText* Txt_GfxIndexTitle;
	wxSpinCtrl* SpnCtrl_GfxIndex;
	wxStaticLine* SplitterGfxIdPreview;
	wxButton* Btn_PreviewGfx;
	wxStaticText* Txt_AniPathTitle;
	wxTextCtrl* TxtCtrl_AniPath;
	wxStaticLine* SplitterAniResPath;
	wxStaticText* Txt_ResPathTitle;
	wxTextCtrl* TxtCtrl_ResPath;
	wxButton* Btn_Edit;
	wxStaticLine* SplitterEditCancel;
	wxButton* Btn_Cancel;

public:

	DG_AddEditCrs(wxWindow* parent, wxWindowID id = wxID_DGADDEDITCRS, const wxString& title = _("Úprava kurzorů v .crs"), const wxPoint& pos = wxDefaultPosition, const wxSize& size = wxSize(270, 280), long style = wxDEFAULT_DIALOG_STYLE);

	~DG_AddEditCrs();

};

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
/// Class DG_AddEditItm
///////////////////////////////////////////////////////////////////////////////
class DG_AddEditItm : public wxDialog
{
private:

protected:
	enum
	{
		wxID_DGADDEDITITM = 6300,
		wxID_WPMAINPANEL,
		wxID_HSBITEMSIZER,
		wxID_TXTITEMTITLE,
		wxID_SPNCTRLITEMID,
		wxID_TXTPARAMTITLE,
		wxID_SPNCTRLPARAM,
		wxID_VSBICONSSIZER,
		wxID_TXTCRSIDTITLE,
		wxID_SPNCTRLCRSID,
		wxID_SPLITTERCRSIDPREVIEW,
		wxID_BTNCRSPREVIEW,
		wxID_SPLITTERCRSITM,
		wxID_TXTITMIDTITLE,
		wxID_SPNCTRLITMID,
		wxID_SPLITTERITMIDPREVIEW,
		wxID_BTNITMPREVIEW,
		wxID_VSBACTIONSIZER,
		wxID_TXTACTION1TITLE,
		wxID_SPNCTRLACTION1,
		wxID_SPLITTERACTION1AND2,
		wxID_TXTACTION2TITLE,
		wxID_SPNCTRLACTION2,
		wxID_BTNEDIT,
		wxID_SPLITTEREDITCANCEL,
	};

	wxPanel* WP_MainPanel;
	wxStaticText* Txt_ItemTitle;
	wxSpinCtrl* SpnCtrl_ItemId;
	wxStaticText* Txt_ParamTitle;
	wxSpinCtrl* SpnCtrl_Param;
	wxStaticText* Txt_CrsIdTitle;
	wxSpinCtrl* SpnCtrl_CrsId;
	wxStaticLine* SplitterCrsIdPreview;
	wxButton* Btn_CrsPreview;
	wxStaticLine* SplitterCrsItm;
	wxStaticText* Txt_ItmIdTitle;
	wxSpinCtrl* SpnCtrl_ItmId;
	wxStaticLine* SplitterItmIdPreview;
	wxButton* Btn_ItmPreview;
	wxStaticText* Txt_Action1Title;
	wxSpinCtrl* SpnCtrl_Action1;
	wxStaticLine* SplitterAction1And2;
	wxStaticText* Txt_Action2Title;
	wxSpinCtrl* SpnCtrl_Action2;
	wxButton* Btn_Edit;
	wxStaticLine* SplitterEditCancel;
	wxButton* Btn_Cancel;

public:

	DG_AddEditItm(wxWindow* parent, wxWindowID id = wxID_DGADDEDITITM, const wxString& title = _("Úprava Itm záznamu"), const wxPoint& pos = wxDefaultPosition, const wxSize& size = wxSize(320, 390), long style = wxDEFAULT_DIALOG_STYLE);

	~DG_AddEditItm();

};

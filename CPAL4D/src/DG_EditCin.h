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
#include <wx/textctrl.h>
#include <wx/sizer.h>
#include <wx/statbox.h>
#include <wx/statline.h>
#include <wx/spinctrl.h>
#include <wx/listbox.h>
#include <wx/button.h>
#include <wx/bitmap.h>
#include <wx/image.h>
#include <wx/icon.h>
#include <wx/panel.h>
#include <wx/dialog.h>

///////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
/// Class DG_EditCin
///////////////////////////////////////////////////////////////////////////////
class DG_EditCin : public wxDialog
{
private:

protected:
	enum
	{
		wxID_DGEDITCIN = 6950,
		wxID_WPMAINPANEL,
		wxID_VSBREGISTERSIZER,
		wxID_TXTREGKEYTITLE,
		wxID_TXTCTRLREGKEY,
		wxID_VSBNAMESIZER,
		wxID_TXTGAMENAMETITLE,
		wxID_SPLITTERGAMEWINDOWNAME,
		wxID_TXTWINDOWNAMETITLE,
		wxID_VSBRESOLUTIONSIZER,
		wxID_TXTWINDOWWIDTHTITLE,
		wxID_SPNCTRLWINDOWWIDTH,
		wxID_SPLITTERRESOLUTION,
		wxID_TXTWINDOWHEIGHTTITLE,
		wxID_SPNCTRLWINDOWHEIGHT,
		wxID_VSBCOLORSSIZER,
		wxID_TXTCOLORDEPTHTITLE,
		wxID_SPNCTRLCOLORDEPTH,
		wxID_VSBAUDIOSIZER,
		wxID_TXTAUDIOCHANNELSTITLE,
		wxID_SPNCTRLAUDIOCHANNELS,
		wxID_TXTAUDIOSAMPLETITLE,
		wxID_SPNCTRLAUDIOFREQTITLE,
		wxID_TXTAUDIOBITSTITLE,
		wxID_SPNCTRLAUDIOBITS,
		wxID_LSTBXGLOBALBINDS,
		wxID_BTNADDBIND,
		wxID_BTNREMOVEBIND,
		wxID_BTNEDIT,
		wxID_SPLITTEREDITCANCEL,
	};

	wxPanel* WP_MainPanel;
	wxStaticText* Txt_RegKeyTitle;
	wxTextCtrl* TxtCtrl_RegKey;
	wxStaticText* Txt_GameNameTitle;
	wxTextCtrl* m_textCtrl8;
	wxStaticLine* SplitterGameWindowName;
	wxStaticText* Txt_WindowNameTitle;
	wxTextCtrl* m_textCtrl9;
	wxStaticText* Txt_WindowWidthTitle;
	wxSpinCtrl* SpnCtrl_WindowWidth;
	wxStaticLine* SplitterResolution;
	wxStaticText* Txt_WindowHeightTitle;
	wxSpinCtrl* SpnCtrl_WindowHeight;
	wxStaticText* Txt_ColorDepthTitle;
	wxSpinCtrl* SpnCtrl_ColorDepth;
	wxStaticText* Txt_AudioChannelsTitle;
	wxSpinCtrl* SpnCtrl_AudioChannels;
	wxStaticText* Txt_AudioSampleTitle;
	wxSpinCtrl* SpnCtrl_AudioFreqTitle;
	wxStaticText* Txt_AudioBitsTitle;
	wxSpinCtrl* SpnCtrl_AudioBits;
	wxListBox* LstBx_GlobalBinds;
	wxButton* Btn_AddBind;
	wxStaticLine* m_staticline136;
	wxButton* Btn_RemoveBind;
	wxButton* Btn_Edit;
	wxStaticLine* SplitterEditCancel;
	wxButton* Btn_Cancel;

public:

	DG_EditCin(wxWindow* parent, wxWindowID id = wxID_DGEDITCIN, const wxString& title = _("Úprava CIN záznamů"), const wxPoint& pos = wxDefaultPosition, const wxSize& size = wxSize(260, 700), long style = wxDEFAULT_DIALOG_STYLE);

	~DG_EditCin();

};
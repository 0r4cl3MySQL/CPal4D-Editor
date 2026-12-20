#pragma once

#include <wx/artprov.h>
#include <wx/xrc/xmlres.h>
#include <wx/intl.h>
#include <wx/string.h>
#include <wx/listbox.h>
#include <wx/gdicmn.h>
#include <wx/font.h>
#include <wx/colour.h>
#include <wx/settings.h>
#include <wx/sizer.h>
#include <wx/statbox.h>
#include <wx/stattext.h>
#include <wx/spinctrl.h>
#include <wx/statline.h>
#include <wx/slider.h>
#include <wx/button.h>
#include <wx/bitmap.h>
#include <wx/image.h>
#include <wx/icon.h>
#include <wx/checkbox.h>
#include <wx/panel.h>

///////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
/// Class P_AnsToolsPanel
///////////////////////////////////////////////////////////////////////////////
class P_AnsToolsPanel : public wxPanel
{
private:

protected:
	enum
	{
		wxID_PANSTOOLSPANEL = 2400,
		wxID_VBLAYERSANS,
		wxID_LSBLAYERSLIST,
		wxID_VSBPREVIEW,
		wxID_TXTPPREVIEWTEXT,
		wxID_VSBPOSITION,
		wxID_TXTXPOSTITLE,
		wxID_SPNCTRLXPOS,
		wxID_SPLITTERXYPOS,
		wxID_TXTYPOSTITLE,
		wxID_SPNCTRLYPOS,
		wxID_VSBAUDIO,
		wxID_TXTSTEREOPANTITLE,
		wxID_SPLITTERSTEREOPAN,
		wxID_SLDSTEREOPAN,
		wxID_TXTSTEREOCENTERTITLE,
		wxID_SPNCTRLSTEREOCENTER,
		wxID_BTNCENTER,
		wxID_VSBGRID,
		wxID_CHCBSHOWGRID,
		wxID_CHCBSNAPGRID,
		wxID_SPLITTERSNAPGRIDSIZE,
		wxID_TXTGRIDSIZETITLE,
		wxID_SLDGRIDSIZE,
	};


public:
	wxListBox* LsB_LayersList;
	wxStaticText* Txt_PreviewText;
	wxStaticText* Txt_XPosTitle;
	wxSpinCtrl* SpnCtrl_XPos;
	wxStaticLine* SplitterXYPos;
	wxStaticText* Txt_YPosTitle;
	wxSpinCtrl* SpnCtrl_YPos;
	wxStaticText* Txt_StereoPanTitle;
	wxStaticLine* SplitterStereoPan;
	wxSlider* Sld_StereoPan;
	wxStaticText* Txt_StereoCenterTitle;
	wxSpinCtrl* SpnCtrl_StereoCenter;
	wxButton* Btn_Center;
	wxCheckBox* ChcB_ShowGrid;
	wxCheckBox* ChcB_SnapGrid;
	wxStaticLine* SplitterSnapGridSize;
	wxStaticText* Txt_GridSizeTitle;
	wxSlider* Sld_GridSize;

	P_AnsToolsPanel(wxWindow* parent, wxWindowID id = wxID_PANSTOOLSPANEL, const wxPoint& pos = wxDefaultPosition, const wxSize& size = wxSize(-1, -1), long style = wxTAB_TRAVERSAL, const wxString& name = wxEmptyString);

	~P_AnsToolsPanel();

};
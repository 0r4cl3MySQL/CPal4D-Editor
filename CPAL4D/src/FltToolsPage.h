#pragma once

#include <wx/artprov.h>
#include <wx/xrc/xmlres.h>
#include <wx/intl.h>
#include <wx/string.h>
#include <wx/radiobut.h>
#include <wx/gdicmn.h>
#include <wx/font.h>
#include <wx/colour.h>
#include <wx/settings.h>
#include <wx/sizer.h>
#include <wx/statbox.h>
#include <wx/listbox.h>
#include <wx/button.h>
#include <wx/bitmap.h>
#include <wx/image.h>
#include <wx/icon.h>
#include <wx/stattext.h>
#include <wx/spinctrl.h>
#include <wx/statline.h>
#include <wx/checkbox.h>
#include <wx/choice.h>
#include <wx/panel.h>
#include <wx/slider.h>

///////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
/// Class P_FltToolsPanel
///////////////////////////////////////////////////////////////////////////////
class P_FltToolsPanel : public wxPanel
{
private:

protected:
	enum
	{
		wxID_PFLTTOOLSPANEL = 2600,
		wxID_VBCONTROLSSIZER,
		wxID_RDBTNSELECTFILTER,
		wxID_VSBCREATEFILTERSIZER,
		wxID_RDBTNCREATEPOLYGONPFILTER,
		wxID_VSBLYAERSSIZER,
		wxID_LSBLAYERS,
		wxID_BTNDELETEFILTER,
		wxID_VSBFILTEROPTIONSSIZER,
		wxID_TXTFILTERIDTITLE,
		wxID_SPNCTRLFILTERID,
		wxID_SPLITTERFILTERIDRADIUS,
		wxID_TXTFILTERRADIUSTITLE,
		wxID_VSBBLENDMODE,
		wxID_CHCBGRADIENTPOLYGON,
		wxID_SPLITTERFLAGGRADIENT,
		wxID_TXTBLENDMODETITLE,
		wxID_CHCBLENDMODE,
		wxID_SPLITTERIDFLAGFLT,
		wxID_TXTFILTERFLAGTITLE,
		wxID_SPNCTRLFILTERFLAG,
		wxID_SPLITTERFLAGCOLOR,
		wxID_VSBFILTERCOLORS,
		wxID_TXTFILLCOLOR,
		wxID_VPFILTERCOLORFILL,
		wxID_SPLITTERCOLORS,
		wxID_TXTEDGECOLOR,
		wxID_VPFILTERCOLOREDGE,
		wxID_HSBDUMMY,
		wxID_TXTDUMMYTITLE,
		wxID_CHCDUMMY,
		wxID_VSBGRIDSIZER,
		wxID_CHCBSHOWGRIDCBX,
		wxID_CHCBSNAPGRIDCBX,
		wxID_SPLITTERSNAPGRIDSIZE,
		wxID_TXTGRIDSIZETITLE,
		wxID_SLDGRIDSIZECBX,
	};


public:
	wxRadioButton* RdBtn_SelectFilter;
	wxRadioButton* RdBtn_CreatePolygonFilter;
	wxListBox* LsB_Layers;
	wxButton* Btn_DeleteFilter;
	wxStaticText* Txt_FilterIdTitle;
	wxSpinCtrl* SpnCtrl_FilterID;
	wxStaticLine* SplitterFilterIdRadius;
	wxStaticText* Txt_FilterRadiusTitle;
	wxSpinCtrl* SpnCtrl_FilterId;
	wxCheckBox* ChcB_GradientPolygon;
	wxStaticLine* SplitterFlagGradient;
	wxStaticText* Txt_BlendModeTitle;
	wxChoice* ChC_BlendMode;
	wxStaticLine* SplitterIDFlagFlt;
	wxStaticText* Txt_FilterFlagTitle;
	wxSpinCtrl* SpnCtrl_FilterFlag;
	wxStaticLine* SplitterFlagColor;
	wxStaticText* Txt_FillColor;
	wxPanel* VP_FilterColorFill;
	wxStaticLine* SplitterColors;
	wxStaticText* Txt_EgdeColor;
	wxPanel* VP_FilterColorEdge;
	wxStaticText* Txt_DummyTitle;
	wxChoice* ChC_Dummy;
	wxCheckBox* ChcB_ShowGridCbx;
	wxCheckBox* ChcB_SnapGridCbx;
	wxStaticLine* SplitterSnapGridSize;
	wxStaticText* Txt_GridSizeTitle;
	wxSlider* Sld_GridSizeCbx;

	P_FltToolsPanel(wxWindow* parent, wxWindowID id = wxID_PFLTTOOLSPANEL, const wxPoint& pos = wxDefaultPosition, const wxSize& size = wxSize(-1, -1), long style = wxTAB_TRAVERSAL, const wxString& name = wxEmptyString);

	~P_FltToolsPanel();

};
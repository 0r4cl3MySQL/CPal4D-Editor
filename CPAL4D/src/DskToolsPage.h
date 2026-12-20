#pragma once

#include <wx/artprov.h>
#include <wx/xrc/xmlres.h>
#include <wx/intl.h>
#include <wx/listctrl.h>
#include <wx/gdicmn.h>
#include <wx/font.h>
#include <wx/colour.h>
#include <wx/settings.h>
#include <wx/string.h>
#include <wx/sizer.h>
#include <wx/statbox.h>
#include <wx/checkbox.h>
#include <wx/statline.h>
#include <wx/stattext.h>
#include <wx/slider.h>
#include <wx/panel.h>

///////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
/// Class P_DskToolsPanel
///////////////////////////////////////////////////////////////////////////////
class P_DskToolsPanel : public wxPanel
{
private:

protected:
	enum
	{
		wxID_PDSKTOOLSPANEL = 2700,
		wxID_VSBLAYERS,
		wxID_LSTCTRLLAYERLIST,
		wxID_VSBGRID,
		wxID_CHCBSHOWGRID,
		wxID_CHCBSNAPGRID,
		wxID_SPLITTERSNAPGRIDSIZE,
		wxID_TXTGRIDSIZETITLE,
		wxID_SLDGRIDSIZE,
	};


public:
	wxListCtrl* LstCtrl_LayerList;
	wxCheckBox* ChcB_ShowGrid;
	wxCheckBox* ChcB_SnapGrid;
	wxStaticLine* SplitterSnapGridSize;
	wxStaticText* Txt_GridSizeTitle;
	wxSlider* Sld_GridSize;

	P_DskToolsPanel(wxWindow* parent, wxWindowID id = wxID_PDSKTOOLSPANEL, const wxPoint& pos = wxDefaultPosition, const wxSize& size = wxSize(-1, -1), long style = wxTAB_TRAVERSAL, const wxString& name = wxEmptyString);

	~P_DskToolsPanel();

};
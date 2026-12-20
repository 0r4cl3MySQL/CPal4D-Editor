#pragma once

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
#include <wx/checkbox.h>
#include <wx/statline.h>
#include <wx/stattext.h>
#include <wx/slider.h>
#include <wx/choice.h>
#include <wx/button.h>
#include <wx/bitmap.h>
#include <wx/image.h>
#include <wx/icon.h>
#include <wx/panel.h>

///////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
/// Class P_MnuToolsPanel
///////////////////////////////////////////////////////////////////////////////
class P_MnuToolsPanel : public wxPanel
{
private:

protected:
	enum
	{
		wxID_PMNUTOOLSPANEL = 2800,
		wxID_VBCONTROLS,
		wxID_RDBTNSELECTHITBOX,
		wxID_RDBTNCREATENEWHITBOX,
		wxID_VSBGRID,
		wxID_CHCBSHOWGRID,
		wxID_CHCBSNAPGRID,
		wxID_SPLITTERSNAPGRIDSIZE,
		wxID_TXTGRIDSIZETITLE,
		wxID_SLDGRIDSIZE,
		wxID_VSBGAMELOGICBIND,
		wxID_CHCGAMELOGICBIND,
		wxID_BTNREMOVESELECTEDHITBOX,
	};


public:
	wxRadioButton* RdBtn_SelectHitbox;
	wxRadioButton* RdBtn_CreateNewHitbox;
	wxCheckBox* ChcB_ShowGrid;
	wxCheckBox* ChcB_SnapGrid;
	wxStaticLine* SplitterSnapGridSize;
	wxStaticText* Txt_GridSizeTitle;
	wxSlider* Sld_GridSize;
	wxChoice* ChC_GameLogicBind;
	wxButton* Btn_RemoveSelectedHitbox;

	P_MnuToolsPanel(wxWindow* parent, wxWindowID id = wxID_PMNUTOOLSPANEL, const wxPoint& pos = wxDefaultPosition, const wxSize& size = wxSize(-1, -1), long style = wxTAB_TRAVERSAL, const wxString& name = wxEmptyString);

	~P_MnuToolsPanel();

};

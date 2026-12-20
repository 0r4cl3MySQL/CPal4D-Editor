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
#include <wx/slider.h>
#include <wx/panel.h>

///////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
/// Class P_CbxToolsPanel
///////////////////////////////////////////////////////////////////////////////
class P_CbxToolsPanel : public wxPanel
{
private:

protected:
	enum
	{
		wxID_PCBXTOOLSPANEL = 2100,
		wxID_VBCONTROLSSIZER,
		wxID_RDBTNSELECTHITBOX,
		wxID_VSBCREATEPATHSIZER,
		wxID_RDBTNCREATEPOLYGONPCOLLISION,
		wxID_VSBLYAERSSIZER,
		wxID_LSBLAYERS,
		wxID_BTNDELETECOLLISION,
		wxID_VSBCOLLISIONOPTIONSSIZER,
		wxID_TXTCOLLISIONIDTITLE,
		wxID_SPNCTRLCOLLISIONID,
		wxID_SPLITTERIDFLAGCOLL,
		wxID_TXTCOLLISIONFLAGTITLE,
		wxID_SPNCTRLCOLLISIONFLAG,
		wxID_VSBGRIDSIZER,
		wxID_CHCBSHOWGRIDCBX,
		wxID_CHCBSNAPGRIDCBX,
		wxID_SPLITTERSNAPGRIDSIZE,
		wxID_TXTGRIDSIZETITLE,
		wxID_SLDGRIDSIZECBX,
	};


public:
	wxRadioButton* RdBtn_SelectHitbox;
	wxRadioButton* RdBtn_CreatePolygonCollision;
	wxListBox* LsB_Layers;
	wxButton* Btn_DeleteCollision;
	wxStaticText* Txt_CollisionIdTitle;
	wxSpinCtrl* SpnCtrl_CollisionId;
	wxStaticLine* SplitterIDFlagColl;
	wxStaticText* Txt_CollisionFlagTitle;
	wxSpinCtrl* SpnCtrl_CollisionFlag;
	wxCheckBox* ChcB_ShowGridCbx;
	wxCheckBox* ChcB_SnapGridCbx;
	wxStaticLine* SplitterSnapGridSize;
	wxStaticText* Txt_GridSizeTitle;
	wxSlider* Sld_GridSizeCbx;

	P_CbxToolsPanel(wxWindow* parent, wxWindowID id = wxID_PCBXTOOLSPANEL, const wxPoint& pos = wxDefaultPosition, const wxSize& size = wxSize(-1, -1), long style = wxTAB_TRAVERSAL, const wxString& name = wxEmptyString);

	~P_CbxToolsPanel();

};

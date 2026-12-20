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
#include <wx/statline.h>
#include <wx/sizer.h>
#include <wx/statbox.h>
#include <wx/checklst.h>
#include <wx/button.h>
#include <wx/bitmap.h>
#include <wx/image.h>
#include <wx/icon.h>
#include <wx/stattext.h>
#include <wx/spinctrl.h>
#include <wx/listbox.h>
#include <wx/checkbox.h>
#include <wx/slider.h>
#include <wx/panel.h>

///////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
/// Class P_LayToolsPanel
///////////////////////////////////////////////////////////////////////////////
class P_LayToolsPanel : public wxPanel
{
private:

protected:
	enum
	{
		wxID_PLAYTOOLSPANEL = 2500,
		wxID_VSBTOOLSSIZER,
		wxID_RDBTNSELECTLAYER,
		wxID_SPLITTERSELECTCREATELAYER,
		wxID_RDBTNCREATELAYER,
		wxID_VBLAYERSLAY,
		wxID_CHCLSTLAYERS,
		wxID_BTNREMOVELAYER,
		wxID_VSBLAYERPROPERTIES,
		wxID_TXTXZORDERTRESHOLDTITLE,
		wxID_SPNCTRLZORDERTRESHOLD,
		wxID_SPLITTERZORDERXSCROLL,
		wxID_TXTXSCROLLTITLE,
		wxID_SPNCTRLXSCROLL,
		wxID_SPLITTERXYSCROLL,
		wxID_TXTYSCROLLTITLE,
		wxID_SPNCTRLYSCROLL,
		wxID_VSBZORDERSPRITES,
		wxID_LSTBSPRITELIST,
		wxID_CHBSHOWALL,
		wxID_VSBCAMERATEST,
		wxID_TXTCAMERAXMOVEMENTTITLE,
		wxID_SPNCTRLXCAMERAMOVEMENT,
		wxID_SPLITTERXYCAMERAMOVEMENT,
		wxID_TXTCAMERAYMOVEMENTTITLE,
		wxID_SPNCTRLYCAMERAMOVEMENT,
		wxID_SPLITTERYMOVEMENTRESET,
		wxID_BTNRESETCAMERA,
		wxID_VSBGRID,
		wxID_CHCBSHOWGRID,
		wxID_CHCBSNAPGRID,
		wxID_SPLITTERSNAPGRIDSIZE,
		wxID_TXTGRIDSIZETITLE,
		wxID_SLDGRIDSIZE,
	};


public:
	wxRadioButton* RdBtn_SelectLayer;
	wxStaticLine* SplitterSelectCreateLayer;
	wxRadioButton* RdBtn_CreateLayer;
	wxCheckListBox* ChCLst_Layers;
	wxButton* Btn_RemoveLayer;
	wxStaticText* Txt_ZOrderTresholdTitle;
	wxSpinCtrl* SpnCtrl_ZOrderTreshold;
	wxStaticLine* SplitterZOrderXScroll;
	wxStaticText* Txt_XScrollTitle;
	wxSpinCtrlDouble* SpnCtrl_XScroll;
	wxStaticLine* SplitterXYScroll;
	wxStaticText* Txt_YScrollTitle;
	wxSpinCtrlDouble* SpnCtrl_YScroll;
	wxListBox* LstB_SpriteList;
	wxCheckBox* ChB_ShowAll;
	wxStaticText* Txt_CameraXMovementTitle;
	wxSpinCtrl* SpnCtrl_XCameraMovement;
	wxStaticLine* SplitterXYCameraMovement;
	wxStaticText* Txt_CameraYMovementTitle;
	wxSpinCtrl* SpnCtrl_YCameraMovement;
	wxStaticLine* SplitterYMovementReset;
	wxButton* Btn_ResetCamera;
	wxCheckBox* ChcB_ShowGrid;
	wxCheckBox* ChcB_SnapGrid;
	wxStaticLine* SplitterSnapGridSize;
	wxStaticText* Txt_GridSizeTitle;
	wxSlider* Sld_GridSize;

	P_LayToolsPanel(wxWindow* parent, wxWindowID id = wxID_PLAYTOOLSPANEL, const wxPoint& pos = wxDefaultPosition, const wxSize& size = wxSize(-1, -1), long style = wxTAB_TRAVERSAL, const wxString& name = wxEmptyString);

	~P_LayToolsPanel();

};
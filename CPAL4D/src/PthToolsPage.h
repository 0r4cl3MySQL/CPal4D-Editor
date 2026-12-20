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
#include <wx/choice.h>
#include <wx/checkbox.h>
#include <wx/slider.h>
#include <wx/panel.h>

///////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
/// Class P_PthToolsPanel
///////////////////////////////////////////////////////////////////////////////
class P_PthToolsPanel : public wxPanel
{
private:

protected:
	enum
	{
		wxID_PPTHTOOLSPANEL = 2200,
		wxID_VBCONTROLSSIZER,
		wxID_RDBTNSELECTHITBOX,
		wxID_VSBCREATEPATHSIZER,
		wxID_RDBTNCREATEPOLYGONPATH,
		wxID_RDBTNCREATELINEPATH,
		wxID_RDBTNCREATENOGOPATH,
		wxID_VSBLYAERSSIZER,
		wxID_LSBLAYERS,
		wxID_BTNDELETEPATH,
		wxID_VSBNOGOZONESIZER,
		wxID_LSBNOGOZONES,
		wxID_BTNREMOVENOGOZONE,
		wxID_VSBPATHOPTIONSSIZER,
		wxID_TXTTOPSCALETITLE,
		wxID_SPNCTRLTOPSCALE,
		wxID_SPLITTERTOPBOTTOMSCALE,
		wxID_TXTBOTTOMSCALETITLE,
		wxID_SPNCTRLBOTTOMSCALE,
		wxID_SPLITTERBOTTOMRADIUSSCALE,
		wxID_TXTCONNECTIONRADIUSTITLE,
		wxID_SPNCTRLRADIUSSCALE,
		wxID_SPLITTERSCALETYPE,
		wxID_TXTPATHTYPETITLE,
		wxID_CHCPATHTYPE,
		wxID_VSBCONNECTIONMATRIXTYPE,
		wxID_TXTID00CON,
		wxID_SPNCTRLID00CON,
		wxID_TXTID01CON,
		wxID_SPNCTRLID01CON,
		wxID_SPLITTERID12,
		wxID_TXTID02CON,
		wxID_SPNCTRLID02CON,
		wxID_SPLITTERID23,
		wxID_TXTID03CON,
		wxID_SPNCTRLID03CON,
		wxID_SPLITTERID03,
		wxID_TXTID04CON,
		wxID_SPNCTRLID04CON,
		wxID_SPLITTERID45,
		wxID_TXTID05CON,
		wxID_SPNCTRLID05CON,
		wxID_SPLITTERID56,
		wxID_TXTID06CON,
		wxID_SPNCTRLID06CON,
		wxID_SPLITTERID67,
		wxID_SPNCTRLID07CON,
		wxID_SPLITTERID47,
		wxID_TXTID08CON,
		wxID_SPNCTRLID08CON,
		wxID_SPLITTERID89,
		wxID_TXTID09CON,
		wxID_SPNCTRLID09CON,
		wxID_SPLITTERID910,
		wxID_TXTOID10CON,
		wxID_SPNCTRLID10CON,
		wxID_SPLITTERID1011,
		wxID_TXTID11CON,
		wxID_SPNCTRLID11CON,
		wxID_SPLITTERID811,
		wxID_TXTID12CON,
		wxID_SPNCTRLID12CON,
		wxID_SPLITTERID1213,
		wxID_TXTID13CON,
		wxID_SPNCTRLID13CON,
		wxID_SPLITTERID1314,
		wxID_TXTID14CON,
		wxID_SPNCTRLID14CON,
		wxID_SPLITTERID1415,
		wxID_TXTID15CON,
		wxID_SPNCTRLID15CON,
		wxID_SPLITTERID1215,
		wxID_TXTID16CON,
		wxID_SPNCTRLID16CON,
		wxID_SPLITTERID1617,
		wxID_TXTID17CON,
		wxID_SPNCTRLID17CON,
		wxID_SPLITTERID1718,
		wxID_TXTID18CON,
		wxID_SPNCTRLID18CON,
		wxID_SPLITTIERID1819,
		wxID_TXTID19CON,
		wxID_VSBCONNECTIONMATRIXSIZER,
		wxID_TXTID1TITLE,
		wxID_TXTID2TITLE,
		wxID_TXTID3TITLE,
		wxID_TXTID4TITLE,
		wxID_TXTLINE1CONNECTION,
		wxID_SPNCTRLCON1,
		wxID_SPNCTRLCON2,
		wxID_SPNCTRLCON3,
		wxID_SPNCTRLCON4,
		wxID_TXTLINE2CONNECTION,
		wxID_SPNCTRLCON5,
		wxID_SPNCTRLCON6,
		wxID_SPNCTRLCON7,
		wxID_SPNCTRLCON8,
		wxID_TXTLINE3CONNECTION,
		wxID_SPNCTRLCON9,
		wxID_SPNCTRLCON10,
		wxID_SPNCTRLCON11,
		wxID_SPNCTRLCON12,
		wxID_TXTLINE4CONNECTION,
		wxID_SPNCTRLCON13,
		wxID_SPNCTRLCON14,
		wxID_SPNCTRLCON15,
		wxID_SPNCTRLCON16,
		wxID_TXTLINE5CONNECTION,
		wxID_SPNCTRLCON17,
		wxID_SPNCTRLCON18,
		wxID_SPNCTRLCON19,
		wxID_SPNCTRLCON20,
		wxID_VSBGRIDSIZER,
		wxID_CHCBSHOWGRIDPTH,
		wxID_CHCBSNAPGRIDPTH,
		wxID_SPLITTERSNAPGRIDSIZE,
		wxID_TXTGRIDSIZETITLE,
		wxID_SLDGRIDSIZEPTH,
	};


public:
	wxRadioButton* RdBtn_SelectHitbox;
	wxRadioButton* RdBtn_CreatePolygonPath;
	wxRadioButton* RdBtn_CreateLinePath;
	wxRadioButton* RdBtn_CreateNoGoPath;
	wxListBox* LsB_Layers;
	wxButton* Btn_DeletePath;
	wxListBox* LsB_NoGoZones;
	wxButton* Btn_RemoveNoGoZone;
	wxStaticText* Txt_TopScaleTitle;
	wxSpinCtrl* SpnCtrl_TopScale;
	wxStaticLine* SplitterTopBottomScale;
	wxStaticText* Txt_BottomScaleTitle;
	wxSpinCtrl* SpnCtrl_BottomScale;
	wxStaticLine* SplitterBottomRadiusScale;
	wxStaticText* Txt_ConnectionRadiusTitle;
	wxSpinCtrl* SpnCtrl_RadiusScale;
	wxStaticLine* SplitterScaleType;
	wxStaticText* Txt_PathTypeTitle;
	wxChoice* ChC_PathType;
	wxStaticText* Txt_ID00Con;
	wxSpinCtrl* SpnCtrl_ID00Con;
	wxStaticLine* SplitterID01;
	wxStaticText* Txt_ID01Con;
	wxSpinCtrl* SpnCtrl_ID01Con;
	wxStaticLine* SplitterID12;
	wxStaticText* Txt_ID02Con;
	wxSpinCtrl* SpnCtrl_ID02Con;
	wxStaticLine* SplitterID23;
	wxStaticText* Txt_ID03Con;
	wxSpinCtrl* SpnCtrl_ID03Con;
	wxStaticLine* SplitterID03;
	wxStaticText* Txt_ID04Con;
	wxSpinCtrl* SpnCtrl_ID04Con;
	wxStaticLine* SplitterID45;
	wxStaticText* Txt_ID05Con;
	wxSpinCtrl* SpnCtrl_ID05Con;
	wxStaticLine* SplitterID56;
	wxStaticText* Txt_ID06Con;
	wxSpinCtrl* SpnCtrl_ID06Con;
	wxStaticLine* SplitterID67;
	wxStaticText* Txt_ID07Con;
	wxSpinCtrl* SpnCtrl_ID07Con;
	wxStaticLine* SplitterID47;
	wxStaticText* Txt_ID08Con;
	wxSpinCtrl* SpnCtrl_ID08Con;
	wxStaticLine* SplitterID89;
	wxStaticText* Txt_ID09Con;
	wxSpinCtrl* SpnCtrl_ID09Con;
	wxStaticLine* SplitterID910;
	wxStaticText* Txt_ID10Con;
	wxSpinCtrl* SpnCtrl_ID10Con;
	wxStaticLine* SplitterID1011;
	wxStaticText* Txt_ID11Con;
	wxSpinCtrl* SpnCtrl_ID11Con;
	wxStaticLine* SplitterID811;
	wxStaticText* Txt_ID12Con;
	wxSpinCtrl* SpnCtrl_ID12Con;
	wxStaticLine* SplitterID1213;
	wxStaticText* Txt_ID13Con;
	wxSpinCtrl* SpnCtrl_ID13Con;
	wxStaticLine* SplitterID1314;
	wxStaticText* Txt_ID14Con;
	wxSpinCtrl* SpnCtrl_ID14Con;
	wxStaticLine* SplitterID1415;
	wxStaticText* Txt_ID15Con;
	wxSpinCtrl* SpnCtrl_ID15Con;
	wxStaticLine* SplitterID1215;
	wxStaticText* Txt_ID16Con;
	wxSpinCtrl* SpnCtrl_ID16Con;
	wxStaticLine* SplitterID1617;
	wxStaticText* Txt_ID17Con;
	wxSpinCtrl* SpnCtrl_ID17Con;
	wxStaticLine* SplitterID1718;
	wxStaticText* Txt_ID18Con;
	wxSpinCtrl* SpnCtrl_ID18Con;
	wxStaticLine* SplitterID1819;
	wxStaticText* Txt_ID19Con;
	wxSpinCtrl* SpnCtrl_ID19Con;
	wxStaticText* Txt_ID1Title;
	wxStaticText* Txt_ID2Title;
	wxStaticText* Txt_ID3Title;
	wxStaticText* Txt_ID4Title;
	wxStaticText* Txt_Line1Connection;
	wxSpinCtrl* SpnCtrl_Con1;
	wxSpinCtrl* SpnCtrl_Con2;
	wxSpinCtrl* SpnCtrl_Con3;
	wxSpinCtrl* SpnCtrl_Con4;
	wxStaticText* Txt_Line2Connection;
	wxSpinCtrl* SpnCtrl_Con5;
	wxSpinCtrl* SpnCtrl_Con6;
	wxSpinCtrl* SpnCtrl_Con7;
	wxSpinCtrl* SpnCtrl_Con8;
	wxStaticText* Txt_Line3Connection;
	wxSpinCtrl* SpnCtrl_Con9;
	wxSpinCtrl* SpnCtrl_Con10;
	wxSpinCtrl* SpnCtrl_Con11;
	wxSpinCtrl* SpnCtrl_Con12;
	wxStaticText* Txt_Line4Connection;
	wxSpinCtrl* SpnCtrl_Con13;
	wxSpinCtrl* SpnCtrl_Con14;
	wxSpinCtrl* SpnCtrl_Con15;
	wxSpinCtrl* SpnCtrl_Con16;
	wxStaticText* Txt_Line5Connection;
	wxSpinCtrl* SpnCtrl_Con17;
	wxSpinCtrl* SpnCtrl_Con18;
	wxSpinCtrl* SpnCtrl_Con19;
	wxSpinCtrl* SpnCtrl_Con20;
	wxCheckBox* ChcB_ShowGridPth;
	wxCheckBox* ChcB_SnapGridPth;
	wxStaticLine* SplitterSnapGridSize;
	wxStaticText* Txt_GridSizeTitle;
	wxSlider* Sld_GridSizePth;

	P_PthToolsPanel(wxWindow* parent, wxWindowID id = wxID_PPTHTOOLSPANEL, const wxPoint& pos = wxDefaultPosition, const wxSize& size = wxSize(-1, -1), long style = wxTAB_TRAVERSAL, const wxString& name = wxEmptyString);

	~P_PthToolsPanel();

};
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
#include <wx/statline.h>
#include <wx/stattext.h>
#include <wx/spinctrl.h>
#include <wx/choice.h>
#include <wx/textctrl.h>
#include <wx/checkbox.h>
#include <wx/slider.h>
#include <wx/panel.h>

///////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
/// Class P_SprToolsPanel
///////////////////////////////////////////////////////////////////////////////
class P_SprToolsPanel : public wxPanel
{
private:

protected:
	enum
	{
		wxID_PSPRTOOLSPANE = 2000,
		wxID_VBCONTROLSSIZER,
		wxID_RDBTNSELECTSPRITE,
		wxID_VSBCREATESPRITESIZER,
		wxID_RDBTNCREATESPRITE,
		wxID_VSBLAYERSSIZER,
		wxID_LSBLAYERS,
		wxID_BTNMOVEUP,
		wxID_BTNMOVEDOWN,
		wxID_SPLITTERMOVEUPDOWNDELETE,
		wxID_BTNDELETESPRITE,
		wxID_VSBSPRITEOPTIONSSIZER,
		wxID_TXTCOLLISIONIDTITLE,
		wxID_SPNCTRLSPRITEID,
		wxID_SPLITTERIDFLAGCOLL,
		wxID_TXTZORDERTITLE,
		wxID_SPNCTRLZORDER,
		wxID_SPLITTERTORDERVISIBILITY,
		wxID_TXTVISIBILITYTITLE,
		wxID_SPNTCTRLVISIBILITY,
		wxID_VSBGFXSIZER,
		wxID_TXTGFXIDTITLE,
		wxID_SPNCTRLGFXID,
		wxID_SPLITTERGFX,
		wxID_TXTGFXFILETITLE,
		wxID_CHCGFXFILE,
		wxID_TXTXLOCATIONTITLE,
		wxID_SPNCTRLXLOCATION,
		wxID_SPLITTERXYPIVOT,
		wxID_TXTYLOCATIONTITLE,
		wxID_SPNCTRLYLOCATION,
		wxID_VSBSOURCEGFX,
		wxID_TXTCTRLGFXFILEPATH,
		wxID_SPLITTERFILEPATHGFXFILE,
		wxID_TXTGFXSELECT,
		wxID_CHCGFXSELECT,
		wxID_SPLITTERGFXADD,
		wxID_BTNADDGFX,
		wxID_VSBGRIDSIZER,
		wxID_CHCBSHOWGRIDSPR,
		wxID_CHCBSNAPGRIDSPR,
		wxID_SPLITTERSNAPGRIDSIZE,
		wxID_TXTGRIDSIZETITLE,
		wxID_SLDGRIDSIZESPR,
	};


public:
	wxRadioButton* RdBtn_SelectSprite;
	wxRadioButton* RdBtn_CreateSprite;
	wxListBox* LsB_Layers;
	wxButton* Btn_MoveUp;
	wxStaticLine* SplitterMoveUpDown;
	wxButton* Btn_MoveDown;
	wxStaticLine* SplitterMoveUpDownRemove;
	wxButton* Btn_DeleteSprite;
	wxStaticText* Txt_SpriteIdTitle;
	wxSpinCtrl* SpnCtrl_SpriteId;
	wxStaticLine* SplitterIDFlagColl;
	wxStaticText* Txt_ZOrderTitle;
	wxSpinCtrl* SpnCtrl_ZOrder;
	wxStaticLine* SplitterZOrderVisibility;
	wxStaticText* Txt_VisibilityTitle;
	wxSpinCtrl* SpnCtrl_Visibility;
	wxStaticText* Txt_GFXIDTitle;
	wxSpinCtrl* SpnCtrl_GFXID;
	wxStaticLine* SplitterGFX;
	wxStaticText* Txt_GFXFileTitle;
	wxChoice* ChC_GFXFile;
	wxStaticText* Txt_XLocationTitle;
	wxSpinCtrl* SpnCtrl_XLocation;
	wxStaticLine* SplitterXYPivot;
	wxStaticText* Txt_YLocationTitle;
	wxSpinCtrl* SpnCtrl_YLocation;
	wxTextCtrl* TxtCtrl_GFXFilePath;
	wxStaticLine* SplitterFilePathGFXFile;
	wxStaticText* Txt_GFXSelect;
	wxChoice* ChC_GFXSelect;
	wxStaticLine* SplitterGFXAdd;
	wxButton* Btn_AddGFX;
	wxCheckBox* ChcB_ShowGridSpr;
	wxCheckBox* ChcB_SnapGridSpr;
	wxStaticLine* SplitterSnapGridSize;
	wxStaticText* Txt_GridSizeTitle;
	wxSlider* Sld_GridSizeSpr;

	P_SprToolsPanel(wxWindow* parent, wxWindowID id = wxID_PSPRTOOLSPANE, const wxPoint& pos = wxDefaultPosition, const wxSize& size = wxSize(-1, -1), long style = wxTAB_TRAVERSAL, const wxString& name = wxEmptyString);

	~P_SprToolsPanel();

};
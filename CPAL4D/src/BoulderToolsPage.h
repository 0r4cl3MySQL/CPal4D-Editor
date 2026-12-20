///////////////////////////////////////////////////////////////////////////
// C++ code generated with wxFormBuilder (version 4.2.1-0-g80c4cb6)
// http://www.wxformbuilder.org/
//
// PLEASE DO *NOT* EDIT THIS FILE!
///////////////////////////////////////////////////////////////////////////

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
#include <wx/statline.h>
#include <wx/choice.h>
#include <wx/sizer.h>
#include <wx/button.h>
#include <wx/bitmap.h>
#include <wx/image.h>
#include <wx/icon.h>
#include <wx/spinctrl.h>
#include <wx/statbox.h>
#include <wx/textctrl.h>
#include <wx/checkbox.h>
#include <wx/panel.h>
#include <wx/simplebook.h>
#include <wx/propgrid/propgrid.h>
#include <wx/propgrid/advprops.h>

///////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
/// Class P_MiniGameBoulderPanel
///////////////////////////////////////////////////////////////////////////////
class P_MiniGameBoulderPanel : public wxPanel
{
private:

protected:
	enum
	{
		wxID_PMINIGAMEBOULDERPANEL = 3650,
		wxID_VSBLEVELMANAGEMENTSIZER,
		wxID_TXTACTIVEFILETITLE,
		wxID_SPLITTERACTIVEFILELEVEL,
		wxID_TXTACTIVELEVELTITLE,
		wxID_CHCLEVELSELECT,
		wxID_SPLITTERLEVELCONTROLS,
		wxID_BTNADDLEVEL,
		wxID_SPLITTERADDDUPLICATELAYER,
		wxID_BTNDUPLICATELEVEL,
		wxID_SPLITTERDUPLICATEREMOVELAYER,
		wxID_BTNREMOVELEVEL,
		wxID_HBLEVELTARGETMOLECULE,
		wxID_TXTTIMELIMITITLE,
		wxID_SPNCTRLTIMELIMIT,
		wxID_SPLITTERCONTROLSTIME,
		wxID_VSBDRAWSIZER,
		wxID_TXTINITITLE,
		wxID_TXTCTRLINI,
		wxID_SPLITTERINIEDGE,
		wxID_TXTBRUSHSIZETITLE,
		wxID_SPNCTRLXSIZEBRUSH,
		wxID_SPLITTERXYBRUSHSIZE,
		wxID_SPNCTRLYSIZEBRUSH,
		wxID_TXTMAINLAYERTITLE,
		wxID_CHBMAINLAYER,
		wxID_SPLITTERMAINFOOD,
		wxID_TXTSHOWFOOD,
		wxID_CHBSHOWFOOD,
		wxID_SPLITTERFOODGRID,
		wxID_TXTONTOPLAYERTITLE,
		wxID_CHBONTOPLAYER,
		wxID_VSBTOOLSPANELSIZER,
		wxID_SBTOOLSPAGE,
		wxID_WPPAGE1PANEL,
		wxID_VSBCELLPROPERTIESSIZER,
		wxID_TXTPAINTTITLE,
		wxID_WPPAGE2PANEL,
		wxID_VSBENTITESSIZER,
		wxID_TXTENTITTYPETITLE,
		wxID_CHCENTITTYPE,
		wxID_VSBPOSITIONSIZER,
		wxID_TXTXPOSTITLE,
		wxID_SPNCTRLXPOS,
		wxID_SPLITTEREYPOS,
		wxID_TXTYPOSTITLE,
		wxID_SPNCTRLYPOS,
		wxID_VSBFILEANDPROPERTIES,
		wxID_PGFILESANDPROPERTIES,
		wxID_BTNBACKTOROM,
	};


public:
	wxStaticText* Txt_ActiveFileTitle;
	wxStaticLine* SplitterActiveFileLevel;
	wxStaticText* Txt_ActiveLevelTitle;
	wxChoice* ChC_LevelSelect;
	wxStaticLine* SplitterLevelControls;
	wxButton* Btn_AddLevel;
	wxStaticLine* SplitterAddDuplicateLayer;
	wxButton* Btn_DuplicateLevel;
	wxStaticLine* SplitterDuplicateRemoveLevel;
	wxButton* Btn_RemoveLevel;
	wxStaticLine* HB_LevelTargetMolecule;
	wxStaticText* Txt_TimeLimitTitle;
	wxSpinCtrl* SpnCtrl_TimeLimit;
	wxStaticLine* SplitterControlsTime;
	wxButton* Btn_DeleteLevel;
	wxStaticText* Txt_IniTitle;
	wxTextCtrl* TxtCtrl_Ini;
	wxStaticLine* SplitterIniEdge;
	wxStaticText* Txt_BrushSizeTitle;
	wxSpinCtrl* SpnCtrl_XSizeBrush;
	wxStaticLine* SplitterXYBrushSize;
	wxSpinCtrl* SpnCtrl_YSizeBrush;
	wxStaticText* Txt_MainLayerTitle;
	wxCheckBox* ChB_MainLayer;
	wxStaticLine* SplitterMainFood;
	wxStaticText* Txt_ShowFood;
	wxCheckBox* ChB_ShowFood;
	wxStaticLine* SplitterFoodGrid;
	wxStaticText* Txt_OnTopLayerTitle;
	wxCheckBox* ChB_OnTopLayer;
	wxSimplebook* SB_ToolsPage;
	wxPanel* WP_Page1Panel;
	wxStaticText* Txt_PaintTitle;
	wxPanel* WP_Page2Panel;
	wxStaticText* Txt_EntitTypeTitle;
	wxChoice* ChC_EntitType;
	wxStaticText* Txt_XPosTitle;
	wxSpinCtrl* SpnCtrl_XPos;
	wxStaticLine* SplitterXYPos;
	wxStaticText* Txt_YPosTitle;
	wxSpinCtrl* SpnCtrl_YPos;
	wxPropertyGrid* PG_FilesAndProperties;
	wxButton* Btn_BackToRom;

	P_MiniGameBoulderPanel(wxWindow* parent, wxWindowID id = wxID_PMINIGAMEBOULDERPANEL, const wxPoint& pos = wxDefaultPosition, const wxSize& size = wxSize(-1, -1), long style = wxTAB_TRAVERSAL, const wxString& name = wxEmptyString);

	~P_MiniGameBoulderPanel();

};
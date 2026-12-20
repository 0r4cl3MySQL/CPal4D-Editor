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
#include <wx/spinctrl.h>
#include <wx/sizer.h>
#include <wx/button.h>
#include <wx/bitmap.h>
#include <wx/image.h>
#include <wx/icon.h>
#include <wx/statbox.h>
#include <wx/choice.h>
#include <wx/textctrl.h>
#include <wx/checkbox.h>
#include <wx/panel.h>
#include <wx/simplebook.h>
#include <wx/propgrid/propgrid.h>
#include <wx/propgrid/advprops.h>

///////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
/// Class P_LevToolsPage
///////////////////////////////////////////////////////////////////////////////
class P_LevToolsPage : public wxPanel
{
private:

protected:
	enum
	{
		wxID_PLEVTOOLSPAGE = 3000,
		wxID_VSBLEVELMANAGEMENTSIZER,
		wxID_TXTACTIVEFILETITLE,
		wxID_SPLITTERACTIVEFILELEVEL,
		wxID_TXTMEDALSAFTERTITLE,
		wxID_TXTBRONZEMEDAL,
		wxID_SPNCTRLBRONZEMEDAL,
		wxID_SPLITTERBRONZESILVER,
		wxID_TXTSILVERMEDAL,
		wxID_SPNCTRLSILVERMEDAL,
		wxID_SPLITTERSILVERGOLD,
		wxID_TXTGOLDMEDAL,
		wxID_SPNCTRLGOLDMEDAL,
		wxID_SPLITTERMEDALSAFTERDELETE,
		wxID_VSBLAYERSDRAWSIZER,
		wxID_TXTLAYERTYPETITLE,
		wxID_CHCLAYERTYPE,
		wxID_SPLITTERAUTOEDGEINI,
		wxID_TXTINITITLE,
		wxID_TXTCTRLINI,
		wxID_SPLITTERINIBRUSH,
		wxID_TXTBRUSHSIZETITLE,
		wxID_SPNCTRLXSIZEBRUSH,
		wxID_SPLITTERXYBRUSHSIZE,
		wxID_SPNCTRLYSIZEBRUSH,
		wxID_TXTMAINLAYERTITLE,
		wxID_CHBMAINLAYER,
		wxID_SPLITTERMAINONTOPLAYER,
		wxID_TXTWALLSTITLE,
		wxID_CHBONTOPLAYER,
		wxID_SPLITTERWALLSENTITES,
		wxID_TXTSHOWENTITES,
		wxID_CHCBSHOWLINKS,
		wxID_VSBTOOLSPANELSIZER,
		wxID_SBTOOLSNOTEBOOK,
		wxID_WPPAGE1PANEL,
		wxID_VSBCELLPROPERTIESSIZER,
		wxID_TXTPAINTTITLE,
		wxID_WPPAGE2PANEL,
		wxID_VSBENTITESSIZER,
		wxID_TXTENTITTYPETITLE,
		wxID_CHCENTITTYPE,
		wxID_SPLITTERENTITTYPEENTIT,
		wxID_TXTENTITTITLE,
		wxID_CHCENTIT,
		wxID_VSBPOSITIONSIZER,
		wxID_TXTXPOSTITLE,
		wxID_SPNCTRLXPOS,
		wxID_SPLITTEREYPOS,
		wxID_TXTYPOSTITLE,
		wxID_SPNCTRLYPOS,
		wxID_BTNDELETEENTIT,
		wxID_VSBFILEANDPROPERTIES,
		wxID_PGFILESANDPROPERTIES,
		wxID_BTNBACKTOROM,
	};


public:
	wxStaticText* Txt_ActiveFileTitle;
	wxStaticLine* SplitterActiveFileLevel;
	wxStaticText* Txt_MedalsAfterTitle;
	wxStaticText* Txt_BronzeMedal;
	wxSpinCtrl* SpnCtrl_BronzeMedal;
	wxStaticLine* Splitter_BronzeSilver;
	wxStaticText* Txt_SilverMedal;
	wxSpinCtrl* SpnCtrl_SilverMedal;
	wxStaticLine* Splitter_SilverGold;
	wxStaticText* Txt_GoldMedal;
	wxSpinCtrl* SpnCtrl_GoldMedal;
	wxStaticLine* Splitter_MedalsAfterDelete;
	wxButton* Btn_DeleteLevel;
	wxStaticText* Txt_LayerTypeTitle;
	wxChoice* ChC_LayerType;
	wxStaticLine* SplitterAutoEdgeIni;
	wxStaticText* Txt_IniTitle;
	wxTextCtrl* TxtCtrl_Ini;
	wxStaticLine* SplitterIniBrush;
	wxStaticText* Txt_BrushSizeTitle;
	wxSpinCtrl* SpnCtrl_XSizeBrush;
	wxStaticLine* SplitterXYBrushSize;
	wxSpinCtrl* SpnCtrl_YSizeBrush;
	wxStaticText* Txt_MainLayerTitle;
	wxCheckBox* ChB_MainLayer;
	wxStaticLine* SplitterMainOnTopLayer;
	wxStaticText* Txt_WallsTitle;
	wxCheckBox* ChB_OnTopLayer;
	wxStaticLine* SplitterWallsEntites;
	wxStaticText* Txt_ShowEntites;
	wxCheckBox* ChcB_ShowLinks;
	wxSimplebook* SB_ToolsNotebook;
	wxPanel* WP_Page1Panel;
	wxStaticText* Txt_PaintTitle;
	wxPanel* WP_Page2Panel;
	wxStaticText* Txt_EntitTypeTitle;
	wxChoice* ChC_EntitType;
	wxStaticLine* SplitterEntitTypeEntit;
	wxStaticText* Txt_EntitTitle;
	wxChoice* ChC_Entit;
	wxStaticText* Txt_XPosTitle;
	wxSpinCtrl* SpnCtrl_XPos;
	wxStaticLine* SplitterXYPos;
	wxStaticText* Txt_YPosTitle;
	wxSpinCtrl* SpnCtrl_YPos;
	wxButton* Btn_DeleteEntit;
	wxPropertyGrid* PG_FilesAndProperties;
	wxButton* Btn_BackToRom;

	P_LevToolsPage(wxWindow* parent, wxWindowID id = wxID_PLEVTOOLSPAGE, const wxPoint& pos = wxDefaultPosition, const wxSize& size = wxSize(-1, -1), long style = wxTAB_TRAVERSAL, const wxString& name = wxEmptyString);

	~P_LevToolsPage();

};
#pragma once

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
/// Class P_MiniGameAssembly2Panel
///////////////////////////////////////////////////////////////////////////////
class P_MiniGameAssembly2Panel : public wxPanel
{
private:

protected:
	enum
	{
		wxID_PMINIGAMEASSEMBLY2PANEL = 4500,
		wxID_VSBLEVELMANAGEMENTSIZER,
		wxID_TXTACTIVEFILETITLE,
		wxID_SPLITTERACTIVEFILELEVEL,
		wxID_TXTACTIVELEVELTITLE,
		wxID_CHCLEVELSELECT,
		wxID_SPLITTERLEVELCONTROLS,
		wxID_BTNADDLEVEL,
		wxID_SPLITTERADDDUPLICATELAYER,
		wxID_BTNDUPLICATELEVEL,
		wxID_SPLITTERDELETELEVELDUPLICATE,
		wxID_BTNREMOVELEVEL,
		wxID_SPLITTERCONTROLSTIME,
		wxID_TXTTIMELIMITTITLE,
		wxID_SPNCTRLTIMELIMIT,
		wxID_SPLITTERTIMEGRID,
		wxID_TXTGRIDTITLE,
		wxID_SPNCTRLXGRID,
		wxID_SPLITTERXYGRID,
		wxID_SPNCTRLYGRID,
		wxID_SPLITTERGRIDDELETELEVEL,
		wxID_TXTMUSICFILE,
		wxID_CHCMUSICFILE,
		wxID_SPLITTERMUSICMEDALS,
		wxID_TXTMEDALSAFTERTITLE,
		wxID_TXTBRONZEMEDAL,
		wxID_SPNCTRLBRONZEMEDAL,
		wxID_SPLITTERBRONZESILVER,
		wxID_TXTSILVERMEDAL,
		wxID_SPNCTRLSILVERMEDAL,
		wxID_SPLITTERSILVERGOLD,
		wxID_TXTGOLDMEDAL,
		wxID_SPNCTRLGOLDMEDAL,
		wxID_SPLITTERMEDALSDELETEMAP,
		wxID_VSBLAYERSDRAWSIZER,
		wxID_TXTLAYERTYPETITLE,
		wxID_CHCLAYERTYPE,
		wxID_SPLITTERLAYERTYPEAUTOEDGE,
		wxID_TXTINITITLE,
		wxID_TXTCTRLINI,
		wxID_SPLITTERINIBRUSH,
		wxID_TXTBRUSHSIZETITLE,
		wxID_SPNCTRLXSIZEBRUSH,
		wxID_SPLITTERXYBRUSHSIZE,
		wxID_SPNCTRLYSIZEBRUSH,
		wxID_SPLITTERBRUSHLAYERSHOW,
		wxID_TXTMAINLAYERTITLE,
		wxID_CHBMAINLAYER,
		wxID_SPLITTERMAINONTOPLAYER,
		wxID_TXTONTOPLAYERTITLE,
		wxID_CHBONTOPLAYER,
		wxID_VSBTOOLSPANELSIZER,
		wxID_SBTOOLSNOTEBOOK,
		wxID_WPPAGE1PANEL,
		wxID_VSBCELLPROPERTIESSIZER,
		wxID_TXTPAINTTITLE,
		wxID_SPLITTERPAINTITLECELLTYPE,
		wxID_TXTONTOPTITLE,
		wxID_WPPAGE2PANEL,
		wxID_VSBENTITESSIZER,
		wxID_TXTENTITTYPETITLE,
		wxID_CHCENTITTYPE,
		wxID_SPLITTERENTITEPLAYERORIENT,
		wxID_TXTPLAYERORIENTTITLE,
		wxID_CHCPLAYERORIENT,
		wxID_SPLITTERENTITTYPEENTIT,
		wxID_TXTENTITTITLE,
		wxID_CHCENTIT,
		wxID_SPLITTERENTITKEYS,
		wxID_TXTKEYSTITLE,
		wxID_CHCLKEYS,
		wxID_VSBPOSITIONSIZER,
		wxID_TXTXPOSTITLE,
		wxID_SPNCTRLXPOS,
		wxID_SPLITTEREYPOS,
		wxID_TXTYPOSTITLE,
		wxID_SPNCTRLYPOS,
		wxID_SPLITTERPLAYERORIENTSPEED,
		wxID_TXTENTITSPEED,
		wxID_SPNCTRLENTITSPEED,
		wxID_BTNDELETEENTIT,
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
	wxStaticLine* Splitter_DeleteLevelDuplicate;
	wxButton* Btn_RemoveLevel;
	wxStaticLine* SplitterControlsTime;
	wxStaticText* Txt_TimeLimitTitle;
	wxSpinCtrl* SpnCtrl_TimeLimit;
	wxStaticLine* SplitterTimeGrid;
	wxStaticText* Txt_GridTitle;
	wxSpinCtrl* SpnCtrl_XGrid;
	wxStaticLine* SplitterXYGrid;
	wxSpinCtrl* SpnCtrl_YGrid;
	wxStaticLine* SplitterGridDeleteLevel;
	wxStaticText* Txt_MusicFile;
	wxChoice* ChC_MusicFile;
	wxStaticLine* SplitterMusicMedals;
	wxStaticText* Txt_MedalsAfterTitle;
	wxStaticText* Txt_BronzeMedal;
	wxSpinCtrl* SpnCtrl_BronzeMedal;
	wxStaticLine* Splitter_BronzeSilver;
	wxStaticText* Txt_SilverMedal;
	wxSpinCtrl* SpnCtrl_SilverMedal;
	wxStaticLine* Splitter_SilverGold;
	wxStaticText* Txt_GoldMedal;
	wxSpinCtrl* SpnCtrl_GoldMedal;
	wxStaticLine* Splitter_MedallsDeleteMap;
	wxButton* Btn_DeleteLevel;
	wxStaticText* Txt_LayerTypeTitle;
	wxChoice* ChC_LayerType;
	wxStaticLine* SplitterLayerTypeAutoEdge;
	wxStaticText* Txt_IniTitle;
	wxTextCtrl* TxtCtrl_Ini;
	wxStaticLine* SplitterIniBrush;
	wxStaticText* Txt_BrushSizeTitle;
	wxSpinCtrl* SpnCtrl_XSizeBrush;
	wxStaticLine* SplitterXYBrushSize;
	wxSpinCtrl* SpnCtrl_YSizeBrush;
	wxStaticLine* SplitterBrushLayersShow;
	wxStaticText* Txt_MainLayerTitle;
	wxCheckBox* ChB_MainLayer;
	wxStaticLine* SplitterMainOnTopLayer;
	wxStaticText* Txt_OnTopLayerTitle;
	wxCheckBox* ChB_OnTopLayer;
	wxSimplebook* SB_ToolsNotebook;
	wxPanel* WP_Page1Panel;
	wxStaticText* Txt_PaintTitle;
	wxStaticLine* SplitterPainTitleCellType;
	wxStaticText* Txt_OnTopTitle;
	wxPanel* WP_Page2Panel;
	wxStaticText* Txt_EntitTypeTitle;
	wxChoice* ChC_EntitType;
	wxStaticLine* SplitterEntiteTypePlayerOrient;
	wxStaticText* Txt_PlayerOrientTitle;
	wxChoice* ChC_PlayerOrient;
	wxStaticLine* SplitterEntitTypeEntit;
	wxStaticText* Txt_EntitTitle;
	wxChoice* ChC_Entit;
	wxStaticLine* SplitterEntitKeys;
	wxStaticText* Txt_KeysTitle;
	wxChoice* ChC_Keys;
	wxStaticText* Txt_XPosTitle;
	wxSpinCtrl* SpnCtrl_XPos;
	wxStaticLine* SplitterXYPos;
	wxStaticText* Txt_YPosTitle;
	wxSpinCtrl* SpnCtrl_YPos;
	wxStaticLine* SplitterPlayerOrientSpeed;
	wxStaticText* Txt_EntitSpeed;
	wxSpinCtrl* SpnCtrl_EntitSpeed;
	wxButton* Btn_DeleteEntit;
	wxPropertyGrid* PG_FilesAndPropertios;
	wxButton* Btn_BackToRom;

	P_MiniGameAssembly2Panel(wxWindow* parent, wxWindowID id = wxID_PMINIGAMEASSEMBLY2PANEL, const wxPoint& pos = wxDefaultPosition, const wxSize& size = wxSize(-1, -1), long style = wxTAB_TRAVERSAL, const wxString& name = wxEmptyString);

	~P_MiniGameAssembly2Panel();

};
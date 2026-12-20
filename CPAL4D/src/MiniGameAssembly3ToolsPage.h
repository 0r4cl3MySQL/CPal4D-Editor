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
#include <wx/checkbox.h>
#include <wx/textctrl.h>
#include <wx/panel.h>
#include <wx/listbox.h>
#include <wx/simplebook.h>
#include <wx/propgrid/propgrid.h>
#include <wx/propgrid/advprops.h>

///////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
/// Class P_MiniGameAssembly3Panel
///////////////////////////////////////////////////////////////////////////////
class P_MiniGameAssembly3Panel : public wxPanel
{
private:

protected:
	enum
	{
		wxID_PMINIGAMEASSEMBLY3PANEL = 4650,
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
		wxID_SPLITTERMUSICMEDALSAFTER,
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
		wxID_SPLITTERLAYERTYPEAUTOEDGE,
		wxID_CHCBAUTOEDGE,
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
		wxID_TXTONTOPLAYERTITLE,
		wxID_CHBONTOPLAYER,
		wxID_SPLITTERMAINLOGIC,
		wxID_TXTSHOWLOGIC,
		wxID_CHCBSHOWLOGIC,
		wxID_SPLITTERLOGICLINKS,
		wxID_TXTSHOWLINKS,
		wxID_CHCBSHOWLINKS,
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
		wxID_SPLITTERTYPEPLAYERORIENT,
		wxID_TXTPLAYERORIENTTITLE,
		wxID_CHCPLAYERORIENT,
		wxID_SPLITTERENTITTYPEENTIT,
		wxID_TXTENTITTITLE,
		wxID_CHCENTIT,
		wxID_VSBPOSITIONSIZER,
		wxID_TXTXPOSTITLE,
		wxID_SPNCTRLXPOS,
		wxID_SPLITTEREYPOS,
		wxID_TXTYPOSTITLE,
		wxID_SPNCTRLYPOS,
		wxID_SPLITTERYPOSPLAYERORIENT,
		wxID_TXTENTITSPEED,
		wxID_SPNCTRLENTITSPEED,
		wxID_BTNDELETEENTIT,
		wxID_WPPAGE3PANEL,
		wxID_VSBPATHSSIZER,
		wxID_TXTLINKMODETITLE,
		wxID_CHCLINKMODE,
		wxID_SPLITTERLINKMODELINKS,
		wxID_TXTACTIVELINKSTITLE,
		wxID_CHCACTIVEENTITE,
		wxID_SPLITTERACTIVELINKSLIST,
		wxID_TXTLINKMODESTITLE,
		wxID_CHCLINKMODES,
		wxID_SPLITTERLINKMODELINKLIST,
		wxID_TXTLINKPOINTLIST,
		wxID_LSTBLINKSPOINTSLIST,
		wxID_SPLITTERLINKLISTLOCATION,
		wxID_TXTTARGETXTITLE,
		wxID_SPNCTRLTARGETX,
		wxID_SPLITTERXYPOINT,
		wxID_TXTTARGETYTITLE,
		wxID_SPNCTRLTARGETY,
		wxID_SPLITTERPOINTSLISTCONTROLS,
		wxID_BTNADDLINKORWAY,
		wxID_SPLITTERADDREMOVEPOINT,
		wxID_BTNDELETELINKORWAY,
		wxID_SPPLITTERREMOVEPOINTPATH,
		wxID_BTNREMOVEPATH,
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
	wxStaticLine* Splitter_MusicMedalsAfter;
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
	wxStaticLine* SplitterLayerTypeAutoEdge;
	wxCheckBox* ChcB_AutoEdge;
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
	wxStaticText* Txt_OnTopLayerTitle;
	wxCheckBox* ChB_OnTopLayer;
	wxStaticLine* Splitter_MainLogic;
	wxStaticText* Txt_ShowLogic;
	wxCheckBox* ChcB_ShowLogic;
	wxStaticLine* Splitter_LogicLinks;
	wxStaticText* Txt_ShowLinks;
	wxCheckBox* ChcB_ShowLinks;
	wxSimplebook* SB_ToolsNotebook;
	wxPanel* WP_Page1Panel;
	wxStaticText* Txt_PaintTitle;
	wxStaticLine* SplitterPainTitleCellType;
	wxStaticText* Txt_OnTopTitle;
	wxPanel* WP_Page2Panel;
	wxStaticText* Txt_EntitTypeTitle;
	wxChoice* ChC_EntitType;
	wxStaticLine* SplitterTypePlayerOrient;
	wxStaticText* Txt_PlayerOrientTitle;
	wxChoice* ChC_PlayerOrient;
	wxStaticLine* SplitterEntitTypeEntit;
	wxStaticText* Txt_EntitTitle;
	wxChoice* ChC_Entit;
	wxStaticText* Txt_XPosTitle;
	wxSpinCtrl* SpnCtrl_XPos;
	wxStaticLine* SplitterXYPos;
	wxStaticText* Txt_YPosTitle;
	wxSpinCtrl* SpnCtrl_YPos;
	wxStaticLine* SplitterYPosPlayerOrient;
	wxStaticText* Txt_EntitSpeed;
	wxSpinCtrl* SpnCtrl_EntitSpeed;
	wxButton* Btn_DeleteEntit;
	wxPanel* WP_Page3Panel;
	wxStaticText* Txt_LinkModeTitle;
	wxChoice* ChC_LinkMode;
	wxStaticLine* Splitter_LinkModeLinks;
	wxStaticText* Txt_ActiveEntiteTitle;
	wxChoice* ChC_ActiveEntite;
	wxStaticLine* Splitter_ActiveLinksList;
	wxStaticText* Txt_LinkModesTitle;
	wxChoice* ChC_LinkModes;
	wxStaticLine* SplitterLinkModeLinkList;
	wxStaticText* Txt_LinkPointList;
	wxListBox* LstB_LinksPointsList;
	wxStaticLine* Splitter_LinkListLocation;
	wxStaticText* Txt_TargetXTitle;
	wxSpinCtrl* SpnCtrl_TargetX;
	wxStaticLine* Splitter_XYPoint;
	wxStaticText* Txt_TargetYTitle;
	wxSpinCtrl* SpnCtrl_TargetY;
	wxStaticLine* SplitterPointsListControls;
	wxButton* Btn_AddLinkOrWay;
	wxStaticLine* SplitterAddRemovePoint;
	wxButton* Btn_DeleteLinkOrWay;
	wxStaticLine* SplitterRemovePointPath;
	wxButton* Btn_RemovePath;
	wxPropertyGrid* PG_FilesAndProperties;
	wxButton* Btn_BackToRom;

	P_MiniGameAssembly3Panel(wxWindow* parent, wxWindowID id = wxID_PMINIGAMEASSEMBLY3PANEL, const wxPoint& pos = wxDefaultPosition, const wxSize& size = wxSize(-1, -1), long style = wxTAB_TRAVERSAL, const wxString& name = wxEmptyString);

	~P_MiniGameAssembly3Panel();

};
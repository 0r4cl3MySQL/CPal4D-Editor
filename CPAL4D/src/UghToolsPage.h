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
/// Class P_MiniGameUghPanel
///////////////////////////////////////////////////////////////////////////////
class P_MiniGameUghPanel : public wxPanel
{
private:

protected:
	enum
	{
		wxID_PMINIGAMEUGHPANEL = 5350,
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
		wxID_HBLEVELCOLOR,
		wxID_TXTBACKGROUNDCOLOR,
		wxID_CHCBACKGROUNDCOLOR,
		wxID_SPLITTERBACKGROUNDROCKCOLOR,
		wxID_TXTROCKCOLOR,
		wxID_CHCROCKCOLOR,
		wxID_SPLITTERCOLORTIME,
		wxID_TXTTIMELIMITITLE,
		wxID_SPNCTRLTIMELIMIT,
		wxID_SPLITTERTIMETRANSPORTLIMIT,
		wxID_TXTTRANSPORTLIMIT,
		wxID_SPNCTRLTRANSPORTLIMIT,
		wxID_SPLITTERCONTROLSTIME,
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
		wxID_VSBDRAWSIZER,
		wxID_TXTLAYERTYPE,
		wxID_CHCLAYERTYPE,
		wxID_SPLITTERLAYERTYPEINISIZER,
		wxID_TXTINITITLE,
		wxID_TXTCTRLINI,
		wxID_SPLITTERINIEDGE,
		wxID_TXTBRUSHSIZETITLE,
		wxID_SPNCTRLXSIZEBRUSH,
		wxID_SPLITTERXYBRUSHSIZE,
		wxID_SPNCTRLYSIZEBRUSH,
		wxID_SPLITTERBRUSHCONTROLS,
		wxID_TXTMAINLAYERTITLE,
		wxID_CHBMAINLAYER,
		wxID_SPLITTERMAINROCKLAYER,
		wxID_CHBROCKLAYER,
		wxID_SPLITTERROCKLAYERGRID,
		wxID_TXTGRID,
		wxID_CHBGRID,
		wxID_VSBTOOLSPANELSIZER,
		wxID_SBTOOLSBOOK,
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
		wxID_SBPLAYERPERSONS,
		wxID_WPLAYERPANEL,
		wxID_TXTXPOSTITLE,
		wxID_SPNCTRLXPOS,
		wxID_SPLITTEREYPOS,
		wxID_TXTYPOSTITLE,
		wxID_SPNCTRLYPOS,
		wxID_SPLITTERYPOSPLAYERORIENT,
		wxID_TXTENTITSPEED,
		wxID_SPNCTRLENTITSPEED,
		wxID_WPPERSONSPANEL,
		wxID_TXTPERSONTYPE,
		wxID_SPLITTERPERSONTYPECAVES,
		wxID_TXTCTRLPRESONCAVES,
		wxID_SPLITTERPERSONCAVESWAIT,
		wxID_TXTPERSONWAITTIME,
		wxID_TXTCTRLPERSONSWAITTIME,
		wxID_BTNDELETEENTIT,
		wxID_WPPAGE3PANEL,
		wxID_VBBUBBLESSIZER,
		wxID_TXTBUBLESNUMBERTITLE,
		wxID_SPNCTRLBUBLESNUMBER,
		wxID_SPLITTERBUBLESNUMBERSIZE,
		wxID_TXTSIZEXTITLE,
		wxID_SPNCTRLSIZEZ,
		wxID_SPLITTERBUBLESIZEXY,
		wxID_TXTSIZEYTITLE,
		wxID_SPNCTRLSIZEY,
		wxID_SPLITTERSIZEFORCE,
		wxID_TXTBUBLEFORCETITLE,
		wxID_VSBBUBLELOCATION,
		wxID_TXTBUBLEEMITORTITLE,
		wxID_CHCBUBLEEMITOR,
		wxID_SPLITTERBUBLEEMITORPOS,
		wxID_TXTEMITORXPOS,
		wxID_SPNCTRLEMITORXPOS,
		wxID_SPLITTEREMITORXYPOS,
		wxID_TXTEMITORYPOS,
		wxID_SPNCTRLEMITORYPOS,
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
	wxStaticLine* HB_LevelColor;
	wxStaticText* Txt_BackgroundColor;
	wxChoice* ChC_BackgroundColor;
	wxStaticLine* SplitterBackgroundRockColor;
	wxStaticText* Txt_RockColor;
	wxChoice* ChC_RockColor;
	wxStaticLine* SplitterColorTime;
	wxStaticText* Txt_TimeLimitTitle;
	wxSpinCtrl* SpnCtrl_TimeLimit;
	wxStaticLine* SplitterTimeTransportLimit;
	wxStaticText* Txt_TransportLimit;
	wxSpinCtrl* SpnCtrl_TransportLimit;
	wxStaticLine* SplitterControlsTime;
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
	wxStaticText* Txt_LayerType;
	wxChoice* ChC_LayerType;
	wxStaticLine* SplitterLayerTypeIniSizer;
	wxStaticText* Txt_IniTitle;
	wxTextCtrl* TxtCtrl_Ini;
	wxStaticLine* SplitterIniEdge;
	wxStaticText* Txt_BrushSizeTitle;
	wxSpinCtrl* SpnCtrl_XSizeBrush;
	wxStaticLine* SplitterXYBrushSize;
	wxSpinCtrl* SpnCtrl_YSizeBrush;
	wxStaticLine* SplitterBrushControls;
	wxStaticText* Txt_MainLayerTitle;
	wxCheckBox* ChB_MainLayer;
	wxStaticLine* SplitterMainRockLayer;
	wxStaticText* Txt_RockLayer;
	wxCheckBox* ChB_RockLayer;
	wxStaticLine* SplitterRockLayerGrid;
	wxStaticText* Txt_Grid;
	wxCheckBox* ChB_Grid;
	wxSimplebook* SB_ToolsBook;
	wxPanel* WP_Page1Panel;
	wxStaticText* Txt_PaintTitle;
	wxPanel* WP_Page2Panel;
	wxStaticText* Txt_EntitTypeTitle;
	wxChoice* ChC_EntitType;
	wxStaticLine* SplitterEntitTypeEntit;
	wxStaticText* Txt_EntitTitle;
	wxChoice* ChC_Entit;
	wxSimplebook* SB_PlayerPersons;
	wxPanel* WP_PlayerPanel;
	wxStaticText* Txt_XPosTitle;
	wxSpinCtrl* SpnCtrl_XPos;
	wxStaticLine* SplitterXYPos;
	wxStaticText* Txt_YPosTitle;
	wxSpinCtrl* SpnCtrl_YPos;
	wxStaticLine* SplitterYPosPlayerOrient;
	wxStaticText* Txt_EntitSpeed;
	wxSpinCtrl* SpnCtrl_EntitSpeed;
	wxPanel* WP_PersonsPanel;
	wxStaticText* Txt_PersonType;
	wxChoice* ChC_PersonType;
	wxStaticLine* SplitterPersonTypeCaves;
	wxStaticText* Txt_PersonCaves;
	wxTextCtrl* TxtCtrl_PersonCaves;
	wxStaticLine* SplitterPersonCavesWait;
	wxStaticText* Txt_PersonWaitTime;
	wxTextCtrl* TxtCtrl_PersonsWaitTime;
	wxButton* Btn_DeleteEntit;
	wxPanel* WP_Page3Panel;
	wxStaticText* Txt_BublesNumberTitle;
	wxSpinCtrl* SpnCtrl_BublesNumber;
	wxStaticLine* SplitterBubleNumberSize;
	wxStaticText* Txt_SizeXTitle;
	wxSpinCtrl* SpnCtrl_SizeX;
	wxStaticLine* SplitterBubleSizeXY;
	wxStaticText* Txt_SizeYTitle;
	wxSpinCtrl* SpnCtrl_SizeY;
	wxStaticLine* SplitterSizeForce;
	wxStaticText* Txt_BubleForceTitle;
	wxSpinCtrlDouble* SpnCtrlD_BubleForce;
	wxStaticText* Txt_BubleEmitorTitle;
	wxChoice* ChC_BubleEmitor;
	wxStaticLine* SplitterBubleEmitorPos;
	wxStaticText* Txt_EmitorXPos;
	wxSpinCtrl* SpnCtrl_EmitorXPos;
	wxStaticLine* SplitterEmitorXYPos;
	wxStaticText* Txt_EmitorYPos;
	wxSpinCtrl* SpnCtrl_EmitorYPos;
	wxPropertyGrid* PG_FilesAndProperties;
	wxButton* Btn_BackToRom;

	P_MiniGameUghPanel(wxWindow* parent, wxWindowID id = wxID_PMINIGAMEUGHPANEL, const wxPoint& pos = wxDefaultPosition, const wxSize& size = wxSize(-1, -1), long style = wxTAB_TRAVERSAL, const wxString& name = wxEmptyString);

	~P_MiniGameUghPanel();

};
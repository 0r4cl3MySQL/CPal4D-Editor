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
#include <wx/panel.h>
#include <wx/simplebook.h>
#include <wx/propgrid/propgrid.h>
#include <wx/propgrid/advprops.h>

///////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
/// Class P_MiniGameQuickmaniaPanel
///////////////////////////////////////////////////////////////////////////////
class P_MiniGameQuickmaniaPanel : public wxPanel
{
private:

protected:
	enum
	{
		wxID_PMINIGAMEQUICKMANIAPANEL = 4850,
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
		wxID_VSBTOOLSPANELSIZER,
		wxID_SBTOOLSNOTEBOOK,
		wxID_WPPAGE1PANEL,
		wxID_VSBLEVEL,
		wxID_TXTLEVELSHOWMIN,
		wxID_SPNCTRLLEVELSHOWMIN,
		wxID_SPLITTERSHOWMINRND,
		wxID_TXTSHOWRND,
		wxID_SPNCTRLSHOWRND,
		wxID_SPLITTERSHOWRNDANI,
		wxID_TXTSNEKANI,
		wxID_TXTCTRLSNEKANI,
		wxID_SPLITTERSNEKANIDEATH,
		wxID_TXTSNEKDEATHANI,
		wxID_TXTCTRLSNEKDEATHANI,
		wxID_SPLITTERSNEKDEATHWEIGHT,
		wxID_TXTSNEKWEIGHT,
		wxID_TXTCTRLSNEKWEIGHT,
		wxID_SPLITTERSNEKWEIGHTKILLED,
		wxID_TXTSNEKKILLED,
		wxID_TXTCTRLSNEKKILLED,
		wxID_SplitterSnekKilledPoints,
		wxID_TXTSNEKPOINTS,
		wxID_TXTCTRLSNEKPOINTS,
		wxID_SPLITTERSNEKPOINTSMAX,
		wxID_TXTMAXSNEKS,
		wxID_SPNCTRLMAXSNEKS,
		wxID_SPLITTERSNEKMAXTIME,
		wxID_TXTTIME,
		wxID_SPNCTRLTIME,
		wxID_SPLITTERTIMESNAILS,
		wxID_TXTSNAILS,
		wxID_SPNCTRLSNAILS,
		wxID_WPPAGE2PANEL,
		wxID_VSBBONUS,
		wxID_TXTBONUSMIN,
		wxID_SPNCTRLBONUSMIN,
		wxID_SPLITTERBONUSMINRND,
		wxID_TXTBONUSHOWRND,
		wxID_SPNCTRLBONUSSHOWRND,
		wxID_SPLITTERBONUSRNDANIM,
		wxID_TXTBONUSANI,
		wxID_TXTCTRLBONUSANI,
		wxID_SPLITTERBONUSANIMWEIGHT,
		wxID_TXTBONUSWEIGHT,
		wxID_TXTCTRLBONUSWEIGHT,
		wxID_SPLITTERBONUSWEIGHTPOINTS,
		wxID_TXTBONUSPOINTS,
		wxID_TXTCTRLBONUSPOINTS,
		wxID_SPLITTERBONUSPOINTSEXTRATIME,
		wxID_TXTEXTRATIME,
		wxID_SPNCTRLEXTRATIME,
		wxID_WPPAGE3PANEL,
		wxID_VSBPOINTS,
		wxID_TXTQBONUS,
		wxID_SPNCTRLQBONUS,
		wxID_SPLITTERQLEVELBONUS,
		wxID_TXTLEVELBONUS,
		wxID_SPNCTRLLEVELBONUS,
		wxID_SPLITTERLEVELTIMEBONUS,
		wxID_TXTTIMEBONUS,
		wxID_SPNCTRLTIMEBONUS,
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
	wxSimplebook* SB_ToolsNotebook;
	wxPanel* WP_Page1Panel;
	wxStaticText* Txt_LevelShowMin;
	wxSpinCtrl* SpnCtrl_LevelShowMin;
	wxStaticLine* SplitterShowMinRnd;
	wxStaticText* Txt_ShowRnd;
	wxSpinCtrl* SpnCtrl_ShowRnd;
	wxStaticLine* SplitterShowRndAni;
	wxStaticText* Txt_SnekAni;
	wxTextCtrl* TxtCtrl_SnekAni;
	wxStaticLine* SplitterSnekAniDeath;
	wxStaticText* Txt_SnekDeathAni;
	wxTextCtrl* TxtCtrl_SnekDeathAni;
	wxStaticLine* SplitterSnekDeathWeight;
	wxStaticText* Txt_SnekWeight;
	wxTextCtrl* TxtCtrl_SnekWeight;
	wxStaticLine* SplitterSnekWeightKilled;
	wxStaticText* Txt_SnekKilled;
	wxTextCtrl* TxtCtrl_SnekKilled;
	wxStaticLine* SplitterSnekKilledPoints;
	wxStaticText* Txt_SnekPoints;
	wxTextCtrl* TxtCtrl_SnekPoints;
	wxStaticLine* SplitterSnekPointsMax;
	wxStaticText* Txt_MaxSneks;
	wxSpinCtrl* SpnCtrl_MaxSneks;
	wxStaticLine* SplitterSnekMaxTime;
	wxStaticText* Txt_Time;
	wxSpinCtrl* SpnCtrl_Time;
	wxStaticLine* SplitterTimeSnails;
	wxStaticText* Txt_Snails;
	wxSpinCtrl* SpnCtrl_Snails;
	wxPanel* WP_Page2Panel;
	wxStaticText* Txt_BonusMin;
	wxSpinCtrl* SpnCtrl_BonusMin;
	wxStaticLine* SplitterBonusMinRnd;
	wxStaticText* Txt_BonusShowRnd;
	wxSpinCtrl* SpnCtrl_BonusShowRnd;
	wxStaticLine* SplitterBonusRndAnim;
	wxStaticText* Txt_BonusAni;
	wxTextCtrl* TxtCtrl_BonusAni;
	wxStaticLine* SplitterBonusAnimWeight;
	wxStaticText* Txt_BonusWeight;
	wxTextCtrl* TxtCtrl_BonusWeight;
	wxStaticLine* SplitterBonusWeightPoints;
	wxStaticText* Txt_BonusPoints;
	wxTextCtrl* TxtCtrl_BonusPoints;
	wxStaticLine* SplitterBonusPointsExtraTime;
	wxStaticText* Txt_ExtraTime;
	wxSpinCtrl* SpnCtrl_ExtraTime;
	wxPanel* WP_Page3Panel;
	wxStaticText* Txt_QBonus;
	wxSpinCtrl* SpnCtrl_QBonus;
	wxStaticLine* SplitterQLevelBonus;
	wxStaticText* Txt_LevelBonus;
	wxSpinCtrl* SpnCtrl_LevelBonus;
	wxStaticLine* SplitterLevelTimeBonus;
	wxStaticText* Txt_TimeBonus;
	wxSpinCtrl* SpnCtrl_TimeBonus;
	wxPropertyGrid* PG_FilesAndProperties;
	wxButton* Btn_BackToRom;

	P_MiniGameQuickmaniaPanel(wxWindow* parent, wxWindowID id = wxID_PMINIGAMEQUICKMANIAPANEL, const wxPoint& pos = wxDefaultPosition, const wxSize& size = wxSize(-1, -1), long style = wxTAB_TRAVERSAL, const wxString& name = wxEmptyString);

	~P_MiniGameQuickmaniaPanel();

};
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
#include <wx/panel.h>
#include <wx/simplebook.h>
#include <wx/propgrid/propgrid.h>
#include <wx/propgrid/advprops.h>

///////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
/// Class P_MiniGameAstroPanel
///////////////////////////////////////////////////////////////////////////////
class P_MiniGameAstroPanel : public wxPanel
{
private:

protected:
	enum
	{
		wxID_PMINIGAMEASTROPANEL = 3350,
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
		wxID_VSBGENERALSSIZER,
		wxID_TXTLIFES,
		wxID_SPNCTRLLIFES,
		wxID_SPLITTERLIVESMETEOR,
		wxID_TXTMETEORDAMAGE,
		wxID_SPNCTRLMETEORDAMAGE,
		wxID_SPLITTERMETEORSHOOT,
		wxID_TXTUFOSHOOTDAM,
		wxID_SPNCTRLSHOOTDAMAGE,
		wxID_SPLITTERSHOOTUFO,
		wxID_TXTUFODAMAGE,
		wxID_SPNCTRLUFODAMAGE,
		wxID_SPLITTERUFOMETEOR,
		wxID_TXTPOINTSFORMETEOR,
		wxID_SPNCTRLPOINTSFORMETEOR,
		wxID_SPLITTERMETEORUFODAM,
		wxID_TXTPOINTSFORUFO,
		wxID_SPNCTRLPOINTSFORUFO,
		wxID_SPLITTERUFODAMEXTRALIFE,
		wxID_TXTEXTRALIFESCORE,
		wxID_SPNCTRLEXTRALIFESCORE,
		wxID_SPLITTEREXTRALIFEMULTIPLY,
		wxID_TXTFINALMULTIPLIE,
		wxID_SPNCTRLFINALMULTIPLIER,
		wxID_WPPAGE2PANEL,
		wxID_VSBMETEOR,
		wxID_TXTLEVELBONUS,
		wxID_SPNCTRLLEVELBONUS,
		wxID_SPLITTERBONUSMETEORCOUNT,
		wxID_TXTMETEORSTARTCOUNT,
		wxID_SPNCTRLMETEORSTARTCOUNT,
		wxID_SPLITTERMETEORCOUNTSIZE,
		wxID_TXTMETEORSTARTSIZE,
		wxID_SPNCTRLMETEORSTARTSIZE,
		wxID_SPLITTERMETEORSIZESTARTFINAL,
		wxID_TXTFINALMETEORSIZE,
		wxID_SPNCTRLFINALMETEORSIZE,
		wxID_SPLITTERMETEORFINALSIZESTEPS,
		wxID_TXTMETEORSTEPSIZE,
		wxID_SPNCTRLMETEORSTEPS,
		wxID_WPPAGE3PANEL,
		wxID_VSBUFO,
		wxID_TXTMAXUFO,
		wxID_SPNCTRLMAXUFO,
		wxID_SPLITTERUFOCOUNTSHOWMIN,
		wxID_TXTUFOSHOWMIN,
		wxID_SPNCTRLUFOSHOWMIN,
		wxID_SPLITTERUFOSHOWMINKOEF,
		wxID_TXTUFOSHOWKOEF,
		wxID_SPNCTRLUFOSHOWKOEF,
		wxID_SPLITTERUFOSHOWKOEFATTACKMIN,
		wxID_TXTUFOATTACKMIN,
		wxID_SPNCTRLUFOATTACKMIN,
		wxID_SPLITTERUFOATTACKMINKOEF,
		wxID_UFOATTACKKKOEF,
		wxID_SPNCTRLUFOATTACKKOEF,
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
	wxStaticText* Txt_Lifes;
	wxSpinCtrl* SpnCtrl_Lifes;
	wxStaticLine* SplitterLivesMeteor;
	wxStaticText* Txt_MeteorDamage;
	wxSpinCtrl* SpnCtrl_MeteorDamage;
	wxStaticLine* SplitterMeteorShoot;
	wxStaticText* Txt_UfoShootDam;
	wxSpinCtrl* SpnCtrl_ShootDamage;
	wxStaticLine* SplitterShootUfo;
	wxStaticText* Txt_UfoDamage;
	wxSpinCtrl* SpnCtrl_UfoDamage;
	wxStaticLine* SplitterUfoMeteor;
	wxStaticText* Txt_PointsForMeteor;
	wxSpinCtrl* SpnCtrl_PointsForMeteor;
	wxStaticLine* SplitterMeteorUfoDam;
	wxStaticText* Txt_PointsForUfo;
	wxSpinCtrl* SpnCtrl_PointsForUfo;
	wxStaticLine* SplitterUfoDamExtraLife;
	wxStaticText* Txt_ExtraLifeScore;
	wxSpinCtrl* SpnCtrl_ExtraLifeScore;
	wxStaticLine* SplitterExtraLifeMultiply;
	wxStaticText* Txt_FinalMultiplie;
	wxSpinCtrl* SpnCtrl_FinalMultiplier;
	wxPanel* WP_Page2Panel;
	wxStaticText* Txt_LevelBonus;
	wxSpinCtrl* SpnCtrl_LevelBonus;
	wxStaticLine* SplitterBonusMeteorCount;
	wxStaticText* Txt_MeteorStartCount;
	wxSpinCtrl* SpnCtrl_MeteorStartCount;
	wxStaticLine* SplitterMeteorCountSize;
	wxStaticText* Txt_MeteorStartSize;
	wxSpinCtrl* SpnCtrl_MeteorStartSize;
	wxStaticLine* SplitterMeteorSizeStartFinal;
	wxStaticText* Txt_FinalMeteorSize;
	wxSpinCtrl* SpnCtrl_FinaLMeteorSize;
	wxStaticLine* SplitterMeteorFinalSizeSteps;
	wxStaticText* Txt_MeteorStepSize;
	wxSpinCtrl* SpnCtrl_MeteorSteps;
	wxPanel* WP_Page3Panel;
	wxStaticText* Txt_MaxUfo;
	wxSpinCtrl* SpnCtrl_MaxUfo;
	wxStaticLine* SplitterUfoCountShowMin;
	wxStaticText* Txt_UfoShowMin;
	wxSpinCtrl* SpnCtrl_UfoShowMin;
	wxStaticLine* SplitterUfoShowMinKoef;
	wxStaticText* Txt_UfoShowKoef;
	wxSpinCtrl* SpnCtrl_UfoShowKoef;
	wxStaticLine* SplitterUfoShowKoefAttackMin;
	wxStaticText* Txt_UfoAttackMin;
	wxSpinCtrl* SpnCtrl_UfoAttackMin;
	wxStaticLine* SplitterUfoAttackMinKoef;
	wxStaticText* Txt_UfoAttackKoef;
	wxSpinCtrl* SpnCtrl_UfoAttackKoef;
	wxPropertyGrid* PG_FilesAndProperties;
	wxButton* Btn_BackToRom;

	P_MiniGameAstroPanel(wxWindow* parent, wxWindowID id = wxID_PMINIGAMEASTROPANEL, const wxPoint& pos = wxDefaultPosition, const wxSize& size = wxSize(-1, -1), long style = wxTAB_TRAVERSAL, const wxString& name = wxEmptyString);

	~P_MiniGameAstroPanel();

};
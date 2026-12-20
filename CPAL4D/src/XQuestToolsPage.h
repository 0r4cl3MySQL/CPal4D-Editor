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
/// Class P_MiniGameXQuestPanel
///////////////////////////////////////////////////////////////////////////////
class P_MiniGameXQuestPanel : public wxPanel
{
private:

protected:
	enum
	{
		wxID_PMINIGAMEXQUESTPANEL = 5550,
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
		wxID_WPPAGE0PANEL,
		wxID_VSBLEVELSETTINGS,
		wxID_TXTNUMENEMIES,
		wxID_SPNCTRLNUMENEMIES,
		wxID_SPLITTERENEMIESENEMY,
		wxID_TXTENEMIES,
		wxID_SPNCTRLENEMIES,
		wxID_SPLITTERENEMIESGEMS,
		wxID_TXTGEMS,
		wxID_SPNCTRLGEMS,
		wxID_SPLITTERGEMSMINES,
		wxID_TXTMINES,
		wxID_SPNCTRLMINES,
		wxID_SPLITTERMINESTIME,
		wxID_TXTTIME,
		wxID_SPNCTRLTIME,
		wxID_WPPAGE1PANEL,
		wxID_VSBGLOBAL,
		wxID_TXTSTARTLIVESGENERAL,
		wxID_SPNCTRLSTARTLIVESGENERAL,
		wxID_SPLITTERSTARTLIVESMINES,
		wxID_TXTSTARTMINESGENERAL,
		wxID_SPNCTRLSTARTMINESGENERAL,
		wxID_SPLITTERSTARTMINESGFXGENERAL,
		wxID_TXTGFXGENERAL,
		wxID_TXTCTRLGFXGENERAL,
		wxID_SPLITTERGFXOBJECTSGENERAL,
		wxID_TXTOBJECTGENERAL,
		wxID_SPNCTRLOBJECTSGENERAL,
		wxID_SPLITTEROBJECTSPLAYERGENERAL,
		wxID_TXTPLAYERGENERAL,
		wxID_SPLITTERPLAYERGEMGENERAL,
		wxID_TXTGEMGENERAL,
		wxID_SPNCTRLGEMGENERAL,
		wxID_SPLITTERGEMMINEGENERAl,
		wxID_TXTMINEGENERAL,
		wxID_SPNCTRLMINEGENERAL,
		wxID_SPLITTERMINEEMINEGENERAL,
		wxID_TXTEMINEGENERAL,
		wxID_SPNCTRLEMINEGENERAL,
		wxID_SPLITTEREMINESMARTMINEGENERAL,
		wxID_TXTSMARTMINEGENERAL,
		wxID_SPNCTRLSMARTMINEGENERAL,
		wxID_SPLITTEREMINERNDSMARTMINEGENERAL,
		wxID_TXTRNDSMARTMINEGENERAL,
		wxID_SPNCTRLRNDSMARTMINEGENERAL,
		wxID_SPLITTERRNDSMARTMINEPCGENERAL,
		wxID_TXTPCGENERAL,
		wxID_SPNCTRLPCGENERAL,
		wxID_SPLITTERPCLIVE,
		wxID_TXTPCLIVE,
		wxID_TXTCTRLPCLIVE,
		wxID_SPLITTERPCLIVEEXPLOSIONGENERAL,
		wxID_TXTEXPLOSIONGENERAL,
		wxID_SPNCTRLEXPLOSIONGENERAL,
		wxID_SPLITTEREXPLOSIONSHOTGENERAL,
		wxID_TXTSHOTGENERAL,
		wxID_SPNCTRLSHOTGENERAL,
		wxID_SPLITTERSHOTENEMYSHOTGENERAL,
		wxID_TXTENEMYSHOTGENERAL,
		wxID_SPNCTRLENEMYSHOTGENERAL,
		wxID_SPLITTERENEMYSHOTNEXTLIVEGENERAL,
		wxID_TXTNEXTLIVEGENERAL,
		wxID_SPLITTERNEXTLIVEBONUSGENERAL,
		wxID_TXTBONUSGENERAL,
		wxID_SPNCTRLBONUSGENERAL,
		wxID_SPLITTERBONUSGEM1GENERAL,
		wxID_TXTGEM1GENERAL,
		wxID_SPNCTRLGEM1GENERAL,
		wxID_SPLITTERGEM12GENERAL,
		wxID_TXTGEM2GENERAL,
		wxID_SPNCTRLGEM2GENERAL,
		wxID_SPLITTERGEM2NEXTSHOTGENERAL,
		wxID_TXTNEXTSHOTGENERAL,
		wxID_SPNCTRLNEXTSHOTGENERAL,
		wxID_SPLITTERNEXTSHOTENEMYTIMEGENERAL,
		wxID_TXTENEMYTIMEGENERAL,
		wxID_TXTCTRLENEMYTIMEGENERAL,
		wxID_SPLITTERENEMYPCTIMEGENERAL,
		wxID_TXTPCTIMEGENERAL,
		wxID_TXTCTRLPCTIMEGENERAL,
		wxID_WPPAGE2PANEL,
		wxID_VSBPLAYER,
		wxID_TXTSPEEDPLAYER,
		wxID_SPNCTRLDSPEEDPLAYER,
		wxID_SPLITTERSPEEDANISPEEDPLAYER,
		wxID_TXTANISPEEDPLAYER,
		wxID_SPNCTRLANISPEEDPLAYER,
		wxID_SPLITTERANISPEEDGFXPLAYER,
		wxID_TXTGFXPLAYER,
		wxID_TXTCTRLGFXPLAYER,
		wxID_SPLITTERGFXTYPEPLAYER,
		wxID_TXTSHOTTYPEPLAYER,
		wxID_SPNCTRLSHOTTYPEPLAYER,
		wxID_SPLITTERTYPESPEEDKOEFPLAYER,
		wxID_TXTSHOTTYPEKOEFPLAYER,
		wxID_SPNCTRLDSHOTSPEEDKOEFPLAYER,
		wxID_SPLITTERSPEEDKOEFRATEPLAYER,
		wxID_TXTSHOTRATEPLAYER,
		wxID_TXTCTRLSHOTRATEPLAYER,
		wxID_SPLITTERRATERETURNPLAYER,
		wxID_TXTSHOTRETURNPLAYER,
		wxID_SPNCTRLSHOTRETURNPLAYER,
		wxID_SPLITTERRETURNDESTRUCTPLAYER,
		wxID_TXTDESCTRUCTPLAYER,
		wxID_SPNCTRLDESTRUCTPLAYER,
		wxID_SPLITTERDESTRUCMOVEPLAYER,
		wxID_TXTMOVESTYLEPLAYER,
		wxID_SPNCTRLMOVESTYLEPLAYER,
		wxID_SPLITTERMOVEGFXPLAYER,
		wxID_TXTGFXDISTPLAYER,
		wxID_SPNCTRLGFXDISTPLAYER,
		wxID_SPLITTERGFXCOLLISIONPLAYER,
		wxID_TXTCOLLISIONPLAYER,
		wxID_TXTCTRLCOLLISIONPLAYER,
		wxID_WPPAGE3PANEL,
		wxID_VSBENTITES,
		wxID_TXTENTITESELECT,
		wxID_CHCENTITESELECT,
		wxID_SPLITTERENTITESELECTSPEED,
		wxID_TXTSPEEDENTITE,
		wxID_SPNCTRLDSPEEDENTITE,
		wxID_SPLITTERSPEEDANISPEEDENTITE,
		wxID_TXTANISPEEDENTITE,
		wxID_SPNCTRLANISPEEDENTITE,
		wxID_SPLITTERANISPEEDGFXENTITE,
		wxID_TXTGFXENTITE,
		wxID_TXTCTRLGFXENTITE,
		wxID_SPLITTERGFXTYPEENTITE,
		wxID_TXTSHOTTYPEENTITE,
		wxID_SPNCTRLSHOTTYPEENTITE,
		wxID_SPLITTERTYPESPEEDKOEFENTITE,
		wxID_TXTSHOTTYPEKOEFENTITE,
		wxID_SPNCTRLDSHOTSPEEDKOEFENTITE,
		wxID_SPLITTERSPEEDKOEFRATEENTITE,
		wxID_TXTSHOTRATEENTITE,
		wxID_TXTCTRLSHOTRATEENTITE,
		wxID_SPLITTERRATERETURNENTITE,
		wxID_TXTSHOTRETURNENTITE,
		wxID_SPNCTRLSHOTRETURNENTITE,
		wxID_SPLITTERRETURNDESTRUCTENTITE,
		wxID_TXTDESCTRUCTENTITE,
		wxID_SPNCTRLDESTRUCTENTITE,
		wxID_SPLITTERDESTRUCMOVEENTITE,
		wxID_TXTMOVESTYLEENTITE,
		wxID_SPNCTRLMOVESTYLEENTITE,
		wxID_SPLITTERMOVEGFXENTITE,
		wxID_TXTGFXDISTENTITE,
		wxID_SPNCTRLGFXDISTENTITE,
		wxID_SPLITTERGFXCOLLISIONENTITE,
		wxID_TXTCOLLISIONENTITE,
		wxID_TXTCTRLCOLLISIONENTITE,
		wxID_WPPAGE4PANEL,
		wxID_VSBPWRUP,
		wxID_TXTPRWUPSELECT,
		wxID_CHCPOWERUPSELECT,
		wxID_SPLITTERPWRUPSELECTSPEED,
		wxID_TXTSPEEDPWRUP,
		wxID_SPNCTRLDSPEEDPWRUP,
		wxID_SPLITTERSPEEDANISPEEDPWRUP,
		wxID_TXTANISPEEDPWRUP,
		wxID_SPNCTRLANISPEEDPWRUP,
		wxID_SPLITTERANISPEEDGFXPWRUP,
		wxID_TXTGFXPwrUp,
		wxID_TXTCTRLGFXPWRUP,
		wxID_SPLITTERGFXTYPEPWRUP,
		wxID_TXTSHOTTYPEPWRUP,
		wxID_SPNCTRLSHOTTYPEPWRUP,
		wxID_SPLITTERTYPESPEEDKOEFPWRUP,
		wxID_TXTSHOTTYPEKOEFPWRUP,
		wxID_SPNCTRLDSHOTSPEEDKOEFPWRUP,
		wxID_SPLITTERSPEEDKOEFRATEPWRUP,
		wxID_TXTSHOTRATEPWRUP,
		wxID_TXTCTRLSHOTRATEPWRUP,
		wxID_SPLITTERRATERETURNPWRUP,
		wxID_TXTSHOTRETURNPWRUP,
		wxID_SPNCTRLSHOTRETURNPWRUP,
		wxID_SPLITTERRETURNDESTRUCTPWRUP,
		wxID_TXTDESCTRUCTPWRUP,
		wxID_SPNCTRLDESTRUCTPWRUP,
		wxID_SPLITTERDESTRUCMOVEPWRUP,
		wxID_TXTMOVESTYLEPWRUP,
		wxID_SPNCTRLMOVESTYLEPWRUP,
		wxID_SPLITTERMOVEGFXPWRUP,
		wxID_TXTGFXDISTPWRUP,
		wxID_SPNCTRLGFXDISTPWRUP,
		wxID_SPLITTERGFXCOLLISIONPWRUP,
		wxID_TXTCOLLISIONPWRUP,
		wxID_TXTCTRLCOLLISIONPWRUP,
		wxID_SPLITTERPOINTCOLCOLPWRUP,
		wxID_TXTPOINTCOLPWRUP,
		wxID_SPNCTRLPOINTCOLPWRUP,
		wxID_SPLITTERPOINTCOLGFXRNDPWRUP,
		wxID_TXTGFXRNDPWRUP,
		wxID_WPPAGE5PANEL,
		wxID_VSBENEMIES,
		wxID_TXTENEMIESSELECT,
		wxID_CHCENEMIESELECT,
		wxID_SPLITTERENEIESSELECTSPEED,
		wxID_TXTSPEEDENEMIES,
		wxID_SPNCTRLDSPEEDENEMIES,
		wxID_SPLITTERSPEEDANISPEEDENEMIES,
		wxID_TXTANISPEEDENEMIES,
		wxID_SPNCTRLANISPEEDENEMIES,
		wxID_SPLITTERANISPEEDTYPEENEMIES,
		wxID_TXTSHOTTYPEENEMIES,
		wxID_SPNCTRLSHOTTYPEENEMIES,
		wxID_SPLITTERTYPESPEEDKOEFENEMIES,
		wxID_TXTSHOTTYPEKOEFENEMIES,
		wxID_SPNCTRLDSHOTSPEEDKOEFENEMIES,
		wxID_SPLITTERSPEEDKOEFRATEENEMIES,
		wxID_TXTSHOTRATEENEMIES,
		wxID_TXTCTRLSHOTRATEENEMIES,
		wxID_SPLITTERRATERETURNENEMIES,
		wxID_TXTSHOTRETURNENEMIES,
		wxID_SPNCTRLSHOTRETURNENEMIES,
		wxID_SPLITTERRETURNDESTRUCTENEMIES,
		wxID_TXTDESCTRUCTENEMIES,
		wxID_SPNCTRLDESTRUCTENEMIES,
		wxID_SPLITTERDESTRUCMINERATEENEMIES,
		wxID_TXTMINERATEENEMIES,
		wxID_TXTCTRLMINERATEENEMIES,
		wxID_SPLITTERMINERATEMOVEENEMIES,
		wxID_TXTMOVESTYLEENEMIES,
		wxID_SPNCTRLMOVESTYLEENEMIES,
		wxID_SPLITTERMOVEGFXENEMIES,
		wxID_TXTMOVEDIRCHANGEENEMIES,
		wxID_TXTCTRLMOVEDIRCHANGEENEMIES,
		wxID_SPLITTERMOVEDIRCHANGESPEEDENEMIES,
		wxID_TXTMOVEDIRCHANGESPEEDENEMIES,
		wxID_TXTCTRLMOVEDIRCHANGESPEEDENEMIES,
		wxID_SPLITTERMOVEDIRCHANGEGFXENEMIES,
		wxID_TXTGFXENEMIES,
		wxID_TXTCTRLGFXENEMIES,
		wxID_SPLITTERGFXDISTENEMIES,
		wxID_TXTGFXDISTENEMIES,
		wxID_SPNCTRLGFXDISTENEMIES,
		wxID_SPLITTERGFXCOLLISIONENEMIES,
		wxID_TXTCOLLISIONENEMIES,
		wxID_TXTCTRLCOLLISIONENEMIES,
		wxID_SPLITTERPOINTCOLCOLENEMIES,
		wxID_TXTPOINTCOLENEMIES,
		wxID_SPNCTRLPOINTCOLENEMIES,
		wxID_SPLITTERPOINTCOLGFXRNDENEMIES,
		wxID_TXTGFXRNDENEMIES,
		wxID_SPNCTRLGFXRNDENEMIES,
		wxID_SPLITTERGFXRNDSCORE,
		wxID_TXTSCOREENEMIES,
		wxID_SPNCTRLSCOREENEMIES,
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
	wxPanel* WP_Page0Panel;
	wxStaticText* Txt_NumEnemies;
	wxSpinCtrl* SpnCtrl_NumEnemies;
	wxStaticLine* SplitterEnemiesEnemy;
	wxStaticText* Txt_Enemies;
	wxSpinCtrl* SpnCtrl_Enemies;
	wxStaticLine* SplitterEnemiesGems;
	wxStaticText* Txt_Gems;
	wxSpinCtrl* SpnCtrl_Gems;
	wxStaticLine* SplitterGemsMines;
	wxStaticText* Txt_Mines;
	wxSpinCtrl* SpnCtrl_Mines;
	wxStaticLine* SplitterMinesTime;
	wxStaticText* Txt_Time;
	wxSpinCtrl* SpnCtrl_Time;
	wxPanel* WP_Page1Panel;
	wxStaticText* Txt_StartLivesGeneral;
	wxSpinCtrl* SpnCtrl_StartLivesGeneral;
	wxStaticLine* SplitterStartLivesMines;
	wxStaticText* Txt_StartMinesGeneral;
	wxSpinCtrl* SpnCtrl_StartMinesGeneral;
	wxStaticLine* SplitterStartMinesGFXGeneral;
	wxStaticText* Txt_GFXGeneral;
	wxTextCtrl* TxtCtrl_GFXGeneral;
	wxStaticLine* SplitterGFXObjectsGeneral;
	wxStaticText* Txt_ObjectsGeneral;
	wxSpinCtrl* SpnCtrl_ObjectsGeneral;
	wxStaticLine* SplitterObjectsPlayerGeneral;
	wxStaticText* Txt_PlayerGeneral;
	wxSpinCtrl* SpnCtrl_PlayerGeneral;
	wxStaticLine* SplitterPlayerGemGeneral;
	wxStaticText* Txt_GemGeneral;
	wxSpinCtrl* SpnCtrl_GemGeneral;
	wxStaticLine* SplitterGemMineGeneral;
	wxStaticText* Txt_MineGeneral;
	wxSpinCtrl* SpnCtrl_MineGeneral;
	wxStaticLine* SplitterMineEmineGeneral;
	wxStaticText* Txt_EmineGeneral;
	wxSpinCtrl* SpnCtrl_EmineGeneral;
	wxStaticLine* SplitterEmineSmartMineGeneral;
	wxStaticText* Txt_SmartMineGeneral;
	wxSpinCtrl* SpnCtrl_SmartMineGeneral;
	wxStaticLine* SplitterEmineRndSmartMineGeneral;
	wxStaticText* Txt_RndSmartMineGeneral;
	wxSpinCtrl* SpnCtrl_RndSmartMineGeneral;
	wxStaticLine* SplitterRndSmartMinePCGeneral;
	wxStaticText* Txt_PCGeneral;
	wxSpinCtrl* SpnCtrl_PCGeneral;
	wxStaticLine* SplitterPCLive;
	wxStaticText* Txt_PCLive;
	wxTextCtrl* TxtCtrl_PCLive;
	wxStaticLine* SplitterPCLiveExplosionGeneral;
	wxStaticText* Txt_ExplosionGeneral;
	wxSpinCtrl* SpnCtrl_ExplosionGeneral;
	wxStaticLine* SplitterExplosionShotGeneral;
	wxStaticText* Txt_ShotGeneral;
	wxSpinCtrl* SpnCtrl_ShotGeneral;
	wxStaticLine* SplitterShotEnemyShotGeneral;
	wxStaticText* Txt_EnemyShotGeneral;
	wxSpinCtrl* SpnCtrl_EnemyShotGeneral;
	wxStaticLine* SplitterEnemyShotNextLiveGeneral;
	wxStaticText* Txt_NextLiveGeneral;
	wxSpinCtrl* SpnCtrl_NextLiveGeneral;
	wxStaticLine* SplitterNextLiveBonusGeneral;
	wxStaticText* Txt_BonusGeneral;
	wxSpinCtrl* SpnCtrl_BonusGeneral;
	wxStaticLine* SplitterBonusGem1General;
	wxStaticText* Txt_Gem1General;
	wxSpinCtrl* SpnCtrl_Gem1General;
	wxStaticLine* SplitterGem12General;
	wxStaticText* Txt_Gem2General;
	wxSpinCtrl* SpnCtrl_Gem2General;
	wxStaticLine* SplitterGem2NextShotGeneral;
	wxStaticText* Txt_NextShotGeneral;
	wxSpinCtrl* SpnCtrl_NextShotGeneral;
	wxStaticLine* SplitterNextShotEnemyTimeGeneral;
	wxStaticText* Txt_EnemyTimeGeneral;
	wxTextCtrl* TxtCTRL_EnemyTimeGeneral;
	wxStaticLine* SplitterEnemyPCTimeGeneral;
	wxStaticText* Txt_PCTimeGeneral;
	wxTextCtrl* TxtCtrl_PCTimeGeneral;
	wxPanel* WP_Page2Panel;
	wxStaticText* Txt_SpeedPlayer;
	wxSpinCtrlDouble* SpnCtrlD_SpeedPlayer;
	wxStaticLine* SplitterSpeedAniSpeedPlayer;
	wxStaticText* Txt_AniSpeedPlayer;
	wxSpinCtrl* SpnCtrl_AniSpeedPlayer;
	wxStaticLine* SplitterAniSpeedGFXPlayer;
	wxStaticText* Txt_GFXPlayer;
	wxTextCtrl* TxtCtrl_GFXPlayer;
	wxStaticLine* SplitterGFXTypePlayer;
	wxStaticText* Txt_ShotTypePlayer;
	wxSpinCtrl* SpnCtrl_ShotTypePlayer;
	wxStaticLine* SplitterTypeSpeedKoefPlayer;
	wxStaticText* Txt_ShotTypeKoefPlayer;
	wxSpinCtrlDouble* SpnCtrlD_ShotSpeedKoefPlayer;
	wxStaticLine* SplitterSpeedKoefRatePlayer;
	wxStaticText* Txt_ShotRatePlayer;
	wxTextCtrl* TxtCtrl_ShotRatePlayer;
	wxStaticLine* SplitterRateReturnPlayer;
	wxStaticText* Txt_ShotReturnPlayer;
	wxSpinCtrl* SpnCtrl_ShotReturnPlayer;
	wxStaticLine* SplitterReturnDestructPlayer;
	wxStaticText* Txt_DestructPlayer;
	wxSpinCtrl* SpnCtrl_DesctructPlayer;
	wxStaticLine* SplitterDestrucMovePlayer;
	wxStaticText* Txt_MoveStylePlayer;
	wxSpinCtrl* SpnCtrl_MoveStalyPlayer;
	wxStaticLine* SplitterMoveGFXPlayer;
	wxStaticText* Txt_GFXDistPlayer;
	wxSpinCtrl* SpnCtrl_GFXDistPlayer;
	wxStaticLine* SplitterGFXCollisionPlayer;
	wxStaticText* Txt_CollisionPlayer;
	wxTextCtrl* TxtCtrl_CollisionPlayer;
	wxPanel* WP_Page3Panel;
	wxStaticText* Txt_EntiteSelectEntite;
	wxChoice* ChC_EntiteSelect;
	wxStaticLine* SplitterEntiteSelectSpeed;
	wxStaticText* Txt_SpeedEntite;
	wxSpinCtrlDouble* SpnCtrlD_SpeedEntite;
	wxStaticLine* SplitterSpeedAniSpeedEntite;
	wxStaticText* Txt_AniSpeedEntite;
	wxSpinCtrl* SpnCtrl_AniSpeedEntite;
	wxStaticLine* SplitterAniSpeedGFXEntite;
	wxStaticText* Txt_GFXEntite;
	wxTextCtrl* TxtCtrl_GFXEntite;
	wxStaticLine* SplitterGFXTypeEntite;
	wxStaticText* Txt_ShotTypeEntite;
	wxSpinCtrl* SpnCtrl_ShotTypeEntite;
	wxStaticLine* SplitterTypeSpeedKoefEntite;
	wxStaticText* Txt_ShotTypeKoefEntite;
	wxSpinCtrlDouble* SpnCtrlD_ShotSpeedKoefEntite;
	wxStaticLine* SplitterSpeedKoefRateEntite;
	wxStaticText* Txt_ShotRateEntite;
	wxTextCtrl* TxtCtrl_ShotRateEntite;
	wxStaticLine* SplitterRateReturnEntite;
	wxStaticText* Txt_ShotReturnEntite;
	wxSpinCtrl* SpnCtrl_ShotReturnEntite;
	wxStaticLine* SplitterReturnDestructEntite;
	wxStaticText* Txt_DestructEntite;
	wxSpinCtrl* SpnCtrl_DesctructEntite;
	wxStaticLine* SplitterDestrucMoveEntite;
	wxStaticText* Txt_MoveStyleEntite;
	wxSpinCtrl* SpnCtrl_MoveStalyEntite;
	wxStaticLine* SplitterMoveGFXEntite;
	wxStaticText* Txt_GFXDistEntite;
	wxSpinCtrl* SpnCtrl_GFXDistEntite;
	wxStaticLine* SplitterGFXPointCollisionEntite;
	wxStaticText* Txt_CollisionEntite;
	wxTextCtrl* TxtCtrl_CollisionEntite;
	wxPanel* WP_Page4Panel;
	wxStaticText* Txt_PrwUpSelect;
	wxChoice* ChC_PowerUpSelect;
	wxStaticLine* SplitterPrwUpSelectSpeed;
	wxStaticText* Txt_SpeedPwrUp;
	wxSpinCtrlDouble* SpnCtrlD_SpeedPwrUp;
	wxStaticLine* SplitterSpeedAniSpeedPwrUp;
	wxStaticText* Txt_AniSpeedPwrUp;
	wxSpinCtrl* SpnCtrl_AniSpeedPwrUp;
	wxStaticLine* SplitterAniSpeedGFXPwrUp;
	wxStaticText* Txt_GFXPwrUp;
	wxTextCtrl* TxtCtrl_GFXPwrUp;
	wxStaticLine* SplitterGFXTypePwrUp;
	wxStaticText* Txt_ShotTypePwrUp;
	wxSpinCtrl* SpnCtrl_ShotTypePwrUp;
	wxStaticLine* SplitterTypeSpeedKoefPwrUp;
	wxStaticText* Txt_ShotTypeKoefPwrUp;
	wxSpinCtrlDouble* SpnCtrlD_ShotSpeedKoefPwrUp;
	wxStaticLine* SplitterSpeedKoefRatePwrUp;
	wxStaticText* Txt_ShotRatePwrUp;
	wxTextCtrl* TxtCtrl_ShotRatePwrUp;
	wxStaticLine* SplitterRateReturnPwrUp;
	wxStaticText* Txt_ShotReturnPwrUp;
	wxSpinCtrl* SpnCtrl_ShotReturnPwrUp;
	wxStaticLine* SplitterReturnDestructPwrUp;
	wxStaticText* Txt_DestructPwrUp;
	wxSpinCtrl* SpnCtrl_DesctructPwrUp;
	wxStaticLine* SplitterDestrucMovePwrUp;
	wxStaticText* Txt_MoveStylePwrUp;
	wxSpinCtrl* SpnCtrl_MoveStalyPwrUp;
	wxStaticLine* SplitterMoveGFXPwrUp;
	wxStaticText* Txt_GFXDistPwrUp;
	wxSpinCtrl* SpnCtrl_GFXDistPwrUp;
	wxStaticLine* SplitterGFXCollisionPwrUp;
	wxStaticText* Txt_CollisionPwrUp;
	wxTextCtrl* TxtCtrl_CollisionPwrUp;
	wxStaticLine* SplitterPointColColPwrUp;
	wxStaticText* Txt_PointColPwrUp;
	wxSpinCtrl* SpnCtrl_PointColPwrUp;
	wxStaticLine* SplitterPointColGFXRndPwrUp;
	wxStaticText* Txt_GFXRndPwrUp;
	wxSpinCtrl* SpnCtrl_GFXRndPwrUp;
	wxPanel* WP_Page5Panel;
	wxStaticText* Txt_EnemiesSelect;
	wxChoice* ChC_EnemieSelect;
	wxStaticLine* SplitterEnemiesSelectSpeed;
	wxStaticText* Txt_SpeedEnemies;
	wxSpinCtrlDouble* SpnCtrlD_SpeedEnemies;
	wxStaticLine* SplitterSpeedAniSpeedEnemies;
	wxStaticText* Txt_AniSpeedEnemies;
	wxSpinCtrl* SpnCtrl_AniSpeedEnemies;
	wxStaticLine* SplitterAniSpeedTypeEnemies;
	wxStaticText* Txt_ShotTypeEnemies;
	wxSpinCtrl* SpnCtrl_ShotTypeEnemies;
	wxStaticLine* SplitterTypeSpeedKoefEnemies;
	wxStaticText* Txt_ShotTypeKoefEnemies;
	wxSpinCtrlDouble* SpnCtrlD_ShotSpeedKoefEnemies;
	wxStaticLine* SplitterSpeedKoefRateEnemies;
	wxStaticText* Txt_ShotRateEnemies;
	wxTextCtrl* TxtCtrl_ShotRateEnemies;
	wxStaticLine* SplitterRateReturnEnemies;
	wxStaticText* Txt_ShotReturnEnemies;
	wxSpinCtrl* SpnCtrl_ShotReturnEnemies;
	wxStaticLine* SplitterReturnDestructEnemies;
	wxStaticText* Txt_DestructEnemies;
	wxSpinCtrl* SpnCtrl_DesctructEnemies;
	wxStaticLine* SplitterDestrucMineRateEnemies;
	wxStaticText* Txt_MineRateEnemies;
	wxTextCtrl* TxtCtrl_MineRateEnemies;
	wxStaticLine* SplitterMineRateMoveEnemies;
	wxStaticText* Txt_MoveStyleEnemies;
	wxSpinCtrl* SpnCtrl_MoveStalyEnemies;
	wxStaticLine* SplitterMoveGFXEnemies;
	wxStaticText* Txt_MoveDirChangeEnemies;
	wxTextCtrl* TxtCtrl_MoveDirChangeEnemies;
	wxStaticLine* SplitterMoveDirChangeSpeedEnemies;
	wxStaticText* Txt_MoveDirChangeSpeedEnemies;
	wxTextCtrl* TxtCtrl_MoveDirChangeSpeedEnemies;
	wxStaticLine* SplitterMoveDirChangeGFXEnemies;
	wxStaticText* Txt_GFXEnemies;
	wxTextCtrl* TxtCtrl_GFXEnemies;
	wxStaticLine* SplitterGfxDistEnemies;
	wxStaticText* Txt_GFXDistEnemies;
	wxSpinCtrl* SpnCtrl_GFXDistEnemies;
	wxStaticLine* SplitterGFXCollisionEnemies;
	wxStaticText* Txt_CollisionEnemies;
	wxTextCtrl* TxtCtrl_CollisionEnemies;
	wxStaticLine* SplitterPointColColEnemies;
	wxStaticText* Txt_PointColEnemies;
	wxSpinCtrl* SpnCtrl_PointColEnemies;
	wxStaticLine* SplitterPointColGFXRndEnemies;
	wxStaticText* Txt_GFXRndEnemies;
	wxSpinCtrl* SpnCtrl_GFXRndEnemies;
	wxStaticLine* SplitterGfxRndScore;
	wxStaticText* Txt_ScoreEnemies;
	wxSpinCtrl* SpnCtrl_ScoreEnemies;
	wxPropertyGrid* PG_FilesAndProperties;
	wxButton* Btn_BackToRom;

	P_MiniGameXQuestPanel(wxWindow* parent, wxWindowID id = wxID_PMINIGAMEXQUESTPANEL, const wxPoint& pos = wxDefaultPosition, const wxSize& size = wxSize(-1, -1), long style = wxTAB_TRAVERSAL, const wxString& name = wxEmptyString);

	~P_MiniGameXQuestPanel();

};
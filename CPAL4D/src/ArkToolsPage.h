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
#include <wx/statbmp.h>
#include <wx/simplebook.h>
#include <wx/propgrid/propgrid.h>
#include <wx/propgrid/advprops.h>

///////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
/// Class P_MiniGameArkPanel
///////////////////////////////////////////////////////////////////////////////
class P_MiniGameArkPanel : public wxPanel
{
private:

protected:
	enum
	{
		wxID_PMINIGAMEARKPANEL = 3150,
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
		wxID_SPLITTERLEVELLIVES,
		wxID_TXTSTARTLIVESTITLE,
		wxID_SPNCTRLSTARTLIVES,
		wxID_SPLITTERLIVESMEDALS,
		wxID_CHCBRICKGFX,
		wxID_SPLITTERBRICKGAMEGFX,
		wxID_TXTGAMEGFX,
		wxID_CHCGAMEGFX,
		wxID_SPLITTERBRICKMEDALS,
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
		wxID_TXTLAYERTYPETITLE,
		wxID_CHCLAYERTYPE,
		wxID_SPLITTERINILAYER,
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
		wxID_SPLITTERMAINBRICKS,
		wxID_TXTSHOWBRICKS,
		wxID_CHBSHOWBRICKS,
		wxID_SPLITTERBRICKSGRID,
		wxID_TXTGRIDTITLE,
		wxID_CHBGRID,
		wxID_VSBTOOLSPANELSIZER,
		wxID_SBPAGESBOOK,
		wxID_WPPAGE1PANEL,
		wxID_VSBCELLPROPERTIESSIZER,
		wxID_TXTPAINTTITLE,
		wxID_WPPAGE2PANEL,
		wxID_TXTBRICKSELECT,
		wxID_CHCBRICKSELECT,
		wxID_SPLITTERBRICKICON,
		wxID_BMPBRICKPREVIEW,
		wxID_SPLITTERBRICKOPTIONS,
		wxID_TXTBRICKFRAMENR,
		wxID_SPNCTRLBRICKFRAMENR,
		wxID_SPLITTERBRICKFRAMENRFRAME,
		wxID_TXTBRICK1STFRAME,
		wxID_SPNCTRLBRICK1STFRAME,
		wxID_SPLITTERBRICK1STFRAMENUMFRAME,
		wxID_TXTBRICKNUMFRAME,
		wxID_SPNCTRLBRICKNUMFRAME,
		wxID_SPLITTERBRICKNUMFRAMESIZE,
		wxID_TXTBRICKXSIZE,
		wxID_SPNCTRLBRICKXSIZE,
		wxID_SPLITTERBRICKXYSIZE,
		wxID_TXTBRICKYSIZE,
		wxID_SPNCTRLBRICKYSIZE,
		wxID_SPLITTERBRICKXYSIZETYPE,
		wxID_TXTBRICKTYPE,
		wxID_SPLITTERBRICKTYPEDATA,
		wxID_TXTBRICKDATA,
		wxID_SPNCTRLBRICKDATA,
		wxID_SPLITTERBRICKDATASCORE,
		wxID_TXTBRICKSCORE,
		wxID_SPNCTRLBRICKSCORE,
		wxID_WPPAGE3PANEL,
		wxID_TXTBALLSTARTSPEED,
		wxID_SPNCTRLBALLSTARTPSEED,
		wxID_SPLITTERBALLSTARTMAXSPEED,
		wxID_TXTBALLMAXSPEED,
		wxID_SPNCTRLDBALLMAXSPEED,
		wxID_SPLITTERBALLMAXSPEEDADD,
		wxID_TXTBALLSPEEDADD,
		wxID_SPNCTRLBALLSPEEDADD,
		wxID_SPLITTERBALLSPEEDADDSHIPSPEED,
		wxID_TXTSHIPSPEED,
		wxID_SPNCTRLSHIPSPEED,
		wxID_SPLITTERSHIPSPEEDANHGLE,
		wxID_TXTANGLESHIP,
		wxID_SPNCTRLANGLESHIP,
		wxID_SPLITTERANGLESHIPBRICK,
		wxID_TXTANGLEBRICK,
		wxID_SPNCTRLANGLEBRUCK,
		wxID_TXTBONUSSPEED,
		wxID_SPNCTRLBONUSSPEED,
		wxID_SPLITTERBONUSSPEEDRND,
		wxID_TXTBONUSRND,
		wxID_SPNCTRLBONUSRND,
		wxID_SPLITTERBONUSRNDTYPE,
		wxID_TXTBONUSSELECT,
		wxID_CHCBONUSSELECT,
		wxID_SPLITTERBONUSSELECTBMP,
		wxID_BMPBONUS,
		wxID_SPLITTERBONUSTYPEFILE,
		wxID_TXTBONUSFILE,
		wxID_SPNCTRLBONUSFILE,
		wxID_SPLITTERBONUSFILE1STFRAME,
		wxID_TXTBONUS1STFRAME,
		wxID_SPNCTRLBONUS1STFRAME,
		wxID_SPLITTERBONUS1STFRAMEFRAMES,
		wxID_TXTBONUSFRAMES,
		wxID_SPNCTRLBONUSFRAMES,
		wxID_SPLITTERBONUSFRAMEBONUSRND,
		wxID_TXTBONUSRNDSPAWN,
		wxID_SPNCTRLBONUSRNDSPAWN,
		wxID_SPLITTERBONUSSPAWNRNDBONUSTYPE,
		wxID_TXTBONUSTYPE,
		wxID_SPNCTRLBONUSTYPE,
		wxID_SPLITTERBONUSTYPEDATA,
		wxID_TXTBONUSDATA,
		wxID_SPNCTRLBONUSDATA,
		wxID_SPLITTERBONUSDATANUMS,
		wxID_TXTBONUSNUMSBONUS,
		wxID_SPLITTERBONUSNUMBALLBONUS,
		wxID_TXTBONUSBALL,
		wxID_SPNCTRLBONUSBALL,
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
	wxStaticLine* SplitterLevelLives;
	wxStaticText* Txt_StartLivesTitle;
	wxSpinCtrl* SpnCtrl_StartLives;
	wxStaticLine* SplitterLivesMedals;
	wxStaticText* Txt_GFXBricks;
	wxChoice* ChC_BrickGFX;
	wxStaticLine* SplitterBrickGameGFX;
	wxStaticText* Txt_GameGFX;
	wxChoice* ChC_GameGFX;
	wxStaticLine* SplitterBrickMedals;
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
	wxStaticLine* SplitterIniLayer;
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
	wxStaticLine* SplitterMainBricks;
	wxStaticText* Txt_ShowBricks;
	wxCheckBox* ChB_ShowBricks;
	wxStaticLine* SplitterBricksGrid;
	wxStaticText* Txt_GridTitle;
	wxCheckBox* ChB_Grid;
	wxSimplebook* SB_PagesBook;
	wxPanel* WP_Page1Panel;
	wxStaticText* Txt_PaintTitle;
	wxPanel* WP_Page2Panel;
	wxStaticText* Txt_BrickSelect;
	wxChoice* ChC_BrickSelect;
	wxStaticLine* SplitterBrickIcon;
	wxStaticBitmap* Bmp_BrickPreview;
	wxStaticLine* SplitterBrickOptions;
	wxStaticText* Txt_BrickFrameNr;
	wxSpinCtrl* SpnCtrl_BrickFrameNr;
	wxStaticLine* SplitterBrickFrameNrFrame;
	wxStaticText* Txt_Brick1sFrame;
	wxSpinCtrl* SpnCtrl_Brick1stFrame;
	wxStaticLine* SplitterBrick1stFrameNumFrame;
	wxStaticText* Txt_BrickNumFrame;
	wxSpinCtrl* SpnCtrl_BrickNumFrame;
	wxStaticLine* SplitterBrickNumFrameSize;
	wxStaticText* Txt_BrickXSize;
	wxSpinCtrl* SpnCtrl_BrickXSize;
	wxStaticLine* SplitterBrickXYSize;
	wxStaticText* Txt_BrickYSize;
	wxSpinCtrl* SpnCtrl_BrickYSize;
	wxStaticLine* SplitterBrickXYSizeType;
	wxStaticText* Txt_BrickType;
	wxChoice* ChC_BrickType;
	wxStaticLine* SplitterBrickTypeData;
	wxStaticText* Txt_BrickData;
	wxSpinCtrl* SpnCtrl_BrickData;
	wxStaticLine* SplitterBrickDataScore;
	wxStaticText* Txt_BrickScore;
	wxSpinCtrl* SpnCtrl_BrickScore;
	wxPanel* WP_Page3Panel;
	wxStaticText* Txt_BallStartSpeed;
	wxSpinCtrlDouble* SpnCtrlD_BallStartSpeed;
	wxStaticLine* SplitterBallStartMaxSpeed;
	wxStaticText* Txt_BallMaxSpeed;
	wxSpinCtrlDouble* SpnCtrlD_BallMaxSpeed;
	wxStaticLine* SplitterBallMaxSpeedAdd;
	wxStaticText* Txt_BallSpeedAdd;
	wxSpinCtrlDouble* SpnCtrlD_BallSpeedAdd;
	wxStaticLine* SplitterBallSpeedAddShipSpeed;
	wxStaticText* Txt_ShipSpeed;
	wxSpinCtrl* SpnCtrl_ShipSpeed;
	wxStaticLine* SplitterShipSpeedAngle;
	wxStaticText* Txt_AngleShip;
	wxSpinCtrl* SpnCtrl_AngleShip;
	wxStaticLine* SplitterAngleShipBrick;
	wxStaticText* Txt_AngleBrick;
	wxSpinCtrl* SpnCtrl_AngleBrick;
	wxPanel* WP_Page4Panel;
	wxStaticText* Txt_BonusSpeed;
	wxSpinCtrl* SpnCtrl_BonusSpeed;
	wxStaticLine* SplitterBonusSpeedRnd;
	wxStaticText* Txt_BonusRnd;
	wxSpinCtrl* SpnCtrl_BonusRnd;
	wxStaticLine* SplitterBonusRndType;
	wxStaticText* Txt_BonusSelect;
	wxChoice* ChC_BonusSelect;
	wxStaticLine* SplitterBonusSelectBmp;
	wxStaticBitmap* Bmp_Bonus;
	wxStaticLine* SplitterBonusTypeFile;
	wxStaticText* Txt_BonusFile;
	wxSpinCtrl* SpnCtrl_BonusFile;
	wxStaticLine* SplitterBonusFile1stFrame;
	wxStaticText* Txt_Bonus1stFrame;
	wxSpinCtrl* SpnCtrl_Bonus1stFrame;
	wxStaticLine* SplitterBonus1stFrameFrames;
	wxStaticText* Txt_BonusFrames;
	wxSpinCtrl* SpnCtrl_BonusFrames;
	wxStaticLine* SplitterBonusFramesBonusRnd;
	wxStaticText* Txt_BonusRndSpawn;
	wxSpinCtrl* SpnCtrl_BonusRndSpawn;
	wxStaticLine* SplitterBonusSpawnRndBonusType;
	wxStaticText* Txt_BonusType;
	wxSpinCtrl* SpnCtrl_BonusType;
	wxStaticLine* SplitterBonusTypeData;
	wxStaticText* Txt_BonusData;
	wxSpinCtrl* SpnCtrl_BonusData;
	wxStaticLine* SplitterBonusDataNums;
	wxStaticText* Txt_BonusNumsBonus;
	wxSpinCtrl* SpnCtrl_BonusNumsBonus;
	wxStaticLine* SplitterBonusNumBallBonus;
	wxStaticText* Txt_BonusBall;
	wxSpinCtrl* SpnCtrl_BonusBall;
	wxPropertyGrid* PG_FilesAndProperties;
	wxButton* Btn_BackToRom;

	P_MiniGameArkPanel(wxWindow* parent, wxWindowID id = wxID_PMINIGAMEARKPANEL, const wxPoint& pos = wxDefaultPosition, const wxSize& size = wxSize(-1, -1), long style = wxTAB_TRAVERSAL, const wxString& name = wxEmptyString);

	~P_MiniGameArkPanel();

};
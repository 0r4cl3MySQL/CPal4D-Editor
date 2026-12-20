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
#include <wx/textctrl.h>
#include <wx/statbox.h>
#include <wx/checkbox.h>
#include <wx/panel.h>
#include <wx/simplebook.h>
#include <wx/propgrid/propgrid.h>
#include <wx/propgrid/advprops.h>

///////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
/// Class P_MiniGameQuixyPanel
///////////////////////////////////////////////////////////////////////////////
class P_MiniGameQuixyPanel : public wxPanel
{
private:

protected:
	enum
	{
		wxID_PMINIGAMEQUIXYPANEL = 5000,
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
		wxID_TXTHIGHSCORE,
		wxID_SPNCTRLHIGHSCORE,
		wxID_SPLITTERHISCORETXF,
		wxID_TXTTEXTTXF,
		wxID_TXTCTRLLEVELTEXT,
		wxID_SPLITTERTEXTCHANGE,
		wxID_CHCCHANGETEXT,
		wxID_BTNCHANGETEXT,
		wxID_SPLITTERTXFMEDALS,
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
		wxID_TXTBRUSHSIZETITLE,
		wxID_SPNCTRLXSIZEBRUSH,
		wxID_SPLITTERXYBRUSHSIZE,
		wxID_SPNCTRLYSIZEBRUSH,
		wxID_TXTMAINLAYERTITLE,
		wxID_CHBMAINLAYER,
		wxID_SPLITTERMAINONTOPLAYER,
		wxID_TXTONTSHOWBLOCKS,
		wxID_CHBSHOWBLOCKS,
		wxID_VSBTOOLSPANELSIZER,
		wxID_SBTOOLSNOTEBOOK,
		wxID_WPPAGE1PANEL,
		wxID_VSBBLOCKSSIZER,
		wxID_TXTBLOCKSELECT,
		wxID_CHCBLOCKSELECT,
		wxID_SPLITTERBLOCKSELECTPOS,
		wxID_TXTBLOCKXPOS,
		wxID_SPNCTRLBLOCKXPOS,
		wxID_SPLITTERXYPOS,
		wxID_TXTBLOCKYPOS,
		wxID_SPNCTRLBLOCKYPOS,
		wxID_SPNCTRLBLOCKSPOSSIZE,
		wxID_TXTBLOCKWIDTH,
		wxID_SPNCTRLBLOCKWIDTH,
		wxID_SPLITTERXYSIZE,
		wxID_TXTBLOCKHEIGHT,
		wxID_SPNCTRLBLOCKHEIGHT,
		wxID_SPLITTERSIZEBOUND,
		wxID_TXTBLOCKBOUND,
		wxID_SPNCTRLBLOCKBOUND,
		wxID_SPLITTERBOUNDCONTROLS,
		wxID_BTNADDBLOCK,
		wxID_SPLITTERADDREMOVEBLOCK,
		wxID_BTNREMOVEBLOCK,
		wxID_WPPAGE2PANEL,
		wxID_VSBTARGET,
		wxID_TXTTOFILL,
		wxID_SPNCTRLTOFILL,
		wxID_SPLITTERETOFILLBACK,
		wxID_TXTBACKFRAME,
		wxID_SPNCTRLBACKFRAME,
		wxID_WPPAGE3PANEL,
		wxID_VSBPATHSSIZER,
		wxID_VSBCREAT1,
		wxID_TXTCRREAT1START,
		wxID_SPNCTRLCREAT1START,
		wxID_SPLITTERCREAT1STARTMAX,
		wxID_TXTCREAT1MAX,
		wxID_SPNCTRLCREAT1MAX,
		wxID_SPLITTERCREAT1MAXDELAY,
		wxID_TXTCREAT1DELAY,
		wxID_SPNCTRLCREAT1DELAY,
		wxID_SPLITTERCREAT1DELAYSPEED,
		wxID_TXTCREAT1SPEED,
		wxID_SPNCTRLCREAT1SPEED,
		wxID_SPLITTERCREAT1SPEEDADD,
		wxID_SPNCTRLCREAT1SPEEDADD,
		wxID_SPLITTERCREAT1SPEEDADDMAX,
		wxID_TXTCREAT1MAXSPEED,
		wxID_SPNCTRLCREAT1MAXSPEED,
		wxID_SPLITTERCREAT1MAXFREQ,
		wxID_TXTCREAT1SPEEDFREQ,
		wxID_SPNCTRLCREAT1SPEEDFREQ,
		wxID_SPLITTERCREAT1FREQSIZE,
		wxID_TXTCREAT1SIZEDELAY,
		wxID_SPNCTRLCREAT1SIZEDELAY,
		wxID_VSBCREAT2,
		wxID_TXTCREAT2START,
		wxID_SPNCTRLCREAT2START,
		wxID_SPLITTERC2MAXSTART,
		wxID_TXTCREAT2MAX,
		wxID_SPNCTRLCREAT2MAX,
		wxID_SPLITTERC2MAXDELAY,
		wxID_TXTCREAT2DELAY,
		wxID_SPNCTRLCREAT2DELAY,
		wxID_SPLITTER2DELAYSPEED,
		wxID_TXTCREAT2SPEED,
		wxID_SPNCTRLCREAT2SPEED,
		wxID_WPPAGE4PANEL,
		wxID_TXTBONUSSTART,
		wxID_SPNCTRLBONUSSTART,
		wxID_SPLITTERBONUSSTARTMAX,
		wxID_TXTBONUSMAX,
		wxID_SPNCTRLBONUSMAX,
		wxID_SPLITTERBONUSMAXDELAY,
		wxID_TXTBONUSDELAY,
		wxID_SPNCTRLBONUSDELAY,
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
	wxStaticText* Txt_HighScore;
	wxSpinCtrl* SpnCtrl_HighScore;
	wxStaticLine* SplitteHiScoreTxf;
	wxStaticText* Txt_TextTXF;
	wxTextCtrl* TxtCtrl_LevelText;
	wxStaticLine* SplitterTextChange;
	wxChoice* ChC_ChangeText;
	wxButton* Btn_ChangeText;
	wxStaticLine* SplitterTxfMedals;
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
	wxStaticText* Txt_BrushSizeTitle;
	wxSpinCtrl* SpnCtrl_XSizeBrush;
	wxStaticLine* SplitterXYBrushSize;
	wxSpinCtrl* SpnCtrl_YSizeBrush;
	wxStaticText* Txt_MainLayerTitle;
	wxCheckBox* ChB_MainLayer;
	wxStaticLine* SplitterMainOnTopLayer;
	wxStaticText* Txt_ShowBlocks;
	wxCheckBox* ChB_ShowBlocks;
	wxSimplebook* SB_ToolsNotebook;
	wxPanel* WP_Page1Panel;
	wxStaticText* Txt_BlockSelect;
	wxChoice* ChC_BlockSelect;
	wxStaticLine* SplitterBlockSelectPos;
	wxStaticText* Txt_BlockXPos;
	wxSpinCtrl* SpnCtrl_BlockXPos;
	wxStaticLine* SplitterXYPos;
	wxStaticText* Txt_BlockYPos;
	wxSpinCtrl* SpnCtrl_BlockYPos;
	wxStaticLine* SplitterBlocksPosSize;
	wxStaticText* Txt_BlockWidth;
	wxSpinCtrl* SpnCtrl_BlockWidth;
	wxStaticLine* SplitterXYSize;
	wxStaticText* Txt_BlockHeight;
	wxSpinCtrl* SpnCtrl_BlockHeight;
	wxStaticLine* SplitterSizeBound;
	wxStaticText* Txt_BlockBound;
	wxSpinCtrl* SpnCtrl_BlockBound;
	wxStaticLine* SplitterBoundControls;
	wxButton* Btn_AddBlock;
	wxStaticLine* SplitterAddRemoveBlock;
	wxButton* Btn_RemoveBlock;
	wxPanel* WP_Page2Panel;
	wxStaticText* Txt_ToFill;
	wxSpinCtrl* SpnCtrl_ToFill;
	wxStaticLine* SplitterToFillBack;
	wxStaticText* Txt_BackFrame;
	wxSpinCtrl* SpnCtrl_BackFrame;
	wxPanel* WP_Page3Panel;
	wxStaticText* Txt_Creat1Start;
	wxSpinCtrl* SpnCtrl_Creat1Start;
	wxStaticLine* SplitterCreat1StartMax;
	wxStaticText* Txt_Creat1Max;
	wxSpinCtrl* SpnCtrl_Creat1Max;
	wxStaticLine* SplitterCreat1MaxDelay;
	wxStaticText* Txt_Creat1Delay;
	wxSpinCtrl* SpnCtrl_Creat1Delay;
	wxStaticLine* SplitterCreat1DelaySpeed;
	wxStaticText* Txt_Creat1Speed;
	wxSpinCtrl* SpnCtrl_Creat1Speed;
	wxStaticLine* SplitterCreat1SpeedAdd;
	wxStaticText* Txt_Creat1SpeedAdd;
	wxSpinCtrl* SpnCtrl_Creat1SpeedAdd;
	wxStaticLine* SplitterCreat1SpeedAddMax;
	wxStaticText* Txt_Creat1MaxSPeed;
	wxSpinCtrl* SpnCtrl_Creat1MaxSpeed;
	wxStaticLine* SplitterCreat1MaxFreq;
	wxStaticText* Txt_Creat1SpeedFreq;
	wxSpinCtrl* SpnCtrl_Creat1SpeedFreq;
	wxStaticLine* SplitterCreat1FreqSize;
	wxStaticText* Txt_Creat1SizeDelay;
	wxSpinCtrl* SpnCtrl_Creat1SizeDelay;
	wxStaticText* Txt_Creat2Start;
	wxSpinCtrl* SpnCtrl_Creat2Start;
	wxStaticLine* SplitterC2StartMax;
	wxStaticText* Txt_Creat2Max;
	wxSpinCtrl* SpnCtrl_Creat2Max;
	wxStaticLine* SplitterC2MaxDelay;
	wxStaticText* Txt_Creat2Delay;
	wxSpinCtrl* SpnCtrl_Creat2Delay;
	wxStaticLine* SplitterC2DelaySpeed;
	wxStaticText* Txt_Creat2Speed;
	wxSpinCtrl* SpnCtrl_Creat2Speed;
	wxPanel* WP_Page4Panel;
	wxStaticText* Txt_BonusStart;
	wxSpinCtrl* SpnCtrl_BonusStart;
	wxStaticLine* SplitterBonusStartMax;
	wxStaticText* Txt_BonusMax;
	wxSpinCtrl* SpnCtrl_BonusMax;
	wxStaticLine* SplitterBonusMaxDelay;
	wxStaticText* Txt_BonusDelay;
	wxSpinCtrl* SpnCtrl_BonusDelay;
	wxPropertyGrid* PG_FilesAndProperties;
	wxButton* Btn_BackToRom;

	P_MiniGameQuixyPanel(wxWindow* parent, wxWindowID id = wxID_PMINIGAMEQUIXYPANEL, const wxPoint& pos = wxDefaultPosition, const wxSize& size = wxSize(-1, -1), long style = wxTAB_TRAVERSAL, const wxString& name = wxEmptyString);

	~P_MiniGameQuixyPanel();

};
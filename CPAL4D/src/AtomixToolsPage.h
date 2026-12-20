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
#include <wx/textctrl.h>
#include <wx/spinctrl.h>
#include <wx/statbox.h>
#include <wx/checkbox.h>
#include <wx/panel.h>
#include <wx/listctrl.h>
#include <wx/simplebook.h>
#include <wx/propgrid/propgrid.h>
#include <wx/propgrid/advprops.h>

///////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
/// Class P_MiniGameAtomixPanel
///////////////////////////////////////////////////////////////////////////////
class P_MiniGameAtomixPanel : public wxPanel
{
private:

protected:
	enum
	{
		wxID_PMINIGAMEATOMIXPANEL = 3500,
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
		wxID_TXTTARGETMOLECULETEXT,
		wxID_TXTCTRLTARGETMOLECULE,
		wxID_SPLITTERMOLECULETXTLINK,
		wxID_TXTTXFLINKTITLE,
		wxID_SPNCTRLTXFLINK,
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
		wxID_VSBATOMSSIZER,
		wxID_TXTENTITTYPETITLE,
		wxID_CHCENTITTYPE,
		wxID_SPLITTERENTITTYPEENTIT,
		wxID_TXTENTITTITLE,
		wxID_TXTCTRLATOMTEXT,
		wxID_VSBPOSITIONSIZER,
		wxID_TXTXPOSTITLE,
		wxID_SPNCTRLXPOS,
		wxID_SPLITTEREYPOS,
		wxID_TXTYPOSTITLE,
		wxID_SPNCTRLYPOS,
		wxID_BTNDELETEATOM,
		wxID_WPPAGE3PANEL,
		wxID_VSBPATHSSIZER,
		wxID_TXTLINKMODETITLE,
		wxID_CHCLINKMODE,
		wxID_SPLITTERLINKMODELINKS,
		wxID_TXTSOLUTIONMOLECULE,
		wxID_LSTCTRLSOLUTIONLIST,
		wxID_SPLITTERLINKLISTLOCATION,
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
	wxStaticLine* HB_LevelTargetMolecule;
	wxStaticText* Txt_TargetMoleculeText;
	wxTextCtrl* TxtCtrl_TargetMolecule;
	wxStaticLine* SplitterMoleculeTxtLink;
	wxStaticText* Txt_TxfLinkTitle;
	wxSpinCtrl* SpnCtrl_TxfLink;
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
	wxStaticLine* SplitterEntitTypeEntit;
	wxStaticText* Txt_EntitTitle;
	wxTextCtrl* TxtCtrl_AtomText;
	wxStaticText* Txt_XPosTitle;
	wxSpinCtrl* SpnCtrl_XPos;
	wxStaticLine* SplitterXYPos;
	wxStaticText* Txt_YPosTitle;
	wxSpinCtrl* SpnCtrl_YPos;
	wxButton* Btn_DeleteAtom;
	wxPanel* WP_Page3Panel;
	wxStaticText* Txt_LinkModeTitle;
	wxChoice* ChC_LinkMode;
	wxStaticLine* Splitter_LinkModeLinks;
	wxStaticText* Txt_SolutionMolecule;
	wxListCtrl* LstCtrl_SolutionList;
	wxStaticLine* Splitter_LinkListLocation;
	wxButton* Btn_RemoveSolution;
	wxPropertyGrid* PG_FilesAndProperties;
	wxButton* Btn_BackToRom;

	P_MiniGameAtomixPanel(wxWindow* parent, wxWindowID id = wxID_PMINIGAMEATOMIXPANEL, const wxPoint& pos = wxDefaultPosition, const wxSize& size = wxSize(-1, -1), long style = wxTAB_TRAVERSAL, const wxString& name = wxEmptyString);

	~P_MiniGameAtomixPanel();

};
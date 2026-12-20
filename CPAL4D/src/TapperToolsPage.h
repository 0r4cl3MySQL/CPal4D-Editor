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
#include <wx/clrpicker.h>
#include <wx/simplebook.h>
#include <wx/propgrid/propgrid.h>
#include <wx/propgrid/advprops.h>

///////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
/// Class P_MiniGameTapperPanel
///////////////////////////////////////////////////////////////////////////////
class P_MiniGameTapperPanel : public wxPanel
{
private:

protected:
	enum
	{
		wxID_PMINIGAMETAPPERPANEL = 5200,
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
		wxID_VSBLEVELS,
		wxID_TXTLEVELBACKGROUND,
		wxID_CHCLEVELBACKGROUND,
		wxID_SPLITTERLEVELBACKGROUNDTABLES,
		wxID_TXTTABLEORIENT,
		wxID_SPLITTERTABLESNPCTYPE,
		wxID_TXTNPCNUMTYPE,
		wxID_SPNCTRLNPCNUMTYPE,
		wxID_SPLITTERNPCNUMTYPETYPES,
		wxID_TXTNPCTYPES,
		wxID_TXTCTRLNPCTYPES,
		wxID_SPLITTERNPCTYPEMAX,
		wxID_TXTNPCMAX,
		wxID_TXTCTRLNPCMAX,
		wxID_SPLITTERNPCMAXWAIT,
		wxID_TXTNPCWAIT,
		wxID_TXTCTRLNPCWAIT,
		wxID_SPLITTERNPCWAITRND,
		wxID_TXTNPCWAITRND,
		wxID_TXTCTRLNPCWAITRND,
		wxID_WPPAGE2PANEL,
		wxID_VSBNPC,
		wxID_TXTNPCSELECT,
		wxID_CHCNPCSELECT,
		wxID_SPLITTERNPCGFX,
		wxID_TXTNPCGFX,
		wxID_CHCNPCGFX,
		wxID_SPLITTERNPCGFXTINT,
		wxID_TXTNPCTINT,
		wxID_CLRPNPCTINT,
		wxID_SPLITTERNPCTINTSPEED,
		wxID_TXTNPCSPEED,
		wxID_SPNCTRLNPCSPEED,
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
	wxStaticText* Txt_LevelBackground;
	wxChoice* ChC_LevelBackground;
	wxStaticLine* SplitterLevelBackgroundTables;
	wxStaticText* Txt_TableOrient;
	wxTextCtrl* TxtCtrl_TableOrient;
	wxStaticLine* SplitterTablesNpcType;
	wxStaticText* Txt_NpcNumType;
	wxSpinCtrl* SpnCtrl_NpcNumType;
	wxStaticLine* SplitterNpcNumTypeTypes;
	wxStaticText* Txt_NpcTypes;
	wxTextCtrl* TxtCtrl_NpcTypes;
	wxStaticLine* SplitterNpcTypeMax;
	wxStaticText* Txt_NpcMax;
	wxTextCtrl* TxtCtrl_NpcMax;
	wxStaticLine* SplitterNpcMaxWait;
	wxStaticText* Txt_NpcWait;
	wxTextCtrl* TxtCtrl_NpcWait;
	wxStaticLine* SplitterNpcWaitRnd;
	wxStaticText* Txt_NpcWaitRnd;
	wxTextCtrl* TxtCtrl_NpcWaitRnd;
	wxPanel* WP_Page2Panel;
	wxStaticText* Txt_NpcSelect;
	wxChoice* ChC_NpcSelect;
	wxStaticLine* SpliterNpcGFX;
	wxStaticText* Txt_NpcGFX;
	wxChoice* ChC_NpcGFX;
	wxStaticLine* SplitterNpcGfxTint;
	wxStaticText* Txt_NpcTint;
	wxColourPickerCtrl* ClrP_NpcTint;
	wxStaticLine* SplitterNpcTintSpeed;
	wxStaticText* Txt_NpcSpeed;
	wxSpinCtrl* SpnCtrl_NpcSpeed;
	wxPropertyGrid* PG_FilesAndProperties;
	wxButton* Btn_BackToRom;

	P_MiniGameTapperPanel(wxWindow* parent, wxWindowID id = wxID_PMINIGAMETAPPERPANEL, const wxPoint& pos = wxDefaultPosition, const wxSize& size = wxSize(-1, -1), long style = wxTAB_TRAVERSAL, const wxString& name = wxEmptyString);

	~P_MiniGameTapperPanel();

};
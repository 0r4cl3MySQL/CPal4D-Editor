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
#include <wx/sizer.h>
#include <wx/spinctrl.h>
#include <wx/statbox.h>
#include <wx/choice.h>
#include <wx/textctrl.h>
#include <wx/panel.h>
#include <wx/checkbox.h>
#include <wx/simplebook.h>
#include <wx/bitmap.h>
#include <wx/image.h>
#include <wx/icon.h>
#include <wx/propgrid/propgrid.h>
#include <wx/propgrid/advprops.h>
#include <wx/button.h>

///////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
/// Class P_ExeMiniGamePanel
///////////////////////////////////////////////////////////////////////////////
class P_ExeMiniGamePanel : public wxPanel
{
private:

protected:
	enum
	{
		wxID_PEXEMINIGAMEPANEL = 3800,
		wxID_VSBLEVELMANAGEMENTSIZER,
		wxID_TXTACTIVEFILETITLE,
		wxID_SPLITTERACTIVEFILELEVEL,
		wxID_TXTINISECTION,
		wxID_SPLITTERLEVELCONTROLS,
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
		wxID_TXTHIGHSCORE,
		wxID_SPNCTRLHIGHSCORE,
		wxID_VSBLAYERSDRAWSIZER,
		wxID_TXTLAYERTYPETITLE,
		wxID_CHCLAYERTYPE,
		wxID_VSBTOOLSPANELSIZER,
		wxID_SBTOOLSNOTEBOOK,
		wxID_WPPAGE1PANEL,
		wxID_VSBGALAO,
		wxID_TXTGALAOSCREENS,
		wxID_TXTCTRLGALAOSCREENS,
		wxID_WPPAGE2PANEL,
		wxID_VSBKEYKILL,
		wxID_TXTKEYKILLANIMS,
		wxID_SPNCTRLKEYKILLANIMS,
		wxID_WPPAGE3PANEL,
		wxID_VSBMEMORIZE,
		wxID_TXTMEMORIZEGFX,
		wxID_TXTCTRLMEMORIZEGFX,
		wxID_WPPAGE4PANEL,
		wxID_VSBCHECKERS,
		wxID_CHCBSMALLCHECKER,
		wxID_SPLITTERSMALLCHECKERMEDALS,
		wxID_CHCBCHECKERMEDALS,
		wxID_VSBFILEANDPROPERTIES,
		wxID_PGFILESANDPROPERTIES,
		wxID_BTNBACKTOROM,
	};


public:
	wxStaticText* Txt_ActiveFileTitle;
	wxStaticLine* SplitterActiveFileLevel;
	wxStaticText* Txt_IniSection;
	wxStaticLine* SplitterLevelControls;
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
	wxStaticText* Txt_HighScore;
	wxSpinCtrl* SpnCtrl_HighScore;
	wxStaticText* Txt_LayerTypeTitle;
	wxChoice* ChC_LayerType;
	wxSimplebook* SB_ToolsNotebook;
	wxPanel* WP_Page1Panel;
	wxStaticText* Txt_GalaoScreens;
	wxTextCtrl* TxtCtrl_GalaoScreens;
	wxPanel* WP_Page2Panel;
	wxStaticText* Txt_KeyKillAnims;
	wxSpinCtrl* SpnCtrl_KeyKillAnims;
	wxPanel* WP_Page3Panel;
	wxStaticText* Txt_MemorizeGFX;
	wxTextCtrl* TxtCtrl_MemorizeGFX;
	wxPanel* WP_Page4Panel;
	wxCheckBox* ChcB_SmallChecker;
	wxStaticLine* SplitterSmallCheckerMedals;
	wxCheckBox* ChcB_CheckerMedals;
	wxPropertyGrid* PG_FilesAndProperties;
	wxButton* Btn_BackToRom;

	P_ExeMiniGamePanel(wxWindow* parent, wxWindowID id = wxID_PEXEMINIGAMEPANEL, const wxPoint& pos = wxDefaultPosition, const wxSize& size = wxSize(-1, -1), long style = wxTAB_TRAVERSAL, const wxString& name = wxEmptyString);

	~P_ExeMiniGamePanel();

};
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
#include <wx/spinctrl.h>
#include <wx/statbox.h>
#include <wx/listbox.h>
#include <wx/button.h>
#include <wx/bitmap.h>
#include <wx/image.h>
#include <wx/icon.h>
#include <wx/textctrl.h>
#include <wx/propgrid/propgrid.h>
#include <wx/propgrid/advprops.h>
#include <wx/panel.h>

///////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
/// Class P_MiniGameEnglishPanel
///////////////////////////////////////////////////////////////////////////////
class P_MiniGameEnglishPanel : public wxPanel
{
private:

protected:
	enum
	{
		wxID_PMINIGAMEENGLISHPANEL = 8550,
		wxID_VSBLEVELMANAGEMENTSIZER,
		wxID_TXTACTIVEFILETITLE,
		wxID_SPLITTERACTIVEFILELEVEL,
		wxID_TXTGAMETYPE,
		wxID_CHCGAMETYPE,
		wxID_SPLITTERTYPEGAME,
		wxID_TXTMEDALSAFTERTITLE,
		wxID_TXTBRONZEMEDAL,
		wxID_SPNCTRLBRONZEMEDAL,
		wxID_SPLITTERBRONZESILVER,
		wxID_TXTSILVERMEDAL,
		wxID_SPNCTRLSILVERMEDAL,
		wxID_SPLITTERSILVERGOLD,
		wxID_TXTGOLDMEDAL,
		wxID_SPNCTRLGOLDMEDAL,
		wxID_VSBTOOLSPANELSIZER,
		wxID_LSTBITEMS,
		wxID_BTNADD,
		wxID_SPLITTERADDREMOVE,
		wxID_BTNREMOVE,
		wxID_SPLITTERCONTROLSID,
		wxID_TXTEN,
		wxID_TXTCTRLTXTEN,
		wxID_TXTENID,
		wxID_SPNCTRLENID,
		wxID_SPLITTERTXTLINEID,
		wxID_TXTCZ,
		wxID_TXTCTRLTXTCZ,
		wxID_TXTCZID,
		wxID_SPNCTRLCZID,
		wxID_SPLITTERTXTLINKS,
		wxID_TXTCBXLINK,
		wxID_SPNCTRLCBXLINK,
		wxID_SPLITTERCBXANS,
		wxID_TXTANSLINK,
		wxID_SPNCTRLANSLINK,
		wxID_SPLITTERANSDS,
		wxID_TXTDSLINK,
		wxID_SPNCTRLDSLINK,
		wxID_SPLITTERDSICON,
		wxID_TXTICONLINK,
		wxID_SPNCTRLICONLINK,
		wxID_VSBFILEANDPROPERTIES,
		wxID_PGFILESANDPROPERTIES,
		wxID_BTNBACKTOROM,
	};


public:
	wxStaticText* Txt_ActiveFileTitle;
	wxStaticLine* SplitterActiveFileLevel;
	wxStaticText* Txt_GameType;
	wxChoice* ChC_GameType;
	wxStaticLine* SplitterTypGame;
	wxStaticText* Txt_MedalsAfterTitle;
	wxStaticText* Txt_BronzeMedal;
	wxSpinCtrl* SpnCtrl_BronzeMedal;
	wxStaticLine* Splitter_BronzeSilver;
	wxStaticText* Txt_SilverMedal;
	wxSpinCtrl* SpnCtrl_SilverMedal;
	wxStaticLine* Splitter_SilverGold;
	wxStaticText* Txt_GoldMedal;
	wxSpinCtrl* SpnCtrl_GoldMedal;
	wxListBox* LstB_Items;
	wxButton* Btn_Add;
	wxStaticLine* SplitterAddRemove;
	wxButton* Btn_Remove;
	wxStaticLine* SplitterControlID;
	wxStaticText* Txt_En;
	wxTextCtrl* TxtCtrl_TXTEN;
	wxStaticText* Txt_EnId;
	wxSpinCtrl* SpnCtrl_EnId;
	wxStaticLine* SplitterTxtLineId;
	wxStaticText* Txt_Cz;
	wxTextCtrl* TxtCtrl_TXTCZ;
	wxStaticText* Txt_CzId;
	wxSpinCtrl* SpnCtrl_CzId;
	wxStaticLine* SplitterTxtLinks;
	wxStaticText* Txt_CbxLink;
	wxSpinCtrl* SpnCtrl_CbxLink;
	wxStaticLine* SplitterCbxAns;
	wxStaticText* Txt_AnsLink;
	wxSpinCtrl* SpnCtrl_AnsLink;
	wxStaticLine* SplitterAnsDs;
	wxStaticText* Txt_DsLink;
	wxSpinCtrl* SpnCtrl_DsLink;
	wxStaticLine* SplitterDsIcon;
	wxStaticText* Txt_IconLink;
	wxSpinCtrl* SpnCtrl_IconLink;
	wxPropertyGrid* PG_FilesAndProperties;
	wxButton* Btn_BackToRom;

	P_MiniGameEnglishPanel(wxWindow* parent, wxWindowID id = wxID_PMINIGAMEENGLISHPANEL, const wxPoint& pos = wxDefaultPosition, const wxSize& size = wxSize(-1, -1), long style = wxTAB_TRAVERSAL, const wxString& name = wxEmptyString);

	~P_MiniGameEnglishPanel();

};
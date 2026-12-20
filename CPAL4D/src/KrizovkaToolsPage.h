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
#include <wx/checkbox.h>
#include <wx/sizer.h>
#include <wx/button.h>
#include <wx/bitmap.h>
#include <wx/image.h>
#include <wx/icon.h>
#include <wx/spinctrl.h>
#include <wx/statbox.h>
#include <wx/textctrl.h>
#include <wx/listbox.h>
#include <wx/propgrid/propgrid.h>
#include <wx/propgrid/advprops.h>
#include <wx/panel.h>

///////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
/// Class P_MiniGameKrizovkaPanel
///////////////////////////////////////////////////////////////////////////////
class P_MiniGameKrizovkaPanel : public wxPanel
{
private:

protected:
	enum
	{
		wxID_PMINIGAMEKRIZOVKAPANEL = 8400,
		wxID_VSBLEVELMANAGEMENTSIZER,
		wxID_TXTACTIVEFILETITLE,
		wxID_SPLITTERACTIVEFILELEVEL,
		wxID_TXTACTIVELEVELTITLE,
		wxID_CHCLEVELSELECT,
		wxID_SPLITTERENABLEKRIZOVKA,
		wxID_CHCBENABLEKRIZOVKA,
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
		wxID_VSBTOOLSPANELSIZER,
		wxID_TXTTAJENKA,
		wxID_TXTCTRLTAJENKA,
		wxID_LSTBTAJENKA,
		wxID_BTNADDWORD,
		wxID_SPLITTERADDREMOVE,
		wxID_BTNREMOVEWORD,
		wxID_SPLITTEREMOVEMOVEUP,
		wxID_BTNMOVEUP,
		wxID_SPLITTERMOVEUPDOWN,
		wxID_BTNMOVEDOWN,
		wxID_SPLITTERCONTROLSID,
		wxID_TXTLINETEXT,
		wxID_TXTCTRLLINETEXT,
		wxID_SPLITTERTXTLINEID,
		wxID_TXTTXFID,
		wxID_SPNCTRLTXFID,
		wxID_SPLITTERTEXTLINKS,
		wxID_TXTHITPLACE,
		wxID_SPNCTRLHITPLACE,
		wxID_SPLITTERHITPLACEID,
		wxID_TXTICONID,
		wxID_SPNCTRLICONID,
		wxID_SPLITTERLINKSGFX,
		wxID_TXTGFXICON,
		wxID_TXTCTRLGFXICON,
		wxID_VSBFILEANDPROPERTIES,
		wxID_PGFILESANDPROPERTIES,
		wxID_BTNBACKTOROM,
	};


public:
	wxStaticText* Txt_ActiveFileTitle;
	wxStaticLine* SplitterActiveFileLevel;
	wxStaticText* Txt_ActiveLevelTitle;
	wxChoice* ChC_LevelSelect;
	wxStaticLine* SplittterEnableKrizovka;
	wxCheckBox* ChcB_EnableKrizovka;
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
	wxStaticText* Txt_Tajenka;
	wxTextCtrl* TxtCtrl_Tajenka;
	wxListBox* LstB_Tajenka;
	wxButton* Btn_AddWord;
	wxStaticLine* SplitterAddRemove;
	wxButton* Btn_RemoveWord;
	wxStaticLine* SplitterRemoveMoveUp;
	wxButton* Btn_MoveUp;
	wxStaticLine* SplitterMoveUpDown;
	wxButton* Btn_MoveDown;
	wxStaticLine* SplitterControlID;
	wxStaticText* Txt_LineText;
	wxTextCtrl* TxtCtrl_LineText;
	wxStaticLine* SplitterTxtLineId;
	wxStaticText* Txt_TxfID;
	wxSpinCtrl* SpnCtrl_TxfId;
	wxStaticLine* SplitterTextLinks;
	wxStaticText* Txt_HitPlace;
	wxSpinCtrl* SpnCtrl_HitPlace;
	wxStaticLine* SplitterHitPlaceID;
	wxStaticText* Txt_IconId;
	wxSpinCtrl* SpnCtrl_IconId;
	wxStaticLine* SplitterLinksGfx;
	wxStaticText* Txt_GfxIcon;
	wxTextCtrl* TxtCtrl_GfxIcon;
	wxPropertyGrid* PG_FilesAndProperties;
	wxButton* Btn_BackToRom;

	P_MiniGameKrizovkaPanel(wxWindow* parent, wxWindowID id = wxID_PMINIGAMEKRIZOVKAPANEL, const wxPoint& pos = wxDefaultPosition, const wxSize& size = wxSize(-1, -1), long style = wxTAB_TRAVERSAL, const wxString& name = wxEmptyString);

	~P_MiniGameKrizovkaPanel();

};
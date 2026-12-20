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
#include <wx/listbox.h>
#include <wx/panel.h>
#include <wx/propgrid/propgrid.h>
#include <wx/propgrid/advprops.h>

///////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
/// Class P_MiniGamePoemsPanel
///////////////////////////////////////////////////////////////////////////////
class P_MiniGamePoemsPanel : public wxPanel
{
private:

protected:
	enum
	{
		wxID_PMINIGAMEPOEMSPANEL = 7550,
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
		wxID_VSBTOOLSPANELSIZER,
		wxID_WPPOEMSPANEL,
		wxID_VSBPOEMSSIZER,
		wxID_TXTPOEMTEXT,
		wxID_TXTCTRLPOEMTEXT,
		wxID_SPLITTERPOEMTEXTID,
		wxID_TXTPOEMID,
		wxID_SPNCTRLPOEMID,
		wxID_SPLITTERPOEMTXTANSWER,
		wxID_TXTANSWERTEXT,
		wxID_TXTCTRLANSWERTEXT,
		wxID_SPLITTERANSWERTEXTID,
		wxID_TXTANSWERID,
		wxID_SPNCTRLANSWERID,
		wxID_SPLITTERANSWEREXTRA,
		wxID_VSBEXTRATEXT,
		wxID_TXTEXTRATEXTSELECTION,
		wxID_CHCEXTRATEXTSELECTION,
		wxID_SPLITTEREXTRATEXTSELECTION,
		wxID_TXTEXTRATEXT,
		wxID_TXTCTRLEXTRATEXT,
		wxID_SPLITTEREXTRAID,
		wxID_TXTEXTRATEXTID,
		wxID_SPNCTRLEXTRATEXTID,
		wxID_VSBTEXTSIZER,
		wxID_LSTBWORDSLIST,
		wxID_TXTPOEMTYPE,
		wxID_CHCTEXTPOEMTYPE,
		wxID_HSBADDTEXT,
		wxID_TXTNEWTEXT,
		wxID_TXTCTRLNEWTEXT,
		wxID_BTNADDTEXT,
		wxID_SPLITTERADDREMOVETEXT,
		wxID_BTNREMOVETEXT,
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
	wxPanel* WP_PoemsPanel;
	wxStaticText* Txt_PoemText;
	wxTextCtrl* TxtCtrl_PoemText;
	wxStaticLine* SplitterPoemTextID;
	wxStaticText* Txt_PoemID;
	wxSpinCtrl* SpnCtrl_PoemID;
	wxStaticLine* SplitterPoemTxtAnswer;
	wxStaticText* Txt_AnswerText;
	wxTextCtrl* TxtCtrl_AnswerText;
	wxStaticLine* SplitterAnswerTextID;
	wxStaticText* Txt_AnswerID;
	wxSpinCtrl* SpnCtrl_AnswerID;
	wxStaticLine* SplitterAnswerExtra;
	wxStaticText* Txt_ExtraTextSelection;
	wxChoice* ChC_ExtraTextSelection;
	wxStaticLine* SplitterExtraTextSelection;
	wxStaticText* Txt_ExtraText;
	wxTextCtrl* TxtCtrl_ExtraText;
	wxStaticLine* SplitterExtraID;
	wxStaticText* Txt_ExtraTextID;
	wxSpinCtrl* SpnCtrl_ExtraTextID;
	wxListBox* LstB_WordsList;
	wxStaticText* Txt_PoemType;
	wxChoice* ChC_TextPoemType;
	wxStaticText* Txt_NewText;
	wxTextCtrl* TxtCtrl_NewText;
	wxButton* Btn_AddText;
	wxStaticLine* SplitterAddRemoveText;
	wxButton* Btn_RemoveText;
	wxPropertyGrid* PG_FilesAndProperties;
	wxButton* Btn_BackToRom;

	P_MiniGamePoemsPanel(wxWindow* parent, wxWindowID id = wxID_PMINIGAMEPOEMSPANEL, const wxPoint& pos = wxDefaultPosition, const wxSize& size = wxSize(-1, -1), long style = wxTAB_TRAVERSAL, const wxString& name = wxEmptyString);

	~P_MiniGamePoemsPanel();

};
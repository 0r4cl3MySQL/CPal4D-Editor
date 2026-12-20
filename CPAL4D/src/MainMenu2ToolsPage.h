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
#include <wx/choice.h>
#include <wx/sizer.h>
#include <wx/listbox.h>
#include <wx/button.h>
#include <wx/bitmap.h>
#include <wx/image.h>
#include <wx/icon.h>
#include <wx/statline.h>
#include <wx/statbox.h>
#include <wx/spinctrl.h>
#include <wx/textctrl.h>
#include <wx/checkbox.h>
#include <wx/statbmp.h>
#include <wx/panel.h>

///////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
/// Class P_MiniGameMainMenu2Panel
///////////////////////////////////////////////////////////////////////////////
class P_MiniGameMainMenu2Panel : public wxPanel
{
private:

protected:
	enum
	{
		wxID_PMINIGAMEMAINMENU2PANEL = 8750,
		wxID_VSBLEVELMANAGEMENTSIZER,
		wxID_TXTACTIVEFILETITLE,
		wxID_SPLITTERLEVELSCENE,
		wxID_TXTROOMSELECT,
		wxID_LSTBICONSLIST,
		wxID_BTNADDICON,
		wxID_SPLITTERADDDUPLICATELAYER,
		wxID_BTNREMOVEICON,
		wxID_SPLITTERDELETEICONMOVEUP,
		wxID_BTNMOVEUP,
		wxID_BTNMOVEDOWN,
		wxID_HBLEVELTARGETMOLECULE,
		wxID_BTNDELETEICONS,
		wxID_VSBICONPROPERTIES,
		wxID_TXTICONID,
		wxID_SPNCTRLICONID,
		wxID_SPLITTERICONGFXID,
		wxID_TXTGFXID,
		wxID_SPNCTRLGFXID,
		wxID_SPLITTERGFXICON,
		wxID_TXTICONTEXT,
		wxID_TXTCTRLICONTEXT,
		wxID_SPLITTERICONTXTID,
		wxID_TXTTEXTID,
		wxID_SPNCTRLTEXTID,
		wxID_SPLITTERICONIDADD,
		wxID_BTNADDTEXT,
		wxID_SPLITTERXYPOSICON,
		wxID_TXTDESCRIPTION,
		wxID_TXTDESCRIPTIONID,
		wxID_SPNCTRLDESCRIPTIONID,
		wxID_SPLITTERTXFIDADD,
		wxID_BTNADDDESCRIPTION,
		wxID_SPLITTERICONDESCTXT,
		wxID_TXTGAMETYPE,
		wxID_CHCGAMETYPE,
		wxID_SPLITTERTYPESCALE,
		wxID_TXTSECTION,
		wxID_CHCSECTION,
		wxID_SPLITTERSECTIONCHOOSE,
		wxID_CHCBCHOOSE1,
		wxID_VSBICONPREVIEW,
		wxID_WPICONPANEL,
		wxID_BMPICONPREVIEW,
		wxID_BTNBACKTOROM,
	};


public:
	wxStaticText* Txt_ActiveFileTitle;
	wxStaticLine* SplitterLevelScene;
	wxStaticText* Txt_RoomSelect;
	wxChoice* ChC_RoomSelect;
	wxListBox* LstB_IconsList;
	wxButton* Btn_AddIcon;
	wxStaticLine* SplitterAddDuplicateLayer;
	wxButton* Btn_RemoveIcon;
	wxStaticLine* SplitterDeleteIconMoveUp;
	wxButton* Btn_MoveUp;
	wxButton* Btn_MoveDown;
	wxStaticLine* HB_LevelTargetMolecule;
	wxButton* Btn_DeleteIcons;
	wxStaticText* Txt_IconId;
	wxSpinCtrl* SpnCtrl_IconId;
	wxStaticLine* SplitterIconGfxId;
	wxStaticText* Txt_GfxId;
	wxSpinCtrl* SpnCtrl_GfxId;
	wxStaticLine* SplitterGfxIcon;
	wxStaticText* Txt_IconText;
	wxTextCtrl* TxtCtrl_IconText;
	wxStaticLine* SplitterIconTxtId;
	wxStaticText* Txt_TextId;
	wxSpinCtrl* SpnCtrl_TextId;
	wxStaticLine* SplitterIconIdAdd;
	wxButton* Btn_AddText;
	wxStaticLine* SplitterXYPosIcon;
	wxStaticText* Txt_Description;
	wxTextCtrl* TxtCtrl_Description;
	wxStaticText* Txt_DescriptionId;
	wxSpinCtrl* SpnCtrl_DescriptionId;
	wxStaticLine* SplitterTxfIdAdd;
	wxButton* Btn_AddDescription;
	wxStaticLine* SplitterIconDescTxt;
	wxStaticText* Txt_GameType;
	wxChoice* ChC_GameType;
	wxStaticLine* SplitterTypeScale;
	wxStaticText* Txt_Section;
	wxChoice* ChC_Section;
	wxStaticLine* SplitterSectionChoose;
	wxCheckBox* ChcB_Choose1;
	wxPanel* WP_IconPanel;
	wxStaticBitmap* Bmp_IconPreview;
	wxButton* Btn_BackToRom;

	P_MiniGameMainMenu2Panel(wxWindow* parent, wxWindowID id = wxID_PMINIGAMEMAINMENU2PANEL, const wxPoint& pos = wxDefaultPosition, const wxSize& size = wxSize(-1, -1), long style = wxTAB_TRAVERSAL, const wxString& name = wxEmptyString);

	~P_MiniGameMainMenu2Panel();

};
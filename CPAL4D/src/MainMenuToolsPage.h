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
#include <wx/listbox.h>
#include <wx/sizer.h>
#include <wx/button.h>
#include <wx/bitmap.h>
#include <wx/image.h>
#include <wx/icon.h>
#include <wx/statline.h>
#include <wx/statbox.h>
#include <wx/spinctrl.h>
#include <wx/textctrl.h>
#include <wx/choice.h>
#include <wx/statbmp.h>
#include <wx/panel.h>

///////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
/// Class P_MiniGameMainMenuPanel
///////////////////////////////////////////////////////////////////////////////
class P_MiniGameMainMenuPanel : public wxPanel
{
private:

protected:
	enum
	{
		wxID_PMINIGAMEMAINMENUPANEL = 8650,
		wxID_VSBLEVELMANAGEMENTSIZER,
		wxID_TXTACTIVEFILETITLE,
		wxID_LSTBICONSLIST,
		wxID_BTNADDICON,
		wxID_SPLITTERADDDUPLICATELAYER,
		wxID_BTNREMOVEICON,
		wxID_HBLEVELTARGETMOLECULE,
		wxID_BTNDELETEICONS,
		wxID_VSBICONPROPERTIES,
		wxID_TXTICONID,
		wxID_SPNCTRLICONID,
		wxID_SPLITTERICONGFXID,
		wxID_TXTGFXID,
		wxID_SPNCTRLGFXID,
		wxID_SPLITTERGFXPOS,
		wxID_TXTXPOS,
		wxID_SPNCTRLXPOS,
		wxID_SPLITTERXYPOS,
		wxID_TXTYPOS,
		wxID_SPNCTRLYPOS,
		wxID_SPLITTERXYPOSICON,
		wxID_TXTICONTEXT,
		wxID_TXTCTRLICONTEXT,
		wxID_SPLITTERICONTXTID,
		wxID_TXTTEXTID,
		wxID_SPNCTRLTEXTID,
		wxID_SPLITTERICONIDADD,
		wxID_BTNADDTEXT,
		wxID_SPLITTERICONTXTTYPE,
		wxID_TXTGAMETYPE,
		wxID_CHCGAMETYPE,
		wxID_SPLITTERTYPESCALE,
		wxID_TXTSECTION,
		wxID_CHCSECTION,
		wxID_VSBICONPREVIEW,
		wxID_WPICONPANEL,
		wxID_BMPICONPREVIEW,
		wxID_BTNBACKTOROM,
	};


public:
	wxStaticText* Txt_ActiveFileTitle;
	wxListBox* LstB_IconsList;
	wxButton* Btn_AddIcon;
	wxStaticLine* SplitterAddDuplicateLayer;
	wxButton* Btn_RemoveIcon;
	wxStaticLine* HB_LevelTargetMolecule;
	wxButton* Btn_DeleteIcons;
	wxStaticText* Txt_IconId;
	wxSpinCtrl* SpnCtrl_IconId;
	wxStaticLine* SplitterIconGfxId;
	wxStaticText* Txt_GfxId;
	wxSpinCtrl* SpnCtrl_GfxId;
	wxStaticLine* SplitterGfxPos;
	wxStaticText* Txt_XPos;
	wxSpinCtrl* SpnCtrl_XPos;
	wxStaticLine* SplitterXYPos;
	wxStaticText* Txt_YPos;
	wxSpinCtrl* SpnCtrl_YPos;
	wxStaticLine* SplitterXYPosIcon;
	wxStaticText* Txt_IconText;
	wxTextCtrl* TxtCtrl_IconText;
	wxStaticLine* SplitterIconTxtId;
	wxStaticText* Txt_TextId;
	wxSpinCtrl* SpnCtrl_TextId;
	wxStaticLine* SplitterIconIdAdd;
	wxButton* Btn_AddText;
	wxStaticLine* SplitterIconTxtType;
	wxStaticText* Txt_GameType;
	wxChoice* ChC_GameType;
	wxStaticLine* SplitterTypeScale;
	wxStaticText* Txt_Section;
	wxChoice* ChC_Section;
	wxPanel* WP_IconPanel;
	wxStaticBitmap* Bmp_IconPreview;
	wxButton* Btn_BackToRom;

	P_MiniGameMainMenuPanel(wxWindow* parent, wxWindowID id = wxID_PMINIGAMEMAINMENUPANEL, const wxPoint& pos = wxDefaultPosition, const wxSize& size = wxSize(-1, -1), long style = wxTAB_TRAVERSAL, const wxString& name = wxEmptyString);

	~P_MiniGameMainMenuPanel();

};
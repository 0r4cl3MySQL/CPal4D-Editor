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
#include <wx/choice.h>
#include <wx/checkbox.h>
#include <wx/statbmp.h>
#include <wx/panel.h>

///////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
/// Class P_MiniGameGratulacePanel
///////////////////////////////////////////////////////////////////////////////
class P_MiniGameGratulacePanel : public wxPanel
{
private:

protected:
	enum
	{
		wxID_PMINIGAMEGRATULACEPANEL = 8850,
		wxID_VSBLEVELMANAGEMENTSIZER,
		wxID_TXTACTIVEFILETITLE,
		wxID_LSTBICONSLIST,
		wxID_BTNADDICON,
		wxID_SPLITTERADDDUPLICATELAYER,
		wxID_BTNREMOVEICON,
		wxID_SPLITTERDELETEICONMOVEUP,
		wxID_BTNMOVERIGHT,
		wxID_BTNMOVELEFT,
		wxID_HBLEVELTARGETMOLECULE,
		wxID_BTNDELETEICONS,
		wxID_VSBICONPROPERTIES,
		wxID_TXTCOLUMNID,
		wxID_SPNCTRLICONID,
		wxID_SPLITTERICONGFXID,
		wxID_TXTGFXID,
		wxID_SPNCTRLGFXID,
		wxID_SPLITTERGFXICON,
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
	wxStaticLine* SplitterDeleteIconMoveUp;
	wxButton* Btn_MoveRight;
	wxButton* Btn_MoveLeft;
	wxStaticLine* HB_LevelTargetMolecule;
	wxButton* Btn_DeleteIcons;
	wxStaticText* Txt_ColumnId;
	wxSpinCtrl* SpnCtrl_IconId;
	wxStaticLine* SplitterIconGfxId;
	wxStaticText* Txt_GfxId;
	wxSpinCtrl* SpnCtrl_GfxId;
	wxStaticLine* SplitterGfxIcon;
	wxStaticText* Txt_GameType;
	wxChoice* ChC_GameType;
	wxStaticLine* SplitterTypeScale;
	wxStaticText* Txt_Section;
	wxChoice* ChC_Section;
	wxPanel* WP_IconPanel;
	wxStaticBitmap* Bmp_IconPreview;
	wxButton* Btn_BackToRom;

	P_MiniGameGratulacePanel(wxWindow* parent, wxWindowID id = wxID_PMINIGAMEGRATULACEPANEL, const wxPoint& pos = wxDefaultPosition, const wxSize& size = wxSize(-1, -1), long style = wxTAB_TRAVERSAL, const wxString& name = wxEmptyString);

	~P_MiniGameGratulacePanel();

};
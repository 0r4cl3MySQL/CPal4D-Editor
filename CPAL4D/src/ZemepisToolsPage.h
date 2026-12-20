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
#include <wx/button.h>
#include <wx/bitmap.h>
#include <wx/image.h>
#include <wx/icon.h>
#include <wx/statbox.h>
#include <wx/listbox.h>
#include <wx/textctrl.h>
#include <wx/panel.h>
#include <wx/propgrid/propgrid.h>
#include <wx/propgrid/advprops.h>

///////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
/// Class P_MiniGameZemepisPanel
///////////////////////////////////////////////////////////////////////////////
class P_MiniGameZemepisPanel : public wxPanel
{
private:

protected:
	enum
	{
		wxID_PMINIGAMEZEMEPISPANEL = 7700,
		wxID_VSBLEVELMANAGEMENTSIZER,
		wxID_TXTACTIVEFILETITLE,
		wxID_SPLITTERACTIVEFILELEVEL,
		wxID_TXTACTIVELEVELTITLE,
		wxID_CHCLEVELSELECT,
		wxID_SPLITTERLEVELGFX,
		wxID_TXTGFXFRAME,
		wxID_SPNCTRLGFXFRAME,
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
		wxID_WPMAPSPANEL,
		wxID_LSTBPOINTSLIST,
		wxID_TXTMAPTEXT,
		wxID_SPLITTERMAPTEXTCHANGE,
		wxID_CHCMAPTEXTCHANGE,
		wxID_SPLITTERMAPTEXTPOS,
		wxID_TXTXPOS,
		wxID_SPNCTRLXPOS,
		wxID_SPLITTERXYPOS,
		wxID_TXTYPOS,
		wxID_SPNCTRLYPOS,
		wxID_SPLITTERMAPTEXTPOSADD,
		wxID_TXTADDTEXT,
		wxID_TXTCTRLADDTEXT,
		wxID_SPLITTERADDTEXTADD,
		wxID_BTNADDTEXT,
		wxID_VSBFILEANDPROPERTIES,
		wxID_PGFILESANDPROPERTIES,
		wxID_BTNBACKTOROM,
	};


public:
	wxStaticText* Txt_ActiveFileTitle;
	wxStaticLine* SplitterActiveFileLevel;
	wxStaticText* Txt_ActiveLevelTitle;
	wxChoice* ChC_LevelSelect;
	wxStaticLine* SplitterLevelGFX;
	wxStaticText* Txt_GFXFrame;
	wxSpinCtrl* SpnCtrl_GFXFrame;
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
	wxPanel* WP_MapsPanel;
	wxListBox* LstB_PointsList;
	wxStaticText* Txt_MapText;
	wxTextCtrl* TxtCtrl_MapText;
	wxStaticLine* SplitterMapTextChange;
	wxChoice* ChC_MapTextChange;
	wxButton* Btn_MapTextChange;
	wxStaticLine* SplitterMapTextPos;
	wxStaticText* Txt_XPos;
	wxSpinCtrl* SpnCtrl_Xpos;
	wxStaticLine* SplitterXYPos;
	wxStaticText* Txt_YPos;
	wxSpinCtrl* SpnCtrl_YPos;
	wxStaticLine* SplitterMapTextPosAdd;
	wxStaticText* Txt_AddText;
	wxTextCtrl* TxtCtrl_AddText;
	wxStaticLine* SplitterAddTextAdd;
	wxButton* Btn_AddText;
	wxPropertyGrid* PG_FilesAndProperties;
	wxButton* Btn_BackToRom;

	P_MiniGameZemepisPanel(wxWindow* parent, wxWindowID id = wxID_PMINIGAMEZEMEPISPANEL, const wxPoint& pos = wxDefaultPosition, const wxSize& size = wxSize(-1, -1), long style = wxTAB_TRAVERSAL, const wxString& name = wxEmptyString);

	~P_MiniGameZemepisPanel();

};
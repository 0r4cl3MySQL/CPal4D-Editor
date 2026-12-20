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
#include <wx/statbox.h>
#include <wx/bmpbuttn.h>
#include <wx/listbox.h>
#include <wx/spinctrl.h>
#include <wx/textctrl.h>
#include <wx/propgrid/propgrid.h>
#include <wx/propgrid/advprops.h>
#include <wx/panel.h>

///////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
/// Class P_MiniGamePuzzle3dPanel
///////////////////////////////////////////////////////////////////////////////
class P_MiniGamePuzzle3dPanel : public wxPanel
{
private:

protected:
	enum
	{
		wxID_PMINIGAMEPUZZLE3DPANEL = 8300,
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
		wxID_VSBTOOLSPANELSIZER,
		wxID_PBTNBITMAPROTATELEFT,
		wxID_CHCROTATION,
		wxID_PBTNBITMAPROTATERIGHT,
		wxID_LSTBPIECES,
		wxID_TXTFILTER,
		wxID_CHCFILTER,
		wxID_SPLITTERFILTERCONTROLS,
		wxID_BTNCLEARSLOT,
		wxID_BTNFILLDEFAULT,
		wxID_BTNCLEARALL,
		wxID_HBCONTROLSGFX,
		wxID_TXTGFXSLOT,
		wxID_SPNCTRLGFXSLOT,
		wxID_SPLITTERGFXVIDEO,
		wxID_TXTGFXFILE,
		wxID_TXTCTRLGFXFILE,
		wxID_SPLITTERNUMGFXVIDEO,
		wxID_TXTVIDEOFILE,
		wxID_TXTCTRLVIDEOFILE,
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
	wxBitmapButton* PBTN_BitmapRotateLeft;
	wxChoice* ChC_Rotation;
	wxBitmapButton* PBTN_BitmapRotateRight;
	wxListBox* LstB_Pieces;
	wxStaticText* Txt_Filter;
	wxChoice* ChC_Filter;
	wxStaticLine* SplitterFilterControls;
	wxButton* Btn_ClearSlot;
	wxStaticLine* m_staticline784;
	wxButton* Btn_FillDefault;
	wxStaticLine* m_staticline785;
	wxButton* Btn_ClearAll;
	wxStaticLine* HB_ControlsGFX;
	wxStaticText* Txt_GfxSlot;
	wxSpinCtrl* SpnCtrl_GfxSlot;
	wxStaticLine* SplitterGFXVideo;
	wxStaticText* Txt_GFXFile;
	wxTextCtrl* TxtCtrl_GFXFile;
	wxStaticLine* SplitterNumGFXVideo;
	wxStaticText* Txt_VideoFile;
	wxTextCtrl* TxtCtrl_VideoFile;
	wxPropertyGrid* PG_FilesAndProperties;
	wxButton* Btn_BackToRom;

	P_MiniGamePuzzle3dPanel(wxWindow* parent, wxWindowID id = wxID_PMINIGAMEPUZZLE3DPANEL, const wxPoint& pos = wxDefaultPosition, const wxSize& size = wxSize(-1, -1), long style = wxTAB_TRAVERSAL, const wxString& name = wxEmptyString);

	~P_MiniGamePuzzle3dPanel();

};
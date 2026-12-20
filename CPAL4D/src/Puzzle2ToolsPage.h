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
#include <wx/listbox.h>
#include <wx/textctrl.h>
#include <wx/spinctrl.h>
#include <wx/propgrid/propgrid.h>
#include <wx/propgrid/advprops.h>
#include <wx/panel.h>

///////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
/// Class P_MiniGamePuzzle2Panel
///////////////////////////////////////////////////////////////////////////////
class P_MiniGamePuzzle2Panel : public wxPanel
{
private:

protected:
	enum
	{
		wxID_PMINIGAMEPUZZLE2PANEL = 8200,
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
		wxID_LSTBPIECES,
		wxID_TXTGFXFILE,
		wxID_TXTCTRLGFXFILE,
		wxID_SPLITTERGFXID,
		wxID_TXTGFXID,
		wxID_SPNCTRLGFXID,
		wxID_SPLITTERGFXVIDEO,
		wxID_TXTFIRSTPIECEGFX,
		wxID_SPNCTRLFIRSTPIECEGFX,
		wxID_SPLITTERNUMGFXVIDEO,
		wxID_TXTVIDEOFILE,
		wxID_TXTCTRLVIDEOFILE,
		wxID_SPLITTERVIDEOPIECEOFF,
		wxID_TXTOFFSETX,
		wxID_SPNCTRLOFFSETX,
		wxID_SPLITTEROFFSETXY,
		wxID_TXTOfFSETY,
		wxID_SPNCTRLOFFSETY,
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
	wxListBox* LstB_Pieces;
	wxStaticText* Txt_GfxFile;
	wxTextCtrl* TxtCtrl_GfxFile;
	wxStaticLine* SplitterGFXID;
	wxStaticText* Txt_GfxId;
	wxSpinCtrl* SpnCtrl_GfxId;
	wxStaticLine* SplitterGFXVideo;
	wxStaticText* Txt_FirstPieceGFX;
	wxSpinCtrl* SpnCtrl_FirstPieceGFX;
	wxStaticLine* SplitterNumGFXVideo;
	wxStaticText* Txt_VideoFile;
	wxTextCtrl* TxtCtrl_VideoFile;
	wxStaticLine* SplitterVideoPieceOff;
	wxStaticText* Txt_XOffset;
	wxSpinCtrl* SpnCtrl_OffsetX;
	wxStaticLine* SplitterOffsetXY;
	wxStaticText* Txt_OffsetY;
	wxSpinCtrl* SpnCtrl_OffsetY;
	wxPropertyGrid* PG_FilesAndProperties;
	wxButton* Btn_BackToRom;

	P_MiniGamePuzzle2Panel(wxWindow* parent, wxWindowID id = wxID_PMINIGAMEPUZZLE2PANEL, const wxPoint& pos = wxDefaultPosition, const wxSize& size = wxSize(-1, -1), long style = wxTAB_TRAVERSAL, const wxString& name = wxEmptyString);

	~P_MiniGamePuzzle2Panel();

};
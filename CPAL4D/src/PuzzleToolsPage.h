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
#include <wx/listbox.h>
#include <wx/textctrl.h>
#include <wx/propgrid/propgrid.h>
#include <wx/propgrid/advprops.h>
#include <wx/panel.h>

///////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
/// Class P_MiniGamePuzzlePanel
///////////////////////////////////////////////////////////////////////////////
class P_MiniGamePuzzlePanel : public wxPanel
{
private:

protected:
	enum
	{
		wxID_PMINIGAMEPUZZLEPANEL = 8100,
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
		wxID_VSBTOOLSPANELSIZER,
		wxID_LSTBBOXES,
		wxID_TXTPOSX1,
		wxID_SPNCTRLPOSX1,
		wxID_SPLITTERPOXY1,
		wxID_TXTPOSY1,
		wxID_SPNCTRLPOSY1,
		wxID_SPLITTERPOS12,
		wxID_TXTPOSX2,
		wxID_SPNCTRLPOSX2,
		wxID_SPLITTERPOXY2,
		wxID_TXTPOSY2,
		wxID_SPNCTRLPOSY2,
		wxID_SPLITTERPOSGFX,
		wxID_TXTGFXFILE,
		wxID_TXTCTRLGFXFILE,
		wxID_SPLITTERGFXID,
		wxID_TXTGFXID,
		wxID_SPLITTERGFXVIDEO,
		wxID_TXTVIDEOFILE,
		wxID_TXTCTRLVIDEOFILE,
		wxID_SPLITTERVIDEOPIECE,
		wxID_BTNREMOVEPIECE,
		wxID_VSBAUTOGENERATE,
		wxID_SPNCTRLGENERATEX,
		wxID_SPLITTERGENERATEXY,
		wxID_TXTGENERATEY,
		wxID_SPNCTRLGENERATEY,
		wxID_SPLITTERXYRAND,
		wxID_BTNRANDGENERATE,
		wxID_SPLITTERGENERATETOOLS,
		wxID_BTNGENERATE,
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
	wxButton* Btn_DeleteLevel;
	wxListBox* LstB_Boxes;
	wxStaticText* Txt_PosX1;
	wxSpinCtrl* SpnCtrl_PosX1;
	wxStaticLine* SplitterPosXY1;
	wxStaticText* Txt_PosY1;
	wxSpinCtrl* SpnCtrl_PosY1;
	wxStaticLine* SplitterPos12;
	wxStaticText* Txt_PosX2;
	wxSpinCtrl* SpnCtrl_PosX2;
	wxStaticLine* SplitterPosXY2;
	wxStaticText* Txt_PosY2;
	wxSpinCtrl* SpnCtrl_PosY2;
	wxStaticLine* SplitterPosGFX;
	wxStaticText* Txt_GfxFile;
	wxTextCtrl* TxtCtrl_GfxFile;
	wxStaticLine* SplitterGFXID;
	wxStaticText* Txt_GfxId;
	wxSpinCtrl* SpnCtrl_GfxId;
	wxStaticLine* SplitterGFXVideo;
	wxStaticText* Txt_VideoFile;
	wxTextCtrl* TxtCtrl_VideoFile;
	wxStaticLine* SplitterVideoPiece;
	wxButton* Btn_RemovePiece;
	wxStaticText* Txt_GenerateX;
	wxSpinCtrl* SpnCtrl_GenerateX;
	wxStaticLine* SplitterGenerateXY;
	wxStaticText* Txt_GenerateY;
	wxSpinCtrl* SpnCtrl_GenerateY;
	wxStaticLine* SplitterXYRand;
	wxButton* Btn_RandGenerate;
	wxStaticLine* SplitterGenerateTools;
	wxButton* Btn_Generate;
	wxPropertyGrid* PG_FilesAndProperties;
	wxButton* Btn_BackToRom;

	P_MiniGamePuzzlePanel(wxWindow* parent, wxWindowID id = wxID_PMINIGAMEPUZZLEPANEL, const wxPoint& pos = wxDefaultPosition, const wxSize& size = wxSize(-1, -1), long style = wxTAB_TRAVERSAL, const wxString& name = wxEmptyString);

	~P_MiniGamePuzzlePanel();

};

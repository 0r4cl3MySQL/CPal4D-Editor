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
#include <wx/checkbox.h>
#include <wx/textctrl.h>
#include <wx/panel.h>
#include <wx/propgrid/propgrid.h>
#include <wx/propgrid/advprops.h>

///////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
/// Class P_MiniGamePexesoPanel
///////////////////////////////////////////////////////////////////////////////
class P_MiniGamePexesoPanel : public wxPanel
{
private:

protected:
	enum
	{
		wxID_PMINIGAMEPEXESOPANEL = 8000,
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
		wxID_SPLITTERMEDALSAFTERDELETE,
		wxID_VSBLAYERSDRAWSIZER,
		wxID_TXTPEXESOTYPE,
		wxID_CHCPEXESOTYPE,
		wxID_VSBTOOLSPANELSIZER,
		wxID_LSTBPAIRS,
		wxID_SPLITTERPAIRSFRAMES,
		wxID_TXTODDPEX,
		wxID_SPNCTRLODDPEX,
		wxID_SPLITTERODDEVENFRAMES,
		wxID_TXTEVENPEX,
		wxID_SPNCTRLEVENPEX,
		wxID_SPLITTERFRAMESSOUNDS,
		wxID_CHBSOUNDPEX,
		wxID_SPLITTERSOUNDPEX,
		wxID_TXTSOUNDSPATH,
		wxID_TXTCTRLSOUNDSPATH,
		wxID_SPLITTERSOUNDSPREVIEW,
		wxID_WPPREVIEWPANEL,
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
	wxStaticLine* Splitter_MedalsAfterDelete;
	wxButton* Btn_DeleteLevel;
	wxStaticText* Txt_PexesoType;
	wxChoice* ChC_PexesoType;
	wxListBox* LstB_Pairs;
	wxStaticLine* SplitterPairsFrames;
	wxStaticText* Txt_OddPex;
	wxSpinCtrl* SpnCtrl_OddPex;
	wxStaticLine* SplitterOddEvenFrames;
	wxStaticText* Txt_EvenPex;
	wxSpinCtrl* SpnCtrl_EvenPex;
	wxStaticLine* SplitterFramesSounds;
	wxCheckBox* ChB_SoundPex;
	wxStaticLine* SplitterSoundPex;
	wxStaticText* Txt_SoundsPath;
	wxTextCtrl* TxtCtrl_SoundsPath;
	wxStaticLine* SplitterSoundsPreview;
	wxPanel* WP_PreviewPanel;
	wxPropertyGrid* PG_FilesAndProperties;
	wxButton* Btn_BackToRom;

	P_MiniGamePexesoPanel(wxWindow* parent, wxWindowID id = wxID_PMINIGAMEPEXESOPANEL, const wxPoint& pos = wxDefaultPosition, const wxSize& size = wxSize(-1, -1), long style = wxTAB_TRAVERSAL, const wxString& name = wxEmptyString);

	~P_MiniGamePexesoPanel();

};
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
#include <wx/spinctrl.h>
#include <wx/sizer.h>
#include <wx/statbox.h>
#include <wx/choice.h>
#include <wx/panel.h>
#include <wx/bitmap.h>
#include <wx/image.h>
#include <wx/icon.h>
#include <wx/propgrid/propgrid.h>
#include <wx/propgrid/advprops.h>
#include <wx/button.h>

///////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
/// Class P_MiniGameKsichtyPanel
///////////////////////////////////////////////////////////////////////////////
class P_MiniGameKsichtyPanel : public wxPanel
{
private:

protected:
	enum
	{
		wxID_PMINIGAMEKSICHTYPANEL = 7900,
		wxID_VSBLEVELMANAGEMENTSIZER,
		wxID_TXTACTIVEFILETITLE,
		wxID_SPLITTERACTIVEFILELEVEL,
		wxID_TXTMEDALSAFTERTITLE,
		wxID_TXTBRONZEMEDAL,
		wxID_SPNCTRLBRONZEMEDAL,
		wxID_SPLITTERBRONZESILVER,
		wxID_TXTSILVERMEDAL,
		wxID_SPNCTRLSILVERMEDAL,
		wxID_SPLITTERSILVERGOLD,
		wxID_TXTGOLDMEDAL,
		wxID_SPNCTRLGOLDMEDAL,
		wxID_VSBFACEPARTSSIZER,
		wxID_TXTFACETYPETITLE,
		wxID_CHCFACETYPE,
		wxID_VSBTOOLSPANELSIZER,
		wxID_WPFACESETS,
		wxID_TXTSTARTGFX,
		wxID_SPNCTRLSTARTGFX,
		wxID_SPLITTERSTARTNUMGFX,
		wxID_TXTNUMSPRITES,
		wxID_SPNCTRLNUMSPRITES,
		wxID_SPLITTERNUMDEF,
		wxID_TXTDEFSPRITES,
		wxID_SPNCTRLDEFSPRITES,
		wxID_SPLITTERDEFPREVIEW,
		wxID_VSBPREVIEW,
		wxID_TXTVARIANT,
		wxID_CHCVARIANT,
		wxID_SPLITTERVARIANTPREVIEW,
		wxID_WPPREVIEWPANEL,
		wxID_VSBFILEANDPROPERTIES,
		wxID_PGFILESANDPROPERTIES,
		wxID_BTNBACKTOROM,
	};


public:
	wxStaticText* Txt_ActiveFileTitle;
	wxStaticLine* SplitterActiveFileLevel;
	wxStaticText* Txt_MedalsAfterTitle;
	wxStaticText* Txt_BronzeMedal;
	wxSpinCtrl* SpnCtrl_BronzeMedal;
	wxStaticLine* Splitter_BronzeSilver;
	wxStaticText* Txt_SilverMedal;
	wxSpinCtrl* SpnCtrl_SilverMedal;
	wxStaticLine* Splitter_SilverGold;
	wxStaticText* Txt_GoldMedal;
	wxSpinCtrl* SpnCtrl_GoldMedal;
	wxStaticText* Txt_FaceTypeTitle;
	wxChoice* ChC_FaceType;
	wxPanel* WP_FaceSets;
	wxStaticText* Txt_StartGfx;
	wxSpinCtrl* SpnCtrl_StartGfx;
	wxStaticLine* SplitterStartNumGfx;
	wxStaticText* Txt_NumSprites;
	wxSpinCtrl* SpnCtrl_NumSprites;
	wxStaticLine* SplitterNumDef;
	wxStaticText* Txt_DefSprites;
	wxSpinCtrl* SpnCtrl_DefSprites;
	wxStaticLine* SplitterDefPreview;
	wxStaticText* Txt_Variant;
	wxChoice* ChC_Variant;
	wxStaticLine* SplitterVariantPreview;
	wxPanel* WP_PreviewPanel;
	wxPropertyGrid* PG_FilesAndProperties;
	wxButton* Btn_BackToRom;

	P_MiniGameKsichtyPanel(wxWindow* parent, wxWindowID id = wxID_PMINIGAMEKSICHTYPANEL, const wxPoint& pos = wxDefaultPosition, const wxSize& size = wxSize(-1, -1), long style = wxTAB_TRAVERSAL, const wxString& name = wxEmptyString);

	~P_MiniGameKsichtyPanel();

};
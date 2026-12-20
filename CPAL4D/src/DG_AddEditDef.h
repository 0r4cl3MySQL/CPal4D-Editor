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
#include <wx/textctrl.h>
#include <wx/sizer.h>
#include <wx/statline.h>
#include <wx/checkbox.h>
#include <wx/choice.h>
#include <wx/button.h>
#include <wx/bitmap.h>
#include <wx/image.h>
#include <wx/icon.h>
#include <wx/statbox.h>
#include <wx/spinctrl.h>
#include <wx/panel.h>
#include <wx/notebook.h>
#include <wx/dialog.h>

///////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
/// Class DG_AddEditDef
///////////////////////////////////////////////////////////////////////////////
class DG_AddEditDef : public wxDialog
{
private:

protected:
	enum
	{
		wxID_DGADDEDITDEF = 6000,
		wxID_WPMAINPANEL,
		wxID_VSBFILESIZER,
		wxID_TXTFILEPATH,
		wxID_SPLITTERFILEPATHEXISTING,
		wxID_TXTUSEEXISTING,
		wxID_CHCBUSEEXISTING,
		wxID_SPLITTERUSEEXISTINGFILE,
		wxID_CHCUSEEXISTING,
		wxID_TXTFILETYPE,
		wxID_CHCFILETYPE,
		wxID_SPLITTERFILETYPELOAD,
		wxID_EMOTIONSIZER,
		wxID_WPEMOTION1PANEL,
		wxID_TXTGFXSELECTIONE1,
		wxID_SPLITTERTITLENOEMOTIONE1,
		wxID_CHCBNOEMOUTIONE1,
		wxID_SPLITTERTITLEEDITE1,
		wxID_TXTPHONEMEPE1,
		wxID_SPNCTRLPPGFXSELECTIONE1,
		wxID_SPLITTERPPREVIEWE1,
		wxID_BTNPPREVIEWE1,
		wxID_SPLITTERPME1,
		wxID_TXTPHONEMEME1,
		wxID_SPNCTRLPNGFXSELECTIONE1,
		wxID_SPLITTERMPREVEIWE1,
		wxID_BTNMPREVIEWE1,
		wxID_SPLITTERMBE1,
		wxID_TXTPHONEMEBE1,
		wxID_SPNCTRLPBGFXSELECTIONE1,
		wxID_SPLITTERBPREVIEWE1,
		wxID_BTNBPREVIEWE1,
		wxID_SPLITTERBAE1,
		wxID_TXTPHONEMEAE1,
		wxID_SPNCTRLPAGFXSELECTIONE1,
		wxID_SPLITTERAPREVIEWE1,
		wxID_BTNAPREVIEWE1,
		wxID_SPLITTERAE,
		wxID_TXTPHONEMEE1,
		wxID_SPNCTRLPEGFXSELECTIONE1,
		wxID_SPLITTEREPREVIEWE1,
		wxID_BTNEPREVIEWE1,
		wxID_SPLITTEREI,
		wxID_TXTPHONEMEIE1,
		wxID_SPNCTRLPIGFXSELECTIONE1,
		wxID_SPLITTERIPREVIEWE1,
		wxID_BTNIPREVIEWE1,
		wxID_SPLITTERIOE1,
		wxID_TXTPHONEMEOE1,
		wxID_SPNCTRLPOGFXSLECTIONE1,
		wxID_SPLITTEROPREVIEWE1,
		wxID_BTNOPREVIEWE1,
		wxID_WPEMOTION2PANEL,
		wxID_TXTGFXSELECTIONE2,
		wxID_SPLITTERTITLENOEMOTIONE2,
		wxID_CHCBNOEMOTIONE2,
		wxID_SPLITTERTITLEEDITE2,
		wxID_TXTPHONEMEPE2,
		wxID_SPNCTRLPPGFXSELECTIONE2,
		wxID_SPLITTERPPREVIEWE2,
		wxID_BTNPPREVIEWE2,
		wxID_SPLITTERPME2,
		wxID_TXTPHONEMEME2,
		wxID_SPNCTRLPMGFXSELECTIONE2,
		wxID_SPLITTERMPREVEIWE2,
		wxID_BTNMPREVIEWE2,
		wxID_SPLITTERMBE2,
		wxID_TXTPHONEMEBE2,
		wxID_SPNCTRLPBGFXSELECTIONE2,
		wxID_SPLITTERBPREVEIWE2,
		wxID_BTNBPREVIEWE2,
		wxID_SPLITTERBAE2,
		wxID_TXTPHONEMEAE2,
		wxID_SPNCTRLPAGFXSELECTIONE2,
		wxID_SPLITTERAPREVEIWE2,
		wxID_BTNAPREVIEWE2,
		wxID_SPLITTERPAEE2,
		wxID_TXTPHONEMEEE2,
		wxID_SPNCTRLPEGFXSELECTIONE2,
		wxID_SPLITTEREPREVEIWE2,
		wxID_BTNEPREVIEWE2,
		wxID_SPLITTEREIE2,
		wxID_TXTPHONEMEIE2,
		wxID_SPNCTRLPIGFXSELECTIONE2,
		wxID_SPLITTERIPREVEIWE2,
		wxID_BTNIPREVIEWE2,
		wxID_SPLITTERIOE2,
		wxID_TXTPHONEMEOE2,
		wxID_SPNCTRLPOGFXSELECTIONE2,
		wxID_SPLITTEROPREVEIWE2,
		wxID_BTNOPREVIEWE2,
		wxID_WPEMOTION3PANEL,
		wxID_TXTGFXSELECTIONE3,
		wxID_SPLITTERTITLENOEMOTIONE3,
		wxID_CHCBNOEMOTIONE3,
		wxID_SPLITTERTITLEEDITE3,
		wxID_TXTPHONEMEPE3,
		wxID_SPNCTRLPPGFXSELECTIONE3,
		wxID_SPLITTERPPREVIEWE3,
		wxID_BTNPPREVIEWE3,
		wxID_SPLITTERPME3,
		wxID_TXTPHONEMEME3,
		wxID_SPNCTRLPMGFXSELECTIONE3,
		wxID_SPLITTERMPREVEIWE3,
		wxID_BTNMPREVIEWE3,
		wxID_SPLITTERMBE3,
		wxID_TXTPHONEMEBE3,
		wxID_SPNCTRLPBGFXSELECTIONE3,
		wxID_SPLITTERBPREVEIWE3,
		wxID_BTNBPREVIEWE3,
		wxID_SPLITTERBAE3,
		wxID_TXTPHONEMEAE3,
		wxID_SPNCTRLPAGFXSELECTIONE3,
		wxID_SPLITTERAPREVEIWE3,
		wxID_BTNAPREVIEWE3,
		wxID_SPLITTERPAEE3,
		wxID_TXTPHONEMEEE3,
		wxID_SPNCTRLPEGFXSELECTIONE3,
		wxID_SPLITTEREPREVEIWE3,
		wxID_BTNEPREVIEWE3,
		wxID_SPLITTEREIE3,
		wxID_TXTPHONEMEIE3,
		wxID_SPNCTRLPIGFXSELECTIONE3,
		wxID_SPLITTERIPREVEIWE3,
		wxID_BTNIPREVIEWE3,
		wxID_SPLITTERIOE3,
		wxID_TXTPHONEMEOE3,
		wxID_SPNCTRLPOGFXSELECTIONE3,
		wxID_SPLITTEROPREVEIWE3,
		wxID_BTNOPREVIEWE3,
		wxID_WPEMOTION4PANEL,
		wxID_TXTGFXSELECTIONE4,
		wxID_SPLITTERTITLENOEMOTIONE4,
		wxID_CHCBNOEMOTIONE4,
		wxID_SPLITTERTITLEEDITE4,
		wxID_TXTPHONEMEPE4,
		wxID_SPNCTRLPPGFXSELECTIONE4,
		wxID_SPLITTERPPREVIEWE4,
		wxID_BTNPPREVIEWE4,
		wxID_SPLITTERPME4,
		wxID_TXTPHONEMEME4,
		wxID_SPNCTRLPMGFXSELECTIONE4,
		wxID_SPLITTERMPREVEIWE4,
		wxID_BTNMPREVIEWE4,
		wxID_SPLITTERMBE4,
		wxID_TXTPHONEMEBE4,
		wxID_SPNCTRLPBGFXSELECTIONE4,
		wxID_SPLITTERBPREVEIWE4,
		wxID_BTNBPREVIEWE4,
		wxID_SPLITTERBAE4,
		wxID_TXTPHONEMEAE4,
		wxID_SPNCTRLPAGFXSELECTIONE4,
		wxID_SPLITTERAPREVEIWE4,
		wxID_BTNAPREVIEWE4,
		wxID_SPLITTERPAEE4,
		wxID_TXTPHONEMEEE4,
		wxID_SPNCTRLPEGFXSELECTIONE4,
		wxID_SPLITTEREPREVEIWE4,
		wxID_BTNEPREVIEWE4,
		wxID_SPLITTEREIE4,
		wxID_TXTPHONEMEIE4,
		wxID_SPNCTRLPIGFXSELECTIONE4,
		wxID_SPLITTERIPREVEIWE4,
		wxID_BTNIPREVIEWE4,
		wxID_SPLITTERIOE4,
		wxID_TXTPHONEMEOE4,
		wxID_SPNCTRLPOGFXSELECTIONE4,
		wxID_SPLITTEROPREVEIWE4,
		wxID_BTNOPREVIEWE4,
		wxID_WPEMOTION5PANEL,
		wxID_TXTGFXSELECTIONE5,
		wxID_SPLITTERTITLENOEMOTIONE5,
		wxID_CHCBNOEMOTIONE5,
		wxID_SPLITTERTITLEEDITE5,
		wxID_TXTPHONEMEPE5,
		wxID_SPNCTRLPPGFXSELECTIONE5,
		wxID_SPLITTERPPREVIEWE5,
		wxID_BTNPPREVIEWE5,
		wxID_SPLITTERPME5,
		wxID_TXTPHONEMEME5,
		wxID_SPNCTRLPMGFXSELECTIONE5,
		wxID_SPLITTERMPREVEIWE5,
		wxID_BTNMPREVIEWE5,
		wxID_SPLITTERMBE5,
		wxID_TXTPHONEMEBE5,
		wxID_SPNCTRLPBGFXSELECTIONE5,
		wxID_SPLITTERBPREVEIWE5,
		wxID_BTNBPREVIEWE5,
		wxID_SPLITTERBAE5,
		wxID_TXTPHONEMEAE5,
		wxID_SPNCTRLPAGFXSELECTIONE5,
		wxID_SPLITTERAPREVEIWE5,
		wxID_BTNAPREVIEWE5,
		wxID_SPLITTERPAEE5,
		wxID_TXTPHONEMEEE5,
		wxID_SPNCTRLPEGFXSELECTIONE5,
		wxID_SPLITTEREPREVEIWE5,
		wxID_BTNEPREVIEWE5,
		wxID_SPLITTEREIE5,
		wxID_TXTPHONEMEIE5,
		wxID_SPNCTRLPIGFXSELECTIONE5,
		wxID_SPLITTERIPREVEIWE5,
		wxID_BTNIPREVIEWE5,
		wxID_SPLITTERIOE5,
		wxID_TXTPHONEMEOE5,
		wxID_SPNCTRLPOGFXSELECTIONE5,
		wxID_SPLITTEROPREVEIWE5,
		wxID_BTNOPREVIEWE5,
		wxID_VSBOTHERSSIZER,
		wxID_TXTFILLGRADUALLY,
		wxID_BTNFILLGRADUALLY,
		wxID_SPLITTERFILLCOPY,
		wxID_TXTCOPYFROMNORMAL,
		wxID_BTNCOPY,
		wxID_BTNEDIT,
		wxID_SPLITTEREDITCLOSE,
	};

	wxPanel* WP_MainPanel;
	wxStaticText* Txt_FilePath;
	wxTextCtrl* TxtCtrl_FilePath;
	wxStaticLine* SplitterFilePathExisting;
	wxStaticText* Txt_UseExisting;
	wxCheckBox* ChcB_UseExisting;
	wxStaticLine* SplitterUseExistingFile;
	wxChoice* ChC_UseExistingFile;
	wxStaticLine* SplitterUseExistingFileType;
	wxStaticText* Txt_FileType;
	wxChoice* ChC_FileType;
	wxStaticLine* SplitterFileTypeLoad;
	wxButton* Btn_LoadVerify;
	wxNotebook* NB_Emotions;
	wxPanel* WP_Emotion1Panel;
	wxStaticText* Txt_GFXSelectionE1;
	wxStaticLine* SplitterTitleNoEmotionE1;
	wxCheckBox* ChcB_NoEmotionE1;
	wxStaticLine* SplitterTitleEditE1;
	wxStaticText* Txt_PhonemePE1;
	wxSpinCtrl* SpnCtrl_PPGFXSelectionE1;
	wxStaticLine* SplitterPPReviewE1;
	wxButton* Btn_PPreviewE1;
	wxStaticLine* SplitterPME1;
	wxStaticText* Txt_PhonemeME1;
	wxSpinCtrl* SpnCtrl_PMGFXSelectionE1;
	wxStaticLine* SplitterMPreviewE1;
	wxButton* Btn_MPreviewE1;
	wxStaticLine* SplitterMBE1;
	wxStaticText* Txt_PhonemeBE1;
	wxSpinCtrl* SpnCtrl_PBGFXSelectionE1;
	wxStaticLine* SplitterBPreveiwE1;
	wxButton* Btn_BPreviewE1;
	wxStaticLine* SplitterBAE1;
	wxStaticText* Txt_PhonemeAE1;
	wxSpinCtrl* SpnCtrl_PAGFXSelectionE1;
	wxStaticLine* SplitterAPreviewE1;
	wxButton* Btn_APreviewE1;
	wxStaticLine* SplitterAEE1;
	wxStaticText* Txt_PhonemeE1;
	wxSpinCtrl* SpnCtrl_PEGFXSelectionE1;
	wxStaticLine* SplitterEPreviewE1;
	wxButton* Btn_EPreviewE1;
	wxStaticLine* SplitterEIE1;
	wxStaticText* Txt_PhonemeIE1;
	wxSpinCtrl* SpnCtrl_PIGFXSelectionE1;
	wxStaticLine* SplitterIPreviewE1;
	wxButton* Btn_IPreviewE1;
	wxStaticLine* SplitterIOE1;
	wxStaticText* Txt_PhonemeOE1;
	wxSpinCtrl* SpnCtrl_POGFXSelectionE1;
	wxStaticLine* SplitterOPreviewE1;
	wxButton* Btn_OPreviewE1;
	wxPanel* WP_Emotion2Panel;
	wxStaticText* Txt_GFXSelectionE2;
	wxStaticLine* SplitterTitleNoEmotionE2;
	wxCheckBox* ChcB_NoEmotionE2;
	wxStaticLine* SplitterTitleEditE2;
	wxStaticText* Txt_PhonemePE2;
	wxSpinCtrl* SpnCtrl_PPGFXSelectionE2;
	wxStaticLine* SplitterPPReviewE2;
	wxButton* Btn_PPreviewE2;
	wxStaticLine* SplitterPME2;
	wxStaticText* Txt_PhonemeME2;
	wxSpinCtrl* SpnCtrl_PMGFXSelectionE2;
	wxStaticLine* SplitterMPReviewE2;
	wxButton* Btn_MPreviewE2;
	wxStaticLine* SplitterMBE2;
	wxStaticText* Txt_PhonemeBE2;
	wxSpinCtrl* SpnCtrl_PBGFXSelectionE2;
	wxStaticLine* SplitterBPReviewE2;
	wxButton* Btn_BPreviewE2;
	wxStaticLine* SplitterBAE2;
	wxStaticText* Txt_PhonemeAE2;
	wxSpinCtrl* SpnCtrl_PAGFXSelectionE2;
	wxStaticLine* SplitterAPReviewE2;
	wxButton* Btn_APreviewE2;
	wxStaticLine* SplitterAEE2;
	wxStaticText* Txt_PhonemeEE2;
	wxSpinCtrl* SpnCtrl_PEGFXSelectionE2;
	wxStaticLine* SplitterEPReviewE2;
	wxButton* Btn_EPreviewE2;
	wxStaticLine* SplitterEIE2;
	wxStaticText* Txt_PhonemeIE2;
	wxSpinCtrl* SpnCtrl_PIGFXSelectionE2;
	wxStaticLine* SplitterIPReviewE2;
	wxButton* Btn_IPreviewE2;
	wxStaticLine* SplitterIOE2;
	wxStaticText* Txt_PhonemeOE2;
	wxSpinCtrl* SpnCtrl_POGFXSelectionE2;
	wxStaticLine* SplitterOPReviewE2;
	wxButton* Btn_OPreviewE2;
	wxPanel* WP_Emotion3Panel;
	wxStaticText* Txt_GFXSelectionE3;
	wxStaticLine* SplitterTitleNoEmotionE3;
	wxCheckBox* ChcB_NoEmotionE3;
	wxStaticLine* SplitterTitleEditE3;
	wxStaticText* Txt_PhonemePE3;
	wxSpinCtrl* SpnCtrl_PPGFXSelectionE3;
	wxStaticLine* SplitterPPReviewE3;
	wxButton* Btn_PPreviewE3;
	wxStaticLine* SplitterPME3;
	wxStaticText* Txt_PhonemeME3;
	wxSpinCtrl* SpnCtrl_PMGFXSelectionE3;
	wxStaticLine* SplitterMPReviewE3;
	wxButton* Btn_MPreviewE3;
	wxStaticLine* SplitterMBE3;
	wxStaticText* Txt_PhonemeBE3;
	wxSpinCtrl* SpnCtrl_PBGFXSelectionE3;
	wxStaticLine* SplitterBPReviewE3;
	wxButton* Btn_BPreviewE3;
	wxStaticLine* SplitterBAE3;
	wxStaticText* Txt_PhonemeAE3;
	wxSpinCtrl* SpnCtrl_PAGFXSelectionE3;
	wxStaticLine* SplitterAPReviewE3;
	wxButton* Btn_APreviewE3;
	wxStaticLine* SplitterAEE3;
	wxStaticText* Txt_PhonemeEE3;
	wxSpinCtrl* SpnCtrl_PEGFXSelectionE3;
	wxStaticLine* SplitterEPReviewE3;
	wxButton* Btn_EPreviewE3;
	wxStaticLine* SplitterEIE3;
	wxStaticText* Txt_PhonemeIE3;
	wxSpinCtrl* SpnCtrl_PIGFXSelectionE3;
	wxStaticLine* SplitterIPReviewE3;
	wxButton* Btn_IPreviewE3;
	wxStaticLine* SplitterIOE3;
	wxStaticText* Txt_PhonemeOE3;
	wxSpinCtrl* SpnCtrl_POGFXSelectionE3;
	wxStaticLine* SplitterOPReviewE3;
	wxButton* Btn_OPreviewE3;
	wxPanel* WP_Emotion4Panel;
	wxStaticText* Txt_GFXSelectionE4;
	wxStaticLine* SplitterTitleNoEmotionE4;
	wxCheckBox* ChcB_NoEmotionE4;
	wxStaticLine* SplitterTitleEditE4;
	wxStaticText* Txt_PhonemePE4;
	wxSpinCtrl* SpnCtrl_PPGFXSelectionE4;
	wxStaticLine* SplitterPPReviewE4;
	wxButton* Btn_PPreviewE4;
	wxStaticLine* SplitterPME4;
	wxStaticText* Txt_PhonemeME4;
	wxSpinCtrl* SpnCtrl_PMGFXSelectionE4;
	wxStaticLine* SplitterMPReviewE4;
	wxButton* Btn_MPreviewE4;
	wxStaticLine* SplitterMBE4;
	wxStaticText* Txt_PhonemeBE4;
	wxSpinCtrl* SpnCtrl_PBGFXSelectionE4;
	wxStaticLine* SplitterBPReviewE4;
	wxButton* Btn_BPreviewE4;
	wxStaticLine* SplitterBAE4;
	wxStaticText* Txt_PhonemeAE4;
	wxSpinCtrl* SpnCtrl_PAGFXSelectionE4;
	wxStaticLine* SplitterAPReviewE4;
	wxButton* Btn_APreviewE4;
	wxStaticLine* SplitterAEE4;
	wxStaticText* Txt_PhonemeEE4;
	wxSpinCtrl* SpnCtrl_PEGFXSelectionE4;
	wxStaticLine* SplitterEPReviewE4;
	wxButton* Btn_EPreviewE4;
	wxStaticLine* SplitterEIE4;
	wxStaticText* Txt_PhonemeIE4;
	wxSpinCtrl* SpnCtrl_PIGFXSelectionE4;
	wxStaticLine* SplitterIPReviewE4;
	wxButton* Btn_IPreviewE4;
	wxStaticLine* SplitterIOE4;
	wxStaticText* Txt_PhonemeOE4;
	wxSpinCtrl* SpnCtrl_POGFXSelectionE4;
	wxStaticLine* SplitterOPReviewE4;
	wxButton* Btn_OPreviewE4;
	wxPanel* WP_Emotion5Panel;
	wxStaticText* Txt_GFXSelectionE5;
	wxStaticLine* SplitterTitleNoEmotionE5;
	wxCheckBox* ChcB_NoEmotionE5;
	wxStaticLine* SplitterTitleEditE5;
	wxStaticText* Txt_PhonemePE5;
	wxSpinCtrl* SpnCtrl_PPGFXSelectionE5;
	wxStaticLine* SplitterPPReviewE5;
	wxButton* Btn_PPreviewE5;
	wxStaticLine* SplitterPME5;
	wxStaticText* Txt_PhonemeME5;
	wxSpinCtrl* SpnCtrl_PMGFXSelectionE5;
	wxStaticLine* SplitterMPReviewE5;
	wxButton* Btn_MPreviewE5;
	wxStaticLine* SplitterMBE5;
	wxStaticText* Txt_PhonemeBE5;
	wxSpinCtrl* SpnCtrl_PBGFXSelectionE5;
	wxStaticLine* SplitterBPReviewE5;
	wxButton* Btn_BPreviewE5;
	wxStaticLine* SplitterBAE5;
	wxStaticText* Txt_PhonemeAE5;
	wxSpinCtrl* SpnCtrl_PAGFXSelectionE5;
	wxStaticLine* SplitterAPReviewE5;
	wxButton* Btn_APreviewE5;
	wxStaticLine* SplitterAEE5;
	wxStaticText* Txt_PhonemeEE5;
	wxSpinCtrl* SpnCtrl_PEGFXSelectionE5;
	wxStaticLine* SplitterEPReviewE5;
	wxButton* Btn_EPreviewE5;
	wxStaticLine* SplitterEIE5;
	wxStaticText* Txt_PhonemeIE5;
	wxSpinCtrl* SpnCtrl_PIGFXSelectionE5;
	wxStaticLine* SplitterIPReviewE5;
	wxButton* Btn_IPreviewE5;
	wxStaticLine* SplitterIOE5;
	wxStaticText* Txt_PhonemeOE5;
	wxSpinCtrl* SpnCtrl_POGFXSelectionE5;
	wxStaticLine* SplitterOPReviewE5;
	wxButton* Btn_OPreviewE5;
	wxStaticText* Txt_FillGradually;
	wxButton* Btn_FillGradually;
	wxStaticLine* SplitterFillCopy;
	wxStaticText* Txt_CopyFromNormal;
	wxButton* Btn_Copy;
	wxButton* Btn_Edit;
	wxStaticLine* SplitterEditClose;
	wxButton* Btn_Close;

public:

	DG_AddEditDef(wxWindow* parent, wxWindowID id = wxID_DGADDEDITDEF, const wxString& title = _("Upravit záznam v .def"), const wxPoint& pos = wxDefaultPosition, const wxSize& size = wxSize(390, 785), long style = wxDEFAULT_DIALOG_STYLE);

	~DG_AddEditDef();

};
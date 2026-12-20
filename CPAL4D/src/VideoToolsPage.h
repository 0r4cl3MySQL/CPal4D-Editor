#pragma once

#include <wx/artprov.h>
#include <wx/xrc/xmlres.h>
#include <wx/intl.h>
#include <wx/listctrl.h>
#include <wx/gdicmn.h>
#include <wx/font.h>
#include <wx/colour.h>
#include <wx/settings.h>
#include <wx/string.h>
#include <wx/button.h>
#include <wx/bitmap.h>
#include <wx/image.h>
#include <wx/icon.h>
#include <wx/statline.h>
#include <wx/sizer.h>
#include <wx/statbox.h>
#include <wx/stattext.h>
#include <wx/textctrl.h>
#include <wx/spinctrl.h>
#include <wx/checkbox.h>
#include <wx/choice.h>
#include <wx/slider.h>
#include <wx/panel.h>

///////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
/// Class P_VideoToolsPanel
///////////////////////////////////////////////////////////////////////////////
class P_VideoToolsPanel : public wxPanel
{
private:

protected:
	enum
	{
		wxID_PVIDEOTOOLSPANEL = 9550,
		wxID_WPMAINPANEL,
		wxID_VSBCLIPS,
		wxID_LSTCTRLCLIPS,
		wxID_BTNADDVIDEOTRACK,
		wxID_BTNADDAUDIOTRACK,
		wxID_BTNADDEFFECTTRACK,
		wxID_BTNREMOVECLIP,
		wxID_SPLITTERADDMOVECLIP,
		wxID_BTNMOVECLIPUP,
		wxID_BTNMOVECLIPDOWN,
		wxID_SPLITTERMOVEADDTRACK,
		wxID_BTNADDTRACK,
		wxID_VSBCLIPPROPERTIES,
		wxID_TXTCLIPNAME,
		wxID_TXTCTRLCLIPNAME,
		wxID_SPLITTERCLIPNAMEPOS,
		wxID_TXTCLIPPOS,
		wxID_SPNCTRLDCLIPPOS,
		wxID_SPLITTERCLIPPOSTIME,
		wxID_TXTCLIPTIME,
		wxID_SPNCTRLDCLIPTIME,
		wxID_SPLITTERCLIPPOSPLAY,
		wxID_TXTCLIPSPEED,
		wxID_SPNCTRLCLIPSPEED,
		wxID_TXTCLIPSPEEDPERCENT,
		wxID_SPLITTERTXTSPEEDREVERSE,
		wxID_CHCBPLAYREVERSE,
		wxID_SPLITTERPLAYSPEEDBLENDMODE,
		wxID_TXTBLEDNSPEED,
		wxID_CHCBLENDMODE,
		wxID_VSBTRANSFORMS,
		wxID_TXTXPOS,
		wxID_SLDXPOS,
		wxID_SPLITTERXYPOS,
		wxID_TXTYPOS,
		wxID_SLDYPOS,
		wxID_SPLITTERYPOSXSIZE,
		wxID_TXTXSIZE,
		wxID_SLDXSIZE,
		wxID_SPLITTERXYSIZE,
		wxID_TXTYSIZE,
		wxID_SLDYSIZE,
		wxID_SPLITTERYPOSROTATION,
		wxID_TXTROTATION,
		wxID_SPNCTRLROTATION,
		wxID_SPLITTEROTATIONCONSTRAINS,
		wxID_CHCBROTATION,
		wxID_SPLITTEROTATIONCONTROLS,
		wxID_BTNRESETTRANSFORMS,
		wxID_VSBCOLORGRADING,
		wxID_TXTEXPOSURE,
		wxID_SLDEXPOSURE,
		wxID_SPLITTEREXPCON,
		wxID_TXTCONTRAST,
		wxID_SLDCONTRAST,
		wxID_SPLITTERCONSAT,
		wxID_TXTSATURATION,
		wxID_SLDSATURATION,
		wxID_SPLITTERSATGAM,
		wxID_TXTGAMMA,
		wxID_SLDGAMMA,
		wxID_SPLITTERGAMTEM,
		wxID_TXTTEMP,
		wxID_SLDTEMP,
		wxID_SPLITTERTEMTIN,
		wxID_TXTTINT,
		wxID_SLDTINT,
		wxID_SPLITTERTINCONTROLS,
		wxID_BTNRESETCOLORS,
		wxID_VSBEFFECTS,
		wxID_TXTFADEIN,
		wxID_SPNCTRLDFADEIN,
		wxID_SPLITTERFADEINOUT,
		wxID_TXTFADEOUT,
		wxID_SPNCTRLDFADEOUT,
		wxID_SPLITTERFADEOUTTRANSFORM,
		wxID_TXTTRANSITIONS,
		wxID_CHCTRANSITIONS,
		wxID_SPLITTERTRANSFORMADDEFFECT,
		wxID_BTNADDEFFECT,
		wxID_VSBAUDIO,
		wxID_TXTVOLUME,
		wxID_SLDVOLUME,
		wxID_SPLITTERVOLUMEBALANCE,
		wxID_TXTBALANCE,
		wxID_SLDBALANCE,
		wxID_SPLITTERBALANCEMUTE,
		wxID_CHCBMUTETRACK,
		wxID_SPLITTERMUTEREPLACESOUND,
		wxID_BTNREPLACESOUND,
		wxID_SPLITTERREPLACESPLITAUDIO,
		wxID_BTNSPLITSOUNDFROMVID,
		wxID_VSBEXPORT,
		wxID_TXTRESOLUTION,
		wxID_CHCRESOLUTION,
		wxID_SPLITTERRESOLUTIONFPS,
		wxID_TXTFPS,
		wxID_CHCFPS,
		wxID_SPLITTERFPSCODEC,
		wxID_TXTCODEC,
		wxID_CHCCODEC,
		wxID_SPLITTERCODECQUALITY,
		wxID_TXTQUALITY,
		wxID_SLDQUALITY,
		wxID_SPLITTERQUALITYEXPORT,
		wxID_BTNEXPORT,
	};


public:
	wxPanel* WP_MainPanel;
	wxListCtrl* LstCtrl_Clips;
	wxButton* Btn_AddVideoTrack;
	wxButton* Btn_AddAudioTrack;
	wxButton* Btn_AddEffectTrack;
	wxStaticLine* SplitterAddRemoveClip;
	wxButton* Btn_RemoveClip;
	wxStaticLine* SplitterAddMoveClip;
	wxButton* Btn_MoveClipUp;
	wxButton* Btn_MoveClipDown;
	wxStaticLine* SplitterMoveAddTrack;
	wxButton* Btn_AddTrack;
	wxStaticText* Txt_ClipName;
	wxTextCtrl* TxtCtrl_ClipName;
	wxStaticLine* SplitterClipNamePos;
	wxStaticText* Txt_ClipPos;
	wxSpinCtrlDouble* SpnCtrlD_ClipPos;
	wxStaticLine* SplitterClipPosTime;
	wxStaticText* Txt_ClipTime;
	wxSpinCtrlDouble* SpnCtrlD_ClipTime;
	wxStaticLine* SplitterClipPosPlay;
	wxStaticText* Txt_ClipSpeed;
	wxSpinCtrl* SpnCtrl_ClipSpeed;
	wxStaticText* Txt_ClipSpeedPercent;
	wxStaticLine* SplitterTxtSpeedReverse;
	wxCheckBox* ChcB_PlayReverse;
	wxStaticLine* SplitterPlaySpeedBlendMode;
	wxStaticText* Txt_BlendSpeed;
	wxChoice* ChC_BlendMode;
	wxStaticText* Txt_XPos;
	wxSlider* Sld_XPos;
	wxStaticLine* SplitterXYPos;
	wxStaticText* Txt_YPos;
	wxSlider* Sld_YPos;
	wxStaticLine* SplitterYPosXSize;
	wxStaticText* Txt_XSize;
	wxSlider* Sld_XSize;
	wxStaticLine* SplitterXYSize;
	wxStaticText* Txt_YSize;
	wxSlider* Sld_YSize;
	wxStaticLine* SplitterYPosRotation;
	wxStaticText* Txt_Rotation;
	wxSpinCtrl* SpnCtrl_Rotation;
	wxStaticLine* SplitterRotationConstrains;
	wxCheckBox* ChcB_Rotation;
	wxStaticLine* SplitterRotationControls;
	wxButton* Btn_ResetTransforms;
	wxStaticText* Txt_Exposure;
	wxSlider* Sld_Exposure;
	wxStaticLine* SplitterExpCon;
	wxStaticText* Txt_Contrast;
	wxSlider* Sld_Contrast;
	wxStaticLine* SplitterConSat;
	wxStaticText* Txt_Saturation;
	wxSlider* Sld_Saturation;
	wxStaticLine* SplitterSatGam;
	wxStaticText* Txt_Gamma;
	wxSlider* Sld_Gamma;
	wxStaticLine* SplitterGamTem;
	wxStaticText* Txt_Temp;
	wxSlider* Sld_Temp;
	wxStaticLine* SplitterTemTin;
	wxStaticText* Txt_Tint;
	wxSlider* Sld_Tint;
	wxStaticLine* SplitterTinControls;
	wxButton* Btn_ResetColors;
	wxStaticText* Txt_FadeIn;
	wxSpinCtrlDouble* SpnCtrlD_FadeIn;
	wxStaticLine* SplitterFadeInOut;
	wxStaticText* Txt_FadeOut;
	wxSpinCtrlDouble* SpnCtrlD_FadeOut;
	wxStaticLine* SplitterFadeOutTransform;
	wxStaticText* Txt_Transitions;
	wxChoice* ChC_Transitions;
	wxStaticLine* SplitterTransformAddEffect;
	wxButton* Btn_AddEffect;
	wxStaticText* Txt_Volume;
	wxSlider* Sld_Volume;
	wxStaticLine* SplitterVolumeBalance;
	wxStaticText* Txt_Balance;
	wxSlider* Sld_Balance;
	wxStaticLine* SplitterBalanceMute;
	wxCheckBox* ChcB_MuteTrack;
	wxStaticLine* SplitterMuteReplaceSound;
	wxButton* Btn_ReplaceSound;
	wxStaticLine* SplitterReplaceSplitAudio;
	wxButton* Btn_SplitSoundFromVid;
	wxStaticText* Txt_Resolution;
	wxChoice* ChC_Resolution;
	wxStaticLine* SplitterResolutionFPS;
	wxStaticText* Txt_Fps;
	wxChoice* ChC_Fps;
	wxStaticLine* SplitterFPSCodec;
	wxStaticText* Txt_Codec;
	wxChoice* ChC_Codec;
	wxStaticLine* SplitterCodecQuality;
	wxStaticText* Txt_Quality;
	wxSlider* Sld_Quality;
	wxStaticLine* SplitterQualityExport;
	wxButton* Btn_Export;

	P_VideoToolsPanel(wxWindow* parent, wxWindowID id = wxID_PVIDEOTOOLSPANEL, const wxPoint& pos = wxDefaultPosition, const wxSize& size = wxSize(-1, -1), long style = wxTAB_TRAVERSAL, const wxString& name = wxEmptyString);

	~P_VideoToolsPanel();

};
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
#include <wx/stattext.h>
#include <wx/statline.h>
#include <wx/sizer.h>
#include <wx/statbox.h>
#include <wx/spinctrl.h>
#include <wx/bmpbuttn.h>
#include <wx/panel.h>
#include <wx/checkbox.h>
#include <wx/choice.h>
#include <wx/slider.h>
#include <wx/simplebook.h>

///////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
/// Class P_GfxToolsPanel
///////////////////////////////////////////////////////////////////////////////
class P_GfxToolsPanel : public wxPanel
{
private:

protected:
	enum
	{
		wxID_PGFXTOOLSPANEL = 1800,
		wxID_VSBLAYERS,
		wxID_LSTCTRLLAYERS,
		wxID_BTNMOVEUPLAYER,
		wxID_SPLITTERMOVEUPDOWN,
		wxID_BTNMOVEDOWNLAYER,
		wxID_SPLITTERMOVEDOWNMERGE,
		wxID_BTNMERGELAYER,
		wxID_BTNADDLAYER,
		wxID_SPLITTERADDREMOVE,
		wxID_BTNREMOVELAYER,
		wxID_VSBTOOLSSIZER,
		wxID_SBTOOLSNOTEBOOK,
		wxID_WPSELECTP1PAGE,
		wxID_TXTXOFFSETTITLE,
		wxID_SPNCTRLXOFFSET,
		wxID_SPLITTERXYOFFSET,
		wxID_TXTYOFFSETTITLE,
		wxID_SPNCTRYOFFSET,
		wxID_SPLITTERRESETXOFFSET,
		wxID_BTNRESETOFFSET,
		wxID_HSBALLIGNSIZER,
		wxID_BTNPALLIGNHLEFT,
		wxID_BTNPALLIGNHCENTER,
		wxID_BTNPALLIGNHRIGHT,
		wxID_SPLITTERLEFTCENTER,
		wxID_BTNPALLIGNCENTERALL,
		wxID_SPLITTERCENTERRIGHT,
		wxID_BTNPALLIGNVTOP,
		wxID_BTNPALLIGNVCENTER,
		wxID_BTNPALLIGNVBOTTOM,
		wxID_WPFREETRANSFORMP2PAGE,
		wxID_TXTXCENTER,
		wxID_SPNCTRLXCENTER,
		wxID_SPLITTERXYCENTER,
		wxID_TXTYCENTER,
		wxID_SPNCTRLYCENTER,
		wxID_BTNRESETCENTER,
		wxID_VSBSCALESIZER,
		wxID_TXTWIDTHTITLE,
		wxID_SPNCTRLDWIDTH,
		wxID_SPLITTERWIDTHHEIGHT,
		wxID_TXTHEIGHTTITLE,
		wxID_SPNCTRLDHEIGHT,
		wxID_SPLITTERSCALELOCK,
		wxID_CHBKEEPASPECTRATIO,
		wxID_VSBROTATIONANDSKEW,
		wxID_TXTROTATIONTITLE,
		wxID_SPNCTRLROTATION,
		wxID_SPLITTERROTATIONSKEWX,
		wxID_TXTSKEWXTITLE,
		wxID_SPNCTRLSKEWXSCALE,
		wxID_SPLITTERSKEWXY,
		wxID_TXTSKEWYTITLE,
		wxID_SPNCTRLSKEWYSCALE,
		wxID_TXTRENDERMODETITLE,
		wxID_CHCRENDERMODE,
		wxID_SPLITTERRENDERMODECONTROLS,
		wxID_BTNCONFIRMTRANSFORM,
		wxID_SPLITTERCONFIRMCANCEL,
		wxID_WPMARWUEEP3PAGE,
		wxID_TXTSELECTIONMODETITLE,
		wxID_CHCSELECTIONMODE,
		wxID_WPMAGICWANDP4PAGE,
		wxID_TXTWANDTOLERANCETITLE,
		wxID_SPNCTRLWANDTOLERANCE,
		wxID_SPLITTERWANDTOLERANCESIMILAR,
		wxID_CHBONLYSIMILAR,
		wxID_WPBRUSHP5PAGE,
		wxID_TXTBRUSHTYPETITLE,
		wxID_CHCBRUSHTYPE,
		wxID_SPLITTERBRUSHTYPESIZE,
		wxID_TXTBRUUSHSIZETITLE,
		wxID_SLDBRUSHSIZE,
		wxID_SPLITTERSIZEHARDNESS,
		wxID_TXTBRUSHHARDNESSTITLE,
		wxID_SLDBRUSHHARDNESS,
		wxID_SPLITTERHARDNESSOPACITY,
		wxID_TXTBRUSHOPACITYTITLE,
		wxID_SLDBRUSHOPACITY,
		wxID_WPERASEP6PAGE,
		wxID_TXTERASEBRUSHTYPETITLE,
		wxID_CHCERASEBRUSHTYPE,
		wxID_SPLITTERBERASERUSHTYPESIZE,
		wxID_TXTERASEBRUUSHSIZETITLE,
		wxID_SLDERASEBRUSHSIZE,
		wxID_SPLITTERERASESIZEHARDNESS,
		wxID_TXTERASEBRUSHHARDNESSTITLE,
		wxID_SLDERASEBRUSHHARDNESS,
		wxID_SPLITTERERASEHARDNESSOPACITY,
		wxID_TXTERASEBRUSHOPACITYTITLE,
		wxID_SLDERASEBRUSHOPACITY,
		wxID_WP_HEALINGBRUSHP7PANEL,
		wxID_TXTHEALTYPETITLE,
		wxID_CHCHEALTYPE,
		wxID_SPLITTERHEALTYPELOOK,
		wxID_CHCHEALBRUSHTYPE,
		wxID_SPLITTERHEALTYPESIZE,
		wxID_TXTHEALBRUSHSIZETITLE,
		wxID_SLDHEALBRUSHSIZE,
		wxID_SPLITTERHEALSIZEHARDNESS,
		wxID_TXTHEALBRUSHHARDNESSTITLE,
		wxID_SLDHEALBRUSHHARDNESS,
		wxID_SPLITTERHEALHARDNESSOPACITY,
		wxID_TXTHAELOPACITYTITLE,
		wxID_SLDHEALOPACITY,
		wxID_WPCLONESTAMPP8PAGE,
		wxID_TXTCLONEBRUSHTYPETITLE,
		wxID_CHCCLONEBRUSHTYPE,
		wxID_SPLITTERCLONETYPESIZE,
		wxID_TXTCLONESIZETITLE,
		wxID_SLDCLONEBRUSHSIZE,
		wxID_SPLITTERCLONEBRUSHSIZEHARDNESS,
		wxID_TXTCLONEBRUSHHARDNESSTITLE,
		wxID_SLDCLONEBRUSHHARDNESS,
		wxID_SPLITTERCLONEBRUSHHARDNESSOPACITY,
		wxID_TXTCLONEBRUSHOPACITYTITLE,
		wxID_SLDCLONEBRUSHOPACITY,
		wxID_WPEXEDROPPERP9PAGE,
		wxID_TXTMATRIXTITLE,
		wxID_CHCMATRIX,
		wxID_FLOODFILLP10PAGE,
		wxID_TXTFLOODTOLERANCETITLE,
		wxID_SLDFLOODTOLERANCE,
		wxID_SPLITTERFLOODTOLERANCESIZER,
		wxID_CHBSIMILAR,
		wxID_WPEMPTYP11PAGE,
		wxID_TXTEMPTYTEXT,
		wxID_VSBCOLOR,
		wxID_WPCOLOR,
		wxID_VSBGRID,
		wxID_CHCBSHOWGRID,
		wxID_CHCBSNAPGRID,
		wxID_SPLITTERSNAPGRIDSIZE,
		wxID_TXTGRIDSIZETITLE,
		wxID_SLDGRIDSIZE,
	};


public:
	wxListCtrl* LstCtrl_Layers;
	wxButton* Btn_MoveUpLayer;
	wxStaticText* SplitterMoveUpDown;
	wxButton* Btn_MoveDownLayer;
	wxStaticLine* SplitterMoveDownMerge;
	wxButton* Btn_MergeLayer;
	wxButton* Btn_AddLayer;
	wxStaticLine* SplitterAddRemove;
	wxButton* Btn_RemoveLayer;
	wxSimplebook* SB_ToolsNotebook;
	wxPanel* WP_SelectP1Panel;
	wxStaticText* Txt_XOffsetTitle;
	wxSpinCtrl* SpnCtrl_XOffset;
	wxStaticLine* SplitterXYOffset;
	wxStaticText* Txt_YOffsetTitle;
	wxSpinCtrl* SpnCtrl_YOffset;
	wxStaticLine* SplitterResetXOffset;
	wxButton* Btn_ResetOffset;
	wxBitmapButton* BtnP_AllignHLeft;
	wxBitmapButton* BtnP_AllignHCenter;
	wxBitmapButton* BtnP_AllignHRight;
	wxStaticLine* SplitterLeftCenter;
	wxBitmapButton* BtnP_AllignCenterAll;
	wxStaticLine* SplitterCenterRight;
	wxBitmapButton* BtnP_AllignVTop;
	wxBitmapButton* BtnP_AllignVCenter;
	wxBitmapButton* BtnP_AllignVBottom;
	wxPanel* WP_FreeTransformP2Panel;
	wxStaticText* Txt_XCenter;
	wxSpinCtrl* SpnCtrl_XCenter;
	wxStaticLine* SplitterXYCenter;
	wxStaticText* Txt_YCenter;
	wxSpinCtrl* SpnCtrl_YCenter;
	wxStaticLine* SplitterResetXOffset1;
	wxButton* Btn_ResetCenter;
	wxStaticText* Txt_WidthTitle;
	wxSpinCtrlDouble* SpnCtrlD_Width;
	wxStaticLine* SplitterWidthHeight;
	wxStaticText* Txt_HeightTitle;
	wxSpinCtrlDouble* SpnCtrlD_Height;
	wxStaticLine* SplitterScaleLock;
	wxCheckBox* ChB_KeepAspectRatio;
	wxStaticText* Txt_RotationTitle;
	wxSpinCtrl* SpnCtrl_Rotation;
	wxStaticLine* SplitterRotationSkewX;
	wxStaticText* Txt_SkewXTitle;
	wxSpinCtrl* SpnCtrl_SkewXScale;
	wxStaticLine* SplitterSkewXY;
	wxStaticText* Txt_SkewYTitle;
	wxSpinCtrl* SpnCtrl_SkewYScale;
	wxStaticText* Txt_RenderModeTitle;
	wxChoice* ChC_RenderMode;
	wxStaticLine* SplitterRenderModeControls;
	wxButton* Btn_ConfirmTransform;
	wxStaticLine* SplitterConfirmCancel;
	wxButton* Btn_CancelTransform;
	wxPanel* WP_MarqueeP3Page;
	wxStaticText* Txt_SelectionModeTitle;
	wxChoice* ChC_SelectionMode;
	wxPanel* WP_MagicWandP4Page;
	wxStaticText* Txt_WandToleranceTitle;
	wxSpinCtrl* SpnCtrl_WandTolerance;
	wxStaticLine* SplitterWandToleranceSimilar;
	wxCheckBox* ChB_OnlySimilar;
	wxPanel* WP_BrushP5Page;
	wxStaticText* Txt_BrushTypeTitle;
	wxChoice* ChC_BrushType;
	wxStaticLine* SplitterBrushTypeSizer;
	wxStaticText* Txt_BrushSizeTitle;
	wxSlider* Sld_BrushSize;
	wxStaticLine* SplitterSizeHardness;
	wxStaticText* Txt_BrushHardnessTitle;
	wxSlider* Sld_BrushHardness;
	wxStaticLine* SplitterHardnessOpacity;
	wxStaticText* Txt_BrushOpacityTitle;
	wxSlider* Sld_BrushOpacity;
	wxPanel* WP_EraseP6Page;
	wxStaticText* Txt_EraseBrushTypeTitle;
	wxChoice* ChC_EraseBrushType;
	wxStaticLine* SplitterEraseBrushTypeSizer;
	wxStaticText* Txt_EraseBrushSizeTitle;
	wxSlider* Sld_EraseBrushSize;
	wxStaticLine* SplitterEraseSizeHardness;
	wxStaticText* Txt_EraseBrushHardnessTitle;
	wxSlider* Sld_EraseBrushHardness;
	wxStaticLine* SplitterEraseHardnessOpacity;
	wxStaticText* Txt_EraseBrushOpacityTitle;
	wxSlider* Sld_EraseBrushOpacity;
	wxPanel* WP_HealingBrushP7Panel;
	wxStaticText* Txt_HealTypeTitle;
	wxChoice* ChC_HealType;
	wxStaticLine* SplitterHealTypeLook;
	wxChoice* ChC_HealBrushType;
	wxStaticLine* SplitterHealTypeSize;
	wxStaticText* Txt_HealBrushSizeTitle;
	wxSlider* Sld_HealBrushSize;
	wxStaticLine* SplitterHealSizeHardness;
	wxStaticText* Txt_HealBrushHardnessTitle;
	wxSlider* Sld_HealBrushHardness;
	wxStaticLine* SplitterHealHardnessOpacity;
	wxStaticText* Txt_HealOpacityTitle;
	wxSlider* Sld_HealOpacity;
	wxPanel* WP_CloneStampP8Page;
	wxStaticText* Txt_CloneBrushTypeTitle;
	wxChoice* ChC_CloneBrushType;
	wxStaticLine* SplitterCloneTypeSize;
	wxStaticText* Txt_CloneSizeTitle;
	wxSlider* Sld_CloneBrushSize;
	wxStaticLine* SplitterCloneBrushSizeHardness;
	wxStaticText* Txt_CloneBrushHardnessTitle;
	wxSlider* Sld_CloneBrushHardness;
	wxStaticLine* SplitterCloneBrushHardnessOpacity;
	wxStaticText* Txt_CloneBrushOpacityTitle;
	wxSlider* Sld_CloneBrushOpacity;
	wxPanel* WP_EyeDropperP9Page;
	wxStaticText* Txt_MatrixTitle;
	wxChoice* ChC_Matrix;
	wxPanel* WP_FloodFillP10Page;
	wxStaticText* Txt_FloodToleranceTitle;
	wxSlider* Sld_FloodTolerance;
	wxStaticLine* SplitterFloodToleranceSimilar;
	wxCheckBox* ChB_Similar;
	wxPanel* WP_EmptyP11Page;
	wxStaticText* Txt_EmptyText;
	wxPanel* WP_Color;
	wxCheckBox* ChcB_ShowGrid;
	wxCheckBox* ChcB_SnapGrid;
	wxStaticLine* SplitterSnapGridSize;
	wxStaticText* Txt_GridSizeTitle;
	wxSlider* Sld_GridSize;

	P_GfxToolsPanel(wxWindow* parent, wxWindowID id = wxID_PGFXTOOLSPANEL, const wxPoint& pos = wxDefaultPosition, const wxSize& size = wxSize(-1, -1), long style = wxTAB_TRAVERSAL, const wxString& name = wxEmptyString);

	~P_GfxToolsPanel();

};
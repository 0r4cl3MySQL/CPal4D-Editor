#pragma once

#include <wx/artprov.h>
#include <wx/xrc/xmlres.h>
#include <wx/intl.h>
#include <wx/string.h>
#include <wx/bitmap.h>
#include <wx/image.h>
#include <wx/icon.h>
#include <wx/menu.h>
#include <wx/gdicmn.h>
#include <wx/font.h>
#include <wx/colour.h>
#include <wx/settings.h>
#include <wx/toolbar.h>
#include <wx/stattext.h>
#include <wx/treectrl.h>
#include <wx/sizer.h>
#include <wx/panel.h>
#include <wx/statline.h>
#include <wx/richtext/richtextctrl.h>
#include <wx/simplebook.h>
#include <wx/propgrid/propgrid.h>
#include <wx/propgrid/advprops.h>
#include <wx/scrolwin.h>
#include <wx/listctrl.h>
#include <wx/choice.h>
#include <wx/statbox.h>
#include <wx/notebook.h>
#include <wx/statusbr.h>
#include <wx/frame.h>

///////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
/// Class MainFrame
///////////////////////////////////////////////////////////////////////////////
class MainFrame : public wxFrame
{
private:

protected:
	enum
	{
		wxID_MAINFRAME = 1000,
		wxID_MENUBAR,
		wxID_QUIT,
		wxID_UNPACKGAMERES,
		wxID_UNPACKSOUNDRES,
		wxID_MIUNPACKPATCHRES,
		wxID_EXPORTGAMERES,
		wxID_EXPORTSOUNDRES,
		wxID_MIPACKPATCHRES,
		wxID_EXPORTSELECTED,
		wxID_MIPACKANDCOPY,
		wxID_MIPACKANDPLAY,
		wxID_MIPLAY,
		wxID_MIINSTALLWEBSCORE,
		wxID_SAVEEDITOR,
		wxID_HISTORY,
		wxID_MICURIOSITES,
		wxID_TOOLBAR,
		wxID_MTUNPACKPATCHRES,
		wxID_PACKGAMERES,
		wxID_PACKSOUNDRES,
		wxID_MTPACKPATCHRES,
		wxID_MTPACKANDCOPY,
		wxID_MTPACKANDPLAY,
		wxID_MTPLAY,
		wxID_MTUNDO,
		wxID_MTREDO,
		wxID_MTINSTALLWEBSCORE,
		wxID_VPREFTREE,
		wxID_TXTRESTITLE,
		wxID_TCTRLRESTREE,
		wxID_SPLITTERRESFILEEDITOR,
		wxID_VPEDITOR,
		wxID_TXTEDITORTITLE,
		wxID_SBEDITORWINDOWBOOK,
		wxID_WELCOMESCREEN,
		wxID_ROOMSCREEN,
		wxID_ROMTOOLBAR,
		wxID_ROMTEDIT,
		wxID_ROM_SHOW_BCK,
		wxID_ROM_SHOW_SPR,
		wxID_ROM_SHOW_CBX,
		wxID_ROM_SHOW_PTH,
		wxID_ROM_SHOW_ANS,
		wxID_ROM_SHOW_FLT,
		wxID_ROM_SHOW_LAY,
		wxID_ROM_SHOW_COLL_LIST,
		wxID_SHOW_PTH_POLYGONS,
		wxID_ROM_SHOW_SPR_LIST,
		wxID_ROMTCAMERATEST,
		wxID_ROMTREVERTCHANGES,
		wxID_ROMTSAVE,
		wxID_ROM_SHOW_RAW,
		wxID_MGA0TBGMINIGAMEASSEMBLY0TOOLBAR,
		wxID_MGA0TEXIT,
		wxID_MGA0TSELECT,
		wxID_MGA0TBRUSH,
		wxID_MGA0TERASE,
		wxID_MGA0TFILL,
		wxID_MGA0TRECTANGLETOOL,
		wxID_MGA0TEYEDROPPER,
		wxID_MGA0TPLACEENTIT,
		wxID_MGA0TLINKTELEPORT,
		wxID_MGA0TSHOWGRID,
		wxID_MGA0TSNAPTOGRID,
		wxID_MGA0TREVERTCHANGES,
		wxID_MGA0TSAVE,
		wxID_MGA1TBGMINIGAMEASSEMBLY1TOOLBAR,
		wxID_MGA1TEXIT,
		wxID_MGA1TSELECT,
		wxID_MGA1TBRUSH,
		wxID_MGA1TERASE,
		wxID_MGA1TFILL,
		wxID_MGA1TRECTANGLETOOL,
		wxID_MGA1TEYEDROPPER,
		wxID_MGA1TPLACEENTIT,
		wxID_MGA1TDRAWPATH,
		wxID_MGA1TSHOWGRID,
		wxID_MGA1TSNAPTOGRID,
		wxID_MGA1TREVERTCHANGES,
		wxID_MGA1TSAVE,
		wxID_MGA2TBGMINIGAMEASSEMBLY2TOOLBAR,
		wxID_MGA2TEXIT,
		wxID_MGA2TSELECT,
		wxID_MGA2TBRUSH,
		wxID_MGA2TERASE,
		wxID_MGA2TFILL,
		wxID_MGA2TRECTANGLETOOL,
		wxID_MGA2TEYEDROPPER,
		wxID_MGA2TPLACEENTIT,
		wxID_MGA2TSHOWGRID,
		wxID_MGA2TSNAPTOGRID,
		wxID_MGA2TREVERTCHANGES,
		wxID_MGA2TSAVE,
		wxID_MGA3TBGMINIGAMEASSEMBLY3TOOLBAR,
		wxID_MGA3TEXIT,
		wxID_MGA3TSELECT,
		wxID_MGA3TBRUSH,
		wxID_MGA3TERASE,
		wxID_MGA3TFILL,
		wxID_MGA3TRECTANGLETOOL,
		wxID_MGA3TEYEDROPPER,
		wxID_MGA3TPLACEENTIT,
		wxID_MGA3TLINKOBJECTS,
		wxID_MGA3TLINKENTITE,
		wxID_MGA3TLINKANDS,
		wxID_MGA3TSHOWGRID,
		wxID_MGA3TSNAPTOGRID,
		wxID_MGA3TREVERTCHANGES,
		wxID_MGA3TSAVE,
		wxID_ATOMIXTOOLBAR,
		wxID_ATXTEXIT,
		wxID_ATXTSELECT,
		wxID_ATXTBRUSH,
		wxID_ATXTERASE,
		wxID_ATXTFILL,
		wxID_ATXTRECTANGLETOOL,
		wxID_ATXTEYEDROPPER,
		wxID_ATXTPLACEATOM,
		wxID_ATXTLINKATOMS,
		wxID_ATXTSHOWGRID,
		wxID_ATXTSNAPTOGRID,
		wxID_ATXTREVERTCHANGES,
		wxID_ATXTSAVE,
		wxID_LOCTBLOCOTOOLBAR,
		wxID_LOCTEXIT,
		wxID_LOCTSELECT,
		wxID_LOCTBRUSH,
		wxID_LOCTERASE,
		wxID_LOCTFILL,
		wxID_LOCTRECTANGLETOOL,
		wxID_LOCTEYEDROPPER,
		wxID_LOCTSHOWGRID,
		wxID_LOCTSNAPTOGRID,
		wxID_LOCTREVERTCHANGES,
		wxID_LOCTSAVE,
		wxID_UGHTBUGHTOOLBAR,
		wxID_UGHTEXIT,
		wxID_UGHTSELECT,
		wxID_UGHTBRUSH,
		wxID_UGHTERASE,
		wxID_UGHTFILL,
		wxID_UGHTRECTANGLETOOL,
		wxID_UGHTEYEDROPPER,
		wxID_UGHTPERSONMODE,
		wxID_UGHTDRAWBUBLES,
		wxID_UGHTSHOWGRID,
		wxID_UGHTSNAPTOGRID,
		wxID_UGHTREVERTCHANGES,
		wxID_UGHTSAVE,
		wxID_BLDTBBOULDERTOOLBAR,
		wxID_BLDTEXIT,
		wxID_BLDTSELECT,
		wxID_BLDTBRUSH,
		wxID_BLDTERASE,
		wxID_BLDTFILL,
		wxID_BLDTRECTANGLETOOL,
		wxID_BLDTEYEDROPPER,
		wxID_BLDTPERSONMODE,
		wxID_BLDTSHOWGRID,
		wxID_BLDTSNAPTOGRID,
		wxID_BLDTREVERTCHANGES,
		wxID_BLDTSAVE,
		wxID_ARKTBARKTOOLBAR,
		wxID_ARKTEXIT,
		wxID_ARKTSELECT,
		wxID_ARKTBRUSH,
		wxID_ARKTERASE,
		wxID_ARKTFILL,
		wxID_ARKTRECTANGLETOOL,
		wxID_ARKTEYEDROPPER,
		wxID_ARKTSHOWGRID,
		wxID_ARKTSNAPTOGRID,
		wxID_ARKTREVERTCHANGES,
		wxID_ARKTSAVE,
		wxID_QXYTBQUIXYTOOLBAR,
		wxID_QXYTEXIT,
		wxID_QXYTSELECT,
		wxID_QXYTDRAWBLOCK,
		wxID_QXYTDELETEBLOCK,
		wxID_QXYTSHOWGRID,
		wxID_QXYTSNAPTOGRID,
		wxID_QXYTREVERTCHANGES,
		wxID_QXYTSAVE,
		wxID_ASTTBASTROTOOLBAR,
		wxID_ASTTEXIT,
		wxID_ASTTREVERTCHANGES,
		wxID_ASTTSAVE,
		wxID_XQSTBXQUESTTOOLBAR,
		wxID_XQSTEXIT,
		wxID_XQSTREVERTCHANGES,
		wxID_XQSTSAVE,
		wxID_TPRTBTAPPERTOOLBAR,
		wxID_TPRTEXIT,
		wxID_TPRTREVERTCHANGES,
		wxID_TPRTSAVE,
		wxID_QMTBQUICKMANIATOOLBAR,
		wxID_QMTEXIT,
		wxID_QMTREVERTCHANGES,
		wxID_QMTSAVE,
		wxID_EXETBEXEMINIGAMESTOOLBAR,
		wxID_EXETEXIT,
		wxID_EXETREVERTCHANGES,
		wxID_EXETSAVE,
		wxID_MTHTBMATHTOOLBAR,
		wxID_MTHTEXIT,
		wxID_MTHTREVERTCHANGES,
		wxID_MTHTSAVE,
		wxID_PMSTBPOEMSTOOLBAR,
		wxID_PMSTEXIT,
		wxID_PMSTREVERTCHANGES,
		wxID_PMSTSAVE,
		wxID_ZEMTBZEMEPISTOOLBAR,
		wxID_ZEMTEXIT,
		wxID_ZEMTSELECT,
		wxID_ZEMTADDPOINT,
		wxID_ZEMTREMOVEPOINT,
		wxID_ZEMTSHOWGRID,
		wxID_ZEMTSNAPTOGRID,
		wxID_ZEMTREVERTCHANGES,
		wxID_ZEMTSAVE,
		wxID_OMLTBOMALTOOLBAR,
		wxID_OMLTEXIT,
		wxID_OMLTSELECT,
		wxID_OMLTPAINT,
		wxID_OMLTEYEDROPPER,
		wxID_OMLTREVERTCHANGES,
		wxID_OMLTSAVE,
		wxID_KSTTBKSICHTYTOOLBAR,
		wxID_KSTTEXIT,
		wxID_KSTTREVERTCHANGES,
		wxID_KSTTSAVE,
		wxID_PEXTBPEXESOTOOLBAR,
		wxID_PEXTEXIT,
		wxID_PEXTSELECT,
		wxID_PEXTSHOWPEX,
		wxID_PEXTHIDEPEX,
		wxID_PEXTREVERTCHANGES,
		wxID_PEXTSAVE,
		wxID_PUZTBPUZZLETOOLBAR,
		wxID_PUZTEXIT,
		wxID_PUZTSELECT,
		wxID_PUZTCUT,
		wxID_PUZTRECTANGLECUT,
		wxID_PUZTREMOVEBOX,
		wxID_PUZTRULLER,
		wxID_PUZTSHOWGRID,
		wxID_PUZTSNAPTOGRID,
		wxID_PUZTREVERTCHANGES,
		wxID_PUZTSAVE,
		wxID_PUZ2TBPUZZLE2TOOLBAR,
		wxID_PUZ2TEXIT,
		wxID_PUZ2TSELECT,
		wxID_PUZ2TDEBUG,
		wxID_PUZ2TADDSPR,
		wxID_PUZ2TSPROFFSET,
		wxID_PUZ2TRULLER,
		wxID_PUZ2TSHOWGRID,
		wxID_PUZ2TSNAPTOGRID,
		wxID_PUZ2TREVERTCHANGES,
		wxID_PUZ2TSAVE,
		wxID_PUZ3DTBPUZZLE3DTOOLBAR,
		wxID_PUZ3DTEXIT,
		wxID_PUZ3DTSELECT,
		wxID_PUZ3DTBRUSH,
		wxID_PUZ3DTSWAP,
		wxID_PUZ3DGRID,
		wxID_PUZ3DTERASE,
		wxID_PUZ3DTDEBUG,
		wxID_PUZ3DTROTATELEFT,
		wxID_PUZ3DTROTATERIGHT,
		wxID_PUZ3DTRULLER,
		wxID_PUZ3DTREVERTCHANGES,
		wxID_PUZ3DTSAVE,
		wxID_KRZTBKRIZOVKATOOLBAR,
		wxID_KRZTEXIT,
		wxID_KRZTSELECT,
		wxID_KRZTADD,
		wxID_KRZTDELETE,
		wxID_KRZTREVERTCHANGES,
		wxID_KRZTSAVE,
		wxID_ENGTBENGLISHTOOLBAR,
		wxID_ENGTEXIT,
		wxID_ENGTSELECT,
		wxID_ENGTADD,
		wxID_ENGTDELETE,
		wxID_ENGTREVERTCHANGES,
		wxID_ENGTSAVE,
		wxID_MMTBMAINMENUTOOLBAR,
		wxID_MMTEXIT,
		wxID_MMTSELECT,
		wxID_MMTADD,
		wxID_MMTDELETE,
		wxID_MMTSHOWGRID,
		wxID_MMTSNAPTOGRID,
		wxID_MMTREVERTCHANGES,
		wxID_MMTSAVE,
		wxID_MM2TBMAINMENU2TOOLBAR,
		wxID_MM2TEXIT,
		wxID_MM2TSELECT,
		wxID_MM2TADD,
		wxID_MM2TDELETE,
		wxID_MM2TREVERTCHANGES,
		wxID_MM2TSAVE,
		wxID_GRTTBGRATULACETOOLBAR,
		wxID_GRTTEXIT,
		wxID_GRTTSELECT,
		wxID_GRTTADD,
		wxID_GRTTDELETE,
		wxID_GRTTREVERTCHANGES,
		wxID_GRTTSAVE,
		wxID_GFXSCREEN,
		wxID_GFXTOOLBAR,
		wxID_GFXTEDIT,
		wxID_GFXTSELECT,
		wxID_GFXTADDNEWCANVAS,
		wxID_GFXTNEWLAYER,
		wxID_GFXTDELETELAYER,
		wxID_GFXTMARQUEESELECT,
		wxID_GFXTFREETRANSFORM,
		wxID_GFXTMAGICWAND,
		wxID_GFXTBRUSH,
		wxID_GFXTERASER,
		wxID_GFXTHEALINGBRUSH,
		wxID_GFXTCLONESTAMP,
		wxID_GFXTEYEDROPPER,
		wxID_GFXTFLOODFILL,
		wxID_GFXTPIXELGRID,
		wxID_GFXTRULERS,
		wxID_GFXTSHOWGRID,
		wxID_GFXTSNAPTOGRID,
		wxID_GFXTREVERTCHANGES,
		wxID_GFXTSAVE,
		wxID_GFX_SHOW_RAW,
		wxID_CBXSCREEN,
		wxID_CBXTOOLBAR,
		wxID_CBXTEDIT,
		wxID_CBXTSELECT,
		wxID_CBXTCREATEPOLY,
		wxID_CBXTDELETENODE,
		wxID_CBXTSHOWGRID,
		wxID_CBXTSNAPTOGRID,
		wxID_CBXTREVERTCHANGES,
		wxID_CBXTSAVE,
		wxID_CBX_SHOW_RAW,
		wxID_ANISCREEN,
		wxID_ANITOOLBAR,
		wxID_ANI_PLAY,
		wxID_ANI_PAUSE,
		wxID_ANITADDFRAME,
		wxID_ANITREMOVEFRAME,
		wxID_ANITEDITFRAMES,
		wxID_ANITBULKEDITFRAMES,
		wxID_ANITREVERTCHANGES,
		wxID_ANITSAVE,
		wxID_ANI_SHOW_RAW,
		wxID_PTHSCREEN,
		wxID_PTHTOOLBAR,
		wxID_PTHTEDIT,
		wxID_PTHTSELECTMOVE,
		wxID_PTHTDRAWPATH,
		wxID_PTHTDRAWLINE,
		wxID_PTHTDRAWHOLE,
		wxID_PTHTDUMMYTEST,
		wxID_PTHTAUTOBIND,
		wxID_PTHTDELETENODE,
		wxID_PTHTSHOWGRID,
		wxID_PTHTSNAPTOGRID,
		wxID_PTHTREVERTCHANGES,
		wxID_PTHTSAVE,
		wxID_PTH_SHOW_RAW,
		wxID_SPRSCREEN,
		wxID_SPRTOOLBAR,
		wxID_SPRTEDIT,
		wxID_SPRTSELECT,
		wxID_SPRTADDSPR,
		wxID_SPRTDELETESPR,
		wxID_SPRTSHOWGRID,
		wxID_SPRTSNAPTOGRID,
		wxID_SPRTREVERTCHANGES,
		wxID_SPRTSAVE,
		wxID_SPR_SHOW_RAW,
		wxID_FLTSCREEN,
		wxID_FLTTOOLBAR,
		wxID_FLTTEDIT,
		wxID_FLTTSELECT,
		wxID_FLTTCREATEPOLY,
		wxID_FLTTDELETENODE,
		wxID_FLTTDUMMYTEST,
		wxID_FLTTSHOWPATHS,
		wxID_FLTTSHOWGRID,
		wxID_FLTTSNAPTOGRID,
		wxID_FLTTREVERTCHANGES,
		wxID_FLTTSAVE,
		wxID_FLT_SHOW_RAW,
		wxID_ANSSCREEN,
		wxID_ANSTOOLBAR,
		wxID_ANSTEDIT,
		wxID_ANSTNODEGRAPH,
		wxID_ANSTSHOWGRID,
		wxID_ANSTSNAPTOGRID,
		wxID_ANSTREVERTCHANGES,
		wxID_ANSTSAVE,
		wxID_ANS_SHOW_RAW,
		wxID_PASCREEN,
		wxID_PATOOLBAR,
		wxID_PATPLAYANIM,
		wxID_PATPAUSEANIM,
		wxID_PATADDFRAME,
		wxID_PATREMOVEFRAME,
		wxID_PATEDITFRAMES,
		wxID_PATBULKEDITFRAMES,
		wxID_PATREVERTCHANGES,
		wxID_PATSAVE,
		wxID_PA_SHOW_RAW,
		wxID_LEVSCREEN,
		wxID_LEVTBLEVTOOLBAR,
		wxID_LEVTEDIT,
		wxID_LEVTSELECT,
		wxID_LEVTBRUSH,
		wxID_LEVTERASE,
		wxID_LEVTFILL,
		wxID_LEVTRECTANGLETOOL,
		wxID_LEVTEYEDROPPER,
		wxID_LEVTPLACEENTIT,
		wxID_LEVTSHOWGRID,
		wxID_LEVTSNAPTOGRID,
		wxID_LEVTREVERTCHANGES,
		wxID_LEVTSAVE,
		wxID_LEV_SHOW_RAW,
		wxID_TLKSCREEN,
		wxID_TLKTOOLBAR,
		wxID_TLKTEDIT,
		wxID_TLKTADD,
		wxID_TLKTDELETE,
		wxID_TLKTPLAYDABING,
		wxID_TLKTREVERTCHANGES,
		wxID_TLKTSAVE,
		wxID_TLK_SHOW_RAW,
		wxID_LAYSCREEN,
		wxID_LAYTOOLBAR,
		wxID_LAYTEDIT,
		wxID_LAYTSELECT,
		wxID_LAYTADD,
		wxID_LAYTDELETE,
		wxID_LAYTCAMERATEST,
		wxID_LAYTSHOWGRID,
		wxID_LAYTSNAPTOGRID,
		wxID_LAYTREVERTCHANGES,
		wxID_LAYTSAVE,
		wxID_LAY_SHOW_RAW,
		wxID_DSKSCREEN,
		wxID_DSKTOOLBAR,
		wxID_DSKTEDIT,
		wxID_DSKTFREETRANSFORM,
		wxID_DSKTSHOWGRID,
		wxID_DSKTSNAPTOGRID,
		wxID_DSKTREVERTCHANGES,
		wxID_DSKTSAVE,
		wxID_DSK_SHOW_RAW,
		wxID_ITMSCREEN,
		wxID_ITMTOOLBAR,
		wxID_ITMTEDIT,
		wxID_ITMTADD,
		wxID_ITMTREVERTCHANGES,
		wxID_ITMTSAVE,
		wxID_ITM_SHOW_RAW,
		wxID_MNUSCREEN,
		wxID_MNUTOOLBAR,
		wxID_MNUTEDIT,
		wxID_MNUTADD,
		wxID_MNUTFREETRANSFORM,
		wxID_MNUTSHOWGRID,
		wxID_MNUTSNAPTOGRID,
		wxID_MNUTREVERTCHANGES,
		wxID_MNUTSAVE,
		wxID_MNU_SHOW_RAW,
		wxID_DEFSCREEN,
		wxID_DEFTOOLBAR,
		wxID_DEFTEDIT,
		wxID_DEFTADDDEF,
		wxID_DEFTREVERTCHANGES,
		wxID_DEFTSAVE,
		wxID_DEF_SHOW_RAW,
		wxID_PIDSCREEN,
		wxID_PIDTOOLBAR,
		wxID_PIDTEDIT,
		wxID_PIDTADDPERSON,
		wxID_PIDTREVERTCHANGES,
		wxID_PIDTSAVE,
		wxID_PID_SHOW_RAW,
		wxID_FTISCREEN,
		wxID_FTITOOLBAR,
		wxID_FTITEDITFONT,
		wxID_FTITADDFONT,
		wxID_FTITREVERTCHANGES,
		wxID_FTITSAVE,
		wxID_FTI_SHOW_RAW,
		wxID_GIDSCREEN,
		wxID_GIDTOOLBAR,
		wxID_GIDEDIT,
		wxID_GIDADD,
		wxID_GIDPLAYDABING,
		wxID_GIDTREVERTCHANGES,
		wxID_GIDSAVEEDIT,
		wxID_GID_SHOW_RAW,
		wxID_TXFSCREEN,
		wxID_TXFTOOLBAR,
		wxID_TXFEDITTEXT,
		wxID_TXFTADDSTRING,
		wxID_TXFTSEARCH,
		wxID_TXFPLAYDABING,
		wxID_TXFTREVERTCHANGES,
		wxID_TXFSAVEEDIT,
		wxID_TXF_SHOW_RAW,
		wxID_CINSCREEN,
		wxID_CINTOOLBAR,
		wxID_CINTEDIT,
		wxID_CINTREVERTCHANGES,
		wxID_CINTSAVE,
		wxID_CIN_SHOW_RAW,
		wxID_INISCREEN,
		wxID_INITOOLBAR,
		wxID_INITEDIT,
		wxID_INITSEARCH,
		wxID_INITSHOWNODE,
		wxID_INITREVERTCHANGES,
		wxID_INITSAVE,
		wxID_CRSSCREEN,
		wxID_CRSTOOLBAR,
		wxID_CRSTEDIT,
		wxID_CRSTADD,
		wxID_CRSTREVERTCHANGES,
		wxID_CRSTSAVE,
		wxID_CRS_SHOW_RAW,
		wxID_SOUNDSCREEN,
		wxID_PLAYSND,
		wxID_PAUSESND,
		wxID_STOPSND,
		wxID_BACKWARDSND,
		wxID_FORWARDSND,
		wxID_ADDTRACKSND,
		wxID_REMOVETRACK,
		wxID_COPYSND,
		wxID_PASTESND,
		wxID_SPECTROGRAMSND,
		wxID_VOIDSND,
		wxID_FADEINSND,
		wxID_FADEOUTSND,
		wxID_CUTAUDIOSND,
		wxID_EXPORTSND,
		wxID_IMPORTSND,
		wxID_SNDTREVERTCHANGES,
		wxID_SNDTSAVE,
		wxID_VIDEOSCREEN,
		wxID_VIDEOTOOLBAR,
		wxID_VDTEDIT,
		wxID_PLAYVID,
		wxID_PAUSEVIDEO,
		wxID_STOPVIDEO,
		wxID_BACKWARDPLAYVIDEO,
		wxID_FORWARDPLAYVIDEO,
		wxID_VDTSELECT,
		wxID_VDTRAZOR,
		wxID_VDTMARKIN,
		wxID_VDTMARKOUT,
		wxID_VDTADDVIDTRACK,
		wxID_VDTADDAUDIOTRACK,
		wxID_VDTREMOVETRACK,
		wxID_VDTDELETECLIP,
		wxID_VDTSNAP,
		wxID_VDTLINKCLIPS,
		wxID_VDTUNLINKCLIPS,
		wxID_VDTADDEFFECT,
		wxID_VDTFADEIN,
		wxID_VDTFADEOUT,
		wxID_EXPORTVIDEO,
		wxID_IMPORTVIDEO,
		wxID_VDTREVERTCHANGES,
		wxID_VDTSAVE,
		wxID_RAWVIEWERSCREEN,
		wxID_RAWVIEWERTOOLBAR,
		wxID_RAWCOLORVIEW,
		wxID_RAWPADDING,
		wxID_RAWTRANSLATEDVIEW,
		wxID_RAWOFFSETVIEW,
		wxID_RAWHEXVIEW,
		wxID_RAWVIEW,
		wxID_RAWOFF,
		wxID_VPHSCREEN,
		wxID_HTBHTOOLBAR,
		wxID_HTEDIT,
		wxID_HTREVERTCHANGES,
		wxID_HTSAVE,
		wxID_SPLITTEREDITORPROPERTIES,
		wxID_VPPROPERTIES,
		wxID_TXTPROPERTIESTITLE,
		wxID_NBTOOLSNOTEBOOK,
		wxID_WPPROPERTIESPAGEPANEL,
		wxID_GPPROPERTIESGRID,
		wxID_WPTOOLSPAGEPANEL,
		wxID_SCRLWINTOOLSPANEL,
		wxID_WPHISTORYPAGEPANEL,
		wxID_LSTCTRLHISTORY,
		wxID_HSBFILTERMODULEHISTORY,
		wxID_CHCHISTORYFILTER,
		wxID_CTIMPORTIMG,
		wxID_UNPACKGFXIMG,
		wxID_UNPACKALLGFXIMG,
		wxID_CTDELETESELECTEDFRAME,
		wxID_STATUSBAR,
	};

	wxMenuBar* MM_MainMenuBar;
	wxMenu* MM_FileMenu;
	wxMenu* MM_Edit;
	wxMenu* MM_Tools;
	wxMenu* MM_Settings;
	wxMenu* MM_About;
	wxToolBar* MT_MainToolbar;
	wxToolBarToolBase* MT_UnpackGameRes;
	wxToolBarToolBase* MT_UnpackSoundRes;
	wxToolBarToolBase* MT_UnpackPatchRes;
	wxToolBarToolBase* MT_PackGameRes;
	wxToolBarToolBase* MT_PackSoundRes;
	wxToolBarToolBase* MT_PackPatchRes;
	wxToolBarToolBase* MT_PackAndCopy;
	wxToolBarToolBase* MT_PackAndPlay;
	wxToolBarToolBase* MT_Play;
	wxToolBarToolBase* MT_ExportSelectedToFile;
	wxToolBarToolBase* MT_Undo;
	wxToolBarToolBase* MT_Redo;
	wxToolBarToolBase* MT_InstallWebScore;
	wxToolBarToolBase* MT_SaveEditor;
	wxToolBarToolBase* MT_Settings;
	wxToolBarToolBase* MT_Help;
	wxPanel* VP_RefTree;
	wxStaticText* Txt_ResTitle;
	wxTreeCtrl* TCtrl_ResTree;
	wxStaticLine* SplitterResFileEditor;
	wxPanel* VP_Editor;
	wxStaticText* Txt_EditorTitle;
	wxSimplebook* SB_EditorWindowBook;
	wxPanel* VP_WelcomeScreen;
	wxRichTextCtrl* RTxt_WelcomeScreen;
	wxPanel* VP_RomScreen;
	wxToolBar* ROMTB_RomToolbar;
	wxToolBarToolBase* ROMT_Edit;
	wxToolBarToolBase* ROMT_BCK;
	wxToolBarToolBase* ROMT_SPR;
	wxToolBarToolBase* ROMT_CBX;
	wxToolBarToolBase* ROMT_PTH;
	wxToolBarToolBase* ROMT_ANS;
	wxToolBarToolBase* ROMT_FLT;
	wxToolBarToolBase* ROMT_LAY;
	wxToolBarToolBase* ROMT_ShowCollPoly;
	wxToolBarToolBase* ROMT_ShowPthPolygons;
	wxToolBarToolBase* ROMT_ShowSprList;
	wxToolBarToolBase* ROMT_CameraTest;
	wxToolBarToolBase* ROMT_RevertChanges;
	wxToolBarToolBase* ROMT_Save;
	wxToolBarToolBase* ROMT_RawView;
	wxToolBar* MGA0TB_MiniGameAssembly0Toolbar;
	wxToolBarToolBase* MGA0T_Exit;
	wxToolBarToolBase* MGA0T_Select;
	wxToolBarToolBase* MGA0T_Brush;
	wxToolBarToolBase* MGA0T_Erase;
	wxToolBarToolBase* MGA0T_Fill;
	wxToolBarToolBase* MGA0T_RectangleTool;
	wxToolBarToolBase* MGA0T_EyeDropper;
	wxToolBarToolBase* MGA0T_PlaceEntit;
	wxToolBarToolBase* MGA0T_LinkTeleport;
	wxToolBarToolBase* MGA0T_ShowGrid;
	wxToolBarToolBase* MGA0T_SnapToGrid;
	wxToolBarToolBase* MGA0T_RevertChanges;
	wxToolBarToolBase* MGA0T_Save;
	wxToolBar* MGA1TB_MiniGameAssembly1Toolbar;
	wxToolBarToolBase* MGA1T_Exit;
	wxToolBarToolBase* MGA1T_Select;
	wxToolBarToolBase* MGA1T_Brush;
	wxToolBarToolBase* MGA1T_Erase;
	wxToolBarToolBase* MGA1T_Fill;
	wxToolBarToolBase* MGA1T_RectangleTool;
	wxToolBarToolBase* MGA1T_EyeDropper;
	wxToolBarToolBase* MGA1T_PlaceEntit;
	wxToolBarToolBase* MGA1T_DrawPath;
	wxToolBarToolBase* MGA1T_ShowGrid;
	wxToolBarToolBase* MGA1T_SnapToGrid;
	wxToolBarToolBase* MGA1T_RevertChanges;
	wxToolBarToolBase* MGA1T_Save;
	wxToolBar* MGA2TB_MiniGameAssembly2Toolbar;
	wxToolBarToolBase* MGA2T_Exit;
	wxToolBarToolBase* MGA2T_Select;
	wxToolBarToolBase* MGA2T_Brush;
	wxToolBarToolBase* MGA2T_Erase;
	wxToolBarToolBase* MGA2T_Fill;
	wxToolBarToolBase* MGA2T_RectangleTool;
	wxToolBarToolBase* MGA2T_EyeDropper;
	wxToolBarToolBase* MGA2T_PlaceEntit;
	wxToolBarToolBase* MGA2T_ShowGrid;
	wxToolBarToolBase* MGA2T_SnapToGrid;
	wxToolBarToolBase* MGA2T_RevertChanges;
	wxToolBarToolBase* MGA2T_Save;
	wxToolBar* MGA3TB_MiniGameAssembly3Toolbar;
	wxToolBarToolBase* MGA3T_Exit;
	wxToolBarToolBase* MGA3T_Select;
	wxToolBarToolBase* MGA3T_Brush;
	wxToolBarToolBase* MGA3T_Erase;
	wxToolBarToolBase* MGA3T_Fill;
	wxToolBarToolBase* MGA3T_RectangleTool;
	wxToolBarToolBase* MGA3T_EyeDropper;
	wxToolBarToolBase* MGA3T_PlaceEntit;
	wxToolBarToolBase* MGA3T_LinkObjects;
	wxToolBarToolBase* MGA3T_LinkEntite;
	wxToolBarToolBase* MGA3T_LinkAnds;
	wxToolBarToolBase* MGA3T_ShowGrid;
	wxToolBarToolBase* MGA3T_SnapToGrid;
	wxToolBarToolBase* MGA3T_RevertChanges;
	wxToolBarToolBase* MGA3T_Save;
	wxToolBar* ATXTB_AtomixToolbar;
	wxToolBarToolBase* ATXT_Exit;
	wxToolBarToolBase* ATXT_Select;
	wxToolBarToolBase* ATXT_Brush;
	wxToolBarToolBase* ATXT_Erase;
	wxToolBarToolBase* ATXT_Fill;
	wxToolBarToolBase* ATXT_RectangleTool;
	wxToolBarToolBase* ATXT_EyeDropper;
	wxToolBarToolBase* ATXT_PlaceAtom;
	wxToolBarToolBase* ATXT_LinkAtoms;
	wxToolBarToolBase* ATXT_ShowGrid;
	wxToolBarToolBase* ATXT_SnapToGrid;
	wxToolBarToolBase* ATXT_RevertChanges;
	wxToolBarToolBase* ATXT_Save;
	wxToolBar* LOCTB_LocoToolbar;
	wxToolBarToolBase* LOCT_Exit;
	wxToolBarToolBase* LOCT_Select;
	wxToolBarToolBase* LOCT_Brush;
	wxToolBarToolBase* LOCT_Erase;
	wxToolBarToolBase* LOCT_Fill;
	wxToolBarToolBase* LOCT_RectangleTool;
	wxToolBarToolBase* LOCT_EyeDropper;
	wxToolBarToolBase* LOCT_ShowGrid;
	wxToolBarToolBase* LOCT_SnapToGrid;
	wxToolBarToolBase* LOCT_RevertChanges;
	wxToolBarToolBase* LOCT_Save;
	wxToolBar* UGHTB_UghToolbar;
	wxToolBarToolBase* UGHT_Exit;
	wxToolBarToolBase* UGHT_Select;
	wxToolBarToolBase* UGHT_Brush;
	wxToolBarToolBase* UGHT_Erase;
	wxToolBarToolBase* UGHT_Fill;
	wxToolBarToolBase* UGHT_RectangleTool;
	wxToolBarToolBase* UGHT_EyeDropper;
	wxToolBarToolBase* UGHT_PersonMode;
	wxToolBarToolBase* UGHT_DrawBubles;
	wxToolBarToolBase* UGHT_ShowGrid;
	wxToolBarToolBase* UGHT_SnapToGrid;
	wxToolBarToolBase* UGHT_RevertChanges;
	wxToolBarToolBase* UGHT_Save;
	wxToolBar* BLDTB_BoulderToolbar;
	wxToolBarToolBase* BLDT_Exit;
	wxToolBarToolBase* BLDT_Select;
	wxToolBarToolBase* BLDT_Brush;
	wxToolBarToolBase* BLDT_Erase;
	wxToolBarToolBase* BLDT_Fill;
	wxToolBarToolBase* BLDT_RectangleTool;
	wxToolBarToolBase* BLDT_EyeDropper;
	wxToolBarToolBase* BLDT_PersonMode;
	wxToolBarToolBase* BLDT_ShowGrid;
	wxToolBarToolBase* BLDT_SnapToGrid;
	wxToolBarToolBase* BLDT_RevertChanges;
	wxToolBarToolBase* BLDT_Save;
	wxToolBar* ARKTB_ArkToolbar;
	wxToolBarToolBase* ARKT_Exit;
	wxToolBarToolBase* ARKT_Select;
	wxToolBarToolBase* ARKT_Brush;
	wxToolBarToolBase* ARKT_Erase;
	wxToolBarToolBase* ARKT_Fill;
	wxToolBarToolBase* ARKT_RectangleTool;
	wxToolBarToolBase* ARKT_EyeDropper;
	wxToolBarToolBase* ARKT_ShowGrid;
	wxToolBarToolBase* ARKT_SnapToGrid;
	wxToolBarToolBase* ARKT_RevertChanges;
	wxToolBarToolBase* ARKT_Save;
	wxToolBar* QXYTB_QuixyToolbar;
	wxToolBarToolBase* QXYT_Exit;
	wxToolBarToolBase* QXYT_Select;
	wxToolBarToolBase* QXYT_DrawBlock;
	wxToolBarToolBase* QXYT_DeleteBlock;
	wxToolBarToolBase* QXYT_ShowGrid;
	wxToolBarToolBase* QXYT_SnapToGrid;
	wxToolBarToolBase* QXYT_RevertChanges;
	wxToolBarToolBase* QXYT_Save;
	wxToolBar* ASTTB_AstroToolbar;
	wxToolBarToolBase* ASTT_Exit;
	wxToolBarToolBase* ASTT_RevertChanges;
	wxToolBarToolBase* ASTT_Save;
	wxToolBar* XQSTB_XQuestToolbar;
	wxToolBarToolBase* XQST_Exit;
	wxToolBarToolBase* XQST_RevertChanges;
	wxToolBarToolBase* XQST_Save;
	wxToolBar* TPRTB_TapperToolbar;
	wxToolBarToolBase* TPRT_Exit;
	wxToolBarToolBase* TPRT_RevertChanges;
	wxToolBarToolBase* TPRT_Save;
	wxToolBar* QMTB_QuickmaniaToolbar;
	wxToolBarToolBase* QMT_Exit;
	wxToolBarToolBase* QMT_RevertChanges;
	wxToolBarToolBase* QMT_Save;
	wxToolBar* EXETB_ExeMiniGamesToolbar;
	wxToolBarToolBase* EXET_Exit;
	wxToolBarToolBase* EXET_RevertChanges;
	wxToolBarToolBase* EXET_Save;
	wxToolBar* MTHTB_MathToolbar;
	wxToolBarToolBase* MTHT_Exit;
	wxToolBarToolBase* MTHT_RevertChanges;
	wxToolBarToolBase* MTHT_Save;
	wxToolBar* PMSTB_PoemsToolbar;
	wxToolBarToolBase* PMST_Exit;
	wxToolBarToolBase* PMST_RevertChanges;
	wxToolBarToolBase* PMST_Save;
	wxToolBar* ZEMTB_ZemepisToolbar;
	wxToolBarToolBase* ZEMT_Exit;
	wxToolBarToolBase* ZEMT_Select;
	wxToolBarToolBase* ZEMT_AddPoint;
	wxToolBarToolBase* ZEMT_RemovePoint;
	wxToolBarToolBase* ZEMT_ShowGrid;
	wxToolBarToolBase* ZEMT_SnapToGrid;
	wxToolBarToolBase* ZEMT_RevertChanges;
	wxToolBarToolBase* ZEMT_Save;
	wxToolBar* OMLTB_OmalToolbar;
	wxToolBarToolBase* OMLT_Exit;
	wxToolBarToolBase* OMLT_Select;
	wxToolBarToolBase* OMLT_Paint;
	wxToolBarToolBase* OMLT_EyeDropper;
	wxToolBarToolBase* OMLT_RevertChanges;
	wxToolBarToolBase* OMLT_Save;
	wxToolBar* KSTTB_KsichtyToolbar;
	wxToolBarToolBase* KSTT_Exit;
	wxToolBarToolBase* KSTT_RevertChanges;
	wxToolBarToolBase* KSTT_Save;
	wxToolBar* PEXTB_PexesoToolbar;
	wxToolBarToolBase* PEXT_Exit;
	wxToolBarToolBase* PEXT_Select;
	wxToolBarToolBase* PEXT_ShowPex;
	wxToolBarToolBase* PEXT_HidePex;
	wxToolBarToolBase* PEXT_RevertChanges;
	wxToolBarToolBase* PEXT_Save;
	wxToolBar* PUZTB_PuzzleToolbar;
	wxToolBarToolBase* PUZT_Exit;
	wxToolBarToolBase* PUZT_Select;
	wxToolBarToolBase* PUZT_Cut;
	wxToolBarToolBase* PUZT_RectangleCut;
	wxToolBarToolBase* PUZT_RemoveBox;
	wxToolBarToolBase* PUZT_Ruller;
	wxToolBarToolBase* PUZT_ShowGrid;
	wxToolBarToolBase* PUZT_SnapToGrid;
	wxToolBarToolBase* PUZT_RevertChanges;
	wxToolBarToolBase* PUZT_Save;
	wxToolBar* PUZ2TB_Puzzle2Toolbar;
	wxToolBarToolBase* PUZ2T_Exit;
	wxToolBarToolBase* PUZ2T_Select;
	wxToolBarToolBase* PUZ2T_Debug;
	wxToolBarToolBase* PUZ2T_AddSpr;
	wxToolBarToolBase* PUZ2T_SprOffset;
	wxToolBarToolBase* PUZ2T_Ruller;
	wxToolBarToolBase* PUZ2T_ShowGrid;
	wxToolBarToolBase* PUZ2T_SnapToGrid;
	wxToolBarToolBase* PUZ2T_RevertChanges;
	wxToolBarToolBase* PUZ2T_Save;
	wxToolBar* PUZ3DTB_Puzzle3dToolbar;
	wxToolBarToolBase* PUZ3DT_Exit;
	wxToolBarToolBase* PUZ3DT_Select;
	wxToolBarToolBase* PUZ3DT_Brush;
	wxToolBarToolBase* PUZ3DT_Swap;
	wxToolBarToolBase* PUZ3DT_Grid;
	wxToolBarToolBase* PUZ3DT_Erase;
	wxToolBarToolBase* PUZ3DT_Debug;
	wxToolBarToolBase* PUZ3DT_RotateLeft;
	wxToolBarToolBase* PUZ3D_RotateRight;
	wxToolBarToolBase* PUZ3DT_Ruller;
	wxToolBarToolBase* PUZ3DT_RevertChanges;
	wxToolBarToolBase* PUZ3DT_Save;
	wxToolBar* KRZTB_KrizovkaToolbar;
	wxToolBarToolBase* KRZT_Exit;
	wxToolBarToolBase* KRZT_Select;
	wxToolBarToolBase* KRZT_Add;
	wxToolBarToolBase* KRZT_Delete;
	wxToolBarToolBase* KRZT_RevertChanges;
	wxToolBarToolBase* KRZT_Save;
	wxToolBar* ENGTB_EnglishToolbar;
	wxToolBarToolBase* ENGT_Exit;
	wxToolBarToolBase* ENGT_Select;
	wxToolBarToolBase* ENGT_Add;
	wxToolBarToolBase* ENGT_Delete;
	wxToolBarToolBase* ENGT_RevertChanges;
	wxToolBarToolBase* ENGT_Save;
	wxToolBar* MMTB_MainMenuToolbar;
	wxToolBarToolBase* MMT_Exit;
	wxToolBarToolBase* MMT_Select;
	wxToolBarToolBase* MMT_Add;
	wxToolBarToolBase* MMT_Delete;
	wxToolBarToolBase* MMT_ShowGrid;
	wxToolBarToolBase* MMT_SnapToGrid;
	wxToolBarToolBase* MMT_RevertChanges;
	wxToolBarToolBase* MMT_Save;
	wxToolBar* MM2TB_MainMenuToolbar;
	wxToolBarToolBase* MM2T_Exit;
	wxToolBarToolBase* MM2T_Select;
	wxToolBarToolBase* MM2T_Add;
	wxToolBarToolBase* MM2T_Delete;
	wxToolBarToolBase* MM2T_RevertChanges;
	wxToolBarToolBase* MM2T_Save;
	wxToolBar* GRTTB_GratulaceToolbar;
	wxToolBarToolBase* GRTT_Exit;
	wxToolBarToolBase* GRTT_Select;
	wxToolBarToolBase* GRTT_Add;
	wxToolBarToolBase* GRTT_Delete;
	wxToolBarToolBase* GRTT_RevertChanges;
	wxToolBarToolBase* GRTT_Save;
	wxPanel* VP_GfxScreen;
	wxToolBar* GFXTB_GfxToolbar;
	wxToolBarToolBase* GFXT_Edit;
	wxToolBarToolBase* GFXT_Select;
	wxToolBarToolBase* GFXT_AddNewCanvas;
	wxToolBarToolBase* GFXT_NewLayer;
	wxToolBarToolBase* GFXT_DeleteLayer;
	wxToolBarToolBase* GFXT_MarqueeSelect;
	wxToolBarToolBase* GTXT_FreeTransform;
	wxToolBarToolBase* GFXT_MagicWand;
	wxToolBarToolBase* GFXT_Brush;
	wxToolBarToolBase* GFXT_Eraser;
	wxToolBarToolBase* GFXT_HealingBrush;
	wxToolBarToolBase* GFXT_CloneStamp;
	wxToolBarToolBase* GFXT_EyeDropper;
	wxToolBarToolBase* GFXT_FloodFill;
	wxToolBarToolBase* GFXT_PixelGrid;
	wxToolBarToolBase* GFXT_Rulers;
	wxToolBarToolBase* GFXT_ShowGrid;
	wxToolBarToolBase* GFXT_SnapToGrid;
	wxToolBarToolBase* GFXT_RevertChanges;
	wxToolBarToolBase* GFXT_Save;
	wxToolBarToolBase* GFXT_RawView;
	wxPanel* VP_CbxScreen;
	wxToolBar* CBXTB_CbxToolbar;
	wxToolBarToolBase* CBXT_Edit;
	wxToolBarToolBase* CBXT_Select;
	wxToolBarToolBase* CBXT_CreatePoly;
	wxToolBarToolBase* CBXT_DeleteNode;
	wxToolBarToolBase* CBXT_ShowGrid;
	wxToolBarToolBase* CBXT_SnapToGrid;
	wxToolBarToolBase* CBXT_RevertChanges;
	wxToolBarToolBase* CBXT_Save;
	wxToolBarToolBase* CBXT_RawView;
	wxPanel* VP_AniScreen;
	wxToolBar* ANITB_AniToolbar;
	wxToolBarToolBase* ANIT_PlayAni;
	wxToolBarToolBase* ANIT_PauseAni;
	wxToolBarToolBase* ANIT_AddFrame;
	wxToolBarToolBase* ANIT_RemoveFrame;
	wxToolBarToolBase* ANIT_EditFrames;
	wxToolBarToolBase* ANIT_BulkEditFrames;
	wxToolBarToolBase* ANIT_RevertChanges;
	wxToolBarToolBase* ANIT_Save;
	wxToolBarToolBase* ANIT_RawView;
	wxPanel* VP_PthScreen;
	wxToolBar* PTHTB_PthToolbar;
	wxToolBarToolBase* PTHT_Edit;
	wxToolBarToolBase* PTHT_SelectMove;
	wxToolBarToolBase* PTHT_DrawPath;
	wxToolBarToolBase* PTHT_DrawLine;
	wxToolBarToolBase* PTHT_DrawHole;
	wxToolBarToolBase* PTHT_DummyTest;
	wxToolBarToolBase* PTHT_AutoBind;
	wxToolBarToolBase* PTHT_DeleteNode;
	wxToolBarToolBase* PTHT_ShowGrid;
	wxToolBarToolBase* PTHT_SnapToGrid;
	wxToolBarToolBase* PTHT_RevertChanges;
	wxToolBarToolBase* PTHT_Save;
	wxToolBarToolBase* PTHT_RawView;
	wxPanel* VP_SprScreen;
	wxToolBar* SPRTB_SprToolbar;
	wxToolBarToolBase* SPRT_Edit;
	wxToolBarToolBase* SPRT_Select;
	wxToolBarToolBase* SPRT_AddSpr;
	wxToolBarToolBase* SPRT_DeleteSpr;
	wxToolBarToolBase* SPRT_ShowGrid;
	wxToolBarToolBase* SPRT_SnadToGrid;
	wxToolBarToolBase* SPRT_RevertChanges;
	wxToolBarToolBase* SPRT_Save;
	wxToolBarToolBase* SPRT_RawView;
	wxPanel* VP_FltScreen;
	wxToolBar* FLTTB_FltToolbar;
	wxToolBarToolBase* FLTT_Edit;
	wxToolBarToolBase* FLTT_Select;
	wxToolBarToolBase* FLTT_CreatePoly;
	wxToolBarToolBase* FLTT_DeleteNode;
	wxToolBarToolBase* FLTT_DummyTest;
	wxToolBarToolBase* FLTT_ShowPaths;
	wxToolBarToolBase* FLTT_ShowGrid;
	wxToolBarToolBase* FLTT_SnapToGrid;
	wxToolBarToolBase* FLTT_RevertChanges;
	wxToolBarToolBase* FLTT_Save;
	wxToolBarToolBase* FLTT_RawView;
	wxPanel* VP_AnsScreen;
	wxToolBar* ANSTB_AnsToolbar;
	wxToolBarToolBase* ANST_Edit;
	wxToolBarToolBase* ANST_NodeGraph;
	wxToolBarToolBase* ANST_ShowGrid;
	wxToolBarToolBase* ANST_SnapToGrid;
	wxToolBarToolBase* ANST_RevertChanges;
	wxToolBarToolBase* ANST_Save;
	wxToolBarToolBase* ANST_RawView;
	wxPanel* VP_PaScreen;
	wxToolBar* PATB_PaToolbar;
	wxToolBarToolBase* PAT_PlayAnim;
	wxToolBarToolBase* PAT_PauseAnim;
	wxToolBarToolBase* PAT_AddFrame;
	wxToolBarToolBase* PAT_RemoveFrame;
	wxToolBarToolBase* PAT_EditFrames;
	wxToolBarToolBase* PAT_BulkEditFrames;
	wxToolBarToolBase* PAT_RevertChanges;
	wxToolBarToolBase* PAT_Save;
	wxToolBarToolBase* PAT_RawView;
	wxPanel* VP_LevScreen;
	wxToolBar* LEVTB_LevToolbar;
	wxToolBarToolBase* LEVT_Edit;
	wxToolBarToolBase* LEVT_Select;
	wxToolBarToolBase* LEVT_Brush;
	wxToolBarToolBase* LEVT_Erase;
	wxToolBarToolBase* LEVT_Fill;
	wxToolBarToolBase* LEVT_RectangleTool;
	wxToolBarToolBase* LEVT_EyeDropper;
	wxToolBarToolBase* LEVT_PlaceEntit;
	wxToolBarToolBase* LEVT_ShowGrid;
	wxToolBarToolBase* LEVT_SnapToGrid;
	wxToolBarToolBase* LEVT_RevertChanges;
	wxToolBarToolBase* LEVT_Save;
	wxToolBarToolBase* LEVT_RawView;
	wxPanel* VP_TlkScreen;
	wxToolBar* TLKTB_TlkToolbar;
	wxToolBarToolBase* TLKT_Edit;
	wxToolBarToolBase* TLKT_Add;
	wxToolBarToolBase* TLKT_Delete;
	wxToolBarToolBase* TLKT_PlayDabing;
	wxToolBarToolBase* TLKT_RevertChanges;
	wxToolBarToolBase* TLKT_Save;
	wxToolBarToolBase* TLKT_RawView;
	wxPanel* VP_LayScreen;
	wxToolBar* LAYTB_LayToolbar;
	wxToolBarToolBase* LAYT_Edit;
	wxToolBarToolBase* LAYT_Select;
	wxToolBarToolBase* LAYT_Add;
	wxToolBarToolBase* LAYT_Delete;
	wxToolBarToolBase* LAYT_CameraTest;
	wxToolBarToolBase* LAYT_ShowGrid;
	wxToolBarToolBase* LAYT_SnapToGrid;
	wxToolBarToolBase* LAYT_RevertChanges;
	wxToolBarToolBase* LAYT_Save;
	wxToolBarToolBase* LAYT_RawView;
	wxPanel* VP_DskScreen;
	wxToolBar* DSKTB_DskToolbar;
	wxToolBarToolBase* DSKT_Edit;
	wxToolBarToolBase* DSKT_FreeTransform;
	wxToolBarToolBase* DSKT_ShowGrid;
	wxToolBarToolBase* DSKT_SnapToGrid;
	wxToolBarToolBase* DSKT_RevertChanges;
	wxToolBarToolBase* DSKT_Save;
	wxToolBarToolBase* DSKT_RawView;
	wxPanel* VP_ItmScreen;
	wxToolBar* ITMTB_ItmToolbar;
	wxToolBarToolBase* ITMT_Edit;
	wxToolBarToolBase* ITMT_Add;
	wxToolBarToolBase* ITMT_RevertChanges;
	wxToolBarToolBase* ITMT_Save;
	wxToolBarToolBase* ITMT_RawView;
	wxPanel* VP_MnuScreen;
	wxToolBar* MNUTB_MnuToolbar;
	wxToolBarToolBase* MNUT_Edit;
	wxToolBarToolBase* MNUT_Add;
	wxToolBarToolBase* MNUT_FreeTransform;
	wxToolBarToolBase* MNUT_ShowGrid;
	wxToolBarToolBase* MNUT_SnapToGrid;
	wxToolBarToolBase* MNUT_RevertChanges;
	wxToolBarToolBase* MNUT_Save;
	wxToolBarToolBase* MNUT_RawView;
	wxPanel* VP_DefScreen;
	wxToolBar* DEFTB_DefToolbar;
	wxToolBarToolBase* DEFT_Edit;
	wxToolBarToolBase* DEFT_AddDef;
	wxToolBarToolBase* DEFT_RevertChanges;
	wxToolBarToolBase* DEFT_Save;
	wxToolBarToolBase* DEFT_RawView;
	wxPanel* VP_PidScreen;
	wxToolBar* PIDTB_PidToolbar;
	wxToolBarToolBase* PIDT_Edit;
	wxToolBarToolBase* PIDT_AddPerson;
	wxToolBarToolBase* PIDT_RevertChanges;
	wxToolBarToolBase* PIDT_Save;
	wxToolBarToolBase* PIDT_RawView;
	wxPanel* VP_FtiScreen;
	wxToolBar* FTITB_FtiToolbar;
	wxToolBarToolBase* FTIT_EditFont;
	wxToolBarToolBase* FTIT_AddFont;
	wxToolBarToolBase* FTIF_RevertChanges;
	wxToolBarToolBase* FTIT_Save;
	wxToolBarToolBase* FTIT_RawView;
	wxPanel* VP_GidScreen;
	wxToolBar* GIDTB_GidToolbar;
	wxToolBarToolBase* GIDT_Edit;
	wxToolBarToolBase* GIDT_Add;
	wxToolBarToolBase* GIDT_PlayDabing;
	wxToolBarToolBase* GIDT_RevertChanges;
	wxToolBarToolBase* GIDT_Save;
	wxToolBarToolBase* GIDT_RawView;
	wxPanel* VP_TxfScreen;
	wxToolBar* TXFTB_Toolbar;
	wxToolBarToolBase* TXFT_Edit;
	wxToolBarToolBase* TXFT_AddString;
	wxToolBarToolBase* TXFT_Search;
	wxToolBarToolBase* TXFT_PlayDabing;
	wxToolBarToolBase* TXFT_RevertChanges;
	wxToolBarToolBase* TXFT_Save;
	wxToolBarToolBase* TXFT_RawView;
	wxPanel* VP_CinScreen;
	wxToolBar* CINTB_CinToolbar;
	wxToolBarToolBase* CINT_Edit;
	wxToolBarToolBase* CINT_RevertChanges;
	wxToolBarToolBase* CINT_Save;
	wxToolBarToolBase* CINT_RawView;
	wxPanel* VP_IniScreen;
	wxToolBar* INITB_IniToolbar;
	wxToolBarToolBase* INIT_Edit;
	wxToolBarToolBase* INIT_Search;
	wxToolBarToolBase* INIT_ShowNode;
	wxToolBarToolBase* INIT_RevertChanges;
	wxToolBarToolBase* INIT_Save;
	wxPanel* VP_CrsScreen;
	wxToolBar* CRSTB_CrsToolbar;
	wxToolBarToolBase* CRST_Edit;
	wxToolBarToolBase* CRST_Add;
	wxToolBarToolBase* CRST_RevertChanges;
	wxToolBarToolBase* CRST_Save;
	wxToolBarToolBase* CRST_RawView;
	wxPanel* VP_SoundScreen;
	wxToolBar* SNDTB_SoundToolbar;
	wxToolBarToolBase* SNDT_Play;
	wxToolBarToolBase* SNDT_Pause;
	wxToolBarToolBase* SNDT_Stop;
	wxToolBarToolBase* SNDT_BackwardPlay;
	wxToolBarToolBase* SNDT_ForwardPlay;
	wxToolBarToolBase* SNDT_AddTrack;
	wxToolBarToolBase* SNDT_RemoveTrack;
	wxToolBarToolBase* SNDT_Copy;
	wxToolBarToolBase* SNDT_Paste;
	wxToolBarToolBase* SNDT_Spectrogram;
	wxToolBarToolBase* SNDT_InsertVoid;
	wxToolBarToolBase* SNDT_FadeIn;
	wxToolBarToolBase* SNDT_FadeOut;
	wxToolBarToolBase* SNDT_Cut;
	wxToolBarToolBase* SNDT_Export;
	wxToolBarToolBase* SNDT_Import;
	wxToolBarToolBase* SNDT_RevertChanges;
	wxToolBarToolBase* SNDT_Save;
	wxPanel* VP_VideoScreen;
	wxToolBar* VIDTB_Toolbar;
	wxToolBarToolBase* VDT_Edit;
	wxToolBarToolBase* VDT_PlayVideo;
	wxToolBarToolBase* VDT_PauseVideo;
	wxToolBarToolBase* VDT_StopVideo;
	wxToolBarToolBase* VDT_BackwardPlay;
	wxToolBarToolBase* VDT_ForwardPlay;
	wxToolBarToolBase* VDT_Select;
	wxToolBarToolBase* VDT_Razor;
	wxToolBarToolBase* VDT_MakrIn;
	wxToolBarToolBase* VDT_MarkOut;
	wxToolBarToolBase* VDT_AddVidTrack;
	wxToolBarToolBase* VDT_AddAudioTrack;
	wxToolBarToolBase* VDT_RemoveTrack;
	wxToolBarToolBase* VDT_DeleteClip;
	wxToolBarToolBase* VDT_Snap;
	wxToolBarToolBase* VDT_LinkClips;
	wxToolBarToolBase* VDT_UnLinkClips;
	wxToolBarToolBase* VDT_AddEffect;
	wxToolBarToolBase* VDT_FadeIn;
	wxToolBarToolBase* VDT_FadeOut;
	wxToolBarToolBase* VDT_Export;
	wxToolBarToolBase* VDT_Import;
	wxToolBarToolBase* VDT_RevertChanges;
	wxToolBarToolBase* VDT_Save;
	wxPanel* VP_RawViewerScreen;
	wxToolBar* RAWTB_Toolbar;
	wxToolBarToolBase* RAWT_ColorView;
	wxToolBarToolBase* RAWT_Padding;
	wxToolBarToolBase* RAWT_TranslatedView;
	wxToolBarToolBase* RAWT_OffsetView;
	wxToolBarToolBase* RAWT_HexView;
	wxToolBarToolBase* RAWT_RAWView;
	wxToolBarToolBase* RAWT_RawOff;
	wxPanel* VP_HScreen;
	wxToolBar* HTB_HToolbar;
	wxToolBarToolBase* HT_Edit;
	wxToolBarToolBase* HT_RevertChanges;
	wxToolBarToolBase* HT_Save;
	wxStaticLine* SplitterEditorProperties;
	wxPanel* VP_Properties;
	wxStaticText* Txt_PropertiesTitle;
	wxNotebook* NB_ToolsNotebook;
	wxPanel* WP_PropertiesPagePanel;
	wxPropertyGrid* GP_PropertiesGrid;
	wxPanel* WP_ToolPagePanel;
	wxScrolledWindow* ScrlWin_ToolsPanel;
	wxPanel* WP_HistoryPagePanel;
	wxListCtrl* LstCtrl_History;
	wxChoice* ChC_HIStoryFilter;
	wxPanel* VP_ContentBrowser;
	wxStaticLine* SplitterEditorContentBrowser;
	wxStaticText* Txt_CBTitle;
	wxToolBar* CT_MainToolbar;
	wxToolBarToolBase* CT_ImportImageGFX;
	wxToolBarToolBase* CT_UnpackImageGFX;
	wxToolBarToolBase* CT_UnpackAllGFXImages;
	wxToolBarToolBase* CT_DeleteSelectedFrame;
	wxListCtrl* LCtrl_ContentBrowser;
	wxStatusBar* MS_StatusBar;

public:

	MainFrame(wxWindow* parent, wxWindowID id = wxID_MAINFRAME, const wxString& title = _("CPal4D Editor"), const wxPoint& pos = wxDefaultPosition, const wxSize& size = wxSize(1300, 800), long style = wxDEFAULT_FRAME_STYLE | wxTAB_TRAVERSAL);

	~MainFrame();

};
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
#include <wx/spinctrl.h>
#include <wx/sizer.h>
#include <wx/statline.h>
#include <wx/choice.h>
#include <wx/checkbox.h>
#include <wx/statbox.h>
#include <wx/panel.h>
#include <wx/bitmap.h>
#include <wx/image.h>
#include <wx/icon.h>
#include <wx/notebook.h>
#include <wx/button.h>
#include <wx/listbox.h>
#include <wx/dialog.h>

///////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
/// Class DG_AddEditTlk
///////////////////////////////////////////////////////////////////////////////
class DG_AddEditTlk : public wxDialog
{
private:

protected:
	enum
	{
		wxID_DGADDEDITTLK = 6400,
		wxID_WPMAINPANEL,
		wxID_VSBNODEIDSIZER,
		wxID_TXTNODEID,
		wxID_SPNCTRLNODEID,
		wxID_SPLITTERNODEIDTYPE,
		wxID_TXTNODETYPE,
		wxID_CHCNODETYPE,
		wxID_HSBSTATESIZER,
		wxID_TXTACTIVESTATE,
		wxID_CHBSTATEACTIVE,
		wxID_TXTSTATEEND,
		wxID_CHBSTATEEND,
		wxID_TXTWAITCLICKSTATE,
		wxID_CHBSTATEWAITCLICK,
		wxID_SPLITTERSTATES,
		wxID_TXTCINEMATICSTATE,
		wxID_CHBSTATECINEMATIC,
		wxID_TXTQUESTSTATE,
		wxID_CHBSTATEQUEST,
		wxID_TXTTOTALSTATE,
		wxID_TXTSTATE,
		wxID_VSBNODEDEFSIZER,
		wxID_NTBNODEDEF,
		wxID_WPNODEDEFP1,
		wxID_TXTREPLICATITLEP1,
		wxID_CHCREPLICAP1,
		wxID_SPLITTERREPLICAIDANSWERP1,
		wxID_TXTANSWERIDP1,
		wxID_CHCANSWERP1,
		wxID_SPLITTERANSWERIDTARGETNODEP1,
		wxID_TXTTARGETNODEP1,
		wxID_SPNCTRLTARGETNODEP1,
		wxID_WPNODEDEFP2,
		wxID_TXTREPLICATITLEP2,
		wxID_CHCREPLICAP2,
		wxID_SPLITTERREPLICAIDANSWERP2,
		wxID_TXTANSWERIDP21,
		wxID_CHCANSWERP2,
		wxID_SPLITTERANSWERIDTARGETNODEP2,
		wxID_TXTTARGETNODEP2,
		wxID_SPNCTRLTARGETNODEP2,
		wxID_WPNODEDEFP3,
		wxID_TXTREPLICATITLEP3,
		wxID_CHCREPLICAP3,
		wxID_SPLITTERREPLICAIDANSWERP3,
		wxID_TXTANSWERIDP3,
		wxID_CHCANSWERP3,
		wxID_SPLITTERANSWERIDTARGETNODEP3,
		wxID_TXTTARGETNODEP3,
		wxID_SPNCTRLTARGETNODEP3,
		wxID_SPLITTERTYPEABCNODES,
		wxID_VSBCNODESIZER,
		wxID_BTNADD,
		wxID_SPLITTERADDREMOVEBUTTON,
		wxID_BTNREMOVE,
		wxID_LSBTARGETARRAYNODES,
		wxID_BTNCREATE,
		wxID_SPLITTERCREATECANCEL,
	};

	wxPanel* WP_MainPanel;
	wxStaticText* Txt_NodeId;
	wxSpinCtrl* SpnCtrl_NodeId;
	wxStaticLine* SplitterNodeIdType;
	wxStaticText* Txt_NodeType;
	wxChoice* ChC_NodeType;
	wxStaticText* Txt_ActiveState;
	wxCheckBox* ChB_StateActive;
	wxStaticText* Txt_StateEnd;
	wxCheckBox* ChB_StateEnd;
	wxStaticText* Txt_WaitClickState;
	wxCheckBox* ChB_StateWaitClick;
	wxStaticLine* SplitterStates;
	wxStaticText* Txt_CinematicState;
	wxCheckBox* ChB_StateCinematic;
	wxStaticText* Txt_QuestState;
	wxCheckBox* ChB_StateQuest;
	wxStaticText* Txt_TotalState;
	wxStaticText* Txt_State;
	wxNotebook* Ntb_NodeDef;
	wxPanel* WP_NodeDefP1;
	wxStaticText* Txt_ReplicaTitleP1;
	wxChoice* ChC_ReplicaP1;
	wxStaticLine* SplitterReplicaIdAnswerP1;
	wxStaticText* Txt_AnswerIdP1;
	wxChoice* ChC_AnswerP1;
	wxStaticLine* SplitterAnswerIdTargetNodeP1;
	wxStaticText* Txt_TargetNodeP1;
	wxSpinCtrl* SpnCtrl_TargetNodeP1;
	wxPanel* WP_NodeDefP2;
	wxStaticText* Txt_ReplicaTitleP2;
	wxChoice* ChC_ReplicaP2;
	wxStaticLine* SplitterReplicaIdAnswerP2;
	wxStaticText* Txt_AnswerIdP2;
	wxChoice* ChC_AnswerP2;
	wxStaticLine* SplitterAnswerIdTargetNodeP2;
	wxStaticText* Txt_TargetNodeP2;
	wxSpinCtrl* SpnCtrl_TargetNodeP2;
	wxPanel* WP_NodeDefP3;
	wxStaticText* Txt_ReplicaTitleP3;
	wxChoice* ChC_ReplicaP3;
	wxStaticLine* SplitterReplicaIdAnswerP3;
	wxStaticText* Txt_AnswerIdP3;
	wxChoice* ChC_AnswerP3;
	wxStaticLine* SplitterAnswerIdTargetNodeP3;
	wxStaticText* Txt_TargetNodeP3;
	wxSpinCtrl* SpnCtrl_TargetNodeP3;
	wxStaticLine* SplitterTypeABCNodes;
	wxButton* Btn_Add;
	wxStaticLine* SplitterAddRemoveButton;
	wxButton* Btn_Remove;
	wxListBox* LstB_TargetArrayNodes;
	wxButton* Btn_Create;
	wxStaticLine* SplitterCreateCancel;
	wxButton* Btn_Cancel;

public:

	DG_AddEditTlk(wxWindow* parent, wxWindowID id = wxID_DGADDEDITTLK, const wxString& title = _("Vytvoření nového uzlu .tlk"), const wxPoint& pos = wxDefaultPosition, const wxSize& size = wxSize(405, 700), long style = wxDEFAULT_DIALOG_STYLE);

	~DG_AddEditTlk();

};

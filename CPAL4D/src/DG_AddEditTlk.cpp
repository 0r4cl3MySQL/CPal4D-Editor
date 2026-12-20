#include "DG_AddEditTlk.h"

///////////////////////////////////////////////////////////////////////////

DG_AddEditTlk::DG_AddEditTlk(wxWindow* parent, wxWindowID id, const wxString& title, const wxPoint& pos, const wxSize& size, long style) : wxDialog(parent, id, title, pos, size, style)
{
	this->SetSizeHints(wxSize(405, 700), wxDefaultSize);

	wxBoxSizer* VB_MainSizer;
	VB_MainSizer = new wxBoxSizer(wxVERTICAL);

	WP_MainPanel = new wxPanel(this, wxID_WPMAINPANEL, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_MainPanelSizer;
	VB_MainPanelSizer = new wxBoxSizer(wxVERTICAL);

	wxStaticBoxSizer* VSB_NodeIdSizer;
	VSB_NodeIdSizer = new wxStaticBoxSizer(new wxStaticBox(WP_MainPanel, wxID_VSBNODEIDSIZER, _("Identifikace uzlu")), wxVERTICAL);

	wxBoxSizer* HB_NodeIdSizer;
	HB_NodeIdSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_NodeId = new wxStaticText(VSB_NodeIdSizer->GetStaticBox(), wxID_TXTNODEID, _("ID uzlu:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_NodeId->Wrap(-1);
	HB_NodeIdSizer->Add(Txt_NodeId, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_NodeId = new wxSpinCtrl(VSB_NodeIdSizer->GetStaticBox(), wxID_SPNCTRLNODEID, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 9999, 0);
	HB_NodeIdSizer->Add(SpnCtrl_NodeId, 1, wxALL, 5);


	VSB_NodeIdSizer->Add(HB_NodeIdSizer, 0, wxEXPAND, 5);

	SplitterNodeIdType = new wxStaticLine(VSB_NodeIdSizer->GetStaticBox(), wxID_SPLITTERNODEIDTYPE, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_NodeIdSizer->Add(SplitterNodeIdType, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_NodeTypeSizer;
	HB_NodeTypeSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_NodeType = new wxStaticText(VSB_NodeIdSizer->GetStaticBox(), wxID_TXTNODETYPE, _("Typ uzlu:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_NodeType->Wrap(-1);
	HB_NodeTypeSizer->Add(Txt_NodeType, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxString ChC_NodeTypeChoices[] = { _("Typ A - 3 volby"), _("Typ B - 1 volba"), _("Typ C - Rozcestník (-1)") };
	int ChC_NodeTypeNChoices = sizeof(ChC_NodeTypeChoices) / sizeof(wxString);
	ChC_NodeType = new wxChoice(VSB_NodeIdSizer->GetStaticBox(), wxID_CHCNODETYPE, wxDefaultPosition, wxDefaultSize, ChC_NodeTypeNChoices, ChC_NodeTypeChoices, 0);
	ChC_NodeType->SetSelection(0);
	HB_NodeTypeSizer->Add(ChC_NodeType, 1, wxALL, 5);


	VSB_NodeIdSizer->Add(HB_NodeTypeSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* HSB_StateSizer;
	HSB_StateSizer = new wxStaticBoxSizer(new wxStaticBox(VSB_NodeIdSizer->GetStaticBox(), wxID_HSBSTATESIZER, _("Výchozí stavy")), wxHORIZONTAL);

	wxBoxSizer* VB_Grp1State;
	VB_Grp1State = new wxBoxSizer(wxVERTICAL);

	wxBoxSizer* HB_ActiveStateSizer;
	HB_ActiveStateSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_ActiveState = new wxStaticText(HSB_StateSizer->GetStaticBox(), wxID_TXTACTIVESTATE, _("Aktivní uzel (+1):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ActiveState->Wrap(-1);
	HB_ActiveStateSizer->Add(Txt_ActiveState, 1, wxALL, 5);

	ChB_StateActive = new wxCheckBox(HSB_StateSizer->GetStaticBox(), wxID_CHBSTATEACTIVE, wxEmptyString, wxDefaultPosition, wxDefaultSize, 0);
	HB_ActiveStateSizer->Add(ChB_StateActive, 0, wxALL | wxALIGN_CENTER_VERTICAL | wxALIGN_CENTER_HORIZONTAL, 5);


	VB_Grp1State->Add(HB_ActiveStateSizer, 1, wxEXPAND, 5);

	wxBoxSizer* HB_EndStateSizer;
	HB_EndStateSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_StateEnd = new wxStaticText(HSB_StateSizer->GetStaticBox(), wxID_TXTSTATEEND, _("Závěrečný nod (+2):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_StateEnd->Wrap(-1);
	HB_EndStateSizer->Add(Txt_StateEnd, 1, wxALL, 5);

	ChB_StateEnd = new wxCheckBox(HSB_StateSizer->GetStaticBox(), wxID_CHBSTATEEND, wxEmptyString, wxDefaultPosition, wxDefaultSize, 0);
	HB_EndStateSizer->Add(ChB_StateEnd, 0, wxALL, 5);


	VB_Grp1State->Add(HB_EndStateSizer, 1, wxEXPAND, 5);

	wxBoxSizer* HB_WaitClickSizer;
	HB_WaitClickSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_WaitClickState = new wxStaticText(HSB_StateSizer->GetStaticBox(), wxID_TXTWAITCLICKSTATE, _("Vyčkání na akci/pohyb (+16):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_WaitClickState->Wrap(-1);
	HB_WaitClickSizer->Add(Txt_WaitClickState, 1, wxALL, 5);

	ChB_StateWaitClick = new wxCheckBox(HSB_StateSizer->GetStaticBox(), wxID_CHBSTATEWAITCLICK, wxEmptyString, wxDefaultPosition, wxDefaultSize, 0);
	HB_WaitClickSizer->Add(ChB_StateWaitClick, 0, wxALL | wxALIGN_CENTER_VERTICAL | wxALIGN_CENTER_HORIZONTAL, 5);


	VB_Grp1State->Add(HB_WaitClickSizer, 1, wxEXPAND, 5);


	HSB_StateSizer->Add(VB_Grp1State, 1, wxEXPAND, 5);

	SplitterStates = new wxStaticLine(HSB_StateSizer->GetStaticBox(), wxID_SPLITTERSTATES, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HSB_StateSizer->Add(SplitterStates, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* VB_Grp2State;
	VB_Grp2State = new wxBoxSizer(wxVERTICAL);

	wxBoxSizer* HB_AnimationSizer;
	HB_AnimationSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_CinematicState = new wxStaticText(HSB_StateSizer->GetStaticBox(), wxID_TXTCINEMATICSTATE, _("Animace postav (+32):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_CinematicState->Wrap(-1);
	HB_AnimationSizer->Add(Txt_CinematicState, 1, wxALL, 5);

	ChB_StateCinematic = new wxCheckBox(HSB_StateSizer->GetStaticBox(), wxID_CHBSTATECINEMATIC, wxEmptyString, wxDefaultPosition, wxDefaultSize, 0);
	HB_AnimationSizer->Add(ChB_StateCinematic, 0, wxALL | wxALIGN_CENTER_VERTICAL | wxALIGN_CENTER_HORIZONTAL, 5);


	VB_Grp2State->Add(HB_AnimationSizer, 1, wxEXPAND, 5);

	wxBoxSizer* HB_QuestSizer;
	HB_QuestSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_QuestState = new wxStaticText(HSB_StateSizer->GetStaticBox(), wxID_TXTQUESTSTATE, _("Úkol (+64):"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_QuestState->Wrap(-1);
	HB_QuestSizer->Add(Txt_QuestState, 1, wxALL, 5);

	ChB_StateQuest = new wxCheckBox(HSB_StateSizer->GetStaticBox(), wxID_CHBSTATEQUEST, wxEmptyString, wxDefaultPosition, wxDefaultSize, 0);
	HB_QuestSizer->Add(ChB_StateQuest, 0, wxALL | wxALIGN_CENTER_VERTICAL | wxALIGN_CENTER_HORIZONTAL, 5);


	VB_Grp2State->Add(HB_QuestSizer, 1, wxEXPAND, 5);

	wxBoxSizer* HB_TotalState;
	HB_TotalState = new wxBoxSizer(wxHORIZONTAL);

	Txt_TotalState = new wxStaticText(HSB_StateSizer->GetStaticBox(), wxID_TXTTOTALSTATE, _("Hodnota stavu:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_TotalState->Wrap(-1);
	HB_TotalState->Add(Txt_TotalState, 1, wxALL, 5);

	Txt_State = new wxStaticText(HSB_StateSizer->GetStaticBox(), wxID_TXTSTATE, _("000"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_State->Wrap(-1);
	HB_TotalState->Add(Txt_State, 0, wxALL, 5);


	VB_Grp2State->Add(HB_TotalState, 1, wxEXPAND, 5);


	HSB_StateSizer->Add(VB_Grp2State, 1, wxEXPAND, 5);


	VSB_NodeIdSizer->Add(HSB_StateSizer, 1, wxEXPAND, 5);


	VB_MainPanelSizer->Add(VSB_NodeIdSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_NodeDefSizer;
	VSB_NodeDefSizer = new wxStaticBoxSizer(new wxStaticBox(WP_MainPanel, wxID_VSBNODEDEFSIZER, _("Definice uzlů")), wxVERTICAL);

	Ntb_NodeDef = new wxNotebook(VSB_NodeDefSizer->GetStaticBox(), wxID_NTBNODEDEF, wxDefaultPosition, wxDefaultSize, 0);
	WP_NodeDefP1 = new wxPanel(Ntb_NodeDef, wxID_WPNODEDEFP1, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_NodeDefP1Sizer;
	VB_NodeDefP1Sizer = new wxBoxSizer(wxVERTICAL);

	wxBoxSizer* HB_ReplicaIdP1;
	HB_ReplicaIdP1 = new wxBoxSizer(wxHORIZONTAL);

	Txt_ReplicaTitleP1 = new wxStaticText(WP_NodeDefP1, wxID_TXTREPLICATITLEP1, _("ID Repliky:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ReplicaTitleP1->Wrap(-1);
	HB_ReplicaIdP1->Add(Txt_ReplicaTitleP1, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxArrayString ChC_ReplicaP1Choices;
	ChC_ReplicaP1 = new wxChoice(WP_NodeDefP1, wxID_CHCREPLICAP1, wxDefaultPosition, wxDefaultSize, ChC_ReplicaP1Choices, 0);
	ChC_ReplicaP1->SetSelection(0);
	HB_ReplicaIdP1->Add(ChC_ReplicaP1, 1, wxALL, 5);


	VB_NodeDefP1Sizer->Add(HB_ReplicaIdP1, 0, wxEXPAND, 5);

	SplitterReplicaIdAnswerP1 = new wxStaticLine(WP_NodeDefP1, wxID_SPLITTERREPLICAIDANSWERP1, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_NodeDefP1Sizer->Add(SplitterReplicaIdAnswerP1, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_AnswerIdP1;
	HB_AnswerIdP1 = new wxBoxSizer(wxHORIZONTAL);

	Txt_AnswerIdP1 = new wxStaticText(WP_NodeDefP1, wxID_TXTANSWERIDP1, _("ID Odpovědi:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_AnswerIdP1->Wrap(-1);
	HB_AnswerIdP1->Add(Txt_AnswerIdP1, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxArrayString ChC_AnswerP1Choices;
	ChC_AnswerP1 = new wxChoice(WP_NodeDefP1, wxID_CHCANSWERP1, wxDefaultPosition, wxDefaultSize, ChC_AnswerP1Choices, 0);
	ChC_AnswerP1->SetSelection(0);
	HB_AnswerIdP1->Add(ChC_AnswerP1, 1, wxALL, 5);


	VB_NodeDefP1Sizer->Add(HB_AnswerIdP1, 0, wxEXPAND, 5);

	SplitterAnswerIdTargetNodeP1 = new wxStaticLine(WP_NodeDefP1, wxID_SPLITTERANSWERIDTARGETNODEP1, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_NodeDefP1Sizer->Add(SplitterAnswerIdTargetNodeP1, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_TargetNodeP1;
	HB_TargetNodeP1 = new wxBoxSizer(wxHORIZONTAL);

	Txt_TargetNodeP1 = new wxStaticText(WP_NodeDefP1, wxID_TXTTARGETNODEP1, _("Cílový uzel:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_TargetNodeP1->Wrap(-1);
	HB_TargetNodeP1->Add(Txt_TargetNodeP1, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_TargetNodeP1 = new wxSpinCtrl(WP_NodeDefP1, wxID_SPNCTRLTARGETNODEP1, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, -1, 9999, 0);
	HB_TargetNodeP1->Add(SpnCtrl_TargetNodeP1, 1, wxALL | wxALIGN_CENTER_VERTICAL, 5);


	VB_NodeDefP1Sizer->Add(HB_TargetNodeP1, 0, wxEXPAND, 5);


	WP_NodeDefP1->SetSizer(VB_NodeDefP1Sizer);
	WP_NodeDefP1->Layout();
	VB_NodeDefP1Sizer->Fit(WP_NodeDefP1);
	Ntb_NodeDef->AddPage(WP_NodeDefP1, _("a page"), true);
	WP_NodeDefP2 = new wxPanel(Ntb_NodeDef, wxID_WPNODEDEFP2, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_NodeDefP2Sizer;
	VB_NodeDefP2Sizer = new wxBoxSizer(wxVERTICAL);

	wxBoxSizer* HB_ReplicaIdP2;
	HB_ReplicaIdP2 = new wxBoxSizer(wxHORIZONTAL);

	Txt_ReplicaTitleP2 = new wxStaticText(WP_NodeDefP2, wxID_TXTREPLICATITLEP2, _("ID Repliky:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ReplicaTitleP2->Wrap(-1);
	HB_ReplicaIdP2->Add(Txt_ReplicaTitleP2, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxArrayString ChC_ReplicaP2Choices;
	ChC_ReplicaP2 = new wxChoice(WP_NodeDefP2, wxID_CHCREPLICAP2, wxDefaultPosition, wxDefaultSize, ChC_ReplicaP2Choices, 0);
	ChC_ReplicaP2->SetSelection(0);
	HB_ReplicaIdP2->Add(ChC_ReplicaP2, 1, wxALL, 5);


	VB_NodeDefP2Sizer->Add(HB_ReplicaIdP2, 1, wxEXPAND, 5);

	SplitterReplicaIdAnswerP2 = new wxStaticLine(WP_NodeDefP2, wxID_SPLITTERREPLICAIDANSWERP2, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_NodeDefP2Sizer->Add(SplitterReplicaIdAnswerP2, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_AnswerIdP2;
	HB_AnswerIdP2 = new wxBoxSizer(wxHORIZONTAL);

	Txt_AnswerIdP2 = new wxStaticText(WP_NodeDefP2, wxID_TXTANSWERIDP21, _("ID Odpovědi:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_AnswerIdP2->Wrap(-1);
	HB_AnswerIdP2->Add(Txt_AnswerIdP2, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxArrayString ChC_AnswerP2Choices;
	ChC_AnswerP2 = new wxChoice(WP_NodeDefP2, wxID_CHCANSWERP2, wxDefaultPosition, wxDefaultSize, ChC_AnswerP2Choices, 0);
	ChC_AnswerP2->SetSelection(0);
	HB_AnswerIdP2->Add(ChC_AnswerP2, 1, wxALL, 5);


	VB_NodeDefP2Sizer->Add(HB_AnswerIdP2, 1, wxEXPAND, 5);

	SplitterAnswerIdTargetNodeP2 = new wxStaticLine(WP_NodeDefP2, wxID_SPLITTERANSWERIDTARGETNODEP2, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_NodeDefP2Sizer->Add(SplitterAnswerIdTargetNodeP2, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_TargetNodeP2;
	HB_TargetNodeP2 = new wxBoxSizer(wxHORIZONTAL);

	Txt_TargetNodeP2 = new wxStaticText(WP_NodeDefP2, wxID_TXTTARGETNODEP2, _("Cílový uzel:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_TargetNodeP2->Wrap(-1);
	HB_TargetNodeP2->Add(Txt_TargetNodeP2, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_TargetNodeP2 = new wxSpinCtrl(WP_NodeDefP2, wxID_SPNCTRLTARGETNODEP2, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, -1, 9999, 0);
	HB_TargetNodeP2->Add(SpnCtrl_TargetNodeP2, 1, wxALL | wxALIGN_CENTER_VERTICAL, 5);


	VB_NodeDefP2Sizer->Add(HB_TargetNodeP2, 1, wxEXPAND, 5);


	WP_NodeDefP2->SetSizer(VB_NodeDefP2Sizer);
	WP_NodeDefP2->Layout();
	VB_NodeDefP2Sizer->Fit(WP_NodeDefP2);
	Ntb_NodeDef->AddPage(WP_NodeDefP2, _("a page"), false);
	WP_NodeDefP3 = new wxPanel(Ntb_NodeDef, wxID_WPNODEDEFP3, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_NodeDefP3Sizer;
	VB_NodeDefP3Sizer = new wxBoxSizer(wxVERTICAL);

	wxBoxSizer* HB_ReplicaIdP3;
	HB_ReplicaIdP3 = new wxBoxSizer(wxHORIZONTAL);

	Txt_ReplicaTitleP3 = new wxStaticText(WP_NodeDefP3, wxID_TXTREPLICATITLEP3, _("ID Repliky:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ReplicaTitleP3->Wrap(-1);
	HB_ReplicaIdP3->Add(Txt_ReplicaTitleP3, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxArrayString ChC_ReplicaP3Choices;
	ChC_ReplicaP3 = new wxChoice(WP_NodeDefP3, wxID_CHCREPLICAP3, wxDefaultPosition, wxDefaultSize, ChC_ReplicaP3Choices, 0);
	ChC_ReplicaP3->SetSelection(0);
	HB_ReplicaIdP3->Add(ChC_ReplicaP3, 1, wxALL, 5);


	VB_NodeDefP3Sizer->Add(HB_ReplicaIdP3, 1, wxEXPAND, 5);

	SplitterReplicaIdAnswerP3 = new wxStaticLine(WP_NodeDefP3, wxID_SPLITTERREPLICAIDANSWERP3, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_NodeDefP3Sizer->Add(SplitterReplicaIdAnswerP3, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_AnswerIdP3;
	HB_AnswerIdP3 = new wxBoxSizer(wxHORIZONTAL);

	Txt_AnswerIdP3 = new wxStaticText(WP_NodeDefP3, wxID_TXTANSWERIDP3, _("ID Odpovědi:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_AnswerIdP3->Wrap(-1);
	HB_AnswerIdP3->Add(Txt_AnswerIdP3, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	wxArrayString ChC_AnswerP3Choices;
	ChC_AnswerP3 = new wxChoice(WP_NodeDefP3, wxID_CHCANSWERP3, wxDefaultPosition, wxDefaultSize, ChC_AnswerP3Choices, 0);
	ChC_AnswerP3->SetSelection(0);
	HB_AnswerIdP3->Add(ChC_AnswerP3, 1, wxALL, 5);


	VB_NodeDefP3Sizer->Add(HB_AnswerIdP3, 1, wxEXPAND, 5);

	SplitterAnswerIdTargetNodeP3 = new wxStaticLine(WP_NodeDefP3, wxID_SPLITTERANSWERIDTARGETNODEP3, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VB_NodeDefP3Sizer->Add(SplitterAnswerIdTargetNodeP3, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_TargetNodeP3;
	HB_TargetNodeP3 = new wxBoxSizer(wxHORIZONTAL);

	Txt_TargetNodeP3 = new wxStaticText(WP_NodeDefP3, wxID_TXTTARGETNODEP3, _("Cílový uzel:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_TargetNodeP3->Wrap(-1);
	HB_TargetNodeP3->Add(Txt_TargetNodeP3, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_TargetNodeP3 = new wxSpinCtrl(WP_NodeDefP3, wxID_SPNCTRLTARGETNODEP3, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, -1, 9999, 0);
	HB_TargetNodeP3->Add(SpnCtrl_TargetNodeP3, 1, wxALL | wxALIGN_CENTER_VERTICAL, 5);


	VB_NodeDefP3Sizer->Add(HB_TargetNodeP3, 1, wxEXPAND, 5);


	WP_NodeDefP3->SetSizer(VB_NodeDefP3Sizer);
	WP_NodeDefP3->Layout();
	VB_NodeDefP3Sizer->Fit(WP_NodeDefP3);
	Ntb_NodeDef->AddPage(WP_NodeDefP3, _("a page"), false);

	VSB_NodeDefSizer->Add(Ntb_NodeDef, 0, wxEXPAND | wxALL, 5);

	SplitterTypeABCNodes = new wxStaticLine(VSB_NodeDefSizer->GetStaticBox(), wxID_SPLITTERTYPEABCNODES, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_NodeDefSizer->Add(SplitterTypeABCNodes, 0, wxEXPAND | wxALL, 5);

	wxStaticBoxSizer* VSB_CNodeSizer;
	VSB_CNodeSizer = new wxStaticBoxSizer(new wxStaticBox(VSB_NodeDefSizer->GetStaticBox(), wxID_VSBCNODESIZER, _("C uzel")), wxVERTICAL);

	wxBoxSizer* HB_CTypeControls;
	HB_CTypeControls = new wxBoxSizer(wxHORIZONTAL);


	HB_CTypeControls->Add(0, 0, 1, wxEXPAND, 5);

	Btn_Add = new wxButton(VSB_CNodeSizer->GetStaticBox(), wxID_BTNADD, _("Přidat"), wxDefaultPosition, wxDefaultSize, 0);
	HB_CTypeControls->Add(Btn_Add, 0, wxALL, 5);

	SplitterAddRemoveButton = new wxStaticLine(VSB_CNodeSizer->GetStaticBox(), wxID_SPLITTERADDREMOVEBUTTON, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_CTypeControls->Add(SplitterAddRemoveButton, 0, wxEXPAND | wxALL, 5);

	Btn_Remove = new wxButton(VSB_CNodeSizer->GetStaticBox(), wxID_BTNREMOVE, _("Odebrat"), wxDefaultPosition, wxDefaultSize, 0);
	HB_CTypeControls->Add(Btn_Remove, 0, wxALL, 5);


	HB_CTypeControls->Add(0, 0, 1, wxEXPAND, 5);


	VSB_CNodeSizer->Add(HB_CTypeControls, 0, wxEXPAND, 5);

	LstB_TargetArrayNodes = new wxListBox(VSB_CNodeSizer->GetStaticBox(), wxID_LSBTARGETARRAYNODES, wxDefaultPosition, wxDefaultSize, 0, NULL, wxLB_ALWAYS_SB);
	VSB_CNodeSizer->Add(LstB_TargetArrayNodes, 1, wxALL | wxEXPAND, 5);


	VSB_NodeDefSizer->Add(VSB_CNodeSizer, 1, wxEXPAND, 5);


	VB_MainPanelSizer->Add(VSB_NodeDefSizer, 1, wxEXPAND, 5);

	wxBoxSizer* HB_Controls;
	HB_Controls = new wxBoxSizer(wxHORIZONTAL);


	HB_Controls->Add(0, 0, 1, wxEXPAND, 5);

	Btn_Create = new wxButton(WP_MainPanel, wxID_BTNCREATE, _("Vytvořit"), wxDefaultPosition, wxDefaultSize, 0);
	HB_Controls->Add(Btn_Create, 0, wxALL, 5);

	SplitterCreateCancel = new wxStaticLine(WP_MainPanel, wxID_SPLITTERCREATECANCEL, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_Controls->Add(SplitterCreateCancel, 0, wxEXPAND | wxALL, 5);

	Btn_Cancel = new wxButton(WP_MainPanel, wxID_CLOSE, _("Zrušit"), wxDefaultPosition, wxDefaultSize, 0);
	HB_Controls->Add(Btn_Cancel, 0, wxALL, 5);


	HB_Controls->Add(0, 0, 1, wxEXPAND, 5);


	VB_MainPanelSizer->Add(HB_Controls, 0, wxEXPAND, 5);


	WP_MainPanel->SetSizer(VB_MainPanelSizer);
	WP_MainPanel->Layout();
	VB_MainPanelSizer->Fit(WP_MainPanel);
	VB_MainSizer->Add(WP_MainPanel, 1, wxEXPAND | wxALL, 5);


	this->SetSizer(VB_MainSizer);
	this->Layout();

	this->Centre(wxBOTH);
}

DG_AddEditTlk::~DG_AddEditTlk()
{}
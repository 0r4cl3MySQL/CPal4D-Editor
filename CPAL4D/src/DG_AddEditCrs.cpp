#include "DG_AddEditCrs.h"

///////////////////////////////////////////////////////////////////////////

DG_AddEditCrs::DG_AddEditCrs(wxWindow* parent, wxWindowID id, const wxString& title, const wxPoint& pos, const wxSize& size, long style) : wxDialog(parent, id, title, pos, size, style)
{
	this->SetSizeHints(wxSize(270, 280), wxDefaultSize);

	wxBoxSizer* VB_MainSizer;
	VB_MainSizer = new wxBoxSizer(wxVERTICAL);

	WP_MainPanel = new wxPanel(this, wxID_WPMAINPANEL, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL);
	wxBoxSizer* VB_MainPanelSizer;
	VB_MainPanelSizer = new wxBoxSizer(wxVERTICAL);

	wxStaticBoxSizer* VSB_IndexSizer;
	VSB_IndexSizer = new wxStaticBoxSizer(new wxStaticBox(WP_MainPanel, wxID_VSBINDERSIZER, _("Index")), wxVERTICAL);

	wxBoxSizer* HB_CrsIndexSizer;
	HB_CrsIndexSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_CrsIndexTitle = new wxStaticText(VSB_IndexSizer->GetStaticBox(), wxID_TXTCRSINDEXTITLE, _("ID Kurzoru:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_CrsIndexTitle->Wrap(-1);
	HB_CrsIndexSizer->Add(Txt_CrsIndexTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_CrsIndex = new wxSpinCtrl(VSB_IndexSizer->GetStaticBox(), wxID_SPNCTRLCRSINDEX, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, 0, 999, 0);
	HB_CrsIndexSizer->Add(SpnCtrl_CrsIndex, 1, wxALL, 5);


	VSB_IndexSizer->Add(HB_CrsIndexSizer, 1, wxEXPAND, 5);

	SplitterCrsGfxIndex = new wxStaticLine(VSB_IndexSizer->GetStaticBox(), wxID_SPLITTERCRSGFXINDEX, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_IndexSizer->Add(SplitterCrsGfxIndex, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_GfxIndexSizer;
	HB_GfxIndexSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_GfxIndexTitle = new wxStaticText(VSB_IndexSizer->GetStaticBox(), wxID_TXTGFXINDEXTITLE, _("ID snímku:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_GfxIndexTitle->Wrap(-1);
	HB_GfxIndexSizer->Add(Txt_GfxIndexTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	SpnCtrl_GfxIndex = new wxSpinCtrl(VSB_IndexSizer->GetStaticBox(), wxID_SPNCTRLGFXINDEX, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxSP_ARROW_KEYS, -1, 999, 0);
	HB_GfxIndexSizer->Add(SpnCtrl_GfxIndex, 1, wxALL, 5);

	SplitterGfxIdPreview = new wxStaticLine(VSB_IndexSizer->GetStaticBox(), wxID_SPLITTERGFXIDPREVIEW, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_GfxIndexSizer->Add(SplitterGfxIdPreview, 0, wxEXPAND | wxALL, 5);

	Btn_PreviewGfx = new wxButton(VSB_IndexSizer->GetStaticBox(), wxID_BTNPREVIEWGFX, _("Náhled CRS"), wxDefaultPosition, wxDefaultSize, 0);
	HB_GfxIndexSizer->Add(Btn_PreviewGfx, 0, wxALL, 5);


	VSB_IndexSizer->Add(HB_GfxIndexSizer, 1, wxEXPAND, 5);


	VB_MainPanelSizer->Add(VSB_IndexSizer, 0, wxEXPAND, 5);

	wxStaticBoxSizer* VSB_PathsSizer;
	VSB_PathsSizer = new wxStaticBoxSizer(new wxStaticBox(WP_MainPanel, wxID_VSBPATHSSIZER, _("Cesty")), wxVERTICAL);

	wxBoxSizer* HB_AniPathSizer;
	HB_AniPathSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_AniPathTitle = new wxStaticText(VSB_PathsSizer->GetStaticBox(), wxID_TXTANIPATHTITLE, _("Cesta k .ani:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_AniPathTitle->Wrap(-1);
	HB_AniPathSizer->Add(Txt_AniPathTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	TxtCtrl_AniPath = new wxTextCtrl(VSB_PathsSizer->GetStaticBox(), wxID_TXTCTRLANIPATH, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER | wxTE_RICH | wxTE_RICH2);
	HB_AniPathSizer->Add(TxtCtrl_AniPath, 1, wxALL, 5);


	VSB_PathsSizer->Add(HB_AniPathSizer, 1, wxEXPAND, 5);

	SplitterAniResPath = new wxStaticLine(VSB_PathsSizer->GetStaticBox(), wxID_SPLITTERANIRESPATH, wxDefaultPosition, wxDefaultSize, wxLI_HORIZONTAL);
	VSB_PathsSizer->Add(SplitterAniResPath, 0, wxEXPAND | wxALL, 5);

	wxBoxSizer* HB_ResPathSizer;
	HB_ResPathSizer = new wxBoxSizer(wxHORIZONTAL);

	Txt_ResPathTitle = new wxStaticText(VSB_PathsSizer->GetStaticBox(), wxID_TXTRESPATHTITLE, _("Cesta k .res:"), wxDefaultPosition, wxDefaultSize, 0);
	Txt_ResPathTitle->Wrap(-1);
	HB_ResPathSizer->Add(Txt_ResPathTitle, 0, wxALL | wxALIGN_CENTER_VERTICAL, 5);

	TxtCtrl_ResPath = new wxTextCtrl(VSB_PathsSizer->GetStaticBox(), wxID_TXTCTRLRESPATH, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER | wxTE_RICH | wxTE_RICH2);
	HB_ResPathSizer->Add(TxtCtrl_ResPath, 1, wxALL, 5);


	VSB_PathsSizer->Add(HB_ResPathSizer, 1, wxEXPAND, 5);


	VB_MainPanelSizer->Add(VSB_PathsSizer, 0, wxEXPAND, 5);

	wxBoxSizer* HB_Controls;
	HB_Controls = new wxBoxSizer(wxHORIZONTAL);


	HB_Controls->Add(0, 0, 1, wxEXPAND, 5);

	Btn_Edit = new wxButton(WP_MainPanel, wxID_BTNEDIT, _("Upravit"), wxDefaultPosition, wxDefaultSize, 0);
	HB_Controls->Add(Btn_Edit, 0, wxALL, 5);

	SplitterEditCancel = new wxStaticLine(WP_MainPanel, wxID_SPLITTEREDITCANCEL, wxDefaultPosition, wxDefaultSize, wxLI_VERTICAL);
	HB_Controls->Add(SplitterEditCancel, 0, wxEXPAND | wxALL, 5);

	Btn_Cancel = new wxButton(WP_MainPanel, wxID_CANCEL, _("Zrušit"), wxDefaultPosition, wxDefaultSize, 0);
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

DG_AddEditCrs::~DG_AddEditCrs()
{}